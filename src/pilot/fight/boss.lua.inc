function fight.room_boss(name, room)
	if not room or room == "" then return true end
	if room == "combat_15_cogliacci" or room == "combat_16_cogliacci_transformed" or room:find("ringmaster", 1, true) then
		return name == "npc_dota_boss_cogliacci" or name == "npc_dota_practice_cogliacci"
	end
	if room == "combat_15_aghanim" then return name == "npc_dota_boss_aghanim" end
	local key = room:match("^combat_%d+_(.+_automaton)$")
	return not key or name == "npc_dota_" .. key
end

function fight.transforming(npc, name, hp)
	if not npc then return false end
	local sh = __require("assets.dc_shared")
	local stage = sh.run_stage
	if stage ~= "combat_15_cogliacci" and not (stage == "" and sh.run and sh.run.last_combat_room == "combat_15_cogliacci") then return false end
	if not name then
		if not Entity.IsNPC(npc) then return false end
		name = NPC.GetUnitName(npc)
	end
	if name ~= "npc_dota_boss_cogliacci" and name ~= "npc_dota_practice_cogliacci" then return false end
	if NPC.HasModifier(npc, "modifier_dark_carnival_cogliacci_borrowed_time_fx") then return true end
	local seen = fight.cog_one or {}
	fight.cog_one = seen
	if hp ~= 1 and Entity.GetHealth(npc) ~= 1 then
		seen[npc] = nil
		return false
	end
	if NPC.HasState(npc, INVULNERABLE) or NPC.HasModifier(npc, "modifier_dark_carnival_boss_cinematic_actor") then return true end
	local t = GameRules.GetGameTime()
	local at = seen[npc]
	if not at or t < at then
		at = t
		seen[npc] = t
	end
	return t - at < 1.5
end

function fight.elite(u)
	if not u or u.decoy or u.prio_destroy or u.visible == false then return false end
	return u.elite or u.hero or u.big or (u.name and u.name:find("captain", 1, true) ~= nil)
		or (u.npc ~= nil and NPC.IsConsideredHero ~= nil and NPC.IsConsideredHero(u.npc) == true)
end

function fight.captain(u)
	if not fight.elite(u) or u.hero then return false end
	local name = u.name or ""
	if name:find("boss", 1, true) or name:find("automaton", 1, true) or name:find("roshan", 1, true) then return false end
	return not u.big or name:find("captain", 1, true) ~= nil
end

function fight.boss_available(u)
	if not u or u.hero or u.decoy or u.prio_destroy or u.attack_only or u.visible == false
		or (u.hp or 1) <= 0 or not u.npc or not u.x or not u.y then return false end
	local n = u.npc
	if not Entities.Contains(n) or not Entity.IsAlive(n) or Entity.IsDormant(n) or (Entity.GetHealth(n) or 0) <= 0
		or NPC.IsWaitingToSpawn(n) or not NPC.IsVisible(n) then return false end
	if NPC.HasState(n, INVULNERABLE) or NPC.HasState(n, OUT_OF_GAME) or NPC.HasState(n, UNTARGETABLE)
		or fight.transforming(n, u.name) then return false end
	local deadline = (u.track and u.track.settle_until) or u.settle_until
	if deadline and GameRules.GetGameTime() < deadline then return false end
	local pos = Entity.GetAbsOrigin(n)
	return pos ~= nil and (pos.x - u.x) ^ 2 + (pos.y - u.y) ^ 2 < 320 * 320
end

