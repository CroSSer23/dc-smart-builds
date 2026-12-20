largo_mem = {
	next_beat = 0, on = false, leave_at = nil, last_seen = 0,
	toggled_on_at = 0, last_toggle = 0, song_since = nil,
	ult_mode = nil, pending_toggle = nil,
	beat_t0 = nil, last_beat_idx = 0, last_prev_tick = 0, last_strum_at = 0, last_hit_fx_t = 0, using_pt = false,
	phase_off = -0.05, phase_locked = false, phase_seq_idx = 1,
	phase_seq = {-0.05, 0.00, -0.10, 0.05, -0.15, 0.11, -0.20, 0.18, 0.30, 0.44, 0.58, 0.72},
	last_groovin_stacks = 0, last_groovin_die = 0, check_hit_at = 0, miss_streak = 0,
}

local function largo_kit(hero)
	local tc = os.clock()
	local kc = largo_mem._kit
	if kc and kc.h == hero and tc < kc.t then
		return kc[1], kc[2], kc[3], kc[4], kc[5], kc[6], kc[7]
	end
	local ult, blitz, hustle, elixir, frog, lick, croak
	for i = 0, 25 do
		local ab = NPC.GetAbilityByIndex(hero, i)
		if ab then
			local n = (Ability.GetName(ab) or ""):lower()
			if n ~= "" and not n:find("^special_bonus") then
				if not ult and (n:find("amphibian", 1, true) or n:find("rhapsody", 1, true)) then
					ult = ab
				elseif not blitz and (n:find("bullbelly", 1, true) or n:find("blitz", 1, true) or n:find("fight_song", 1, true) or (n:find("largo", 1, true) and n:find("song_1", 1, true))) then
					blitz = ab
				elseif not hustle and (n:find("hotfeet", 1, true) or n:find("hustle", 1, true) or n:find("speed_song", 1, true) or n:find("double_time", 1, true) or (n:find("largo", 1, true) and n:find("song_2", 1, true))) then
					hustle = ab
				elseif not elixir and (n:find("island", 1, true) or n:find("elixir", 1, true) or n:find("good_vibrations", 1, true) or n:find("vibrat", 1, true) or n:find("healing_song", 1, true) or n:find("heal_song", 1, true) or (n:find("largo", 1, true) and n:find("song_3", 1, true))) then
					elixir = ab
				elseif not frog and n:find("frogstomp", 1, true) then
					frog = ab
				elseif not lick and (n:find("catchy_lick", 1, true) or (n:find("largo", 1, true) and n:find("lick", 1, true))) then
					lick = ab
				elseif not croak and (n:find("croak_of_genius", 1, true) or (n:find("largo", 1, true) and n:find("croak", 1, true))) then
					croak = ab
				end
			end
		end
	end
	if not blitz or not hustle or not elixir then
		local q, w, e = NPC.GetAbilityByIndex(hero, 0), NPC.GetAbilityByIndex(hero, 1), NPC.GetAbilityByIndex(hero, 2)
		local function is_song_slot(ab)
			if not ab or Ability.IsHidden(ab) then return false end
			local n = (Ability.GetName(ab) or ""):lower()
			return n:find("song", 1, true) ~= nil or (n:find("largo", 1, true) ~= nil
				and not n:find("frogstomp", 1, true) and not n:find("lick", 1, true)
				and not n:find("croak", 1, true) and not n:find("amphibian", 1, true) and not n:find("rhapsody", 1, true))
		end
		if not blitz and is_song_slot(q) then blitz = q end
		if not hustle and is_song_slot(w) then hustle = w end
		if not elixir and is_song_slot(e) then elixir = e end
	end
	if ult and not blitz and not hustle and not elixir and not largo_mem.diag and Log and Log.Write then
		largo_mem.diag = true
		for i = 0, 25 do
			local ab = NPC.GetAbilityByIndex(hero, i)
			if ab then
				local n = Ability.GetName(ab) or "?"
				if n:lower():find("largo", 1, true) then Log.Write("[DC-Largo] способность: " .. n) end
			end
		end
	end
	largo_mem._kit = {ult, blitz, hustle, elixir, frog, lick, croak, h = hero, t = tc + 0.1}
	return ult, blitz, hustle, elixir, frog, lick, croak
end

local function largo_log(fmt, ...)
	if Log and Log.Write then Log.Write("[DC-Largo] " .. string.format(fmt, ...)) end
end

