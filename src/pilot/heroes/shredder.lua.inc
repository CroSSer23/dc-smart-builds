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
fight.sh_saws = {}
function hb.sh_trees(hero, hx, hy, rng)
	local nearby = {}
	if not Trees then return nearby end
	local ok, trees
	if Trees.InRadius then
		ok, trees = pcall(Trees.InRadius, Entity.GetAbsOrigin(hero), rng, true)
		if ok and not trees then return nearby end
	end
	if not (ok and type(trees) == "table") and Trees.GetAll then ok, trees = pcall(Trees.GetAll) end
	if not ok or type(trees) ~= "table" then return nearby end
	for _, tree in ipairs(trees) do
		local pos = Entity.GetAbsOrigin(tree)
		if pos then
			local dx, dy = pos.x - hx, pos.y - hy
			local d2 = dx * dx + dy * dy
			if d2 > 0 and d2 <= rng * rng and Entity.IsAlive(tree) then
				local active = true
				if Tree and Tree.IsActive then
					local valid, flag = pcall(Tree.IsActive, tree)
					active = valid and flag
				end
				if active then nearby[#nearby + 1] = {dx = dx, dy = dy, d = math.sqrt(d2)} end
			end
		end
	end
	return nearby
end
function hb.sh_clear_chain(trees, nx, ny, length, radius)
	for _, tree in ipairs(trees) do
		local along = tree.dx * nx + tree.dy * ny
		if along > 0 and along < length - 1 and math.abs(tree.dx * ny - tree.dy * nx) <= radius then return false end
	end
	return true
end
function hb.sh_chain(hero, ctx, ab, escape)
	local hx, hy = origin(hero)
	local rng = hb.ab_range(hero, ab, 1050)
	local trees = hb.sh_trees(hero, hx, hy, rng)
	local hook = special(ab, {"chain_radius"})
	if hook <= 0 then hook = 90 end
	local radius = special(ab, {"radius"})
	if radius <= 0 then radius = 225 end
	local speed = special(ab, {"speed"})
	if speed <= 0 then speed = 2200 end
	local cp = fight.cast_delay(ab, 0)
	local best, bx, by = -math.huge, nil, nil
	for _, tree in ipairs(trees) do
		local d = tree.d
		if d >= 280 then
			local nx, ny = tree.dx / d, tree.dy / d
			local x, y = hx + tree.dx, hy + tree.dy
			local land, hits, score, gap = 0, 0, 0, 1000
			for _, u in ipairs(ctx.units) do
				local dx, dy = u.x - hx, u.y - hy
				local ld = math.min(1, cp + (d + math.max(0, dx * nx + dy * ny)) / speed)
				dx, dy = dx + (u.vx or 0) * ld, dy + (u.vy or 0) * ld
				local along = dx * nx + dy * ny
				local sep = dist(tree.dx, tree.dy, dx, dy)
				gap = math.min(gap, sep, dist(x, y, u.x, u.y))
				if sep < 260 then land = land + 1 end
				if not u.immune and along >= 50 and along <= d and math.abs(dx * ny - dy * nx) <= radius then
					hits, score = hits + 1, score + (u.weight or 1)
				end
			end
			local good = (escape and gap >= 440) or (not escape and land <= 2 and (hits >= 2 or score >= 2.8))
			local value = escape and (gap - d * 0.12) or (score - land * 0.65 - d * 0.001)
			if good and value > best and hb.sh_clear_chain(trees, nx, ny, d, hook) and fight.safe_dash(ctx, x, y, escape) then
				bx, by, best = x, y, value
			end
		end
	end
	if bx then return hb.cast_pos(ab, bx, by, ctx) end
	if hb.has_mod(hero, "modifier_item_dark_carnival_relic_lifeline_chain") then
		local ally = hb.best_ally(hero, rng, escape and "hurt" or "frontline", ctx.units)
		if ally then
			local x, y = origin(ally)
			local d = dist(hx, hy, x, y)
			local hurt = Entity.GetHealth(ally) < 0.58 * Entity.GetMaxHealth(ally)
			if d >= 250 and d <= rng and ((escape and hb.enemies_in(ctx.units, x, y, 440) == 0) or (not escape and hurt))
				and hb.sh_clear_chain(trees, (x - hx) / d, (y - hy) / d, d, hook) and fight.safe_dash(ctx, x, y, escape) then
				return hb.cast_pos(ab, x, y, ctx)
			end
		end
	end
	return false
end
function hb.sh_saw_target(hero, ctx, ab, units, focus, damage)
	local hx, hy = origin(hero)
	local speed = special(ab, {"speed", "projectile_speed"})
	if speed <= 0 then speed = 900 end
	local radius = special(ab, {"radius", "damage_radius"})
	if radius < 100 or radius > 600 then radius = 240 end
	local range = math.min(1080, hb.ab_range(hero, ab, 1200))
	local cp = fight.cast_delay(ab, 0)
	local delay = cp + (focus and math.min(range, dist(hx, hy, focus.x, focus.y)) or range) / speed
	local x, y
	for _ = 1, 2 do
		x, y = fight.best_circle(hx, hy, units, radius, range, delay, focus)
		if not x then return end
		local actual = cp + dist(hx, hy, x, y) / speed
		local delta = math.abs(actual - delay)
		delay = actual
		if delta < 0.08 then break end
	end
	local hp, hits, boss = 0, 0, false
	for _, u in ipairs(units) do
		local dx, dy = u.x + (u.vx or 0) * delay - x, u.y + (u.vy or 0) * delay - y
		if dx * dx + dy * dy <= (radius + (u.hull or 0) * 0.5) ^ 2 then
			hits, hp = hits + 1, hp + (u.hp or 0)
			if u.big or u.hero then boss = true end
		end
	end
	if boss or (hits >= (ctx.kiting and 3 or 2) and hp > damage * 1.8) then return x, y, radius, delay end
end
function hb.timber(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local t = GameRules.GetGameTime()
	local units, focus = {}, nil
	for _, u in ipairs(ctx.units) do
		if u.visible ~= false and not u.decoy and not u.attack_only and not u.immune then
			units[#units + 1] = u
			if u == ctx.focus then focus = u end
		end
	end
	local near, weight = hb.enemies_in(ctx.units, hx, hy, 420)
	local danger = ctx.hp < 0.42 and (near >= 2 or weight >= 2.8 or (near > 0 and ctx.hp < 0.25))
	local tc = hb.find_ab(hero, {"shredder_timber_chain_dc", "shredder_timber_chain"}, allow_fn)
	local can_chain = tc and not ctx.no_dash and hb.ready_ok(hero, tc, ctx)
	if not can_chain and danger and ctx.chain_escape and not ctx.no_dash and tc then
		can_chain = hb.ready_ok(hero, tc, {hero = hero, max_cast_point = 0.32, ward_n = ctx.ward_n})
	end
	if danger and can_chain then
		local ok, cp, inst = hb.sh_chain(hero, ctx, tc, true)
		if ok then return true, cp, inst end
	end
	local ra = hb.find_ab(hero, {"shredder_reactive_armor_dc", "shredder_reactive_armor"}, allow_fn)
	if ra and hb.ready_ok(hero, ra, ctx) and has(hb.ab_beh(ra), B_NO_TARGET)
		and (danger or near >= 3 or (near > 0 and (weight >= 2.8 or ctx.hp < 0.65))) then
		return hb.cast_nt(ra, ctx)
	end
	if #units == 0 then return false end
	local mana = NPC.GetMana(hero)
	local reserve = tc and Ability.GetLevel(tc) > 0 and (Ability.GetManaCost(tc) or 0) or 0
	local damage = attack_damage(hero)
	local wd = hb.find_ab(hero, {"shredder_whirling_death_dc", "shredder_whirling_death"}, allow_fn)
	if wd and hb.ready_ok(hero, wd, ctx) then
		local count, score, targets = fight.contact_targets(wd, units, hx, hy, 325)
		if count > 0 and (danger or mana >= reserve + (Ability.GetManaCost(wd) or 0))
			and (count >= 2 or score >= 2.8 or (ctx.mana >= 0.55 and (targets[1].hp or 0) > 2 * damage)) then
			return hb.cast_nt(wd, ctx)
		end
	end
	if ctx.kiting and ctx.hp < 0.25 then return false end
	local flame = hb.find_ab(hero, {"shredder_flamethrower", "shredder_flamethrower_dc"}, allow_fn)
	if flame and hb.ready_ok(hero, flame, ctx) and mana >= reserve + (Ability.GetManaCost(flame) or 0) then
		local length = special(flame, {"length", "range"})
		if length <= 0 then length = 600 end
		local width = special(flame, {"width"})
		if width <= 0 then width = 300 end
		local beh = hb.ab_beh(flame)
		if has(beh, B_POINT) then
			local x, y, sc, n = fight.best_line(hx, hy, units, width, length, 0, 0.2, focus)
			if x and (n >= 2 or sc >= 2.6) then return hb.cast_pos(flame, x, y, ctx) end
		elseif has(beh, B_NO_TARGET) then
			local nx, ny = hb.hero_forward(hero)
			if nx then
				local n, sc = 0, 0
				for _, u in ipairs(units) do
					local dx, dy = u.x - hx + (u.vx or 0) * 0.2, u.y - hy + (u.vy or 0) * 0.2
					local along = dx * nx + dy * ny
					if along >= 0 and along <= length and math.abs(dx * ny - dy * nx) <= width * 0.5 then
						n, sc = n + 1, sc + (u.weight or 1)
					end
				end
				if n >= 2 or sc >= 2.8 then return hb.cast_nt(flame, ctx) end
			end
		end
	end
	focus = focus or fight.nearest(hx, hy, units)
	for _, name in ipairs({"shredder_chakram", "shredder_chakram_2", "shredder_twisted_chakram"}) do
		local ch = hb.find_ab(hero, {name}, allow_fn)
		if ch and hb.ready_ok(hero, ch, ctx) then
			local drain = name ~= "shredder_twisted_chakram"
			local floor_mana = drain and math.max(reserve, NPC.GetMaxMana(hero) * 0.15) or reserve
			local left = mana - (Ability.GetManaCost(ch) or 0)
			if left >= floor_mana and (not drain or left > floor_mana) then
				local x, y, radius, flight = hb.sh_saw_target(hero, ctx, ch, units, focus, damage)
				if x then
					local ok, cp, inst = hb.cast_pos(ch, x, y, ctx)
					if ok then
						fight.sh_saws[name] = {owner = hero, pos = Vector(x, y, Entity.GetAbsOrigin(hero).z), at = t, retry = 0,
							land = t + math.min(1.5 + cp, flight), radius = radius}
					end
					return ok, cp, inst
				end
			end
		end
	end
	if t < (hb.tc_next or -99) - 1 then hb.tc_next = -99 end
	local rig = hb.has_mod(hero, "modifier_item_dark_carnival_relic_whirlwind_rig")
	if can_chain and ctx.hp >= (rig and 0.44 or 0.50) and not ctx.kiting and not ctx.trapped and t >= (hb.tc_next or -99) then
		local ok, cp, inst = hb.sh_chain(hero, ctx, tc, false)
		if ok then return ok, cp, inst end
		hb.tc_next = t + 0.6
	end
	return false
end
function fight.manual_chakram(ability)
	if not ability then return end
	local ok, name = pcall(Ability.GetName, ability)
	if ok and name then
		chakram_spot[name] = nil
		fight.sh_saws[name] = nil
	end
end
function fight.chakram_recall_reason(hero, saw, t)
	local tch = NPC.GetAbility(hero, "shredder_timber_chain_dc") or NPC.GetAbility(hero, "shredder_timber_chain")
	local reserve = tch and Ability.GetLevel(tch) > 0 and (Ability.GetManaCost(tch) or 0) or 0
	if NPC.GetMana(hero) <= math.max(NPC.GetMaxMana(hero) * 0.15, reserve) then return "mana" end
	local hx, hy = origin(hero)
	local pos = saw.pos
	if dist(hx, hy, pos.x, pos.y) > 1100 then return "range" end
	if t < saw.land then return nil end
	local useful = false
	for _, u in ipairs(fight.enemies(hero, pos, saw.radius + 165)) do
		if u.visible ~= false and not u.decoy and not u.attack_only and not u.immune
			and (dist(pos.x, pos.y, u.x, u.y) <= saw.radius + math.min(64, (u.hull or 24) * 0.5)
				or (t - saw.land < 6 and dist(pos.x, pos.y, u.x + (u.vx or 0) * 0.32, u.y + (u.vy or 0) * 0.32) <= saw.radius)) then
			if u.big or u.hero then return nil end
			useful = true
		end
	end
	if not useful then return "empty" end
	if t - saw.land >= 6 then return "reposition" end
	return nil
end
function fight.recall_chakram(hero, tag, push, moving)
	if not next(chakram_spot) and not next(fight.sh_saws) then return false end
	local t = GameRules.GetGameTime()
	for _, pair in ipairs(CHAKRAMS) do
		local name = pair[1]
		local saw = fight.sh_saws[name]
		if not saw and chakram_spot[name] then
			saw = {owner = hero, pos = chakram_spot[name], at = t, retry = 0, land = t + 0.8, radius = 240}
			fight.sh_saws[name] = saw
		end
		if saw and (saw.owner ~= hero or t < saw.at) then
			chakram_spot[name], fight.sh_saws[name] = nil, nil
		elseif saw then
			local back = NPC.GetAbility(hero, pair[2])
			if not back or Ability.IsHidden(back) then
				if (back and saw.visible) or t > saw.land + 3 then chakram_spot[name], fight.sh_saws[name] = nil, nil end
			else
				saw.visible = true
				if t >= saw.retry and (not moving or fight.cast_delay(back, 0) <= 0.03)
					and (not Ability.IsActivated or Ability.IsActivated(back)) and Ability.IsCastable(back, NPC.GetMana(hero)) then
					local reason = fight.chakram_recall_reason(hero, saw, t)
					if reason then
						saw.retry = t + 0.45
						if Ability.CastNoTarget(back, false, push == true, true, tag) ~= false then
							mark(back)
							return true, name, reason
						end
					end
				end
			end
		end
	end
	return false
end
