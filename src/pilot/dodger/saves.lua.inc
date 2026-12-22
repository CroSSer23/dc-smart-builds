function D.light_lag(sz, x, y, speed, outside)
	if not (sz and sz.x and sz.y) then return false end
	local dx, dy = sz.x - x, sz.y - y
	local d = math.sqrt(dx * dx + dy * dy)
	local margin = math.max(80, (sz.r or 305) - 65)
	if d < 40 then return false end
	local away = (dx * (sz.vx or 0) + dy * (sz.vy or 0)) / d
	local excess = d - margin
	if outside then return excess > math.max(90, 0.42 * (speed - away)) end
	return away > 0 and speed - away < 65 and excess + 0.38 * away > 0
end

function D.try_shukuchi(hero, pt, hx, hy, def, q, ctx)
	if not (ctx and ctx.items and ctx.shukuchi and pt and def and q and hx and hy)
		or q.precaution_only or def.tethered or (def.ms or 550) >= 530 or NPC.IsStunned(hero) then return false end
	local light = D.light_lag(q.safe_zone, hx, hy, def.ms, q.outside_safe)
	if not light and (not q.primary or (q.danger or 0) <= 0 or (q.max_tier < TIER_HEAVY and not q.has_cc)) then return false end
	local state = Enum.ModifierState
	if state.MODIFIER_STATE_ROOTED and NPC.HasState(hero, state.MODIFIER_STATE_ROOTED) then return false end
	if NPC.IsChannellingAbility(hero) and not (ctx.cm_mode and ctx.cm_mode(hero)) then return false end
	local distance = math.sqrt((pt.x - hx) ^ 2 + (pt.y - hy) ^ 2)
	local left = light and 0.28 or q.min_tti or 0
	local blocked = light or (q.primary and q.primary.wheel and (pt.safe == false or (def.ms <= 310 and distance > 140)))
		or stall_streak.n > 0 and os.clock() - stall_streak.last_t < 0.44
	if not blocked and q.primary.landing == "frog" and distance >= 120 and left <= 1.8 then
		local _, _, close = collect_enemies(hero, Entity.GetAbsOrigin(hero), false, def.gt, tick_scan)
		blocked = (close or 0) >= 2
	end
	if distance < 85 or left > (blocked and 1.8 or 1.10) or (left <= 0 and distance < 160) then return false end
	if not blocked and left > 0 and distance / math.max(1, def.ms) + face_time(hero, pt.x, pt.y, pt.z or 0) + WHEEL_ORDER.lag + 0.12 < left then return false end
	if not ctx.shukuchi(hero, DODGER_TAG, false) then return false end
	if Log and Log.Write then
		Log.Write(string.format("[DC-Dodger] SHUKUCHI t=%.2f d=%.0f v=%.0f why=%s", def.gt, distance, def.ms, light and "spotlight" or q.primary.label or "?"))
	end
	return true
end

function D.cookie_candidate(hero, origin, ab, target, p, def, q, lat)
	if q.precaution_only then return end
	local h = q.primary
	if not h or q.outside_safe or q.tracking_soon or h.sh == "tracking" or h.self_host or h.break_tether
		or h.infest or def.tethered or (h.t < TIER_HEAVY and not h.cc) then return end
	local tti = q.min_tti
	if h.landing and h.eta then tti = math.max(tti, h.eta - def.gt) end
	if tti <= lat or tti > 2.1 then return end
	local own = target == hero
	local fx, fy = hero_forward(target)
	if not fx then return end
	local distance = (p - origin):Length2D()
	local turn = own and 0 or face_time(hero, p.x, p.y, origin.z)
	local cast = turn + math.max(0, Ability.GetCastPoint(ab, false) or 0.2) + lat
	local speed = cookie_value(ab, "projectile_speed", 1200)
	local running = not own and NPC.IsRunning(target)
	local vx, vy = running and fx * def.ms or 0, running and fy * def.ms or 0
	if not own and math.sqrt((p.x + vx * cast - origin.x) ^ 2 + (p.y + vy * cast - origin.y) ^ 2) > (Ability.GetCastRange(ab) or 650) then return end
	local flight = own and cookie_value(ab, "self_cast_delay", 0.30) or distance / speed
	if running then
		for _ = 1, 2 do
			local dt = cast + flight
			flight = math.sqrt((p.x + vx * dt - origin.x) ^ 2 + (p.y + vy * dt - origin.y) ^ 2) / speed
		end
	end
	local start = cast + flight + cookie_value(ab, "pre_hop_duration", 0)
	if start + 0.06 >= tti then return end
	local out = q.max_dout
	if q.count > 1 then
		out = HAZ.query(p.x, p.y, def.gt, function(other) return other == h end, nil, target, def.hull).max_dout
	end
	if out <= 0 or (out + 10) / def.ms + (running and 0 or lat) < tti then return end
	local x, y = p.x + vx * start, p.y + vy * start
	local jump = cookie_value(ab, "jump_horizontal_distance", 425)
	local duration = cookie_value(ab, "jump_duration", 0.484)
	local lx, ly = x + fx * jump, y + fy * jump
	local walkable, clear = check_walkable(x, y, lx, ly, p.z)
	if not walkable or not clear then return end
	local function avoid(hz) return hz.sh ~= "tracking" end
	local pad = math.max(12, def.hull - 12)
	local body = {hull = def.hull}
	if running then
		local before = HAZ.eval_segment(p.x, p.y, x, y, def.gt, def.ms, avoid, 0, body)
		if before.imminent_mid or before.outside_safe then return end
	end
	local path = HAZ.eval_segment(x, y, lx, ly, def.gt + start, jump / duration, avoid, 0, body)
	if path.imminent_mid or path.end_danger > 0 or path.outside_safe or path.exposure > 0 then return end
	local part = math.min(1, (tti - start - 0.06) / duration)
	local hit = HAZ.query(x + fx * jump * part, y + fy * jump * part, def.gt + tti, avoid, pad, target, def.hull)
	local land = HAZ.query(lx, ly, def.gt + start + duration, avoid, pad, target, def.hull)
	if hit.danger > 0 or land.danger > 0 then return end
	return {target = target, x = lx, y = ly, hold = own and start or cast, score = h.t * 4 + (h.cc and 2 or 0) - def.hp_frac - tti}
