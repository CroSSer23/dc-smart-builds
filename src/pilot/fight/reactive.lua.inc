function rd.shukuchi_ready(hero, item, t)
	if not item or not Entities.Contains(item) or not fight.is_ab(item) then return false end
	if not fight.has_relic(hero, "shukuchi") or fight.has_relic(hero, "unicycle")
		or NPC.HasModifier(hero, "modifier_weaver_shukuchi")
		or NPC.HasModifier(hero, "modifier_item_dark_carnival_relic_shukuchi_active") then return false end
	local last = sent[Entity.GetIndex(item)]
	if last and t >= last and t - last < 4 then return false end
	local m = NPC.GetModifier and NPC.GetModifier(hero, "modifier_item_dark_carnival_relic_shukuchi")
	local source = m and Modifier and Modifier.GetAbility and Modifier.GetAbility(m)
	if not (source and Entities.Contains(source) and fight.is_ab(source)) and NPC.GetItem then
		source = NPC.GetItem(hero, "item_dark_carnival_relic_shukuchi", true)
	end
	if source and Entities.Contains(source) and fight.is_ab(source) and (Ability.GetCooldown(source) or 0) > 0 then return false end
	return true
end

function fight.shukuchi(hero, tag, push)
	if NPC.HasState(hero, MUTED) then return false end
	local name = "item_dark_carnival_souvenir_activator"
	local it = NPC.GetItemByIndex(hero, 16)
	if not it or Ability.GetName(it) ~= name then it = NPC.GetItem(hero, name, false) end
	local t = GameRules.GetGameTime()
	return rd.shukuchi_ready(hero, it, t) and rd.try_item_self(hero, {[name] = it}, name, t, NPC.GetMana(hero) or 0, tag, push == true, "dodge shukuchi") or false
end

