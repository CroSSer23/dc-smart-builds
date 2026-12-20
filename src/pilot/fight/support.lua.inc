function hb.observe_team(hero)
	local t = GameRules.GetGameTime()
	local obs = hb.team_obs or {}
	hb.team_obs = obs
	local team = Entity.GetTeamNum(hero)
	for _, a in ipairs(fight.heroes()) do
		if Entities.Contains(a) and Entity.IsAlive(a) and not NPC.IsIllusion(a) and Entity.GetTeamNum(a) == team then
			local idx = Entity.GetIndex(a)
			local hp = Entity.GetHealth(a) / math.max(1, Entity.GetMaxHealth(a))
			local o = obs[idx]
			if not o or t < o.t or t - o.t > 1.5 then
				o = {hp = hp, t = t, hit_t = -99, burst = 0}
				obs[idx] = o
			end
			local drop = o.hp - hp
			o.burst = math.min(0.65, o.burst * math.max(0, 1 - (t - o.t)) + math.max(0, drop))
			if drop >= 0.008 then o.hit_t = t end
			o.hp, o.t = hp, t
		end
	end
	return obs
end
function hb.cc_rank(a, strong)
	if strong and (NPC.IsStunned(a) or NPC.HasState(a, HEXED)) then return 4 end
	if NPC.HasState(a, SILENCED) or NPC.HasState(a, rd.ROOTED) then return 3 end
	if NPC.HasState(a, rd.DISARMED) then return 2 end
	return 0
end
function hb.aid_target(hero, ctx, rng, limit, dispel, with_self, filter)
	local hx, hy = origin(hero)
	local team = Entity.GetTeamNum(hero)
	local obs = hb.team_obs
	local strong = dispel ~= nil and special(dispel, {"strong_dispel"}) > 0
	local best, best_s = nil, 0
	for _, a in ipairs(fight.heroes()) do
		if (a ~= hero or with_self) and Entities.Contains(a) and Entity.IsAlive(a) and not Entity.IsDormant(a) and not NPC.IsIllusion(a)
			and Entity.GetTeamNum(a) == team then
			local ax, ay = origin(a)
			if a == hero or dist(hx, hy, ax, ay) <= rng + 40 then
				local hp = Entity.GetHealth(a) / math.max(1, Entity.GetMaxHealth(a))
				local cc = dispel ~= nil and hb.cc_rank(a, strong) or 0
				if (hp < limit or cc > 0) and (not filter or filter(a)) then
					local o = obs and obs[Entity.GetIndex(a)]
					local press = hb.enemies_in(ctx.units, ax, ay, 480) + (o and o.burst or 0) * 10
					local s = (cc > 0 and 1 + cc * 0.1 or 0) + (hp < 0.25 and 1.5 or 0) + 1 - hp + math.min(press, 3) * 0.045
					if s > best_s then best, best_s = a, s end
				end
			end
		end
	end
	return best
end
function hb.urgent_save(hero, ctx, rng)
	local doomed = hb.lethal_ally(hero, rng, ctx, true) 
	if doomed then return doomed end
	local a = hb.aid_target(hero, ctx, rng, 0.25, nil, true)
	local o = a and hb.team_obs and hb.team_obs[Entity.GetIndex(a)]
	if o and not hb.protected(a) and GameRules.GetGameTime() - o.hit_t <= 0.48 then return a end
	return nil
end
function hb.tree_near(x, y, z, r)
	local p = Vector(x, y, z)
	if TempTrees and TempTrees.InRadius then
		local ok, list = pcall(TempTrees.InRadius, p, r)
		if ok and type(list) == "table" and next(list) ~= nil then return true end
	end
	if Trees and Trees.InRadius then
		local ok, list = pcall(Trees.InRadius, p, r, true)
		return ok and type(list) == "table" and next(list) ~= nil
	end
	return false
end
function hb.tazer_note(tz, tgt, t, ok, cp, inst)
	if ok then
		local lvl = math.min(4, math.max(1, Ability.GetLevel(tz) or 1))
		local dmg = special(tz, {"damage"})
		local rad = special(tz, {"radius", "detonation_radius"})
		local dur = special(tz, {"duration"})
		hb.tazer_buff = {t = t, tgt = tgt, r = rad > 0 and rad or 350, dur = dur > 0 and dur or 6, dmg = dmg > 0 and dmg or 10 + 50 * lvl}
	end
	return ok, cp, inst
end
function hb.mana_pick(hero, rng, self_cap, ally_cap, amount)
	local hx, hy = origin(hero)
	local team = Entity.GetTeamNum(hero)
	local best, best_s = nil, 0
	for _, a in ipairs(fight.heroes()) do
		if Entities.Contains(a) and Entity.IsAlive(a) and not Entity.IsDormant(a) and not NPC.IsIllusion(a) and Entity.GetTeamNum(a) == team then
			local ax, ay = origin(a)
			local mx = NPC.GetMaxMana(a) or 0
			if mx > 0 and (a == hero or dist(hx, hy, ax, ay) <= rng + 40) then
				local mp = NPC.GetMana(a) or 0
				local s = (1 - mp / mx) * 100 + 20 * math.min(1, (mx - mp) / math.max(1, amount)) + (a ~= hero and 4 or 0)
				if mp / mx < (a == hero and self_cap or ally_cap) and s > best_s then best, best_s = a, s end
			end
		end
	end
	return best
