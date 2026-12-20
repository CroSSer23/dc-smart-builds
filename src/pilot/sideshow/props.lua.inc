function sready.prop_model(e)
	return plates.prop_model(e)
end

function sready.is_button_model(m)
	return plates.is_button_model(m)
end

sready.MAP_OFFSETS = {
	cannon = {
		logic = "npc_dota_dark_carnival_hero_cannonball",
		pts = { {128, 128, 512}, {128, -128, 512}, {-128, -128, 512}, {-128, 128, 512} },
	},
	globe = {
		logic = "npc_dota_dark_carnival_rolling_globe",
		pts = { {-448, 384, 0}, {-448, -512, 0}, {448, -512, 0}, {448, 448, 0} },
	},
	unicycle = {
		logic = "npc_dota_dark_carnival_unicycle_race",
		pts = { {-1408, -192, 512}, {-1600, -448, 512}, {-1792, -768, 512}, {-1984, -1024, 512} },
	},
	rope = {
		logic = "npc_dota_dark_carnival_tight_rope",
		pts = { {-3520, -291, 0}, {-3520, -102, 0}, {-3520, 104, 0}, {-3520, 296, 0} },
		exit_pts = { {3372, -291, 0}, {3372, -102, 0}, {3372, 104, 0}, {3372, 296, 0} },
	},
	brawl = {
		logic = "npc_dota_dark_carnival_player_battle_arena",
		pts = { {640, -704, 384}, {-704, -640, 384}, {640, 704, 384}, {-640, 640, 384} },
	},
	holdout = {
		bridges_pts = { {128, 576, 128}, {-128, 576, 128}, {128, 832, 128}, {-128, 832, 128} },
		stadium_pts = { {128, -128, 391}, {-128, -128, 391}, {128, 128, 391}, {-128, 128, 391} },
	},
}

function sready.offset_pt(room_o, off, fallback_z)
	local rz = room_o.z or 0
	local oz = off[3] or 0
	local z
	if oz == 0 then
		z = (math.abs(rz) > 32) and rz or (fallback_z or rz)
	elseif math.abs(rz) <= 64 then
		z = rz + oz
	else
		z = oz
	end
	return Vector(room_o.x + off[1], room_o.y + off[2], z)
end

function sready.rope_dir(hero, pos, al_hint)
	if rope.dir == 1 or rope.dir == -1 then return rope.dir end
	if rope.dir_retry and now() < rope.dir_retry then return 1 end
	pos = pos or Entity.GetAbsOrigin(hero)
	local ve, vw = 0, 0
	local function vote_edge(p)
		if not p or not GridNav.IsTraversable(p) then return end
		local e_void = (not GridNav.IsTraversable(Vector(p.x + 180, p.y, p.z)))
			and (not GridNav.IsTraversable(Vector(p.x + 320, p.y, p.z)))
		local w_void = (not GridNav.IsTraversable(Vector(p.x - 180, p.y, p.z)))
			and (not GridNav.IsTraversable(Vector(p.x - 320, p.y, p.z)))
		if e_void and not w_void and GridNav.IsTraversable(Vector(p.x - 180, p.y, p.z)) then
			ve = ve + 1
		elseif w_void and not e_void and GridNav.IsTraversable(Vector(p.x + 180, p.y, p.z)) then
			vw = vw + 1
		end
	end
	if hero then
		for _, pe in ipairs(plates.ally_info(hero)) do
			if pe.pos and (pe.pos - pos):Length2D() < 2600 then vote_edge(pe.pos) end
		end
	end
	vote_edge(pos)
	local dir, src = nil, nil
	if rope.logic and rope.logic ~= false and math.abs(rope.logic.x - pos.x) > 300 then
		dir, src = (rope.logic.x > pos.x) and 1 or -1, "logic"
	elseif ve > vw then dir, src = 1, "edge"
	elseif vw > ve then dir, src = -1, "edge"
	else
		local ex_r = exit_spot(hero)
		if ex_r and math.abs(ex_r.x - pos.x) > 2000 then
			dir, src = (ex_r.x > pos.x) and 1 or -1, "exit"
		end
	end
	local al = al_hint or rope.entry_airlock
	if not dir and al then
		if math.abs(pos.x - al.x) > 240 then
			dir, src = (pos.x > al.x) and 1 or -1, "airlock"
		else
			for _, e in ipairs(plates.get_scene_lists() or {}) do
				if Entities.Contains(e) then
					local m = plates.prop_model(e)
					if m and m:find("entrance_door", 1, true) then
						local eo = Entity.GetAbsOrigin(e)
						if eo and (eo - al):Length2D() < 650 and math.abs(eo.x - al.x) > 60 then
							dir, src = (eo.x > al.x) and 1 or -1, "door"
							break
						end
					end
				end
			end
			if not dir then
				local e_ok = GridNav.IsTraversable(Vector(al.x + 1100, al.y, pos.z))
					and not GridNav.IsTraversable(Vector(al.x + 1380, al.y, pos.z))
				local w_ok = GridNav.IsTraversable(Vector(al.x - 1100, al.y, pos.z))
					and not GridNav.IsTraversable(Vector(al.x - 1380, al.y, pos.z))
				if e_ok and not w_ok then dir, src = 1, "probe" elseif w_ok and not e_ok then dir, src = -1, "probe" end
			end
		end
	end
	if dir then
		rope.dir = dir
		log("rope: dir", dir, src)
		return dir
	end
	rope.dir_retry = now() + 0.5
	return 1
