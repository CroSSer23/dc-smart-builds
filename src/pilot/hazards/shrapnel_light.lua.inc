function H.morph_room()
	return tostring(shared.run_stage or ""):find("morphling_automaton", 1, true)
		or tostring(shared.boss_active_name or ""):find("morphling", 1, true)
end

function H.allied_shrapnel_thinker(ent)
	if not (ent and hero_team and safe_uname(ent) == "npc_dota_thinker") then return false end
	local ok, team = pcall(Entity.GetTeamNum, ent)
	return ok and team == hero_team
end

function H.shrapnel_recent(t)
	local dt = H.last_shrapnel and t - H.last_shrapnel
	return dt and dt >= -0.12 and dt <= 2.6
end

function H.shrapnel_warning(hz)
	local name = MORPH .. "sniper_shrapnel"
	local kv = KV_ABILITIES[name]
	hz.ability_name, hz.label, hz.t, hz.guarded = name, "morph_shrapnel", kv.t, true
	hz.eta = hz.t0 + kv.dly
	hz.t_hit, hz.dmax = hz.eta, kv.dmax
	hz.shrapnel_end = hz.eta + kv.dur
	hz.t_exp = hz.shrapnel_end
end

function H.shrapnel_launch(t)
	H.last_shrapnel = t
	for _, h in pairs(active) do
		if h.morph_mark and not h.marker_seen and h.landing == "marker" and math.abs((h.r or 0) - 300) <= 5
			and h.t0 and t >= h.t0 and t - h.t0 <= 0.12 then H.shrapnel_warning(h) end
	end
end

function H.shrapnel_confirm(t)
	local chosen, dist
	for _, h in pairs(active) do
		if h.x and h.y and h.t0 and h.t_exp and t < h.t_exp then
			local d = (hero_x - h.x) ^ 2 + (hero_y - h.y) ^ 2
			if d <= ((h.r or 300) + hero_hull) ^ 2 then
				if h.ability_name == MORPH .. "sniper_shrapnel" and not h.pending_shrapnel then return end
				if h.pending_shrapnel or (h.morph_mark and h.landing == "marker" and math.abs((h.r or 0) - 300) <= 5
					and t - h.t0 >= 0.65 and t - h.t0 < 2.1) then
					if not dist or d < dist then chosen, dist = h, d end
				end
			end
		end
	end
	if not chosen then return end
	if chosen.pending_shrapnel then chosen.pending_shrapnel = nil
	else H.shrapnel_warning(chosen) end
end

function H.shrapnel_ground(h, t)
	if h.eta and t < h.eta then return false end
	h.sh, h.landing, h.t_hit, h.eta = "zone", nil, 0, nil
	h.src_ent, h.follow_ent, h.exact_tti = nil, nil, nil
	for _, seen in pairs(active) do
		if seen.ability_name == h.ability_name and not (seen.shrapnel_end or seen.pending_shrapnel)
			and seen.x and seen.y and h.x and h.y and seen.sh == "zone" and (seen.t_exp or 0) > t
			and (h.x - seen.x) ^ 2 + (h.y - seen.y) ^ 2 <= 72 ^ 2 then return true end
	end
	return false
end

function H.check_light(hero, t, amount)
	if not Entity.IsEntity(hero) or amount > math.max(1, Entity.GetMaxHealth(hero)) * 0.115 then return end
	local p = Entity.GetAbsOrigin(hero)
	if not p then return end
	local best, gap = nil, math.huge
	for _, sz in ipairs(safe_zones) do
		local d = (p.x - sz.x) ^ 2 + (p.y - sz.y) ^ 2
		if d < gap then best, gap = sz, d end
	end
	local prev = H.light_damage
	local near = best and gap <= math.max(35, math.min(145, (best.r or 230) * 0.63)) ^ 2
	if not near then
		H.light_damage = nil
	elseif prev and prev.id == best.id and t >= prev.at and t - prev.at < 0.064 then
		return
	elseif prev and prev.id == best.id and t - prev.at >= 0.064 and t - prev.at <= 0.32 then
		H.light_retry = {at = t, expires = t + 1.25, x = best.x, y = best.y, radius = math.min(155, (best.r or 230) * 0.6)}
		H.light_damage = nil
		next_sp_scan_t = 0
	else
		H.light_damage = {id = best.id, at = t}
	end
	if Log and Log.Write and (not H.light_note or t < H.light_note or t - H.light_note > 0.95
		or (H.light_retry and H.light_retry.at == t and t - H.light_note > 0.09)) then
		H.light_note = t
		Log.Write(string.format("[DC-Spot] %.2f hp=%d hit=%.0f at=(%.0f,%.0f) zones=%d src=%s center=(%.0f,%.0f) radius=%.0f gap=%.0f age=%.2f recheck=%d",
			t, Entity.GetHealth(hero), amount, p.x, p.y, #safe_zones, best and tostring(best.id or best.layer) or "-",
			best and best.x or 0, best and best.y or 0, best and best.r or 0, best and math.sqrt(gap) or -1,
			best and t - (best.vt or best.t0 or t) or -1, H.light_retry and t < H.light_retry.expires and 1 or 0))
	end
end