end
function hb.cm_mana(hero, ctx, allow_fn)
	local aura = hb.find_ab(hero, {"crystal_maiden_brilliance_aura_dc"}, allow_fn)
	if not (aura and hb.ready_ok(hero, aura, ctx) and has(hb.ab_beh(aura), B_UNIT)) then return false end
	local a = hb.mana_pick(hero, hb.ab_range(hero, aura, 800), 0.72, 0.55, special(aura, {"mana_restore", "bonus_mana", "mana"}))
	if a then return hb.cast_tgt(aura, a, ctx) end
	return false
end
hb.SUPPORT = {
	dazzle = function(hero, ctx, allow_fn)
		local sg = hb.find_ab(hero, {"dazzle_shallow_grave_dc", "dazzle_shallow_grave"}, allow_fn)
		if sg and hb.ready_ok(hero, sg, ctx) then
			local a = hb.urgent_save(hero, ctx, hb.ab_range(hero, sg, 900))
			if a then return hb.cast_tgt(sg, a, ctx) end
		end
		local sw = hb.find_ab(hero, {"dazzle_shadow_wave_dc", "dazzle_shadow_wave"}, allow_fn)
		if sw and hb.ready_ok(hero, sw, ctx) then
			local a = hb.aid_target(hero, ctx, hb.ab_range(hero, sw, 800), 0.80, nil, true, fight.can_heal)
			if a then return hb.cast_tgt(sw, a, ctx) end
		end
		return false
	end,
	oracle = function(hero, ctx, allow_fn)
		local fp = hb.find_ab(hero, {"oracle_false_promise_dc", "oracle_false_promise"}, allow_fn)
		if fp and hb.ready_ok(hero, fp, ctx) then
			local a = hb.urgent_save(hero, ctx, hb.ab_range(hero, fp, 850))
			if a then return hb.cast_tgt(fp, a, ctx) end
		end
		local pf = hb.find_ab(hero, {"oracle_purifying_flames_dc", "oracle_purifying_flames"}, allow_fn)
		if pf and hb.ready_ok(hero, pf, ctx) then
			local a = hb.aid_target(hero, ctx, hb.ab_range(hero, pf, 850), 0.83, nil, true, fight.can_heal)
			if a and (hb.protected(a) or hb.has_mod(a, "modifier_oracle_fates_edict") or hb.has_mod(a, "modifier_oracle_fates_edict_dc")) then
				return hb.cast_tgt(pf, a, ctx)
			end
			local fe = a and hb.find_ab(hero, {"oracle_fates_edict_dc"}, allow_fn)
			if fe and hb.ready_ok(hero, fe, ctx) then return hb.cast_tgt(fe, a, ctx) end
		end
		return false
	end,
	keeper_of_the_light = function(hero, ctx, allow_fn) return hb.kotl_chakra_idle(hero, ctx, allow_fn) end,
	crystal_maiden = function(hero, ctx, allow_fn) return hb.cm_mana(hero, ctx, allow_fn) end,
}
function fight.support_idle(hero, ctx, allow_fn)
	if #ctx.units > 0 or fight.brawl or not Entity.IsAlive(hero) or NPC.HasState(hero, SILENCED) or NPC.IsStunned(hero)
		or NPC.IsChannellingAbility(hero) then return false end
	local key = (NPC.GetUnitName(hero) or ""):lower():gsub("^npc_dota_hero_", ""):gsub("_dc$", "")
	local fn = hb.SUPPORT[key]
	if not fn or #fight.enemies(hero, Entity.GetAbsOrigin(hero), 1300) > 0 then return false end
	hb.observe_team(hero)
	return fn(hero, ctx, allow_fn)
end
function fight.aw_hold(hero, units)
	local f = hb.aw_field
	local t = GameRules.GetGameTime()
	if not f or t < f.t or t - f.t > f.dur then return false end
	if not (hb.has_mod(hero, "modifier_arc_warden_magnetic_field_attack_speed") or hb.has_mod(hero, "modifier_arc_warden_magnetic_field_dc_attack_speed")) then return false end
	local hx, hy = origin(hero)
	if dist(hx, hy, f.x, f.y) > f.r - 40 then return false end
	local atk = (NPC.GetAttackRange(hero) or 600) + 40
	local tgt = false
	for _, u in ipairs(units) do
		if dist(f.x, f.y, u.x, u.y) <= f.r + 10 then return false end
		if dist(hx, hy, u.x, u.y) <= atk then tgt = true end
	end
	return tgt
end
function hb.unsafe(ctx, x, y)
	local f = ctx.danger_fn or rd.shared.danger_at
	return f ~= nil and (f(x, y) or 0) > 0
