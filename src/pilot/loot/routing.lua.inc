function plates.loot_route(hero, pos, o, kind, t)
	if run.in_airlock or run.minigame then return true end
	local hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
	local dx, dy = o.x - pos.x, o.y - pos.y
	local len2 = dx * dx + dy * dy
	local d = math.sqrt(len2)
	local heal = kind == "hp"
	local recent = run.hit_at and t >= run.hit_at and t - run.hit_at < 2.6
	if hp < 0.40 and recent and not heal and d > 65 then return false end
	if d <= 48 then return true end
	local danger = shared.danger_at
	if danger then
		local steps = math.min(22, math.ceil(d / 110))
		for i = 1, steps do
			if (danger(pos.x + dx * i / steps, pos.y + dy * i / steps) or 0) > 0.25 then return false end
		end
	end
	if hp > 0.46 then return true end
	local lead = math.min(0.7, d / math.max(220, NPC.GetMoveSpeed(hero) or 300))
	local nearby = 0
	for _, u in ipairs(fight.enemies(hero, pos, d + 1100)) do
		if not (u.decoy or u.attack_only or u.visible == false) then
			local ux, uy = u.x - pos.x, u.y - pos.y
			if ux * ux + uy * uy < 422500 then nearby = nearby + 1 end
			local tx, ty = ux + (u.vx or 0) * lead, uy + (u.vy or 0) * lead
			local approaching = tx * dx + ty * dy
			local f = math.min(1, math.max(0, approaching / len2))
			local r = math.max(hp < 0.22 and 560 or 375, (u.reach or 0) + 120)
			if u.big or u.elite or (u.name and u.name:find("giga_", 1, true)) then r = math.max(r, 690) end
			if (approaching > 0 and (tx - dx * f) ^ 2 + (ty - dy * f) ^ 2 < r * r)
				or (ux * dx + uy * dy > 0 and (ux - dx) ^ 2 + (uy - dy) ^ 2 < r * r) then return false end
		end
	end
	if nearby > 0 and not heal then return false end
	return nearby < 4 or (heal and d <= 185)
end

function plates.regen_lane(hero, pos, o, d, near)
	if d < 36 then return true end
	return plates.breakout_lane(pos, o, near or fight.enemies(hero, pos, d + 100), NPC.GetHullRadius(hero) or 24) ~= nil
end

