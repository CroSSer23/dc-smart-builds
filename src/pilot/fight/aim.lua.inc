local function lead(u, fx, fy, delay, speed)
	local t = delay
	if speed and speed > 0 then t = t + dist(fx, fy, u.x, u.y) / speed end
	t = math.min(t, 1.2)
	return u.x + u.vx * t, u.y + u.vy * t
end

local function circle_score(units, cx, cy, radius, delay, magic)
	local score, hits = 0, 0
	local t_lead = delay and (delay > 1.2 and 1.2 or delay) or 0
	for i = 1, #units do
		local u = units[i]
		if u.visible ~= false and not u.decoy and not u.attack_only and not (magic and u.immune) then
			local px = u.x + u.vx * t_lead
			local py = u.y + u.vy * t_lead
			local dx, dy = px - cx, py - cy
			local lim = radius + u.hull * 0.5
			if dx * dx + dy * dy <= lim * lim then
				score, hits = score + u.weight, hits + 1
			end
		end
	end
	return score, hits
end

function fight.best_circle(hx, hy, units, radius, range, delay, focus, most_hits, lead_cap, allowed)
	local n_all = #units
	if n_all == 0 then return nil, nil, -1, 0 end
	focus = (focus and focus.visible ~= false and not focus.decoy and not focus.attack_only) and focus or nil
	local t_lead = math.min(delay or 0, lead_cap or 1.2)
	local reach_lim = range + radius + 64
	local reach_lim2 = reach_lim * reach_lim
	local pxs, pys, ws, lim2s = {}, {}, {}, {}
	local m = 0
	for i = 1, n_all do
		local u = units[i]
		local px = u.x + u.vx * t_lead
		local py = u.y + u.vy * t_lead
		local dx, dy = px - hx, py - hy
		if u.visible ~= false and not u.decoy and not u.attack_only and dx * dx + dy * dy <= reach_lim2 then
			m = m + 1
			pxs[m], pys[m], ws[m] = px, py, u.weight
			local lim = radius + u.hull * 0.5
			lim2s[m] = lim * lim
		end
	end
	if m == 0 then return nil, nil, -1, 0 end

	local cxs, cys = {}, {}
	local nc = 0
	local step = math.max(36, math.floor(radius * 0.22))
	local seen_c = {}
	local function add_cand(x, y)
		local k = math.floor(x / step) * 65536 + math.floor(y / step)
		if seen_c[k] then return end
		seen_c[k] = true
		nc = nc + 1
		cxs[nc], cys[nc] = x, y
	end

	if most_hits then add_cand(hx, hy) end
	local r2_pair = (radius * 2) * (radius * 2)
	if m <= 18 then
		for i = 1, m do
			local ax, ay = pxs[i], pys[i]
			add_cand(ax, ay)
			local sx, sy, cnt = 0, 0, 0
			for j = 1, m do
				local bx, by = pxs[j], pys[j]
				local dx, dy = ax - bx, ay - by
				if dx * dx + dy * dy <= r2_pair then
					sx, sy, cnt = sx + bx, sy + by, cnt + 1
					if j > i then add_cand((ax + bx) * 0.5, (ay + by) * 0.5) end
				end
			end
			if cnt > 1 then add_cand(sx / cnt, sy / cnt) end
		end
	else
		local cell = math.max(96, math.floor(radius * 0.55))
		local bmap = {}
		local bxs, bys, bws = {}, {}, {}
		local nb = 0
		for i = 1, m do
			local ax, ay, aw = pxs[i], pys[i], ws[i]
			local bk = math.floor(ax / cell) * 65536 + math.floor(ay / cell)
			local bi = bmap[bk]
			if not bi then
				nb = nb + 1
				bmap[bk] = nb
				bxs[nb], bys[nb], bws[nb] = ax * aw, ay * aw, aw
			else
				bxs[bi], bys[bi], bws[bi] = bxs[bi] + ax * aw, bys[bi] + ay * aw, bws[bi] + aw
			end
			if aw >= 2.5 then add_cand(ax, ay) end
		end
		for i = 1, nb do
			local inv = 1 / bws[i]
			bxs[i], bys[i] = bxs[i] * inv, bys[i] * inv
		end
		for i = 1, nb do
			local ax, ay = bxs[i], bys[i]
			add_cand(ax, ay)
			local sx, sy, sw = 0, 0, 0
			for j = 1, nb do
				local bx, by = bxs[j], bys[j]
				local dx, dy = ax - bx, ay - by
				if dx * dx + dy * dy <= r2_pair then
					local bw = bws[j]
					sx, sy, sw = sx + bx * bw, sy + by * bw, sw + bw
					if j > i then add_cand((ax + bx) * 0.5, (ay + by) * 0.5) end
				end
			end
			if sw > bws[i] then add_cand(sx / sw, sy / sw) end
		end
		if focus then add_cand(focus.x + focus.vx * t_lead, focus.y + focus.vy * t_lead) end
	end

	local best, bx, by, bhits = -1, nil, nil, 0
	local range2 = range * range
	local fr2 = radius * radius
	local fmul = focus and (focus.hero and 0.55 or (focus.big and 0.78 or 0.94)) or 1
	local fx, fy = focus and (focus.x + (focus.vx or 0) * t_lead) or 0, focus and (focus.y + (focus.vy or 0) * t_lead) or 0
	for k = 1, nc do
		local cx, cy = cxs[k], cys[k]
		local hdx, hdy = cx - hx, cy - hy
		local d2 = hdx * hdx + hdy * hdy
		local d = math.sqrt(d2)
		if d2 > range2 and d > 0 then
			local inv = range / d
			cx, cy = hx + hdx * inv, hy + hdy * inv
		end
		local score, hits = 0, 0
		for i = 1, m do
			local dx, dy = pxs[i] - cx, pys[i] - cy
			if dx * dx + dy * dy <= lim2s[i] then
				score, hits = score + ws[i], hits + 1
			end
		end
		if focus then
			local fdx, fdy = fx - cx, fy - cy
			if fdx * fdx + fdy * fdy > fr2 then
				score = score * fmul
			end
		end
		score = score - d * 0.0001
		if ((most_hits and hits > bhits) or ((not most_hits or hits == bhits) and score > best)) and (not allowed or allowed(cx, cy, hits)) then best, bx, by, bhits = score, cx, cy, hits end
	end
	if bhits == 0 then return nil, nil, -1, 0 end
	return bx, by, best, bhits
