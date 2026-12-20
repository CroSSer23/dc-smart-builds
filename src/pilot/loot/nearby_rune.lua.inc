function plates.grab_nearby_rune(hero, max_r, opts)
	if not (PILOT.loaded(hero) and Entity.IsAlive(hero) and ORDER.DOTA_UNIT_ORDER_PICKUP_RUNE) then return false end
	local t = now()
	if PILOT.yielding(t) or shared.dc_dodger_pending or t < (run.next_order or 0)
		or t < (run.manual_until or 0) or (run.breakout and t < run.breakout.until_t) or hero_restricted(hero) then return false end
	local pos = Entity.GetAbsOrigin(hero)
	if not pos then return false end
	local regen = opts and opts.regen == true
	run.pickup_skip = run.pickup_skip or {}
	run.pickup_skip_temp = run.pickup_skip_temp or {}
	local best, best_d, best_idx = nil, (max_r or 420), nil
	local function consider(r)
		if not ext.rune_class(r) then return end
		local idx = Entity.GetIndex(r)
		if run.pickup_skip[idx] == r or t < (run.pickup_skip_temp[idx] or 0) then return end
		local o = Entity.GetAbsOrigin(r)
		if not o or math.abs((o.z or pos.z) - pos.z) > 260 then return end
		local d = (o - pos):Length2D()
		if d >= best_d or (shared.dc_spotlight_active and d > 100) then return end
		local healing = plates.is_regen(r)
		if regen and not healing then return end
		local hull = NPC.GetHullRadius(hero) or 24
		if not plates.step_safe(pos, o, hull) then return end
		if healing and hp_frac(hero) < 0.85 then
			if not plates.regen_lane(hero, pos, o, d, opts and opts.near)
				or (d > 95 and not plates.loot_route(hero, pos, o, d <= 185 and "hp" or "rune", t)) then return end
		end
		if opts and opts.avoid_mobs then
			local mobs_on = #fight.enemies(hero, o, 280)
			if mobs_on >= 2 or (mobs_on == 1 and d > 150) then return end
		end
		if opts and opts.in_spot and spot.active and spot.best
			and fight.dist(o.x, o.y, spot.best.x, spot.best.y) > (spot.best.r or 300) - 20 then return end
		if not ext.dodger_allows(hero, ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, o) then return end
		best, best_d, best_idx = r, d, idx
	end
	if Runes and Runes.GetAll then
		local ok_r, rlist = pcall(Runes.GetAll)
		if ok_r and type(rlist) == "table" then
			for _, r in pairs(rlist) do consider(r) end
		end
	end
	if not best and fight.aw_rune_spawn_t and t >= fight.aw_rune_spawn_t and t - fight.aw_rune_spawn_t < 7 then
		if t >= (run.aw_scan_at or 0) then
			run.aw_scan_at, run.aw_runes = t + 0.30, {}
			for _, en in pairs(fight.entities() or {}) do
				if en and Entities.Contains(en) then
					local cn = Entity.GetClassName(en)
					if cn == "C_DOTA_Item_Rune" or cn == "CDOTA_Item_Rune" then run.aw_runes[#run.aw_runes + 1] = en end
				end
			end
		end
		for _, r in ipairs(run.aw_runes or {}) do consider(r) end
	end
	for _, rec in ipairs(run.pickups or {}) do
		if rec.rune then consider(rec.e) end
	end
	if not best then
		if not regen or (run.rune_watch and run.rune_watch.regen) then run.rune_watch, run.rune_busy_since = nil, nil end
		return false
	end
	local rw = run.rune_watch
	if not rw or t < rw.seen or t - rw.seen > 0.85 or rw.regen ~= regen then
		rw, run.rune_busy_since = nil, t
	end
	if not rw or rw.e ~= best or rw.idx ~= best_idx then
		rw = {idx = best_idx, e = best, started = t, regen = regen}
		run.rune_watch = rw
	end
	rw.seen = t
	if regen and rw.retry and t >= rw.retry then
		run.pickup_skip_temp[best_idx] = t + 1.2
		run.rune_watch, run.rune_busy_since = nil, nil
		return false
	end
	if t - rw.started > 2.2 or t - run.rune_busy_since > 4.5 then
		run.rune_fail = run.rune_fail or {}
		run.rune_fail[best_idx] = (run.rune_fail[best_idx] or 0) + 1
		if run.rune_fail[best_idx] >= 2 then run.pickup_skip[best_idx] = best else run.pickup_skip_temp[best_idx] = t + 3 end
		run.rune_watch, run.rune_busy_since = nil, nil
		return false
	end
	if t < (rw.retry or 0) then return true end
	local sent = order(ORDER.DOTA_UNIT_ORDER_PICKUP_RUNE, best) == true
	if sent then
		rw.retry = t + (regen and (best_d <= 95 and 0.25 or 0.55) or math.min(0.65, 0.22 + best_d / 600))
		run.mv, run.last_move = nil, nil
		if regen then log("regen pickup", best_idx, string.format("d %.0f hp %.2f", best_d, hp_frac(hero))) end
	end
	return sent
end