function fight.set_combo_boss(ctx, cached, objective, room)
	ctx.boss_fight, ctx.boss_u, ctx.final_boss, ctx.boss_room, ctx.boss_uptime = false, nil, false, room, false
	if fight.brawl then return end
	local rank = -1
	local in_final = room == "combat_15_cogliacci" or room == "combat_16_cogliacci_transformed"
	local stage = objective or in_final or room == "combat_15_aghanim" or (room ~= nil and room:find("_automaton$") ~= nil)
	if not stage and (not room or room == "") and cached and Entities.Contains(cached) and Entity.IsAlive(cached) then
		stage = fight.stage_name(NPC.GetUnitName(cached))
	end
	for _, u in ipairs(ctx.units) do
		if (stage or u.big or u.npc == cached) and not u.hero and not u.decoy and not u.prio_destroy
			and fight.stage_name(u.name) and fight.room_boss(u.name, room) then
			stage = true
			if u.name == "npc_dota_boss_cogliacci" or u.name == "npc_dota_practice_cogliacci" then in_final = true end
			if fight.boss_available(u) then
				local priority = (ctx.focus and ctx.focus.npc == u.npc and 2 or 0) + (cached == u.npc and 1 or 0)
				if priority > rank then rank, ctx.boss_u = priority, u end
			end
		end
	end
	ctx.boss_fight, ctx.final_boss = stage == true, in_final
end

function fight.boss_direct_damage(hero, ab, name, cp, boss)
	if name == "lina_dragon_slave" then
		if fight.has_relic(hero, "dancing_dragon") or fight.has_relic(hero, "smoldering_soul") then return nil end
		local soul = NPC.GetAbility(hero, "lina_fiery_soul_dc") or NPC.GetAbility(hero, "lina_fiery_soul")
		if soul and fight.is_ab(soul) and (Ability.GetLevel(soul) or 0) > 0 then
			local cap = special(soul, {"fiery_soul_max_stacks"})
			local buff = NPC.GetModifier and (NPC.GetModifier(hero, "modifier_lina_fiery_soul") or NPC.GetModifier(hero, "modifier_lina_fiery_soul_dc"))
			if cap == 0 or not buff or not Modifier or not Modifier.GetStackCount or not Modifier.GetDieTime
				or (Modifier.GetStackCount(buff) or 0) < cap
				or (Modifier.GetDieTime(buff) or 0) < GameRules.GetGameTime() + cp + 2 then return nil end
		end
		return special(ab, {"dragon_slave_damage", "damage"})
	elseif name == "mirana_starfall" then
		if has(Ability.GetBehavior(ab, false) or 0, B_POINT) or fight.has_relic(hero, "starcallers_sight") then return nil end
		return 2 * special(ab, {"damage", "starfall_damage"})
	elseif name == "arc_warden_spark_wraith" then
		local state = boss and boss.boss_state or {}
		if not boss or Ability.GetName(ab) ~= "arc_warden_spark_wraith_dc" or boss.closing or boss.on_me or state.enraged
			or (state.cast_r or 0) > 0 or state.cast_name or (boss.vx or 0) ^ 2 + (boss.vy or 0) ^ 2 > 40 ^ 2
			or NPC.IsRunning(boss.npc) or NPC.IsChannellingAbility(boss.npc)
			or fight.has_relic(hero, "blastfire_wraith") or not has(Ability.GetBehavior(ab, false) or 0, B_POINT) then return nil end
		local second = special(ab, {"second_wraith_damage_pct"})
		if fight.has_scepter(hero) then second = math.max(second, 100) end
		return special(ab, {"spark_damage_base"}) * (1 + second / 100)
	end
	return nil
end

