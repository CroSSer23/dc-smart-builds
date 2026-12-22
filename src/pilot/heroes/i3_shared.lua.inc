do
	fight.I3_FORCED = {
		axe_culling_blade = true, dazzle_nothl_projection = true, marci_companion_run = true,
		void_spirit_astral_step = true, void_spirit_dissimilate = true, mirana_leap = true,
		ursa_earthshock = true, techies_suicide = true, shredder_timber_chain = true, kez_grappling_claw = true,
		dawnbreaker_fire_wreath = true, dawnbreaker_converge = true, dawnbreaker_solar_guardian = true,
		spirit_breaker_charge_of_darkness = true, spirit_breaker_nether_strike = true,
		troll_warlord_battle_trance = true, snapfire_firesnap_cookie = true, item_fallen_sky = true,
		item_blink = true, item_arcane_blink = true, item_overwhelming_blink = true, item_swift_blink = true,
		item_harpoon = true, item_force_boots = true, item_dc_force_boots = true,
	}
	fight.I3_WARD_FREE = {
		crystal_maiden_brilliance_aura = true, crystal_maiden_crystal_clone = true,
		snapfire_firesnap_cookie = true, dazzle_shallow_grave = true, oracle_false_promise = true,
		legion_commander_press_the_attack = true, dark_seer_surge = true,
		dawnbreaker_solar_guardian = true, troll_warlord_battle_trance = true,
	}
	fight.WARD_EXPENDABLE = {gyrocopter_flak_cannon = true, mirana_celestial_quiver = true, snapfire_lil_shredder = true}

	function fight.has_scepter(hero)
		return (NPC.HasScepter and NPC.HasScepter(hero)) or NPC.HasModifier(hero, "modifier_item_ultimate_scepter_consumed")
			or NPC.HasModifier(hero, "modifier_item_ultimate_scepter")
	end

	function fight.spire_shield(npc)
		return NPC.HasModifier(npc, "modifier_lich_frost_shield")
			or NPC.HasModifier(npc, "modifier_dark_carnival_lich_automaton_lich_frost_shield")
	end

	function fight.is_dc_boss_name(lname)
		if not lname then return false end
		if lname:find("_automaton$") or lname:find("^npc_dota_boss_") or lname == "npc_dota_practice_cogliacci" then return true end
		return fight.DC_BOSS_NAMES ~= nil and fight.DC_BOSS_NAMES[lname] == true
	end

	function fight.boss_target(ctx, u)
		return not ctx.boss_fight or (u ~= nil and ctx.boss_u ~= nil and u.npc == ctx.boss_u.npc and fight.boss_available(ctx.boss_u))
	end

	function fight.target_order(ctx, ab, target)
		if not fight.target_ready(ctx, ab, target) then return false end
		return Ability.CastTarget(ab, target, false, ctx.push == true, true, ctx.tag)
	end


	function fight.fits_before_dodge(hero, ab, window, pos)
		if not window then return true end
		local cp = Ability.GetCastPoint(ab, false) or Ability.GetCastPoint(ab, true) or 0
		if cp + 0.06 > window or has(Ability.GetBehavior(ab, false) or 0, 128)
			or fight.I3_FORCED[((Ability.GetName(ab) or ""):gsub("_dc$", ""))] then return false end
		if not pos then return true end
		local x, y = origin(hero)
		local d = dist(x, y, pos.x, pos.y)
		if d <= 1 then return true end
		local range = Ability.GetCastRange(ab) or 0
		if range <= 0 or d > range + (NPC.GetCastRangeBonus(hero) or 0) - 8 then return false end
		local ok, sec = pcall(NPC.GetTimeToFacePosition or NPC.GetTimeToFace, hero, pos)
		local turn = ok and type(sec) == "number" and sec >= 0 and sec or 0.36
		return cp + turn + 0.06 <= window
	end

	function fight.i3_free_window(ctx)
		if ctx and ctx.free_window ~= nil then return ctx.free_window end
		local p = __require("assets.dc_shared").dc_dodger_pending
		if not p then return nil end
		return type(p) == "table" and p.free_window or 0
	end

	function fight.cast_route_ok(tag, ab, pos, caster)
		if tag ~= "dc_selfplay" then return true end
		local me = Heroes.GetLocal()
		local hero = caster or me
		if not hero then return false end
		local pending = __require("assets.dc_shared").dc_dodger_pending
		if pending and (not caster or caster == me)
			and not fight.fits_before_dodge(hero, ab, type(pending) == "table" and pending.free_window or 0, pos) then return false end
		local d = __require("assets.dc_dodger")
		return not (d and d.can_cast_at) or d.can_cast_at(hero, ab, pos) == true
	end

	function fight.i3_cast_point(ability, x, y, ctx)
		if not fight.cast_route_ok(ctx.tag, ability, Vector(x, y, Entity.GetAbsOrigin(ctx.hero).z)) then return false end
		return cast_point(ability, x, y, ctx)
	end

	function fight.ward_hold(ab, ctx)
		if not ctx or not ab then return false end
		if (ctx.dodge_only or ctx.tag ~= "dc_selfplay") and ctx.hero and ctx.tag and fight.nether_ward(ctx.hero, nil, ab) then return true end
		if not ctx.ward_response or ctx.ward_response <= 0 then return false end
		local cost = Ability.GetManaCost(ab) or 0
		if cost <= 0 then return false end
		local name = Ability.GetName(ab) or ""
		if name:find("^item_") or name:find("_release$") or name:find("_stop$") then return false end
		if ctx.dodge_only then return fight.WARD_EXPENDABLE[(name:gsub("_dc$", ""))] == true end
		local after = (ctx.ward_hp or 0) - (123 + cost) * ctx.ward_response
		if after <= 0 then return true end
		if fight.I3_WARD_FREE[(name:gsub("_dc$", ""))] then return false end
		local cap = ctx.ward_max or 0
		if after < cap * (ctx.trapped and 0.17 or 0.40) then return true end
		if not ctx.ward_in_range or ctx.trapped then return false end
		return (ctx.near_count or 0) < 3 or after < cap * 0.58
	end

	function fight.cast_window(ab, ctx)
		if not ab or not ctx then return false end
		if fight.ward_hold(ab, ctx) then return false end
		local fw = fight.i3_free_window(ctx)
		if fw and not fight.fits_before_dodge(ctx.hero, ab, fw) then return false end
		if not ctx.max_cast_point and not ctx.boss_fight then return true end
		local cp = Ability.GetCastPoint(ab, false) or Ability.GetCastPoint(ab, true) or 0
		if ctx.max_cast_point and cp > ctx.max_cast_point then return false end
		return not ctx.boss_fight or fight.boss_spell_ok(ctx, ab, cp)
	end

	function fight.golem_owned(hero, npc, pid)
		local player = Players.GetLocal()
		local owner = Entity.GetOwner(npc)
		if owner == hero or (player and owner == player) then return true end
		if NPC.GetOwnerNPC then
			local ok, unit = pcall(NPC.GetOwnerNPC, npc)
			if ok and unit then
				if unit == hero or (player and unit == player) then return true end
				if unit ~= npc and Entities.Contains(unit) and (not Entity.IsNPC or Entity.IsNPC(unit)) and NPC.IsHero(unit) then return false end
			end
		end
		if Entity.OwnedBy then
			local ok, ours = pcall(Entity.OwnedBy, npc, hero)
			if ok and ours then return true end
		end
		if owner and owner ~= npc then return false end
		if not pid or pid < 0 then return false end
		if NPC.IsControllableByPlayer then
			local ok, ours = pcall(NPC.IsControllableByPlayer, npc, pid)
			if ok and ours then return true end
		end
		if Entity.IsControllableByPlayer then
			local ok, ours = pcall(Entity.IsControllableByPlayer, npc, pid)
			return ok and ours == true
		end
		return false
	end

	fight.I3_SUMMON_SKIP = {"arc_warden", "ward", "courier", "mine", "trap", "dummy", "thinker"}
	fight.I3_SUMMON_KIND = {"golem", "bear", "wolf", "eidolon", "forged_spirit", "necronomicon", "wingman", "boar", "hawk", "familiar", "spider"}

	function fight.is_my_summon(hero, npc, pid)
		if not npc or npc == hero or not Entities.Contains(npc) or not Entity.IsAlive(npc) or Entity.IsDormant(npc) then return false end
		if Entity.GetTeamNum(npc) ~= Entity.GetTeamNum(hero) then return false end
		local un = (NPC.GetUnitName(npc) or ""):lower()
		if un == "" then return false end
		for _, k in ipairs(fight.I3_SUMMON_SKIP) do
			if un:find(k, 1, true) then return false end
		end
		if NPC.IsIllusion(npc) then return fight.golem_owned(hero, npc, pid) end
		for _, k in ipairs(fight.I3_SUMMON_KIND) do
			if un:find(k, 1, true) then return fight.golem_owned(hero, npc, pid) end
		end
		return false
	end

	function fight.i3_attackable(u)
		if not u or not u.npc or u.decoy or u.visible == false or (u.hp or 1) <= 0
			or not Entities.Contains(u.npc) or not Entity.IsAlive(u.npc) or Entity.IsDormant(u.npc) then return false end
		local st = Enum.ModifierState
		return not ((st.MODIFIER_STATE_ATTACK_IMMUNE and NPC.HasState(u.npc, st.MODIFIER_STATE_ATTACK_IMMUNE))
			or (st.MODIFIER_STATE_INVULNERABLE and NPC.HasState(u.npc, st.MODIFIER_STATE_INVULNERABLE))
			or (st.MODIFIER_STATE_OUT_OF_GAME and NPC.HasState(u.npc, st.MODIFIER_STATE_OUT_OF_GAME)))
	end

	function fight.pick_summon_focus(sx, sy, units, pref_focus, mode)
		local best, best_sc = nil, -1e9
		for i = 1, #units do
			local u = units[i]
			if u and u.npc and u.x and u.y and u.visible ~= false and not u.decoy and (u.hp or 1) > 0 then
				local d = dist(sx, sy, u.x, u.y)
				local pref = pref_focus ~= nil and pref_focus.npc == u.npc
				local sc = (u.prio_destroy and 6000 or 0) + (u.big and 2500 or 0) + (u.hero and 1800 or 0)
					+ (pref and 900 or 0) + (u.weight or 1) * 80 - d * 0.9
				if mode == 1 and (u.captain or (Entities.Contains(u.npc) and fight.elite(u))) then sc = sc + 20000
				elseif mode == 2 and pref then sc = sc + 20000
				elseif mode == 3 then sc = -d end
				if sc > best_sc and fight.i3_attackable(u) then best_sc, best = sc, u end
			end
		end
		return best
	end

	function fight.i3_landing_units(ctx)
		if not ctx or ctx.exit_rush or ctx.kiting or ctx.no_dash or (ctx.wave_left and ctx.wave_left <= 6) then return nil end
		return fight.enemies(ctx.hero, Entity.GetAbsOrigin(ctx.hero), 2320)
	end

	function fight.i3_unit_intent(ctx)
		if not ctx or ctx._i3_intent then return ctx end
		ctx._i3_intent = true
		local hero = ctx.hero
		local hx, hy = origin(hero)
		local team = Entity.GetTeamNum(hero)
		local allies = {}
		for _, a in ipairs(fight.heroes()) do
			if a ~= hero and Entity.IsAlive(a) and not Entity.IsDormant(a) and Entity.GetTeamNum(a) == team and not NPC.IsIllusion(a) then
				local ax, ay = origin(a)
				allies[#allies + 1] = {x = ax, y = ay}
			end
		end
		for _, u in ipairs(ctx.units or {}) do
			local on_me, closing, engaged, fdot_me, weight = true, false, false, nil, 1
			u.chase_x, u.chase_y = nil, nil
			if u.decoy or u.prio_destroy then
				on_me, fdot_me, weight = false, 0, 0
			elseif u.npc and u.x and u.y and not u.caster_boss then
				local dxm, dym = hx - u.x, hy - u.y
				local dm = math.sqrt(dxm * dxm + dym * dym)
				local vx, vy = u.vx or 0, u.vy or 0
				local spd2 = vx * vx + vy * vy
				local vc = dm > 1 and (dxm * vx + dym * vy) / dm or 0
				closing = spd2 > 4900 and vc > 75 and vc * vc > spd2 * 0.42
				local away = spd2 > 4900 and vc < -55
				local fx, fy, fdot
				if dm <= 980 or u.big then
					local okr, rot = pcall(Entity.GetRotation, u.npc)
					if okr and rot and rot.GetForward then
						local okf, fwd = pcall(rot.GetForward, rot)
						if okf and fwd then
							local fl = math.sqrt(fwd.x * fwd.x + fwd.y * fwd.y)
							if fl > 0.001 then
								fx, fy = fwd.x / fl, fwd.y / fl
								fdot = dm > 1 and (dxm * fx + dym * fy) / dm or 1
								fdot_me = fdot
							end
						end
					end
				end
				local rng = NPC.GetAttackRange(u.npc) or 100
				local contact = u.big and (rng + (u.hull or 48) + 95) or (rng + (u.hull or 24) + 55)
				local atk
				if not closing then
					for i = 1, #allies do
						local al = allies[i]
						local adx, ady = al.x - u.x, al.y - u.y
						local da = math.sqrt(adx * adx + ady * ady)
						if da < dm - 35 then
							local val = da > 1 and (adx * vx + ady * vy) / da or 0
							local fal = (fx and da > 1) and (adx * fx + ady * fy) / da or 0
							local near = da <= (u.big and 320 or 230) and dm > contact
							local chasing = spd2 > 4900 and val > 70 and val > vc + 40
							local facing = fx ~= nil and fal > 0.62 and fdot < 0.55 and da <= (u.big and 420 or 320) and dm > contact
							local swing = false
							if not near and not chasing and not facing and da <= contact + 65 and dm > contact then
								if atk == nil then
									local oka, av = pcall(NPC.IsAttacking, u.npc)
									atk = oka and av == true
								end
								swing = atk
							end
							if near or chasing or facing or swing then
								if chasing then u.chase_x, u.chase_y = al.x, al.y end
								engaged = true
								break
							end
						end
					end
				end
				local hit_t = fight.hurt_by and fight.hurt_by[Entity.GetIndex(u.npc)]
				local since = hit_t and GameRules.GetGameTime() - hit_t or -1
				if since >= 0 and since <= 1.8 then
					on_me = not (engaged and away and dm > contact)
					weight = on_me and 1.20 or 0.45
				elseif closing then
					on_me, weight = true, dm < 440 and 1.20 or 1.10
				elseif dm <= contact then
					on_me = fx == nil or fdot >= 0.30
					weight = on_me and 1.05 or 0.45
				elseif engaged then
					on_me, weight = false, away and 0.16 or 0.22
				elseif away then
					on_me, weight = false, 0.25
				elseif fx and fdot < 0.25 then
					on_me, weight = false, 0.35
				else
					on_me = fx == nil or fdot >= 0.38 or dm < 340
					weight = on_me and 0.95 or 0.68
				end
			end
			u.on_me, u.closing, u.ally_engaged, u.fdot_me, u.aggro_w = on_me, closing, engaged, fdot_me, weight
		end
		return ctx
	end

	function fight.i3_ctx(ctx, opts)
		if not ctx then return ctx end
		local sh = __require("assets.dc_shared")
		if ctx.danger_fn == nil then ctx.danger_fn = sh.danger_at end
		if ctx.spotlight == nil then ctx.spotlight = sh.dc_spotlight_active == true end
		if ctx.free_window == nil then
			local fw = fight.i3_free_window(ctx)
			if fw then
				ctx.free_window = fw
				local lim = math.max(0, fw - 0.06)
				ctx.max_cast_point = ctx.max_cast_point and math.min(ctx.max_cast_point, lim) or lim
			end
		end
		if opts then
			for k, v in pairs(opts) do ctx[k] = v end
		end
		if ctx.skip_solar == nil then ctx.skip_solar = (ctx.exit_rush or ctx.breakout or ctx.local_defense) and true or false end
		ctx.aim_log = nil
		return ctx
	end
end
