local function update_moving_units(t)
	for idx, m in pairs(moving_ents) do
		local ent = m.ent
		local id = "unit:" .. tostring(idx)
		if not (ent and Entity.IsEntity(ent) and Entity.IsAlive(ent) and not Entity.IsDormant(ent)) then
			moving_ents[idx] = nil
			active[id] = nil
		else
			local ok_p, p = pcall(Entity.GetAbsOrigin, ent)
			if ok_p and p then
				local dt = t - (m.pt or t)
				local riding=m.spec.unicycle and NPC.HasModifier(ent,"modifier_dark_carnival_cogliacci_unicycle_move")
				if m.spec.unicycle then
					if riding then H.escape.ride(active,m,p,t,ent_forward(ent))
					else m.ride,m.vx,m.vy=nil,0,0 end
					m.px,m.py,m.pt=p.x,p.y,t
				elseif dt >= 0.04 then
					local vx = (p.x - m.px) / dt
					local vy = (p.y - m.py) / dt
					if m.spec.ground_only then
						m.airborne=H.escape.ball_landing(m,p,hero_z,t,dt,vx,vy)
					elseif vx * vx + vy * vy < 3000 * 3000 then
						m.vx = m.vx * 0.35 + vx * 0.65
						m.vy = m.vy * 0.35 + vy * 0.65
					else
						m.vx, m.vy = 0, 0
					end
					m.px, m.py, m.pt = p.x, p.y, t
				end
				local sp = m.spec
				local spd2 = m.vx * m.vx + m.vy * m.vy
				local suppress = ((sp.spire or sp.frost_aura) and not H.lich_shield(ent))
				or (sp.unicycle and not riding)
				if sp.ground_only then
					suppress = not m.ground_since or spd2<100^2 or math.abs((p.z or 0)-hero_z)>38
						or t-m.ground_since < (spd2>=300^2 and 0.085 or 0.22)
				end
				if suppress then
					local falling=m.airborne
					if falling and t<falling.t_exp and t>=falling.t0 then
						falling.id,falling.source_idx=id,idx
						active[id]=falling
					else
						active[id]=nil
					end
				elseif sp.watch then
					local fx,fy,known=ent_forward(ent)
					active[id]={id=id,layer="unit",sh=known and "capsule" or "zone",
						static_beam=true,ux=fx,uy=fy,dist=sp.d,w=sp.r,r=sp.r,
						x=p.x,y=p.y,z=p.z,t=sp.t,dt=sp.dt,cc=sp.cc,dmax=sp.dmax,
						t0=t,t_hit=0,t_exp=t+0.12,source_idx=idx,label="aether_remnant",ability_name=sp.ability}
				else
					active[id] = {
						id = id, layer = "unit", sh = "moving_unit",
						t = sp.t, dt = sp.dt or "magic",
						bkb = sp.bkb == true, cc = sp.cc == true,
						dmax = sp.dmax or 1500,
						x = p.x, y = p.y, z = p.z or 0,
						vx = m.vx, vy = m.vy, lead = sp.lead or 0.4,
						r = sp.r or 180,
						src_ent = ent,
						t0 = t, t_hit = 0, t_exp = t + 0.5,
						unicycle=sp.unicycle,label = sp.unicycle and "cog_unicycle" or (sp.spire or sp.frost_aura) and "lich_frost_shield" or short_label(m.name), bounce = sp.ground_only,
						spire=sp.spire, frost_aura=sp.frost_aura, source_idx=idx, guarded=sp.spire or sp.frost_aura or sp.ground_only or sp.unicycle, roshan_body=sp.roshan_body,
						ability_name = sp.ability, roshan = m.name == "npc_dota_cosmic_roshan",
					}
				end
			end
		end
	end
end

