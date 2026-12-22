function ext.tick_session()
	local rt = os.clock()
	if rt < (ext.sess_next_tick or 0) then return end
	ext.sess_next_tick = rt + 1.0

	local in_game = Engine and Engine.IsInGame and Engine.IsInGame()
	if in_game then
		if in_mode() then ext.sess_was_dc = true end
		ext.sess_reconn_tries, ext.sess_idle_since, ext.sess_leave_since = 0, nil, nil
		if not (in_mode() and ui.enable:Get() and run.on) then
			ext.leave_countdown_at, ext.sess_want_leave = nil, false
		elseif (ext.sess_safe or ext.leave_countdown_at) and ext.check_auto_leave(nil, now()) then
			ext.set_session_status(S.sess.leaving)
			return
		end
		if ext.check_connection(rt) then return end
		ext.set_session_status((in_mode() and ext.sess_safe) and S.sess.in_safe or S.sess.in_match)
		return
	end

	ext.leave_countdown_at = nil
	if not ui.enable:Get() or (ui.leave_abandon and not ui.leave_abandon:Get())
		or rt >= (ext.leave_dash_until or 0) then
		ext.sess_want_leave = false
	end
	local want_leave_flag = ext.sess_want_leave
	if not ext.sess_was_dc and not want_leave_flag then
		ext.set_session_status(S.sess.idle)
		return
	end

	local ok_pl, play = pcall(function() return Panorama and Panorama.GetPanelByName("DOTAPlay", true) end)
	if not (ok_pl and play) then
		ext.set_session_status(S.sess.waiting_play)
		return
	end
	local function has_cls(cls)
		local ok, v = pcall(function() return play:IsValid() and play:HasClass(cls) end)
		return ok and v == true
	end
	if has_cls("Connecting") then
		ext.sess_idle_since = nil
		ext.set_session_status(S.sess.reconnecting)
		return
	end

	local can_reconnect = has_cls("CanReconnect")
	local can_abandon = has_cls("CanAbandonGame")
	local can_safe_leave = has_cls("CanSafeLeaveGame") and not can_abandon
	if can_reconnect or can_safe_leave then ext.sess_idle_since = nil end

	local retry_press = rt >= (ext.sess_next_press or 0)
	if want_leave_flag and not can_abandon and (can_safe_leave or (ext.leave_dash_safe_gc and retry_press)) then
		if retry_press then ext.sess_next_press = rt + 4.0 end
		ext.press_safe_leave(play, ext.leave_dash_safe_gc == true, retry_press)
		ext.set_session_status(S.sess.leaving)
		return
	end

	if can_reconnect then
		if want_leave_flag then
			ext.sess_leave_since = ext.sess_leave_since or rt
			local waited = rt - ext.sess_leave_since
			if waited < 20 then
				if not can_abandon then ext.press_safe_leave(play, false, false) end
				ext.set_session_status(string.format(S.sess.waiting_safe, math.max(1, math.ceil(20 - waited))))
				return
			end
			Log.Write("[SelfPlay session] Safe Leave не появился за 20с (can_abandon=" .. tostring(can_abandon) .. ") — возвращаемся в матч, чтобы избежать штрафа!")
			ext.sess_want_leave, ext.sess_safe, ext.sess_leave_since = false, false, nil
			ext.leave_dash_until, ext.leave_dash_safe_gc = 0, false
			ext.leave_failed_match = ext.leave_dc_match
			if ext.leave_dc_chat then ext.safe_failed_match, ext.safe_failed_at = ext.leave_dc_chat, rt end
		end
		if not (ui.auto_reconnect and ui.auto_reconnect:Get()) then
			ext.set_session_status(S.sess.dc_off)
			return
		end
		if rt >= (ext.sess_next_reconn or 0) then
			ext.sess_reconn_tries = (ext.sess_reconn_tries or 0) + 1
			local delay = math.min(60, 5 * (2 ^ math.min(ext.sess_reconn_tries - 1, 4)))
			ext.sess_next_reconn = rt + delay
			Log.Write(string.format("[SelfPlay session] Попытка реконнекта #%d (след. через %ds).",
				math.floor(ext.sess_reconn_tries), math.floor(delay)))
			ext.activate_play_btn(play, "ReconnectButton")
		end
		ext.set_session_status(string.format(S.sess.reconnect_try, math.floor(math.max(1, ext.sess_reconn_tries or 1))))
		return
	end

	ext.sess_idle_since = ext.sess_idle_since or rt
	if rt >= ext.sess_idle_since + 5 then
		ext.sess_safe, ext.sess_safe_reason, ext.sess_want_leave = false, nil, false
		ext.sess_leave_since, ext.sess_reconn_tries, ext.sess_next_reconn, ext.sess_next_press = nil, 0, 0, 0
		ext.leave_dash_until, ext.leave_dash_safe_gc, ext.leave_dash_gc_sent = 0, false, false
		ext.sess_was_dc = false
		if ext.safe_failed_match == -1 then ext.safe_failed_match = nil end
	end
	ext.set_session_status(S.sess.idle)
end

ext.cam_held = false

function ext.update_camera(hero)
	local enabled = ui.enable and ui.enable:Get() and run.on and ui.lock_camera and ui.lock_camera:Get() and in_mode()
	local k_m3 = Enum and Enum.ButtonCode and Enum.ButtonCode.KEY_MOUSE3
	local holding_pan = k_m3 ~= nil and Input and Input.IsKeyDown and Input.IsKeyDown(k_m3)
	local target = enabled and not holding_pan and Engine and Engine.IsInGame() and (hero or Heroes.GetLocal()) or nil
	local hold = target ~= nil and target ~= false and Entity.IsEntity(target) and Entity.IsAlive(target)
	if ext.cam_held == hold then return end
	ext.cam_held = hold
	if Engine and Engine.ExecuteCommand then
		pcall(Engine.ExecuteCommand, hold and "+dota_camera_center_on_hero" or "-dota_camera_center_on_hero")
	end
end

function ext.release_camera()
	if not ext.cam_held then return end
	ext.cam_held = false
	if Engine and Engine.ExecuteCommand then
		pcall(Engine.ExecuteCommand, "-dota_camera_center_on_hero")
	end
end

local function hero_and_player()
	return Heroes.GetLocal(), Players.GetLocal()
end

local function order_interact(target)
	local hero, player = hero_and_player()
	if not hero or not player or not target then return false end
	local t = now()
	local cb = ext.enabled()
	run.last_move = nil
	ext.last_cmd = nil
	local ok, accepted = pcall(Player.PrepareUnitOrders, player, 43, target, Vector(0, 0, 0), nil,
		Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_HERO_ONLY, hero, false, false, cb, true, TAG)
	if not ok or accepted == false then return false end
	run.interact_last = {t = t}
	local ok_nm, nm = pcall(NPC.GetUnitName, target)
	log("order", 43, (ok_nm and nm) or "")
	return true
end


