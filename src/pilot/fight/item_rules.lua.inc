local AUTO_ITEM_SKIP = {
	item_tpscroll = true, item_travel_boots = true, item_travel_boots_2 = true,
	item_power_treads = true, item_vambrace = true, item_dc_vambrace = true,
	item_quelling_blade = true, item_bfury = true, item_branches = true, item_ironwood_tree = true, item_dc_ironwood_tree = true,
	item_ward_observer = true, item_ward_sentry = true, item_ward_dispenser = true,
	item_smoke_of_deceit = true, item_dust = true, item_gem = true, item_rapier = true, item_aegis = true,
	item_tango = true, item_tango_single = true, item_shadow_amulet = true, item_radiance = true,
	item_force_staff = true, item_hurricane_pike = true, item_sphere = true,
	item_moon_shard = true, item_ultimate_scepter = true, item_ultimate_scepter_roshan = true, item_aghanims_shard = true, item_aghanims_shard_roshan = true,
	item_courier = true, item_flying_courier = true, item_tome_of_knowledge = true,
	item_helm_of_the_dominator = true, item_helm_of_the_overlord = true,
	item_ofrenda_shovel = true, item_ofrenda_pledge = true, item_dc_unknown_antique = true,
	item_dark_carnival_souvenir_activator = true,
}

local function item_charges(item)
	local ok, v = pcall(Entity.GetField, item, "m_iCurrentCharges")
	if ok and type(v) == "number" then return v end
	return 0
end

local function item_cd_len(item)
	if Ability.GetCooldownLength then
		local ok, v = pcall(Ability.GetCooldownLength, item)
		if ok and type(v) == "number" and v > 0 then return v end
	end
	return Ability.GetLevelSpecialValueFor(item, "AbilityCooldown", 1) or 0
end

local function item_is_active(item)
	if not item then return false end
	if Ability.IsPassive and Ability.IsPassive(item) then return false end
	if Ability.IsHidden and Ability.IsHidden(item) then return false end
	if Ability.IsActivated and not Ability.IsActivated(item) then return false end
	local beh = Ability.GetBehavior(item, true) or 0
	if has(beh, B_PASSIVE) or has(beh, B_HIDDEN) then return false end
	return true, beh
end

function fight.item_spec(item)
	if not item then return nil end
	local name = Ability.GetName(item)
	if not name or name == "" then return nil end
	local spec = fight.ITEMS[name]
	if spec then return spec, name end
	local idx = Entity.GetIndex(item)
	local now_c = os.clock()
	local ic = fight._ispec
	if ic then
		local hit = ic[idx]
		if hit and hit.name == name and now_c < hit.until_t then
			return hit.spec or nil, name
		end
	else
		ic = {}
		fight._ispec = ic
	end
	if AUTO_ITEM_SKIP[name] or name:find("^item_recipe_") or name:find("^item_dark_carnival_affix_")
		or name:find("^item_dark_carnival_relic_") or name:find("_tome$") then
		ic[idx] = {name = name, until_t = now_c + 2.0, spec = false}
		return nil, name
	end
	local active, beh = item_is_active(item)
	if not active or has(beh, B_TOGGLE) then
		ic[idx] = {name = name, until_t = now_c + 0.5, spec = false}
		return nil, name
	end
	if item_cd_len(item) < 3 then
		ic[idx] = {name = name, until_t = now_c + 0.5, spec = false}
		return nil, name
	end
	local res = false
	if has(beh, B_NO_TARGET) then
		res = {role = "buff", when = "danger", auto = true}
	elseif has(beh, B_POINT) and has(beh, B_AOE) then
		res = {role = "ground", when = "big", auto = true}
	end
	ic[idx] = {name = name, until_t = now_c + 0.5, spec = res}
	return res or nil, name
end