function fight.attack_preferred(ctx, ab, name, cp)
	if not ctx.boss_uptime or ctx.caster ~= false or #ctx.units ~= 1 or cp <= 0.15 or (ctx.hp or 0) < 0.55
		or ctx.kiting or ctx.trapped or ctx.dodge_only or ctx.dodge_pending or ctx.free_window or ctx.exit_rush or ctx.spotlight then return false end
	local hero, boss = ctx.hero, ctx.boss_u
	local lost_time = cp + 0.10 - (ctx.next_attack_in or 0)
	if lost_time <= 0 or ctx.focus ~= boss or (NPC.GetCurrentLevel(hero) or 0) < 18
		or not fight.volley_target(boss, true) or not NPC.GetArmorDamageMultiplier
		or NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_DISARMED) then return false end
	local hp, bp = Entity.GetAbsOrigin(hero), Entity.GetAbsOrigin(boss.npc)
	local reach = (NPC.GetAttackRange(hero) or 0) + (NPC.GetAttackRangeBonus(hero) or 0) - 8
	if not hp or not bp or reach <= 0 or (hp.x - bp.x) ^ 2 + (hp.y - bp.y) ^ 2 > reach * reach then return false end
	local interval = NPC.GetSecondsPerAttack and NPC.GetSecondsPerAttack(hero, false)
	if not interval or interval <= 0 then return false end
	local ok, armor = pcall(NPC.GetArmorDamageMultiplier, boss.npc)
	if not ok or type(armor) ~= "number" or armor <= 0 then return false end
	local damage = fight.boss_direct_damage(hero, ab, name, cp, boss)
	if not damage or damage <= 0 then return false end
	local amp = NPC.GetBaseSpellAmp and NPC.GetBaseSpellAmp(hero) or 0
	if amp > 1 then amp = amp / 100 end
	local ceiling = damage * (1 + math.max(0, amp)) * 1.5
	local swing = (NPC.GetMinDamage(hero) or 0) + (NPC.GetBonusDamage(hero) or 0)
	local lost = swing * math.min(1, armor) * lost_time / interval
	if lost <= ceiling or math.min(boss.hp or math.huge, Entity.GetHealth(boss.npc) or 0) <= ceiling then return false end
	return true
end

function fight.boss_spell_ok(ctx, ab, cp)
	if not ctx or not ctx.boss_fight or fight.brawl or not ab then return true end
	local key = (Ability.GetName(ab) or ""):gsub("_dc$", "")
	if not fight.BOSS_OFFENSIVE[key] then return true end
	local boss = ctx.boss_u
	if key == "arc_warden_spark_wraith" and (not ctx.boss_uptime or #ctx.units ~= 1) then return true end
	local wave = key == "lina_dragon_slave" or key == "mirana_starfall"
	if not fight.boss_available(boss) then
		if not wave then return false end
		local count = 0
		for _, u in ipairs(ctx.units) do
			if not u.hero and not fight.stage_name(u.name) and fight.volley_target(u) then
				count = count + 1
				if count >= 3 then return true end
			end
		end
		return false
	end
	if not wave and key ~= "arc_warden_spark_wraith" then return true end
	if wave and #ctx.units == 1 and boss.immune then return false end
	return not fight.attack_preferred(ctx, ab, key, cp or 0)
end

function fight.volley_target(u, physical)
	if not (u and u.npc and u.visible ~= false and (u.hp or 1) > 0)
		or u.decoy or u.attack_only or u.prio_destroy or (not physical and u.immune)
		or not Entities.Contains(u.npc) or not Entity.IsAlive(u.npc) or Entity.IsDormant(u.npc)
		or (Entity.GetHealth(u.npc) or 0) <= 0 or fight.transforming(u.npc, u.name) then return false end
	local st = Enum.ModifierState
	return not (NPC.HasState(u.npc, INVULNERABLE) or NPC.HasState(u.npc, OUT_OF_GAME)
		or (physical and st.MODIFIER_STATE_ATTACK_IMMUNE and NPC.HasState(u.npc, st.MODIFIER_STATE_ATTACK_IMMUNE)))
end

function fight.can_strike(hero, u, delay)
	if not u or u.los_me == false or u.no_basic_attack then return false end
	local reach = (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus(hero) or 0)
	if (u.no_melee and reach <= 325) or NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_DISARMED) then return false end
	reach = reach + (NPC.GetHullRadius(hero) or 24) + (u.hull or 24)
	local x, y = origin(hero)
	local dx, dy = u.x - x, u.y - y
	local dt = delay or 0
	return dx * dx + dy * dy <= reach * reach and (dx + dt * (u.vx or 0)) ^ 2 + (dy + dt * (u.vy or 0)) ^ 2 <= reach * reach
		and fight.volley_target(u, true)
end

function fight.can_drain(hero, units)
	for _, u in ipairs(units or {}) do
		if fight.can_strike(hero, u, 0.15) then return true end
	end
	return false
end