end
function hb.protected(a)
	return hb.has_mod(a, "modifier_dazzle_shallow_grave") or hb.has_mod(a, "modifier_dazzle_shallow_grave_dc")
		or hb.has_mod(a, "modifier_oracle_false_promise") or hb.has_mod(a, "modifier_oracle_false_promise_dc")
		or hb.has_mod(a, "modifier_oracle_false_promise_timer") or hb.has_mod(a, "modifier_oracle_false_promise_timer_dc")
end
function hb.lethal(a, ctx)
	if fight.brawl then return false end
	local f, idx = cur_frame(), Entity.GetIndex(a)
	local lc = hb.lethal_c
	if not lc or lc.f ~= f then
		lc = {f = f}
		hb.lethal_c = lc
	end
	local r = lc[idx]
	if r == nil then
		local d = __require("assets.dc_dodger")
		r = d ~= nil and d.oracle_lethal ~= nil and d.oracle_lethal(a, ctx.diff) == true
		lc[idx] = r
	end
	return r
end
function hb.lethal_ally(hero, rng, ctx, with_self, spell)
	local deadline = spell and fight.cast_delay(spell, 0.30) + 0.045 or 0
	local best, best_eta
	local function consider(a)
		local eta = fight.lethal_eta(a, ctx.diff)
		if eta and eta >= deadline and (not best_eta or eta < best_eta) then best, best_eta = a, eta end
	end
	if with_self and not hb.protected(hero) then consider(hero) end
	local hx, hy = origin(hero)
	local team = Entity.GetTeamNum(hero)
	for _, a in ipairs(fight.heroes()) do
		if a ~= hero and Entities.Contains(a) and Entity.IsAlive(a) and not Entity.IsDormant(a) and not NPC.IsIllusion(a)
			and Entity.GetTeamNum(a) == team and not hb.protected(a) then
			local ax, ay = origin(a)
			if dist(hx, hy, ax, ay) <= rng + 40 then consider(a) end
		end
	end
	return best
end
function fight.has_relic(hero, key)
	if not hero or not key then return false end
	local stem = "dark_carnival_relic_" .. key
	return NPC.HasModifier(hero, "modifier_item_" .. stem) or NPC.HasModifier(hero, "modifier_" .. stem)
		or NPC.GetItem(hero, "item_" .. stem, true) ~= nil
end
function fight.combat_health(hero, hp)
	if not fight.has_relic(hero, "gorgons_gem") then return hp end
	local cap = NPC.GetMaxMana(hero) or 0
	if cap <= 0 then return hp end
	local maxhp = math.max(1, Entity.GetMaxHealth(hero) or 1)
	local mana = math.max(0, NPC.GetMana(hero) or 0)
	return math.min(hp, (maxhp * hp + mana) / (maxhp + cap)), mana, cap
end
function hb.relic_item(hero, key)
	local name = "item_dark_carnival_relic_" .. key
	local mod = NPC.GetModifier and NPC.GetModifier(hero, "modifier_" .. name)
	local item = mod and Modifier and Modifier.GetAbility and Modifier.GetAbility(mod)
	if not hb.valid_ab(item) then item = NPC.GetItem(hero, name, true) end
	return hb.valid_ab(item) and item or nil
end
function hb.kv(ab, key, base)
	local v = ab and special(ab, {key}) or 0
	return v > 0 and v or base
end
function hb.h1_major(u)
	return u.big or u.hero or (u.name or ""):find("captain", 1, true) ~= nil
end
function hb.h1_future(units, x, y, r, lead)
	local n, score, major = 0, 0, false
	for i = 1, #units do
		local u = units[i]
		if u.visible ~= false and not u.attack_only and (u.hp or 1) > 0 then
			local px, py = u.x + (u.vx or 0) * lead, u.y + (u.vy or 0) * lead
			local lim = r + (u.hull or 24) * 0.5
			if (px - x) * (px - x) + (py - y) * (py - y) <= lim * lim then
				n, score = n + 1, score + (u.weight or 1)
				if hb.h1_major(u) then major = true end
			end
		end
	end
	return n, score, major
end
function hb.h1_contact(units, hx, hy, reach, lead)
	local n, _, major = hb.h1_future(units, hx, hy, reach, lead)
	return n, major
end
function hb.h1_line_hits(units, ax, ay, bx, by, width, speed)
	local n = 0
	for i = 1, #units do
		local u = units[i]
		if u.visible ~= false and not u.attack_only and (u.hp or 1) > 0 then
			local lt = math.min(1.2, 0.1 + dist(ax, ay, u.x, u.y) / math.max(1, speed))
			local px, py = u.x + (u.vx or 0) * lt, u.y + (u.vy or 0) * lt
			if fight.seg_dist(px, py, ax, ay, bx, by) <= width + (u.hull or 24) * 0.5 then n = n + 1 end
		end
	end
	return n
end
function hb.h1_safe(ctx, x, y)
	if fight.safe_dash then
		local ok, r = pcall(fight.safe_dash, ctx, x, y)
		if ok then return r ~= false end
	end
	return not hb.unsafe(ctx, x, y)
end
function hb.h1_trapped(ctx, hx, hy)
	return ctx.trapped == true or (ctx.kiting == true and hb.h1_contact(ctx.units, hx, hy, 300, 0.2) >= 3)
end