local function largo_rhapsody_mod(hero, since_t)
	local best, best_ct = nil, -1
	for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
		local mn = (Modifier.GetName(m) or ""):lower()
		if (mn:find("amphibian_rhapsody", 1, true) or mn:find("largo_rhapsody", 1, true))
			and not mn:find("cooldown", 1, true) and not mn:find("groovin", 1, true)
			and not mn:find("passive", 1, true)
			and not mn:find("intrinsic", 1, true) and not mn:find("aura", 1, true) then
			local ct = Modifier.GetCreationTime(m) or 0
			if (not since_t or since_t <= 0 or ct >= since_t - 2.0) and ct > best_ct then
				best, best_ct = m, ct
			end
		end
	end
	return best
end

local function largo_groovin_state(hero)
	local stacks, die, applied = 0, 0, 0
	for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
		local mn = (Modifier.GetName(m) or ""):lower()
		if mn:find("groovin", 1, true) or mn:find("fight_song", 1, true) or mn:find("bullbelly", 1, true)
			or mn:find("healing_song", 1, true) or mn:find("island_elixir", 1, true)
			or mn:find("good_vibrations", 1, true) or mn:find("vibrat", 1, true)
			or mn:find("double_time", 1, true) or mn:find("hotfeet", 1, true) then
			local sc = Modifier.GetStackCount(m) or 0
			local dt = Modifier.GetDieTime(m) or 0
			local ap = (Modifier.GetLastAppliedTime and Modifier.GetLastAppliedTime(m)) or 0
			if sc > stacks then stacks = sc end
			if dt > die then die = dt end
			if ap > applied then applied = ap end
		end
	end
	return stacks, die, applied
end

local function largo_is_singing(hero, ult, blitz, hustle, elixir, t, frog, lick, croak)
	if (blitz and not Ability.IsHidden(blitz)) or (hustle and not Ability.IsHidden(hustle)) or (elixir and not Ability.IsHidden(elixir)) then
		return true
	end
	if ult then
		local ok_ts, tv = pcall(Ability.GetToggleState, ult)
		if ok_ts and tv == true then return true end
	end
	if (frog and not Ability.IsHidden(frog)) or (lick and not Ability.IsHidden(lick)) or (croak and not Ability.IsHidden(croak)) then
		return false
	end
	if largo_mem.toggled_on_at and (t - largo_mem.toggled_on_at) < 0.35 then
		return true
	end
	return false
end

local function largo_beat_interval(hero, ult, rmod)
	if rmod and Modifier.GetThinkInterval then
		local ok_ti, ti = pcall(Modifier.GetThinkInterval, rmod)
		if ok_ti and type(ti) == "number" and ti >= 0.45 and ti <= 2.0 then
			return ti
		end
	end
	if ult then
		local lvl = Ability.GetLevel(ult)
		if lvl and lvl > 0 then
			for _, k in ipairs({"rhythm_interval", "beat_interval", "song_interval", "beat_period", "rhythm_period", "interval", "tempo"}) do
				local ok, v = pcall(Ability.GetLevelSpecialValueFor, ult, k)
				if ok and type(v) == "number" and v >= 0.45 and v <= 2.0 then
					return v
				end
			end
		end
	end
	return 1.00
end

local function largo_switch_ult(hero, ult, push, tag, want_on, t)
	local target_ab = ult
	if not want_on then
		for i = 0, 25 do
			local ab = NPC.GetAbilityByIndex(hero, i)
			if ab and ab ~= ult and not Ability.IsHidden(ab) and Ability.IsActivated(ab) then
				local n = (Ability.GetName(ab) or ""):lower()
				if (n:find("rhapsody", 1, true) or n:find("amphibian", 1, true))
					and (n:find("end", 1, true) or n:find("stop", 1, true) or n:find("cancel", 1, true) or n:find("off", 1, true)) then
					target_ab = ab
					break
				end
			end
		end
	end
	local uflags = Ability.GetBehavior(target_ab, false) or Ability.GetBehavior(target_ab, true) or 0
	if not largo_mem.ult_mode then
		largo_mem.ult_mode = has(uflags, B_TOGGLE) and "toggle" or "cast"
	end
	local mode = (target_ab ~= ult) and "cast" or largo_mem.ult_mode
	local ok_c, err_c
	if mode == "toggle" then
		ok_c, err_c = pcall(Ability.Toggle, target_ab, false, false, true, tag)
	else
		ok_c, err_c = pcall(Ability.CastNoTarget, target_ab, false, false, true, tag)
	end
	if not ok_c then
		largo_log("ошибка переключения ульта (%s): %s", mode, tostring(err_c))
	end
	mark(target_ab)
	largo_mem.last_toggle = t
	local sh = __require("assets.dc_shared") or {}
	largo_mem.pending_toggle = {want = want_on, at = t, mode = mode, uflags = uflags, name = Ability.GetName(target_ab) or "?",
		clean = not (NPC.IsStunned(hero) or NPC.HasState(hero, SILENCED) or NPC.HasState(hero, HEXED) or t < (sh.dodge_until or 0) or t < (sh.cog_until or 0))}
	if want_on then largo_mem.last_on_mode, largo_mem.last_on_at = mode, t end