function fight.reactive_defense_tick(hero, tag, push, opts)
	if not hero or not Entities.Contains(hero) or not Entity.IsAlive(hero) or Entity.IsDormant(hero) then return false end
	local t = GameRules.GetGameTime()
	if t < rd.last_t then rd.reset() end
	if t - rd.last_t < rd.MIN_DT then return false end
	rd.last_t = t

	if NPC.HasModifier(hero, "modifier_dark_carnival_mystery_box_in_box") then return false end
	push = push == true
	rd.allow_spell = opts and opts.allow_spell
	local allow_items = (opts == nil or opts.items ~= false)
	local in_airlock = (opts ~= nil and opts.in_airlock == true)
	local self_only = (opts ~= nil and opts.self_only == true)
	if not allow_items or in_airlock then
		rd.rearm = nil
	elseif rd.restore(hero, t, push, tag) then
		return true
	end
	if in_airlock then
		if t - (rd.airlock_t or -99) < 0.45 then return false end
		rd.airlock_t = t
		if allow_items and not NPC.IsStunned(hero) and not NPC.HasState(hero, HEXED) and not NPC.HasState(hero, MUTED) then
			local inv_al = rd.scan_inv(hero)
			local arm_al = inv_al.item_armlet or inv_al.item_berserkers_sabatons
			if arm_al and Ability.GetToggleState(arm_al) and not rd.ext_armlet_active(Ability.GetName(arm_al), t) then
				local hp_al = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
				if hp_al < 0.90 then
					return rd.armlet_toggle(arm_al, t, push, tag)
				end
			end
		end
		return false
	end

	if opts and opts.ally_wind and allow_items and not self_only and fight.wind_ally(hero, t, tag, push) then return true end
	local hidx = Entity.GetIndex(hero)
	local self_hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
	local mana = NPC.GetMana(hero) or 0
	local mana_frac = mana / math.max(1, NPC.GetMaxMana(hero) or 1)
	local ext_arm_t = (rd.shared and rd.shared.ext_armlet_t) or -99
	local self_burst, self_ttk = rd.sample(hidx, t, self_hp,
		(t - rd.armlet_toggle_t) < 0.18 or (t - ext_arm_t) < 0.25)

	local pos = Entity.GetAbsOrigin(hero)
	local hx, hy = pos.x, pos.y
	local team = Entity.GetTeamNum(hero)

	local allies = {}
	local min_ally_hp = 1.0
	local any_ally_panic, any_ally_cc = false, false
	local all_heroes = fight.heroes()
	for i = 1, #all_heroes do
		local a = all_heroes[i]
		if a ~= hero and Entities.Contains(a) and Entity.IsAlive(a) and not Entity.IsDormant(a) and not NPC.IsIllusion(a)
			and Entity.GetTeamNum(a) == team then
			local ap = Entity.GetAbsOrigin(a)
			local d = dist(hx, hy, ap.x, ap.y)
			if d <= 1150 then
				local aidx = Entity.GetIndex(a)
				local ahp = Entity.GetHealth(a) / math.max(1, Entity.GetMaxHealth(a))
				local aburst, attk = rd.sample(aidx, t, ahp, false)
				if ahp < min_ally_hp then min_ally_hp = ahp end
				local astun = NPC.IsStunned(a)
				local ahex = NPC.HasState(a, HEXED)
				local aroot = NPC.HasState(a, rd.ROOTED)
				local asil = NPC.HasState(a, SILENCED)
				if ahp < 0.80 and not fight.save_protected(a) and fight.lethal_eta(a, opts and opts.diff) then aburst = math.max(aburst, 0.5) end
				local apanic = (ahp < 0.34 or aburst >= 0.22)
				local acc = (d <= 950) and (astun or ahex or aroot or asil)
				if apanic then any_ally_panic = true end
				if acc then any_ally_cc = true end
				allies[#allies + 1] = {
					npc = a, idx = aidx, d = d, hp = ahp, burst = aburst, ttk = attk,
					stunned = astun, hexed = ahex, rooted = aroot, silenced = asil,
					panic = apanic, cc = acc,
				}
			end
		end
	end

	local units = fight.enemies(hero, pos, 1150)
	local enemies_950, adj_threat, melee_hitting = 0, 0, 0
	for i = 1, #units do
		local u = units[i]
		local d = dist(hx, hy, u.x, u.y)
		if d <= 950 then
			enemies_950 = enemies_950 + 1
			if d <= 320 then melee_hitting = melee_hitting + 1 end
			if d <= 420 or (u.big and d <= 650) then
				adj_threat = adj_threat + (u.big and 2 or 1)
			end
		end
	end

	local self_stun = NPC.IsStunned(hero)
	local self_hex = NPC.HasState(hero, HEXED)
	local self_sil = NPC.HasState(hero, SILENCED)
	local self_muted = NPC.HasState(hero, MUTED)
	local self_invuln = NPC.HasState(hero, INVULNERABLE) or NPC.HasState(hero, OUT_OF_GAME)
	local cast_end = fight.reactive_cast_until(hero, t)
	if cast_end > t and not self_stun and not self_hex and self_ttk > cast_end - t then return false end

	local inv = nil
	if allow_items and not self_muted and not self_stun and not self_hex then
		inv = rd.scan_inv(hero)
		local arm = inv["item_berserkers_sabatons"] or inv["item_armlet"]
		if arm and rd.armlet(hero, arm, t, self_hp, enemies_950, melee_hitting, self_burst, self_invuln, #units, push, tag) then
			return true
		end
		local brooch = inv["item_revenants_brooch"]
		if brooch and Ability.GetToggleState(brooch) and (#units == 0 or mana_frac < 0.12) then
			local last_b = sent[Entity.GetIndex(brooch)]
			if not last_b or t - last_b >= 0.5 then
				Ability.Toggle(brooch, false, push, true, tag)
				mark(brooch)
				return true
			end
		end
	end
	if not self_stun and not self_hex and not self_sil and ((#units == 0 and self_hp > 0.92 and min_ally_hp > 0.90) or mana_frac < 0.08) then
		local spells_v = rd.get_spells(hero)
		local voodoo = rd.find_spell(spells_v, "voodoo_restoration")
		if voodoo and Ability.GetLevel(voodoo) > 0 and Ability.GetToggleState(voodoo) then
			local last_v = sent[Entity.GetIndex(voodoo)]
			if not last_v or t - last_v >= 0.5 then
				Ability.Toggle(voodoo, false, push, true, tag)
				mark(voodoo)
				return true
			end
		end
	end

	if in_airlock then return false end

	local self_root = NPC.HasState(hero, rd.ROOTED)
	local self_disarm = NPC.HasState(hero, rd.DISARMED)
	local self_cc = (enemies_950 >= 1) and (self_root or self_sil or (self_disarm and (self_hp < 0.72 or adj_threat >= 2)))
	local in_fight = (enemies_950 > 0) or (self_burst >= 0.14)
	local self_panic = in_fight and not self_invuln and (
		(self_hp < 0.42 and (self_burst >= 0.18 or self_ttk < 1.8 or adj_threat >= 2))
		or self_hp < 0.28
		or (self_hp < 0.55 and (self_burst >= 0.30 or self_ttk < 0.9))
		or (opts and opts.burst_guard and self_hp < 0.66 and self_burst >= 0.18 and self_ttk <= 1.5)
	)
	local ally_need_save = any_ally_panic and not self_only
	local ally_need_cc = any_ally_cc and (enemies_950 >= 1) and not self_only

	if inv and not self_invuln and not (opts and opts.guard_ok == false) and rd.guard_step(hero, inv, units, t, push, tag) then return true end
	if not self_cc and not self_panic and not ally_need_save and not ally_need_cc then
		return false
	end

	local spells = rd.get_spells(hero)
	if allow_items and not inv and not self_muted then inv = rd.scan_inv(hero) end

	if self_stun or self_hex then
		if self_panic and not self_sil and NPC.HasScepter(hero) then
			local enr = rd.find_spell(spells, "enrage")
			if enr and rd.cast_spell_on(hero, enr, hero, nil, 0, tag, push) then
				log("reactive", "stun_enrage", string.format("hp=%.2f burst=%.2f", self_hp, self_burst))
				return true
			end
		end
		return false
	end

	local channeling = __hero_channel_like(hero)
	local magic_imm = NPC.HasState(hero, MAGIC_IMMUNE)
	local atk_imm = NPC.HasState(hero, rd.ATTACK_IMMUNE)
	local untarget = NPC.HasState(hero, UNTARGETABLE)

	if self_cc then
		if not self_sil and not channeling then
			for i = 1, #rd.DISPEL_SPELLS do
				local ab = rd.find_spell(spells, rd.DISPEL_SPELLS[i])
				if ab and rd.cast_spell_on(hero, ab, hero, nil, 0, tag, push) then
					log("reactive", "self_dispel_spell", Ability.GetName(ab))
					return true
				end
			end
		end
		if allow_items and inv and not self_muted then
			if rd.try_item_self(hero, inv, "item_lotus_orb", t, mana, tag, push, "self_dispel") then return true end
			if rd.try_item_self(hero, inv, "item_disperser", t, mana, tag, push, "self_dispel") then return true end
			if rd.try_item_self(hero, inv, "item_guardian_greaves", t, mana, tag, push, "self_dispel") then return true end
			if rd.try_item_self(hero, inv, "item_manta", t, mana, tag, push, "self_dispel") then return true end
			if not self_only and rd.try_item_self(hero, inv, "item_dc_force_boots", t, mana, tag, push, "self_dispel") then return true end
			if not self_only and rd.try_item_self(hero, inv, "item_force_boots", t, mana, tag, push, "self_dispel") then return true end
			if not magic_imm and (self_hp < 0.58 or adj_threat >= 2 or self_burst >= 0.15) then
				if rd.try_item_self(hero, inv, "item_black_king_bar", t, mana, tag, push, "self_dispel_bkb") then return true end
			end
		end
	end

	if ally_need_cc then
		table.sort(allies, function(a, b) return a.hp < b.hp end)
		for _, a in ipairs(allies) do
			if a.cc then
				if not self_sil and not channeling then
					for i = 1, #rd.DISPEL_SPELLS do
						local ab = rd.find_spell(spells, rd.DISPEL_SPELLS[i])
						if ab and rd.cast_spell_on(hero, ab, a.npc, nil, a.d, tag, push, true) then
							log("reactive", "ally_dispel_spell", Ability.GetName(ab), string.format("d=%.0f", a.d))
							return true
						end
					end
				end
				if allow_items and inv and not self_muted then
					if rd.try_item_ally(hero, inv, "item_lotus_orb", a, t, mana, tag, push, "ally_dispel") then return true end
					if rd.try_item_ally(hero, inv, "item_disperser", a, t, mana, tag, push, "ally_dispel") then return true end
				end
			end
		end
	end

	if self_panic then
		local reason = string.format("self_panic hp=%.2f b=%.2f ttk=%.1f adj=%d", self_hp, self_burst, self_ttk, adj_threat)
		if allow_items and inv and not self_muted then
			if rd.try_item_self(hero, inv, "item_faerie_fire", t, mana, tag, push, reason) then return true end
			if rd.try_item_self(hero, inv, "item_greater_faerie_fire", t, mana, tag, push, reason) then return true end
			local wand_min = (self_hp < 0.22) and 3 or 5
			if rd.try_item_self(hero, inv, "item_magic_wand", t, mana, tag, push, reason, wand_min) then return true end
			if rd.try_item_self(hero, inv, "item_holy_locket", t, mana, tag, push, reason, wand_min) then return true end
			if rd.try_item_self(hero, inv, "item_magic_stick", t, mana, tag, push, reason, wand_min) then return true end
			if rd.try_item_self(hero, inv, "item_dark_carnival_health_potion", t, mana, tag, push, reason) then return true end
			if self_hp < 0.32 or self_ttk < 1.2 then
				if rd.try_item_self(hero, inv, "item_cheese", t, mana, tag, push, reason) then return true end
				if rd.try_item_self(hero, inv, "item_royale_with_cheese", t, mana, tag, push, reason) then return true end
			end
			if (self_only or tag ~= "dc_selfplay") and inv.item_satanic and enemies_950 > 0 and not self_disarm and not NPC.HasModifier(hero, "modifier_item_satanic_unholy")
				and fight.can_heal(hero) and fight.can_drain(hero, units) then
				if rd.try_item_self(hero, inv, "item_satanic", t, mana, tag, push, reason) then return true end
			end
			if enemies_950 > 0 and not NPC.HasModifier(hero, "modifier_item_bloodstone_active") and fight.need_bloodstone(hero, units) then
				if rd.try_item_self(hero, inv, "item_bloodstone", t, mana, tag, push, reason) then return true end
			end
			if not magic_imm and (self_hp < 0.40 or self_burst >= 0.20 or self_ttk < 1.5) then
				if rd.try_item_self(hero, inv, "item_black_king_bar", t, mana, tag, push, reason) then return true end
			end
		end
		if not self_sil then
			for i = 1, #rd.SELF_SAVE_SPELLS do
				local kw = rd.SELF_SAVE_SPELLS[i]
				local ok_kw = true
				if kw == "blade_fury" and magic_imm then ok_kw = false
				elseif kw == "cold_embrace" and not (self_hp < 0.28 or self_ttk < 0.9) then ok_kw = false
				elseif kw == "snakekiss" and self_hp >= 0.30 and NPC.HasModifier(hero, "modifier_item_bloodstone_active") then ok_kw = false end
				if ok_kw then
					local ab = rd.find_spell(spells, kw)
					if ab and rd.cast_spell_on(hero, ab, hero, nil, 0, tag, push) then
						local anm = Ability.GetName(ab)
						log("reactive", reason, anm)
						if rd.shared and rd.shared.think_log then
							rd.shared.think_log("SAVE", "sp:" .. anm, string.format("60Hz Сейв-скилл %s | %s", anm, tostring(reason)), 1.0)
						end
						return true
					end
				end
			end
			if mana_frac >= 0.12 then
				local voodoo = rd.find_spell(spells, "voodoo_restoration")
				if voodoo and Ability.GetLevel(voodoo) > 0 and not Ability.GetToggleState(voodoo) then
					local last_v = sent[Entity.GetIndex(voodoo)]
					if not last_v or t - last_v >= 0.5 then
						Ability.Toggle(voodoo, false, push, true, tag)
						mark(voodoo)
						log("reactive", reason, Ability.GetName(voodoo))
						return true
					end
				end
			end
		end
		if allow_items and inv and not self_muted then
			if tag ~= "dc_selfplay" and rd.try_item_self(hero, inv, "item_crimson_guard", t, mana, tag, push, reason) then return true end
			if tag ~= "dc_selfplay" and rd.try_item_self(hero, inv, "item_pipe", t, mana, tag, push, reason) then return true end
			if rd.try_item_self(hero, inv, "item_guardian_greaves", t, mana, tag, push, reason) then return true end
			if rd.try_item_self(hero, inv, "item_mekansm", t, mana, tag, push, reason) then return true end
			if rd.try_item_self(hero, inv, "item_caduceus", t, mana, tag, push, reason) then return true end
			if self_hp < 0.34 or self_ttk < 1.2 or self_burst >= 0.22 then
				if not self_only and rd.shukuchi_ready(hero, inv["item_dark_carnival_souvenir_activator"], t) then
					if rd.try_item_self(hero, inv, "item_dark_carnival_souvenir_activator", t, mana, tag, push, reason .. " shukuchi") then return true end
				end
				if not self_only and rd.try_item_self(hero, inv, "item_dc_force_boots", t, mana, tag, push, reason) then return true end
				if not self_only and rd.try_item_self(hero, inv, "item_force_boots", t, mana, tag, push, reason) then return true end
				if not magic_imm and not atk_imm then
					if rd.try_item_self(hero, inv, "item_ghost", t, mana, tag, push, reason) then return true end
				end
				if not untarget then
					if rd.try_item_self(hero, inv, "item_book_of_shadows", t, mana, tag, push, reason) then return true end
				end
				if not self_only and (self_hp < 0.30 or self_ttk < 1.0) then
					if rd.try_item_self(hero, inv, "item_wind_waker", t, mana, tag, push, reason) then return true end
				end
			end
		end
	end

	if ally_need_save then
		table.sort(allies, function(a, b) return (a.hp - a.burst * 0.5) < (b.hp - b.burst * 0.5) end)
		local top_a = nil
		for i = 1, #allies do
			if allies[i].panic and (enemies_950 > 0 or allies[i].burst >= 0.22) then
				top_a = allies[i]
				break
			end
		end
		if top_a then
			local treason = string.format("team_save ally_hp=%.2f b=%.2f d=%.0f", top_a.hp, top_a.burst, top_a.d)
			if allow_items and inv and not self_muted then
				if tag ~= "dc_selfplay" and rd.try_item_self(hero, inv, "item_crimson_guard", t, mana, tag, push, treason) then return true end
				if tag ~= "dc_selfplay" and rd.try_item_self(hero, inv, "item_pipe", t, mana, tag, push, treason) then return true end
				if rd.try_item_self(hero, inv, "item_guardian_greaves", t, mana, tag, push, treason) then return true end
				if rd.try_item_self(hero, inv, "item_mekansm", t, mana, tag, push, treason) then return true end
				if top_a.d <= 1000 and rd.try_item_self(hero, inv, "item_caduceus", t, mana, tag, push, treason) then return true end
			end
			if not self_sil then
				for _, a in ipairs(allies) do
					if a.panic and (enemies_950 > 0 or a.burst >= 0.22) then
						for i = 1, #rd.TEAM_SAVE_SPELLS do
							local kw = rd.TEAM_SAVE_SPELLS[i]
							local ab = rd.find_spell(spells, kw)
							if ab then
								if kw == "voodoo_restoration" then
									if a.d <= 650 and mana_frac >= 0.12 and Ability.GetLevel(ab) > 0 and not Ability.GetToggleState(ab) then
										local last_v = sent[Entity.GetIndex(ab)]
										if not last_v or t - last_v >= 0.5 then
											Ability.Toggle(ab, false, push, true, tag)
											mark(ab)
											log("reactive", treason, Ability.GetName(ab))
											return true
										end
									end
								elseif kw == "solar_guardian" then
									if not channeling and self_hp > 0.35 and not (rd.shared and (rd.shared.dc_dodger_pending or rd.shared.in_airlock)) and not (opts and opts.minigame) and (not opts or not opts.enabled or opts.enabled(ab)) and fight.solar_guardian(hero, ab, {hero = hero, tag = tag, push = push, units = units, hp = self_hp, danger_fn = rd.shared and rd.shared.danger_at}, a) then
										log("reactive", treason, Ability.GetName(ab))
										return true
									end
								elseif kw == "cold_embrace" then
									if (a.hp < 0.32 or a.burst >= 0.26) and rd.cast_spell_on(hero, ab, a.npc, nil, a.d, tag, push) then
										log("reactive", treason, Ability.GetName(ab))
										return true
									end
								elseif kw == "guardian_angel" then
									if rd.cast_spell_on(hero, ab, a.npc, 1150, a.d, tag, push) then
										log("reactive", treason, Ability.GetName(ab))
										return true
									end
								elseif not ((kw == "shallow_grave" or kw == "false_promise") and fight.save_protected(a.npc)) then
									if rd.cast_spell_on(hero, ab, a.npc, nil, a.d, tag, push) then
										log("reactive", treason, Ability.GetName(ab))
										return true
									end
								end
							end
						end
					end
				end
			end
			if allow_items and inv and not self_muted then
				for _, a in ipairs(allies) do
					if a.panic and (enemies_950 > 0 or a.burst >= 0.22) then
						if a.hp < 0.26 and not NPC.HasState(a.npc, UNTARGETABLE) then
							if rd.try_item_ally(hero, inv, "item_book_of_shadows", a, t, mana, tag, push, treason) then return true end
						end
						if rd.try_item_ally(hero, inv, "item_glimmer_cape", a, t, mana, tag, push, treason) then return true end
						if rd.try_item_ally(hero, inv, "item_pavise", a, t, mana, tag, push, treason) then return true end
						if rd.try_item_ally(hero, inv, "item_solar_crest", a, t, mana, tag, push, treason) then return true end
					end
				end
			end
		end
	end

	return false
end

do
	local prev_reset = fight._reset_brains
	fight._reset_brains = function()
		if prev_reset then prev_reset() end
		rd.reset()
	end
end

do
local B_VECTOR = (Enum and Enum.AbilityBehavior and Enum.AbilityBehavior.DOTA_ABILITY_BEHAVIOR_VECTOR_TARGETING) or 1073741824
local B_AUTOCAST = (Enum and Enum.AbilityBehavior and Enum.AbilityBehavior.DOTA_ABILITY_BEHAVIOR_AUTOCAST) or 4096
local TEAM_FRIENDLY_BIT = 1