end

function fight.best_line(hx, hy, units, width, length, speed, delay, focus, stop_at_contact, first_only)
	local n_all = #units
	if n_all == 0 then return nil, nil, -1, 0 end
	focus = (focus and focus.visible ~= false and not focus.decoy and not focus.attack_only) and focus or nil
	local half_w = width * 0.5
	local max_u_r = length + half_w + 120
	local max_u_r2 = max_u_r * max_u_r
	local has_spd = speed and speed > 0
	local base_d = delay or 0
	local pxs, pys, ws, hws, is_f = {}, {}, {}, {}, {}
	local m = 0
	for i = 1, n_all do
		local u = units[i]
		local ux, uy = u.x - hx, u.y - hy
		local d2 = ux * ux + uy * uy
		if d2 <= max_u_r2 and u.visible ~= false and not u.decoy and not u.attack_only then
			local t = base_d
			local vx, vy = u.vx or 0, u.vy or 0
			if has_spd then
				local t0 = math.min(1.2, base_d + math.sqrt(d2) / speed)
				t = base_d + math.sqrt((ux + vx * t0) ^ 2 + (uy + vy * t0) ^ 2) / speed
			end
			local v2 = vx * vx + vy * vy
			local cross = ux * vy - uy * vx
			if has_spd and speed >= 600 and v2 > 100 and v2 < speed * speed * 0.65
				and cross * cross > d2 * v2 * 0.60 and base_d <= 0.65 then
				local px, py = ux + vx * base_d, uy + vy * base_d
				local dot = px * vx + py * vy
				local scale = speed * speed - v2
				local flight = (dot + math.sqrt(dot * dot + scale * (px * px + py * py))) / scale
				t = math.min(2.2, base_d + flight)
			elseif t > 1.2 then
				t = 1.2
			end
			if stop_at_contact and d2 > 1 then
				local closing = -(ux * (u.vx or 0) + uy * (u.vy or 0))
				if closing > 0 then
					local d = math.sqrt(d2)
					t = math.min(t, math.max(0, d - 110) * d / closing)
				end
			end
			m = m + 1
			pxs[m] = u.x + u.vx * t
			pys[m] = u.y + u.vy * t
			ws[m] = u.weight
			hws[m] = half_w + u.hull * 0.5
			is_f[m] = (focus ~= nil and u.npc == focus.npc)
		end
	end
	if m == 0 then return nil, nil, -1, 0 end

	local best, tx, ty, bhits, rank = -1, nil, nil, 0, -1
	local aim_max = length + 100
	local fmul = focus and (focus.hero and 0.78 or (focus.big and 0.88 or 0.95)) or 1
	local important = focus ~= nil and (focus.hero or focus.big)
	local seen_bin = {}
	local function consider(dx, dy, ax, ay)
		local score, hits, hit_focus = 0, 0, false
		local coverage, aligned, nearest = 0, false, math.huge
		for j = 1, m do
			local rx, ry = pxs[j] - hx, pys[j] - hy
			local along = rx * dx + ry * dy
			if along >= 0 and along <= length then
				local side = rx * dy - ry * dx
				if side < 0 then side = -side end
				if side <= hws[j] then
					if first_only then
						coverage = coverage + ws[j]
						aligned = aligned or is_f[j]
						local entry = along - math.sqrt(math.max(0, hws[j] * hws[j] - side * side))
						if entry < nearest then
							nearest, score, hits, hit_focus = entry, ws[j], 1, is_f[j]
						end
					else
						score, hits = score + ws[j], hits + 1
						if is_f[j] then hit_focus = true end
					end
				end
			end
		end
		if focus and not hit_focus then
			score = score * fmul
		end
		local quality = score
		if first_only then
			quality = coverage * (aligned and 1 or fmul)
			if important and hit_focus then
				quality = quality + math.min(2, score)
			elseif important and aligned and score < 2 then
				quality = score
			end
		end
		if hits > 0 and quality > rank then
			local reach = math.min(length, math.sqrt((ax - hx) ^ 2 + (ay - hy) ^ 2))
			rank, best, tx, ty, bhits = quality, score, hx + dx * reach, hy + dy * reach, hits
		end
		return hit_focus
	end
	for i = 1, m do
		local ax, ay = pxs[i], pys[i]
		local rdx, rdy = ax - hx, ay - hy
		local d = math.sqrt(rdx * rdx + rdy * rdy)
		if d > 1 and d <= aim_max then
			local bin = math.floor(math.atan(rdy, rdx) * 16)
			if is_f[i] or not seen_bin[bin] then
				seen_bin[bin] = true
				local dx, dy = rdx / d, rdy / d
				local clean = consider(dx, dy, ax, ay)
				if first_only and important and is_f[i] and not clean and d > hws[i] then
					local sn = 0.78 * hws[i] / d
					local cs = math.sqrt(1 - sn * sn)
					for sign = -1, 1, 2 do
						local ex, ey = dx * cs - dy * sn * sign, dy * cs + dx * sn * sign
						if consider(ex, ey, hx + ex * d, hy + ey * d) then break end
					end
				end
			end
		end
	end
	return tx, ty, best, bhits