end

local function largo_note_ready(hero, s)
	if not s or Ability.IsHidden(s) then return false end
	local idx = Entity.GetIndex(s)
	local last = sent[idx]
	if last then
		local dt = GameRules.GetGameTime() - last
		if dt < 0 then sent[idx] = nil elseif dt < 0.22 then return false end
	end
	local mana = NPC.GetMana(hero) or 0
	if Ability.IsCastable(s, mana) then return true end
	if Ability.IsActivated(s) and (Ability.GetCooldown(s) or 0) <= 0.05 and mana >= (Ability.GetManaCost(s) or 0) then
		return true
	end
	return false
end

local function largo_has_buff(hero, pats)
	for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
		local mn = (Modifier.GetName(m) or ""):lower()
		for _, p in ipairs(pats) do
			if mn:find(p, 1, true) then return true end
		end
	end
	return false
end

function fight.largo_on_particle(data)
	if not data or not data.name then return end
	local nm = data.name:lower()
	if not (nm:find("largo", 1, true) or nm:find("rhapsody", 1, true)) then return end
	local hero = Heroes.GetLocal()
	if not hero or not Entity.IsAlive(hero) then return end
	if data.entity and data.entity ~= hero and data.entityForModifiers and data.entityForModifiers ~= hero then return end
	if largo_mem.on then
		local t = GameRules.GetGameTime()
		if nm:find("aoe", 1, true) or nm:find("buff_caster", 1, true) or nm:find("fightsong", 1, true)
			or nm:find("double_time", 1, true) or nm:find("good_vibrations", 1, true)
			or nm:find("vibrat", 1, true) or nm:find("heal", 1, true) or nm:find("speed", 1, true) then
			largo_mem.last_hit_fx_t = t
		end
		if nm:find("beat", 1, true) or nm:find("rhythm", 1, true) or nm:find("pulse", 1, true) or nm:find("tempo", 1, true) or nm:find("ring", 1, true) then
			if largo_mem.last_beat_fx and (t - largo_mem.last_beat_fx) >= 0.45 and (t - largo_mem.last_beat_fx) <= 2.0 then
				largo_mem.fx_beat_interval = t - largo_mem.last_beat_fx
			end
			largo_mem.last_beat_fx = t
		end
		largo_mem.fx_seen = largo_mem.fx_seen or {}
		if not largo_mem.fx_seen[nm] and (largo_mem.fx_seen_n or 0) < 4 then
			largo_mem.fx_seen[nm] = true
			largo_mem.fx_seen_n = (largo_mem.fx_seen_n or 0) + 1
			largo_log("fx: %s (dt=%.2f)", nm, t - (largo_mem.beat_t0 or t))
		end
	end
end

function largo_mem.heal_need(hero, elixir)
	local heal_r = 780
	if elixir and Ability.GetSpecialValueFor then
		for _, k in ipairs({"radius", "aoe_radius", "song_radius", "aura_radius"}) do
			local ok_v, v = pcall(Ability.GetSpecialValueFor, elixir, k)
			if ok_v and type(v) == "number" and v >= 450 and v <= 1050 then
				heal_r = v
				break
			end
		end
	end
	local hx, hy = origin(hero)
	local near = Heroes.InRadius(Vector(hx, hy, 0), heal_r, Entity.GetTeamNum(hero), Enum.TeamType.TEAM_FRIEND, true, true)
	local min_hp = 1.0
	for _, u in ipairs(near or {}) do
		if u ~= hero and Entity.IsAlive(u) and not Entity.IsDormant(u) and not NPC.IsIllusion(u) then
			local is_td = false
			if NPC.IsTempestDouble then
				local ok_td, v_td = pcall(NPC.IsTempestDouble, u)
				is_td = ok_td and v_td == true
			end
			if not is_td and (NPC.HasModifier(u, "modifier_arc_warden_tempest_double") or NPC.HasModifier(u, "modifier_arc_warden_tempest_double_dc")) then is_td = true end
			if not is_td then
				local uhp = Entity.GetHealth(u) / math.max(1, Entity.GetMaxHealth(u))
				if uhp < min_hp then min_hp = uhp end
			end
		end
	end
	return min_hp
