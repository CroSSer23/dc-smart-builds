largo_mem = {
	next_beat = 0, on = false, last_seen = 0,
	toggled_on_at = 0, last_toggle = 0, song_since = nil,
	ult_mode = nil, pending_toggle = nil,
	beat_t0 = nil, last_beat_idx = 0, last_prev_tick = 0, last_strum_at = 0, last_hit_fx_t = 0, using_pt = false,
	phase_off = 0, phase_seq_idx = 1,
	phase_seq = {0, 0.04, -0.04, 0.08, -0.08},
	miss_streak = 0, failures = 0,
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
				if not blitz and (n:find("bullbelly", 1, true) or n:find("blitz", 1, true) or n:find("fight_song", 1, true) or (n:find("largo", 1, true) and n:find("song_1", 1, true))) then
					blitz = ab
				elseif not hustle and (n:find("hotfeet", 1, true) or n:find("hustle", 1, true) or n:find("speed_song", 1, true) or n:find("double_time", 1, true) or (n:find("largo", 1, true) and n:find("song_2", 1, true))) then
					hustle = ab
				elseif not elixir and (n:find("island", 1, true) or n:find("elixir", 1, true) or n:find("good_vibrations", 1, true) or n:find("vibrat", 1, true) or n:find("healing_song", 1, true) or n:find("heal_song", 1, true) or (n:find("largo", 1, true) and n:find("song_3", 1, true))) then
					elixir = ab
				elseif not ult and (n:find("amphibian", 1, true) or n:find("rhapsody", 1, true))
					and not n:find("song", 1, true) and not n:find("end", 1, true) and not n:find("stop", 1, true) then
					ult = ab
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
		if (mn:match("largo_amphibian_rhapsody$") or mn:match("largo_rhapsody$") or mn:match("rhapsody_self_tracker$"))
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

local function performing(ult, blitz, hustle, elixir)
	if (blitz and not Ability.IsHidden(blitz)) or (hustle and not Ability.IsHidden(hustle))
		or (elixir and not Ability.IsHidden(elixir)) then return true end
	if not ult then return false end
	local ok, on = pcall(Ability.GetToggleState, ult)
	return ok and on == true
end

local function largo_is_singing(hero, ult, blitz, hustle, elixir, t)
	if performing(ult, blitz, hustle, elixir) then return true end
	local p = largo_mem.pending_toggle
	return p ~= nil and p.hero == hero and p.want and t >= p.at and t - p.at < 0.35
end

function fight.largo_active(hero)
	if not hero then return false end
	local name = NPC.GetUnitName(hero)
	if name ~= "npc_dota_hero_largo" and name ~= "npc_dota_hero_largo_dc" then return false end
	local ult, blitz, hustle, elixir = largo_kit(hero)
	return largo_is_singing(hero, ult, blitz, hustle, elixir, GameRules.GetGameTime())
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
	if not want_on and (Ability.IsHidden(target_ab) or (Ability.GetCooldown(target_ab) or 0) > 0) then return false end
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
	if not ok_c or err_c == false then
		largo_log("ошибка переключения ульта (%s): %s", mode, tostring(err_c))
		return false
	end
	mark(target_ab)
	largo_mem.last_toggle = t
	if want_on then largo_mem.last_exit = nil end
	local sh = __require("assets.dc_shared") or {}
	largo_mem.pending_toggle = {hero = hero, want = want_on, at = t, mode = mode, uflags = uflags, name = Ability.GetName(target_ab) or "?",
		clean = not (NPC.IsStunned(hero) or NPC.HasState(hero, SILENCED) or NPC.HasState(hero, HEXED) or t < (sh.dodge_until or 0) or t < (sh.cog_until or 0))}
	return true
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

local function largo_dump_song_diag(hero, ult, blitz, hustle, elixir, t, rmod)
	if largo_mem.diag_song or not (Log and Log.Write) then return end
	largo_mem.diag_song = true
	local sn = {}
	local mana = NPC.GetMana(hero) or 0
	for _, s in ipairs({blitz, hustle, elixir}) do
		if s then
			sn[#sn + 1] = string.format("%s(h=%s,a=%s,l=%d,cd=%.2f,mc=%.0f,c=%s)",
				tostring(Ability.GetName(s)),
				tostring(Ability.IsHidden(s)), tostring(Ability.IsActivated(s)),
				Ability.GetLevel(s) or 0, Ability.GetCooldown(s) or 0,
				Ability.GetManaCost(s) or 0, tostring(Ability.IsCastable(s, mana)))
		end
	end
	local rm_name = rmod and (Modifier.GetName(rmod) or "?") or "nil"
	local rm_ti = (rmod and Modifier.GetThinkInterval and select(2, pcall(Modifier.GetThinkInterval, rmod))) or 0
	local rm_pt = (rmod and Modifier.GetPreviousTick and select(2, pcall(Modifier.GetPreviousTick, rmod))) or 0
	local rm_ct = (rmod and Modifier.GetCreationTime(rmod)) or 0
	local mods_s = {}
	for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
		local mn = Modifier.GetName(m) or ""
		local ml = mn:lower()
		if ml:find("largo", 1, true) or ml:find("rhapsody", 1, true) or ml:find("groov", 1, true) or ml:find("song", 1, true) then
			mods_s[#mods_s + 1] = string.format("%s(ct=%.2f,st=%d)", mn, Modifier.GetCreationTime(m) or 0, Modifier.GetStackCount(m) or 0)
		end
	end
	largo_log("вход в ноты: beat=%.2f rmod=%s(ct=%.2f,ti=%.2f,pt=%.2f) songs=[%s] mods=[%s]",
		largo_beat_interval(hero, ult, rmod), rm_name, rm_ct, tonumber(rm_ti) or 0, tonumber(rm_pt) or 0,
		table.concat(sn, ", "), table.concat(mods_s, ", "))
end

local function largo_has_buff(hero, pats)
	for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
		local mn = (Modifier.GetName(m) or ""):lower()
		if not mn:find("affix", 1, true) then
			for _, p in ipairs(pats) do
				if mn:find(p, 1, true) then return true end
			end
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
	if data.entity ~= hero and data.entityForModifiers ~= hero then return end
	if not largo_mem.on then return end
	local p = largo_mem.pending_note
	local t = GameRules.GetGameTime()
	if not p or t < p.at or t > p.expire then return end
	if nm:find("aoe", 1, true) or nm:find("fight_song", 1, true) or nm:find("buff_caster", 1, true) or nm:find("fightsong", 1, true)
		or nm:find("double_time", 1, true) or nm:find("good_vibrations", 1, true)
		or nm:find("vibrat", 1, true) or nm:find("heal", 1, true) or nm:find("speed", 1, true) then
		local heal_fx = nm:find("vibrat", 1, true) or nm:find("heal", 1, true)
		local speed_fx = nm:find("double_time", 1, true) or nm:find("speed", 1, true)
		local damage_fx = nm:find("fightsong", 1, true) or nm:find("fight_song", 1, true)
		if heal_fx and p.heal then p.heal_fx = true end
		if speed_fx and p.speed then p.speed_fx = true end
		if damage_fx and p.damage then p.damage_fx = true end
		if (heal_fx and p.heal) or (speed_fx and p.speed) or (damage_fx and p.damage)
			or (not heal_fx and not speed_fx and not damage_fx and nm:find("amphibian_rhapsody", 1, true)) then
			largo_mem.last_hit_fx_t = t
		end
	end
	largo_mem.fx_seen = largo_mem.fx_seen or {}
	if not largo_mem.fx_seen[nm] and (largo_mem.fx_seen_n or 0) < 4 then
		largo_mem.fx_seen[nm] = true
		largo_mem.fx_seen_n = (largo_mem.fx_seen_n or 0) + 1
		largo_log("fx: %s (dt=%.2f)", nm, t - (largo_mem.beat_t0 or t))
	end
end
