local function level_up(hero)
	local points = Hero.GetAbilityPoints(hero)
	local last, t = run.last_train, now()
	if last and t < last.t then last = nil end
	if last and t - last.t < 0.6 then return false end
	if last then
		local live = NPC.GetAbility(hero, last.name)
		local same = live and Entity.GetIndex(live) == last.index
		if (same and Ability.GetLevel(live) > last.level) or (not same and points < last.points) then
			if run.train_fails then run.train_fails[last.index] = nil end
			run.train_blocked[last.index] = nil
		elseif points > 0 then
			run.train_fails = run.train_fails or {}
			local fc = (run.train_fails[last.index] or 0) + 1
			run.train_fails[last.index] = fc
			run.train_blocked[last.index] = t + (fc == 1 and 1.2 or fc == 2 and 5 or fc == 3 and 15 or 60)
		end
	end
	run.last_train = nil
	if points <= 0 or (ui.ported_extra:Get() and plates.wait_prize(hero, now())) then return false end
	local ab, src_tag = next_skill(hero)
	if not ab then return false end
	if order(ORDER.DOTA_UNIT_ORDER_TRAIN_ABILITY, nil, nil, ab) == false then return false end
	run.last_train = {index = Entity.GetIndex(ab), points = points, t = t, name = Ability.GetName(ab), level = Ability.GetLevel(ab) or 0}
	if Log and Log.Write then
		Log.Write(string.format("[SelfPlay] Прокачка: %s -> ур.%d (%s)",
			tostring(Ability.GetName(ab) or "?"), math.floor((Ability.GetLevel(ab) or 0) + 1),
			src_tag == "brain" and "dc-build-brain" or src_tag == "plan" and "HERO_PLAN" or tostring(src_tag)))
	end
	return true
end

local function nearest_npc(hero, match, radius)
	local pos = Entity.GetAbsOrigin(hero)
	local best, pick = radius or math.huge, nil
	local w = fight.world()
	local nc = run._nn_cache
	if not nc or nc.w ~= w then
		local ns, nm, og, xs, ys = {}, {}, {}, {}, {}
		local k = 0
		for _, npc in ipairs(w) do
			if Entity.IsAlive(npc) and not Entity.IsDormant(npc) then
				local name = NPC.GetUnitName(npc)
				local o = name and Entity.GetAbsOrigin(npc)
				if o then
					k = k + 1
					ns[k], nm[k], og[k], xs[k], ys[k] = npc, name, o, o.x, o.y
				end
			end
		end
		nc = {w = w, n = k, ns = ns, nm = nm, og = og, xs = xs, ys = ys}
		run._nn_cache = nc
	end
	local px, py = pos.x, pos.y
	local ns, nm, og, xs, ys = nc.ns, nc.nm, nc.og, nc.xs, nc.ys
	for i = 1, nc.n do
		local dx, dy = xs[i] - px, ys[i] - py
		local lim = best + 1
		if dx * dx + dy * dy < lim * lim then
			local d = (og[i] - pos):Length2D()
			if d < best and match(nm[i], ns[i]) then best, pick = d, ns[i] end
		end
	end
	return pick, best
end


function plates.clear_nav_cache()
	run.nav_cache, run.nav_cache_n, run.path_ok_cache, run.tree_cache, run.gnav_fast = nil, 0, nil, nil, nil
	run.path, run.len_path, run.nav_stick, run.walk_detour, run.walk_direct = nil, nil, nil, nil, nil
	run.temp_trees, run.roshan_steer = nil, nil
	run.wall_cells, run.wall_version = nil, (run.wall_version or 0) + 1
	run.ent_cache = nil
	if plates.get_scene_lists then plates.get_scene_lists(true) end
end

function plates.start_is_old()
	if not run.stage_start_pos then return false end
	if plates.is_old_point and plates.is_old_point(run.stage_start_pos, 650) then return true end
	return not run.stage_teleported
end