end

local function largo_strum_on_beat(hero, ult, blitz, hustle, elixir, ctx, t)
	if NPC.IsStunned(hero) or NPC.HasState(hero, SILENCED) or NPC.HasState(hero, HEXED) then return false end
	local rmod = largo_rhapsody_mod(hero, largo_mem.song_since or t)
	local beat = largo_mem.fx_beat_interval or largo_beat_interval(hero, ult, rmod)

	if largo_mem.check_hit_at and largo_mem.check_hit_at > 0 and t >= largo_mem.check_hit_at then
		largo_mem.check_hit_at = 0
		local st_now, die_now, app_now = largo_groovin_state(hero)
		local prev_st = largo_mem.last_groovin_stacks or 0
		local prev_die = largo_mem.last_groovin_die or 0
		local prev_app = largo_mem.last_groovin_app or 0
		local lost_stack = prev_st > 0 and st_now < prev_st
		local fx_hit = (largo_mem.last_hit_fx_t or 0) >= (largo_mem.last_strum_at or 0) - 0.02
		local hit = (st_now > prev_st)
			or fx_hit
			or (die_now > prev_die + 0.10)
			or (app_now > prev_app + 0.10)
			or (not lost_stack and prev_st >= 3 and st_now >= prev_st)
		if (largo_mem.strum_logs or 0) < 8 then
			largo_mem.strum_logs = (largo_mem.strum_logs or 0) + 1
			largo_log("нота %s #%d -> %s (st=%d->%d die=%.2f->%.2f fx=%s off=%.2f)",
				tostring(largo_mem.last_note_name or "?"), largo_mem.last_beat_idx or 0,
				hit and "HIT" or "MISS", prev_st, st_now, prev_die, die_now, tostring(fx_hit), largo_mem.phase_off or 0)
		end
		if hit then
			largo_mem.phase_locked = true
			largo_mem.miss_streak = 0
		else
			largo_mem.miss_streak = (largo_mem.miss_streak or 0) + 1
			local real_miss = lost_stack or (st_now == 0)
			if (not largo_mem.phase_locked and largo_mem.miss_streak >= 1)
				or (real_miss and largo_mem.miss_streak >= 2) then
				largo_mem.miss_streak = 0
				largo_mem.phase_locked = false
				local seq = largo_mem.phase_seq
				largo_mem.phase_seq_idx = ((largo_mem.phase_seq_idx or 1) % #seq) + 1
				largo_mem.phase_off = seq[largo_mem.phase_seq_idx]
				largo_mem.last_beat_idx = math.max(0, math.floor(((t - (largo_mem.beat_t0 or t) - largo_mem.phase_off) - 0.12) / beat))
			end
		end
	end

	local server_pt = 0
	if rmod and Modifier.GetPreviousTick and Modifier.GetThinkInterval then
		local ok_ti, ti = pcall(Modifier.GetThinkInterval, rmod)
		if ok_ti and type(ti) == "number" and ti >= 0.45 and ti <= 2.0 then
			local ok_pt, pt = pcall(Modifier.GetPreviousTick, rmod)
			if ok_pt and type(pt) == "number" and pt > 0 and (t - pt) >= -0.05 and (t - pt) <= beat * 1.5 then
				server_pt = pt
			end
		end
	end
	local fallback_t0 = (rmod and Modifier.GetCreationTime(rmod))
		or largo_mem.beat_t0
		or ((largo_mem.song_since and largo_mem.song_since > 0) and largo_mem.song_since or nil)
		or t
	local t0 = largo_mem.using_pt and (largo_mem.beat_t0 or fallback_t0) or fallback_t0
	if server_pt > 0 and math.abs(server_pt - (largo_mem.last_prev_tick or 0)) > 0.25 then
		local cur_t0 = largo_mem.beat_t0 or fallback_t0
		local k = math.max(0, math.floor((server_pt - cur_t0) / beat + 0.5))
		t0 = server_pt - k * beat
		largo_mem.last_prev_tick = server_pt
		largo_mem.using_pt = true
	end
	local off = largo_mem.phase_off or -0.05
	if not largo_mem.beat_t0 or math.abs(t0 - largo_mem.beat_t0) > 0.02 then
		largo_mem.beat_t0 = t0
		largo_mem.last_beat_idx = math.max(0, math.floor((t - t0 - off - 0.14) / beat))
	end
	local elapsed = t - largo_mem.beat_t0 - off
	if elapsed < beat * 0.72 then return false end
	local beat_idx = math.floor((elapsed + 0.05) / beat)
	if beat_idx < 1 or beat_idx <= (largo_mem.last_beat_idx or 0) then return false end
	local beat_t = largo_mem.beat_t0 + off + beat_idx * beat
	if t < beat_t - 0.015 then return false end
	if t > beat_t + 0.22 then
		largo_mem.last_beat_idx = beat_idx
		return false
	end

	local min_hp = math.min(ctx.hp or 1, largo_mem.heal_need(hero, elixir))
	local hx, hy = origin(hero)
	local close_press = largo_mem.last_close_press == true
	if ctx.units and #ctx.units > 0 then
		close_press = false
		for _, u in ipairs(ctx.units) do
			if dist(hx, hy, u.x, u.y) <= 360 then close_press = true; break end
		end
	end
	local want_kite = ctx.kiting == true or largo_mem.last_kiting == true
	local need_speed_buff = hustle ~= nil and not largo_has_buff(hero, {"hotfeet", "hustle", "speed_song", "double_time"})
	local last_kind = largo_mem.last_song_kind
	local hstreak = largo_mem.heal_streak or 0
	local pref
	if min_hp < 0.46 then
		if hstreak >= 3 and min_hp >= 0.30 then
			pref = (want_kite or close_press) and {hustle, blitz, elixir} or {blitz, hustle, elixir}
		else
			pref = {elixir, hustle, blitz}
		end
	elseif min_hp < 0.72 then
		if last_kind == "elixir" then
			pref = (want_kite or close_press or need_speed_buff) and {hustle, blitz, elixir} or {blitz, hustle, elixir}
		else
			pref = {elixir, blitz, hustle}
		end
	elseif want_kite or (ctx.hp < 0.66 and close_press) or (need_speed_buff and (beat_idx % 3 == 2)) then
		pref = {hustle, blitz, elixir}
	else
		pref = {blitz, hustle, elixir}
	end
	local note = nil
	for i = 1, 3 do
		local s = pref[i]
		if largo_note_ready(hero, s) then note = s; break end
	end
	if not note then
		return false
	end

	largo_mem.last_groovin_stacks, largo_mem.last_groovin_die, largo_mem.last_groovin_app = largo_groovin_state(hero)
	largo_mem.last_note_name = Ability.GetName(note) or "?"
	largo_mem.last_song_kind = (note == elixir and "elixir") or (note == hustle and "hustle") or "blitz"
	largo_mem.heal_streak = (note == elixir) and (hstreak + 1) or 0
	local function cast_song_ab(ab)
		local flags = Ability.GetBehavior(ab, false) or Ability.GetBehavior(ab, true) or 0
		if has(flags, B_NO_TARGET) then
			Ability.CastNoTarget(ab, false, false, true, ctx.tag)
		elseif has(flags, B_POINT) then
			Ability.CastPosition(ab, Vector(hx, hy, Entity.GetAbsOrigin(hero).z), false, false, true, ctx.tag)
		elseif has(flags, B_UNIT) then
			Ability.CastTarget(ab, hero, false, false, true, ctx.tag)
		else
			Ability.CastNoTarget(ab, false, false, true, ctx.tag)
		end
		mark(ab)
	end
	cast_song_ab(note)
	local has_scepter = (NPC.HasScepter and NPC.HasScepter(hero))
		or NPC.HasModifier(hero, "modifier_item_ultimate_scepter_consumed")
	if has_scepter then
		for i = 1, 3 do
			local s2 = pref[i]
			if s2 and s2 ~= note and largo_note_ready(hero, s2) then
				cast_song_ab(s2)
				break
			end
		end
	end
	largo_mem.last_beat_idx = beat_idx
	largo_mem.last_strum_at = t
	largo_mem.check_hit_at = t + math.min(0.38, beat * 0.45)
	return true
end

