local function support(hero, elixir, t, refresh)
	local m = largo_mem
	if not m.health or m.health.hero ~= hero or t < m.health.t then
		m.health = {hero = hero, t = t, history = {}, radius = 780}
	end
	local state = m.health
	if elixir and (state.ab ~= elixir or state.level ~= Ability.GetLevel(elixir)) then
		state.ab, state.level = elixir, Ability.GetLevel(elixir)
		state.sample = nil
		local radius = special(elixir, {"radius", "aoe_radius", "song_radius", "aura_radius"}) or 0
		state.radius = radius >= 350 and radius <= 1600 and radius or 780
	end
	if state.sample and (t == state.t or (not refresh and t - state.t < 0.055)) then return state.sample end
	local hx, hy = origin(hero)
	local out = {radius = state.radius, near = 1, hurt = 0, allies = {}, min = 1, urgent = false}
	local function sample(unit, self)
		local hp = Entity.GetHealth(unit) / math.max(1, Entity.GetMaxHealth(unit))
		local x, y = origin(unit)
		local d = dist(hx, hy, x, y)
		local h = state.history[unit]
		if not h or t - h.seen > 1 then h = {t = t, hp = hp, until_t = 0}; state.history[unit] = h end
		h.seen = t
		if hp >= 0.87 then h.until_t = 0
		elseif t - h.t <= 0.45 and h.hp - hp >= 0.075 then
			h.until_t = t + 1.25
			h.hp, h.t = hp, t
		end
		if t - h.t > 0.4 or hp > h.hp then h.hp, h.t = hp, t end
		local falling = t < h.until_t and hp < 0.87
		if d <= state.radius and (hp < 0.76 or falling) then
			h.since = h.since or t
		else
			h.since, h.served = nil, nil
		end
		local a = {npc = unit, x = x, y = y, d = d, hp = hp, falling = falling, inside = d <= state.radius, wait = h.since and t - h.since or 0}
		if self then
			if not state.pos or t - state.pos.t >= 0.18 then
				state.moving = state.pos and t - state.pos.t <= 0.65 and dist(x, y, state.pos.x, state.pos.y) > 20 or false
				state.pos = {x = x, y = y, t = t}
			end
			out.moving = state.moving
		end
		if not self and d < state.radius + 640 then out.allies[#out.allies + 1] = a end
		if not a.inside then return end
		if not self then
			out.near = math.min(out.near, hp)
			if h.since and not h.served and (not out.first or h.since < out.first.since) then
				out.first = {since = h.since, hp = hp, unit = unit}
			end
		end
		if hp < 0.76 or falling then out.hurt = out.hurt + 1 end
		if hp < 0.55 or falling then out.urgent = true end
		out.min = math.min(out.min, hp)
		local priority = hp - (falling and 0.18 or 0)
		if not out.target or priority < out.priority then out.target, out.priority = a, priority end
	end
	sample(hero, true)
	for _, u in ipairs(fight.heroes()) do
		if u ~= hero and Entity.IsAlive(u) and not Entity.IsDormant(u) and Entity.IsSameTeam(hero, u) and not NPC.IsIllusion(u) then
			if not fight.is_double(u) then sample(u, false) end
		end
	end
	if NPC.HasModifier(hero, "modifier_item_dark_carnival_relic_tether_order")
		or NPC.HasModifier(hero, "modifier_item_dark_carnival_relic_tether") then
		local best = math.huge
		for _, a in ipairs(out.allies) do
			if a.npc == state.link and a.d <= 1000 then out.link = a; break end
			local score = a.d + (a.d > 600 and 900 or 0) + 220 * a.hp - (a.falling and 120 or 0)
			if score < best then best, out.link = score, a end
		end
	end
	local link = out.link
	state.link = link and (link.d <= 600 or (link.npc == state.link and link.d <= 1000)) and link.npc or nil
	state.t, state.sample = t, out
	return out
end

function fight.largo_support(hero, t)
	return support(hero, nil, t)
end

function fight.largo_hold(hero, t)
	local m = largo_mem
	local pending = m.pending_toggle
	if pending and pending.hero == hero and pending.want and not m.on and t >= pending.at and t - pending.at < 0.45 then return true end
	return m.order_hero == hero and t >= (m.last_strum_at or 0) and t < (m.hold_until or 0)
end

local function resolve_note(hero, t, finish)
	local m = largo_mem
	local p = m.pending_note
	if not p then return end
	if t < p.at or hero ~= p.hero then m.pending_note = nil; return end
	if not finish and t < p.check then return end
	local stacks, die, app = 0, 0, 0
	local alive = hero and Entity.IsEntity(hero) and Entity.IsAlive(hero)
	if alive then stacks, die, app = largo_groovin_state(hero) end
	local fx = m.last_hit_fx_t ~= nil and m.last_hit_fx_t >= p.at and (m.last_hit_fx_t or 0) <= p.expire
	local fresh = alive and t <= p.expire
	local hit = fx or (fresh and (stacks > p.stacks or die > p.die + 0.10 or app > p.app + 0.10))
	if not finish and t < p.expire - 0.09 and (not hit or (p.second and stacks - p.stacks < 2
		and not (p[p.first .. "_fx"] and p[p.second .. "_fx"]))) then return end
	local missed = not hit and fresh and t >= p.check and stacks < p.stacks
	local status = hit and "HIT" or missed and "MISS" or "UNKNOWN"
	local function evidence(kind)
		if not kind then return "-" end
		if p[kind .. "_fx"] then return "fx" end
		if fresh and stacks - p.stacks >= 2 and p.second then return "stacks" end
		if not p.second and hit then return "beat" end
		return "?"
	end
	local one, two = evidence(p.first), evidence(p.second)
	m.pending_note = nil
	m.counts = m.counts or {HIT = 0, MISS = 0, UNKNOWN = 0}
	m.counts[status] = m.counts[status] + 1
	local after = -1
	if p.target and Entity.IsEntity(p.target) and Entity.IsAlive(p.target) and not Entity.IsDormant(p.target) then
		after = Entity.GetHealth(p.target) / math.max(1, Entity.GetMaxHealth(p.target))
	end
	largo_log("t=%.2f beat=%d note=%s %s late=%.0fms stacks=%d->%d fx=%s ally=%.0f%% hurt=%d target=%s d=%.0f wait=%.2fs hp=%.0f->%s totals=%d/%d/%d first_ally=%s delay_ms=%d travel=%s agh=%s first=%s second=%s heal_ok=%s",
		p.at, p.idx, p.name, status, p.late * 1000, p.stacks, stacks, tostring(fx), p.ally * 100, p.hurt, p.unit, p.distance,
		p.wait, p.hp * 100, after >= 0 and string.format("%.0f%%", after * 100) or "?", m.counts.HIT, m.counts.MISS, m.counts.UNKNOWN, p.first_name or "-", p.first_delay or -1,
		tostring(p.travel), tostring(p.scepter), one, two, p.heal and evidence("heal") or "-")
	if hit and p.heal and evidence("heal") ~= "?" and m.health and m.health.hero == hero then
		for _, h in pairs(m.health.history) do
			if h.since and h.since <= p.at and h.seen >= p.at then h.served = true end
		end
	end
	if hit then
		m.miss_streak = 0
	elseif missed and not m.using_pt then
		m.miss_streak = (m.miss_streak or 0) + 1
		if m.miss_streak >= 2 then
			m.phase_seq_idx = m.phase_seq_idx % #m.phase_seq + 1
			m.phase_off = m.phase_seq[m.phase_seq_idx]
			m.miss_streak = 0
		end
	end
end

function fight.largo_results(finish)
	local m = largo_mem
	if m.pending_note then resolve_note(m.pending_note.hero, GameRules.GetGameTime(), finish) end
	if finish then
		m.pending_note, m.counts, m.health, m.order_hero, m.hold_until = nil, nil, nil, nil, nil
		m.prep, m.rest, m.last_exit, m.confirmed_mode, m.ult_mode, m.setup = nil, nil, nil, nil, nil, nil
		m.last_hit_fx_t, m.last_strum_at, m.speed_at, m.injured_at = nil, 0, nil, nil
		m.phase_off, m.phase_seq_idx, m.miss_streak = 0, 1, 0
		m.on, m.last_toggle, m.pending_toggle, m.in_fight_until = false, 0, nil, nil
		m.retry_until, m.failures, m.basic = nil, 0, nil
		m.next_beat, m.diag, m.diag_song, m.toggled_on_at, m.song_since = 0, false, false, 0, nil
		m.beat_t0, m.last_beat_idx, m.last_prev_tick, m.using_pt = nil, 0, 0, false
	end
end

local function largo_strum_on_beat(hero, ult, blitz, hustle, elixir, ctx, t)
	local switching = largo_mem.pending_toggle
	if switching and switching.hero == hero and not switching.want and t - switching.at < 0.45 then return false end
	if NPC.IsStunned(hero) or NPC.HasState(hero, SILENCED) or NPC.HasState(hero, HEXED) then return false end
	local rmod = largo_rhapsody_mod(hero, largo_mem.song_since or t)
	local beat = largo_beat_interval(hero, ult, rmod)

	resolve_note(hero, t, false)
	if largo_mem.pending_note or (largo_mem.order_hero == hero and t >= largo_mem.last_strum_at
		and t - largo_mem.last_strum_at < beat * 0.68) then return false end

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
	local fallback_t0 = largo_mem.beat_t0 or largo_mem.song_since or t
	local t0 = fallback_t0
	if server_pt > 0 and math.abs(server_pt - (largo_mem.last_prev_tick or 0)) > 0.25 then
		local cur_t0 = largo_mem.beat_t0 or fallback_t0
		local k = math.max(0, math.floor((server_pt - cur_t0) / beat + 0.5))
		t0 = server_pt - k * beat
		largo_mem.last_prev_tick = server_pt
		largo_mem.using_pt = true
	end
	local off = largo_mem.phase_off or 0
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
	if ctx.probe_room then
		ctx.travel = #fight.enemies(hero, Entity.GetAbsOrigin(hero), 1200) == 0
		largo_mem.in_fight_until = not ctx.travel and t + 0.15 or nil
	end
	if not ctx.travel and (ctx.healing_only or ctx.exit_rush) and support(hero, elixir, t, true).hurt == 0 then return false end
	if t > beat_t + math.min(0.20, beat * 0.23) + 0.0005 then
		largo_log("t=%.2f beat=%d SKIP late=%.0fms", t, beat_idx, (t - beat_t) * 1000)
		largo_mem.last_beat_idx = beat_idx
		return false
	end

	local team = support(hero, elixir, t, true)
	local min_hp = math.min(ctx.hp or 1, team.min)
	local hx, hy = origin(hero)
	local running = NPC.IsRunning(hero) and team.moving
	local escaping = running and (ctx.travel or ctx.dodge_only or ctx.kiting or largo_mem.last_kiting or largo_mem.last_close_press)
	local speed = escaping and not largo_has_buff(hero, {"hotfeet", "hustle", "speed_song", "double_time"})
		and (not largo_mem.speed_at or t < largo_mem.speed_at or t - largo_mem.speed_at >= 2.4 * beat)
	local heal = team.urgent or min_hp < 0.76
	local scepter = (NPC.HasScepter and NPC.HasScepter(hero)) or NPC.HasModifier(hero, "modifier_item_ultimate_scepter_consumed")
		or NPC.HasModifier(hero, "modifier_item_ultimate_scepter")
	local pref
	if ctx.travel then
		local wounded = elixir and (heal or min_hp < 0.95)
		if wounded then
			pref = speed and {elixir, hustle} or {elixir}
		elseif speed and hustle then
			pref = {hustle}
		else
			largo_mem.last_beat_idx = beat_idx
			return false
		end
	elseif ctx.healing_only or ctx.exit_rush then
		if not heal or not elixir then return false end
		pref = {elixir}
	elseif heal then
		pref = speed and {elixir, hustle, blitz} or {elixir, blitz, hustle}
	elseif scepter then
		if min_hp < 0.98 then pref = {blitz, elixir, hustle}
		elseif speed then pref = {hustle, blitz}
		else pref = {blitz, hustle} end
	elseif speed then
		pref = {hustle, blitz}
	else
		pref = {blitz}
	end
	local enabled = ctx.enabled or ctx.allow_spell
	local function usable(ab)
		if enabled and not enabled(ab) then return false end
		if not largo_note_ready(hero, ab) then return false end
		if not ctx.dodge_only then return true end
		return has(Ability.GetBehavior(ab, false) or 0, B_NO_TARGET) and (Ability.GetCastPoint(ab, false) or 0) <= 0.03
	end
	local function play(ab, queue)
		local flags = Ability.GetBehavior(ab, false) or Ability.GetBehavior(ab, true) or 0
		local ok
		if has(flags, B_NO_TARGET) then
			ok = Ability.CastNoTarget(ab, queue, false, true, ctx.tag)
		elseif has(flags, B_POINT) then
			ok = Ability.CastPosition(ab, Vector(hx, hy, Entity.GetAbsOrigin(hero).z), queue, false, true, ctx.tag)
		elseif has(flags, B_UNIT) then
			ok = Ability.CastTarget(ab, hero, queue, false, true, ctx.tag)
		else
			ok = Ability.CastNoTarget(ab, queue, false, true, ctx.tag)
		end
		if ok == false then return false end
		mark(ab)
		if ab == hustle then largo_mem.speed_at = t end
		return true
	end
	local stacks, die, app = largo_groovin_state(hero)
	largo_mem.last_hit_fx_t = nil
	local note, second
	local budget = NPC.GetMana(hero) or 0
	local reserve = elixir and (Ability.GetManaCost(elixir) or 0) or 0
	for i = 1, 3 do
		local ab = pref[i]
		local keep = ab ~= elixir and (team.hurt > 0 or #team.allies > 0) and reserve or 0
		if ab and note and (ab ~= elixir or not heal) then keep = reserve end
		if ab and ab ~= note and (Ability.GetManaCost(ab) or 0) + keep <= budget and usable(ab) and play(ab, note ~= nil) then
			if note then second = ab; break end
			note = ab
			budget = budget - (Ability.GetManaCost(ab) or 0)
			if not scepter then break end
		end
	end
	if not note then return false end
	local first = team.first
	local a = team.target
	local function kind(ab)
		if ab then return ab == elixir and "heal" or ab == hustle and "speed" or "damage" end
	end
	local name = Ability.GetName(note) or "?"
	if second then name = name .. "+" .. (Ability.GetName(second) or "?") end
	largo_mem.pending_note = {hero = hero, idx = beat_idx, at = t, late = t - beat_t, check = t + math.min(0.35, beat * 0.42),
		expire = t + math.min(0.65, beat * 0.82), name = name, stacks = stacks, die = die, app = app,
		travel = ctx.travel == true, scepter = scepter == true, first = kind(note), second = kind(second),
		heal = elixir ~= nil and (note == elixir or second == elixir), speed = hustle ~= nil and (note == hustle or second == hustle),
		damage = blitz ~= nil and (note == blitz or second == blitz),
		first_name = first and NPC.GetUnitName(first.unit), first_delay = first and math.floor(1000 * (t - first.since) + 0.5),
		target = a.npc, unit = NPC.GetUnitName(a.npc) or "?", hp = a.hp, distance = a.d, wait = a.wait, ally = team.near, hurt = team.hurt}
	largo_mem.order_hero = hero
	local delay = (Ability.GetCastPoint(note, false) or 0) + (second and Ability.GetCastPoint(second, false) or 0)
	largo_mem.hold_until = t + math.max(second and 0.16 or 0.10, math.min(0.3, delay + 0.04))
	largo_mem.last_beat_idx = beat_idx
	largo_mem.last_strum_at = t
	return true
end

local function song_state(hero, ult, blitz, hustle, elixir, t, active)
	local m = largo_mem
	if active then m.prep, m.last_exit, m.setup, m.basic = nil, nil, nil, nil end
	if active == m.on then return end
	if not active then m.last_exit = t end
	m.on, m.last_beat_idx, m.last_prev_tick, m.injured_at = active, 0, 0, nil
	m.using_pt, m.miss_streak = false, 0
	if m.pending_toggle and m.pending_toggle.hero == hero and m.pending_toggle.want == active then
		if active then m.confirmed_mode = m.pending_toggle.mode end
		m.pending_toggle = nil
	end
	m.song_since, m.beat_t0 = nil, nil
	if active then
		local rmod = largo_rhapsody_mod(hero, t)
		m.retry_until, m.failures = nil, 0
		m.song_since, m.beat_t0 = t, (rmod and Modifier.GetCreationTime(rmod)) or t
		m.speed_at, m.last_hit_fx_t = nil, nil
		largo_dump_song_diag(hero, ult, blitz, hustle, elixir, t, rmod)
	end
end
