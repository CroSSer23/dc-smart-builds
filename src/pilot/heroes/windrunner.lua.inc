function hb.wr_shackle(hero, ab, ctx, hx, hy)
	local reach = hb.ab_range(hero, ab, 800)
	local speed = special(ab, {"arrow_speed"})
	local angle = special(ab, {"shackle_angle"})
	local behind = special(ab, {"shackle_distance"})
	local edge = math.cos(math.rad(angle > 0 and angle or 23))
	if behind <= 0 then behind = 575 end
	local cp = Ability.GetCastPoint(ab, false) or 0
	local twine = hb.rlc(hero, "sunbreeze_twine")
	local fid = ctx.focus and ctx.focus.npc
	local function value(u)
		if not twine then return u.weight or 1 end
		return (u.weight or 1) + (fight.elite(u) and 4 or 0.4)
	end
	local trees
	local best, rank = nil, -math.huge
	for _, u in ipairs(ctx.units) do
		local d = dist(hx, hy, u.x, u.y)
		if u.npc and not u.immune and not u.attack_only and not u.decoy and u.visible ~= false and (u.hp or 1) > 0 and d <= reach then
			local t = math.min(1.2, cp + d / (speed > 0 and speed or 1650))
			local x, y = u.x + (u.vx or 0) * t, u.y + (u.vy or 0) * t
			local dx, dy = x - hx, y - hy
			local len = math.max(1, dist(hx, hy, x, y))
			local score = value(u) + (u.npc == fid and 0.3 or 0)
			local linked = false
			local function in_cone(vx, vy)
				local gap = vx * vx + vy * vy
				return gap > 1 and gap <= behind * behind and dx * vx + dy * vy >= edge * len * math.sqrt(gap)
			end
			for _, v in ipairs(ctx.units) do
				if v ~= u and not (v.immune or v.attack_only or v.decoy) and v.visible ~= false and (v.hp or 1) > 0 then
					if in_cone(v.x + (v.vx or 0) * t - x, v.y + (v.vy or 0) * t - y) then
						linked = true
						score = score + value(v) + 0.5
					end
				end
			end
			if not linked and #ctx.units > 1 and score + 1 > rank then
				trees = trees or hb.sh_trees(hero, hx, hy, reach + behind + 400)
				for _, tree in ipairs(trees) do
					if in_cone(hx + tree.dx - x, hy + tree.dy - y) then
						score = score + 1
						break
					end
				end
			end
			if score > rank then best, rank = u, score end
		end
	end
	return best
end
function fight.finish_windrunner(hero, ctx)
	local ps = hb.find_ab(hero, {"windrunner_powershot_dc", "windrunner_powershot"})
	if not ps or ctx.hp < 0.48 or not hb.ready_ok(hero, ps, ctx) or not hb.can_channel(ctx, 320) then return false end
	local raw = hb.listed_damage(ps, {"powershot_damage", "damage"})
	local speed, range = special(ps, {"arrow_speed"}), special(ps, {"arrow_range"})
	local width, loss = special(ps, {"arrow_width"}), special(ps, {"damage_reduction"})
	if speed <= 0 then speed = 3000 end
	if range <= 0 then range = 3000 end
	if width <= 0 then width = 125 end
	if loss <= 0 then loss = 20 end
	if loss > 1 then loss = loss / 100 end
	local hx, hy = origin(hero)
	local prep = (Ability.GetCastPoint(ps, false) or 0) + 1.0
	local x, y, best
	for _, u in ipairs(ctx.units) do
		if fight.captain_prey(u) then
			local dx, dy, eta = hb.intercept(u, hx, hy, prep, speed, range)
			if dx and (not best or eta < best) then
				local ahead = hb.ahead(ctx, u, hx + dx, hy + dy, width, prep, speed)
				if hb.magic_finish(hero, u, raw * math.max(0, 1 - loss) ^ ahead, eta) then
					x, y, best = hx + dx, hy + dy, eta
				end
			end
		end
	end
	return x ~= nil and hb.cast_pos(ps, x, y, ctx)