fight.ITEM_ACTIVE_ALIAS = {
	item_boots_of_bearing = {"modifier_item_boots_of_bearing_active", "modifier_item_ancient_janggo_active", "modifier_item_dc_boots_of_bearing_active"},
	item_bloodstone = {"modifier_item_bloodstone_active", "modifier_item_bloodstone_bloodpact"},
	item_pipe = {"modifier_item_pipe_barrier"},
	item_crimson_guard = {"modifier_item_crimson_guard_extra"},
	item_dc_vermillion_robe = {"modifier_item_dc_vermillion_robe_active", "modifier_item_dc_vermillion_robe_extra"},
	item_dc_arcanists_armor = {"modifier_item_dc_arcanists_armor_barrier"},
	item_satanic = {"modifier_item_satanic_unholy"},
	item_black_king_bar = {"modifier_black_king_bar_immune"},
	item_ghost = {"modifier_ghost_state"},
	item_mask_of_madness = {"modifier_item_mask_of_madness_berserk"},
	item_mjollnir = {"modifier_item_mjollnir_static", "modifier_item_mjollnir_static_charge"},
	item_slippers_of_the_abyss = {"modifier_item_slippers_of_the_abyss_berserk", "modifier_item_slippers_of_the_abyss_sprint"},
	item_blade_mail = {"modifier_item_blade_mail_reflect"},
	item_lotus_orb = {"modifier_item_lotus_orb_active"},
	item_glimmer_cape = {"modifier_item_glimmer_cape_fade"},
}
fight.ITEM_ACTIVE_ALIAS.item_dc_boots_of_bearing = fight.ITEM_ACTIVE_ALIAS.item_boots_of_bearing
fight.ITEM_ACTIVE_ALIAS.item_ancient_janggo = fight.ITEM_ACTIVE_ALIAS.item_boots_of_bearing
fight.ITEM_ACTIVE_ALIAS.item_dc_mjollnir = fight.ITEM_ACTIVE_ALIAS.item_mjollnir
fight.ITEM_ACTIVE_ALIAS.item_dc_slippers_of_the_abyss = fight.ITEM_ACTIVE_ALIAS.item_slippers_of_the_abyss

function fight.item_buff_active(owner, item)
	local name = item and Ability.GetName(item)
	if not owner or type(name) ~= "string" or not name:find("^item_") then return false end
	local spec = fight.ITEMS[name]
	if spec and spec.skip_mod and NPC.HasModifier(owner, spec.skip_mod) then return true end
	local aliases = fight.ITEM_ACTIVE_ALIAS[name]
	if spec and spec.role ~= "self" and spec.role ~= "buff" and spec.role ~= "heal" and not aliases then return false end
	if NPC.HasModifier(owner, "modifier_" .. name .. "_active") then return true end
	if aliases then
		for i = 1, #aliases do
			if NPC.HasModifier(owner, aliases[i]) then return true end
		end
	end
	if not (NPC.GetModifiers and Modifier and Modifier.GetAbility and Modifier.GetDuration) then return false end
	local now = GameRules.GetGameTime()
	local buf = fight._ibuf
	if not buf or buf.t ~= now then
		buf = {t = now}
		fight._ibuf = buf
	end
	local oid = Entity.GetIndex(owner)
	local snap = buf[oid]
	if not snap then
		snap = {ids = {}}
		buf[oid] = snap
		for _, mod in ipairs(NPC.GetModifiers(owner) or {}) do
			local ok, duration = pcall(Modifier.GetDuration, mod)
			if ok and type(duration) == "number" and duration > 0 then
				local mn = Modifier.GetName(mod) or ""
				if not (mn:find("cooldown", 1, true) or mn:find("_aura", 1, true) or mn:find("_debuff", 1, true)) then
					local valid, source = pcall(Modifier.GetAbility, mod)
					if valid and source then
						local named, id = pcall(Ability.GetName, source)
						if named and id then snap.ids[id] = true end
					end
				end
			end
		end
	end
	return snap.ids[name] == true
end
__require("assets.dc_shared").item_buff_active = fight.item_buff_active

function fight.need_bloodstone(hero, units)
	local hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
	if hp <= 0 or hp > 0.60 then return false end
	local x, y = origin(hero)
	local reach = hp <= 0.35 and 750 or 520
	for _, u in ipairs(units) do
		if u.visible ~= false and not (u.decoy or u.immune or u.attack_only) and (u.hp or 1) > 0 and dist(x, y, u.x, u.y) <= reach
			and u.npc and Entity.IsAlive(u.npc) and not NPC.HasState(u.npc, INVULNERABLE) and not NPC.HasState(u.npc, OUT_OF_GAME) then
			return true
		end
	end
	return false
end

