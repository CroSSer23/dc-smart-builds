local function leaves_ult_mana(hero, ability, ctx)
	if not ctx.big then return true end
	for i = 0, 15 do
		local ult = NPC.GetAbilityByIndex(hero, i)
		if ult and ult ~= ability and fight.is_ab(ult) and Entities.Contains(ult)
			and Ability.IsUltimate(ult) and Ability.GetLevel(ult) > 0 and not Ability.IsHidden(ult) and Ability.GetCooldown(ult) < 3
			and (not Ability.IsActivated or Ability.IsActivated(ult) ~= false)
			and (not ctx.enabled or ctx.enabled(ult)) then
			if fight.order_mana(hero, ctx) - (Ability.GetManaCost(ability) or 0) < (Ability.GetManaCost(ult) or 0) then return false end
		end
	end
	return true
end

local function fighting_range(ctx)
	return NPC.GetAttackRange(ctx.hero) + NPC.GetAttackRangeBonus(ctx.hero) + 250
end

local function spell_worth(ability, ctx, score, burn)
	if clone_spell(ability) then return true end
	if precious(ability) and not precious_ok(ctx) then return false end
	if burn <= 0 then return false end
	return leaves_ult_mana(ctx.hero, ability, ctx)
end

function fight.is_double(u)
	return NPC.HasModifier(u, "modifier_arc_warden_tempest_double") or NPC.HasModifier(u, "modifier_arc_warden_tempest_double_dc")
end

local function ally_stats(ctx)
	if ctx._ally_done then return ctx._ally_hp, ctx._ally_mana, ctx._ally_unit end
	ctx._ally_done = true
	local hero = ctx.hero
	local hx, hy = origin(hero)
	local min_hp, min_mp, hurt_u = 1, 1, nil
	local team = Entity.GetTeamNum(hero)
	local near = Heroes.InRadius(Vector(hx, hy, 0), 1150, team, Enum.TeamType.TEAM_FRIEND, true, true)
	for _, u in ipairs(near or {}) do
		if u ~= hero and Entity.IsAlive(u) and not NPC.IsIllusion(u) and not fight.is_double(u) then
			local uhp = Entity.GetHealth(u) / math.max(1, Entity.GetMaxHealth(u))
			if uhp < min_hp then min_hp, hurt_u = uhp, u end
			local mxm = NPC.GetMaxMana(u)
			if mxm and mxm > 0 then
				local ump = NPC.GetMana(u) / mxm
				if ump < min_mp then min_mp = ump end
			end
		end
	end
	ctx._ally_hp, ctx._ally_mana, ctx._ally_unit = min_hp, min_mp, hurt_u
	return min_hp, min_mp, hurt_u
end

local shell_mem = {self_at = -99, ally = {}, last_seen = 0}

fight.GENERIC_BLOCK = {
	snapfire_scatterblast = true, snapfire_scatterblast_dc = true, snapfire_mortimer_kisses = true, snapfire_mortimer_kisses_dc = true,
	mars_gods_rebuke = true, mars_gods_rebuke_dc = true, shredder_whirling_death = true, shredder_whirling_death_dc = true,
	sniper_shrapnel = true, sniper_shrapnel_dc = true, sniper_assassinate = true, sniper_assassinate_dc = true,
	crystal_maiden_freezing_field = true, crystal_maiden_freezing_field_dc = true, crystal_maiden_brilliance_aura_dc = true,
	axe_counter_helix = true, axe_counter_helix_dc = true,
	legion_commander_overwhelming_odds = true, legion_commander_overwhelming_odds_dc = true,
	legion_commander_press_the_attack = true, legion_commander_press_the_attack_dc = true,
	legion_commander_gladiators_unite = true, legion_commander_gladiators_unite_dc = true, legion_commander_duel = true,
	shredder_chakram = true, shredder_chakram_2 = true, shredder_twisted_chakram = true,
}

local function target_cast(ability, tgt, ctx, skip_route)
	if not skip_route and not fight.cast_route_ok(ctx.tag, ability, Entity.GetAbsOrigin(tgt)) then return false end
	if fight.target_order(ctx, ability, tgt) == false then return false end
	mark(ability)
	return true
end