function fight.safe_dash(ctx, x, y, escape, eta)
	if not ctx or ctx.no_dash then return false end
	if ctx.landing_safe and not ctx.landing_safe(ctx.hero, x, y, eta or 0.35, escape) then return false end
	local danger = ctx.danger_fn or __require("assets.dc_shared").danger_at
	if not danger then return true end
	if (danger(x, y) or 0) > 0.25 then return false end
	local hx, hy = origin(ctx.hero)
	local steps = math.ceil(dist(hx, hy, x, y) / 100)
	local leaving = escape and (danger(hx, hy) or 0) > 0.25
	for i = 1, steps - 1 do
		local f = i / steps
		local unsafe = (danger(hx + (x - hx) * f, hy + (y - hy) * f) or 0) > 0.25
		if unsafe and not leaving then return false end
		if not unsafe then leaving = false end
	end
	return true
end

function fight.hold_damage(ab, ctx)
	if fight.ward_hold(ab, ctx) then return true end
	if not (ab and ctx and ctx.last_hit) or ctx.kiting or ctx.trapped or ctx.dodge_only then return false end
	return fight.HOLD_DAMAGE[(Ability.GetName(ab) or ""):gsub("_dc$", "")] == true
end

function fight.opt_on(key)
	local w = __require("assets.dc_shared")[key]
	return w == nil or w:Get() ~= false
end

function fight.managed_spell(name)
	return type(name) == "string" and fight.MANAGED[(name:gsub("_dc$", ""))] == true
end

function fight.reflecting(hero, target)
	return target ~= nil and target ~= hero and hero ~= nil and Entity.GetTeamNum(hero) ~= Entity.GetTeamNum(target)
		and NPC.HasModifier(target, "modifier_dark_carnival_elite_shell_counterspell")
end

function fight.live_target(hero, target)
	if not target or not Entities.Contains(target) or not Entity.IsAlive(target) or Entity.IsDormant(target) then return false end
	if not Entity.IsNPC(target) then return true end
	if NPC.HasState(target, OUT_OF_GAME) then return false end
	if hero and Entity.GetTeamNum(hero) ~= Entity.GetTeamNum(target) then
		local st = Enum.ModifierState
		if (Entity.GetHealth(target) or 0) <= 0 or fight.transforming(target) or NPC.HasState(target, INVULNERABLE)
			or NPC.HasState(target, UNTARGETABLE)
			or (st.MODIFIER_STATE_UNTARGETABLE_ENEMY and NPC.HasState(target, st.MODIFIER_STATE_UNTARGETABLE_ENEMY))
			or fight.reflecting(hero, target) then return false end
	end
	return true
end

function fight.order_mana(hero, ctx)
	local live = NPC.GetMana(hero) or 0
	if ctx and ctx.burst_owner == hero and ctx.burst_at == GameRules.GetGameTime() then live = math.min(live, ctx.burst_left) end
	local om = fight._om
	if om and om.f == cur_frame() and om.owner == hero then return math.min(live, om.left) end
	return live
end

function fight.burst_spent(hero, ctx, item, before)
	local left = math.max(0, before - math.max(0, Ability.GetManaCost(item) or 0))
	ctx.burst_owner, ctx.burst_at, ctx.burst_left = hero, GameRules.GetGameTime(), left
	return math.min(left, NPC.GetMana(hero) or 0)
end


function fight.lethal_eta(a, diff)
	if fight.brawl or not a then return nil end
	local f, idx = cur_frame(), Entity.GetIndex(a)
	local lc = fight._lethal_c
	if not lc or lc.f ~= f then
		lc = {f = f}
		fight._lethal_c = lc
	end
	local r = lc[idx]
	if r == nil then
		local d = __require("assets.dc_dodger")
		r = false
		if d and d.oracle_lethal then
			local ok, lethal, eta = pcall(d.oracle_lethal, a, diff)
			if ok and lethal == true then r = type(eta) == "number" and eta or 0 end
		end
		lc[idx] = r
	end
	return r or nil
end

function fight.save_protected(a)
	return a ~= nil and (NPC.HasModifier(a, "modifier_dazzle_shallow_grave") or NPC.HasModifier(a, "modifier_dazzle_shallow_grave_dc")
		or NPC.HasModifier(a, "modifier_oracle_false_promise") or NPC.HasModifier(a, "modifier_oracle_false_promise_dc")
		or NPC.HasModifier(a, "modifier_oracle_false_promise_timer") or NPC.HasModifier(a, "modifier_oracle_false_promise_timer_dc"))
