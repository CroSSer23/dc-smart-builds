local function cast_vector(ability, sx, sy, ex, ey, ctx)
	local player = ctx.player or Players.GetLocal()
	if not player then return false end
	local hz = Entity.GetAbsOrigin(ctx.hero).z
	local sp, ep = Vector(sx, sy, hz), Vector(ex, ey, hz)
	if not fight.cast_route_ok(ctx.tag, ability, sp) then return false end
	local push = ctx.push == true
	local v_ord = (Enum and Enum.UnitOrder and Enum.UnitOrder.DOTA_UNIT_ORDER_VECTOR_TARGET_POSITION) or 30
	local ok1, r1 = pcall(Player.PrepareUnitOrders, player, v_ord, nil, ep, ability,
		Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, ctx.hero, false, false, push, true, ctx.tag)
	if not ok1 or r1 == false then return false end
	local ok2, r2 = pcall(Player.PrepareUnitOrders, player, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_POSITION, nil, sp, ability,
		Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, ctx.hero, false, false, push, true, ctx.tag)
	if not ok2 or r2 == false then return false end
	mark(ability)
	return true
end
local hb = {
	DISPATCH = {},
	vac_x = nil, vac_y = nil, vac_t = -99,
	ward_x = nil, ward_y = nil, ward_t = -99,
	stance_t = -99,
	last_ac_t = -99,
	last_cane_t = -99,
	chan_stop_t = -99,
	clone_micro_t = -99,
	clone_atk_t = -99,
	summon_micro_t = -99,
}
function hb.reset()
	hb.vac_x, hb.vac_y, hb.vac_t = nil, nil, -99
	hb.ward_x, hb.ward_y, hb.ward_t = nil, nil, -99
	hb.stance_t = -99
	hb.last_ac_t = -99
	hb.last_cane_t = -99
	hb.chan_stop_t = -99
	hb.clone_micro_t = -99
	hb.clone_atk_t = -99
	hb.summon_micro_t = -99
	hb.ship, hb.kk_pending, hb.marci_lift, hb.shell, hb.void_pull, hb.tmad, hb.tazer_buff = nil, nil, nil, nil, nil, nil, nil
	hb.medic_windup_t, hb.leap_t, hb.zones, hb.gyro_mis, hb.gyro_flak, hb.oracle_edict = nil, nil, nil, nil, nil, nil
	hb.sb_ward_check, hb.sb_ward_at, hb.axe_rotor, hb.axe_drum, hb.tide_hit = nil, nil, nil, nil, nil
	hb.axe_gather, hb.told, hb.vac_wait, hb.ursa_hits, hb.sb_casts, fight.berserk_wait = nil, nil, nil, nil, nil, nil
	hb.bul_t, hb.spawns = nil, nil
	hb.cm_field, hb.cm_clone, hb.cm_observe, hb.cm_team = nil, nil, nil, nil
	hb.spear, hb.troll_hatchet_t, hb.support_samples, hb.summon_target = nil, nil, nil, {}
	fight.void_phase, fight.lc_arena = nil, nil
	hb.hw, hb.sniper_aim, hb.sniper_retry, hb.tide_charged, hb.techies_flight = nil, nil, nil, nil, nil
	hb.clone_target, hb.clone_busy_until, hb.aw_fields, hb.aw_escape = {}, {}, {}, {}
	hb.aw_mf_cast_t, hb.aw_main_sw_t = -99, -99
	hb.aw_peel_t, hb.aw_flux_at = nil, nil
	hb.aw_pending_debuffs = setmetatable({}, {__mode = "k"})
	fight.aw_field = nil
end
function hb.valid_ab(ab)
	if not ab or not Entities.Contains(ab) then return false end
	if Entity.IsAbility then
		local ok, is_a = pcall(Entity.IsAbility, ab)
		if not (ok and is_a) then return false end
	end
	return true
