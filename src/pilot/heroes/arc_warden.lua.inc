function hb.aw_is_my_double(hero, npc)
	if not npc or npc == hero or not Entities.Contains(npc) or not Entity.IsAlive(npc) or Entity.IsDormant(npc) then return false end
	if Entity.GetTeamNum(npc) ~= Entity.GetTeamNum(hero) then return false end
	local un = (NPC.GetUnitName(npc) or ""):lower()
	if not un:find("arc_warden", 1, true) then return false end
	local is_mine = false
	local own = Entity.GetOwner(npc)
	if own == hero or (own and own == Entity.GetOwner(hero)) then
		is_mine = true
	elseif Entity.OwnedBy then
		local ok_o, ob = pcall(Entity.OwnedBy, npc, hero)
		if ok_o and ob then is_mine = true end
	end
	if not is_mine then
		local lp = Players.GetLocal()
		if lp and Entity.IsControllableByPlayer and Player.GetPlayerID then
			local ok_c, ctrl = pcall(Entity.IsControllableByPlayer, npc, Player.GetPlayerID(lp))
			if ok_c and ctrl then is_mine = true end
		end
	end
	if not is_mine then return false end
	if NPC.IsTempestDouble then
		local ok_td, is_td = pcall(NPC.IsTempestDouble, npc)
		if ok_td and is_td then return true end
	end
	if NPC.HasModifier(npc, "modifier_arc_warden_tempest_double")
		or NPC.HasModifier(npc, "modifier_arc_warden_tempest_double_dc")
		or NPC.HasModifier(npc, "modifier_item_dark_carnival_relic_riftshadow_crystal") then
		return true
	end
	if NPC.GetModifiers and Modifier and Modifier.GetName then
		local ok_m, mods = pcall(NPC.GetModifiers, npc)
		if ok_m and type(mods) == "table" then
			for i = 1, #mods do
				local ok_n, mn = pcall(Modifier.GetName, mods[i])
				if ok_n and type(mn) == "string" then
					local ml = mn:lower()
					if ml:find("tempest_double", 1, true) or ml:find("riftshadow", 1, true) then
						return true
					end
				end
			end
		end
	end
	if is_mine and not NPC.IsIllusion(npc) then
		return true
	end
	return false
end
fight.is_tempest_double = hb.aw_is_my_double
function hb.aw_clone_order(player, clone, ord, target, pos, ab, ctx)
	local push = ctx.push == true
	local ok, accepted = pcall(Player.PrepareUnitOrders, player, ord, target, pos or Vector(0, 0, 0), ab,
		Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, clone, false, false, push, true, ctx.tag)
	if not ok or accepted == false then return false end
	if ab then
		mark(ab)
		hb.aw_clone_mark_cast(clone, ab)
	end
	return true
end
function hb.aw_clone_mark_cast(clone, ab)
	hb.clone_busy_until = hb.clone_busy_until or {}
	local cp = fight.cast_delay(ab, 0.25)
	if cp < 0.05 then cp = 0.05 end
	hb.clone_busy_until[Entity.GetIndex(clone)] = GameRules.GetGameTime() + cp + 0.06
	hb.clone_atk_t = -99
end
function hb.aw_clone_in_cast_phase(clone, t)
	local bu = hb.clone_busy_until and hb.clone_busy_until[Entity.GetIndex(clone)]
	if bu and t < bu then return true end
	if Ability.IsInAbilityPhase then
		for i = 0, 5 do
			local a = NPC.GetAbilityByIndex(clone, i)
			if a and hb.valid_ab(a) then
				local ok_p, in_p = pcall(Ability.IsInAbilityPhase, a)
				if ok_p and in_p then return true end
			end
		end
	end
	return false
