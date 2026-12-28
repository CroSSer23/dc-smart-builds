function hb.dazzle_aid(hero, ctx, allow_fn)
	local sg = hb.find_ab(hero, {"dazzle_shallow_grave", "dazzle_shallow_grave_dc"}, allow_fn)
	if sg and hb.ready_ok(hero, sg, ctx) then
		local doomed = hb.urgent_lethal(hero, ctx, hb.ab_range(hero, sg, 900), fight.has_relic(hero, "gravediggers_cloak"), sg)
		if doomed then return hb.cast_tgt(sg, doomed, ctx) end
	end
	local sw = hb.find_ab(hero, {"dazzle_shadow_wave_dc", "dazzle_shadow_wave"}, allow_fn)
	if not sw or not hb.ready_ok(hero, sw, ctx) then return false end
	local swr = hb.ab_range(hero, sw, 800)
	local srad = special(sw, {"damage_radius"})
	if srad <= 0 then srad = 185 end
	local sbounce = special(sw, {"bounce_radius"})
	if sbounce <= 0 then sbounce = 475 end
	local amount = special(sw, {"damage"})
	if amount <= 0 then amount = 100 end
	local charm = fight.has_relic(hero, "dezun_charm")
	local rows = hb.support_rows(hero, ctx)
	local target, rank
	for _, a in ipairs(rows) do
		if a.d <= swr then
			local urgent = a.hp < 0.49 or hb.graved(a.unit) or hb.promised(a.unit) or (a.hp < 0.70 and a.drop > 0.075)
			local hurt = a.missing >= amount * 0.78 and a.hp < 0.87
			local shield = charm and a.near > 0 and (a.drop > 0 or a.near >= 2)
			if shield or ((urgent or hurt) and fight.can_heal(a.unit)) then
				local sc = 1 - a.hp + math.min(0.20, a.drop) + (urgent and 2 or 0) + (shield and 0.25 or 0)
					+ math.min(3, a.near) * 0.03 + (a.unit ~= hero and 0.15 or 0)
				for _, b in ipairs(rows) do
					if a ~= b and b.missing >= amount * 0.6 and dist(a.x, a.y, b.x, b.y) <= sbounce and fight.can_heal(b.unit) then sc = sc + 0.12 end
				end
				if not rank or sc > rank then target, rank = a, sc end
			end
		end
	end
	if target and (rank >= 2 or #ctx.units == 0) then return hb.cast_tgt(sw, target.unit, ctx) end
	return false, nil, nil, sw, target, swr, srad, sbounce, rows
end
function hb.grave_reserve(hero, ctx, ab, allow_fn)
	local sg = hb.find_ab(hero, {"dazzle_shallow_grave", "dazzle_shallow_grave_dc"}, allow_fn)
	local cd = sg and Ability.GetCooldown(sg) or 0
	if not sg or cd > 1 then return false end
	local mana, price = fight.order_mana(hero, ctx), Ability.GetManaCost(sg) or 0
	local left = mana - (Ability.GetManaCost(ab) or 0)
	local regen = NPC.GetManaRegen and NPC.GetManaRegen(hero) or 0
	if mana < price or left + math.max(0, regen) * math.max(0.25, cd) >= price then return false end
	local range = hb.ab_range(hero, sg, 900)
	for _, a in ipairs(hb.support_rows(hero, ctx)) do
		if a.hp < 0.5 and a.d <= range and (a.near > 0 or a.drop > 0) and not hb.protected(a.unit) then return true end
	end
	return false
end
function hb.dazzle(hero, ctx, allow_fn)
	local sent, cp, inst, sw, target, swr, srad, sbounce, rows = hb.dazzle_aid(hero, ctx, allow_fn)
	if sent then return sent, cp, inst end
	local units = ctx.units
	if #units == 0 then return false end
	local hx, hy = origin(hero)
	local orchid = fight.has_relic(hero, "hexbloom_orchid")
	local pt = hb.find_ab(hero, {"dazzle_poison_touch", "dazzle_poison_touch_dc"}, allow_fn)
	if pt and hb.ready_ok(hero, pt, ctx) then
		if hb.grave_reserve(hero, ctx, pt, allow_fn) then
			hb.reject(pt, ctx, "grave mana")
		elseif not (target and target.hp < 0.65) then
			local range = hb.ab_range(hero, pt, 700)
			local u = hb.ally_threat(hero, ctx, hx, hy, range, function(v) return fight.volley_target(v) and fight.target_ready(ctx, pt, v.npc) end)
				or fight.kite_unit(ctx, pt, hx, hy, range, orchid and 400 or 280)
			if fight.volley_target(u) then return hb.cast_tgt(pt, u.npc, ctx) end
		end
	end
	if sw and (target or not hb.grave_reserve(hero, ctx, sw, allow_fn)) then
		local first, rank
		if fight.has_scepter(hero) then
			for _, u in ipairs(units) do
				if dist(hx, hy, u.x, u.y) <= swr and fight.volley_target(u, true)
					and (not target or target.unit == hero or dist(target.x, target.y, u.x, u.y) <= srad - 20) then
					local n = hb.future_hits(units, u.x, u.y, sbounce, 0.3)
					local poison = orchid and (hb.has_mod(u.npc, "modifier_dazzle_poison_touch") or hb.has_mod(u.npc, "modifier_dazzle_poison_touch_debuff"))
					local sc = math.min(n, 6) + (fight.elite(u) and 3 or 0) + (poison and 2 or 0)
					if (sc >= 2 or target) and (not rank or sc > rank) then first, rank = u.npc, sc end
				end
			end
		end
		if first or target then return hb.cast_tgt(sw, first or target.unit, ctx) end
		for _, a in ipairs(rows) do
			if a.d <= swr then
				local n, sc = hb.future_hits(units, a.x, a.y, srad, 0.3)
				if (n >= 2 or sc >= 2.2) and (not rank or sc > rank) then first, rank = a.unit, sc end
			end
		end
		if first then return hb.cast_tgt(sw, first, ctx) end
	end
	local np = hb.find_ab(hero, {"dazzle_nothl_projection_dc"}, allow_fn)
	if np and hb.ready_ok(hero, np, ctx) and ctx.hp >= 0.45 and not hb.grave_reserve(hero, ctx, np, allow_fn) and not ctx.exit_rush and hb.chanok(ctx, 260) and hb.can_channel(ctx, 260)
		and (precious_ok(ctx) or (fight.has_relic(hero, "nothl_sigil") and (#units >= 2 or ctx.big))) then
		local u = fight.best_unit(hx, hy, units, 1050, 320, ctx.focus, true)
		if fight.volley_target(u) then
			local d = math.max(1, dist(hx, hy, u.x, u.y))
			local r = math.min(hb.ab_range(hero, np, 450) - 15, math.max(90, d - 340)) / d
			return hb.cast_pos(np, hx + (u.x - hx) * r, hy + (u.y - hy) * r, ctx)
		end
	end
	return false
end
hb.SUPPORT.dazzle = hb.dazzle_aid
function fight.nothl_save(hero, tag, push, allow_fn)
	if not fight.nothl_on(hero) or not Entity.IsAlive(hero) then
		if fight.nothl then fight.nothl.soul = nil end
		return false
	end
	local s, t = fight.nothl, GameRules.GetGameTime()
	if s.saved and t >= s.saved and t - s.saved < 0.6 then return true end
	if s.busy and t < s.busy and s.busy - t < 2 then return true end
	local low = Entity.GetHealth(hero) < 0.4 * Entity.GetMaxHealth(hero) and not hb.graved(hero)
		and not (NPC.HasState and (NPC.HasState(hero, INVULNERABLE) or NPC.HasState(hero, UNTARGETABLE) or NPC.HasState(hero, OUT_OF_GAME)))
	if not low and s.next and t < s.next and s.next - t < 1 then return false end
	s.next = t + 0.15
	local name, player = NPC.GetUnitName(hero), Players.GetLocal()
	if not player then return false end
	local pid = Player.GetPlayerID(player)
	local souls, copies = {}, {}
	for _, u in ipairs(fight.world()) do
		if u ~= hero and Entity.IsAlive(u) and NPC.IsControllableByPlayer(u, pid) then
			local kind = NPC.GetUnitName(u) == name and NPC.IsIllusion(u) and copies or nil
			for _, m in ipairs(NPC.GetModifiers and NPC.GetModifiers(u) or {}) do
				local mod = Modifier.GetName(m) or ""
				if mod:find("nothl", 1, true) then
					if mod:find("body", 1, true) then
						kind = nil
						break
					elseif mod:find("soul", 1, true) then kind = souls end
				end
			end
			if kind then kind[#kind + 1] = u end
		end
	end
	local found = #souls > 0 and souls or copies
	for _, u in ipairs(found) do
		local ab = NPC.GetAbility(u, "dazzle_shallow_grave") or NPC.GetAbility(u, "dazzle_shallow_grave_dc")
		local ok = ab ~= nil and Ability.GetLevel(ab) > 0 and not Ability.IsHidden(ab) and not NPC.IsStunned(u)
			and Ability.IsCastable(ab, NPC.GetMana(u)) and (not allow_fn or allow_fn(ab) ~= false)
		if not s.seen then
			s.seen = true
			log("reactive", "nothl_soul", "grave", tostring(ab ~= nil), "ready", tostring(ok), "marked", #souls, "copies", #copies)
		end
		if low and ok and Player.PrepareUnitOrders(player, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_TARGET, hero, Vector(0, 0, 0), ab,
			Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, u, false, false, push == true, true, tag) ~= false then
			s.saved = t
			log("reactive", "nothl_save", string.format("hp %.2f", Entity.GetHealth(hero) / Entity.GetMaxHealth(hero)))
			return true
		end
	end
	s.soul = #found == 1 and found[1] or nil
	return s.soul ~= nil and fight.nothl_act(hero, s, t, player, tag, push, allow_fn)
end
function fight.nothl_act(hero, s, t, player, tag, push, allow_fn)
	local soul = s.soul
	if NPC.IsStunned(soul) or NPC.IsChannellingAbility(soul) then return false end
	if hb.aw_clone_in_cast_phase(soul, Entity.GetIndex(soul), t) then return true end
	local p = Entity.GetAbsOrigin(soul)
	local units = fight.enemies(hero, p, 1800)
	local ctx = {hero = soul, player = player, units = units, focus = fight.pick_summon_focus(p.x, p.y, units), tag = tag, push = push == true,
		hp = Entity.GetHealth(soul) / math.max(1, Entity.GetMaxHealth(soul)), mana = NPC.GetMana(soul) / math.max(1, NPC.GetMaxMana(soul))}
	local aim
	function ctx.issue(ab, target)
		aim = target
		return Player.PrepareUnitOrders(player, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_TARGET, target, Vector(0, 0, 0), ab,
			Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, soul, false, false, push == true, true, tag)
	end
	local rows = hb.support_rows(soul, ctx)
	for i = #rows, 1, -1 do
		local u = rows[i].unit
		if u == soul or NPC.HasState(u, INVULNERABLE) or NPC.HasState(u, UNTARGETABLE) then table.remove(rows, i) end
	end
	local sent, cp = hb.dazzle(soul, ctx, function(ab)
		local name = Ability.GetName(ab) or ""
		return not name:find("nothl", 1, true) and (not allow_fn or allow_fn(ab) ~= false)
			and (name:find("shallow_grave", 1, true) ~= nil or not fight.nether_ward(hero, soul, ab))
	end)
	if not sent then return false end
	s.busy = t + (cp or 0.3) + 0.35
	log("reactive", "nothl_act", ctx.cast_name or "?", aim == hero and "body" or NPC.GetUnitName(aim) or "?")
	return true
end
