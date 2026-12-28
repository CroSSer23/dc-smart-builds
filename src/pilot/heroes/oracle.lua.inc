function fight.can_heal(unit)
	if not unit or not Entities.Contains(unit) then return false end
	local prop = Enum.ModifierFunction and Enum.ModifierFunction.MODIFIER_PROPERTY_DISABLE_HEALING
	if prop and NPC.GetModifierProperty then
		local ok, blocked = pcall(NPC.GetModifierProperty, unit, prop)
		if ok and type(blocked) == "number" and blocked > 0 then return false end
	end
	return true
end

function hb.oracle_aid(hero, ctx, allow_fn)
	local units = ctx.units
	local fp = hb.find_ab(hero, {"oracle_false_promise_dc", "oracle_false_promise"}, allow_fn)
	if fp and hb.ready_ok(hero, fp, ctx) then
		local doomed = hb.urgent_lethal(hero, ctx, hb.ab_range(hero, fp, 800), false, fp)
		if doomed then return hb.cast_tgt(fp, doomed, ctx) end
		if fight.has_relic(hero, "false_prophets_manuscripts") and ctx.hp < 0.49 and ctx.big and not hb.graved(hero) and not hb.promised(hero) then
			for _, a in ipairs(hb.support_rows(hero, ctx)) do
				if a.unit == hero and a.near >= 2 and a.drop >= 0.06 then return hb.cast_tgt(fp, hero, ctx) end
			end
		end
	end
	local t = GameRules.GetGameTime()
	local pend = hb.oracle_edict
	if pend and (pend.owner ~= hero or t < pend.t or t > pend.t + 1.05) then
		hb.oracle_edict, pend = nil, nil
	end
	local pf = hb.find_ab(hero, {"oracle_purifying_flames_dc", "oracle_purifying_flames"}, allow_fn)
	local fe = hb.find_ab(hero, {"oracle_fates_edict_dc", "oracle_fates_edict"}, allow_fn)
	local heal = pf and hb.ready_ok(hero, pf, ctx)
	local protect = fe and hb.ready_ok(hero, fe, ctx)
	if not heal and not protect then return false end
	local er = heal and hb.ab_range(hero, pf, 850) or 0
	local wr = protect and hb.ab_range(hero, fe, 700) or 0
	local flint = fight.has_relic(hero, "pyromancers_flint")
	local reflect = protect and #units > 0 and fight.has_relic(hero, "fatespinners_threads")
	local ally, best, shield, need
	for _, a in ipairs(hb.support_rows(hero, ctx)) do
		local u = a.unit
		local covered = hb.has_mod(u, "modifier_oracle_fates_edict") or hb.has_mod(u, "modifier_oracle_fates_edict_dc")
		local promised = hb.promised(u)
		local score = 1 - a.hp + math.min(0.18, a.drop * 0.65) + math.min(3, a.near) * 0.035
		local recent = pend and pend.unit == u
		if heal and a.d <= er and fight.can_heal(u) and (covered or promised) and (a.hp < 0.83 or promised or a.drop > 0.04) then
			if not (flint and recent and a.hp > 0.54 and not promised and a.drop < 0.04) then
				local sc = score + (promised and 0.8 or 0) + (a.hp < 0.27 and 0.45 or 0)
				if not best or sc > best then ally, best = u, sc end
			end
		elseif protect and not covered and not recent and not promised and a.d <= wr then
			local n = reflect and hb.enemies_in(units, a.x, a.y, 900) or 0
			local pressure = a.near > 0 or a.drop >= 0.02
			local paired = heal and a.d <= er and (NPC.GetMana(hero) or 0) >= (Ability.GetManaCost(fe) or 0) + (Ability.GetManaCost(pf) or 0)
			if (a.hp < 0.74 and (pressure or ((paired or flint) and fight.can_heal(u)))) or (reflect and pressure and (n >= 3 or ctx.big)) then
				local sc = score + math.min(n, 5) * 0.042 + (a.hp < 0.38 and 0.7 or 0)
				if not need or sc > need then shield, need = u, sc end
			end
		end
	end
	if ally and (not shield or best >= need) then return hb.cast_tgt(pf, ally, ctx) end
	if shield then
		local ok, cp, inst = hb.cast_tgt(fe, shield, ctx)
		if ok then hb.oracle_edict = {owner = hero, unit = shield, t = t} end
		return ok, cp, inst
	end
	local calm = heal and not pend and hb.oracle_calm(hero, ctx, pf, fe, er)
	if calm then
		local before = Entity.GetHealth(calm.unit)
		local ok, cp, inst = hb.cast_tgt(pf, calm.unit, ctx)
		if ok then log("reactive", "flames_calm", NPC.GetUnitName(calm.unit) or "?", string.format("hp %d %.2f", before, calm.hp)) end
		return ok, cp, inst
	end
	return false