function fight.can_berserk(hero, ctx)
	if ctx.kiting or ctx.trapped or ctx.exit_rush or ctx.skip_solar or ctx.dodge_only or ctx.dodge_pending or ctx.last_hit
		or (ctx.wave_left and ctx.wave_left <= 7) or (ctx.hp or 0) < 0.58 or NPC.IsStunned(hero)
		or NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_DISARMED)
		or NPC.HasModifier(hero, "modifier_item_mask_of_madness_berserk") then return false end
	local unit = NPC.GetUnitName(hero) or ""
	if unit:find("venomancer", 1, true) or unit:find("snapfire", 1, true) or unit:find("largo", 1, true)
		or unit:find("crystal_maiden", 1, true) then return false end
	local hx, hy = origin(hero)
	local danger = ctx.danger_fn or __require("assets.dc_shared").danger_at
	if danger and (danger(hx, hy) or 0) > 0 then return false end
	local range = (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus(hero) or 0)
	local dmg = math.max(1, attack_damage(hero))
	local pressure, viable, heavy = 0, 0, false
	for _, u in ipairs(ctx.units) do
		if u.visible ~= false and not u.decoy and not u.attack_only and not u.prio_destroy and (u.hp or 0) > 0 then
			local dx, dy = u.x - hx, u.y - hy
			local d2 = dx * dx + dy * dy
			if d2 < 148225 then
				pressure = pressure + 1
				if pressure >= 5 or (pressure >= 3 and ctx.hp < 0.76) then return false end
			end
			local reach = range + math.min(70, u.hull or 0)
			if d2 <= reach * reach and (dx + 0.32 * (u.vx or 0)) ^ 2 + (dy + 0.32 * (u.vy or 0)) ^ 2 <= (reach + 22) ^ 2
				and u.npc and Entity.IsAlive(u.npc) then
				viable = viable + 1
				if (u.hits_to_kill or u.hp / dmg) >= 3 then heavy = true end
			end
		end
	end
	if not heavy and viable < 2 then return false end
	if unit:find("spirit_breaker", 1, true) then
		if NPC.HasModifier(hero, "modifier_spirit_breaker_charge_of_darkness")
			or NPC.HasModifier(hero, "modifier_spirit_breaker_charge_of_darkness_dc") then return false end
		for _, key in ipairs({"spirit_breaker_bulldoze", "spirit_breaker_nether_strike"}) do
			local ab = NPC.GetAbility(hero, key .. "_dc") or NPC.GetAbility(hero, key)
			if ab and Ability.GetLevel(ab) > 0 and (Ability.GetCooldown(ab) or 0) < 5.9
				and (NPC.GetMana(hero) or 0) >= (Ability.GetManaCost(ab) or 0) then return false end
		end
	end
	local function unused(key, soon)
		local ab = NPC.GetAbility(hero, key .. "_dc") or NPC.GetAbility(hero, key)
		return ab and (Ability.GetLevel(ab) or 0) > 0 and not Ability.IsHidden(ab) and Ability.IsActivated(ab) ~= false
			and not has(Ability.GetBehavior(ab) or 0, B_PASSIVE) and (Ability.GetCooldown(ab) or 0) <= soon
			and (NPC.GetMana(hero) or 0) >= (Ability.GetManaCost(ab) or 0)
	end
	if unit:find("muerta", 1, true) and unused("muerta_pierce_the_veil", 5.9) then return false end
	if unit:find("sniper", 1, true) then
		for _, key in ipairs({"sniper_take_aim", "sniper_shrapnel", "sniper_assassinate", "sniper_headshot"}) do
			if unused(key, 0) then
				local t, w = GameRules.GetGameTime(), fight.berserk_wait
				if not w or w.hero ~= hero or t < w.t or t - w.t > 12 then
					w = {hero = hero, t = t}
					fight.berserk_wait = w
				end
				if t - w.t < 5 then return false end
			end
		end
	end
	return true
end

