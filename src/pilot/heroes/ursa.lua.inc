function hb.ursa(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local count, elite = hb.contact(ctx, 390, 0.28)
	local lost = hb.ursa_loss(hero)
	local enr = hb.find_ab(hero, {"ursa_enrage_dc", "ursa_enrage"}, allow_fn)
	if enr and not hb.has_mod(hero, "modifier_ursa_enrage") and not hb.has_mod(hero, "modifier_ursa_enrage_dc") and hb.ready_ok(hero, enr, ctx) then
		local paws = fight.has_relic(hero, "rampage_paws")
		local pressured = ctx.hp <= 0.72 and count > 0 and hb.contact(ctx, 520, 0.22) >= 3
			and not (ctx.exit_rush or ctx.dodge_only or ctx.dodge_pending)
		if pressured or (ctx.hp < 0.54 and hb.enemies_in(units, hx, hy, 450) >= 1)
			or (not ctx.kiting and not ctx.dodge_pending and ((paws and (count >= 3 or elite)) or (ctx.big and count >= 2))) then
			return hb.cast_nt(enr, ctx)
		end
		if lost >= 0.20 and count > 0 and not (ctx.exit_rush or ctx.dodge_only or ctx.dodge_pending) then
			ctx.aim_log = string.format(" lost=%.0f%% hp=%.0f%%", lost * 100, ctx.hp * 100)
			return hb.cast_nt(enr, ctx)
		end
		if ctx.mind and ctx.mind.want[3] and count > 0 and (ctx.hp < 0.85 or count >= 2 or elite) and not (ctx.exit_rush or ctx.dodge_only or ctx.dodge_pending) then
			hb.model_turn(ctx.mind, 3, "Enrage")
			return hb.cast_nt(enr, ctx)
		end
	end
	if ctx.kiting or ctx.dodge_only or ctx.dodge_pending or ctx.exit_rush then return false end
	local fs = hb.find_ab(hero, {"ursa_fury_swipes_dc", "ursa_fury_swipes"}, allow_fn)
	if fs and fight.has_relic(hero, "bear_scouts_sash") and hb.ready_ok(hero, fs, ctx) and has(hb.ab_beh(fs), B_NO_TARGET) and not has(hb.ab_beh(fs), B_PASSIVE) and (NPC.GetMana(hero) or 0) >= 50 then
		local n_fs, big = hb.contact(ctx, 820, 0.42)
		if n_fs >= 2 or big then return hb.cast_nt(fs, ctx) end
	end
	local es = hb.find_ab(hero, {"ursa_earthshock", "ursa_earthshock_dc"}, allow_fn)
	local able = es and hb.ready_ok(hero, es, ctx)
	local dirty = fight.has_relic(hero, "dirty_claws")
	if able and (count == 0 or dirty) then
		local s, cp, inst = hb.ursa_shock(hero, ctx, es, hx, hy)
		if s then return s, cp, inst end
	end
	local op = hb.find_ab(hero, {"ursa_overpower"}, allow_fn)
	if op and hb.ready_ok(hero, op, ctx) and not hb.has_mod(hero, "modifier_ursa_overpower")
		and not hb.has_mod(hero, "modifier_ursa_overpower_dc") then
		local close = hb.contact(ctx, 420, 0.35) > 0
		if not close and hb.contact(ctx, 900, 0) > 0 then
			for _, u in ipairs(units) do
				if fight.can_strike(hero, u, 0) then close = true break end
				if fight.volley_target(u, true) then
					local d = dist(hx, hy, u.x, u.y)
					local soon = dist(hx, hy, u.x + (u.vx or 0) * 0.8, u.y + (u.vy or 0) * 0.8)
					if d <= 900 and soon < d - 80 and soon <= 570 then close = true break end
				end
			end
		end
		if close and (not ctx.mind or hb.model_turn(ctx.mind, 1, "Overpower")) then return hb.cast_nt(op, ctx) end
	end
	if able and count > 0 and not dirty then return hb.ursa_shock(hero, ctx, es, hx, hy) end
	return false
end
function hb.ursa_loss(hero)
	local t, hp, max = GameRules.GetGameTime(), Entity.GetHealth(hero), Entity.GetMaxHealth(hero)
	local s = hb.ursa_hits
	if not s or s.hero ~= hero or t < s.t or t - s.t > 1 or hp <= 0 then
		hb.ursa_hits = {hero = hero, t = t, hp = hp, max = max}
		return 0
	end
	local toggled = rd.rearm or t - (rd.armlet_toggle_t or -99) < 0.8
	local ext = rd.shared.ext_toggle_at
	for _, name in ipairs({"item_armlet", "item_berserkers_sabatons"}) do
		local at = ext and ext[name]
		toggled = toggled or (at and t >= at and t - at < 0.8)
	end
	if hp < s.hp and max == s.max and not toggled then s[#s + 1] = {t = t, hp = s.hp - hp} end
	s.t, s.hp, s.max = t, hp, max
	while s[1] and t - s[1].t > 2 do table.remove(s, 1) end
	local sum = 0
	for _, hit in ipairs(s) do sum = sum + hit.hp end
	return sum / math.max(1, max)
end
function hb.ursa_shock(hero, ctx, es, hx, hy)
	if ctx.no_dash or ctx.kiting or ctx.exit_rush or ctx.dodge_pending or rd.shared.dc_dodger_pending or ctx.dodge_only then return false end
	local fx, fy = hb.hero_forward(hero)
	if not fx then return false end
	local radius = special(es, {"shock_radius", "radius"})
	if radius < 100 then radius = 385 end
	local hop = special(es, {"hop_distance"})
	if hop <= 0 then hop = 250 end
	local lx, ly = hx + fx * hop, hy + fy * hop
	local dt = special(es, {"hop_duration"})
	if dt <= 0 then dt = 0.25 end
	if hb.unsafe(ctx, lx, ly) or not fight.safe_dash(ctx, lx, ly, false, dt) then return false end
	local pos = Entity.GetAbsOrigin(hero)
	if not pos or not hb.mc_open(lx, ly, pos.z) then return false end
	local dirty = fight.has_relic(hero, "dirty_claws")
	local count, elite, primed = 0, false, false
	for _, u in ipairs(ctx.units) do
		if fight.volley_target(u) and dist(lx, ly, u.x + (u.vx or 0) * dt, u.y + (u.vy or 0) * dt) <= radius - 16 then
			count = count + 1
			elite = elite or fight.elite(u)
			if dirty and (NPC.HasModifier(u.npc, "modifier_ursa_fury_swipes_damage_increase_dc")
				or NPC.HasModifier(u.npc, "modifier_ursa_fury_swipes_damage_increase")) then primed = true end
		end
	end
	if elite or count >= 2 or (primed and (ctx.mana or 0) >= 0.48) or (count > 0 and ctx.mind and ctx.mind.want[2]) then
		if ctx.mind then ctx.mind.pick = ctx.mind.want[2] and "Earthshock" or nil end
		ctx.aim_log = " hop=" .. math.floor(hop) .. " targets=" .. count
		return hb.cast_nt(es, ctx)
	end
	return false
end