end

function sready.rope_pt(room_o, off, fallback_z)
	local dir = rope.dir or 1
	return sready.offset_pt(room_o, {off[1] * dir, off[2], off[3]}, fallback_z)
end

function sready.find_room_origin(hero, kind)
	local rc = sready._room_c
	if not rc then rc = {}; sready._room_c = rc end
	local tc = os.clock()
	local c = rc[kind]
	if c and c.hero == hero and c.enc == run.encounter and tc - c.t < 0.1 then return c.v end
	local v = sready._find_room_origin_raw(hero, kind)
	rc[kind] = {t = tc, hero = hero, enc = run.encounter, v = v}
	return v
end

function sready._find_room_origin_raw(hero, kind)
	local cfg = sready.MAP_OFFSETS[kind]
	local pos = Entity.GetAbsOrigin(hero)
	if cfg and cfg.logic then
		local best_o, best_d = nil, 7500
		for _, npc in ipairs(fight.world()) do
			if npc ~= hero and Entity.IsEntity(npc) then
				local un = NPC.GetUnitName(npc)
				if un == cfg.logic then
					local o = Entity.GetAbsOrigin(npc)
					local d = (o - pos):Length2D()
					if d < best_d then best_o, best_d = o, d end
				end
			end
		end
		if best_o then return best_o end
		local ents = fight.entities()
		local fro = sready._fro
		local fro_hit = fro ~= nil and fro.ents == ents and fro.kind == kind and fro.hero == hero
		if fro_hit then best_o = fro.o end
		for _, e in ipairs(fro_hit and {} or ents) do
			if e ~= hero and Entity.IsEntity(e) then
				local matched = false
				if Entity.GetUnitName then
					local ok_u, un = pcall(Entity.GetUnitName, e)
					if ok_u and un == cfg.logic then matched = true end
				end
				if not matched and Entity.GetUnitDesignerName then
					local ok_d, dn = pcall(Entity.GetUnitDesignerName, e)
					if ok_d and dn == cfg.logic then matched = true end
				end
				if not matched and kind == "globe" then
					local ok_c, cn = pcall(Entity.GetClassName, e)
					if ok_c and type(cn) == "string" then
						local lcn = cn:lower()
						if (lcn:find("rolling_globe", 1, true) or lcn:find("rollingglobe", 1, true) or lcn:find("globetrot", 1, true))
							and not lcn:find("ball", 1, true) then
							matched = true
						end
					end
				end
				if matched then
					local ok_o, o = pcall(Entity.GetAbsOrigin, e)
					if ok_o and o then
						local d = (o - pos):Length2D()
						if d < best_d then best_o, best_d = o, d end
					end
				end
			end
		end
		sready._fro = {ents = ents, kind = kind, hero = hero, o = best_o}
		if best_o then
			if kind == "globe" and side.globe then
				side.globe.enc = run.encounter
				side.globe.room_o = best_o
			end
			return best_o
		end
	end
	if kind == "globe" then
		local bsx, bsy, bsz, bcnt = 0, 0, 0, 0
		for _, ball in ipairs(plates.get_globe_balls()) do
			if Entities.Contains(ball) then
				local bo = Entity.GetAbsOrigin(ball)
				if bo and (bo - pos):Length2D() < 5500 and not plates.is_old_point(bo, 240) then
					bsx, bsy, bsz, bcnt = bsx + bo.x, bsy + bo.y, bsz + bo.z, bcnt + 1
				end
			end
		end
		if bcnt >= 2 then
			local ctr = Vector(bsx / bcnt, bsy / bcnt, bsz / bcnt)
			if side.globe then side.globe.enc, side.globe.room_o = run.encounter, ctr end
			return ctr
		end
		if side.globe and side.globe.room_o and side.globe.enc == run.encounter
			and (side.globe.room_o - pos):Length2D() < 6000 then
			return side.globe.room_o
		end
		local all_props = plates.get_scene_lists()
		local sx, sy, sz, cnt = 0, 0, 0, 0
		local by_m = {}
		for _, e in ipairs(all_props) do
			if Entities.Contains(e) then
				local o = Entity.GetAbsOrigin(e)
				if o and (o - pos):Length2D() < 5500 and not plates.is_old_point(o, 240) then
					local tag = plates.entity_tag(e)
					local m = plates.prop_model(e)
					if tag ~= "" and (tag:find("carnival_ball", 1, true) or tag:find("rolling_globe", 1, true)
						or tag:find("player_ball", 1, true) or tag:find("globe", 1, true))
						and not tag:find("target", 1, true) and not tag:find("cannon", 1, true)
						and not tag:find("debris", 1, true) and not tag:find("projectile", 1, true)
						and not tag:find("dummy", 1, true) and not tag:find("button", 1, true) and not tag:find("plate", 1, true) then
						sx, sy, sz, cnt = sx + o.x, sy + o.y, sz + o.z, cnt + 1
					elseif m then
						local g4 = by_m[m]
						if not g4 then g4 = {}; by_m[m] = g4 end
						g4[#g4 + 1] = o
					end
				end
			end
		end
		if cnt >= 2 then
			local ctr = Vector(sx / cnt, sy / cnt, sz / cnt)
			if side.globe then side.globe.enc, side.globe.room_o = run.encounter, ctr end
			return ctr
		end
		for _, g4 in pairs(by_m) do
			if #g4 == 4 then
				local cx = (g4[1].x + g4[2].x + g4[3].x + g4[4].x) * 0.25
				local cy = (g4[1].y + g4[2].y + g4[3].y + g4[4].y) * 0.25
				local cz = (g4[1].z + g4[2].z + g4[3].z + g4[4].z) * 0.25
				local rmin, rmax, zmin, zmax = math.huge, 0, math.huge, -math.huge
				for _, p4 in ipairs(g4) do
					local rd = math.sqrt((p4.x - cx) ^ 2 + (p4.y - cy) ^ 2)
					if rd < rmin then rmin = rd end
					if rd > rmax then rmax = rd end
					if p4.z < zmin then zmin = p4.z end
					if p4.z > zmax then zmax = p4.z end
				end
				if (zmax - zmin) <= 45 and rmin >= 480 and rmax <= 820 and rmax <= rmin * 1.35 then
					local min_edge, max_edge = math.huge, 0
					for a = 1, 4 do
						for b = a + 1, 4 do
							local ed = (g4[a] - g4[b]):Length2D()
							if ed < min_edge then min_edge = ed end
							if ed > max_edge then max_edge = ed end
						end
					end
					if min_edge >= 720 and max_edge <= 1450 then
						local ctr = Vector(cx, cy, cz)
						if side.globe then side.globe.enc, side.globe.room_o = run.encounter, ctr end
						return ctr
					end
				end
			end
		end
		return nil
	end
	if kind == "rope" then
		if rope.logic and rope.logic ~= false and (rope.logic - pos):Length2D() < 7500 then
			return rope.logic
		end
		local all_props, airlocks = plates.get_scene_lists()
		local rx, ry, rz, rcnt = 0, 0, 0, 0
		for _, e in ipairs(all_props) do
			if Entities.Contains(e) then
				local m = plates.prop_model(e)
				if m and m:find("rope_model", 1, true) then
					local o = Entity.GetAbsOrigin(e)
					if o and (o - pos):Length2D() < 6500 then
						rx, ry, rz, rcnt = rx + o.x, ry + o.y, rz + o.z, rcnt + 1
					end
				end
			end
		end
		if rcnt >= 2 then
			local ctr = Vector(rx / rcnt, ry / rcnt, pos.z)
			if not rope.dir and math.abs(ctr.x - pos.x) > 300 then
				rope.dir = (ctr.x > pos.x) and 1 or -1
				log("rope: dir", rope.dir, "rope_model")
			end
			rope.derived_origin = ctr
			return ctr
		end
		if rope.derived_origin and (rope.derived_origin - pos):Length2D() < 7500 then
			return rope.derived_origin
		end
		local ref_sp = run.stage_start_pos or pos
		local best_al, best_ad = nil, 2600
		for _, al in ipairs(airlocks or {}) do
			if Entities.Contains(al) then
				local ao = Entity.GetAbsOrigin(al)
				if ao then
					local d = (ao - ref_sp):Length2D()
					if d < best_ad then best_al, best_ad = ao, d end
				end
			end
		end
		if best_al then
			rope.entry_airlock = best_al
			local dir = sready.rope_dir(hero, pos, best_al)
			local ctr = Vector(best_al.x + dir * 4462, best_al.y, pos.z)
			if rope.dir then rope.derived_origin = ctr end
			return ctr
		end
		local ex_r = exit_spot(hero)
		if ex_r and math.abs(ex_r.x - pos.x) > 2000 then
			local dir = (ex_r.x > pos.x) and 1 or -1
			rope.dir = rope.dir or dir
			local ctr = Vector(ex_r.x - dir * 4713, ex_r.y, pos.z)
			rope.derived_origin = ctr
			return ctr
		end
		return nil
	elseif kind == "cannon" then
		local all_props = plates.get_scene_lists()
		local sx, sy, sz, cnt = 0, 0, 0, 0
		local by_m = {}
		for _, e in ipairs(all_props) do
			if Entities.Contains(e) then
				local o = Entity.GetAbsOrigin(e)
				if o and (o - pos):Length2D() < 5500 then
					local m = plates.prop_model(e)
					if m then
						if (m:find("canival_cannon", 1, true) or m:find("cannon", 1, true) or m:find("launcher", 1, true))
							and not m:find("target", 1, true) and not m:find("duck", 1, true)
							and not m:find("ring", 1, true) and not m:find("balloon", 1, true)
							and not m:find("dummy", 1, true) and not m:find("gold", 1, true)
							and not m:find("button", 1, true) and not m:find("plate", 1, true)
							and not m:find("debris", 1, true) and not m:find("projectile", 1, true) then
							sx, sy, sz, cnt = sx + o.x, sy + o.y, sz + o.z, cnt + 1
						else
							local g = by_m[m]
							if not g then g = {}; by_m[m] = g end
							g[#g + 1] = o
						end
					end
				end
			end
		end
		if cnt >= 2 then return Vector(sx / cnt, sy / cnt, sz / cnt) end
		for _, g in pairs(by_m) do
			if #g == 4 then
				local cx = (g[1].x + g[2].x + g[3].x + g[4].x) * 0.25
				local cy = (g[1].y + g[2].y + g[3].y + g[4].y) * 0.25
				local cz = (g[1].z + g[2].z + g[3].z + g[4].z) * 0.25
				local rmin, rmax, zmin, zmax = math.huge, 0, math.huge, -math.huge
				for _, p4 in ipairs(g) do
					local rd = math.sqrt((p4.x - cx) ^ 2 + (p4.y - cy) ^ 2)
					if rd < rmin then rmin = rd end
					if rd > rmax then rmax = rd end
					if p4.z < zmin then zmin = p4.z end
					if p4.z > zmax then zmax = p4.z end
				end
				if (zmax - zmin) <= 40 and rmin >= 140 and rmax <= 230 and rmax <= rmin * 1.20 then
					local min_edge = math.huge
					for a = 1, 4 do
						for b = a + 1, 4 do
							local ed = (g[a] - g[b]):Length2D()
							if ed < min_edge then min_edge = ed end
						end
					end
					if min_edge >= 200 and min_edge <= 320 then
						return Vector(cx, cy, cz)
					end
				end
			end
		end
		local known_c = Vector(-6400, 2048, 512)
		if (known_c - pos):Length2D() < 4600 then
			for _, off in ipairs(sready.MAP_OFFSETS.cannon.pts) do
				local pt = Vector(known_c.x + off[1], known_c.y + off[2], off[3])
				local wp = GridNav.IsTraversable(pt) and pt or spot.snap_walkable(pt, 210)
				if wp and plates.near_path_ok(pos, wp, 160) then
					return known_c
				end
			end
		end
	end
	return nil
end

