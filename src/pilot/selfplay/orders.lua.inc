function ext.remember_walk(pos, attack, t, duration)
	run.last_move = {pos = pos, attack = attack, until_t = t + duration, sent_t = t, stamped = true,
		task = run.task, room = run.encounter, stage = run.stage_start_at, revive = run.revived}
	shared.goal = {x = pos.x, y = pos.y, until_t = t + 2}
end

function ext.same_walk(last)
	if not last.stamped then return true end
	local at = last.sent_t or 0
	return last.task == run.task and last.room == run.encounter and last.stage == run.stage_start_at
		and last.revive == run.revived and at >= (run.manual_until or -1)
		and at >= (shared.dodge_until or -1) and at >= (run.hazard_hold or -1)
end

function ext.rune_class(e)
	if not (e and Entities.Contains(e)) or Entity.IsDormant(e) then return end
	local cn = Entity.GetClassName(e)
	if cn == "C_DOTA_Item_Rune" or cn == "CDOTA_Item_Rune" then return cn end
end

local function order(kind, target, pos, ability, skip_clip)
	local hero, player = hero_and_player()
	if not hero or not player or (shared.player_driving and shared.player_driving(hero)) then return false end
	local rune_class
	if kind == ORDER.DOTA_UNIT_ORDER_PICKUP_RUNE then
		rune_class = ext.rune_class(target)
		if not rune_class then return false end
	end
	local t = now()
	local mode = ext.mode()
	local cb = mode ~= 2
	if kind == ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET and not skip_clip then
		if not ext.attackable(target) then
			run.recent_dispatch = nil
			if run.swing and run.swing.target == target then run.swing = nil end
			run.next_order = t + 0.03
			return false
		end
		if ext.swing_unsafe(hero, target) then
			run.next_order = t + 0.05
			return false
		end
	end
	if not skip_clip and not ability and ui.ported_extra:Get() and ext.can_keep(hero, t, kind, target, pos) then return "kept" end
	run.recent_dispatch = nil
	local redirected = false
	local requested, original = pos, target
	local from = Entity.GetAbsOrigin(hero)
	if run._dodger and shared.dc_dodger_native_active and not skip_clip and run.encounter ~= "bonus_tight_rope" and ext.custom()
		and (kind == ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION or kind == ORDER.DOTA_UNIT_ORDER_ATTACK_MOVE or (kind == ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET and target)) then
		local active = run.redirect_move
		if active and (active.hero ~= hero or active.task ~= run.task or active.target ~= target
			or active.room ~= run.encounter or t < active.at or t - active.at >= 0.33
			or shared.dc_dodger_pending or t < (shared.dodge_until or 0)) then active = nil end
		local act, np = run._dodger.filter_order(hero, kind, target, pos, run._dctx and run._dctx.diff or 3, run._dctx, active)
		if act == "reuse" and active then
			run.next_order = t + 0.045
			return true, active.pos, true
		elseif act == "block" then
			local hold = NPC.IsRunning(hero) and t >= (run.hazard_hold or 0)
			local why = run._dodger.why or "danger"
			if shared.journal ~= false and (why ~= run.fb_why or t >= (run.fb_at or 0)) then
				run.fb_why, run.fb_at = why, t + 1
				log("filter_block", why, run.task or "", hold and "hold" or "-")
			end
			if hold then
				run.hazard_hold = t + 0.15
				pcall(Player.PrepareUnitOrders, player, ORDER.DOTA_UNIT_ORDER_HOLD_POSITION, nil, Vector(0, 0, 0), nil, ISSUER, hero, false, false, cb, true, TAG)
			end
			run.last_move, run.redirect_move, shared.goal = nil, nil, nil
			run.next_order = t + 0.06
			return false
		elseif act == "redirect" and np then
			redirected = true
			kind, target, pos, skip_clip = ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, np, true
		end
	end
	if cb and ext.block_orders[kind] then
		ext.sent_pending = true
		ext.sent_confirmed = false
		ext.sent_at = t
		ext.sent_kind = kind
	else
		ext.sent_pending = false
	end
	if kind == ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION or kind == ORDER.DOTA_UNIT_ORDER_ATTACK_MOVE then
		ext.last_cmd = pos and {hero = hero, id = TAG, kind = kind, pos = Vector(pos.x, pos.y, pos.z or 0), t = t} or nil
	elseif kind == ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET and target then
		ext.last_cmd = {hero = hero, id = TAG, kind = kind, target = target, t = t}
		run.atk_order_t = t
	else
		ext.last_cmd = nil
	end
	local ok_po, accepted = pcall(Player.PrepareUnitOrders, player, kind, target, pos or Vector(0, 0, 0), ability, ISSUER, hero, false, false, cb, true, TAG)
	if not ok_po or accepted == false then
		ext.sent_pending, ext.last_cmd = false, nil
		run.next_order = t + 0.05
		return false
	end
	run.redirect_move = redirected and from and {at = t, pos = pos, hero = hero, start = from, task = run.task,
		room = run.encounter, target = original, requested = requested} or nil
	local ok_nm, nm = pcall(function()
		if rune_class then return rune_class end
		if not target then return "" end
		if Entity.GetClassName and NPC.GetUnitName == nil then return Entity.GetClassName(target) or "" end
		local ok1, n1 = pcall(NPC.GetUnitName, target)
		if ok1 and type(n1) == "string" and n1 ~= "" then return n1 end
		local ok2, n2 = pcall(function() return Entity.GetClassName and Entity.GetClassName(target) or "entity" end)
		return (ok2 and n2) or "entity"
	end)
	local ok_ab, ab_n = pcall(function() return ability and Ability.GetName(ability) or "" end)
	local ok_hp, hpos = pcall(Entity.GetAbsOrigin, hero)
	local o_txt = tostring(kind) .. " " .. tostring((ok_nm and nm) or "") .. " " .. (pos and string.format("%.0f,%.0f", pos.x, pos.y) or "") .. " " .. tostring((ok_ab and ab_n) or "")
		.. ((kind == ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION and ok_hp and hpos) and string.format(" @%.0f,%.0f", hpos.x, hpos.y) or "")
	local o_t = now()
	if o_txt ~= run.j_order or o_t >= (run.j_order_t or 0) + 2 then
		run.j_order, run.j_order_t = o_txt, o_t
		log("order", o_txt)
	end
	if not skip_clip and not ability and (kind == ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET or (kind == ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION and ext.PURSUIT[run.task]))
		and not shared.dc_dodger_pending and not shared.dc_spotlight_active and t >= (shared.dodge_until or 0) then
		run.recent_dispatch = {hero = hero, at = t, kind = kind, room = run.encounter, task = run.task, pos = pos, target = target, stage = run.stage_start_at, revive = run.revived}
	end
	if kind == ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET and target and not skip_clip then
		fight.summon_focus = {npc = target, time = t}
	end
	run.next_order = now() + 0.15
	run.last_order_t = now()
	if redirected then
		run.swing, run.mv, run.spot = nil, nil, nil
		ext.remember_walk(pos, false, t, 0.24)
	end
	return true, pos, redirected
