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
					if sb and not (Ability.IsPassive and Ability.IsPassive(sb)) and Ability.IsCastable(sb, mana_now) and not fight.item_buff_active(hero, sb) then
						Ability.CastNoTarget(sb, false, ext.enabled(), true, TAG)
						break
					end
				end
			end
			if vd > 190 then
				objective_walk(hero, vpos, 110, {smooth_walk = true, min_smooth_hp = 0.24, max_cp = 0.06, pull = 2.2})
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
	if #outposts > 0 and not run.outposts_cleared then
		local all_ops_done = true
		for _, op in ipairs(outposts) do
			if not outpost_done(op) then all_ops_done = false break end
		end
		if all_ops_done then
			run.channel_wait = nil
			__reset_pchan(4)
		end
		if not all_ops_done and __hero_channel_like(hero) then
			local unsafe, hp_ch_now, foes_now = plates.interact.channel_unsafe(hero, pos)
			if unsafe then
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
			set_task("optional", "channel")
			return true
		end
		local op_done = outpost_done
		local party_on = not ui.party_roles or ui.party_roles:Get()
		local inc_ops = {}
		for _, op in ipairs(outposts) do
			if not op_done(op) and not plates.interact.deferred(op)
				and not (Enum.ModifierState.MODIFIER_STATE_UNSELECTABLE and NPC.HasState(op, Enum.ModifierState.MODIFIER_STATE_UNSELECTABLE))
				and not NPC.HasState(op, Enum.ModifierState.MODIFIER_STATE_OUT_OF_GAME) then inc_ops[#inc_ops + 1] = op end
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
		if free and held(free, 300, hero, 2) then
			local spare = closest(hero, inc_ops, function(npc) return npc == free or held(npc, 300, hero, 2) end)
			if not spare then
				run.op_target = nil
				return spot.guard_perimeter(hero, Entity.GetAbsOrigin(free), 210, 460, "guard")
			end
			free = spare
		end
		if free then
			run.op_target = free
			local fpos = Entity.GetAbsOrigin(free)
			if (fpos - pos):Length2D() > 200 then
				objective_walk(hero, fpos, 125, {smooth_walk = true})
				set_task("optional", "channel")
				return true
			end
			return plates.interact.begin(hero, free, "outpost")
		end
	end
