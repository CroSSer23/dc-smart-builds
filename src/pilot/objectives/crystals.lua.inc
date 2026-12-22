	local all_crystals = {}
	for _, npc in ipairs(alive_named(OPT .. "retrieval_object")) do
		if not NPC.HasModifier(npc, "modifier_dark_carnival_teleport_then_delete") then
			all_crystals[#all_crystals + 1] = npc
		end
	end
	if #all_crystals > 0 then
		local t_cr = now()
		if run.crystal_click_t and run.crystal_click_t > t_cr + 10 then run.crystal_click_t = 0 end
		if run.crystal_yield_until and run.crystal_yield_until > t_cr + 20 then run.crystal_yield_until = nil end
		if run.had_crystal_at and run.had_crystal_at > t_cr + 10 then run.had_crystal_at = nil end
		local carriers = ally_crystal_carriers(hero)
		if run.had_crystal_at and t_cr - run.had_crystal_at < 6.0 and #carriers > 0 then
			run.crystal_yield_until = t_cr + 6.5
		end
		local function crystal_taken_by_ally(npc)
			local cp = Entity.GetAbsOrigin(npc)
			for _, a in ipairs(carriers) do
				if (Entity.GetAbsOrigin(a) - cp):Length2D() <= 280 then return true end
			end
			for _, m in ipairs(NPC.GetModifiers(npc) or {}) do
				local mn = (Modifier.GetName(m) or ""):lower()
				if mn:find("carrier", 1, true) or mn:find("carried", 1, true)
					or mn:find("attached", 1, true) or mn:find("picked_up", 1, true) then
					return true
				end
			end
			return false
		end
		local free_crystals = {}
		if #carriers < #all_crystals then
			for _, npc in ipairs(all_crystals) do
				if not crystal_taken_by_ally(npc) then
					free_crystals[#free_crystals + 1] = npc
				end
			end
		end
		if #free_crystals > 0 and (not run.crystal_yield_until or t_cr >= run.crystal_yield_until or #carriers == 0) then
			local cwt = run.crystal_wait
			local paused_c = (ui.ported_extra == nil or ui.ported_extra:Get()) and cwt and cwt.room == run.encounter and t_cr >= cwt.at and t_cr < cwt.until_t
			local vip_c, exit_c = crystal_vip(hero), exit_spot(hero)
			local dest_c = vip_c and Entity.GetAbsOrigin(vip_c)
			local left_c, hp_c = phase_left(), hp_frac(hero)
			local foes_c = fight.enemies(hero, pos, 1020)
			local lim_c = engage_limit(hero, hp_c)
			local speed_c, reserve_c = ext.crystal_budget(hero, t_cr, left_c, NPC.GetMoveSpeed(hero))
			local why_c
			local function bad_route(npc)
				if not (ui.ported_extra == nil or ui.ported_extra:Get()) then return false end
				local ok, why = ext.crystal_route(pos, Entity.GetAbsOrigin(npc), dest_c, exit_c, left_c, speed_c, hp_c, foes_c, lim_c, reserve_c)
				if not ok and why_c ~= "clock" then why_c = why end
				return not ok
			end
			local crystal = not paused_c and (closest(hero, free_crystals, function(npc)
				if #free_crystals > 1 and held(npc, 145, hero) and (Entity.GetAbsOrigin(npc) - pos):Length2D() > 240 then
					return true
				end
				return bad_route(npc)
			end) or closest(hero, free_crystals, bad_route))
			if not crystal and not paused_c and why_c and (ui.ported_extra == nil or ui.ported_extra:Get()) then ext.pause_crystal(t_cr, why_c, speed_c) end
			if crystal and run.crystal_budget then run.crystal_budget.cap = nil end
			if crystal then
				set_task("optional", "crystal")
				local crp = Entity.GetAbsOrigin(crystal)
				local crd = (crp - pos):Length2D()
				if crd > 210 then
					objective_walk(hero, crp, 155, {smooth_walk = true, min_smooth_hp = 0.30, max_cp = 0.08, pull = 1.95})
				elseif t_cr >= (run.crystal_click_t or 0) then
					run.crystal_click_t = t_cr + 0.75
					talk_to(crystal)
				end
				return true
			end
		end
	end
	local buttons = alive_named(OPT .. "press_button")
	if #buttons > 0 then
		local active_btns = {}
		for _, b in ipairs(buttons) do
			if not NPC.HasModifier(b, "modifier_dark_carnival_teleport_then_delete") then
				active_btns[#active_btns + 1] = b
			end
		end
		if #active_btns > 0 then
			local party_on = not ui.party_roles or ui.party_roles:Get()
			if party_on then
				local my_btn = spot.assign_pads(hero, active_btns, 118, 2800)
				if my_btn and held(my_btn, 92, hero) then
					my_btn = closest(hero, active_btns, function(b) return held(b, 92, hero) end)
				end
				if my_btn then
					objective_walk(hero, Entity.GetAbsOrigin(my_btn), 24, {circle_hold = true, hold_r = 28, center_r = 14, exact_pad = true})
					set_task("optional", "button")
					return true
				end
				local g_btn = closest(hero, active_btns)
				if g_btn then
					return spot.guard_perimeter(hero, Entity.GetAbsOrigin(g_btn), 210, 430, "guard")
				end
			else
				local staying_btn = closest(hero, active_btns, function(npc)
					return (Entity.GetAbsOrigin(npc) - pos):Length2D() > 110 or held(npc, 120, hero)
				end)
				local free_btn = staying_btn or closest(hero, active_btns, function(npc)
					return held(npc, 120, hero)
				end)
				if free_btn then
					objective_walk(hero, Entity.GetAbsOrigin(free_btn), 24, {circle_hold = true, hold_r = 28, center_r = 14, exact_pad = true})
					set_task("optional", "button")
					return true
				end
			end
		end
	end
	local function pt_done(npc)
		if NPC.HasModifier(npc, "modifier_dark_carnival_teleport_then_delete") then return true end
		if NPC.HasModifier(npc, "modifier_dark_carnival_capture_point_complete") then return true end
		for mi = 0, 10 do
			local m = NPC.GetModifierByIndex(npc, mi)
			if not m then break end
			local mn = (Modifier.GetName(m) or ""):lower()
			if mn:find("complete", 1, true) or mn:find("captured", 1, true) then return true end
		end
		return false
	end
	local def_pt = closest(hero, alive_named(OPT .. "defend_vip"), pt_done)
	if def_pt then
		local dp = Entity.GetAbsOrigin(def_pt)
		local role = spot.ring_role(hero, dp, 225)
		if role == "peel" then
			local pe = ui.fight:Get() and fight.enemies(hero, pos, 950) or {}
			if #pe > 0 then
				combat_step(hero, pe, dp, 1.4)
			else
				objective_walk(hero, dp, 210, {circle_hold = true, hold_r = 225, center_r = 95})
			end
			set_task("optional", "peel")
			return true
		elseif role == "guard" then
			return spot.guard_perimeter(hero, dp, 280, 560, "guard")
		end
		local de = ui.fight:Get() and fight.enemies(hero, dp, 900) or {}
		if #de > 0 and hp_frac(hero) >= 0.35 then
			combat_step(hero, de, dp, 1.2)
		else
			objective_walk(hero, dp, 210, {circle_hold = true, hold_r = 225, center_r = 95})
		end
		set_task("optional", "defend")
		return true
	end