function plates.ally_info(hero)
	local team = Entity.GetTeamNum(hero)
	local peers, ready = {}, {}
	local skip_entry = (not run.in_airlock) and (not backstage_open())
	local start_old = skip_entry and plates.start_is_old()
	local tp_fresh = skip_entry and run.stage_teleported and (now() - (run.stage_start_at or 0)) < 2.5
	local function at_old_start(p)
		if not skip_entry or not p then return false end
		if plates.is_old_point and plates.is_old_point(p, 520) then return true end
		if start_old and run.stage_start_pos and (p - run.stage_start_pos):Length2D() < 560 then return true end
		if tp_fresh and run.stage_start_pos and (p - run.stage_start_pos):Length2D() < 260 then return true end
		return false
	end
	for _, u in ipairs(fight.heroes()) do
		if u ~= hero and Entity.IsAlive(u) and Entity.GetTeamNum(u) == team and NPC.IsHero(u) and not NPC.IsIllusion(u) then
			local p = Entity.GetAbsOrigin(u)
			local is_rope_r = NPC.HasModifier(u, "modifier_dark_carnival_tight_rope_ready")
			local is_r = is_rope_r or (NPC.HasModifier(u, PLATE) and not at_old_start(p))
			local e = {unit = u, pos = p, ready = is_r, old_start = at_old_start(p)}
			peers[#peers + 1] = e
			if is_r then ready[#ready + 1] = e end
		end
	end
	local cluster_center, cluster_n = nil, 0
	for pass = 1, 2 do
		for i = 1, #peers do
			if pass == 2 or not peers[i].old_start then
				local sx, sy, sz, cnt = peers[i].pos.x, peers[i].pos.y, peers[i].pos.z, 1
				for j = 1, #peers do
					if j ~= i and (pass == 2 or not peers[j].old_start) and (peers[j].pos - peers[i].pos):Length2D() <= 780 then
						sx, sy, sz, cnt = sx + peers[j].pos.x, sy + peers[j].pos.y, sz + peers[j].pos.z, cnt + 1
					end
				end
				if cnt >= 2 and cnt > cluster_n then
					cluster_n = cnt
					cluster_center = Vector(sx / cnt, sy / cnt, sz / cnt)
				end
			end
		end
		if cluster_center then break end
	end
	return peers, ready, cluster_center, cluster_n
end

plates._model_fields = {
	"CBodyComponent.m_modelState.m_ModelName",
	"m_CBodyComponent.m_modelState.m_ModelName",
	"m_CBodyComponent.m_skeletonInstance.m_modelState.m_ModelName",
	"m_skeletonInstance.m_modelState.m_ModelName",
	"m_ModelName",
}
plates._generic_prop_names = {
	prop_dynamic = true,
	prop_dynamic_override = true,
	prop_physics = true,
	info_target = true,
	dota_item_drop = true,
	trigger_dota = true,
	env_deferred_light = true,
}

function plates.prop_model(e)
	if not e then return nil end
	local ec = run.ent_cache
	local idx = Entity.GetIndex and Entity.GetIndex(e) or nil
	if ec and idx then
		ec.models = ec.models or {}
		local cached = ec.models[idx]
		if cached ~= nil then return cached or nil end
	end
	local res = nil
	if Entity.GetModelName then
		local ok, m = pcall(Entity.GetModelName, e)
		if ok and type(m) == "string" and m ~= "" then res = m:lower() end
	end
	if not res and Entity.GetField then
		if plates._model_field then
			local ok, m = pcall(Entity.GetField, e, plates._model_field, false)
			if ok and type(m) == "string" and m ~= "" then res = m:lower() end
		end
		if not res then
			for _, fld in ipairs(plates._model_fields) do
				if fld ~= plates._model_field then
					local ok, m = pcall(Entity.GetField, e, fld, false)
					if ok and type(m) == "string" and m ~= "" then
						plates._model_field = fld
						res = m:lower()
						break
					end
				end
			end
		end
	end
	if not res and Entity.GetUnitName then
		local ok, un = pcall(Entity.GetUnitName, e)
		if ok and type(un) == "string" and un ~= "" then
			local lun = un:lower()
			if not plates._generic_prop_names[lun] then res = lun end
		end
	end
	if not res and Entity.GetUnitDesignerName then
		local ok, dn = pcall(Entity.GetUnitDesignerName, e)
		if ok and type(dn) == "string" and dn ~= "" then
			local ldn = dn:lower()
			if not plates._generic_prop_names[ldn] then res = ldn end
		end
	end
	if ec and idx then
		ec.models = ec.models or {}
		ec.models[idx] = res or false
	end
	return res
end

