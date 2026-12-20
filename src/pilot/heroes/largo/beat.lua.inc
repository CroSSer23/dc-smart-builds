function fight.largo_beat_tick(hero, tag, push)
	if not hero or not Entity.IsAlive(hero) then return false end
	local ult, blitz, hustle, elixir, frog, lick, croak = largo_kit(hero)
	if not ult or not (blitz or hustle or elixir) then return false end
	local t = GameRules.GetGameTime()
	if (largo_mem.last_seen or 0) > t + 30 then
		largo_mem.on, largo_mem.song_since, largo_mem.beat_t0, largo_mem.last_beat_idx = false, nil, nil, 0
		largo_mem.last_prev_tick, largo_mem.last_strum_at, largo_mem.check_hit_at, largo_mem.miss_streak, largo_mem.using_pt = 0, 0, 0, 0, false
		largo_mem.phase_off, largo_mem.phase_locked, largo_mem.phase_seq_idx, largo_mem.diag_song = -0.05, false, 1, false
		largo_mem.ult_mode_ok, largo_mem.toggle_fail, largo_mem.last_on_at = false, 0, nil
		largo_mem.next_beat, largo_mem.leave_at, largo_mem.diag, largo_mem.toggled_on_at, largo_mem.last_toggle = 0, nil, false, 0, 0
		largo_mem.ult_mode, largo_mem.pending_toggle = nil, nil
	end
	largo_mem.last_seen = t
	local in_song = largo_song_visible(ult, blitz, hustle, elixir)
	if in_song and not largo_mem.on then
		largo_mem.on = true
		largo_song_begin(hero, t)
	elseif not in_song then
		if largo_mem.on then
			largo_mem.on, largo_mem.song_since, largo_mem.beat_t0, largo_mem.last_beat_idx = false, nil, nil, 0
			largo_mem.last_prev_tick, largo_mem.check_hit_at, largo_mem.miss_streak, largo_mem.using_pt = 0, 0, 0, false
		end
		return false
	end
	local in_fight = largo_mem.in_fight_until and t <= largo_mem.in_fight_until
	local units = {}
	if not in_fight and os.clock() >= (largo_mem.quiet_until or 0) then
		largo_mem.quiet_until = os.clock() + 0.1
		units = fight.enemies(hero, Entity.GetAbsOrigin(hero), 1100)
		if #units > 0 then
			largo_mem.in_fight_until = t + 2.0
			in_fight = true
		end
	end
	local ctx = fight.context(hero, units, nil, tag, push)
	local ahp = largo_mem.heal_need(hero, elixir)
	if not in_fight and ctx.hp >= 0.78 and ahp >= 0.78 then return false end
	return largo_strum_on_beat(hero, ult, blitz, hustle, elixir, ctx, t)
end

function fight.largo_idle(hero, tag, push)
	local ult, blitz, hustle, elixir, frog, lick, croak = largo_kit(hero)
	if not ult then return false end
	local t = GameRules.GetGameTime()
	if not largo_is_singing(hero, ult, blitz, hustle, elixir, t, frog, lick, croak) then
		largo_mem.on = false
		return false
	end
	if largo_mem.in_fight_until and t <= largo_mem.in_fight_until then
		return false
	end
	if #fight.enemies(hero, Entity.GetAbsOrigin(hero), 1200) > 0 then
		largo_mem.in_fight_until = t + 2.0
		return false
	end
	local ctx = fight.context(hero, {}, nil, tag, push)
	return fight.largo_step(hero, ctx) == "song"
end