function fight.safe_moving_item(item, name, spec, beh)
	if not has(beh, B_NO_TARGET) or has(beh, B_UNIT) or has(beh, B_POINT) or has(beh, 128) then return false end
	if not has(beh, 2048) and (Ability.GetCastPoint and Ability.GetCastPoint(item) or 0) > 0 then return false end
	if spec.role == "heal" or spec.when == "sprint" or spec.role == "aoe" then return true end
	if name == "item_mask_of_madness" or name == "item_dc_mask_of_madness" or name == "item_satanic" or name == "item_dc_satanic"
		or name == "item_mjollnir" or name == "item_dc_mjollnir"
		or name == "item_flicker" or name == "item_dc_explosive_spring" then return false end
	if spec.role ~= "buff" then return false end
	return spec.when == "team_hurt" or spec.when == "hurt" or spec.when == "bloodstone"
		or spec.when == "chase" or spec.when == "danger" or spec.when == "close_danger"
end

local function gate(spec, ctx, target, item)
	if spec.skip_mod and NPC.HasModifier(ctx.hero, spec.skip_mod) then return false end
	local drain_nm = item and Ability.GetName(item)
	if (drain_nm == "item_satanic" or drain_nm == "item_dc_satanic" or drain_nm == "item_mask_of_madness" or drain_nm == "item_dc_mask_of_madness")
		and not fight.can_drain(ctx.hero, ctx.units) then return false end
	if spec.min_cd and item and item_cd_len(item) < spec.min_cd then return false end
	local ch = spec.charges and item and item_charges(item) or nil
	local when = spec.when
	if when == "bloodstone" then return fight.need_bloodstone(ctx.hero, ctx.units) end
	if when == "necronomicon" then
		local hx, hy = origin(ctx.hero)
		local count = 0
		for _, u in ipairs(ctx.units) do
			local d = dist(hx, hy, u.x, u.y)
			if u.visible ~= false and not u.decoy and not u.attack_only and not u.prio_destroy and d <= 1050 then
				if u.big or u.hero or (ctx.hp < 0.55 and d <= 550) then return true end
				count = count + 1
				if count >= 2 then return true end
			end
		end
		return false
	end
	if when == "always" then return true end
	if when == "wand" then
		if not ch or ch <= 0 then return false end
		if ctx.hp < 0.38 and ch >= 2 then return true end
		return ch >= spec.charges and (ctx.hp < 0.70 or ctx.mana < 0.38)
	end
	if ch ~= nil and ch < spec.charges then return false end
	if when == "big" then return ctx.big end
	if when == "danger" then
		if ctx.big or ctx.hp < 0.78 then return true end
		local ahp = ally_stats(ctx)
		if ahp < 0.74 then return true end
		local hx, hy = origin(ctx.hero)
		local cnt = 0
		for _, u in ipairs(ctx.units) do
			if dist(hx, hy, u.x, u.y) <= 880 then
				cnt = cnt + 1
				if cnt >= 2 then return true end
			end
		end
		return false
	end
	if when == "close_danger" then
		local hx, hy = origin(ctx.hero)
		local cnt = 0
		for _, u in ipairs(ctx.units) do
			local ud = dist(hx, hy, u.x, u.y)
			if ud <= 560 then
				if u.big or u.hero or ctx.hp < 0.78 then return true end
				cnt = cnt + 1
				if cnt >= 2 then return true end
			end
		end
		return false
	end
	if when == "sustain_hp" then
		if ctx.hp < ((#ctx.units > 0) and 0.85 or 0.80) then return true end
		local ahp = ally_stats(ctx)
		return ahp < 0.72
	end
	if when == "team_hurt" then
		if ctx.hp < 0.72 then return true end
		local ahp = ally_stats(ctx)
		return ahp < 0.68
	end
	if when == "team_mana" then
		if ctx.mana < 0.62 then return true end
		local _, amp = ally_stats(ctx)
		return amp < 0.50
	end
	if when == "soul_mana" then
		return ctx.mana < 0.52 and ctx.hp > 0.38
	end
	if when == "hurt" then return ctx.hp < 0.62 end
	if when == "low_hp" then return ctx.hp < 0.36 end
	if when == "ooc_hurt" then return ctx.hp < 0.60 and #ctx.units == 0 end
	if when == "ooc_mana" then return ctx.mana < 0.48 and #ctx.units == 0 end
	if when == "mana" then return ctx.mana < 0.48 end
	if when == "hero" then return target ~= nil and target.hero end
	if when == "chase" then
		if ctx.dodge_only and spec.role == "buff" then return true end
		local hx, hy = origin(ctx.hero)
		return target ~= nil and dist(hx, hy, target.x, target.y) > fighting_range(ctx)
	end
	return true
end