end
function hb.find_ab(hero, names, allow_fn)
	local seen = false
	for pass = 1, 2 do
		for i = 1, #names do
			local n = names[i]
			if pass == 2 then
				local base = fight.managed_spell(n) and n:gsub("_dc$", "") or nil
				n = base and (base == n and n .. "_dc" or base)
			end
			local ab = n and NPC.GetAbility(hero, n)
			if hb.valid_ab(ab) and not Ability.IsHidden(ab) then
				seen = true
				if (Ability.GetLevel(ab) or 0) > 0
					and (i == #names or not Ability.IsActivated or Ability.IsActivated(ab) ~= false) then
					if allow_fn and allow_fn(ab) == false then return nil end
					return ab
				end
			end
		end
		if seen then return nil end
	end
	return nil
end
function hb.ready_ok(hero, ab, ctx)
	if not ab or not ready(hero, ab, ctx) or fight.hold_damage(ab, ctx) then return false end
	local blk = fight.ab_block and fight.ab_block[Entity.GetIndex(ab)]
	local bleft = blk and (blk - GameRules.GetGameTime())
	if bleft and bleft > 0 and bleft <= 3 then return false end
	local cp = Ability.GetCastPoint(ab, false) or Ability.GetCastPoint(ab, true) or 0
	if ctx and ctx.max_cast_point and cp > ctx.max_cast_point then return false end
	if ctx and ctx.free_window and not fight.fits_before_dodge(hero, ab, ctx.free_window) then return false end
	if ctx and ctx.boss_fight and not fight.boss_spell_ok(ctx, ab, cp) then return false end
	return true, cp
end
function hb.ab_beh(ab)
	return Ability.GetBehavior(ab, false) or Ability.GetBehavior(ab) or 0
end
function hb.ab_range(hero, ab, fallback)
	if fight.unlimited(ab) then return 0 end
	local base = Ability.GetCastRange(ab) or 0
	if base <= 0 then base = fallback or 0 end
	return base > 0 and (base + (NPC.GetCastRangeBonus(hero) or 0)) or 0
end
function fight.unlimited(ab)
	local name = Ability.GetName(ab)
	return name == "spirit_breaker_charge_of_darkness" or name == "spirit_breaker_charge_of_darkness_dc"
end
function hb.has_mod(hero, mod_name)
	if NPC.HasModifier(hero, mod_name) then return true end
	local key = type(mod_name) == "string" and mod_name:match("^modifier_item_dark_carnival_relic_(.+)$")
	return key ~= nil and fight.has_relic ~= nil and fight.has_relic(hero, key)
end
function hb.enemies_in(units, px, py, r)
	local n, score = 0, 0
	local r2 = r * r
	for i = 1, #units do
		local u = units[i]
		local dx, dy = u.x - px, u.y - py
		if dx * dx + dy * dy <= r2 then
			n = n + 1
			score = score + (u.weight or 1)
		end
	end
	return n, score
end
function hb.best_ally(hero, rng, mode, units)
	local hx, hy = origin(hero)
	local team = Entity.GetTeamNum(hero)
	local all_h = fight.heroes()
	local best, best_v = nil, -99999
	for i = 1, #all_h do
		local a = all_h[i]
		if a ~= hero and Entities.Contains(a) and Entity.IsAlive(a) and not Entity.IsDormant(a) and not (NPC.IsIllusion(a) or fight.is_double(a))
			and Entity.GetTeamNum(a) == team and not NPC.HasState(a, Enum.ModifierState.MODIFIER_STATE_OUT_OF_GAME) then
			local ax, ay = origin(a)
			local d = dist(hx, hy, ax, ay)
			if rng <= 0 or d <= rng then
				local ahp = Entity.GetHealth(a) / math.max(1, Entity.GetMaxHealth(a))
				if mode == "hurt" then
					local pressure = units and hb.enemies_in(units, ax, ay, 420) or 0
					local sc = (1.0 - ahp) * 100 - d * 0.003 + math.min(pressure, 3) * 2 + (ahp <= 0.30 and 15 or 0)
					if sc > best_v then best_v, best = sc, a end
				elseif mode == "mana" then
					local mxm = NPC.GetMaxMana(a) or 0
					if mxm > 0 then
						local amp = (NPC.GetMana(a) or 0) / mxm
						local sc = (1.0 - amp) * 100 - d * 0.01
						if sc > best_v then best_v, best = sc, a end
					end
				elseif mode == "frontline" then
					local near_n = units and hb.enemies_in(units, ax, ay, 420) or 0
					local sc = near_n * 10 + (1.0 - ahp) * 5 - d * 0.005
					if sc > best_v then best_v, best = sc, a end
				end
			end
		end
	end
	return best
end
hb.hero_forward = inv_hero_forward
function hb.reject(ab, ctx, why)
	ctx.rejected = ctx.rejected or {}
	ctx.reject_why = why
	ctx.rejected[ab] = true
	return false
end
function hb.model_turn(m, i, name)
	m.pick = m.want[i] and name or nil
	if m.pick then return true end
	local wait = m.held.wait or {}
	m.held.wait = wait
	local w = wait[i]
	if not w or m.t < w.last or m.t - w.last > 3 then
		w = {from = m.t}
		wait[i] = w
	end
	w.last = m.t
	return m.t - w.from >= 0.6
end

function hb.on_turn(ab, ctx, tgt)
	local m = ctx.mind
	if not m or m.own then return true end
	m.pick = nil
	local i = m.slot[((Ability.GetName(ab) or ""):gsub("_dc$", ""))]
	if not i or (ctx.hp or 1) < 0.5 or ctx.kiting or ctx.dodge_only or ctx.dodge_pending or ctx.exit_rush or ctx.free_window then return true end
	if tgt and ctx.hero and Entity.GetTeamNum(tgt) == Entity.GetTeamNum(ctx.hero) then return true end
	return hb.model_turn(m, i, m.names[i])
end
function hb.cast_nt(ab, ctx)
	if not hb.on_turn(ab, ctx) then return hb.reject(ab, ctx, "model wait") end
	if ctx.free_window and not fight.fits_before_dodge(ctx.hero, ab, ctx.free_window) then return hb.reject(ab, ctx) end
	local cp = Ability.GetCastPoint(ab, false) or Ability.GetCastPoint(ab, true) or 0
	local flags = hb.ab_beh(ab)
	if Ability.CastNoTarget(ab, false, ctx.push == true, true, ctx.tag) == false then return hb.reject(ab, ctx) end
	mark(ab)
	ctx.cast_name = Ability.GetName(ab)
	return true, cp, (cp <= 0.03 and has(flags, B_NO_TARGET) and not has(flags, 128))
end
function hb.cast_tgt(ab, tgt, ctx)
	if not (tgt and Entities.Contains(tgt)) then return hb.reject(ab, ctx, "ready check") end
	if not hb.on_turn(ab, ctx, tgt) then return hb.reject(ab, ctx, "model wait") end
	if not fight.target_ready(ctx, ab, tgt) then return hb.reject(ab, ctx, "ready check") end
	if not fight.cast_route_ok(ctx.tag, ab, Entity.GetAbsOrigin(tgt), ctx.issue and ctx.hero or nil) then return hb.reject(ab, ctx, "route") end
	if ctx.hero and tgt ~= ctx.hero and Entity.GetTeamNum(tgt) ~= Entity.GetTeamNum(ctx.hero) then
		if Entity.IsNPC(tgt) and (NPC.HasModifier(tgt, "modifier_dark_carnival_elite_shell_counterspell") or not fight.hittable(tgt)) then return hb.reject(ab, ctx, "ready check") end
		local r = hb.ab_range(ctx.hero, ab, 0)
		if r > 0 then
			local hx, hy = origin(ctx.hero)
			local tx, ty = origin(tgt)
			if dist(hx, hy, tx, ty) > math.max(r, 150) + 150 then return hb.reject(ab, ctx, "range") end
		end
	end
	local cp = Ability.GetCastPoint(ab, false) or Ability.GetCastPoint(ab, true) or 0
	local sent
	if ctx.issue then sent = ctx.issue(ab, tgt)
	else sent = Ability.CastTarget(ab, tgt, false, ctx.push == true, true, ctx.tag) end
	if sent == false then return hb.reject(ab, ctx, "game") end
	mark(ab)
	ctx.cast_name = Ability.GetName(ab)
	return true, cp, false
end

function hb.promised(a)
	return hb.has_mod(a, "modifier_oracle_false_promise_timer_dc") or hb.has_mod(a, "modifier_oracle_false_promise_timer")
		or hb.has_mod(a, "modifier_oracle_false_promise_dc") or hb.has_mod(a, "modifier_oracle_false_promise")
end
function hb.graved(a)
	return hb.has_mod(a, "modifier_dazzle_shallow_grave") or hb.has_mod(a, "modifier_dazzle_shallow_grave_dc")
end
function hb.observe_support(hero, t, key)
	local state = hb[key]
	if not state or state.owner ~= hero or t < state.t then
		state = {owner = hero, t = t, rows = {}}
		hb[key] = state
	elseif t - state.t < 0.09 then
		return state.rows
	end
	local rows = state.rows
	local team = Entity.GetTeamNum(hero)
	state.t = t
	local function observe(u)
		if not Entities.Contains(u) or not Entity.IsAlive(u) or Entity.IsDormant(u) or Entity.GetTeamNum(u) ~= team or NPC.IsIllusion(u)
			or NPC.HasState(u, Enum.ModifierState.MODIFIER_STATE_OUT_OF_GAME) then return end
		local x, y = origin(u)
		local hp, maxhp = Entity.GetHealth(u), math.max(1, Entity.GetMaxHealth(u))
		local id = Entity.GetIndex(u)
		local a = rows[id]
		if not a or a.unit ~= u or t - a.t > 0.85 then
			a = {unit = u, since = t, vx = 0, vy = 0, shield = a and a.unit == u and a.shield or nil}
			rows[id] = a
		elseif t > a.t then
			local dt = t - a.t
			local dx, dy = (x - a.x) / dt, (y - a.y) / dt
			if dx * dx + dy * dy > 800 * 800 then dx, dy = 0, 0 end
			a.vx, a.vy = dx * 0.68 + a.vx * 0.32, dy * 0.68 + a.vy * 0.32
			if hp < a.hp then a.since = t end
			local loss = a.hp / a.cap - hp / maxhp
			if loss >= 0.008 and a.cap == maxhp then
				a.damage = math.min(0.65, loss + ((a.hit and t - a.hit < 0.50) and a.damage * 0.75 or 0))
				a.hit = t
			end
		end
		a.x, a.y, a.t, a.hp, a.cap = x, y, t, hp, maxhp
	end
	observe(hero)
	if not fight.brawl then
		for _, u in ipairs(fight.heroes()) do
			if u ~= hero then observe(u) end
		end
	end
	for id, a in pairs(rows) do
		if a.t ~= t then rows[id] = nil end
	end
	return rows
end
function hb.support_rows(hero, ctx)
	if ctx.support_rows then return ctx.support_rows end
	local t = GameRules.GetGameTime()
	local hx, hy = origin(hero)
	local rows = {}
	for _, a in pairs(hb.observe_support(hero, t, ctx.issue and "soul_samples" or "support_samples")) do
		local u = a.unit
		if Entities.Contains(u) and Entity.IsAlive(u) and not Entity.IsDormant(u) and not NPC.IsIllusion(u)
			and not hb.has_mod(u, "modifier_arc_warden_tempest_double") and not hb.has_mod(u, "modifier_arc_warden_tempest_double_dc")
			and Entity.GetTeamNum(u) == Entity.GetTeamNum(hero) then
			local x, y = origin(u)
			local hp, cap = Entity.GetHealth(u), math.max(1, Entity.GetMaxHealth(u))
			local drop = a.hit and t - a.hit <= 0.48 and cap == a.cap and a.damage or 0
			rows[#rows + 1] = {unit = u, x = x, y = y, d = dist(hx, hy, x, y), hp = hp / cap, missing = cap - hp, drop = drop,
				near = hb.enemies_in(ctx.units, x, y, 480), id = Entity.GetIndex(u), calm = t - (a.since or t)}
		end
	end
	ctx.support_rows = rows
	return rows
end
function hb.ally_threat(hero, ctx, x, y, reach, fits)
	if not ctx.threats then
		ctx.threats = {}
		local hurt = {}
		for _, a in ipairs(hb.support_rows(hero, ctx)) do
			if a.unit ~= hero and (a.hp < 0.6 or NPC.IsStunned(a.unit)) then hurt[a.unit] = a end
		end
		if next(hurt) and NPC.GetAttackTarget then
			for _, u in ipairs(ctx.units) do
				local ok, target = pcall(NPC.GetAttackTarget, u.npc)
				local a = ok and target and hurt[target]
				if a and not u.immune then ctx.threats[#ctx.threats + 1] = {u = u, ally = a, score = 1 - a.hp + (u.big and 0.35 or 0)} end
			end
			table.sort(ctx.threats, function(p, q) return p.score > q.score end)
		end
	end
	for _, r in ipairs(ctx.threats) do
		if dist(x, y, r.u.x, r.u.y) <= reach and (not fits or fits(r.u)) then return r.u, r.ally end
	end
end
function hb.urgent_lethal(hero, ctx, rng, cloak, spell)
	local pick, best, deadline
	local dodge = spell and not fight.brawl and __require("assets.dc_dodger")
	for _, a in ipairs(hb.support_rows(hero, ctx)) do
		if a.d <= rng and not hb.graved(a.unit) and not hb.promised(a.unit) then
			local tti = dodge and dodge.lethal_impact and dodge.lethal_impact(a.unit, ctx.diff)
			if tti then
				if not deadline then
					local lag = 0.045
					if NetChannel and NetChannel.GetAvgLatency then
						local ok, v = pcall(NetChannel.GetAvgLatency, 0)
						if ok and type(v) == "number" and v >= 0 and v < 1 then lag = v end
					end
					deadline = fight.cast_delay(spell, 0.30) + lag
				end
				if tti >= deadline and (not best or 4 - tti > best) then pick, best = a.unit, 4 - tti end
			end
			local stunned = NPC.IsStunned(a.unit)
			local danger = a.near > 0 or a.drop >= 0.02 or (#ctx.units > 0 and stunned)
			local risk = a.hp - math.min(0.19, a.drop * 0.70)
			if (danger or (a.hp < 0.20 and #ctx.units > 0)) and (a.hp < 0.34 or risk < 0.27 or (cloak and a.near >= 3 and a.hp < 0.39)) then
				local sc = 1 - risk + math.min(3, a.near) * 0.04 + (stunned and 0.1 or 0)
				if not best or sc > best then pick, best = a.unit, sc end
			end
		end
	end
	return pick
end
function hb.future_hits(units, x, y, radius, delay)
	local n, score = 0, 0
	for _, u in ipairs(units) do
		if u.visible ~= false and not u.decoy and not u.attack_only and (u.hp or 1) > 0 then
			local dx, dy = u.x - x + (u.vx or 0) * delay, u.y - y + (u.vy or 0) * delay
			if dx * dx + dy * dy <= radius * radius then
				n, score = n + 1, score + (u.weight or 1)
			end
		end
	end
	return n, score
end
function hb.intercept(u, hx, hy, prep, speed, range)
	if not speed or speed <= 0 or not range or range <= 0 then return nil end
	return hb.icept(u, hx, hy, prep, speed, range)
end
function hb.magic_hit(hero, u, raw)
	local mr = NPC.GetMagicalArmorValue and NPC.GetMagicalArmorValue(u.npc)
	if type(mr) ~= "number" or mr > 1 or mr < -1 then mr = 0.25 end
	local amp = NPC.GetBaseSpellAmp and NPC.GetBaseSpellAmp(hero) or 0
	if math.abs(amp) > 1 then amp = amp / 100 end
	return math.floor(raw * math.max(0, 1 + amp) * (1 - mr))
end
function hb.barriers(npc, magic_only)
	if not NPC.GetBarriers then return 0 end
	local ok, bar = pcall(NPC.GetBarriers, npc)
	if not ok then return math.huge end
	local sum = 0
	for _, kind in ipairs(magic_only and {"magic", "all"} or {"physical", "magic", "all"}) do
		local b = type(bar) == "table" and bar[kind]
		sum = sum + (b and tonumber(b.current) or 0)
	end
	return sum
end
function hb.listed_damage(ab, keys)
	local v = special(ab, keys)
	if v > 0 then return v end
	local ok, d = pcall(Ability.GetDamage, ab)
	return ok and tonumber(d) or 0
end
fight.VOLLEY = {ground = true, around = true, line = true, unit = true}
fight.VOLLEY_KEYS = {"damage", "AbilityDamage", "ability_damage", "impact_damage", "strike_damage", "nova_damage", "hit_damage", "powershot_damage"}
function fight.spell_volley(hero, units, focus)
	local dealt, spent, mana = {}, 0, fight.order_mana(hero)
	local hx, hy = origin(hero)
	for _, ab in ipairs(fight.hero_spells(hero)) do
		local info = ready(hero, ab) and fight.spell_on(Ability.GetName(ab)) and fight.spell_info(ab)
		local cost = Ability.GetManaCost(ab) or 0
		local raw = info and fight.VOLLEY[info.kind] and cost <= mana and hb.listed_damage(ab, fight.VOLLEY_KEYS) or 0
		if raw > 0 then
			local around, spread = info.kind == "around", info.kind ~= "unit" and math.max(info.radius, info.width) or 0
			local cx, cy = around and hx or focus.x, around and hy or focus.y
			local hit = false
			if around or dist(hx, hy, cx, cy) <= info.range + spread then
				for _, u in ipairs(units) do
					if (u == focus and not around) or (spread > 0 and dist(cx, cy, u.x, u.y) <= spread) then
						dealt[u.npc] = (dealt[u.npc] or 0) + hb.magic_hit(hero, u, raw) * 0.8
						hit = true
					end
				end
			end
			if hit then mana, spent = mana - cost, spent + math.min(1, (info.delay or 0) + 0.1) end
		end
	end
	return dealt, spent
end
function fight.lifesteal(hero)
	local attack, spell = 0, 0
	for _, slot in ipairs({0, 1, 2, 3, 4, 5, 16}) do
		local it = NPC.GetItemByIndex(hero, slot)
		if it and Entities.Contains(it) then
			attack = attack + special(it, {"lifesteal_percent", "lifesteal_aura", "attack_lifesteal", "bonus_lifesteal", "lifesteal"})
			spell = spell + special(it, {"spell_lifesteal", "spell_lifesteal_aura", "bonus_spell_lifesteal"})
		end
	end
	return math.min(attack, 100) / 100, math.min(spell, 100) / 100
end
function hb.ahead(ctx, u, x, y, width, prep, speed, only)
	local hx, hy = origin(ctx.hero)
	local length = math.max(1, dist(hx, hy, x, y))
	local nx, ny = (x - hx) / length, (y - hy) / length
	local n = 0
	for _, v in ipairs(ctx.units) do
		if v.npc ~= u.npc and (not only or only(v)) then
			local dx, dy = v.x - hx, v.y - hy
			local lead = prep + math.max(0, dx * nx + dy * ny) / speed
			dx, dy = dx + (v.vx or 0) * lead, dy + (v.vy or 0) * lead
			local along = dx * nx + dy * ny
			if along > 0 and along < length and math.abs(dx * ny - dy * nx) <= width + (v.hull or 0) * 0.5 then n = n + 1 end
		end
	end
	return n
end
function hb.magic_finish(hero, u, raw, eta)
	local hp = u and u.npc and Entity.GetHealth(u.npc)
	if not hp or hp <= 0 or raw <= 0 or fight.expected_health(u, hp, GameRules.GetGameTime(), eta) <= 0 then return false end
	local need = math.max(hp, u.hp or 0) + math.max(0, NPC.GetHealthRegen and NPC.GetHealthRegen(u.npc) or 0) * eta
	local dealt = hb.magic_hit(hero, u, raw)
	return need <= dealt and need + hb.barriers(u.npc, true) <= dealt
end
