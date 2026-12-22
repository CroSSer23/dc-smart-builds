function B.parts_fit(o, state)
	local used, missing, recipe = {}, 0, false
	for _, p in ipairs(o.parts or {}) do
		if p.owned and p.item then
			if B.same_count(state.counts, p.item) <= B.same_count(used, p.item) then return false end
			used[p.item] = (used[p.item] or 0) + 1
		elseif not p.owned and p.recipe then
			recipe = true
		elseif not p.owned then
			missing = missing + 1
		end
	end
	if missing <= 1 and next(used) then return true end
	return missing - (not recipe and missing >= 2 and 1 or 0) <= (state.free or 0) + (state.bp_free or 0)
end

function B.best_pair(options, best, best_net, money, state, lam_fn, copy_fn, rescore, invalid)
	local cards = {}
	for _, o in ipairs(options) do
		if o.kind == nil and o.item and o.slot ~= nil and not invalid[o] and not o.order and (o.net or -1) > 0 and (o.cost or 0) > 0 and o.cost <= money then
			cards[#cards + 1] = o
		end
	end
	if #cards < 2 then return best end
	table.sort(cards, function(a, b) return a.net > b.net end)
	for i = #cards, 7, -1 do cards[i] = nil end
	local top, pick, touched = best_net, best, {}
	for _, first in ipairs(cards) do
		local left = money - first.cost
		local sim, dead
		for _, second in ipairs(cards) do
			if not dead and first ~= second and left >= second.cost and not B.same_item(first.item, second.item)
				and not B.is_part_of(first.item, second.item) and not B.is_part_of(second.item, first.item) then
				if not sim then
					sim = copy_fn(state)
					sim.money = left
					dead = first.apply(sim) == false
					sim._ph = nil
				end
				if not dead and (sim.free or 0) + (sim.bp_free or 0) > 0 and B.parts_fit(second, sim) then
					touched[second] = true
					local keep2 = second.net
					rescore(second, sim)
					local g2, rep2 = second.gain, second.replaced
					second.net = keep2
					local net = (g2 or 0) - lam_fn(left, sim) * second.cost
					if not rep2 and net > 0 and first.net + net > top then top, pick = first.net + net, first end
				end
			end
		end
	end
	for o in pairs(touched) do
		local keep = o.net
		rescore(o)
		o.net = keep
	end
	if pick ~= best then
		local key = tostring(pick.item) .. ">" .. tostring(best.item)
		if B._pair_log ~= key then
			B._pair_log = key
			Log.Write("[Build] Пара карточек: сначала " .. tostring(pick.item):gsub("^item_", "") .. " вместо " .. tostring(best.item):gsub("^item_", ""))
		end
	end
	return pick
end

local function life_option(life)
	life.cost = life.price
	life.note = string.format(S.why_life, life.filled, life.total)
	life.tag = string.format("life %d/%d", life.filled or 0, life.total or 0)
	life.worth = function()
		if B.life_urgent(life) then return math.max(50000, (life.price or 0) * 10) end
		return 0
	end
	life.apply = function() end
	return life
end

function B.craft_option(entry, prof, v, init_state)
	entry.cost = entry.price
	entry.is_craft = true
	entry.is_upgrade = true
	local item = entry.item
	local consumed = entry.consumed or {}
	if entry.unknown_craft then
		entry.tag = "craft_recipe"
		entry.mult = 1.15
		entry.is_core = true
		entry.worth = function(state)
			local cap_n = B.owned_cap_count(state)
			return (entry.price or 0) * 1.45 + (cap_n >= 6 and 2200 or 1400)
		end
		entry.apply = function() end
		return entry
	end
	local sc = B.smart_step(v, item)
	local is_banned = B.NEVER_BUY[item] == true or (B.EARLY_JUNK[item] == true and not entry.recipe_only)
		or (B.SUPPORT_AURA[item] and #consumed < 2 and not B.path_step(v, item) and not B.plan_index(item) and not ACH.is_target_relic(item)
		and not B.core_part_of(item, v)
		and not (sc and (sc.rank or 99) <= 3 and (sc.rate or 0) >= 0.16 and (sc.delta or 0) >= 0.07))
	entry.worth = function(state)
		if is_banned then return -9999 end
		local gain, _, replaced, _, _, _, mult, tag, is_core, used_n = slot_change(item, consumed, state, prof, v, 1500)
		entry.tag = "craft:" .. (tag or "upg")
		entry.mult = mult or 1.0
		local un = math.max(used_n or 0, #consumed)
		local cap_n = B.owned_cap_count(state)
		local slot_relief = (un >= 2 and (cap_n >= 6 and 2400 or 1650) or (cap_n >= 6 and 1100 or 750))
		entry.is_core = is_core or ((mult or 0) >= 0.80) or (un >= 2 and (mult or 0) >= 0.68)
		local floor_val = ((mult or 0) >= 0.72) and (entry.price or 0) * 1.38 + slot_relief or (gain + slot_relief)
		local ach_c = (ACH.is_target_relic(item) and B.count_owned(item) == 0) and 2400 or 0
		return math.max(gain + slot_relief, floor_val) + ach_c, replaced
	end
	entry.apply = function(state) return apply_purchase(item, consumed, state, prof, v, 1500) end
	return entry
end

function B.observe_combat(t)
	if t < (B.cs_at or 0) then return end
	B.cs_at = t + 0.5
	local sh = __require("assets.dc_shared") or {}
	local stage = sh.run_stage or ""
	local r = B.room
	if sh.in_airlock or stage:sub(1, 7) ~= "combat_" then
		if r and sh.in_airlock then r.closed = true end
		return
	end
	local hero = Heroes.GetLocal()
	if not hero or not Entities.Contains(hero) then return end
	local idx = Entity.GetIndex(hero)
	if not r or r.closed or r.stage ~= stage or r.idx ~= idx then
		r = {idx = idx, stage = stage, round = B.current_round(), n = 0, low = 0, dry = 0, crowd = 0, deaths = 0, incoming = 0, spells = 0,
			foes = 0, attacks = 0, reach = {}, hit_dmg = 0, cast_dmg = 0, events = 0, peak = 0, max_hp = Entity.GetMaxHealth(hero)}
		B.room = r
	end
	if not Entity.IsAlive(hero) then
		if not r.dead then r.deaths = r.deaths + 1 end
		r.dead = true
		return
	end
	r.dead = false
	local pos = Entity.GetAbsOrigin(hero)
	local foes = __require("assets.dc_fight").enemies(hero, pos, 1000)
	local ne = #foes
	if ne == 0 then return end
	r.n = r.n + 1
	if r.reach then
		local near
		for _, e in ipairs(foes) do
			local d = math.sqrt((e.x - pos.x) ^ 2 + (e.y - pos.y) ^ 2) - (e.hull or 24)
			if not near or d < near then near = d end
		end
		local range = (NPC.GetAttackRange(hero) or 0) + (NPC.GetAttackRangeBonus(hero) or 0) + (NPC.GetHullRadius(hero) or 24)
		local bin = math.floor(B.clamp(math.ceil((near - range) / 10), -60, 60))
		r.reach[bin] = (r.reach[bin] or 0) + 1
		r.foes = r.foes + ne
		r.max_hp = Entity.GetMaxHealth(hero)
		if NPC.IsAttacking and NPC.IsAttacking(hero) then r.attacks = r.attacks + 1 end
	end
	if ne >= 5 then r.crowd = r.crowd + 1 end
	if Entity.GetHealth(hero) < Entity.GetMaxHealth(hero) * 0.32 then r.low = r.low + 1 end
	local mp = NPC.GetMaxMana(hero) or 0
	if mp > 0 and NPC.GetMana(hero) < mp * 0.18 then r.dry = r.dry + 1 end
end

function B.room_profile(prof)
	local hero = Heroes.GetLocal()
	local round_n = B.current_round()
	local r = B.room
	if r and (not hero or r.idx ~= Entity.GetIndex(hero) or (round_n > 0 and round_n - (tonumber(r.stage:match("^combat_(%d+)")) or round_n) > 2)) then r = nil end
	local enough = (r and r.n or 0) >= 8
	prof.pressure = r and (r.deaths > 0 or (r.peak or 0) >= 1 or (enough and r.low / r.n >= 0.15)) or false
	prof.dry = enough and r.dry / r.n >= 0.20
	return round_n, r, enough
end

function build.OnEntityHurt(data)
	local r = B.room
	if not r or r.closed or not data or not data.target or not Entities.Contains(data.target) then return end
	local amount = tonumber(data.damage) or 0
	if not (amount > 0 and amount < math.huge) then return end
	local src = data.source
	local mine = src and Entities.Contains(src) and Entity.GetIndex(src) == r.idx
	if Entity.GetIndex(data.target) ~= r.idx then
		if mine and r.hit_dmg and Entities.Contains(data.target) and not Entity.IsSameTeam(src, data.target) then
			if data.ability then
				r.cast_dmg = r.cast_dmg + amount
			elseif data.isAttack == true then
				r.hit_dmg = r.hit_dmg + amount
			else
				return
			end
			r.events = r.events + 1
		end
		return
	end
	if mine then return end
	if (r.max_hp or 0) > 0 then r.peak = math.max(r.peak or 0, amount / r.max_hp) end
	r.incoming = r.incoming + amount
	if data.ability then r.spells = r.spells + amount end
end

function B.shop_context(round_num)
	local run = __require("assets.dc_shared").run or {}
	local goals = run.objectives or {}
	local ctx = {round = round_num, relics = {}, specs = __require("assets.dc_fight").ITEMS}
	ctx.boss = round_num >= 13 or (not run.boss_killed and not run.in_airlock and goals.DefeatBoss == false)
	ctx.wave = not ctx.boss and (goals.Survive == false or (round_num > 0 and round_num <= 4))
	if not Engine.IsInGame() or Engine.GetLevelNameShort() ~= "camp" then return ctx end
	local hero = Heroes.GetLocal()
	if not hero or not Entities.Contains(hero) then return ctx end
	local mana = NPC.GetMaxMana(hero) or 0
	ctx.dry = mana > 0 and NPC.GetMana(hero) < mana * 0.35
	ctx.hurt = Entity.GetHealth(hero) < Entity.GetMaxHealth(hero) * 0.6
	local room = B.room
	if room and room.idx == Entity.GetIndex(hero) and (round_num <= 0 or (room.round or 0) <= 0 or round_num - room.round <= 2) then
		local n = room.n
		if room.deaths > 0 or (n >= 8 and room.low / n >= 0.15) then ctx.hurt, ctx.fragile = true, true end
		if n >= 8 and room.dry / n >= 0.20 then ctx.dry = true end
		if n >= 8 and room.crowd / n >= 0.35 then ctx.crowd = true end
		if room.incoming >= 300 and room.spells / room.incoming >= 0.6 then ctx.magic = true end
		ctx.room = room
		ctx.uptime = n >= 8 and (room.attacks or 0) / n or nil
		if n >= 8 and (room.events or 0) >= 8 and room.hit_dmg then ctx.share = room.hit_dmg / math.max(1, room.hit_dmg + (room.cast_dmg or 0)) end
		ctx.spike = (room.peak or 0) >= (room.deaths > 0 and 0.75 or 1)
	end
	local team = Entity.GetTeamNum(hero)
	for i, h in ipairs(Heroes.GetAll() or {}) do
		if i > 12 then break end
		if h ~= hero and Entities.Contains(h) and Entity.GetTeamNum(h) == team and Entity.IsAlive(h) and not NPC.IsIllusion(h) then
			ctx.team = true
			if Entity.GetHealth(h) < Entity.GetMaxHealth(h) * 0.68 then ctx.team_hurt = true end
		end
	end
	for i, m in ipairs(NPC.GetModifiers(hero) or {}) do
		if i > 96 then break end
		local name = (Modifier.GetName(m) or ""):gsub("^modifier_", ""):gsub("^item_", "")
		local key = name:match("^dark_carnival_relic_(.+)$")
		if key and SOUVENIR_TIER[key] then ctx.relics[key] = true end
	end
	for _, slot in ipairs({15, 16}) do
		local item = NPC.GetItemByIndex(hero, slot)
		local key = item and Entities.Contains(item) and (Ability.GetName(item) or ""):match("^item_dark_carnival_relic_(.+)$")
		if key then ctx.relics[key] = true end
	end
	for i, idx in ipairs(B.loose_queue or {}) do
		if i > 12 then break end
		local ent = B.seen_affixes and B.live_affix(idx, B.seen_affixes[idx])
		if ent and Entity.GetOwner(ent) == hero then
			local id = Ability.GetName(ent)
			if id == "item_dark_carnival_affix_item_active_bonus" or id == "item_dark_carnival_affix_item_extra_charge" then
				ctx.active_affix = true
			elseif id == "item_dark_carnival_affix_item_stat_bonus" then
				ctx.stat_affix = true
			end
		end
	end
	return ctx
end

function B.shop_roles(ctx, name)
	local d = ITEM_DATA[name] or {}
	local s, spec = d.s or {}, ctx.specs[name] or {}
	local team = d.act and (spec.when == "team_hurt" or name == "item_pipe" or name == "item_crimson_guard")
	return d.boots or d.mob or (s.ms or 0) > 0, (s.mana or 0) > 0 or (s.mana_regen or 0) > 0,
		spec.role == "aoe" or spec.role == "ground", team
end

function B.shop_coverage(ctx, state)
	local have = {}
	for _, e in ipairs(state.equipped or {}) do
		local move, mana, area, team = B.shop_roles(ctx, e.name)
		have.move, have.mana = have.move or move, have.mana or mana
		have.area, have.team = have.area or area, have.team or team
		have.survival = have.survival or (B.SURVIVAL[e.name] and (e.cost or 0) >= 1400)
		have.active = have.active or (ITEM_DATA[e.name] and ITEM_DATA[e.name].act)
	end
	return have
end

function B.shop_adjust(ctx, have, o, state, prof, view, replaced)
	if o.kind == "part" then
		local gap = math.max(0, o.parent_cost - state.money) / o.parent_cost
		return 1 - B.clamp(gap * (ctx.round >= 10 and 0.32 or 0.20), 0, 0.16)
	end
	if o.aug_fit == "curse" or o.is_curse or o.unknown_craft or B.NEVER_BUY[o.item] then return 1 end
	local function matches(aug)
		if not next(ctx.relics) or not aug or (aug.rarity or 1) < 0 or aug.fit == "bad" then return false end
		local id = (B.affix_name(aug) or aug.ability or ""):gsub("^item_dark_carnival_affix_", "")
		for key in pairs(ctx.relics) do
			if id:find("relic_" .. key .. "_", 1, true) == 1 then return true end
		end
		return false
	end
	local bonus = matches(o.aug) and 0.08 or 0
	for _, aug in ipairs(o.augments or {}) do
		if matches(aug) then bonus = 0.06; break end
	end
	local name = o.item
	local d = ITEM_DATA[name]
	if not d or B.is_raw_component(name) then return 1 + bonus end
	local move, mana, area, team = B.shop_roles(ctx, name)
	local s, spec = d.s or {}, ctx.specs[name] or {}
	if move and not have.move then bonus = bonus + 0.06 end
	if mana and not have.mana and (ctx.dry or not prof.attacker) then bonus = bonus + (ctx.dry and 0.06 or 0.03) end
	if B.SURVIVAL[name] and not have.survival then
		bonus = bonus + ((ctx.hurt or prof.surv) and 0.07 or (ctx.round >= 10 and 0.04 or 0.02))
	end
	if ctx.team then
		if team and not have.team then bonus = bonus + (ctx.team_hurt and 0.09 or 0.04) end
		if replaced and not team and select(4, B.shop_roles(ctx, replaced.name)) then bonus = bonus - 0.08 end
	end
	if ctx.boss then
		local offense = prof.attacker and ((s.damage or 0) > 0 or (s.attack_speed or 0) > 0)
			or (not prof.attacker and ((s.spell_amp or 0) > 0 or (s.cdr or 0) > 0))
		if spec.role == "nuke" or offense then bonus = bonus + 0.05 end
	elseif area and not have.area then
		bonus = bonus + (ctx.wave and 0.07 or 0.03)
	end
	if ctx.fragile and B.SURVIVAL[name] then bonus = bonus + 0.03 end
	if ctx.magic and (s.magic_res or 0) > 0 then bonus = bonus + 0.05 end
	if ctx.crowd and area and not ctx.boss then bonus = bonus + 0.03 end
	if ctx.active_affix and d.act and not have.active then bonus = bonus + 0.04 end
	if ctx.stat_affix and d.s then
		local _, stats = item_worth(name, prof)
		if (stats or 0) >= 1800 then bonus = bonus + 0.03 end
	end
	local step = B.path_step(view, name)
	if step and type(step.round) == "number" and ctx.round > 0 then
		bonus = bonus + B.clamp((ctx.round + 1 - step.round) * 0.015, -0.04, 0.04)
	end
	if o.is_upgrade and o.cost and o.cost <= state.money then bonus = bonus + 0.04 end
	return 1 + B.clamp(bonus + B.utility_loss(ctx, o, state, replaced), -0.12, 0.12)
end

function B.before_life(p)
	return p.is_core and p.kind ~= "part" and not p.unknown_craft and p.aug_fit ~= "curse" and not p.is_curse
end