end

function fight.nearest(x, y, units)
	local best2, pick = math.huge, nil
	for i = 1, #units do
		local u = units[i]
		local dx, dy = x - u.x, y - u.y
		local d2 = dx * dx + dy * dy
		if d2 < best2 then best2, pick = d2, u end
	end
	return pick
end

function fight.best_unit(hx, hy, units, range, radius, focus, magic, strict_range, any_cs)
	local best, pick = -math.huge, nil
	local splash = radius and radius > 0
	for i = 1, #units do
		local u = units[i]
		if u.visible ~= false and not u.decoy and not u.attack_only and (u.hp or 1) > 0
			and not (magic and u.immune) and not (u.cs and not any_cs) then
			local d = dist(hx, hy, u.x, u.y)
			if d <= range + (strict_range and 0 or math.min(40, u.hull or 0)) then
				local w = u.weight or 1
				local score = w - d * 0.0002
				if focus and (u == focus or (focus.npc and u.npc == focus.npc)) then score = score + 0.6 end
				if splash then score = score + math.max(0, circle_score(units, u.x, u.y, radius, 0, magic) - w) * 0.85 end
				if score > best then best, pick = score, u end
			end
		end
	end
	return pick
end

function fight.target_ready(ctx, ab, target)
	if not fight.live_target(ctx.hero, target) then return false end
	local hero = ctx.hero
	if hero and ab and target ~= hero and ctx.tag == "dc_selfplay" and ctx.kiting == true
		and Entity.GetTeamNum(hero) ~= Entity.GetTeamNum(target) then
		local r = fight.unlimited(ab) and 0 or Ability.GetCastRange(ab) or 0
		if r > 0 then
			r = r + (NPC.GetCastRangeBonus(hero) or 0)
			local hx, hy = origin(hero)
			local tx, ty = origin(target)
			if (hx - tx) ^ 2 + (hy - ty) ^ 2 > r * r then return false end
		end
	end
	return true
end

