function fight.largo_metronome(hero, ctx, reach, mana)
	if ctx.last_hit or ctx.exit_rush or ctx.mana < mana or not fight.has_relic(hero, "stomping_metronome") then return false end
	local hx, hy = origin(hero)
	for _, u in ipairs(ctx.units) do
		if u.visible ~= false and not u.immune and not u.decoy and not u.attack_only and (u.hp or 1) > 0
			and dist(hx, hy, u.x + (u.vx or 0) * 0.3, u.y + (u.vy or 0) * 0.3) <= reach then return true end
	end
	return false
end
function fight.largo_flippers(hero, ctx)
	return ctx.mana >= 0.45 and fight.has_relic(hero, "frogling_flippers")
		and Hero ~= nil and Hero.GetStrengthTotal ~= nil and (Hero.GetStrengthTotal(hero) or 0) >= 80
end
function fight.largo_step(hero, ctx)
	local ult, blitz, hustle, elixir, frog, lick, croak = largo_kit(hero)
	if not ult and not frog and not lick and not croak then return nil end
	local t = GameRules.GetGameTime()
	if (largo_mem.last_seen or 0) > t + 30 then fight.largo_results(true) end
	largo_mem.last_seen = t
	largo_mem.rest = nil
	ctx.enabled = ctx.enabled or ctx.allow_spell
	if ctx.physical_only == nil then
		local spell_units = 0
		for _, u in ipairs(ctx.units) do
			if u.visible ~= false and not u.decoy and not u.attack_only and (u.hp or 1) > 0 then spell_units = spell_units + 1 end
		end
		for _, u in ipairs(ctx.units) do
			if (u.prio_destroy or u.attack_only) and ((ctx.focus and u.npc == ctx.focus.npc) or spell_units == 0) then ctx.physical_only = true; break end
		end
	end
	if ctx.wheels == nil then
		local sh = __require("assets.dc_shared")
		ctx.wheels = (sh and t < (sh.cog_until or 0)) or nil
	end

	local in_song = largo_is_singing(hero, ult, blitz, hustle, elixir, t)
	if largo_mem.pending_toggle and (largo_mem.pending_toggle.hero ~= hero or t - largo_mem.pending_toggle.at > 1.5) then
		largo_mem.pending_toggle = nil
	end
	if largo_mem.pending_toggle and (t - largo_mem.pending_toggle.at) >= 0.45 then
		if in_song ~= largo_mem.pending_toggle.want and largo_mem.pending_toggle.clean then
			if largo_mem.pending_toggle.want then
				largo_mem.failures = (largo_mem.failures or 0) + 1
				largo_mem.retry_until = largo_mem.failures == 1 and t + 0.9 or nil
			end
			if not largo_mem.pending_toggle.want or not largo_mem.confirmed_mode or (largo_mem.failures or 0) >= 2 then
				largo_mem.ult_mode = (largo_mem.pending_toggle.mode == "toggle") and "cast" or "toggle"
			else
				largo_mem.ult_mode = largo_mem.confirmed_mode
			end
			local ok_ts, tv = pcall(Ability.GetToggleState, ult)
			largo_log("t=%.2f нет подтверждения R, режим %s (ab=%s fl=%s ts=%s want=%s in=%s)",
				t, largo_mem.ult_mode, tostring(largo_mem.pending_toggle.name),
				tostring(largo_mem.pending_toggle.uflags), tostring(ok_ts and tv or "?"),
				tostring(largo_mem.pending_toggle.want), tostring(in_song))
		end
		largo_mem.pending_toggle = nil
	end
	local server_singing = performing(ult, blitz, hustle, elixir)
	song_state(hero, ult, blitz, hustle, elixir, t, server_singing)

	local bossish, heavy = false, 0
	local hx, hy = origin(hero)
	local close_p = false
	for _, u in ipairs(ctx.units) do
		local d = dist(hx, hy, u.x, u.y)
		if d <= fight.engage_radius.largo then
			if u.big or u.hero then bossish = true
			elseif (u.hits_to_kill or 99) > 1.4 then heavy = heavy + 1 end
		end
		if d <= 360 then close_p = true end
	end
	largo_mem.last_kiting = ctx.kiting == true
	largo_mem.last_close_press = close_p
	ctx.travel = #ctx.units == 0 and not ctx.physical_only
	largo_mem.in_fight_until = not ctx.travel and t + 0.15 or nil
	local team = support(hero, elixir, t)
	local ahp = team.near
	local hurt_team = team.hurt > 0 or ctx.hp < 0.76
	local urgent_heal = team.urgent or ctx.hp < 0.55 or team.hurt >= 2 or ahp < 0.76 or (ctx.wheels and ctx.hp < 0.76)
	local has_songs = (blitz or hustle or elixir) ~= nil
	local silenced = NPC.HasState(hero, SILENCED)
	local cr_bonus = NPC.GetCastRangeBonus(hero) or 0
	local TEAM_FRIEND = Enum.TargetTeam.DOTA_UNIT_TARGET_TEAM_FRIENDLY

	local function spell_range(ab, fallback)
		local r = (Ability.GetCastRange(ab) or 0)
		if r <= 0 then return fallback or 900 end
		return r + cr_bonus
	end

	local function best_enemy_for(ab, fallback_r)
		local rng = spell_range(ab, fallback_r)
		local best_u, best_w = nil, -1
		for _, u in ipairs(ctx.units) do
			if not u.immune and not u.decoy and not u.attack_only and u.visible ~= false then
				local d = dist(hx, hy, u.x, u.y)
				if d <= rng + (u.hull or 24) + 25 then
					local w = (u.weight or 1) + (u.hero and 20 or u.big and 10 or 0) - d * 0.001
					if ctx.focus and u.npc == ctx.focus.npc then w = w + 1.5 end
					if w > best_w then best_u, best_w = u, w end
				end
			end
		end
		return best_u
	end

	local function has_croak_buff(unit)
		for _, m in ipairs(NPC.GetModifiers(unit) or {}) do
			local mn = (Modifier.GetName(m) or ""):lower()
			if mn:find("croak_of_genius", 1, true) and not mn:find("affix", 1, true)
				and not mn:find("passive", 1, true) and not mn:find("intrinsic", 1, true)
				and not mn:find("cooldown", 1, true) and not mn:find("talent", 1, true) then return true end
		end
		return false
	end

	if not in_song then
		local heal_cost = elixir and (Ability.GetManaCost(elixir) or 0) or 0
		local attack_cost = blitz and (Ability.GetManaCost(blitz) or 0) or 0
		local basic = largo_mem.basic
		local after = basic and basic.hero == hero and t >= basic.at and t - basic.at <= 2.2
		local top_up = ctx.travel and elixir and team.min < 0.95 and (not ctx.enabled or ctx.enabled(elixir))
		local travel = ctx.travel and (top_up or (hustle and (NPC.IsRunning(hero) or after)
			and (not ctx.enabled or ctx.enabled(hustle))))
		local speed_cost = hustle and (Ability.GetManaCost(hustle) or 0) or 0
		local needed = (hurt_team or top_up) and heal_cost or (travel and speed_cost + heal_cost or attack_cost + (#team.allies > 0 and heal_cost or 0))
		local recent_exit = largo_mem.last_exit and t >= largo_mem.last_exit and t - largo_mem.last_exit < 1.8
		local retry = urgent_heal and (t < (largo_mem.retry_until or 0) or (recent_exit and not largo_mem.pending_toggle))
		local quick_return = (after or travel) and recent_exit and not largo_mem.pending_toggle and (largo_mem.failures or 0) == 0
		local sing_ready = not silenced and (not ctx.enabled or (ult and ctx.enabled(ult))) and (not ctx.physical_only or urgent_heal) and has_songs and ult and Ability.GetLevel(ult) > 0
			and ready(hero, ult) and fight.cast_window(ult, ctx)
			and (ctx.mana >= 0.15 or (urgent_heal and elixir ~= nil))
			and NPC.GetMana(hero) >= needed + (Ability.GetManaCost(ult) or 0)

		local elapsed = t - (largo_mem.last_toggle or 0)
		local retry_travel = travel and t < (largo_mem.retry_until or 0) and not largo_mem.pending_toggle
		local can_sing = sing_ready and elapsed >= ((retry or quick_return) and 0.55 or (retry_travel and 0.90 or 1.8))
		if after and t < basic.resume and not (ctx.dodge_only or ctx.dodge_pending) then
			return "basic", basic.resume - t
		end
		local brief_retry = retry and elapsed >= 0 and elapsed < 0.55
		local almost_ready = urgent_heal and not can_sing and team.first and t - team.first.since < 0.42
			and ult and (Ability.GetCooldown(ult) or 0) <= 0.42 and (retry or elapsed >= 1.38)
		if (brief_retry or almost_ready) and elixir and ult and not silenced
			and not (ctx.dodge_only or ctx.dodge_pending or ctx.breakout or ctx.trapped)
			and (not ctx.enabled or ctx.enabled(ult)) and Ability.GetLevel(ult) > 0
			and NPC.GetMana(hero) >= heal_cost + (Ability.GetManaCost(ult) or 0) then
			return "song"
		end
		local pack = (ctx.near_count or #ctx.units) >= 2
		local metronome = not (pack or bossish or hurt_team) and fight.largo_metronome(hero, ctx, 400, 0.35)
		local resume = after and #ctx.units > 0 and not (ctx.physical_only or ctx.last_hit or ctx.exit_rush or ctx.dodge_only)
			and (bossish or #ctx.units >= 2 or heavy > 0 or (basic.hits or 0) >= 2)
		local want_song = urgent_heal or (not ctx.dodge_only and (travel or (not ctx.exit_rush and (bossish or hurt_team or pack or metronome or resume))))
		local rescue = can_sing and urgent_heal and elixir ~= nil
		local pressure = ctx.trapped or ctx.breakout or (close_p and (ctx.kiting or ctx.hp < 0.6))
		local prep = largo_mem.prep
		local recent = largo_mem.setup
		if recent and (recent.hero ~= hero or recent.ult ~= ult or t < recent.at or t - recent.at > 2.2) then
			recent, largo_mem.setup = nil, nil
		end
		local done = resume and (basic.ab == frog or basic.ab == lick)
		if done and not can_sing and ult and Ability.GetLevel(ult) > 0 and t - basic.at < 0.70
			and (quick_return or elapsed >= 1.38) and (Ability.GetCooldown(ult) or 0) <= 0.35
			and not (ctx.trapped or ctx.breakout or ctx.dodge_pending or silenced)
			and (not ctx.enabled or ctx.enabled(ult)) and ctx.mana >= 0.15
			and NPC.GetMana(hero) >= needed + (Ability.GetManaCost(ult) or 0) then return "song" end
		local planned = can_sing and want_song and not (done or rescue or ctx.wheels or ctx.dodge_only or ctx.dodge_pending
			or ctx.exit_rush or ctx.physical_only or ctx.last_hit or ctx.breakout or ctx.trapped) and #ctx.units > 0
		if not planned then
			largo_mem.prep = nil
			prep = nil
		elseif not prep or prep.hero ~= hero or prep.ult ~= ult or t < prep.at or t - prep.at > 2.2 then
			prep = {hero = hero, ult = ult, at = t, croak = after and basic.ab == croak or false}
			largo_mem.prep = prep
		elseif t < (prep.resume or 0) then
			return "basic", prep.resume - t
		end
		if not (done and can_sing) and not (ctx.dodge_only or ctx.wheels or ctx.exit_rush or ctx.physical_only or ctx.last_hit or silenced or rescue
			or (ctx.dodge_pending and can_sing and want_song)) and #ctx.units > 0 then
			local mana = NPC.GetMana(hero)
			local reserve = (can_sing or recent_exit) and want_song and (needed + (Ability.GetManaCost(ult) or 0)) or 0
			if urgent_heal and elixir and ult and Ability.GetLevel(ult) > 0 and (not ctx.enabled or ctx.enabled(ult)) then
				reserve = math.max(reserve, heal_cost + (Ability.GetManaCost(ult) or 0))
			end
			if prep then
				reserve = math.max(reserve, 0.15 * NPC.GetMaxMana(hero))
			end
			local function available(ab)
				if after and basic.ab == ab and t - basic.at < 1.20 and not pressure and ult and Ability.GetLevel(ult) > 0 then return false end
				return ab and ready(hero, ab) and fight.cast_window(ab, ctx)
					and (not ctx.enabled or ctx.enabled(ab))
					and mana >= (Ability.GetManaCost(ab) or 0) + reserve
			end
			local function cast(ab, target, x, y, hits)
				local flags = Ability.GetBehavior(ab, false) or Ability.GetBehavior(ab, true) or 0
				local cp = Ability.GetCastPoint(ab, false) or Ability.GetCastPoint(ab, true) or 0.25
				if has(flags, B_NO_TARGET) then
					if Ability.CastNoTarget(ab, false, ctx.push == true, true, ctx.tag) == false then return end
					mark(ab)
				elseif has(flags, B_POINT) and x then
					if not fight.i3_cast_point(ab, x, y, ctx) then return end
				elseif has(flags, B_UNIT) and target then
					if not fight.cast_route_ok(ctx.tag, ab, Entity.GetAbsOrigin(target)) then return end
					if fight.target_order(ctx, ab, target) == false then return end
					mark(ab)
				else return end
				largo_mem.basic = {hero = hero, at = t, ab = ab, hits = hits, resume = t + math.max(0.14, cp + 0.07)}
				if prep then
					largo_mem.setup = prep
					prep.resume = largo_mem.basic.resume
					if ab == croak then prep.croak = true end
					if ab == frog then prep.frog = true end
				end
				largo_log("t=%.2f basic=%s hp=%.2f predicted=%d pressure=%s setup=%s target=%s",
					t, Ability.GetName(ab), ctx.hp, hits or 1, tostring(pressure == true), tostring(prep ~= nil),
					target == hero and "self" or (x and "point" or (target and "unit" or "none")))
				return cp
			end
			if prep and not prep.croak and not prep.frog and available(croak) and not has_croak_buff(hero) then
				local flags = Ability.GetBehavior(croak, false) or 0
				local targets = Ability.GetTargetTeam(croak, false) or 0
				if has(flags, B_NO_TARGET) or not has(targets, TEAM_ENEMY_BIT) or has(targets, TEAM_FRIEND) then
					local held = cast(croak, hero, hx, hy)
					if held then return "basic", held end
				end
			end
			local frog_ready = not (prep and prep.frog) and available(frog)
			if frog_ready then
				local flags = Ability.GetBehavior(frog, false) or Ability.GetBehavior(frog, true) or 0
				local cp = Ability.GetCastPoint(frog, false) or 0.25
				local radius = special(frog, RADIUS_KEYS) or 0
				if radius <= 0 then radius = 260 end
				local range = spell_range(frog, 950)
				local delay = cp + 0.18
				local valid = {}
				for _, u in ipairs(ctx.units) do
					if not u.immune and not u.decoy and not u.attack_only and u.visible ~= false
						and (not pressure or dist(hx, hy, u.x, u.y) <= math.max(440, radius + 190)) then
						valid[#valid + 1] = u
					end
				end
				local x, y, hits, target
				if has(flags, B_POINT) then
					local score
					x, y, score, hits = fight.best_circle(hx, hy, valid, radius, range, delay, nil, true)
				elseif has(flags, B_NO_TARGET) then
					hits = 0
					for _, u in ipairs(valid) do
						if dist(hx, hy, u.x + (u.vx or 0) * delay, u.y + (u.vy or 0) * delay) <= radius + (u.hull or 24) * 0.5 then hits = hits + 1 end
					end
				else
					local u = best_enemy_for(frog, 950)
					if u and (not pressure or dist(hx, hy, u.x, u.y) <= 440) then target, hits = u.npc, 1 end
				end
				local usual = prep or hits and hits >= 2 or pressure or bossish or (not want_song and heavy > 0 and ctx.mana >= 0.35)
				local flippers = not usual and hits == 1 and not want_song and fight.largo_flippers(hero, ctx)
				if hits and hits > 0 and (usual or flippers) then
					local held = cast(frog, target, x, y, hits)
					if held and flippers then largo_log("t=%.2f flippers frog on one target", t) end
					if held then return "basic", held end
				end
			end
			if not (pressure or ctx.breakout or ctx.kiting or ctx.hp < 0.48 or (want_song and can_sing)) then
				local swan = (ctx.near_count or #ctx.units) >= 3 and fight.has_relic(hero, "swan_song_score")
				if available(croak) and (bossish or heavy > 0 or swan) then
					local flags = Ability.GetBehavior(croak, false) or 0
					local targets = Ability.GetTargetTeam(croak, false) or 0
					local ally_cast = has(flags, B_UNIT) and (not has(targets, TEAM_ENEMY_BIT) or has(targets, TEAM_FRIEND))
					local target, x, y
					if ally_cast then
						local best = math.huge
						for _, a in ipairs(team.allies) do
							if a.d <= spell_range(croak, 800) and not has_croak_buff(a.npc) then
								local near = fight.nearest(a.x, a.y, ctx.units)
								local gap = near and dist(a.x, a.y, near.x, near.y) or math.huge
								local rank = gap
								if swan and gap <= 650 then
									local crowd = 0
									for _, u in ipairs(ctx.units) do
										if dist(a.x, a.y, u.x, u.y) <= 350 then crowd = crowd + 1 end
									end
									rank = gap - 110 * math.min(5, crowd)
								end
								if gap <= 650 and rank < best then target, best = a.npc, rank end
							end
						end
						if not target and not has_croak_buff(hero) then target = hero end
					else
						local u = best_enemy_for(croak, 900)
						if u then target, x, y = u.npc, u.x, u.y end
					end
					if target then
						local held = cast(croak, target, x, y)
						if held then return "basic", held end
					end
				end
				if available(lick) then
					local u = best_enemy_for(lick, 750)
					local range = spell_range(lick, 750)
					if NPC.HasModifier(hero, "modifier_item_dark_carnival_relic_bottomless_gullet") then
						local low = 520
						for _, v in ipairs(ctx.units) do
							if not v.immune and v.visible ~= false and dist(hx, hy, v.x, v.y) <= range and (v.hp or 9999) <= low then
								low, u = v.hp, v
							end
						end
					end
					if u then
						local held = cast(lick, u.npc, u.x, u.y)
						if held then return "basic", held end
					elseif not hurt_team and not bossish and not close_p and Runes and Runes.GetAll
						and has(Ability.GetBehavior(lick, false) or 0, B_UNIT) then
						local ok, runes = pcall(Runes.GetAll)
						if ok and type(runes) == "table" then
							for _, r in pairs(runes) do
								if Entity.IsEntity(r) and not Entity.IsDormant(r) then
									local p = Entity.GetAbsOrigin(r)
									if p and dist(hx, hy, p.x, p.y) <= range then
										local success, held = pcall(cast, lick, r)
										if success and held then return "basic", held end
									end
								end
							end
						end
					end
				end
			end
		end
		if want_song and can_sing then
			if not largo_switch_ult(hero, ult, ctx.tag, true, t) then return nil end
			largo_mem.prep, largo_mem.setup = nil, nil
			if metronome then largo_log("t=%.2f metronome song on one target", t) end
			largo_log("t=%.2f запрос на вход в ноты (boss=%s hp=%.2f ahp=%.2f) E=%s W=%s rescue=%s travel=%s after_ms=%d", t, tostring(bossish), ctx.hp, ahp,
				tostring(recent and recent.croak or false), tostring(recent and recent.frog or false), tostring(rescue == true),
				tostring(ctx.travel), after and math.floor((t - basic.at) * 1000 + 0.5) or -1)
			return "song"
		end
		return nil
	end

	local can_toggle_off = ult and Ability.GetLevel(ult) > 0 and not silenced
		and (Ability.IsHidden(ult) or (Ability.GetCooldown(ult) or 0) <= 0) and (t - (largo_mem.last_toggle or 0)) >= 1.8
	if not server_singing then
		return "songmode"
	end

	if largo_strum_on_beat(hero, ult, blitz, hustle, elixir, ctx, t) then
		return "song"
	end

	if ctx.travel then return "songmode" end
	local heal_cost = elixir and (Ability.GetManaCost(elixir) or 0) or 0
	local attack_cost = blitz and (Ability.GetManaCost(blitz) or 0) or 0
	local mana_now = NPC.GetMana(hero)
	local dry = mana_now < (hurt_team and heal_cost or attack_cost + (#team.allies > 0 and heal_cost or 0))
	if team.hurt > 0 then largo_mem.injured_at = t end
	local recovering = elixir and heal_cost > 0 and mana_now >= heal_cost and team.near < 0.87
		and largo_mem.injured_at and t >= largo_mem.injured_at and t - largo_mem.injured_at < 1.15
	local function back(ab, range)
		if not ab or Ability.GetLevel(ab) <= 0 or (Ability.GetCooldown(ab) or 99) > 0.12
			or (ctx.enabled and not ctx.enabled(ab)) or not fight.cast_window(ab, ctx)
			or mana_now < (Ability.GetManaCost(ab) or 0) + heal_cost + attack_cost + (Ability.GetManaCost(ult) or 0) then return false end
		if ab == croak then
			return not ctx.kiting and (bossish or heavy > 0) and not has_croak_buff(hero)
		end
		if ab == frog and has(Ability.GetBehavior(ab, false) or 0, B_NO_TARGET) then
			local radius = special(ab, RADIUS_KEYS) or 0
			local delay = (Ability.GetCastPoint(ab, false) or 0.25) + 0.18
			for _, v in ipairs(ctx.units) do
				if not v.immune and not v.decoy and not v.attack_only and v.visible ~= false
					and dist(hx, hy, v.x + (v.vx or 0) * delay, v.y + (v.vy or 0) * delay)
						<= (radius > 0 and radius or 260) + (v.hull or 24) * 0.5 then return true end
			end
			return false
		end
		return best_enemy_for(ab, range) ~= nil
	end
	local since_strum = t - (largo_mem.last_strum_at or 0)
	local clean_exit_win = (since_strum >= 0.08 and since_strum <= 0.45) or since_strum > 2.5
	local cycle_out = can_toggle_off and (not ctx.enabled or ctx.enabled(ult)) and not (ctx.wheels or ctx.dodge_pending or ctx.dodge_only or ctx.exit_rush
		or ctx.trapped or ctx.breakout or ctx.physical_only or ctx.last_hit or hurt_team or team.urgent or silenced)
		and (bossish or heavy > 0 or #ctx.units >= 2) and team.min >= 0.88 and ctx.mana >= 0.22
		and (not ctx.kiting or (bossish and ctx.hp >= 0.9)) and clean_exit_win
		and t - (largo_mem.song_since or t) >= 3.0
		and (back(frog, 950) or back(croak, 800) or (not ctx.kiting and back(lick, 750)))
	local physical = ctx.physical_only == true
	for _, u in ipairs(ctx.units) do
		if (u.prio_destroy or u.attack_only) and (not ctx.focus or ctx.focus.npc == u.npc) then physical = true; break end
	end
	local finish_creep = not ctx.wheels and #ctx.units == 1 and heavy == 0 and not (ctx.units[1].big or ctx.units[1].hero or hurt_team or ctx.kiting) and clean_exit_win
		and t - (largo_mem.song_since or t) >= 2.0 and not fight.largo_metronome(hero, ctx, 550, 0.15)
	local need_attack = not ctx.dodge_only and not urgent_heal and not silenced and (physical or finish_creep)
	if not ctx.dodge_only and can_toggle_off and (((dry or (ctx.mana < 0.08 and not urgent_heal)) and not recovering) or cycle_out or need_attack) then
		if not largo_switch_ult(hero, ult, ctx.tag, false, t) then return "songmode" end
		largo_mem.miss_streak = 0
		largo_log((dry or ctx.mana < 0.08) and "ноты выключены (мало маны)" or (need_attack and "выход из нот для атаки" or "выход из нот под готовый навык"))
		return "song"
	end
	return "songmode"
end

function fight.largo_beat_tick(hero, tag, push, dodging, healing_only, enabled)
	largo_mem.rest = nil
	if not hero or not Entity.IsAlive(hero) then return false end
	local ult, blitz, hustle, elixir = largo_kit(hero)
	if not ult or not (blitz or hustle or elixir) then return false end
	local t = GameRules.GetGameTime()
	if (largo_mem.last_seen or 0) > t + 30 then fight.largo_results(true) end
	largo_mem.last_seen = t
	local in_song = performing(ult, blitz, hustle, elixir)
	song_state(hero, ult, blitz, hustle, elixir, t, in_song)
	if not in_song then return false end

	local ctx = fight.context(hero, {}, nil, tag, push)
	support(hero, elixir, t)
	ctx.probe_room, ctx.enabled = true, enabled
	ctx.healing_only = healing_only
	ctx.dodge_only = dodging == true
	return largo_strum_on_beat(hero, ult, blitz, hustle, elixir, ctx, t)
end

function fight.largo_between_rounds(run)
	return run.in_airlock or run.task == "shop" or run.task == "plate" or run.task == "plate_go"
		or (run.task == "backstage" and (run.detail == "cross" or run.detail == "wait"))
		or (run.task == "wait" and run.detail == "backstage")
end

function fight.largo_rest(hero, tag)
	local m, t = largo_mem, GameRules.GetGameTime()
	if m.rest == hero then return end
	m.prep, m.health, m.in_fight_until, m.setup, m.basic = nil, nil, nil, nil, nil
	m.pending_toggle, m.hold_until, m.order_hero = nil, nil, nil
	local ult, blitz, hustle, elixir = largo_kit(hero)
	if not ult or not performing(ult, blitz, hustle, elixir) then
		m.rest = hero
		song_state(hero, ult, blitz, hustle, elixir, t, false)
		return
	end
	if fight.busy(hero) or NPC.HasState(hero, SILENCED) or NPC.IsStunned(hero) then return end
	m.rest = hero
	largo_switch_ult(hero, ult, tag, false, t)
	m.pending_toggle = nil
	song_state(hero, ult, blitz, hustle, elixir, t, false)
end

function fight.largo_idle(hero, tag, push, rescue, enabled)
	local ult, blitz, hustle, elixir = largo_kit(hero)
	if not ult or NPC.IsStunned(hero) or fight.busy(hero) then return false end
	local t = GameRules.GetGameTime()
	if not largo_is_singing(hero, ult, blitz, hustle, elixir, t) then
		song_state(hero, ult, blitz, hustle, elixir, t, false)
		if not rescue or Ability.GetLevel(ult) <= 0 or (enabled and not enabled(ult)) then return false end
		local team = support(hero, elixir, t)
		local basic = largo_mem.basic
		local recent = basic and basic.hero == hero and t >= basic.at and t - basic.at <= 2.2
		if not (elixir and (team.urgent or team.min < 0.95) or hustle and (NPC.IsRunning(hero) or recent)) then return false end
	end
	if largo_mem.in_fight_until and t <= largo_mem.in_fight_until then
		return false
	end
	if #fight.enemies(hero, Entity.GetAbsOrigin(hero), 1200) > 0 then
		largo_mem.in_fight_until = t + 0.15
		return false
	end
	local ctx = fight.context(hero, {}, nil, tag, push)
	ctx.enabled = enabled
	return fight.largo_step(hero, ctx) == "song"
end