end

function fight.engagement(ctx)
	local hero, units = ctx.hero, ctx.units
	local key = (NPC.GetUnitName(hero) or ""):lower():gsub("^npc_dota_hero_", ""):gsub("_dc$", "")
	local reach = fight.engage_radius[key] or 700
	local hx, hy = origin(hero)
	local near, major, valid = 0, false, 0
	for _, u in ipairs(units) do
		if u.visible ~= false and not u.decoy and not u.attack_only and (u.hp or 1) > 0 then
			valid = valid + 1
			local dx, dy = u.x - hx, u.y - hy
			local px, py = dx + (u.vx or 0) * 0.25, dy + (u.vy or 0) * 0.25
			if dx * dx + dy * dy <= reach * reach and px * px + py * py <= (reach + 60) ^ 2 then
				near = near + 1
				if u.big or u.hero then major = true end
			end
		end
	end
	ctx.big_any, ctx.engage_reach, ctx.near_count = ctx.big, reach, near
	if fight.opt_on("dc_engage_gate_ui") then ctx.big = major or near >= 4 end
	local fu = ctx.focus
	ctx.last_hit = false
	if valid == 1 and fu and ctx.hp >= 0.55 and not fu.prio_destroy and not fight.elite(fu) then
		local swing = (NPC.GetMinDamage(hero) or 0) + (NPC.GetBonusDamage(hero) or 0)
		if (fu.hp or math.huge) <= swing * 0.65 and not NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_DISARMED) then
			local reach_now = (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus(hero) or 0)
			ctx.last_hit = dist(hx, hy, fu.x, fu.y) <= reach_now
				and dist(hx, hy, fu.x + (fu.vx or 0) * 0.3, fu.y + (fu.vy or 0) * 0.3) <= reach_now
		end
	end
end

function fight.context(hero, units, focus, tag, push, attack_units)
	local big, heroes = false, 0
	for _, u in ipairs(units) do
		if u.big then big = true end
		if u.hero then heroes = heroes + 1 end
	end
	if #units >= 4 then big = true end
	local wards, closest = 0, math.huge
	if tag == "dc_selfplay" then
		local hp0 = Entity.GetAbsOrigin(hero)
		local wr = fight.ward_radius()
		local pool = (_wc.enemy_hero == hero and _wc.enemy_f == cur_frame() and _wc.enemy_all) or attack_units or units
		for i = 1, #pool do
			local u = pool[i]
			if u.name == "npc_dota_pugna_nether_ward" and u.visible ~= false and not u.decoy and (u.hp or 1) > 0
				and u.npc and Entity.IsAlive(u.npc) then
				local d = dist(hp0.x, hp0.y, u.x, u.y)
				if d <= wr then wards, closest = wards + 1, math.min(closest, d) end
			end
		end
	end
	local ctx = {
		hero = hero, player = Players.GetLocal(), units = units, focus = focus, big = big, heroes = heroes,
		hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero)),
		mana = NPC.GetMana(hero) / math.max(1, NPC.GetMaxMana(hero)),
		tag = tag, push = push == true, min_hits = 2, attack_units = attack_units,
	}
	if wards > 0 then
		local mr = NPC.GetMagicalArmorValue and NPC.GetMagicalArmorValue(hero)
		if type(mr) ~= "number" or mr > 1 or mr < -1 then mr = 0.25 end
		local attack_range = (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus(hero) or 0)
		local state = Enum.ModifierState.MODIFIER_STATE_DISARMED
		ctx.ward_response = math.min(wards, 2) * (1 - mr)
		ctx.ward_in_range = closest <= attack_range + 20 and not (state and NPC.HasState(hero, state))
		ctx.ward_hp, ctx.ward_max = Entity.GetHealth(hero), Entity.GetMaxHealth(hero)
	end
	if tag == "dc_selfplay" then fight.engagement(ctx) end
	return ctx
end


