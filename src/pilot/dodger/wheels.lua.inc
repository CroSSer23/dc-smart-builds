local WHEEL_ORDER = {lag=WHEEL_DELAY,forecast_hold=0.55}
local lat_cache = {t = -1, v = 0.05}
local function auto_latency()
	local now_c = os.clock()
	if now_c - lat_cache.t < 0.50 then return lat_cache.v end
	lat_cache.t = now_c
	local lat = 0.05
	if NetChannel and NetChannel.GetAvgLatency then
		local ok_in, v_in = pcall(NetChannel.GetAvgLatency, 0)
		local ok_out, v_out = pcall(NetChannel.GetAvgLatency, 1)
		local tot = ((ok_in and type(v_in) == "number") and v_in or 0) + ((ok_out and type(v_out) == "number") and v_out or 0)
		if tot > 0.005 and tot < 0.50 then lat = tot end
	end
	lat_cache.v = lat
	return lat
end
local RAY_N = 24
local RAY_COS, RAY_SIN = {}, {}
for i = 1, RAY_N do
	local a = ((i - 1) / RAY_N) * math.pi * 2
	RAY_COS[i] = math.cos(a)
	RAY_SIN[i] = math.sin(a)
end

local ORDER_MOVE = Enum.UnitOrder.DOTA_UNIT_ORDER_MOVE_TO_POSITION
local ORDER_AMOVE = Enum.UnitOrder.DOTA_UNIT_ORDER_ATTACK_MOVE
local ORDER_ATK = Enum.UnitOrder.DOTA_UNIT_ORDER_ATTACK_TARGET
local ISSUER = Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY
local DODGER_TAG = "dc_dodger"

local detour_side, detour_until = 0, 0
local last_hold = false
local last_move_t = 0
local last_move_x, last_move_y = nil, nil
local last_move_log_t = 0
local last_move_defer_t = 0
local last_escape_t = 0
local escape_sent = {}
local enemy_vel = {}
local stall_dirs = {}
local stall_streak = {n = 0, x = 0, y = 0, last_t = 0, yield_until = 0}

local function clear_motion()
	D.commit, D.recentering = nil, false
	last_move_x, last_move_y, last_move_defer_t = nil, nil, 0
	if #stall_dirs>0 then stall_dirs={} end
	stall_streak.n, stall_streak.yield_until, stall_streak.yield_hazard = 0, 0, nil
end

local function crossed_step(c,x,y,hull)
	if not c.obs_x or not c.sent or c.continuation then return false end
	local dx,dy=x-c.obs_x,y-c.obs_y
	local ax,ay=c.x-c.obs_x,c.y-c.obs_y
	local d2=dx*dx+dy*dy
	local along=ax*dx+ay*dy
	return d2>1 and along>0 and along<=d2 and (ax*dy-ay*dx)^2<=d2*math.min(24,hull)^2
end

local font = Render and Render.LoadFont and Render.LoadFont("Inter", Enum.FontCreate.FONTFLAG_ANTIALIAS, 600) or nil
local COL_PREVIEW = Color(85, 245, 145, 235)
local COL_LAZY    = Color(120, 210, 255, 235)
local COL_TANK    = Color(255, 215, 90, 235)
local COL_ESC     = Color(255, 95, 220, 245)

local function check_walkable(hx, hy, cx, cy, z)
	if World and World.GetGroundZ then
		local ok_z, gz = pcall(World.GetGroundZ, cx, cy)
		if ok_z and type(gz) == "number" and math.abs(gz - z) > 64 then
			return false, false
		end
	end
	if NAV and NAV.grid_ok then
		if not NAV.grid_ok(cx, cy, z) then return false, false end
		if NAV.wall_blocked_xy and NAV.wall_blocked_xy(cx, cy) then return false, false end
		if NAV.tree_blocked_pt and NAV.tree_blocked_pt(cx, cy, 66) then return false, false end
		local dx, dy = cx - hx, cy - hy
		local dist = math.sqrt(dx * dx + dy * dy)
		if dist < 1 then return true, true end
		local nx, ny = -dy/dist * 16, dx/dist * 16
		local steps = math.max(1, math.ceil(dist / 26))
		local clear = true
		for i = 1, steps do
			local d_now = dist * (i / steps)
			if d_now >= 18 then
				local px, py = hx + dx * (i / steps), hy + dy * (i / steps)

				if d_now >= 48 and (not NAV.grid_ok(px+nx,py+ny,z) or not NAV.grid_ok(px-nx,py-ny,z)
					or (NAV.wall_blocked_xy and (NAV.wall_blocked_xy(px+nx,py+ny) or NAV.wall_blocked_xy(px-nx,py-ny)))) then
					return true, false
				end
				if not NAV.grid_ok(px, py, z) or (NAV.wall_blocked_xy and NAV.wall_blocked_xy(px, py))
					or (d_now >= 48 and NAV.tree_blocked_pt and NAV.tree_blocked_pt(px, py, 64)) then
					clear = false
					break
				end
			end
		end
		return true, clear
	end
	local ok = (not GridNav or not GridNav.IsTraversable) or GridNav.IsTraversable(Vector(cx, cy, z))
	return ok, ok
