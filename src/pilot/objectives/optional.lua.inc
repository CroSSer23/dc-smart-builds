local function optional_step(hero)
	if not optional_safe(hero) then return false end
	local pos = Entity.GetAbsOrigin(hero)
	if carrying_crystal(hero) then
		run.had_crystal_at = now()
		local vip = crystal_vip(hero)
		if vip and Entities.Contains(vip) then
			local vpos = Entity.GetAbsOrigin(vip)
			local vd = (vpos - pos):Length2D()
			if ui.items:Get() and vd > 260 then
				local mana_now = NPC.GetMana(hero)
				for _, spd_name in ipairs({"item_phase_boots", "item_dc_boots_of_bearing", "item_boots_of_bearing", "item_ancient_janggo", "item_dc_mistwoods_striders"}) do
					local sb = NPC.GetItem(hero, spd_name, true)
					if sb and not (Ability.IsPassive and Ability.IsPassive(sb)) and Ability.IsCastable(sb, mana_now) then
						Ability.CastNoTarget(sb, false, ext.enabled(), true, TAG)
						break
					end
				end
			end
			if vd > 190 then
				objective_walk(hero, vpos, 110, {smooth_walk = true, min_smooth_hp = 0.24, max_cp = 0.06, pull = 3.2})
			else
				move_to(vpos, false)
			end
			set_task("optional", "crystal")
			return true
		end
		return false
	end
	if not TEAM.optional_group_ok(hero, pos) then return false end
	local inv_state = Enum.ModifierState and Enum.ModifierState.MODIFIER_STATE_INVULNERABLE or 8
	local cage = closest(hero, alive_named(OPT .. "rescue_prison"), function(npc)
		return NPC.HasState(npc, inv_state) or NPC.HasModifier(npc, "modifier_dark_carnival_teleport_then_delete")
	end)
	if cage then
		local bnpc, _, binv = spot.find_any_boss(hero, pos)
		if bnpc and not binv and hp_frac(hero) >= 0.35 and hp_frac(bnpc) <= 0.4 then
			cage = nil
		end
	end
	if cage then
		set_task("optional", "rescue")
		local cpos = Entity.GetAbsOrigin(cage)
		local cd = (cpos - pos):Length2D()
		local ar = math.max(150, NPC.GetAttackRange(hero) or 150)
		if cd > ar + 140 then
			objective_walk(hero, cpos, math.max(120, ar - 40))
		else
			if ui.fight:Get() and fight_step then
				local near_m = fight.enemies(hero, pos, 560)
				if #near_m > 0 then
					pcall(fight_step, hero, near_m, true, true, {kiting = false, max_cp = 0.25})
				end
			end
			attack(cage)
		end
		return true
	end
	local outposts = alive_named(OPT .. "channel_outpost")
	if #outposts == 0 then
		for _, npc in ipairs(fight.world()) do
			if Entities.Contains(npc) and Entity.IsAlive(npc) and not Entity.IsDormant(npc) and not NPC.IsHero(npc) then
				local nm = (NPC.GetUnitName(npc) or ""):lower()
				if nm:find("npc_dota_watch_tower", 1, true) or nm:find("watch_tower", 1, true) then
				elseif (nm:find("dark_carnival", 1, true) and nm:find("outpost", 1, true))
					or nm:find("outpost", 1, true) then
					outposts[#outposts + 1] = npc
				end
			end
		end
	end
	if #outposts > 0 and run.outposts_cleared ~= (run.encounter or "") .. "@" .. tostring(run.stage_start_at) then
		local all_ops_done = true
		for _, op in ipairs(outposts) do
			if not outpost_done(op) then all_ops_done = false break end
		end
		if all_ops_done and run.channel_wait then
			run.channel_wait = nil
			__reset_pchan(1.0)
			log("outpost: all done -> drop channel wait")
		end
		if not all_ops_done and __hero_channel_like(hero) then
			local hp_ch_now = hp_frac(hero)
			local foes_now = ui.fight:Get() and fight.enemies(hero, pos, 520) or {}
			if hp_ch_now <= 0.32 or #foes_now >= 10 or (#foes_now >= 6 and hp_ch_now <= 0.62) then
				__reset_pchan()
				run.channel_wait = nil
				run.outpost_abort_at = now()
				local cx, cy = 0, 0
				for _, f in ipairs(foes_now) do cx = cx + f.x; cy = cy + f.y end
				local away = pos
				if #foes_now > 0 then
					cx, cy = cx / #foes_now, cy / #foes_now
					local ang = math.atan(pos.y - cy, pos.x - cx)
					away = Vector(pos.x + math.cos(ang) * 750, pos.y + math.sin(ang) * 750, pos.z)
				end
				log("outpost: abort channel, retreat", string.format("hp=%.2f foes=%d", hp_ch_now, #foes_now))
				set_task("retreat")
				move_to(away, false)
				return true
			end
			if run.channel_wait then
				run.channel_wait.was_chan = true
				run.channel_wait.chan_start = run.channel_wait.chan_start or now()
			end
			set_task("optional", "channel")
			return true
		end
		if run.channel_wait and run.channel_wait.was_chan and run.channel_wait.npc then
			local cw_prev = run.channel_wait
			local chan_dur = now() - (cw_prev.chan_start or now())
			run.channel_wait = nil
			if __reset_pchan then __reset_pchan() end
			local cp_ok = Entities.Contains(cw_prev.npc)
			if cp_ok then
				log("outpost: channel end", string.format("idx=%d dur=%.1f done=%s mod=%s", Entity.GetIndex(cw_prev.npc), chan_dur,
					tostring(outpost_done(cw_prev.npc)), tostring(NPC.HasModifier(cw_prev.npc, "modifier_dark_carnival_channel_outpost_complete"))))
			end
			if chan_dur >= 2.2 and not NPC.IsStunned(hero) then
				run.obj_done = run.obj_done or {}
				run.obj_done[cw_prev.npc] = true
				if cp_ok then log("outpost: done via chan", string.format("idx=%d dur=%.1f", Entity.GetIndex(cw_prev.npc), chan_dur)) end
			end
		end
		local spell = shared.hero_spell(hero, "ability_dark_carnival_channel_outpost")
			or shared.hero_spell(hero, "ability_capture")
		local op_done = outpost_done
		local party_on = not ui.party_roles or ui.party_roles:Get()
		local inc_ops = {}
		for _, op in ipairs(outposts) do
			if not op_done(op) then inc_ops[#inc_ops + 1] = op end
		end
		local free = nil
		for _, op in ipairs(inc_ops) do
			if op == run.op_target then free = op end
		end
		local near_empty = closest(hero, inc_ops, function(npc) return held(npc, 260, hero) end)
		if free then
		elseif near_empty and (Entity.GetAbsOrigin(near_empty) - pos):Length2D() <= 480 then
			free = near_empty
		elseif party_on and #inc_ops > 0 then
			local my_op = spot.assign_pads(hero, inc_ops, 200, 2600)
			if my_op then
				free = my_op
			else
				if near_empty then
					free = near_empty
				else
					local g_op = closest(hero, inc_ops)
					if g_op then
						return spot.guard_perimeter(hero, Entity.GetAbsOrigin(g_op), 210, 460, "guard")
					end
				end
			end
		else
			free = closest(hero, inc_ops, function(npc) return held(npc, 200, hero) end) or closest(hero, inc_ops)
		end
		if free then
			run.op_target = free
			local fpos = Entity.GetAbsOrigin(free)
			local d = (fpos - pos):Length2D()
			local t_now = now()
			local hp_ch = hp_frac(hero)
			local cw = run.channel_wait
			if cw and cw.npc == free and cw.hp0 and not NPC.IsChannellingAbility(hero)
				and Entity.GetHealth(hero) < math.min(cw.hp0 - 0.12 * cw.maxhp, 0.52 * cw.maxhp) then
				run.channel_wait, cw = nil, nil
				local foes_h = ui.fight:Get() and fight.enemies(hero, pos, 900) or {}
				log("outpost: under fire, no channel", #foes_h)
				if #foes_h > 0 then
					combat_step(hero, foes_h, nil, 1.2, fpos)
					set_task("optional", "outpost_clear")
					return true
				end
			end
			if cw and cw.npc == free and t_now < cw.until_t and d <= 480 and hp_ch >= 0.28 then
				set_task("optional", "channel")
				return true
			end
			if d > 380 then
				objective_walk(hero, fpos, 260, {smooth_walk = true})
				set_task("optional", "channel")
				return true
			end
			local near_mobs = ui.fight:Get() and fight.enemies(hero, fpos, 650) or {}
			local oc = run.op_clear
			if #near_mobs == 0 or not oc or oc.npc ~= free then
				oc = {npc = free, t = t_now}
				run.op_clear = oc
			end
			if #near_mobs > 0 and t_now - oc.t < 8 then
				run.channel_wait = nil
				combat_step(hero, near_mobs, nil, 1.2, fpos)
				set_task("optional", "outpost_clear")
				return true
			end
			local can_spell = spell ~= nil and Ability.IsCastable(spell, NPC.GetMana(hero))
			if d > 165 and not (can_spell and d <= 220) and not stalled(pos, fpos, 1.8) then
				move_to(fpos, false)
				run.channel_wait = {npc = free, until_t = t_now + 0.45}
				set_task("optional", "channel")
				return true
			end
			run.op_tries = run.op_tries or {}
			local tries = (run.op_tries[free] or 0) + 1
			run.op_tries[free] = tries
			local op_idx = Entity.GetIndex(free)
			if tries >= 7 then
				run.obj_done = run.obj_done or {}
				run.obj_done[free] = true
				run.channel_wait = nil
				Log.Write(string.format("[SelfPlay] outpost: %d попыток без сигнала завершения — считаем захваченным, идём дальше", tries - 1))
				log("outpost: done via tries", string.format("idx=%d", op_idx))
				set_task("optional", "outpost")
				return true
			end
			run.last_move = nil
			local mode_lbl = "interact43"
			if tries == 1 or tries == 5 then
				if not order_interact(free) then
					order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, free, nil, nil, true)
					mode_lbl = "attack_fb"
				end
			elseif (tries == 2 or tries == 6) and can_spell then
				Ability.CastTarget(spell, free, false, ext.enabled(), true, TAG)
				mode_lbl = Ability.GetName(spell) or "cast_capture"
			elseif tries == 2 or tries == 4 then
				if tries == 4 and d > 105 then move_to(fpos, false) end
				order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, free, nil, nil, true)
				mode_lbl = "attack"
			else
				order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_TARGET, free, nil, nil, true)
				mode_lbl = "move_target"
			end
			log("channel: outpost", mode_lbl, string.format("idx=%d d=%.0f try=%d", op_idx, d, tries))
			run.channel_wait = {npc = free, until_t = t_now + 1.6, hp0 = Entity.GetHealth(hero), maxhp = math.max(1, Entity.GetMaxHealth(hero))}
			set_task("optional", "channel")
			return true
		end
	end