end
hb.AW_CLONE_SELF_ITEMS = {
	"item_black_king_bar", "item_satanic", "item_crimson_guard", "item_pipe",
	"item_guardian_greaves", "item_mekansm", "item_manta", "item_shivas_guard",
	"item_blade_mail", "item_bloodstone", "item_phase_boots", "item_buckler",
}
hb.AW_CLONE_TARGET_ITEMS = {
	"item_bloodthorn", "item_orchid", "item_sheepstick", "item_nullifier",
	"item_ethereal_blade", "item_dagon_5", "item_dagon_4", "item_dagon_3", "item_dagon_2", "item_dagon",
	"item_rod_of_atos", "item_diffusal_blade", "item_disperser",
}
hb.AW_CLONE_POINT_ITEMS = {
	"item_gungir", "item_veil_of_discord", "item_crellas_crozier",
}
function hb.aw_clone_use_items(player, clone, hero, units, focus, ctx)
	if NPC.HasState(clone, MUTED) then return false end
	local cx, cy = origin(clone)
	local cz = Entity.GetAbsOrigin(clone).z
	local chp = Entity.GetHealth(clone) / math.max(1, Entity.GetMaxHealth(clone))
	local cmana = NPC.GetMana(clone) or 0
	local inv = {}
	for slot = 0, 5 do
		local it = NPC.GetItemByIndex(clone, slot)
		if it and hb.valid_ab(it) then
			local ok_n, nm = pcall(Ability.GetName, it)
			if ok_n and nm and nm ~= "" and ctx.allow_item and ctx.allow_item(it) then inv[nm] = it end
		end
	end
	local mj = inv["item_mjollnir"]
	if mj and ready(clone, mj) and Ability.IsCastable(mj, cmana) then
		local tgt = (Entity.IsAlive(hero) and not NPC.HasModifier(hero, "modifier_item_mjollnir_static")) and hero or clone
		if not NPC.HasModifier(tgt, "modifier_item_mjollnir_static") then
			return hb.aw_clone_order(player, clone, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_TARGET, tgt, nil, mj, ctx)
		end
	end
	for i = 1, #hb.AW_CLONE_SELF_ITEMS do
		local nm = hb.AW_CLONE_SELF_ITEMS[i]
		local it = inv[nm]
		if it and ready(clone, it) and Ability.IsCastable(it, cmana) then
			local ok_use = true
			if nm == "item_satanic" then ok_use = chp < 0.72
			elseif nm == "item_black_king_bar" then ok_use = chp < 0.55 or ctx.big
			elseif nm == "item_shivas_guard" then ok_use = hb.enemies_in(units, cx, cy, 850) >= 2
			elseif nm == "item_blade_mail" then ok_use = hb.enemies_in(units, cx, cy, 400) >= 2 end
			if ok_use then
				return hb.aw_clone_order(player, clone, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_NO_TARGET, nil, nil, it, ctx)
			end
		end
	end
	for i = 1, #hb.AW_CLONE_POINT_ITEMS do
		local nm = hb.AW_CLONE_POINT_ITEMS[i]
		local it = inv[nm]
		if it and ready(clone, it) and Ability.IsCastable(it, cmana) then
			local rng = hb.ab_range(clone, it, 950)
			local x, y, sc, hits = fight.best_circle(cx, cy, units, 420, rng, 0.2, focus)
			if x and (hits >= 2 or sc >= 2.2) then
				return hb.aw_clone_order(player, clone, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_POSITION, nil, Vector(x, y, cz), it, ctx)
			end
		end
	end
	for i = 1, #hb.AW_CLONE_TARGET_ITEMS do
		local nm = hb.AW_CLONE_TARGET_ITEMS[i]
		local it = inv[nm]
		if it and ready(clone, it) and Ability.IsCastable(it, cmana) then
			local rng = hb.ab_range(clone, it, 850)
			local u = fight.best_unit(cx, cy, units, rng, 0, focus, true)
			if u and (u.big or u.hero or #units >= 2) then
				return hb.aw_clone_order(player, clone, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_TARGET, u.npc, nil, it, ctx)
			end
		end
	end
	local midas = inv["item_hand_of_midas"]
	if midas and ready(clone, midas) and Ability.IsCastable(midas, cmana) then
		local rng = hb.ab_range(clone, midas, 600)
		for i = 1, #units do
			local u = units[i]
			if not u.big and not u.hero and dist(cx, cy, u.x, u.y) <= rng then
				return hb.aw_clone_order(player, clone, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_TARGET, u.npc, nil, midas, ctx)
			end
		end
	end
	return false
end
function hb.arc_warden_micro_clone(hero, ctx)
	local t = GameRules.GetGameTime()
	if t < hb.clone_micro_t then hb.clone_micro_t, hb.clone_atk_t, hb.clone_busy_until = -99, -99, {} end
	if t - hb.clone_micro_t < 0.06 then return false end
	hb.clone_micro_t = t
	fight.clone_micro_t = t
	local player = ctx.player or Players.GetLocal()
	if not player then return false end
	local units = ctx.units
	if not units or #units == 0 then return false end
	local focus = ctx.focus
	local hx, hy = origin(hero)
	local hz = Entity.GetAbsOrigin(hero).z
	local h_alive = Entity.IsAlive(hero)
	local all_h = fight.heroes()
	local clones = {}
	for i = 1, #all_h do
		if hb.aw_is_my_double(hero, all_h[i]) then clones[#clones + 1] = all_h[i] end
	end
	if #clones == 0 then
		for _, npc in ipairs(fight.world()) do
			if hb.aw_is_my_double(hero, npc) then clones[#clones + 1] = npc end
		end
	end
	if #clones == 0 then return false end
	for ci = 1, #clones do
		local clone = clones[ci]
		if not NPC.IsStunned(clone) and not NPC.HasState(clone, HEXED) and not __hero_channel_like(clone)
			and not hb.aw_clone_in_cast_phase(clone, t) then
			local cx, cy = origin(clone)
			local cz = Entity.GetAbsOrigin(clone).z
			local cmana = NPC.GetMana(clone) or 0
			local acted = false
			if hb.aw_clone_use_items(player, clone, hero, units, focus, ctx) then
				acted = true
			end
			if not acted and not NPC.HasState(clone, SILENCED) then
				local mf = hb.find_ab(clone, {"arc_warden_magnetic_field_dc", "arc_warden_magnetic_field"}, ctx.allow_spell)
				if mf and ready(clone, mf) and Ability.IsCastable(mf, cmana) then
					local dbl = hb.has_mod(clone, "modifier_item_dark_carnival_relic_double_bubble")
						or hb.has_mod(hero, "modifier_item_dark_carnival_relic_double_bubble")
					local rng = hb.ab_range(clone, mf, 900)
					local main_has = hb.has_mod(hero, "modifier_arc_warden_magnetic_field_attack_speed") or hb.has_mod(hero, "modifier_arc_warden_magnetic_field_dc_attack_speed")
					local clone_has = hb.has_mod(clone, "modifier_arc_warden_magnetic_field_attack_speed") or hb.has_mod(clone, "modifier_arc_warden_magnetic_field_dc_attack_speed")
					if h_alive and (not main_has or dbl) and dist(cx, cy, hx, hy) <= rng then
						acted = hb.aw_clone_order(player, clone, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_POSITION, nil, Vector(hx, hy, hz), mf, ctx)
					elseif not clone_has or dbl then
						acted = hb.aw_clone_order(player, clone, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_POSITION, nil, Vector(cx, cy, cz), mf, ctx)
					end
				end
				if not acted then
					local sr = hb.find_ab(clone, {"arc_warden_summon_runes_dc"}, ctx.allow_spell)
					if sr and ready(clone, sr) and Ability.IsCastable(sr, cmana) then
						local rng = hb.ab_range(clone, sr, 1000)
						local rx, ry, rz = cx, cy, cz
						if h_alive and dist(cx, cy, hx, hy) <= rng - 40 then rx, ry, rz = hx, hy, hz end
						acted = hb.aw_clone_order(player, clone, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_POSITION, nil, Vector(rx, ry, rz), sr, ctx)
						if acted then fight.aw_rune_spawn_t = GameRules.GetGameTime() end
					end
				end
				if not acted then
					local flx = hb.find_ab(clone, {"arc_warden_flux_dc", "arc_warden_flux"}, ctx.allow_spell)
					local fx_team = flx and Ability.GetTargetTeam and Ability.GetTargetTeam(flx) or 0
					if flx and (fx_team == 0 or has(fx_team, TEAM_ENEMY_BIT)) and ready(clone, flx) and Ability.IsCastable(flx, cmana) then
						local rng = hb.ab_range(clone, flx, 700)
						local u = fight.best_unit(cx, cy, units, rng, 0, focus, true)
						if u then
							acted = hb.aw_clone_order(player, clone, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_TARGET, u.npc, nil, flx, ctx)
						end
					end
				end
				if not acted then
					local sw = hb.find_ab(clone, {"arc_warden_spark_wraith_dc", "arc_warden_spark_wraith"}, ctx.allow_spell)
					if sw and ready(clone, sw) and Ability.IsCastable(sw, cmana) and has(hb.ab_beh(sw), B_POINT) then
						local rng = hb.ab_range(clone, sw, 1800)
						local x, y, _, hits = fight.best_circle(cx, cy, units, 350, rng, 0.9, focus)
						if x and hits >= 1 then
							acted = hb.aw_clone_order(player, clone, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_POSITION, nil, Vector(x, y, cz), sw, ctx)
						end
					end
				end
			end
			if not acted and (t - (hb.clone_atk_t or -99)) >= 0.35 then
				hb.clone_atk_t = t
				local chp = Entity.GetHealth(clone) / math.max(1, Entity.GetMaxHealth(clone))
				local near = fight.nearest(cx, cy, units)
				if chp < 0.42 and near and dist(cx, cy, near.x, near.y) < 300 then
					local dx, dy = cx - near.x, cy - near.y
					local dl = math.max(1, math.sqrt(dx * dx + dy * dy))
					hb.aw_clone_order(player, clone, Enum.UnitOrder.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil,
						Vector(cx + dx / dl * 320, cy + dy / dl * 320, cz), nil, ctx)
				elseif focus and not NPC.IsAttacking(clone) then
					pcall(Player.AttackTarget, player, clone, focus.npc, false, false, true, ctx.tag)
				end
			end
		end
	end
	return true
end
function fight.aw_clone_tick(hero, tag, push, allow_spell, allow_item)
	if not hero or not Entities.Contains(hero) then return false end
	if fight.minions_enabled and not fight.minions_enabled() then return false end
	local t = GameRules.GetGameTime()
	if t >= hb.clone_micro_t and t - hb.clone_micro_t < 0.06 then return false end
	if t >= (hb.aw_tick_t or -99) and t - (hb.aw_tick_t or -99) < 0.06 then return false end
	hb.aw_tick_t = t
	if not (NPC.GetUnitName(hero) or ""):lower():find("arc_warden", 1, true) then return false end
	local clone
	local all_h = fight.heroes()
	for i = 1, #all_h do
		if hb.aw_is_my_double(hero, all_h[i]) then clone = all_h[i]; break end
	end
	if not clone then
		local w = fight.world()
		for i = 1, #w do
			if hb.aw_is_my_double(hero, w[i]) then clone = w[i]; break end
		end
	end
	if not clone then return false end
	local cp = Entity.GetAbsOrigin(clone)
	local units = fight.enemies(hero, cp, 1800)
	if #units == 0 then return false end
	local focus
	for i = 1, #units do
		local u = units[i]
		if u.hero and (not focus or dist(cp.x, cp.y, u.x, u.y) < dist(cp.x, cp.y, focus.x, focus.y)) then focus = u end
	end
	focus = focus or fight.nearest(cp.x, cp.y, units)
	local ctx = fight.context(hero, units, focus, tag, push)
	ctx.allow_spell, ctx.allow_item = allow_spell, allow_item
	return hb.arc_warden_micro_clone(hero, ctx)
end
function hb.arc_warden(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local near = fight.nearest(hx, hy, units)
	if not near then return false end
	local near_d = dist(hx, hy, near.x, near.y)
	local td = hb.find_ab(hero, {"arc_warden_tempest_double_dc", "arc_warden_tempest_double"}, allow_fn)
	if td and hb.ready_ok(hero, td, ctx) and near_d <= 1200 then
		local dx, dy = hx - near.x, hy - near.y
		local dl = math.max(1, math.sqrt(dx * dx + dy * dy))
		return hb.cast_pos(td, hx + dx / dl * 140, hy + dy / dl * 140, ctx)
	end
	local mf = hb.find_ab(hero, {"arc_warden_magnetic_field_dc", "arc_warden_magnetic_field"}, allow_fn)
	if mf and hb.ready_ok(hero, mf, ctx) and near_d <= fighting_range(ctx) + 250 then
		local has_bubble = hb.has_mod(hero, "modifier_arc_warden_magnetic_field_attack_speed") or hb.has_mod(hero, "modifier_arc_warden_magnetic_field_dc_attack_speed")
		local double_b = hb.has_mod(hero, "modifier_item_dark_carnival_relic_double_bubble")
		if not has_bubble or (double_b and (ctx.big or #units >= 3)) then
			local ok_mf, cp_mf, in_mf = hb.cast_pos(mf, hx, hy, ctx)
			if ok_mf then
				local fr = special(mf, {"radius"})
				local fd = special(mf, {"duration"})
				hb.aw_field = {x = hx, y = hy, t = GameRules.GetGameTime(), r = fr > 0 and fr or 300, dur = fd > 0 and fd or 3.5}
			end
			return ok_mf, cp_mf, in_mf
		end
	end
	local sr = hb.find_ab(hero, {"arc_warden_summon_runes_dc"}, allow_fn)
	if sr and hb.ready_ok(hero, sr, ctx) and near_d <= 1200 and ctx.hp >= 0.42
		and GameRules.GetGameTime() - (fight.aw_rune_spawn_t or -99) > 7 then
		local fx, fy = hb.hero_forward(hero)
		local rx = hx + (fx or 0) * 40
		local ry = hy + (fy or 0) * 40
		local dfn = ctx.danger_fn
		if dfn and (dfn(rx, ry) or 0) > 0.25 then rx, ry = hx, hy end
		if not (dfn and (dfn(rx, ry) or 0) > 0.25) then
			local ok_sr, cp_sr, in_sr = hb.cast_pos(sr, rx, ry, ctx)
			if ok_sr then fight.aw_rune_spawn_t = GameRules.GetGameTime() end
			return ok_sr, cp_sr, in_sr
		end
	end
	local flx = hb.find_ab(hero, {"arc_warden_flux_dc", "arc_warden_flux"}, allow_fn)
	local fx_team = flx and ((Ability.GetTargetTeam and Ability.GetTargetTeam(flx)) or 0) or 0
	if flx and hb.ready_ok(hero, flx, ctx) and (has(fx_team, TEAM_FRIENDLY_BIT) or (fx_team == 0 and Ability.GetName(flx) == "arc_warden_flux_dc"))
		and ctx.hp <= (ctx.kiting and 0.80 or 0.72) and fight.can_heal(hero)
		and not hb.has_mod(hero, "modifier_arc_warden_flux") and not hb.has_mod(hero, "modifier_arc_warden_flux_dc")
		and not hb.unsafe(ctx, hx, hy) then
		local ok_fx, cp_fx, in_fx = hb.cast_tgt(flx, hero, ctx)
		if ok_fx then return ok_fx, cp_fx, in_fx end
	end
	if flx and (fx_team == 0 or has(fx_team, TEAM_ENEMY_BIT)) and hb.ready_ok(hero, flx, ctx) then
		local rng = hb.ab_range(hero, flx, 700)
		local u = fight.kite_unit(ctx, flx, hx, hy, rng, 0)
		if u then
			return hb.cast_tgt(flx, u.npc, ctx)
		end
	end
	local sw = hb.find_ab(hero, {"arc_warden_spark_wraith_dc", "arc_warden_spark_wraith"}, allow_fn)
	if sw and hb.ready_ok(hero, sw, ctx) and has(hb.ab_beh(sw), B_POINT) then
		local rng = hb.ab_range(hero, sw, 1800)
		local x, y, sc, hits = fight.best_circle(hx, hy, units, 350, rng, 0.9, ctx.focus)
		if x and (hits >= 2 or sc >= 1.8 or ctx.mana >= 0.30) then
			return hb.cast_pos(sw, x, y, ctx)
		end
	end
	return false
end
hb.DISPATCH.arc_warden = hb.arc_warden