function plates.approach_pickup(hero, e, info, max_walk_s)
	if not (e and Entities.Contains(e) and not Entity.IsDormant(e)) then
		run.pickup_watch = nil
		return false
	end
	local t = now()
	local idx = (info and info.idx) or Entity.GetIndex(e)
	local o = (info and info.pos) or Entity.GetAbsOrigin(e)
	local is_phys = info and info.phys == true
	local kind = (info and info.kind) or "other"
	local is_rune = info and info.rune == true
	local pos = Entity.GetAbsOrigin(hero)
	local d = (o - pos):Length2D()
	if is_rune then
		if not ext.rune_class(e) or shared.dc_dodger_pending or t < (shared.dodge_until or 0)
			or t < (shared.cog_until or 0) or t < (run.manual_until or 0) or t < (run.next_order or 0)
			or (run.breakout and t < run.breakout.until_t) then return false end
		if d <= 185 and Entity.GetHealth(hero) < 0.85 * math.max(1, Entity.GetMaxHealth(hero)) and plates.is_regen(e) then
			if not plates.step_safe(pos, o, NPC.GetHullRadius(hero) or 24) or not plates.regen_lane(hero, pos, o, d) then return false end
			kind = "hp"
		end
		if d <= 650 and not ext.dodger_allows(hero, ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, o) then return false end
	end
	run.pickup_skip = run.pickup_skip or {}
	run.pickup_skip_temp = run.pickup_skip_temp or {}
	if not plates.loot_route(hero, pos, o, kind, t)
		or (kind ~= "hp" and not run.in_airlock and ext.loot_unsafe(hero, fight.enemies(hero, pos, 650))) then
		run.pickup_skip_temp[idx] = t + 0.85
		if run.pickup_watch and run.pickup_watch.idx == idx then
			run.pickup_watch, run.last_move, run.path = nil, nil, nil
		end
		return false
	end

	local pw = run.pickup_watch
	if not pw or pw.idx ~= idx or t - (pw.seen or t) > 1.0 then
		pw = {idx = idx, started = t, arrived = nil, clicked = 0, last_pos = pos, move_t = t, limit = max_walk_s or 4.0}
		run.pickup_watch = pw
	end
	pw.seen = t
	if (pos - pw.last_pos):Length2D() > 38 then
		pw.last_pos, pw.move_t = pos, t
	end
	local arrive_r = (is_phys or is_rune) and 175 or 72
	if d <= arrive_r then
		pw.arrived = pw.arrived or t
		local hold_s = t - pw.arrived
		local max_hold = kind == "life" and 1.6 or (is_phys or is_rune) and 1.15 or 0.90
		if hold_s >= max_hold then
			local hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
			local mp = plates.mana_frac(hero)
			if is_rune then
				run.pickup_skip_temp[idx] = t + 3
			elseif not is_phys and kind == "other" and (hp >= 0.94 or mp >= 0.94) then
				run.pickup_skip_temp[idx] = t + 10.0
				log("pickup: temp skip full-resource orb", idx)
			else
				run.pickup_skip[idx] = e
				log("pickup: skipping unpickable/ally drop", kind, idx)
			end
			run.pickup_watch = nil
			return false
		end
	elseif (t - pw.started > pw.limit) or (t - pw.move_t > 2.0 and not NPC.IsStunned(hero)) then
		run.pickup_skip_temp[idx] = t + (is_rune and 3 or 10.0)
		run.pickup_watch = nil
		log("pickup: skipping unreachable drop", kind, idx)
		return false
	end

	set_task("pickup")
	if is_rune and d <= 650 and ORDER.DOTA_UNIT_ORDER_PICKUP_RUNE then
		if t >= (pw.clicked or 0) then
			pw.clicked = t + 0.35
			return order(ORDER.DOTA_UNIT_ORDER_PICKUP_RUNE, e) == true
		end
	elseif is_phys and d <= 260 then
		if t >= (pw.clicked or 0) then
			pw.clicked = t + 0.45
			if ORDER.DOTA_UNIT_ORDER_PICKUP_ITEM then
				order(ORDER.DOTA_UNIT_ORDER_PICKUP_ITEM, e)
			else
				order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_TARGET, e)
			end
		end
	elseif d <= 130 then
		local again = kind == "life" and d > 22 and t >= (pw.clicked or 0)
		if again then pw.clicked = t + 0.27 end
		move_to(o, again)
	else
		walk_to(o, false)
	end
	return true
end

function plates.loot_low(hero, drop_r, crate_r)
	local pos = Entity.GetAbsOrigin(hero)
	local ldrop, linfo = nearest_pickup(hero, drop_r, {fast = true, safe_only = true, include_physical = true, hp_thresh = 0.9, mp_thresh = 0.9})
	if ldrop and linfo and (linfo.kind == "hp" or linfo.kind == "mana" or linfo.kind == "life"
		or (linfo.rune and plates.is_regen(ldrop)) or (linfo.kind == "other" and not linfo.phys))
		and plates.approach_pickup(hero, ldrop, linfo, 3.6) then
		return true
	end
	local lskip = run.loot_crate_skip or {}
	run.loot_crate_skip = lskip
	local lcrate = nearest_npc(hero, function(name, n)
		return plates.interact.resource_crate(hero, n, name) and not lskip[n]
			and math.abs((Entity.GetAbsOrigin(n).z or pos.z) - pos.z) <= 280
	end, crate_r)
	if not lcrate then return false end
	return plates.hit_crate(hero, lcrate)
end

function plates.hit_crate(hero, crate)
	set_task("pickup")
	local lm = run.last_move
	if lm and lm.attack_target == crate then
		if now() > (lm.until_t or 0) + 3 then
			run.loot_crate_skip = run.loot_crate_skip or {}
			run.loot_crate_skip[crate] = true
		elseif not NPC.IsAttacking(hero) and not NPC.IsRunning(hero) then
			order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, crate)
		end
	else
		order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, crate)
		run.last_move = {attack_target = crate, pos = Entity.GetAbsOrigin(crate), until_t = now() + 3}
	end
	return true
end