function fight.kite_unit(ctx, ab, hx, hy, range, radius)
	local strict = ctx.tag == "dc_selfplay" and ctx.kiting == true and not ctx.dodge_only
	if strict and ab then
		local r = Ability.GetCastRange(ab) or 0
		if r > 0 then range = math.min(range, r + (NPC.GetCastRangeBonus(ctx.hero) or 0)) end
	end
	local u = fight.best_unit(hx, hy, ctx.units, range, radius, ctx.focus, true, strict)
	if strict and not u then
		ctx._kite_miss = ctx._kite_miss or {}
		ctx._kite_miss[ab] = true
	elseif ctx._kite_miss then
		ctx._kite_miss[ab] = nil
	end
	return u
end

fight.engage_radius = {
	axe = 420, legion_commander = 500, mars = 550, dawnbreaker = 500, spirit_breaker = 800, kunkka = 750,
	oracle = 850, dazzle = 800, keeper_of_the_light = 1050, crystal_maiden = 700, dark_seer = 600,
	venomancer = 850, gyrocopter = 800, sniper = 1100, lina = 850, windrunner = 850, mirana = 1050,
	kez = 450, marci = 550, void_spirit = 500, ursa = 400, troll_warlord = 450,
	shredder = 520, muerta = 900, hoodwink = 900, snapfire = 900, techies = 600,
	arc_warden = 850, invoker = 1100, largo = 800, bex = 750,
}

fight.HOLD_DAMAGE = {
	lina_dragon_slave = true, lina_light_strike_array = true, kunkka_torrent = true, kez_echo_slash = true,
	ursa_earthshock = true, void_spirit_resonant_pulse = true, troll_warlord_whirling_axes_melee = true,
	troll_warlord_whirling_axes_ranged = true, gyrocopter_homing_missile = true, gyrocopter_rocket_barrage = true, mirana_starfall = true,
	snapfire_scatterblast = true, hoodwink_acorn_shot = true, techies_sticky_bomb = true,
	sniper_headshot = true, arc_warden_spark_wraith = true, windrunner_shackleshot = true,
}

fight.tactical_spells = {
	axe_culling_blade = true, troll_warlord_battle_trance = true, legion_commander_gladiators_unite = true,
	crystal_maiden_crystal_nova = true, crystal_maiden_freezing_field = true, crystal_maiden_brilliance_aura = true,
	venomancer_venomous_gale = true, venomancer_noxious_plague = true, venomancer_snakekiss = true,
}

fight.MANAGED = {

	ursa_earthshock = true, ursa_fury_swipes = true, oracle_fates_edict = true, oracle_rain_of_destiny = true, dazzle_shadow_wave = true,
	keeper_of_the_light_chakra_magic = true, keeper_of_the_light_spirit_form_illuminate = true, keeper_of_the_light_blinding_light = true,
	lina_light_strike_array = true, lina_dragon_slave = true, gyrocopter_call_down = true, mars_arena_of_blood = true,
	legion_commander_gladiators_unite = true, legion_commander_overwhelming_odds = true, kunkka_torrent_storm = true,
	kunkka_tidal_wave = true, snapfire_scatterblast = true, arc_warden_magnetic_field = true, arc_warden_summon_runes = true,
	arc_warden_flux = true, arc_warden_spark_wraith = true, arc_warden_tempest_double = true, muerta_the_calling = true,
	muerta_dead_shot = true, muerta_spectral_blast = true, dazzle_nothl_projection = true, oracle_false_promise = true,
	dazzle_shallow_grave = true, void_spirit_dissimilate = true, kez_switch_weapons = true, hoodwink_acorn_shot = true,
	largo_frogstomp = true, largo_croak_of_genius = true, largo_dc_catchy_lick = true, largo_catchy_lick = true,
	kunkka_x_marks_the_spot = true, kunkka_return = true, kunkka_ghostship = true, kunkka_torrent = true, kunkka_tidebringer = true,
	kez_falcon_rush = true, mirana_starfall = true, hoodwink_bushwhack = true, oracle_purifying_flames = true, oracle_fortunes_end = true,
	crystal_maiden_frostbite = true, crystal_maiden_crystal_nova = true, crystal_maiden_crystal_clone = true, venomancer_snakekiss = true,
	venomancer_venomous_gale = true, venomancer_plague_ward = true, gyrocopter_rocket_barrage = true, gyrocopter_homing_missile = true,
	spirit_breaker_nether_strike = true, void_spirit_resonant_pulse = true, windrunner_shackleshot = true, lina_laguna_blade = true,
	mirana_arrow = true, windrunner_powershot = true, keeper_of_the_light_illuminate = true, bex_eldritch_grasp = true,
	bex_cosmic_horrors = true, bex_tendril = true, bex_shriek = true, bex_shriek_stop = true, bex_howling_mass = true, bex_engorge = true,
	techies_land_mines = true, techies_sticky_bomb = true, techies_reactive_tazer = true, techies_reactive_tazer_stop = true,
	techies_focused_detonate = true, techies_mutually_assured_destruction = true, techies_minefield_sign = true,
	techies_suicide_launch = true, dark_seer_wall_of_replica = true, snapfire_lil_shredder = true, dark_seer_vacuum = true,
	dark_seer_ion_shell = true, dark_seer_surge = true, sniper_shrapnel = true, sniper_headshot = true, sniper_assassinate = true,
	sniper_concussive_grenade = true, snapfire_firesnap_cookie = true, axe_counter_helix = true, axe_battle_hunger = true,
	marci_grapple = true, marci_grapple_throw = true, marci_bodyguard = true, marci_special_delivery = true, marci_companion_run = true,
	axe_culling_blade = true, axe_berserkers_call = true, kez_grappling_claw = true, ursa_enrage = true, ursa_overpower = true,
	troll_warlord_battle_trance = true, sniper_take_aim = true, gyrocopter_flak_cannon = true, windrunner_focusfire = true,
	venomancer_noxious_plague = true, dawnbreaker_solar_guardian = true, dawnbreaker_celestial_hammer = true, dawnbreaker_fire_wreath = true,
	dawnbreaker_luminosity = true, shredder_timber_chain = true, shredder_reactive_armor = true, shredder_flamethrower = true,
	void_spirit_astral_step = true, spirit_breaker_charge_of_darkness = true, mirana_leap = true, mirana_solar_flare = true,
	troll_warlord_whirling_axes_melee = true, troll_warlord_whirling_axes_ranged = true, techies_suicide = true, marci_unleash = true,
	kez_raptor_dance = true, snapfire_mortimer_kisses = true, hoodwink_sharpshooter = true, hoodwink_scurry = true,
	hoodwink_hunters_boomerang = true, hoodwink_decoy = true, muerta_pierce_the_veil = true,
}