end

local function hero_forward(hero)
	local ok_r, rot = pcall(Entity.GetRotation, hero)
	if ok_r and rot and rot.GetForward then
		local ok_f, fwd = pcall(rot.GetForward, rot)
		if ok_f and fwd then
			local l = math.sqrt(fwd.x * fwd.x + fwd.y * fwd.y)
			if l > 0.001 then return fwd.x / l, fwd.y / l end
		end
	end
	return nil, nil
end

local function face_time(hero, x, y, z)
	if NPC.GetTimeToFacePosition then
		local ok, ft = pcall(NPC.GetTimeToFacePosition, hero, Vector(x, y, z))
		if ok and type(ft) == "number" and ft >= 0 then
			return math.min(0.36, ft)
		end
	elseif NPC.GetTimeToFace then
		local ok, ft = pcall(NPC.GetTimeToFace, hero, Vector(x, y, z))
		if ok and type(ft) == "number" and ft >= 0 then
			return math.min(0.36, ft)
		end
	end
	return 0.12
end

local function dead_end_penalty(x, y, z)
	if not (NAV and NAV.grid_ok) then return 0 end
	local open = 0
	if NAV.grid_ok(x + 110, y, z) then open = open + 1 end
	if NAV.grid_ok(x - 110, y, z) then open = open + 1 end
	if NAV.grid_ok(x, y + 110, z) then open = open + 1 end
	if NAV.grid_ok(x, y - 110, z) then open = open + 1 end
	if open <= 1 then return -480 end
	if open == 2 then return -150 end
	return 0
end