local next_sp_scan_t = 0
local function scan_spotlight_thinkers(hero, t)
	local has_dark = hero and NPC.HasModifier and NPC.HasModifier(hero, "modifier_dark_carnival_cogliacci_spotlight_darkness")
	if not has_dark and not in_cogliacci() and not (H.light_retry and t < H.light_retry.expires) then return end
	if t < next_sp_scan_t and not (has_dark and #safe_zones == 0) then return end
	next_sp_scan_t = t + 0.05
	local fight = __require("assets.dc_fight")
	local ok_all, all_npcs = pcall(fight.world)
	if not (ok_all and type(all_npcs) == "table") then return end
	local sp_rad = 305
	for i = 1, #all_npcs do
		local npc = all_npcs[i]
		if npc and Entity.IsEntity(npc) and not Entity.IsDormant(npc) then
			local un = safe_uname(npc)
			if un == "npc_dota_boss_cogliacci" and NPC.GetAbility then
				local ab = NPC.GetAbility(npc, "dark_carnival_cogliacci_spotlight")
				if ab and Entity.IsAbility(ab) and Ability.GetLevelSpecialValueFor then
					local ok_r, rv = pcall(Ability.GetLevelSpecialValueFor, ab, "radius")
					if ok_r and type(rv) == "number" and rv >= 150 and rv <= 600 then sp_rad = rv end
				end
			end
		end
	end
	for i = 1, #all_npcs do
		local npc = all_npcs[i]
		if npc and Entity.IsEntity(npc) and not Entity.IsDormant(npc) and safe_uname(npc) == "npc_dota_thinker" then
			if NPC.HasModifier and NPC.HasModifier(npc, H.wheel_marker) then H.note_anchor(npc, t) end
			local is_sp = NPC.HasModifier and NPC.HasModifier(npc, "modifier_dark_carnival_cogliacci_spotlight_thinker")
			if not is_sp and NPC.GetModifiers then
				local ok_ms, mods = pcall(NPC.GetModifiers, npc)
				if ok_ms and mods then
					for mi = 1, #mods do
						local ok_mn, mn = pcall(Modifier.GetName, mods[mi])
						if ok_mn and type(mn) == "string" then
							local lmn = mn:lower()
							if lmn:find("spotlight_thinker", 1, true) or lmn:find("safe_zone_thinker", 1, true) then
								is_sp = true; break
							end
						end
					end
				end
			end
			if is_sp then
				local ok_p, p = pcall(Entity.GetAbsOrigin, npc)
				if ok_p and p and (p.z or 0) > 15 then
					local sid = "sp_th:" .. tostring(Entity.GetIndex(npc))
					local cur = active[sid]
					if cur then
						light_motion(cur,p,t)
						cur.r = sp_rad
						cur.t_exp = t + 0.6
					else
						active[sid] = {
							id = sid, layer = "think", sh = "safe_zone",
							t = TIER_LETHAL, dt = "magic", bkb = false, cc = false, dmax = 2000,
							x = p.x, y = p.y, z = p.z or 0, vx = 0, vy = 0, vt = t, sample_x=p.x, sample_y=p.y,
							r = sp_rad, t0 = t, t_hit = 0, t_exp = t + 0.6,
							label = "SPOTLIGHT",
						}
					end
				end
			end
		end
	end
end

local function roll_ball(hz, t)
	if not hz.x or not hz.y then return end
	local dt = t - (hz.last_t or t)
	local same=dt<0.15 and hz.last_x==hz.x and hz.last_y==hz.y
	if not hz.last_t or (dt >= 0.04 and not same) then
		local vx,vy = 0,0
		if dt > 0 and dt <= 0.35 then
			vx,vy = (hz.x-hz.last_x)/dt, (hz.y-hz.last_y)/dt
			local speed = math.sqrt(vx*vx+vy*vy)
			if speed > 1050 then vx,vy=0,0
			elseif speed > 350 then vx,vy=vx*350/speed,vy*350/speed end
		end
		hz.last_x,hz.last_y,hz.last_t = hz.x,hz.y,t
		hz.vx,hz.vy = vx,vy
	end
	hz.t0, hz.lead = t, math.max(0, math.min(1.25,hz.t_exp-t))
	hz.r = math.max(hz.r or 0, 220 + 25 * math.min(4,math.max(0,t-hz.born)))
end

local function clear_marks()
	recent_area=nil
	H.pending_light, H.last_ravage, H.hw_launched, H.last_hammer, H.hammer_marker = nil, nil, nil, nil, nil
	H.ice_index, H.ice_rows = {}, {}
	H.light_retry, H.light_damage, H.light_note, H.last_shrapnel = nil, nil, nil, nil
	H.chain_hold, H.gaze_at, H.gaze_source = nil, nil, nil
	H.leaps, H.fire_tracks = {}, {}
	whip_start, wheel_batch, next_scan_t, next_sp_scan_t = nil, nil, 0, 0
	active, moving_ents, cast_seen, ignored_linear = {}, {}, {}, {}
end

function H.tick(hero)
	if not (hero and Entity.IsEntity(hero)) then return end
	if GameRules and GameRules.IsPaused and GameRules.IsPaused() then return end
	hero_ref = hero
	if not hero_team then
		local ok_tm, tm = pcall(Entity.GetTeamNum, hero)
		if ok_tm then hero_team = tm end
	end
	local ok_hu, hu = pcall(NPC.GetProjectileCollisionSize or NPC.GetHullRadius, hero)
	if not (ok_hu and type(hu) == "number" and hu > 8 and hu <= 64) then
		ok_hu, hu = pcall(NPC.GetHullRadius, hero)
	end
	if ok_hu and type(hu) == "number" and hu > 8 then hero_hull = hu end
	local ok_hp, hp = pcall(Entity.GetAbsOrigin, hero)
	if ok_hp and hp then
		hero_x, hero_y, hero_z = hp.x, hp.y, hp.z or 0
		if in_cogliacci() and World and World.GetGroundZ then
			local ok,z=pcall(World.GetGroundZ,hp.x,hp.y)
			if ok and type(z)=="number" and hero_z-z>64 then hero_z=z end
		end
	end

	local t = gt_now()
	refresh_ally_heroes(t)
	for npc, row in pairs(H.wheel_anchors) do
		if shared.in_airlock or t < row.seen or t - row.seen > 0.16 or not Entity.IsEntity(npc)
			or Entity.IsDormant(npc) or not NPC.HasModifier(npc, H.wheel_marker) then
			H.wheel_anchors[npc] = nil
		end
	end

	if shared.in_airlock then
		clear_marks()
		for i = 1, #active_list do active_list[i] = nil end
		for i = 1, #safe_zones do safe_zones[i] = nil end
		return
	end

	sync_linear_projectiles(t)
	if next(H.ice_rows) then H.fill_ice(t) end

	if #safe_zones == 0 or safe_zones[1].layer == "think" or (H.light_retry and t < H.light_retry.expires) then
		scan_spotlight_thinkers(hero, t)
	end

	local burning
	for id, hz in pairs(active) do
		if hz.layer=="lin" and hz.ability_name==MORPH.."lina_dragon_slave" then
			burning=burning or {}
			burning[#burning+1]=hz
		elseif hz.series_until and t>=hz.t_hit-0.06 and t<hz.t_exp then
			local npc=hz.src_ent
			if not (Entity.IsEntity(npc) and Entity.IsAlive(npc)) then active[id]=nil
			else
				hz.t_exp=hz.series_until
				local p=t>=hz.t_hit and not Entity.IsDormant(npc) and Entity.GetAbsOrigin(npc)
				if p then
					if hz.sh=="capsule" then
						local along=(p.x-hz.x)*hz.ux+(p.y-hz.y)*hz.uy
						hz.dist=math.max(120,hz.dist-math.max(0,along))
					end
					hz.x,hz.y,hz.z=p.x,p.y,p.z or hz.z
				end
			end
		elseif hz.siphon or hz.kidnap then
			local src=hz.src_ent
			local p=Entity.IsEntity(src) and Entity.IsAlive(src) and not is_ally_npc(src) and Entity.GetAbsOrigin(src)
			if not p or (hz.siphon and (not Entity.IsAlive(hero) or (p.x-hero_x)^2+(p.y-hero_y)^2>680^2)) then
				active[id]=nil
			else
				hz.x,hz.y,hz.z=p.x,p.y,p.z
				if hz.kidnap then hz.t0=t end
			end
		elseif hz.slide then H.track_slide(hz,t)
		elseif hz.layer=="song" then
			if Entity.IsEntity(hz.src_ent) and Entity.IsAlive(hz.src_ent) and not Entity.IsDormant(hz.src_ent) then
				local p=Entity.GetAbsOrigin(hz.src_ent)
				if p then hz.x,hz.y,hz.z=p.x,p.y,p.z end
			else
				active[id]=nil
			end
		elseif hz.layer == "pt" and not hz.wheel and hz.src_ent then
			local ent_ok = Entity.IsEntity(hz.src_ent) and Entity.IsAlive(hz.src_ent) and (not Entity.IsDormant or not Entity.IsDormant(hz.src_ent))
			if ent_ok then
				local is_thinker = (safe_uname(hz.src_ent) == "npc_dota_thinker")
				local follow_ball = hz.rolling and (not hz.ball_cp_t or t - hz.ball_cp_t > 0.15)
				if follow_ball or hz.sh == "safe_zone" or hz.sh == "cone" or (hz.sh == "zone" and (hz.follow_ent or is_thinker)) then
					local ok_p, p = pcall(Entity.GetAbsOrigin, hz.src_ent)
					if ok_p and p then
						if hz.sh=="safe_zone" then light_motion(hz,p,t)
						else hz.x, hz.y, hz.z = p.x, p.y, p.z end
					end
					if hz.sh == "cone" then hz.fx, hz.fy = ent_forward(hz.src_ent) end
				end
			elseif hz.sh == "zone" and hz.src_is_thinker then
				active[id] = nil
			end
		end
		if hz.rolling then roll_ball(hz,t) end
	end
	if burning then for _,wave in ipairs(burning) do H.burn_lane(wave,t) end end

	if t >= next_scan_t then
		next_scan_t = t + 0.05
		scan_casts_and_units(hero, t)
		for key,h in pairs(H.ice_index) do
			if active[h.id]~=h then H.ice_index[key]=nil end
		end
		for id,trail in pairs(H.fire_tracks) do
			if t<trail.last or t-trail.last>4 then H.fire_tracks[id]=nil end
		end
	end

	update_moving_units(t)
	rebuild_dense(t)
	H._bt = t
	H._bb = NPC.HasModifier(hero, "modifier_black_king_bar_immune") or NPC.HasModifier(hero, "modifier_magic_immune") or false
	H._bh = (Entity.GetHealth(hero) or 1) / math.max(1, Entity.GetMaxHealth(hero) or 1) >= 0.45
end

function H.finale_channel_unsafe(hero, t)
	if shared.in_airlock or not hero then return false end
	local ok, p = pcall(Entity.GetAbsOrigin, hero)
	if not (ok and p) then return false end
	for i = 1, #active_list do
		local h = active_list[i]
		if (h.finale_center or h.wheel_warning or h.wheel or h.bounce) and h.x and h.y and (not h.t_exp or t < h.t_exp) then
			local dx, dy = p.x - h.x, p.y - h.y
			local lane = h.wheel and (h.sh == "capsule" and h or H.wheel_forecast(h, t))
			if lane and lane.ux and lane.uy and lane.spd then
				local wait = math.max(0, (lane.t0 or t) - t)
				local passed = math.max(0, t - (lane.t0 or t)) * lane.spd
				local ahead = dx * lane.ux + dy * lane.uy - passed
				local left = (lane.dist or math.huge) - passed
				if left >= 0 and ahead >= -130 and ahead <= left + 130 and ahead < lane.spd * (1.6 - wait)
					and math.abs(dx * lane.uy - dy * lane.ux) < 360 then return true end
			end
			if h.sh ~= "capsule" then
				local reach = h.finale_center and 1740 or (h.bounce and 780 or 950)
				if dx * dx + dy * dy < reach * reach then return true end
			end
		end
	end
	return false
end

H.METEOR_PAD = 72
function H.is_meteor(h)
	return h and (h.label == "elite_meteoric_target" or h.label == "elite_meteoric") and h.x ~= nil and h.y ~= nil
end

function H.lich_pull(t)
	local left = H.gaze_at and H.gaze_at - t
	local src = H.gaze_source
	if left and left >= -0.12 and left <= 0.72 and src and not shared.in_airlock
		and Entity.IsEntity(src) and Entity.IsAlive(src) and not Entity.IsDormant(src) then
		return Entity.GetAbsOrigin(src), math.max(0, left)
	end
end

H.wheel_marker = "modifier_dark_carnival_cogliacci_wheel_of_wonder_thinker"
H.wheel_anchors = {}
function H.note_anchor(npc, t)
	local row = H.wheel_anchors[npc]
	if not row or t < row.seen or t - row.seen > 0.16 then
		row = {start = t}
		H.wheel_anchors[npc] = row
	end
	row.seen = t
end

function H.wheel_unresolved(hero, t)
	if shared.in_airlock or not hero or not next(H.wheel_anchors) or not in_cogliacci() then return false end
	local ok, p = pcall(Entity.GetAbsOrigin, hero)
	if not (ok and p) then return false end
	for npc, row in pairs(H.wheel_anchors) do
		if t >= row.seen and t - row.seen <= 0.16 and t - row.start < 0.7
			and Entity.IsEntity(npc) and not Entity.IsDormant(npc) then
			local a = Entity.GetAbsOrigin(npc)
			if a and (a.x - p.x)^2 + (a.y - p.y)^2 < 700^2 then
				local resolved = false
				for i = 1, #active_list do
					local h = active_list[i]
					if h.wheel and h.sh == "capsule" and h.x and h.y and h.ux and h.uy and h.spd and (not h.t_exp or t < h.t_exp) then
						local fx = h.wheel_fx or h
						if (h.x - a.x)^2 + (h.y - a.y)^2 <= 72^2 or (h.ox and h.oy and (h.ox - a.x)^2 + (h.oy - a.y)^2 <= 72^2)
							or (fx.x and fx.y and (fx.x - a.x)^2 + (fx.y - a.y)^2 <= 72^2) then
							resolved = true
							break
						end
					end
				end
				if not resolved then return true end
			end
		end
	end
	return false
end

function H.lich_channel_unsafe(hero, t)
	if shared.in_airlock or not hero then return false end
	if H.chain_hold and t >= H.chain_hold and t - H.chain_hold < 1.38 then return true end
	local ok, p = pcall(Entity.GetAbsOrigin, hero)
	if ok and p then
		for i = 1, #active_list do
			local h = active_list[i]
			if h.chain_frost and h.x and h.ux and h.uy and (not h.t_exp or t < h.t_exp) then
				local dx, dy = p.x - h.x, p.y - h.y
				local ahead = dx * h.ux + dy * h.uy - (h.layer == "lin" and math.max(0, t - (h.t0 or t)) * (h.spd or 0) or 0)
				if ahead >= -120 and ahead <= math.min(2400, (h.dist or 3000) + 90)
					and math.abs(dx * h.uy - dy * h.ux) < (h.w or 75) + 285 then return true end
			end
		end
	end
	return H.gaze_at ~= nil and t >= H.gaze_at - 3.1 and t < H.gaze_at + 2.10
end

H.cov = {seen = 0, late = 0, unseen = 0, by = {}}
H.series = {}

function H.repeated_hit(name, src, t)
	local step, dur
	if name == "dark_carnival_broodmother_kidnap" then step, dur = 0.50, 3
	elseif name == "dark_carnival_primal_beast_pulverize" then step, dur = 0.75, 4
	else return false end
	if not (src and Entity.IsEntity(src)) then return false end
	local idx = Entity.GetIndex(src)
	local s = H.series[idx]
	if s and s.name == name and t >= s.last and t - s.start <= dur + 0.12 and math.abs(t - s.last - step) <= 0.16 then
		s.last = t
		return true
	end
	H.series[idx] = {name = name, last = t, start = t}
	return false
end

function H.cov_add(name, kind)
	local c = H.cov
	c[kind] = c[kind] + 1
	local b = c.by[name]
	if not b then b = {seen = 0, late = 0, unseen = 0}; c.by[name] = b end
	b[kind] = b[kind] + 1
end

function H.coverage()
	local c = H.cov
	local det = c.seen + c.late
	local tot = det + c.unseen
	return det, c.unseen, tot > 0 and det * 100 / tot or nil, c.late
end

function H.hurt_hooks(data, name, t)
	local src = data.source
	if name=="dark_carnival_primal_beast_pulverize" and safe_uname(src)=="npc_dota_creature_primal_beast"
		and not is_ally_npc(src) and Entity.IsAlive(src) and NPC.IsChannellingAbility(src) then
		local p=Entity.GetAbsOrigin(src)
		local idx=Entity.GetIndex(src)
		if p and H.escape.pulverize(active,src,idx,p,t,true) then
			active["grab:"..idx].slam_at=t
		end
	end
	if name == MORPH .. "sniper_shrapnel" then H.shrapnel_confirm(t) end
	if name == "dark_carnival_cogliacci_spotlight" then H.check_light(hero_ref, t, data.damage) end
	if not (src and Entity.IsEntity(src) and Entity.IsAlive(src) and not is_ally_npc(src) and Entity.IsAlive(hero_ref)) then return end
	if name == "dark_carnival_cogliacci_wheel_of_wonder" or name == "dark_carnival_cogliacci_bounce_attack" then
		local p = Entity.GetAbsOrigin(src)
		if p then H.finale_clearance(hero_ref, src, Entity.GetIndex(src), p, t, name, true) end
	elseif name == "dark_carnival_death_prophet_spirit_siphon" and safe_uname(src) == "npc_dota_dark_carnival_death_prophet" then
		local p, hp = Entity.GetAbsOrigin(src), Entity.GetAbsOrigin(hero_ref)
		if p and hp and (p.x - hp.x) ^ 2 + (p.y - hp.y) ^ 2 <= 675 ^ 2 then
			H.siphon(src, Entity.GetIndex(src), p, t, true)
			next_scan_t = 0
		end
	end
end

function H.on_entity_hurt(data)
	if not (hero_ref and data and data.target and data.ability and (data.damage or 0) > 0) or shared.in_airlock then return end
	if data.target ~= hero_ref and not (Entity.IsEntity(data.target) and Entity.IsEntity(hero_ref)
		and Entity.GetIndex(data.target) == Entity.GetIndex(hero_ref)) then return end
	local ok, name = pcall(Ability.GetName, data.ability)
	if not (ok and type(name) == "string" and name ~= "") then return end
	local t = gt_now()
	H.hurt_hooks(data, name, t)
	if data.damage < 40 then return end
	local repeated = H.repeated_hit(name, data.source, t)
	local s = seen_hits[name]
	local lead = s and t - s.last <= 0.45 and t - s.first or nil
	local kv = KV_ABILITIES[name]
	local tracked = s ~= nil or (kv ~= nil and kv.sh ~= "buff" and kv.sh ~= "passive" and kv.sh ~= "summon" and not CAST_SKIP[name])
	if not repeated and (lead or tracked) then
		H.cov_add(name, not lead and "unseen" or (lead < 0.10 and "late" or "seen"))
	end
	local ring = shared.hazard_hits
	if not ring or (#ring > 0 and ring[#ring].time > t) then ring = {}; shared.hazard_hits = ring end
	if #ring >= 24 then table.remove(ring, 1) end
	local dd = shared.dc_dodger_native_active and __require("assets.dc_dodger")
	local place
	if name:find("wheel", 1, true) then
		local parts = {string.format("at=%.0f,%.0f", hero_x, hero_y)}
		local c = dd and dd.commit
		if c and c.x and c.y then parts[2] = string.format("to=%.0f,%.0f", c.x, c.y) end
		for _, hz in pairs(active) do
			if hz.wheel and hz.x and hz.y and #parts < 6 and (hz.x - hero_x) ^ 2 + (hz.y - hero_y) ^ 2 < 900 ^ 2 then
				parts[#parts + 1] = string.format("w=%.0f,%.0f", hz.x, hz.y) .. (hz.ax and hz.ay and string.format("/%.2f,%.2f", hz.ax, hz.ay) or "")
			end
		end
		place = table.concat(parts, " ")
	end
	ring[#ring + 1] = {place = place, time = t, spell = name, damage = data.damage, lead = lead,
		detection = not lead and "unseen" or (lead < 0.10 and "late" or "seen"),
		state = dd and dd.state or "inactive", reason = dd and dd.last_reason or nil,
		sent = dd and dd.issued_step or false}
end

function H.active_list() return active_list end
function H.safe_zones() return safe_zones end

function H.light_handoff(t)
	local ctrl = H.pending_light
	return not not (ctrl and #safe_zones == 0 and active[ctrl.id] == ctrl
		and t >= ctrl.handoff_t and t < ctrl.handoff_until and t < ctrl.t_exp)
end

function H.reset()
	clear_marks()
	H.wheel_anchors = {}
	carriers = setmetatable({}, {__mode = "k"})
	seen_hits = {}
	wheel_until = nil
	linear_seq = 0
	landing_seq = 0
	pie_catapult_seen_t = -999
	scanned_live = false
	active_list = {}
	safe_zones = {}
	ally_heroes = {}
	next_prune_t, next_ally_t = 0, 0
	hero_ref, hero_team, hero_hull = nil, nil, 24
	hero_x, hero_y, hero_z = 0, 0, 0
	last_gt = 0
	H._bt, H._bb, H._bh = nil, nil, nil
	H.cov = {seen = 0, late = 0, unseen = 0, by = {}}
	H.series = {}
	H.infest_zones, H.infest_gen, H.infest_next = nil, nil, nil
end

H.WHEEL_PAD = 34
H.WHEEL_LOOK = 1.60
H.WHEEL_GAP = 40