end

function hb.oracle_calm(hero, ctx, pf, fe, range)
	local damage = special(pf, {"damage"})
	if damage <= 0 or (fe and (Ability.GetCooldown(fe) or 0) <= 3) then return nil end
	local amp = NPC.GetBaseSpellAmp and NPC.GetBaseSpellAmp(hero) or 0
	if math.abs(amp) > 1 then amp = amp / 100 end
	local floor = damage * math.max(1, 1 + amp) * 1.35
	local pick
	for _, a in ipairs(hb.support_rows(hero, ctx)) do
		if a.unit ~= hero and a.hp < 0.5 and a.d <= range and a.near == 0 and a.drop == 0 and a.calm >= 1.5 and (not pick or a.hp < pick.hp)
			and Entity.GetHealth(a.unit) > floor and fight.can_heal(a.unit) and not hb.unsafe(ctx, a.x, a.y) and not hb.lethal(a.unit, ctx)
			and #fight.enemies(hero, a, 900) == 0 then pick = a end
	end
	return pick
end

function hb.oracle(hero, ctx, allow_fn)
	local sent, cp, inst = hb.oracle_aid(hero, ctx, allow_fn)
	if sent then return sent, cp, inst end
	local units = ctx.units
	if #units == 0 then return false end
	local hx, hy = origin(hero)
	local pend = hb.oracle_edict
	local pf = hb.find_ab(hero, {"oracle_purifying_flames_dc", "oracle_purifying_flames"}, allow_fn)
	local heal = pf and hb.ready_ok(hero, pf, ctx)
	local rod = hb.find_ab(hero, {"oracle_rain_of_destiny_dc", "oracle_rain_of_destiny"}, allow_fn)
	if rod and hb.ready_ok(hero, rod, ctx)
		and not (pend and heal and (NPC.GetMana(hero) or 0) < (Ability.GetManaCost(rod) or 0) + (Ability.GetManaCost(pf) or 0)) then
		local rng = hb.ab_range(hero, rod, 650)
		local radius = hb.radius(rod, 650)
		local reach = math.max(0, radius - 75)
		local rows = hb.support_rows(hero, ctx)
		local bx, by, bs
		for _, a in ipairs(rows) do
			if a.hp < 0.55 and a.d <= rng + reach and fight.can_heal(a.unit) then
				local f = math.min(1, rng / math.max(1, a.d))
				local px, py = hx + (a.x - hx) * f, hy + (a.y - hy) * f
				local score = 1 - a.hp
				for _, b in ipairs(rows) do
					if b.hp < 0.88 and fight.can_heal(b.unit) and dist(px, py, b.x, b.y) <= reach then score = score + 1 - b.hp + (b.drop > 0 and 0.25 or 0) end
				end
				if not bs or score > bs then bs, bx, by = score, px, py end
			end
		end
		if bx then return hb.cast_pos(rod, bx, by, ctx) end
		local x, y, sc, hits = fight.best_circle(hx, hy, units, radius, rng, 0.2, ctx.focus)
		if x and (hits >= 2 or sc >= 2.2) then
			return hb.cast_pos(rod, x, y, ctx)
		end
	end
	local fend = hb.find_ab(hero, {"oracle_fortunes_end_dc", "oracle_fortunes_end"}, allow_fn)
	if fend and not pend and hb.ready_ok(hero, fend, ctx) and hb.chanok(ctx, 250) and hb.can_channel(ctx, 250) then
		local rng = hb.ab_range(hero, fend, 850)
		local radius = hb.radius(fend, 400)
		local u = fight.kite_unit(ctx, fend, hx, hy, rng, radius)
		if u and fight.volley_target(u) and (hb.future_hits(units, u.x, u.y, radius, 0.35) >= (fight.has_relic(hero, "wheel_of_fortune") and 2 or 3) or fight.elite(u)) then
			return hb.cast_tgt(fend, u.npc, ctx)
		end
	end
	if heal and not pend then
		local rng = hb.ab_range(hero, pf, 850)
		local damage = special(pf, {"damage"})
		local eta = Ability.GetCastPoint(pf, false) or 0.1
		local fid = ctx.focus and ctx.focus.npc
		local pick, top
		for _, u in ipairs(units) do
			if (u.hp or 0) > 0 and u.hp <= damage * 0.65 and fight.volley_target(u) and not Entity.IsDormant(u.npc) then
				local d = dist(hx, hy, u.x, u.y)
				local rank = (u.weight or 1) + (u.npc == fid and 0.6 or 0) - d * 0.0002
				if d <= rng and (not top or rank > top) and hb.magic_finish(hero, u, damage, eta) then pick, top = u, rank end
			end
		end
		if pick then return hb.cast_tgt(pf, pick.npc, ctx) end
	end
	return false
end
hb.SUPPORT.oracle = hb.oracle_aid