local function ally_positions(hero)
	local out = {}
	local ok, list = pcall(Heroes.GetAll)
	if not ok or not list then return out end
	local team = Entity.GetTeamNum(hero)
	for i=1,#list do
		local h = list[i]
		if h and h ~= hero and Entity.IsEntity(h) and Entity.IsAlive(h)
			and Entity.GetTeamNum(h) == team and not NPC.IsIllusion(h) then
			local ok_p, p = pcall(Entity.GetAbsOrigin,h)
			if ok_p and p then out[#out+1] = p end
		end
	end
	return out
end

local function nearest_ally_dist(allies,x,y)
	local d2 = math.huge
	for i=1,#allies do
		local p = allies[i]
		d2 = math.min(d2,(p.x-x)^2+(p.y-y)^2)
	end
	return math.sqrt(d2)
end

local PREDICT_CONES = {
	dark_carnival_sven_automaton_cleaving_strike = 540,
	dark_carnival_sven_automaton_cleave_wave     = 640,
	dark_carnival_life_stealer_automaton_swipe   = 530,
	dark_carnival_cogliacci_whip                 = 520,
	giga_clown_melee_smash                       = 440,
	giga_frog_melee_smash                        = 430,
	dark_carnival_gaoler_melee_smash             = 460,
}
local ENRAGE_MODS = {
	"modifier_sven_gods_strength",
	"modifier_dark_carnival_sven_automaton_gods_strength",
}

local function ent_facing(e)
	if not (e and Entity.GetRotation) then return nil, nil end
	local ok_r, rot = pcall(Entity.GetRotation, e)
	if ok_r and rot and rot.GetForward then
		local ok_f, fwd = pcall(rot.GetForward, rot)
		if ok_f and fwd then
			local fl = math.sqrt(fwd.x * fwd.x + fwd.y * fwd.y)
			if fl > 0.001 then return fwd.x / fl, fwd.y / fl end
		end
	end
	return nil, nil
end

local tick_scan = {}
local function collect_enemies(hero, hpos, want_anchor, gt, memo)
	local my_team = Entity.GetTeamNum(hero)
	local hx, hy = hpos.x, hpos.y
	local t_now = gt or gt_now()
	local ms_e = Enum.ModifierState
	local phased = (ms_e and ms_e.MODIFIER_STATE_NO_UNIT_COLLISION and NPC.HasState(hero, ms_e.MODIFIER_STATE_NO_UNIT_COLLISION))
		or (D.motion_sample and D.motion_sample.hero == hero and D.motion_sample.phased)

	local anchor_mode = not not want_anchor
	if memo and memo.hero == hero and memo.team == my_team and memo.t == t_now
		and memo.x == hx and memo.y == hy and memo.z == hpos.z
		and memo.anchor_mode == anchor_mode and memo.phased == phased then
		return memo.out, memo.blk, memo.close_m, memo.anchor, memo.pack, memo.enraged
	end
	local ok_n, npcs = pcall(NPCs.InRadius, hpos, 920, my_team or 2, Enum.TeamType.TEAM_ENEMY)
	if not (ok_n and type(npcs) == "table") then
		if memo then memo.hero = nil end
		return nil, nil, 0, nil, nil, nil
	end
	if memo then
		memo.hero, memo.team, memo.t = hero, my_team, t_now
		memo.x, memo.y, memo.z = hx, hy, hpos.z
		memo.anchor_mode, memo.phased = anchor_mode, phased
	end
	if #npcs == 0 then
		if memo then memo.out, memo.blk, memo.close_m, memo.anchor, memo.pack, memo.enraged = nil, nil, 0, nil, nil, nil end
		return nil, nil, 0, nil, nil, nil
	end
	local out, blk = {}, nil
	if not phased then blk = {} end
	local n, bn, close_m = 0, 0, 0
	local anchor, anchor_d2 = nil, 460 * 460
	local px_sum, py_sum, pw_sum, has_heavy = 0, 0, 0, false
	local enraged_boss, enraged_d2 = nil, math.huge
	for i = 1, #npcs do
		local e = npcs[i]
		if e and Entity.IsEntity(e) and Entity.IsAlive(e) and not Entity.IsDormant(e) then
			local ok_p, p = pcall(Entity.GetAbsOrigin, e)
			if ok_p and p then
				local hu = (NPC.GetHullRadius and NPC.GetHullRadius(e)) or 24
				local ar = (NPC.GetAttackRange and NPC.GetAttackRange(e)) or 150
				local is_r
				if NPC.IsRanged then
					is_r = (NPC.IsRanged(e) == true)
				else
					is_r = (ar > 260)
				end
				local mhp = (Entity.GetMaxHealth and Entity.GetMaxHealth(e)) or 0
				local is_boss_e = (NPC.IsBoss and NPC.IsBoss(e) == true) or false
				local is_heavy = (mhp >= 5000) or is_boss_e
				local is_ch = (NPC.IsChannellingAbility and NPC.IsChannellingAbility(e) == true) or false
				local is_enr,ls_rage = false,false
				if is_heavy and NPC.HasModifier then
					for mi = 1, #ENRAGE_MODS do
						if NPC.HasModifier(e, ENRAGE_MODS[mi]) then is_enr = true; break end
					end
					if not is_enr then
						for _,id in ipairs(HAZ.LS_RAGE_MODS) do
							if NPC.HasModifier(e,id) and HAZ.ls_rage(id,NPC.GetModifier and NPC.GetModifier(e,id)) then
								is_enr,ls_rage=true,true
								break
							end
						end
					end
				end

				local vx, vy = 0, 0
				local eidx = Entity.GetIndex and Entity.GetIndex(e) or nil
				if eidx then
					local ev = enemy_vel[eidx]
					if ev and ev.npc == e and t_now >= ev.t and (t_now - ev.t) < 0.70 then
						local dt = t_now - ev.t
						if dt >= 0.04 then
							local nvx, nvy = (p.x - ev.x) / dt, (p.y - ev.y) / dt
							if nvx * nvx + nvy * nvy <= 1200 * 1200 then
								ev.vx = ev.vx * 0.40 + nvx * 0.60
								ev.vy = ev.vy * 0.40 + nvy * 0.60
							else
								ev.vx, ev.vy = 0, 0
							end
							ev.x, ev.y, ev.t = p.x, p.y, t_now
						end
						vx, vy = ev.vx, ev.vy
					else
						enemy_vel[eidx] = {npc = e, x = p.x, y = p.y, vx = 0, vy = 0, t = t_now}
					end
				end
				local pred_x = p.x + math.max(-340, math.min(340, vx * 0.45))
				local pred_y = p.y + math.max(-340, math.min(340, vy * 0.45))
				local efx, efy = nil, nil
				local ready_cone_r = 0
				if is_ch or is_heavy or is_enr then
					efx, efy = ent_facing(e)
				end

				if is_heavy and NPC.GetAbilityByIndex and Ability and Ability.GetCooldown then
					local slots = HAZ.slot_abilities(e, t_now)
					for si = 1, #slots do
						local ok_a, ab = false, nil
						if slots[si] <= 5 then ok_a, ab = pcall(NPC.GetAbilityByIndex, e, slots[si]) end
						if ok_a and ab and Entity.IsAbility(ab) then
							local ok_an, anm = pcall(Ability.GetName, ab)
							local cr = ok_an and anm and PREDICT_CONES[anm] or nil
							if cr then
								local ok_cd, cd = pcall(Ability.GetCooldown, ab)
								if ok_cd and type(cd) == "number" and cd <= 0.65 then
									local eff_r = is_enr and (cr + 95) or cr
									if eff_r > ready_cone_r then ready_cone_r = eff_r end
								end
							end
						end
					end
				end
				if is_enr and ready_cone_r < 580 then ready_cone_r = 580 end
				local reach = ar + hu + (is_r and 0 or 55)
				local dx, dy = p.x - hx, p.y - hy
				local d2 = dx * dx + dy * dy
				local is_anchor = false
				if want_anchor and d2 <= anchor_d2 and NPC.GetUnitName then
					local ok_u, un = pcall(NPC.GetUnitName, e)
					if ok_u and type(un) == "string" and un:lower():find("tidehunter_anchor", 1, true) then
						is_anchor = true
						anchor_d2 = d2
						anchor = {x = p.x, y = p.y, r = 325}
					end
				end
				if not is_anchor then
					if not is_r and d2 <= 380 * 380 then close_m = close_m + 1 end
					if is_heavy and d2 <= 780 * 780 then has_heavy = true end
					if d2 <= 820 * 820 then
						local wt = (is_heavy and 3.0 or 1.0) * (is_r and 0.7 or 1.4) * (is_ch and 1.6 or 1.0) * (is_enr and 1.8 or 1.0)
						px_sum = px_sum + pred_x * wt
						py_sum = py_sum + pred_y * wt
						pw_sum = pw_sum + wt
					end
				end
				n = n + 1
				out[n] = {
					npc = e, x = p.x, y = p.y, px = pred_x, py = pred_y, vx = vx, vy = vy,
					elite_range = HAZ.elite_threat and HAZ.elite_threat(e),
					r = hu, ranged = is_r, reach = reach, is_anchor = is_anchor,
					heavy = is_heavy, channeling = is_ch, enraged = is_enr, ls_rage=ls_rage,
					fx = efx, fy = efy, ready_cone_r = ready_cone_r,
				}
				if is_enr and not is_anchor and d2 < enraged_d2 then
					enraged_d2 = d2
					enraged_boss = out[n]
				end
				if blk and not is_anchor and hu >= 16 and d2 <= 620 * 620 then
					bn = bn + 1
					blk[bn] = out[n]
				end
			end
		end
	end
	local pack = (pw_sum > 0) and {x = px_sum / pw_sum, y = py_sum / pw_sum, w = pw_sum, has_heavy = has_heavy, close_m = close_m} or nil
	if n == 0 then out = nil end
	if bn == 0 then blk = nil end
	if memo then memo.out, memo.blk, memo.close_m, memo.anchor, memo.pack, memo.enraged = out, blk, close_m, anchor, pack, enraged_boss end
	return out, blk, close_m, anchor, pack, enraged_boss
end

