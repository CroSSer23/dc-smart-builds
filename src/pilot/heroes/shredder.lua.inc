function hb.find_chain_tree(hx, hy, units, rng, escape_mode, dir_a, danger)
	if not Trees or not Trees.GetAll then return nil, nil end
	local ok_t, all_t = pcall(Trees.GetAll)
	if not (ok_t and type(all_t) == "table") then return nil, nil end
	local best_x, best_y, best_sc = nil, nil, -999
	local function unsafe_at(x, y)
		return danger ~= nil and ((danger(x, y) or 0) > 0 or (danger((hx + x) * 0.5, (hy + y) * 0.5) or 0) > 0)
	end
	local near = {}
	local r2 = (rng + 60) * (rng + 60)
	for i = 1, #all_t do
		local ok_n, live_n = true, true
		if Tree and Tree.IsActive then ok_n, live_n = pcall(Tree.IsActive, all_t[i]) end
		if ok_n and live_n and Entity.IsAlive(all_t[i]) then
			local np = Entity.GetAbsOrigin(all_t[i])
			if (np.x - hx) * (np.x - hx) + (np.y - hy) * (np.y - hy) <= r2 then near[#near + 1] = np end
		end
	end
	local function clear_path(tx, ty, d)
		local nx, ny = (tx - hx) / d, (ty - hy) / d
		for k = 1, #near do
			local rx, ry = near[k].x - hx, near[k].y - hy
			local along = rx * nx + ry * ny
			if along > 40 and along < d - 70 and math.abs(rx * ny - ry * nx) <= 90 then return false end
		end
		return true
	end
	for i = 1, #near do
		do
			local tp = near[i]
			local dx, dy = tp.x - hx, tp.y - hy
			local d = math.sqrt(dx * dx + dy * dy)
			if d >= 280 and d <= rng then
				local land_n = hb.enemies_in(units, tp.x, tp.y, 260)
				if escape_mode then
					if land_n == 0 then
						local sc = d * 0.01
						if dir_a then
							local cs = (dx * math.cos(dir_a) + dy * math.sin(dir_a)) / d
							sc = cs >= 0.35 and sc + cs * 10 or -999
						end
						if sc > best_sc and not unsafe_at(tp.x, tp.y) and clear_path(tp.x, tp.y, d) then best_sc, best_x, best_y = sc, tp.x, tp.y end
					end
				elseif land_n <= 2 then
					local nx, ny = dx / d, dy / d
					local hits, wsum = 0, 0
					for j = 1, #units do
						local u = units[j]
						local rx, ry = u.x - hx, u.y - hy
						local along = rx * nx + ry * ny
						if along >= 60 and along <= d - 40 then
							local side = math.abs(rx * ny - ry * nx)
							if side <= 220 then hits, wsum = hits + 1, wsum + (u.weight or 1) end
						end
					end
					if hits >= 2 or wsum >= 2.8 then
						local sc = wsum - land_n * 1.5 - d * 0.001
						if sc > best_sc and not unsafe_at(tp.x, tp.y) and clear_path(tp.x, tp.y, d) then best_sc, best_x, best_y = sc, tp.x, tp.y end
					end
				end
			end
		end
	end
	return best_x, best_y
end
function hb.timber(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local ra = hb.find_ab(hero, {"shredder_reactive_armor_dc", "shredder_reactive_armor"}, allow_fn)
	if ra and hb.ready_ok(hero, ra, ctx) and has(hb.ab_beh(ra), B_NO_TARGET) then
		if hb.enemies_in(units, hx, hy, 520) >= 1 then
			return hb.cast_nt(ra, ctx)
		end
	end
	local wd = hb.find_ab(hero, {"shredder_whirling_death_dc", "shredder_whirling_death"}, allow_fn)
	if wd and hb.ready_ok(hero, wd, ctx) then
		if fight.contact_targets(wd, units, hx, hy, 325) >= 1 then
			return hb.cast_nt(wd, ctx)
		end
	end
	local ch_list = {"shredder_chakram", "shredder_chakram_2", "shredder_twisted_chakram"}
	for i = 1, #ch_list do
		local ch = hb.find_ab(hero, {ch_list[i]}, allow_fn)
		if ch and hb.ready_ok(hero, ch, ctx) and NPC.GetMana(hero) - (Ability.GetManaCost(ch) or 0) >= NPC.GetMaxMana(hero) * 0.25 then
			local rng = hb.ab_range(hero, ch, 1200)
			local x, y, sc, hits = fight.best_circle(hx, hy, units, 240, rng, 0.4, ctx.focus)
			if x and (hits >= 2 or sc >= 2.2) then
				return hb.cast_pos(ch, x, y, ctx)
			end
		end
	end
	local tc = hb.find_ab(hero, {"shredder_timber_chain_dc", "shredder_timber_chain"}, allow_fn)
	local gt_tc = GameRules.GetGameTime()
	if gt_tc < (hb.tc_next or -99) - 1 then hb.tc_next = -99 end
	if gt_tc < (hb.tc_esc or -99) - 1 then hb.tc_esc = -99 end
	local escape = ctx.hp < 0.42 and hb.enemies_in(units, hx, hy, 350) >= 2
	if tc and hb.ready_ok(hero, tc, ctx) and (gt_tc >= (hb.tc_next or -99) or (escape and gt_tc >= (hb.tc_esc or -99))) then
		local rng = hb.ab_range(hero, tc, 1050)
		local dz = ctx.danger_fn or rd.shared.danger_at
		if escape then
			local ex, ey, en = 0, 0, 0
			for i = 1, #units do
				if dist(hx, hy, units[i].x, units[i].y) <= 600 then ex, ey, en = ex + units[i].x, ey + units[i].y, en + 1 end
			end
			local tx, ty = hb.find_chain_tree(hx, hy, units, rng, true, en > 0 and math.atan(hy - ey / en, hx - ex / en) or nil, dz)
			if not tx and en > 0 then tx, ty = hb.find_chain_tree(hx, hy, units, rng, true, nil, dz) end
			if tx and en > 0 and not fight.safe_dash(ctx, tx, ty, true) then tx, ty = hb.find_chain_tree(hx, hy, units, rng, true, nil, dz) end
			if tx and fight.safe_dash(ctx, tx, ty, true) then return hb.cast_pos(tc, tx, ty, ctx) end
			hb.tc_next = gt_tc + 0.6
			hb.tc_esc = gt_tc + 0.6
		elseif ctx.hp >= 0.50 and not ctx.kiting then
			local tx, ty = hb.find_chain_tree(hx, hy, units, rng, false, nil, dz)
			if tx and fight.safe_dash(ctx, tx, ty) then return hb.cast_pos(tc, tx, ty, ctx) end
			hb.tc_next = gt_tc + 0.6
		end
	end
	return false
end