end
function hb.windrunner(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local wr = hb.find_ab(hero, {"windrunner_windrun_dc", "windrunner_windrun"}, allow_fn)
	if wr and hb.ready_ok(hero, wr, ctx) then
		local global_a = fight.has_relic(hero, "bladed_fletchettes")
		if ctx.hp < 0.72 or ctx.kiting or hb.enemies_in(units, hx, hy, 400) >= 1 or (global_a and #units >= 2) then
			return hb.cast_nt(wr, ctx)
		end
	end
	local gf = hb.find_ab(hero, {"windrunner_gale_force_dc", "windrunner_gale_force"}, allow_fn)
	if gf and hb.ready_ok(hero, gf, ctx) then
		local rng = hb.ab_range(hero, gf, 1200)
		local x, y, _, hits = fight.best_circle(hx, hy, units, 450, rng, 0.2, ctx.focus)
		if x and (hits >= 3 or (hb.enemies_in(units, hx, hy, 420) >= 2)) then
			local dx, dy = x - hx, y - hy
			local dl = math.max(1, math.sqrt(dx * dx + dy * dy))
			return hb.cast_vec(gf, x, y, x + (dx / dl) * 500, y + (dy / dl) * 500, ctx)
		end
	end
	local sh = hb.find_ab(hero, {"windrunner_shackleshot_dc", "windrunner_shackleshot"}, allow_fn)
	if sh and hb.ready_ok(hero, sh, ctx) then
		local u = hb.wr_shackle(hero, sh, ctx, hx, hy)
		if u then return hb.cast_tgt(sh, u.npc, ctx) end
	end
	local ffc = hb.find_ab(hero, {"windrunner_focusfire_cancel_dc", "windrunner_focusfire_cancel"}, allow_fn)
	if ffc and not ctx.boss_fight and hb.ready_ok(hero, ffc, ctx) and not Ability.IsHidden(ffc) and hb.enemies_in(units, hx, hy, fighting_range(ctx) + 250) == 0 then
		return hb.cast_nt(ffc, ctx)
	end
	local ff = hb.find_ab(hero, {"windrunner_focusfire_dc", "windrunner_focusfire", "windranger_focusfire_dc", "windranger_focusfire",
		"windrunner_focus_fire_dc", "windrunner_focus_fire", "windranger_focus_fire_dc", "windranger_focus_fire"}, allow_fn)
	if ff and not ctx.kiting and not ctx.dodge_pending and hb.ready_ok(hero, ff, ctx) and not hb.has_mod(hero, "modifier_windrunner_focusfire") and precious_ok(ctx) then
		local rng = hb.ab_range(hero, ff, 600)
		local tteam = Ability.GetTargetTeam(ff) or 0
		local can_whirl = has(tteam, TEAM_FRIENDLY_BIT) or hb.rlc(hero, "scattering_prism")
		local fbig = ctx.focus and ctx.focus.big and not ctx.focus.immune
		if can_whirl and not ctx.boss_fight and not fbig and #units >= 3 and hb.enemies_in(units, hx, hy, fighting_range(ctx) + 150) >= 2 then
			return hb.cast_tgt(ff, hero, ctx)
		end
		local u
		if ctx.boss_fight then
			if fight.boss_available(ctx.boss_u) and dist(hx, hy, ctx.boss_u.x, ctx.boss_u.y) <= rng then u = ctx.boss_u end
		else
			u = fight.best_unit(hx, hy, units, rng, 0, ctx.focus, false)
		end
		if fight.volley_target(u, true) and (u.big or u.hero or (u.hp or 0) >= attack_damage(hero) * 3.0) then
			return hb.cast_tgt(ff, u.npc, ctx)
		end
	end
	local ps = hb.find_ab(hero, {"windrunner_powershot_dc", "windrunner_powershot"}, allow_fn)
	if ps and hb.ready_ok(hero, ps, ctx) and ctx.hp >= 0.48 and hb.chanok(ctx, 320) and hb.can_channel(ctx, 320) then
		local sinew = hb.rlc(hero, "behemoths_sinew")
		local speed = special(ps, {"arrow_speed"})
		if speed <= 0 then speed = 3000 end
		local range = special(ps, {"arrow_range"})
		if range <= 0 then range = 3000 end
		local radius = special(ps, {"arrow_width"})
		if radius <= 0 then radius = 125 end
		local prep = (Ability.GetCastPoint(ps, false) or 0) + 1.0
		local targets, pref, best_hp = {}, nil, math.huge
		for _, u in ipairs(units) do
			if fight.volley_target(u) then
				local dx, dy, eta = hb.intercept(u, hx, hy, prep, speed, range)
				if dx and fight.expected_health(u, Entity.GetHealth(u.npc), GameRules.GetGameTime(), eta) > 0 then
					local p = {x = hx + dx, y = hy + dy, npc = u.npc, vx = 0, vy = 0, hull = u.hull or 24, weight = u.weight or 1}
					targets[#targets + 1] = p
					if sinew and fight.elite(u) and u.hp and u.hp < best_hp and u.hp <= math.max(1, Entity.GetMaxHealth(u.npc)) * 0.55 then
						pref, best_hp = p, u.hp
					end
				end
			end
		end
		if pref then return hb.cast_pos(ps, pref.x, pref.y, ctx) end
		local x, y, sc, hits = fight.best_line(hx, hy, targets, radius * 2, range, 0, 0, ctx.focus)
		if x and (hits >= 2 or sc >= 2.2 or (sinew and sc >= 1.5)) then
			return hb.cast_pos(ps, x, y, ctx)
		end
	end
	return false
end
