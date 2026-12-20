local function inv_micro_forges(hero, ctx, t)
	if not ctx.focus or t < (invoker_mem.forge_micro_at or 0) then return end
	invoker_mem.forge_micro_at = t + 0.55
	local forges = inv_count_forged(hero)
	if #forges == 0 then return end
	local player = ctx.player or Players.GetLocal()
	if not player then return end
	local tgt = ctx.focus.npc
	for i = 1, #forges do
		local f = forges[i]
		if not NPC.IsAttacking(f) then
			pcall(Player.AttackTarget, player, f, tgt, false, false, true, ctx.tag)
		end
	end
end

local function inv_eval_cast(hero, canon, ab, ctx, do_cast)
	local t = GameRules.GetGameTime()
	local hx, hy = origin(hero)
	local hz = Entity.GetAbsOrigin(hero).z
	local units = ctx.units or {}
	local bonus = NPC.GetCastRangeBonus(hero) or 0
	local push = ctx.push == true

	if canon == "invoker_ghost_walk" then
		if inv_is_invis(hero) then return false, 0 end
		local near = fight.nearest(hx, hy, units)
		if (ctx.hp or 1) > 0.30 or not near or dist(hx, hy, near.x, near.y) > 580 then return false, 0 end
		if do_cast and ab then
			Ability.CastNoTarget(ab, false, push, true, ctx.tag)
			mark(ab)
			inv_record_cast(canon, ab, t)
			invoker_mem.wex_burst_until = t + 0.95
			return true, 0.05
		end
		return true, 1000
	end

	if #units == 0 then return false, 0 end
	local near = fight.nearest(hx, hy, units)
	local near_d = near and dist(hx, hy, near.x, near.y) or 9999

	if canon == "invoker_forge_spirit" then
		if near_d > 1600 then return false, 0 end
		local forges = inv_count_forged(hero)
		local _, lv = inv_orb_info(hero)
		local cap = (lv.Q >= 4 and lv.E >= 4) and 2 or 1
		if #forges >= cap then return false, 0 end
		if do_cast and ab then
			Ability.CastNoTarget(ab, false, push, true, ctx.tag)
			mark(ab)
			inv_record_cast(canon, ab, t)
			return true, 0.05
		end
		return true, (#forges == 0 and 92 or 66)
	elseif canon == "invoker_alacrity" then
		if near_d > 1600 then return false, 0 end
		local tgt = nil
		if not NPC.HasModifier(hero, "modifier_invoker_alacrity") then
			tgt = hero
		else
			local team = Entity.GetTeamNum(hero)
			local ok_a, allies = pcall(Heroes.InRadius, Vector(hx, hy, hz), 650 + bonus, team, Enum.TeamType.TEAM_FRIEND, true, true)
			if ok_a and type(allies) == "table" then
				for i = 1, #allies do
					local a = allies[i]
					if a ~= hero and Entity.IsAlive(a) and not NPC.IsIllusion(a) and not NPC.HasModifier(a, "modifier_invoker_alacrity") then
						tgt = a; break
					end
				end
			end
		end
		if not tgt then return false, 0 end
		if do_cast and ab then
			Ability.CastTarget(ab, tgt, false, push, true, ctx.tag)
			mark(ab)
			inv_record_cast(canon, ab, t)
			return true, 0.05
		end
		return true, (tgt == hero and 94 or 74)
	elseif canon == "invoker_chaos_meteor" then
		local range = math.max(ab and Ability.GetCastRange(ab) or 700, 700) + bonus
		local x, y, score, hits = fight.best_line(hx, hy, units, 275, math.min(range + 500, 1250), 300, 1.15, ctx.focus)
		if not x or hits <= 0 then
			x, y, score, hits = fight.best_circle(hx, hy, units, 275, range, 1.15, ctx.focus)
		end
		if not x or hits <= 0 then return false, 0 end
		if hits < 2 and score < 2.0 and not ctx.big and (ctx.mana or 1) < 0.25 then return false, 0 end
		if do_cast and ab then
			local cp = inv_clamp_pos(hx, hy, x, y, math.max(300, range - 25), hz)
			Ability.CastPosition(ab, cp, false, push, true, ctx.tag)
			mark(ab)
			inv_record_cast(canon, ab, t)
			invoker_mem.meteor_at = t
			return true, 0.05
		end
		local prio = 88 + math.min(18, hits * 3) + ((t - (invoker_mem.tornado_at or -99) <= 2.3) and 14 or 0)
		return true, prio
	elseif canon == "invoker_deafening_blast" then
		local range = math.max(ab and Ability.GetCastRange(ab) or 1000, 950) + bonus
		local x, y, score, hits = fight.best_line(hx, hy, units, 250, math.min(range, 1100), 1100, 0.15, ctx.focus)
		if not x or hits <= 0 then return false, 0 end
		local post_meteor = (t - (invoker_mem.meteor_at or -99)) <= 2.4
		local close_n = 0
		for i = 1, #units do
			if dist(hx, hy, units[i].x, units[i].y) <= 460 then close_n = close_n + 1 end
		end
		local peel = close_n >= 2 or ((ctx.hp or 1) < 0.55 and close_n >= 1)
		if not post_meteor and not peel and hits < 2 and score < 2.0 and not ctx.big and (ctx.mana or 1) < 0.25 then return false, 0 end
		if do_cast and ab then
			local cp = inv_clamp_pos(hx, hy, x, y, math.max(300, range - 25), hz)
			Ability.CastPosition(ab, cp, false, push, true, ctx.tag)
			mark(ab)
			inv_record_cast(canon, ab, t)
			return true, 0.05
		end
		local prio = post_meteor and 112 or (peel and 85 or (70 + math.min(14, hits * 2)))
		return true, prio
	elseif canon == "invoker_emp" then
		if ab and (not Entities.Contains(ab) or not fight.is_ab(ab)) then return false, 0 end
		local ok_r, cr = false, 0
		if ab then ok_r, cr = pcall(Ability.GetCastRange, ab) end
		local range = math.max((ok_r and cr) or 950, 950) + bonus
		local radius = ab and special(ab, {"area_of_effect"}) or 0
		if radius <= 0 then radius = 675 end
		local targets, focus = {}, nil
		for _, u in ipairs(units) do
			if fight.volley_target(u) then
				targets[#targets + 1] = u
				if u == ctx.focus then focus = u end
			end
		end
		local x, y, score, hits = fight.best_circle(hx, hy, targets, radius, range - 20, 1.2, focus)
		if not x or hits <= 0 then return false, 0 end
		if #targets >= 3 and hits < #targets then
			local wave = {}
			for i, u in ipairs(targets) do
				wave[i] = {x=u.x, y=u.y, vx=u.vx, vy=u.vy, hull=u.hull, weight=1}
			end
			local wx, wy, _, count = fight.best_circle(hx, hy, wave, radius, range - 20, 1.2, nil)
			if count > hits then x, y, hits = wx, wy, count end
		end
		local torn = invoker_mem.tornado_at
		local post_torn = torn and t >= torn and t - torn <= 2.2
		if hits == 1 and score < 2.2 and not post_torn and not ctx.big then
			if (ctx.mana or 1) > 0.72 then return false, 0 end
			local drain = false
			for _, u in ipairs(targets) do
				if dist(x, y, u.x + u.vx * 1.2, u.y + u.vy * 1.2) <= radius + u.hull * 0.5
					and Entities.Contains(u.npc) and (NPC.GetMana(u.npc) or 0) > 0 then
					drain = true
					break
				end
			end
			if not drain then return false, 0 end
		end
		if do_cast and ab then
			local cp = inv_clamp_pos(hx, hy, x, y, math.max(400, range - 20), hz)
			if inv_safe_cast_pos(hero, ab, cp, push, ctx.tag) then
				pcall(mark, ab)
				inv_record_cast(canon, ab, t)
				return true, 0.05
			end
			invoker_mem.fail_until[canon] = t + 0.25
			return false, 0
		end
		local prio = post_torn and 98 or (74 + math.min(16, hits * 2) + ((ctx.mana or 1) < 0.55 and 12 or 0))
		return true, prio
	elseif canon == "invoker_tornado" then
		local meteor_hot = (t - (invoker_mem.meteor_at or -99)) < 2.2
		if meteor_hot and (ctx.hp or 1) > 0.38 then return false, 0 end
		local ok_r, cr = false, 0
		if ab then ok_r, cr = pcall(Ability.GetCastRange, ab) end
		local range = math.max((ok_r and cr) or 1400, 1200) + bonus
		local eff_len = math.min(2000, range)
		local x, y, score, hits = fight.best_line(hx, hy, units, 200, eff_len, 1000, 0.15, ctx.focus)
		if not x or (hits < 2 and score < 2.2 and not ctx.big and (ctx.hp or 1) > 0.45) then return false, 0 end
		if do_cast and ab then
			local cp = inv_clamp_pos(hx, hy, x, y, math.max(400, eff_len - 80), hz)
			if inv_safe_cast_pos(hero, ab, cp, push, ctx.tag) then
				pcall(mark, ab)
				inv_record_cast(canon, ab, t)
				invoker_mem.tornado_at = t
				return true, 0.05
			end
			invoker_mem.fail_until[canon] = t + 0.25
			return false, 0
		end
		local prio = ((ctx.hp or 1) < 0.45 and near_d < 420) and 92 or (72 + math.min(14, hits * 2))
		return true, prio
	elseif canon == "invoker_sun_strike" then
		local is_cata = ab and inv_has_cataclysm(hero, ab) and (ctx.heroes or 0) >= 1
		if is_cata then
			if do_cast and ab then
				Ability.CastTarget(ab, hero, false, push, true, ctx.tag)
				mark(ab)
				inv_record_cast(canon, ab, t)
				return true, 0.05
			end
			return true, 96
		end
		local best_u, best_sc = nil, -1
		for i = 1, #units do
			local u = units[i]
			local spd = math.sqrt((u.vx or 0) ^ 2 + (u.vy or 0) ^ 2)
			local sc = u.weight + (u.big and 3 or 0) + (spd < 85 and 2.2 or 0)
			if disabled(u.npc) or NPC.HasModifier(u.npc, "modifier_invoker_tornado") or NPC.HasModifier(u.npc, "modifier_invoker_ice_wall_slow_debuff") then
				sc = sc + 4.5
			end
			if sc > best_sc then best_sc, best_u = sc, u end
		end
		local x, y, score, hits = fight.best_circle(hx, hy, units, 180, 2000, 1.35, best_u or ctx.focus)
		if not x or hits <= 0 then return false, 0 end
		if not ctx.big and hits < 2 and score < 1.8 and (ctx.mana or 1) < 0.45 then return false, 0 end
		if do_cast and ab then
			if inv_safe_cast_pos(hero, ab, Vector(x, y, hz), push, ctx.tag) then
				pcall(mark, ab)
				inv_record_cast(canon, ab, t)
				return true, 0.05
			end
			invoker_mem.fail_until[canon] = t + 0.25
			return false, 0
		end
		local post_torn = (t - (invoker_mem.tornado_at or -99)) <= 2.3
		return true, (post_torn and 88 or (68 + (ctx.big and 10 or 0)))
	elseif canon == "invoker_ice_wall" then
		if ab and inv_has_quas_scepter(hero, ab) then
			local vcr = math.max(Ability.GetLevelSpecialValueFor(ab, "vector_cast_range", 1) or 900, 700) + bonus
			local x, y, score, hits = fight.best_circle(hx, hy, units, 260, vcr, 0.25, ctx.focus)
			if not x or (hits < 2 and score < 2.5 and not ctx.big) then return false, 0 end
			if do_cast then
				local player = ctx.player or Players.GetLocal()
				if not player then return false, 0 end
				local sp = inv_clamp_pos(hx, hy, x, y, vcr - 30, hz)
				local dx, dy = sp.x - hx, sp.y - hy
				local dl = math.sqrt(dx * dx + dy * dy)
				if dl < 1 then dx, dy, dl = 1, 0, 1 end
				local ep = Vector(sp.x + dx / dl * 550, sp.y + dy / dl * 550, hz)
				Player.PrepareUnitOrders(player, Enum.UnitOrder.DOTA_UNIT_ORDER_VECTOR_TARGET_POSITION, nil, ep, ab,
					Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, hero, false, false, push, true, ctx.tag)
				Player.PrepareUnitOrders(player, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_POSITION, nil, sp, ab,
					Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, hero, false, false, push, true, ctx.tag)
				mark(ab)
				inv_record_cast(canon, ab, t)
				return true, 0.05
			end
			return true, 76
		end
		local close_n, cx, cy, tw = 0, 0, 0, 0
		for i = 1, #units do
			local u = units[i]
			local d = dist(hx, hy, u.x, u.y)
			if d <= 520 then
				close_n = close_n + 1
				cx, cy = cx + u.x * u.weight, cy + u.y * u.weight
				tw = tw + u.weight
			end
		end
		if close_n == 0 then return false, 0 end
		cx, cy = cx / math.max(0.01, tw), cy / math.max(0.01, tw)
		if not do_cast then
			return true, (84 + math.min(18, close_n * 3))
		end
		if not ab then return false, 0 end
		local fx, fy = inv_hero_forward(hero)
		local dx, dy = cx - hx, cy - hy
		local dl = math.sqrt(dx * dx + dy * dy)
		local facing_ok = true
		if fx and dl > 10 then
			facing_ok = (fx * (dx / dl) + fy * (dy / dl)) >= 0.45
		end
		if not facing_ok and not ctx.kiting and t >= (invoker_mem.wall_turn_until or 0) then
			local player = ctx.player or Players.GetLocal()
			if player then
				local step_p = Vector(hx + dx / dl * 55, hy + dy / dl * 55, hz)
				Player.PrepareUnitOrders(player, Enum.UnitOrder.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, step_p, nil,
					Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, hero, false, false, push, true, ctx.tag)
				invoker_mem.wall_turn_until = t + 0.16
				return true, 0.09
			end
		end
		Ability.CastNoTarget(ab, false, push, true, ctx.tag)
		mark(ab)
		inv_record_cast(canon, ab, t)
		return true, 0.05
	elseif canon == "invoker_cold_snap" then
		local ok_r, cr = false, 0
		if ab then ok_r, cr = pcall(Ability.GetCastRange, ab) end
		local strict = ctx.tag == "dc_selfplay" and ctx.kiting == true and not ctx.dodge_only
		local range = (strict and ok_r and cr and cr > 0 and cr or math.max((ok_r and cr) or 1000, 950)) + bonus
		local u = fight.best_unit(hx, hy, units, range, 0, ctx.focus, true, strict)
		if not u or (not u.big and not u.hero and u.hp < attack_damage(hero) * 1.2) or not fight.target_ready(ctx, ab, u.npc) then return false, 0 end
		if do_cast and ab then
			if inv_safe_cast_target(hero, ab, u.npc, push, ctx.tag) then
				pcall(mark, ab)
				inv_record_cast(canon, ab, t)
				return true, 0.05
			end
			invoker_mem.fail_until[canon] = t + 0.25
			return false, 0
		end
		return true, ((u.big or u.hero) and 90 or 76)
	end
	return false, 0
end