local function phase_left()
	local gm = run.gamemode
	if not (gm and Entities.Contains(gm)) then
		gm = nil
		if now() >= (run.next_gm_scan or 0) then
			run.next_gm_scan = now() + 5
			for _, e in ipairs(fight.entities()) do
				if Entities.Contains(e) and Entity.GetClassName(e) == "CDOTA_DarkCarnival_GameMode" then gm = e break end
			end
		end
		run.gamemode = gm
	end
	if gm then
		local rn = Entity.GetField(gm, "m_nCurrentRoundNumber")
		if type(rn) == "number" and rn > 0 then shared.round_num = rn end
	end
	local left = gm and Entity.GetField(gm, "m_nPhaseTimeLeft")
	if type(left) == "number" and left >= 0 then
		run.route_deadline = now() + left
		return left
	end
	if run.ten_left then return math.max(0, 10 - (now() - run.ten_left)) end
	return nil
end

function ext.al_live(radius)
	local hero = Heroes.GetLocal()
	if not hero or not Entity.IsAlive(hero) then return nil end
	for _, u in ipairs(fight.enemies(hero, Entity.GetAbsOrigin(hero), radius)) do
		local nm = (u.name or ""):lower()
		if not u.attack_only and not u.prio_destroy and u.visible ~= false and not nm:find("crate", 1, true)
			and not nm:find("vase", 1, true) and not nm:find("chest", 1, true) and not nm:find("dummy", 1, true) then
			return true
		end
	end
	return false
end

function ext.airlock_hud(raw)
	if not raw then
		run.al_clock, run.al_suspect, run.al_wave, run.al_calm, run.al_poll = nil, nil, nil, nil, nil
		return false
	end
	local t = now()
	local left = phase_left()
	local prev = run.al_clock
	if left then
		run.al_clock = left
		if prev and prev <= 8 and left >= 40 and left <= 180 and (run.al_wave or (run.airlock_at and t - run.airlock_at >= 8)) then
			run.al_suspect = t + 15
			run._obj_hud_next = 0
		end
	end
	if run.al_wave then
		if t < run.al_wave and t > run.al_wave - 190 then
			if run.al_suspect then
				if left and t <= run.al_suspect and ext.al_live(850) then
					run.al_wave, run.al_suspect, run.al_calm, run.al_poll = t + left + 3, nil, nil, nil
					run.dialog = nil
					log("airlock: timer restarted with enemies nearby, resuming combat")
					return false
				end
				if run.al_suspect > run.al_wave then run.al_wave = run.al_suspect end
			end
			local calm = run.al_calm and t >= run.al_calm and t - run.al_calm >= 4
			if not run.al_poll or t >= run.al_poll or run.al_poll - t > 1.5 then
				run.al_poll = t + 1
				local live = ext.al_live(calm and 850 or 1600)
				if live == false then run.al_calm = run.al_calm or t
				elseif live or not calm then
					if calm then log("airlock: enemies back, resuming combat") end
					run.al_calm = nil
				end
			end
			if not run.al_calm or t - run.al_calm < 4 or t < run.al_calm then return false end
			if not run.in_airlock then log("airlock: wave cleared, back to airlock") end
			return true
		end
		run.al_wave, run.al_suspect, run.al_calm, run.al_poll = nil, nil, nil, nil
	end
	if not run.al_suspect then return true end
	if t > run.al_suspect or t < run.al_suspect - 46 then
		run.al_suspect = nil
		return true
	end
	if not ext.al_live(850) then return true end
	run.al_wave, run.al_suspect = t + (left or 120) + 3, nil
	run.dialog = nil
	log("airlock: timer restarted with enemies nearby, resuming combat")
	return false
end

function plates.travel_time(hero, from, to, plain)
	if not to then return math.huge end
	local ok, length = plates.path_ok(from, to)
	local speed = math.max(100, NPC.GetMoveSpeed(hero) or 300)
	if not ok then return 1.6 * (to - from):Length2D() / speed end
	if plain then return math.max(length, (to - from):Length2D()) / speed end
	return math.max(1.2 * length, 1.35 * (to - from):Length2D()) / speed
end