function fight.cast_spell(ability, ctx)
	if ctx.rejected and ctx.rejected[ability] then return false end
	if ctx._kite_miss and ctx._kite_miss[ability] and ctx.tag == "dc_selfplay"
		and ctx.kiting == true and not ctx.dodge_only then return false end
	local hero = ctx.hero
	if not ready(hero, ability, ctx) or NPC.HasState(hero, SILENCED) or #ctx.units == 0 then return false end

	if (ctx.boss_fight or ctx.free_window) and not fight.cast_window(ability, ctx) then return false end
	local blk = ctx.tag == "dc_selfplay" and fight.ab_block and fight.ab_block[Entity.GetIndex(ability)]
	if blk and blk > GameRules.GetGameTime() and blk - GameRules.GetGameTime() <= 3 then return false end
	if ctx.dodge_only then
		local name = Ability.GetName(ability) or ""
		if name == "ursa_earthshock" or name == "ursa_earthshock_dc" then return false end
		if ctx.tag == "dc_selfplay" and fight.opt_on("dc_brain_only_ui") and (fight.managed_spell(name) or (fight.hb_owned ~= nil and fight.hb_owned[name] == true)) then return false end
	end
	if ctx.tag == "dc_selfplay" and (Ability.GetName(ability) or ""):find("^largo_") then return false end
	if (Ability.GetName(ability) or ""):find("^kunkka_") and (fight.managed_spell(Ability.GetName(ability)) or (fight.kk_ship_pending and fight.kk_ship_pending(hero, ctx.tag))
		or ((Ability.GetName(ability) or ""):find("^kunkka_tidal_wave") and fight.kk_wave_blocked and fight.kk_wave_blocked(hero))) then return false end
	local ab_nm_chk = Ability.GetName(ability) or ""
	if ctx.tag == "dc_selfplay" and (fight.managed_spell(ab_nm_chk) or fight.hold_damage(ability, ctx)) then return false end
	if fight.ward_hold(ability, ctx) then return false end
	if ctx.tag == "dc_selfplay" and (ab_nm_chk:match("^snapfire_firesnap_cookie") or ab_nm_chk:match("^snapfire_lil_shredder")) then return false end
	if fight.GENERIC_BLOCK[ab_nm_chk] then return false end
	local info = fight.spell_info(ability)
	if not info and Ability.IsUltimate(ability) then
		local b = (Ability.GetBehavior and (Ability.GetBehavior(ability, true) or Ability.GetBehavior(ability, false))) or 0
		local team = (Ability.GetTargetTeam and Ability.GetTargetTeam(ability)) or 0
		local base = {radius = 300, width = 0, length = 0, speed = 0,
			delay = fight.cast_delay(ability, 0),
			range = (Ability.GetCastRange and Ability.GetCastRange(ability)) or 0}
		if has(b, B_UNIT) then
			base.kind = has(team, TEAM_ENEMY_BIT) and "unit" or "self"
		elseif has(b, B_NO_TARGET) then
			base.kind = "around"
		elseif has(b, B_POINT) then
			base.kind = "ground"
		end
		if base.kind then
			log("ult fallback:", Ability.GetName(ability), "=>", base.kind)
			info = base
		end
	end
	if not info then return false end
	local keep_nm = ab_nm_chk
	if ctx.max_cast_point and (info.delay or 0) > ctx.max_cast_point then return false end
	local hx, hy = origin(hero)
	local range = info.range + NPC.GetCastRangeBonus(hero)
	local strict_unit = ctx.strict_unit_range == true and ctx.tag == "dc_selfplay" and ctx.kiting == true and info.range > 0
	local units = ctx.units

	if info.kind == "save" then
		local ab_nm = (Ability.GetName(ability) or ""):lower()
		local beh = Ability.GetBehavior(ability, false) or Ability.GetBehavior(ability) or 0
		local near = fight.nearest(hx, hy, units)
		local near_d = near and dist(hx, hy, near.x, near.y) or 99999
		local ahp, _, au = ally_stats(ctx)
		if has(beh, B_TOGGLE) then
			local is_on = Ability.GetToggleState(ability)
			if (not is_on and ctx.mana >= 0.12 and (ctx.hp < 0.72 or (au and ahp < 0.72)))
				or (is_on and ((ctx.hp > 0.92 and ahp > 0.90) or ctx.mana < 0.08)) then
				if Ability.Toggle(ability, false, ctx.push == true, true, ctx.tag) == false then return false end
				mark(ability)
				return true
			end
			return false
		elseif has(beh, B_NO_TARGET) and not has(beh, B_UNIT) then
			local ok_cast
			if ab_nm:find("time_lapse", 1, true) then
				ok_cast = ctx.hp <= 0.36 and near_d <= 950
			elseif ab_nm:find("shadow_dance", 1, true) then
				ok_cast = near_d <= 950 and (ctx.hp <= 0.45 or (ctx.big and ctx.hp <= 0.60 and near_d <= 450))
			elseif ab_nm:find("windrun", 1, true) then
				ok_cast = near_d <= 950 and (ctx.hp <= 0.68 or ctx.kiting or near_d <= 380)
			elseif ab_nm:find("resonant_pulse", 1, true) then
				ok_cast = near_d <= 520 and (ctx.hp <= 0.78 or #units >= 2 or ctx.big)
			elseif ab_nm:find("blade_fury", 1, true) then
				ok_cast = not NPC.HasState(hero, MAGIC_IMMUNE)
					and ((ctx.hp <= 0.45 and near_d <= 950) or (near_d <= 280 and (#units >= 3 or ctx.big)))
				if not ok_cast and info.radius > 0 then
					local bf_score, bf_hits = circle_score(units, hx, hy, info.radius, info.delay)
					ok_cast = worth(bf_score, bf_hits, ctx, ability)
						and spell_worth(ability, ctx, bf_score, hp_in(units, function(u) return dist(hx, hy, u.x, u.y) <= info.radius end, hero))
				end
			else
				ok_cast = near_d <= 950 and (ctx.hp <= 0.48 or (ctx.big and near_d <= 650))
			end
			if not ok_cast or Ability.CastNoTarget(ability, false, ctx.push == true, true, ctx.tag) == false then return false end
			mark(ability)
			return true
		elseif has(beh, B_POINT) and not has(beh, B_UNIT) then
			if ab_nm:find("solar_guardian", 1, true) then return fight.solar_guardian(hero, ability, ctx) == true end
			if ctx.dodge_only or ctx.kiting then return false end
			if ctx.hp <= 0.58 and near_d <= 950 then return cast_point(ability, hx, hy, ctx) end
			if au and ahp <= 0.55 then
				local ap = Entity.GetAbsOrigin(au)
				if range <= 0 or dist(hx, hy, ap.x, ap.y) <= range + 60 then return cast_point(ability, ap.x, ap.y, ctx) end
			end
			return false
		end
		local hard_save = ab_nm:find("shallow_grave", 1, true) or ab_nm:find("false_promise", 1, true)
		local cold = ab_nm:find("cold_embrace", 1, true) ~= nil
		if hard_save and ctx.tag == "dc_selfplay" and not ctx.dodge_only then return false end
		local strong = hard_save or cold
		local wave = ab_nm:find("shadow_wave", 1, true) ~= nil
		local self_thr = strong and 0.32 or (wave and 0.68 or 0.62)
		local ally_thr = strong and 0.32 or (wave and 0.65 or 0.58)
		if hard_save and au and fight.save_protected(au) then au = nil end
		local function send(tgt)
			return target_cast(ability, tgt, ctx, tgt == hero)
		end
		if ab_nm:find("bodyguard", 1, true) then
			if au then
				local ap = Entity.GetAbsOrigin(au)
				if (range <= 0 or dist(hx, hy, ap.x, ap.y) <= range + 60) and (ahp <= 0.78 or ctx.big) then return send(au) end
			end
			if ctx.hp <= self_thr and near_d <= 950 then return send(hero) end
			return false
		end
		if (ctx.hp <= self_thr or (ab_nm:find("surge", 1, true) and ctx.kiting)) and near_d <= 950
			and not (hard_save and fight.save_protected(hero)) then
			return send(hero)
		end
		if au and ahp <= ally_thr then
			local ap = Entity.GetAbsOrigin(au)
			if range <= 0 or dist(hx, hy, ap.x, ap.y) <= range + 80 then return send(au) end
		end
		return false
	elseif info.kind == "chakra" then
		local self_need = ctx.mana < 0.78
		if not self_need and keep_nm:find("chakra_magic", 1, true) then
			for i = 0, 5 do
				local oab = NPC.GetAbilityByIndex(hero, i)
				if oab and oab ~= ability and Ability.GetLevel(oab) > 0 and not Ability.IsHidden(oab) then
					local ocd = Ability.GetCooldown(oab) or 0
					if ocd > 1.5 and not Ability.IsUltimate(oab) then self_need = true; break end
				end
			end
		end
		local tgt = self_need and hero or nil
		if not tgt then
			local team = Entity.GetTeamNum(hero)
			local ok_r, allies = pcall(Heroes.InRadius, Vector(hx, hy, 0), math.max(range, 900) + 60, team, Enum.TeamType.TEAM_FRIEND, true, true)
			local best_mp = 0.55
			if ok_r and type(allies) == "table" then
				for _, a in ipairs(allies) do
					if a ~= hero and Entity.IsAlive(a) and not NPC.IsIllusion(a) and not fight.is_double(a) then
						local mx = NPC.GetMaxMana(a) or 0
						if mx > 0 then
							local mp = (NPC.GetMana(a) or 0) / mx
							if mp < best_mp then best_mp, tgt = mp, a end
						end
					end
				end
			end
		end
		if not tgt then return false end
		return target_cast(ability, tgt, ctx)
	elseif info.kind == "edict" then
		local tteam = (Ability.GetTargetTeam and Ability.GetTargetTeam(ability)) or 0
		if has(tteam, 1) and not has(tteam, TEAM_ENEMY_BIT) then
			local ahp, _, au = ally_stats(ctx)
			local near = fight.nearest(hx, hy, units)
			local near_d = near and dist(hx, hy, near.x, near.y) or 99999
			local tgt
			if au and ahp < 0.72 and ahp <= ctx.hp + 0.08 then
				local ap = Entity.GetAbsOrigin(au)
				if range <= 0 or dist(hx, hy, ap.x, ap.y) <= range + 60 then tgt = au end
			end
			if not tgt and (ctx.hp < 0.74 or (near_d <= 480 and (ctx.big or #units >= 2))) then tgt = hero end
			if not tgt then return false end
			return target_cast(ability, tgt, ctx)
		end
		local u = fight.best_unit(hx, hy, units, strict_unit and range or math.max(range, 850), 0, ctx.focus, true, strict_unit)
		if not u or not (u.big or u.hero or u.hp > 600) then return false end
		return target_cast(ability, u.npc, ctx)
	elseif info.kind == "flames" then
		local team = Entity.GetTeamNum(hero)
		local ok_r, allies = pcall(Heroes.InRadius, Vector(hx, hy, 0), math.max(range, 850) + 60, team, Enum.TeamType.TEAM_FRIEND, true, true)
		local heal_t, heal_p = nil, 0.45
		if ok_r and type(allies) == "table" then
			for _, a in ipairs(allies) do
				if Entity.IsAlive(a) and not NPC.IsIllusion(a) and not fight.is_double(a) then
					local ahp = Entity.GetHealth(a) / math.max(1, Entity.GetMaxHealth(a))
					if NPC.HasModifier(a, "modifier_oracle_false_promise") or NPC.HasModifier(a, "modifier_oracle_false_promise_timer") or NPC.HasModifier(a, "modifier_oracle_false_promise_dc") or NPC.HasModifier(a, "modifier_oracle_false_promise_timer_dc") then
						heal_t = a; break
					elseif ahp < heal_p and (NPC.HasModifier(a, "modifier_oracle_fates_edict")
						or NPC.HasModifier(a, "modifier_oracle_fates_edict_dc")
						or Entity.GetHealth(a) > 2 * special(ability, {"damage"})) then
						heal_p, heal_t = ahp, a
					end
				end
			end
		end
		if heal_t then return target_cast(ability, heal_t, ctx) end
		local u = fight.best_unit(hx, hy, units, strict_unit and range or math.max(range, 850), 0, ctx.focus, true, strict_unit)
		if not u then return false end
		return target_cast(ability, u.npc, ctx)
	elseif info.kind == "shell" then
		local t = GameRules.GetGameTime()
		if (shell_mem.last_seen or 0) > t + 30 then shell_mem.self_at, shell_mem.ally = -99, {} end
		shell_mem.last_seen = t
		local shell_cd = info.shell_cd or 18
		local function enemies_around(px, py)
			local n = 0
			for _, u in ipairs(units) do
				if dist(px, py, u.x, u.y) <= 340 then n = n + 1 end
			end
			return n
		end
		local best, best_n = nil, -1
		if (t - (shell_mem.self_at or -99)) >= shell_cd then
			best, best_n = hero, enemies_around(hx, hy)
		end
		local team = Entity.GetTeamNum(hero)
		local ok_r, allies = pcall(Heroes.InRadius, Vector(hx, hy, 0), math.max(range, 820), team, Enum.TeamType.TEAM_FRIEND, true, true)
		if ok_r and type(allies) == "table" then
			for _, a in ipairs(allies) do
				if a ~= hero and Entity.IsAlive(a) and not NPC.IsIllusion(a) then
					local ai = Entity.GetIndex(a)
					if (t - (shell_mem.ally[ai] or -99)) >= shell_cd then
						local ap = Entity.GetAbsOrigin(a)
						local n = enemies_around(ap.x, ap.y)
						if n > best_n then best, best_n = a, n end
					end
				end
			end
		end
		if not best or (shell_cd <= 10 and best_n <= 0 and not ctx.big) then return false end
		if not target_cast(ability, best, ctx) then return false end
		if best == hero then
			shell_mem.self_at = t
		else
			shell_mem.ally[Entity.GetIndex(best)] = t
			for k, v in pairs(shell_mem.ally) do if t - v > 30 then shell_mem.ally[k] = nil end end
		end
		return true
	elseif info.kind == "toggle" then
		if Ability.GetToggleState(ability) then return false end
		if Ability.Toggle(ability, false, ctx.push == true, true, ctx.tag) == false then return false end
		mark(ability)
		return true
	elseif info.kind == "buff" or info.kind == "self" then
		local near = fight.nearest(hx, hy, units)
		local reach = math.max(fighting_range(ctx), range, (ctx.kiting or ctx.caster) and 920 or 650)
		if not near or dist(hx, hy, near.x, near.y) > reach then return false end
		local burn = hp_in(units, function(u) return dist(hx, hy, u.x, u.y) <= math.max(920, reach) end, hero)
		local need_n = (clone_spell(ability) or ctx.kiting or ctx.hp < 0.65 or (ctx.caster and ctx.mana >= 0.4)) and 1 or 2
		if not (ctx.big or #units >= need_n) or not spell_worth(ability, ctx, near.weight, burn) then return false end
		if info.kind == "self" then
			local tgt = hero
			local ahp, _, au = ally_stats(ctx)
			local kiss = (Ability.GetName(ability) or ""):find("snakekiss", 1, true) ~= nil
			if au then
				local ap = Entity.GetAbsOrigin(au)
				local d = dist(hx, hy, ap.x, ap.y)
				if ((ahp < 0.60 and ctx.hp > ahp + 0.25) or (kiss and ahp < ctx.hp and ahp < 0.65)) and (range <= 0 or d <= range + 80) then tgt = au end
			end
			if kiss then
				local thp = tgt == hero and ctx.hp or ahp
				if thp >= 0.65 or (tgt == hero and thp >= 0.30 and NPC.HasModifier(hero, "modifier_item_bloodstone_active")) then return false end
			end
			return target_cast(ability, tgt, ctx)
		end
		if Ability.CastNoTarget(ability, false, ctx.push == true, true, ctx.tag) == false then return false end
		mark(ability)
		return true
	elseif info.kind == "around" then
		if info.radius > 0 and info.radius <= 500
			and fight.contact_targets(ability, units, hx, hy, info.radius) == 0 then return false end
		local ab_nm = (Ability.GetName(ability) or ""):lower()
		if ab_nm:find("freezing_field", 1, true) and ctx.hp < 0.34 and not NPC.HasState(hero, MAGIC_IMMUNE) then
			return false
		end
		local score, hits = circle_score(units, hx, hy, info.radius, info.delay)
		local burn = hp_in(units, function(u) return dist(hx, hy, u.x, u.y) <= info.radius end, hero)
		if not worth(score, hits, ctx, ability) or not spell_worth(ability, ctx, score, burn) then return false end
		if Ability.CastNoTarget(ability, false, ctx.push == true, true, ctx.tag) == false then return false end
		mark(ability)
		return true
	elseif info.kind == "unit" then
		local u = fight.best_unit(hx, hy, units, strict_unit and range or math.max(range, 150), info.radius, not (precious(ability) and info.radius > 0) and ctx.focus or nil, true, strict_unit)
		local bu = ctx.boss_fight and precious(ability) and ctx.boss_u
		if bu and not bu.immune and not bu.cs and fight.boss_available(bu) and dist(hx, hy, bu.x, bu.y) <= math.max(range, 150) + 50 then u = bu end
		if not u or not fight.target_ready(ctx, ability, u.npc) then return false end
		if dist(hx, hy, u.x, u.y) > math.max(range, 150) + 150 then return false end
		local area_score, area_hits = 0, 0
		if info.radius > 0 then area_score, area_hits = circle_score(units, u.x, u.y, info.radius, 0) end
		if precious(ability) and not u.big and not u.hero and (area_hits or 0) < 4 and (u.hp or 0) < attack_damage(hero) * 2.5 then
			return false
		end
		local score, burn = u.weight, hp_in({u}, function() return true end, hero)
		if info.radius > 0 then
			score = area_score
			burn = hp_in(units, function(o) return dist(u.x, u.y, o.x, o.y) <= info.radius end, hero)
		end
		if not spell_worth(ability, ctx, score, burn) then return false end
		return target_cast(ability, u.npc, ctx)
	elseif info.kind == "ground" then
		local radius = math.max(info.radius, 150)
		local x, y, score, hits = fight.best_circle(hx, hy, units, radius, math.max(range, 200), info.delay, ctx.focus)
		if not x or not worth(score, hits, ctx, ability) then return false end
		local burn = hp_in(units, function(u) return dist(x, y, u.x, u.y) <= radius end, hero)
		if not single_ok_spell(ability) and not spell_worth(ability, ctx, score, burn) then return false end
		if single_ok_spell(ability) and not leaves_ult_mana(hero, ability, ctx) then return false end
		return cast_point(ability, x, y, ctx)
	elseif info.kind == "line" then
		local x, y, score, hits = fight.best_line(hx, hy, units, info.width, info.length, info.speed, info.delay, ctx.focus)
		if not x or not worth(score, hits, ctx, ability) then return false end
		if not spell_worth(ability, ctx, score, math.huge) then return false end
		return cast_point(ability, x, y, ctx)
	elseif info.kind == "self_point" then
		local near = fight.nearest(hx, hy, units)
		if not near or dist(hx, hy, near.x, near.y) > math.max(fighting_range(ctx), 950) then return false end
		local ab_nm = (Ability.GetName(ability) or ""):lower()
		if ab_nm:find("magnetic_field", 1, true) then return fight.aw_field_cast(hero, units, ability, ctx) end
		if ab_nm:find("nothl_projection", 1, true) and not (ctx.big or #units >= 3 or ctx.hp < 0.55) then return false end
		local off, px, py = info.self_offset or 0, hx, hy
		if off > 0 then
			local dx, dy = near.x - hx, near.y - hy
			local dl = math.sqrt(dx * dx + dy * dy)
			if dl > 1 then
				local dir = ab_nm:find("tempest_double", 1, true) and -1 or 1
				px, py = hx + dx / dl * off * dir, hy + dy / dl * off * dir
			end
		end
		return cast_point(ability, px, py, ctx)
	elseif info.kind == "focusfire" then
		local can_whirl = has(Ability.GetTargetTeam(ability) or 0, 1) or NPC.HasModifier(hero, "modifier_item_dark_carnival_relic_scattering_prism")
		if can_whirl and #units >= 3 and not (ctx.focus and ctx.focus.big and #units <= 2) then
			local near = fight.nearest(hx, hy, units)
			if near and dist(hx, hy, near.x, near.y) <= fighting_range(ctx) + 120 then return target_cast(ability, hero, ctx, true) end

		end
		local u = fight.best_unit(hx, hy, units, strict_unit and range or math.max(range, 600), 0, ctx.focus, false, strict_unit)
		if not u or (not u.big and not u.hero and (u.hp or 0) < attack_damage(hero) * 3.0) then return false end
		return target_cast(ability, u.npc, ctx)

	elseif info.kind == "vector" and fight.cast_vector then
		local ab_nm = (Ability.GetName(ability) or ""):lower()
		local x, y, score, hits = fight.best_circle(hx, hy, units, math.max(info.radius, 260), math.max(range, 700), info.delay, ctx.focus)
		if not x or not worth(score, hits, ctx, ability) or not spell_worth(ability, ctx, score, math.huge) then return false end
		local dx, dy = x - hx, y - hy
		local dl = math.sqrt(dx * dx + dy * dy)
		if dl < 1 then dx, dy, dl = 1, 0, 1 end
		local nx, ny = dx / dl, dy / dl
		local sx, sy, ex, ey = x, y, x + nx * 400, y + ny * 400
		if ab_nm:find("wall_of_replica", 1, true) then
			ex, ey = x - ny * 450, y + nx * 450
		elseif ab_nm:find("aether_remnant", 1, true) then
			sx, sy, ex, ey = x - nx * 130, y - ny * 130, x + nx * 350, y + ny * 350
		elseif ab_nm:find("gale_force", 1, true) then
			ex, ey = x + nx * 500, y + ny * 500
		end
		return fight.cast_vector(ability, sx, sy, ex, ey, ctx)
	end
	return false
end