end

local function move_to(pos, attack_move, skip_clip)
	run.mv = nil
	local hero = Heroes.GetLocal()
	if not hero then return end
	local t = now()
	if t < (shared.dodge_until or 0) or t < (shared.cog_until or 0) then return end
	local origin = Entity.GetAbsOrigin(hero)
	if t < (run.exit_push_ban or 0) and run.exit_blocked_goal and (pos - run.exit_blocked_goal):Length2D() < 48 then
		pos = run.exit_redirect(origin, run.exit_blocked_goal)
		if not pos then return end
	end
	if (origin - pos):Length2D() < 40 and not run.backstage_since then return end
	local last = run.last_move
	attack_move = attack_move == true
	if last and last.pos and ext.same_walk(last) and last.attack == attack_move and (last.pos - pos):Length2D() < 60 and t < (last.until_t or 0) then
		if NPC.IsRunning(hero) then return end
		if NPC.IsStunned(hero) and last.sent_t and t >= last.sent_t and t < last.sent_t + 0.45 then return end
	end
	local issued, actual, redirected = order(attack_move and ORDER.DOTA_UNIT_ORDER_ATTACK_MOVE or ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, pos, nil, skip_clip)
	if issued ~= true or redirected then return end
	ext.remember_walk(actual or pos, attack_move, t, 1.5)
end

local path_length