function plates.boss_clock(samples, hp, maxhp, t, left, hero_hp, allies, leaving)
	if left > 32 or hp <= math.max(350, maxhp * 0.075) then return false, 0 end
	local first = samples[1]
	if not first or t < first.t then return false, 0 end
	local age = t - first.t
	local critical = hero_hp < 0.39
	local deadline = critical and 28 or (hero_hp < 0.62 and 21 or 15)
	if leaving then deadline = math.max(deadline, 25) end
	if left > deadline or age < math.min(critical and 6 or 10, math.max(2.5, left * 0.65)) then return false, 0 end
	local recent = first
	for i = #samples, 1, -1 do
		if t - samples[i].t >= 5 then
			recent = samples[i]
			break
		end
	end
	local rate = math.max(0, (first.hp - hp) / age, (recent.hp - hp) / math.max(1, t - recent.t))
	local margin = (allies >= 2 and 1.75 or 1.45) * (leaving and 0.85 or 1)
	if hp <= math.max(rate * math.max(1, left) * margin, maxhp * 0.13) then return false, rate end
	return true, rate
end

local function boss_out_of_reach(hero)
	local left = phase_left()
	local gm = run.gamemode
	local round = gm and Entities.Contains(gm) and Entity.GetField(gm, "m_nCurrentRoundNumber")
	local enc = (run.encounter or ""):lower()
	if type(round) ~= "number" or round < 1 or round >= 12 or not left or left <= 0 or left > 52
		or enc:find("final", 1, true) or enc:find("cogliacci", 1, true) or enc:find("ringmaster", 1, true)
		or run.backstage_event or run.in_airlock then
		run.boss_samples, run.boss_hopeless = nil, false
		return false
	end
	local t, w = now(), run.boss_samples
	if not w or w.room ~= enc or w.round ~= round or t < w.at or left > (w.left or left) + 3 then
		w = {room = enc, round = round, at = t, left = left, series = {}}
		run.boss_samples, run.boss_hopeless = w, false
	elseif t - w.at < 0.38 then
		return run.boss_hopeless == true
	end
	w.at, w.left = t, left
	local pos = Entity.GetAbsOrigin(hero)
	local ratio = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
	local found, hopeless, remain, damage, seen = false, true, 0, 0, {}
	for _, u in ipairs(fight.enemies(hero, pos, 14000)) do
		if u.npc and Entities.Contains(u.npc) and not (u.decoy or u.prio_destroy) then
			local name = u.name or NPC.GetUnitName(u.npc) or ""
			if name:find("_automaton$") or NPC.IsBoss(u.npc) or name:find("_boss_", 1, true) then
				if name:find("cogliacci", 1, true) or name:find("ringmaster", 1, true) or name:find("final", 1, true) then
					run.boss_samples, run.boss_hopeless = nil, false
					return false
				end
				found = true
				if u.visible == false or not fight.hittable(u.npc) or not u.hp or u.hp <= 0 then
					hopeless = false
				else
					local id = Entity.GetIndex(u.npc)
					local maxhp = math.max(1, Entity.GetMaxHealth(u.npc) or 0)
					local data = w.series[id]
					if not data or data.npc ~= u.npc or data.maxhp ~= maxhp then
						data = {npc = u.npc, maxhp = maxhp, samples = {}}
						w.series[id] = data
					end
					local samples = data.samples
					if #samples == 0 or t - samples[#samples].t >= 0.95 then samples[#samples + 1] = {t = t, hp = u.hp} end
					while #samples > 1 and t - samples[1].t > 22 do table.remove(samples, 1) end
					seen[id] = true
					local allies = 0
					if left <= 32 then
						for _, ally in ipairs(Heroes.InRadius(Vector(u.x, u.y, u.z or 0), 1800, Entity.GetTeamNum(hero), Enum.TeamType.TEAM_FRIEND, true, true) or {}) do
							if ally ~= hero and Entities.Contains(ally) and Entity.IsAlive(ally) and not NPC.IsIllusion(ally) then allies = allies + 1 end
						end
					end
					local skip, rate = plates.boss_clock(samples, u.hp, maxhp, t, left, ratio, allies, run.boss_hopeless)
					remain, damage = remain + u.hp, damage + rate
					if not skip then hopeless = false end
				end
			end
		end
	end
	for id, data in pairs(w.series) do
		if not seen[id] and t - data.samples[#data.samples].t > 2 then w.series[id] = nil end
	end
	hopeless = found and hopeless
	if hopeless ~= run.boss_hopeless then
		log("boss", hopeless and "out of reach, surviving the clock" or "within reach", string.format("hp %.0f, %.0f/s, %.0fs left", remain, damage, left))
	end
	run.boss_hopeless = hopeless
	return hopeless
end

local GRID = 64
