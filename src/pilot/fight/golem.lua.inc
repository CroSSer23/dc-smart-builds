do
	local G = {}
	hb.golem = G

	function G.is(name)
		return name == "npc_dota_warlock_golem_dc" or name == "npc_dota_warlock_golem"
	end

	function G.owned(hero, npc, pid)
		return fight.golem_owned(hero, npc, pid)
	end

	function G.on(key)
		return fight.summon_ui[key]:Get()
	end

	local function live(u)
		return u and Entity.IsEntity(u) and Entity.IsAlive(u) and not Entity.IsDormant(u)
	end

	local function order(s, t, mode, pos, target)
		local attack = target ~= nil
		local repeated = s.mode == mode and (attack and s.target == target or
			not attack and s.dest and (pos.x - s.dest.x) ^ 2 + (pos.y - s.dest.y) ^ 2 < 72 ^ 2)
		if repeated then
			if attack and NPC.IsAttacking(s.npc) then return true end
			if t < s.sent + (attack and 0.72 or mode == "dodge" and 0.22 or 0.58) then return true end
		end
		if s.failed and t < s.failed + 0.07 then return false end
		local kind = attack and Enum.UnitOrder.DOTA_UNIT_ORDER_ATTACK_TARGET or Enum.UnitOrder.DOTA_UNIT_ORDER_MOVE_TO_POSITION
		local ok, accepted = pcall(Player.PrepareUnitOrders, G.player, kind, target, pos or Vector(0, 0, 0), nil,
			Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, s.npc, false, false, false, true, G.tag)
		if ok and accepted ~= false then
			s.mode, s.dest, s.target, s.sent = mode, pos, target, t
			s.probe = pos and Entity.GetAbsOrigin(s.npc) or nil
		else
			s.failed = t
			mode = "rejected"
		end
		if G.run and G.run._ui_debug and Log and Log.Write and (not s.logged or t >= s.logged + 2 or
			(s.last_log ~= mode and t > s.logged + 0.45)) then
			s.logged, s.last_log = t, mode
			Log.Write(string.format("[SelfPlay] %.1f golem #%d %s gap=%.0f %s", t, Entity.GetIndex(s.npc), mode,
				s.distance or 0, target and NPC.GetUnitName(target) or string.format("%.0f,%.0f", pos.x, pos.y)))
		end
		return ok and accepted ~= false
	end
	G.order = order

	local function physical(h)
		return h.sh ~= "tracking" and not h.precaution
	end

	local function route(field, p, d, t, ms, hull)
		return field.eval_segment(p.x, p.y, d.x, d.y, t, ms, physical, 0.06, {lag = 0.045, hull = hull})
	end

	local function escape(field, s, p, t, ms, hull, q, goal, avoid, plan_only)
		local h = q.primary
		local reach = math.min(530, math.max(122, (q.max_dout or 0) + 52))
		local center = q.safe_zone
		local tx, ty = goal.x - p.x, goal.y - p.y
		local best, value
		local function consider(x, y)
			local d = dist(x, y, p.x, p.y)
			if d < 25 then return end
			local dest = Vector(x, y, p.z)
			if not fight.clear_line(p, dest) then return end
			local seg = route(field, p, dest, t, ms, hull)
			local risk = seg.end_danger * 8000 + (seg.imminent_mid and 4000 or 0) + seg.exposure * 1200
			local score = risk + d * 0.65 + dist(x, y, goal.x, goal.y) * 0.43
			if center and q.outside_safe then score = score + dist(x, y, center.x, center.y) * 3 end
			if seg.outside_safe then score = score + 9000 end
			if s.stuck and t < s.stuck.until_t and (x - p.x) * s.stuck.x + (y - p.y) * s.stuck.y > d * 0.86 then score = score + 5000 end
			if not value or score < value then value, best = score, dest end
		end
		if center and q.outside_safe then
			local dx, dy = center.x - p.x, center.y - p.y
			local k = math.min(1, 490 / math.max(1, math.sqrt(dx * dx + dy * dy)))
			consider(p.x + dx * k, p.y + dy * k)
		end
		if h and h.ux and h.uy then
			consider(p.x - h.uy * reach, p.y + h.ux * reach)
			consider(p.x + h.uy * reach, p.y - h.ux * reach)
		end
		if h and h.x and h.y and h.sh ~= "capsule" then tx, ty = p.x - h.x, p.y - h.y end
		local angle = math.atan(ty, tx)
		if avoid then reach = math.max(reach, 192) end
		for i = 0, 11 do
			local a = angle + i * math.pi / 6
			consider(p.x + math.cos(a) * reach, p.y + math.sin(a) * reach)
		end
		if best and (not avoid or value < 4000) then
			if plan_only then return best end
			if order(s, t, "dodge", best, nil) then s.hold = t + math.min(0.35, dist(p.x, p.y, best.x, best.y) / ms) end
			return true
		end
		return false
	end

	local function dodger_on()
		local shared = __require("assets.dc_shared")
		return not shared.auto_dodge_v4 or shared.auto_dodge_v4:Get()
	end

	local function command(s, t, hero, anchor, alive)
		local npc = s.npc
		if not live(npc) or Entity.GetTeamNum(npc) ~= Entity.GetTeamNum(hero) then return end
		if NPC.IsStunned and NPC.IsStunned(npc) then return end
		local p = Entity.GetAbsOrigin(npc)
		if not p then return end
		local field = __require("assets.dc_hazard")
		local ms = math.max(100, NPC.GetMoveSpeed(npc) or 340)
		local hull = math.max(16, NPC.GetHullRadius(npc) or 30)
		local gap = dist(p.x, p.y, anchor.x, anchor.y)
		s.distance = gap
		if s.stuck and t >= s.stuck.until_t then s.stuck = nil end
		if s.dest and t >= s.sent + 0.20 and s.probe then
			local dx, dy = s.dest.x - p.x, s.dest.y - p.y
			local d = math.sqrt(dx * dx + dy * dy)
			if d > 70 and (p.x - s.probe.x) ^ 2 + (p.y - s.probe.y) ^ 2 < 16 ^ 2 then
				s.stuck = {x = dx / d, y = dy / d, until_t = t + 0.48}
			end
			s.probe = nil
		end
		local dodge = G.on("dodge") and dodger_on()
		local check = dodge and (#field.active_list() > 0 or #field.safe_zones() > 0)
		local q
		if check then
			q = field.query(p.x, p.y, t, physical, 0, nil, hull)
			if q.outside_safe or (q.danger > 0 and q.min_tti <= math.max(0.82, (q.max_dout or 0) / ms + 0.28)) then
				if s.mode == "dodge" and s.dest and t < s.sent + 0.16 and not s.stuck then return end
				escape(field, s, p, t, ms, hull, q, anchor, false)
				return
			end
		end
		if s.hold and t < s.hold and dodge then return end
		local r = G.run
		local leaving = alive and r and (r.task == "backstage" or r.task == "to_exit" or r.task == "hold" or r.task == "rush_door")
		local leash = leaving and 410 or 870
		if alive and gap > leash then s.returning = true end
		if gap < 310 or not alive then s.returning = false end
		local target = not s.returning and s.focus or nil
		if target and not live(target) then s.focus, target = nil, nil end
		local dest = target and Entity.GetAbsOrigin(target)
		if dest and (dist(dest.x, dest.y, anchor.x, anchor.y) > (leaving and 435 or 1230) or
			dist(dest.x, dest.y, p.x, p.y) > (leaving and 370 or 1460)) then target, dest = nil, nil end
		if not dest then
			if gap < 190 and not s.target then return end
			local angle = math.atan(p.y - anchor.y, p.x - anchor.x) + (s.slot - 1) * 1.3
			local x, y = anchor.x + math.cos(angle) * 104, anchor.y + math.sin(angle) * 104
			dest = __require("assets.dc_nav").traversable_xyz(x, y, anchor.z, 42) and Vector(x, y, anchor.z) or anchor
		end
		local d = dist(dest.x, dest.y, p.x, p.y)
		if check and (not s.route_at or t >= s.route_at or target ~= s.target) then
			s.route_at = t + 0.12
			local melee = target and (NPC.GetAttackRange(npc) or 150) * 0.82 or 0
			local len = math.min(math.max(0, d - melee), ms * 0.96)
			if len > 45 then
				local dest1 = Vector(p.x + (dest.x - p.x) * len / d, p.y + (dest.y - p.y) * len / d, p.z)
				local path = route(field, p, dest1, t, ms, hull)
				if path.imminent_mid or path.end_danger > 0 or path.outside_safe then
					if not escape(field, s, p, t, ms, hull, q, dest, true) then
						order(s, t, "wait", Vector(p.x, p.y, p.z))
						s.hold = t + 0.16
					end
					return
				end
			end
		end
		if target then
			order(s, t, "attack", nil, target)
		elseif d > 60 or s.target then
			order(s, t, "follow", dest)
		end
	end
	G.command = command

	function G.reset()
		G.units, G.hero, G.run, G.player, G.last, G.next_t = nil, nil, nil, nil, nil, nil
	end

	function G.pulse(hero, t, run)
		if not G.units then return end
		local r = run or G.run
		if G.hero ~= hero or t < G.last or t > G.last + 0.65 or not G.on("golem") or
			(r and (r.in_airlock or r.minigame or r.in_vestibule)) then G.reset() return end
		if G.next_t and G.next_t > t then return end
		G.next_t = t + 0.05
		local alive = Entity.IsAlive(hero)
		local anchor = Entity.GetAbsOrigin(hero)
		if not anchor then return end
		if not alive then
			local best, chosen = math.huge, nil
			for _, ally in ipairs(fight.heroes()) do
				if ally ~= hero and live(ally) and Entity.GetTeamNum(ally) == Entity.GetTeamNum(hero) and not NPC.IsIllusion(ally) then
					local pos = Entity.GetAbsOrigin(ally)
					local d = dist(pos.x, pos.y, anchor.x, anchor.y)
					if d < best then best, chosen = d, pos end
				end
			end
			anchor = chosen or anchor
		end
		for _, state in pairs(G.units) do command(state, t, hero, anchor, alive) end
	end

	function G.refresh(hero, ctx, t, player, roster, mode, focus, units)
		local r = ctx.golem_run
		if not roster or not G.on("golem") or (r and (r.in_airlock or r.minigame or r.in_vestibule)) then
			if G.units then G.reset() end
			return
		end
		if G.hero ~= hero or (G.last and (t < G.last or t - G.last > 1)) then G.reset() end
		local next_units = {}
		for slot, npc in ipairs(roster) do
			local id = Entity.GetIndex(npc)
			local state = G.units and G.units[id]
			if not state or state.npc ~= npc then state = {npc = npc} end
			local p = Entity.GetAbsOrigin(npc)
			local targets = units
			if not Entity.IsAlive(hero) or #targets == 0 then targets = fight.enemies(hero, p, 1250) end
			local viable = {}
			for _, u in ipairs(targets) do
				if (fight.volley_target(u, true) or ((u.prio_destroy or u.attack_only) and live(u.npc))) and Entity.GetTeamNum(u.npc) ~= Entity.GetTeamNum(hero) then viable[#viable + 1] = u end
			end
			local chosen = fight.pick_summon_focus(p.x, p.y, viable, focus, mode)
			state.slot, state.focus = slot, chosen and chosen.npc or nil
			next_units[id] = state
		end
		G.units, G.hero, G.last, G.run, G.tag, G.player = next_units, hero, t, r, ctx.tag or "dc_micro", player
		G.pulse(hero, t, r)
	end
end
