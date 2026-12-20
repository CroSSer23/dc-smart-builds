function plates.grab_nearby_rune(hero, max_r, opts)
	if not (hero and Entity.IsAlive(hero) and ORDER.DOTA_UNIT_ORDER_PICKUP_RUNE) then return false end
	local t = now()
	local pos = Entity.GetAbsOrigin(hero)
	if not pos then return false end
	run.pickup_skip = run.pickup_skip or {}
	run.pickup_skip_temp = run.pickup_skip_temp or {}
	local best, best_d, best_idx = nil, (max_r or 420), nil
	local function consider(r)
		if not (r and Entity.IsEntity(r) and Entities.Contains(r) and not Entity.IsDormant(r)) then return end
		local idx = Entity.GetIndex(r)
		if run.pickup_skip[idx] == r or t < (run.pickup_skip_temp[idx] or 0) then return end
		local o = Entity.GetAbsOrigin(r)
		if not o or math.abs((o.z or pos.z) - pos.z) > 260 then return end
		local d = (o - pos):Length2D()
		if d >= best_d or (shared.dc_spotlight_active and d > 100) then return end
		if shared.danger_at and (shared.danger_at(o.x, o.y) or 0) > 0.25 then return end
		if opts and opts.avoid_mobs then
			local mobs_on = #fight.enemies(hero, o, 280)
			if mobs_on >= 2 or (mobs_on == 1 and d > 150) then return end
		end
		if opts and opts.in_spot and spot.active and spot.best
			and fight.dist(o.x, o.y, spot.best.x, spot.best.y) > (spot.best.r or 300) - 20 then return end
		best, best_d, best_idx = r, d, idx
	end
	if Runes and Runes.GetAll then
		local ok_r, rlist = pcall(Runes.GetAll)
		if ok_r and type(rlist) == "table" then
			for _, r in pairs(rlist) do consider(r) end
		end
	end
	if not best and fight.aw_rune_spawn_t and t - fight.aw_rune_spawn_t < 7 and t >= (run.aw_scan_at or 0) then
		run.aw_scan_at = t + 0.30
		for _, en in pairs(fight.entities() or {}) do
			if en and Entity.IsEntity(en) then
				local cn = Entity.GetClassName(en)
				if cn == "C_DOTA_Item_Rune" or cn == "CDOTA_Item_Rune" then consider(en) end
			end
		end
	end
	for _, rec in ipairs(run.pickups or {}) do
		if rec.rune then consider(rec.e) end
	end
	if not best then
		run.rune_watch, run.rune_busy_since = nil, nil
		return false
	end
	run.rune_busy_since = run.rune_busy_since or t
	local rw = run.rune_watch
	if not rw or rw.idx ~= best_idx then
		rw = {idx = best_idx, started = t}
		run.rune_watch = rw
	end
	if t - rw.started > 2.2 or t - run.rune_busy_since > 4.5 then
		run.rune_fail = run.rune_fail or {}
		run.rune_fail[best_idx] = (run.rune_fail[best_idx] or 0) + 1
		if run.rune_fail[best_idx] >= 2 then run.pickup_skip[best_idx] = best else run.pickup_skip_temp[best_idx] = t + 3 end
		run.rune_watch, run.rune_busy_since = nil, t + 1.5
		return false
	end
	if t < (rw.retry or 0) then return true end
	local sent = order(ORDER.DOTA_UNIT_ORDER_PICKUP_RUNE, best) ~= false
	if sent then rw.retry = t + math.min(0.65, 0.22 + best_d / 600) end
	return sent
end