fight.BOSS_OFFENSIVE = {
	axe_culling_blade = true, gyrocopter_call_down = true, kunkka_ghostship = true,
	venomancer_noxious_plague = true, lina_laguna_blade = true,
	windrunner_focusfire = true, windranger_focusfire = true, windrunner_focus_fire = true,
	windranger_focus_fire = true, spirit_breaker_nether_strike = true,
	lina_dragon_slave = true, mirana_starfall = true, arc_warden_spark_wraith = true,
}

function fight.sample_health(track, hp, cap, t)
	if not track then return end
	local prev = track.hp_t
	if not prev or t < prev or t - prev > 1.25 or track.hp_cap ~= cap then
		track.hp_observed, track.hp_rate = t, 0
	elseif hp - track.hp_seen >= math.max(60, cap * 0.08) then
		track.hp_rate = 0
	elseif t > prev or hp < track.hp_seen then
		local dt = t - prev
		track.hp_rate = math.max(0, (track.hp_rate or 0) / (1 + dt / 0.8) + (track.hp_seen - hp) / 0.8)
	end
	track.hp_seen, track.hp_t, track.hp_cap = hp, t, cap
end

function fight.expected_health(u, hp, t, delay)
	if not u then return hp or 0 end
	hp = hp or (u.npc and Entity.GetHealth(u.npc)) or u.hp or 0
	t = t or GameRules.GetGameTime()
	local track = u.track
	if not track or not track.hp_t or track.npc ~= u.npc or t < track.hp_t or t - track.hp_t > 1.25 then return hp end
	local recent = (track.hp_rate or 0) / (1 + (t - track.hp_t) / 0.8)
	local fresh = math.max(0, (track.hp_seen or hp) - hp)
	return math.max(0, hp - (delay or 0) * (recent + fresh / 0.8))
end

function fight.stage_name(name)
	if type(name) ~= "string" or name == "" then return false end
	local n = name:lower()
	if n == "npc_dota_boss_aghanim_crystal" or n == "npc_dota_boss_aghanim_spear" then return false end
	return n == "npc_dota_practice_cogliacci" or n:find("_automaton$") ~= nil or n:find("^npc_dota_boss_") ~= nil
		or n:find("dark_carnival_boss", 1, true) ~= nil or n:find("puppet_king", 1, true) ~= nil
		or n:find("showstopper", 1, true) ~= nil or n:find("boss_aghanim", 1, true) ~= nil
		or fight.DC_BOSS_NAMES[n] == true
end