end

function D.cookie_save(hero, pos, def, q, ctx, lat)
	local t = os.clock()
	if last_escape_t > 0 and t - last_escape_t < 0.20 then return false end
	if NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_SILENCED)
		or NPC.HasModifier(hero, "modifier_snapfire_mortimer_kisses")
		or NPC.HasModifier(hero, "modifier_snapfire_mortimer_kisses_dc") then return false end
	local ab = NPC.GetAbility(hero, "snapfire_firesnap_cookie_dc") or NPC.GetAbility(hero, "snapfire_firesnap_cookie")
	if not can_cast_ab(ab, NPC.GetMana(hero), t) or Ability.GetLevel(ab) < 1 or D.ward_fatal(hero, ab) then return false end
	local best
	if q.danger > 0 then
		D.cookie_guard = def.gt + 0.12
		best = D.cookie_candidate(hero, pos, ab, hero, pos, def, q, lat)
	elseif not D.commit and def.gt >= (D.cookie_poll or 0) then
		D.cookie_poll = def.gt + 0.055
		local range = Ability.GetCastRange(ab) or 650
		local function threat(h) return h.sh ~= "tracking" and (h.t >= TIER_HEAVY or h.cc) end
		for _, ally in ipairs(Heroes.GetAll() or {}) do
			if ally ~= hero and Entity.IsEntity(ally) and Entity.IsAlive(ally) and not Entity.IsDormant(ally)
				and Entity.IsSameTeam(hero, ally) and not NPC.IsIllusion(ally) and not NPC.IsChannellingAbility(ally) then
				local p = Entity.GetAbsOrigin(ally)
				if p and (p - pos):Length2D() <= range and check_context(ally, ctx) then
					local ad = hero_defenses(ally, true)
					local aq = HAZ.query(p.x, p.y, def.gt, threat, nil, ally, ad.hull)
					if aq.primary and not aq.outside_safe then
						D.cookie_guard = def.gt + 0.12
						if should_dodge(aq.primary, aq.min_tti, ad, ctx.diff, false, 1) then
							local c = D.cookie_candidate(hero, pos, ab, ally, p, ad, aq, lat)
							if c and (not best or c.score > best.score) then best = c end
						end
					end
				end
			end
		end
	end
	if not best or not ctx.cookie_enabled(ab) then return false end
	local ok, sent = pcall(Ability.CastTarget, ab, best.target, false, false, true, DODGER_TAG)
	if not ok or sent == false then
		escape_sent[Entity.GetIndex(ab)] = t + 0.12
		return false
	end
	mark_sent(ab, t)
	D.cookie_until = def.gt + best.hold + 0.04
	D.commit, D.active, D.issued_step, D.state = nil, true, true, "escape"
	D.last_reason = best.target == hero and "cookie_self" or "cookie_ally"
	D.last_preview = {hx = pos.x, hy = pos.y, hz = pos.z, gx = best.x, gy = best.y, gz = pos.z, tag = D.last_reason, col = COL_ESC, t = t}
	return true
end
