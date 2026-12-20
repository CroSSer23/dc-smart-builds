	local cap_list = alive_named(OPT .. "capture_point")
	if #cap_list == 0 then
		for _, npc in ipairs(fight.world()) do
			if Entity.IsAlive(npc) and not Entity.IsDormant(npc) and not NPC.IsHero(npc) then
				local nm = (NPC.GetUnitName(npc) or ""):lower()
				if nm:find("dark_carnival", 1, true) and (nm:find("capture", 1, true) or nm:find("control_point", 1, true) or nm:find("defend_point", 1, true)) then
					cap_list[#cap_list + 1] = npc
				elseif nm == "npc_dota_thinker" then
					local fm = (first_modifier(npc) or ""):lower()
					if fm:find("capture_point", 1, true) and not fm:find("complete", 1, true) then
						cap_list[#cap_list + 1] = npc
					end
				end
			end
		end
	end
	local cap_pt = closest(hero, cap_list, pt_done)
	if cap_pt then
		local cp = Entity.GetAbsOrigin(cap_pt)
		local role = spot.ring_role(hero, cp, 155)
		if role == "peel" then
			local pe = ui.fight:Get() and fight.enemies(hero, pos, 950) or {}
			if #pe > 0 then
				combat_step(hero, pe, cp, 1.35)
			else
				objective_walk(hero, cp, 145, {circle_hold = true, hold_r = 155, center_r = 65})
			end
			set_task("optional", "peel")
			return true
		elseif role == "guard" then
			return spot.guard_perimeter(hero, cp, 240, 520, "guard")
		end
		objective_walk(hero, cp, 145, {circle_hold = true, hold_r = 155, center_r = 65})
		set_task("optional", "capture")
		return true
	end
	local vip = closest(hero, alive_named(OPT .. "escort_vip"), function(npc) return NPC.HasModifier(npc, "modifier_dark_carnival_teleport_then_delete") end)
	if vip and not NPC.HasModifier(vip, "modifier_dark_carnival_retrieval_vip") then
		set_task("optional", "escort")
		local t_esc = now()
		local vpos = Entity.GetAbsOrigin(vip)
		local d = (vpos - pos):Length2D()
		run.escort_rocks = run.escort_rocks or {}

		local rock_npc, rock_pos, rock_d = nil, nil, math.huge
		for _, npc in ipairs(fight.world()) do
			if npc ~= vip and Entity.IsAlive(npc) then
				local nm = (NPC.GetUnitName(npc) or ""):lower()
				if not NPC.HasModifier(npc, "modifier_dark_carnival_teleport_then_delete") then
					local is_rock = nm == (OPT .. "escort_crystal")
						or nm == (OPT .. "retrieval_object")
						or (nm:find("dark_carnival", 1, true) and (
							(nm:find("escort", 1, true) and not nm:find("vip", 1, true))
							or nm:find("crystal", 1, true)
							or nm:find("escort_gem", 1, true)
							or nm:find("gem_node", 1, true)
							or nm:find("shard", 1, true)
							or nm:find("mineral", 1, true)
							or nm:find("ore_node", 1, true)
						))
					if is_rock then
						local idx = Entity.GetIndex(npc)
						local ro = Entity.GetAbsOrigin(npc)
						if ro and (math.abs(ro.x) > 1 or math.abs(ro.y) > 1) then
							run.escort_rocks[idx] = {npc = npc, pos = ro, seen = t_esc}
						end
					end
				end
			end
		end
		for idx, rec in pairs(run.escort_rocks) do
			local ent = rec.npc
			local valid = ent and Entity.IsEntity(ent) and Entity.IsAlive(ent)
				and not NPC.HasModifier(ent, "modifier_dark_carnival_teleport_then_delete")
			if not valid then
				run.escort_rocks[idx] = nil
			else
				if not Entity.IsDormant(ent) then
					rec.pos = Entity.GetAbsOrigin(ent)
					rec.seen = t_esc
				elseif (rec.pos - pos):Length2D() < 420 and t_esc - (rec.seen or 0) > 2.5 then
					run.escort_rocks[idx] = nil
					valid = false
				end
				if valid then
					local rd = (rec.pos - vpos):Length2D()
					if rd < rock_d then rock_npc, rock_pos, rock_d = ent, rec.pos, rd end
				end
			end
		end
		if not rock_pos and run.hints then
			local ex = exit_spot(hero)
			local hd_best = math.huge
			for _, h in pairs(run.hints) do
				local hp_pos = h.pos
				if h.entindex and h.entindex > 0 then
					local he = Entity.Get(h.entindex)
					if he and Entity.IsEntity(he) and Entity.IsAlive(he) then hp_pos = Entity.GetAbsOrigin(he) end
				end
				if hp_pos and (math.abs(hp_pos.x) > 1 or math.abs(hp_pos.y) > 1) then
					local dv = (hp_pos - vpos):Length2D()
					local de = ex and (hp_pos - ex):Length2D() or 9999
					if dv > 240 and de > 280 and dv < hd_best then
						rock_pos, rock_d, hd_best = hp_pos, dv, dv
					end
				end
			end
		end

		local vip_has_follow = false
		local vip_moving = NPC.IsRunning(vip)
		local vip_attacking = NPC.IsAttacking(vip)
		for mi = 0, 12 do
			local m = NPC.GetModifierByIndex(vip, mi)
			if not m then break end
			local mn = (Modifier.GetName(m) or ""):lower()
			if mn:find("follow", 1, true) or mn:find("lead", 1, true) or mn:find("tether", 1, true) or mn:find("escort_active", 1, true) then
				vip_has_follow = true
				break
			end
		end
		local ally_leading = false
		for _, u in ipairs(Heroes.InRadius(vpos, 240, Entity.GetTeamNum(hero), Enum.TeamType.TEAM_FRIEND, true, true) or {}) do
			if u ~= hero and Entity.IsAlive(u) and not NPC.IsIllusion(u) and (Entity.GetAbsOrigin(u) - vpos):Length2D() + 60 < d then
				ally_leading = true
				break
			end
		end

		local leading = run.escort_vip == vip and (t_esc - (run.escort_since or 0) < 90)
		if not leading and (vip_has_follow and d <= 360) then
			run.escort_vip, run.escort_since = vip, t_esc
			leading = true
		end
		local ew = run.escort_watch
		if not ew or ew.vip ~= vip then
			ew = {vip = vip, vx = vpos.x, vy = vpos.y, t = t_esc, reclicks = 0}
			run.escort_watch = ew
		elseif math.sqrt((vpos.x - ew.vx) ^ 2 + (vpos.y - ew.vy) ^ 2) > 45 or vip_moving or vip_attacking then
			ew.vx, ew.vy, ew.t, ew.reclicks = vpos.x, vpos.y, t_esc, 0
			if d <= 420 and not ally_leading then
				run.escort_vip, run.escort_since = vip, t_esc
				leading = true
			end
		elseif leading and not ally_leading and d > 195 and (not rock_pos or rock_d > 275) and t_esc - ew.t > 4.2 then
			ew.t = t_esc
			ew.reclicks = (ew.reclicks or 0) + 1
			if ew.reclicks <= 3 then
				run.escort_vip = nil
				run.escort_waiting = nil
				leading = false
				log("escort: VIP stayed idle, re-clicking to lead")
			elseif ew.reclicks >= 6 then
				ew.reclicks = 0
				run.escort_vip = nil
				run.escort_waiting = nil
				leading = false
				log("escort: cooldown elapsed, retrying VIP interact")
			end
		end

		if (not ui.party_roles or ui.party_roles:Get()) and d > 220 then
			local esc_allies = spot.party_allies(hero, vpos, 1150)
			if #esc_allies >= 3 then
				table.sort(esc_allies, function(a, b)
					local da = (a.pos - vpos):Length2D() + (a.hp < 0.40 and 800 or 0)
					local db = (b.pos - vpos):Length2D() + (b.hp < 0.40 and 800 or 0)
					if math.abs(da - db) > 25 then return da < db end
					return a.id < b.id
				end)
				local my_id = Entity.GetIndex(hero)
				if esc_allies[1].id ~= my_id and esc_allies[2].id ~= my_id then
					local anchor = vpos
					if rock_pos and rock_d > 300 then
						local rx, ry = rock_pos.x - vpos.x, rock_pos.y - vpos.y
						local rl = math.max(1, math.sqrt(rx * rx + ry * ry))
						anchor = Vector(vpos.x + rx / rl * math.min(340, rl * 0.5), vpos.y + ry / rl * math.min(340, rl * 0.5), pos.z)
					end
					return spot.guard_perimeter(hero, anchor, 230, 520, "escort guard")
				end
			end
		end

		if not leading then
			if d <= 185 then
				run.escort_vip, run.escort_since, run.escort_waiting = vip, t_esc, nil
				ew.vx, ew.vy, ew.t = vpos.x, vpos.y, t_esc
				talk_to(vip)
				return true
			end
			if d > 280 and ui.fight:Get() and #fight.enemies(hero, pos, 700) > 0 then
				objective_walk(hero, vpos, 165, {smooth_walk = true, pull = 2.0})
			else
				talk_to(vip)
			end
			return true
		end
		if d > 500 then
			run.escort_waiting = true
		elseif d <= 340 then
			run.escort_waiting = nil
		end
		if run.escort_waiting then
			if d > 580 or not vip_moving then
				objective_walk(hero, vpos, 260, {smooth_walk = true, pull = 2.0})
			else
				local units = ui.fight:Get() and fight.enemies(hero, pos, 850) or {}
				if #units > 0 then
					objective_walk(hero, pos, 180, {circle_hold = true, hold_r = 180, center_r = 80})
				end
			end
			return true
		end

		if rock_pos then
			run.escort_roam = nil
			if rock_d > 225 then
				local wp = waypoint(pos, rock_pos)
				local dx, dy = wp.x - pos.x, wp.y - pos.y
				local len = math.sqrt(dx * dx + dy * dy)
				local lead_pt = rock_pos
				if len > 120 and (wp - rock_pos):Length2D() > 140 then
					lead_pt = wp
				elseif len > 720 then
					local cand = Vector(pos.x + dx / len * 680, pos.y + dy / len * 680, pos.z)
					if GridNav.IsTraversable(cand) then lead_pt = cand end
				end
				objective_walk(hero, lead_pt, 120, {smooth_walk = true, pull = 2.1, fight_r = 750})
				return true
			end
			if rock_npc and not Entity.IsSameTeam(hero, rock_npc)
				and not NPC.HasState(rock_npc, Enum.ModifierState.MODIFIER_STATE_INVULNERABLE or 8)
				and ui.fight:Get() and #fight.enemies(hero, pos, 420) == 0 then
				attack(rock_npc)
			else
				objective_walk(hero, vpos, 220, {circle_hold = true, hold_r = 240, center_r = 110})
			end
			return true
		end

		local roam = run.escort_roam
		if roam and (t_esc >= roam.until_t or (roam.pos - pos):Length2D() < 180) then
			roam = nil
			run.escort_roam = nil
		end
		if not roam then
			local ang_idx = ((run.escort_roam_i or 0) % 8)
			run.escort_roam_i = ang_idx + 1
			local best_p = nil
			for step_i = 0, 7 do
				local a = ((ang_idx + step_i) % 8) * 0.78539816
				for _, rr in ipairs({920, 680, 480}) do
					local cand = Vector(vpos.x + math.cos(a) * rr, vpos.y + math.sin(a) * rr, vpos.z)
					if GridNav.IsTraversable(cand) then
						best_p = cand
						break
					end
				end
				if best_p then break end
			end
			if best_p then
				roam = {pos = best_p, until_t = t_esc + 7.5}
				run.escort_roam = roam
			end
		end
		if roam then
			objective_walk(hero, roam.pos, 140, {smooth_walk = true, pull = 2.0, fight_r = 750})
			return true
		end
		objective_walk(hero, vpos, 220, {circle_hold = true, hold_r = 220, center_r = 95})
		return true
	end
	return false
end

