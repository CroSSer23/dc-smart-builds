function ext.probe_umbrella()
	local tc = os.clock()
	if ext.umb_probe_next and tc < ext.umb_probe_next then return end
	ext.umb_probe_next = tc + 3
	local function find_switch(key, paths)
		if ext.umb_find(key) then return end
		for _, p in ipairs(paths) do
			ext.umb_path[key] = p
			if ext.umb_find(key) then return end
		end
		ext.umb_path[key] = nil
	end
	find_switch("umb_main", {
		{"Miscellaneous", "Other", "Dark Carnival", "Main", "General", "Enable Dark Carnival"},
		{"Miscellaneous", "Other", "Dark Carnival", "", "Main", "Enable Dark Carnival"},
		{"Miscellaneous", "Other", "Dark Carnival", "Main", "Main", "Enable Dark Carnival"},
		{"Miscellaneous", "Dark Carnival", "", "", "Main", "Enable Dark Carnival"},
		{"Miscellaneous", "Dark Carnival", "Main", "", "Main", "Enable Dark Carnival"},
		{"Miscellaneous", "Other", "Dark Carnival", "", "General", "Enable Dark Carnival"},
		{"Miscellaneous", "Other", "Abuse Mini Games", "Dark Carnival", "Main", "Enable Dark Carnival"},
	})
	find_switch("umb_dodge", {
		{"Miscellaneous", "Other", "Dark Carnival", "", "Dodger", "Enable Dodger"},
		{"Miscellaneous", "Other", "Dark Carnival", "", "Main", "Enable Dodger"},
		{"Miscellaneous", "Other", "Dark Carnival", "Main", "Dodger", "Enable Dodger"},
		{"Miscellaneous", "Dark Carnival", "", "", "Dodger", "Enable Dodger"},
		{"Miscellaneous", "Dark Carnival", "", "", "Main", "Enable Dodger"},
		{"Miscellaneous", "Dark Carnival", "Main", "", "Dodger", "Enable Dodger"},
		{"Miscellaneous", "Other", "Abuse Mini Games", "Dark Carnival", "Dodger", "Enable Dodger"},
	})
	find_switch("umb_global", {
		{"General", "Main", "Dodger", "Main", "General", "Enable"},
	})
end

ext.umb_path = {}

function ext.umb_find(key)
	local p = ext.umb_path[key]
	if p then
		local ok, w = pcall(Menu.Find, p[1], p[2], p[3], p[4], p[5], p[6])
		ext[key] = ok and w and w.Get and w or nil
	end
	return ext[key]
end

function ext.running_dodger(t)
	if ext.custom_live then return false end
	if t < (ext.cb_dodger_next or 0) then return ext.cb_dodger_state end
	ext.cb_dodger_next = t + 2.5
	local cm = CallbacksManager
	if type(cm) ~= "table" or type(cm.callbacks_identifiers) ~= "table" then
		ext.cb_dodger_state = nil
		return nil
	end
	local ok, active = pcall(function()
		for _, slot in pairs(cm.callbacks_identifiers) do
			if type(slot) == "table" then
				if slot.dodger ~= nil or slot.dark_carnival_dodger ~= nil then
					return true
				end
				for k in pairs(slot) do
					if type(k) == "string" then
						local lk = k:lower()
						if lk:find("dodger", 1, true) and not lk:find("dc_dodger", 1, true) then
							return true
						end
					end
				end
			end
		end
		return false
	end)
	if ok then ext.cb_dodger_state = active else ext.cb_dodger_state = nil end
	return ext.cb_dodger_state
end

function ext.umb_warn(t)
	if not ext.enabled() or ext.custom() then return false end
	if t < ext.umb_next_poll then return ext.umb_warn_cached end
	ext.umb_next_poll = t + 3
	ext.probe_umbrella()
	local cb_on = ext.running_dodger(t)
	local warn = false
	if ext.umb_main then
		local ok, v = pcall(ext.umb_main.Get, ext.umb_main)
		if ok and v == false then warn = true end
	end
	if ext.umb_dodge then
		local ok, v = pcall(ext.umb_dodge.Get, ext.umb_dodge)
		if ok and v == false and not ext.chg_off then warn = true end
	elseif cb_on == false then
		warn = true
	end
	if cb_on == true and not ext.umb_dodge and not warn then
		ext.log_once("umb_cb_ok", "Detected Umbrella built-in dodger via CallbacksManager (DODGER_SLEEPS sync enabled).")
	end
	ext.umb_warn_cached = warn
	if warn and not ext.umb_warn_logged then
		ext.umb_warn_logged = true
		ext.log_once("umb_off", "External dodger mode is active, but Umbrella's Dark Carnival / Dodger toggle is OFF (enable it in Miscellaneous -> Dark Carnival).")
	end
	return warn
end

function ext.trigger(src, t, order_code, target_pos, dur, is_manual, id_str, hero)
	local until_t = t + dur
	if is_manual or not target_pos then ext.wr_guard = math.max(ext.wr_guard or 0, until_t) end
	if until_t > (shared.dodge_until or 0) then shared.dodge_until = until_t end
	ext.reason = is_manual and "manual" or "ext"
	ext.last_trigger = t
	if id_str == "dark_carnival_unicycle" then ext.uni_yield = shared.dodge_until else ext.uni_yield, ext.other_yield = nil, math.max(ext.other_yield or 0, until_t) end
	run.last_move = nil
	ext.sent_pending = false
	ext.kin_streak = 0
	if target_pos then
		local copy = Vector(target_pos.x, target_pos.y, target_pos.z or 0)
		local d0 = hero and (copy - Entity.GetAbsOrigin(hero)):Length2D() or 0
		if d0 < 20000 then
			ext.target_pos = copy
			ext.target_started = t
			ext.target_dist0 = d0
			ext.target_max_until = t + math.max(1.5, dur * 2.6)
			ext.prev_tpos_d = d0
			ext.stall_ticks = 0
		end
	elseif order_code == ORDER.DOTA_UNIT_ORDER_HOLD_POSITION or order_code == ORDER.DOTA_UNIT_ORDER_STOP or ext.cast_orders[order_code] then
		ext.target_pos = nil
		ext.prev_tpos_d = nil
		if ext.cast_orders[order_code] then ext.last_ext_cast = t end
	end
	if not is_manual then
		local key = src .. ":" .. tostring(id_str or "")
		ext.log_once(key, string.format("External dodger detected (channel=%s, id=%q, order=%s) - yielding for %.0fms",
			tostring(src), tostring(id_str or ""), tostring(order_code), dur * 1000))
	end
	log("ext_yield", src, is_manual and "manual" or (id_str ~= "" and id_str or "ext"), tostring(order_code), string.format("%.2fs", dur))
end

function ext.safe_no_dodge(t)
	if run.in_airlock or run.in_vestibule or run.dialog ~= nil then return true end
	if t and (t < (ext.ignore_until or 0) or t < (run.finale_commit_until or 0)) then return true end
	return false
end

function ext.clear_dodge()
	shared.dodge_until = 0
	ext.target_pos = nil
	ext.prev_tpos_d = nil
	ext.stall_ticks = 0
	ext.kin_streak = 0
	ext.kin_max_until = 0
	ext.sent_pending = false
	ext.stuck_pos = nil
	ext.stuck_since = 0
	if ext.reason ~= "manual" then ext.reason = nil end
end

ext.chg_abs = {"spirit_breaker_charge_of_darkness_dc", "spirit_breaker_charge_of_darkness"}
ext.chg_stop = {}
for _, k in ipairs({"DOTA_UNIT_ORDER_MOVE_TO_POSITION", "DOTA_UNIT_ORDER_MOVE_TO_TARGET", "DOTA_UNIT_ORDER_MOVE_TO_DIRECTION",
	"DOTA_UNIT_ORDER_ATTACK_MOVE", "DOTA_UNIT_ORDER_ATTACK_TARGET", "DOTA_UNIT_ORDER_HOLD_POSITION",
	"DOTA_UNIT_ORDER_STOP", "DOTA_UNIT_ORDER_PATROL"}) do
	local v = ORDER[k]
	if v ~= nil then ext.chg_stop[v] = true end
end

function ext.charging(hero, t)
	if not hero or not Entity.IsAlive(hero) then ext.chg_since = nil return false end
	local ct = ext.chg_t or -99
	local on = NPC.HasModifier(hero, "modifier_spirit_breaker_charge_of_darkness") or (t >= ct and t - ct < 0.35)
	if not on then
		for _, n in ipairs(ext.chg_abs) do
			local ab = NPC.GetAbility(hero, n)
			if ab and Ability.IsInAbilityPhase(ab) then on = true break end
		end
	end
	if not on then ext.chg_since = nil return false end
	ext.chg_since = ext.chg_since or t
	return t - ext.chg_since < 6
end

function ext.draw_umb_note()
	local n = ext.umb_note
	local age = os.clock() - n.at
	if age < 0 or age > 3.5 or not font then ext.umb_note = nil return end
	local ru = language_code == "ru"
	local txt
	if not n.off then
		txt = ru and "Доджер Umbrella снова включён" or "Umbrella dodger turned back on"
	elseif n.why == "custom" then
		txt = ru and "Доджер Umbrella выключен: уклоняется свой доджер бота" or "Umbrella dodger turned off: the bot's own dodger is active"
	else
		txt = ru and "Доджер Umbrella на паузе на время Charge of Darkness" or "Umbrella dodger paused during Charge of Darkness"
	end
	local scr = Render.ScreenSize()
	local sz = Render.TextSize(font, 14, txt)
	if not (scr and sz) then return end
	local a = math.floor(255 * math.min(1, (3.5 - age) / 0.5))
	local x = math.floor((scr.x - sz.x) * 0.5)
	Render.FilledRect(Vec2(x - 14, 150), Vec2(x + sz.x + 14, 162 + sz.y), Color(18, 18, 22, math.floor(a * 0.85)), 6, Enum.DrawFlags.RoundCornersAll)
	Render.Text(font, 14, txt, Vec2(x, 156), n.off and Color(255, 200, 90, a) or Color(120, 225, 120, a))
end

ext.umb_ctl = {{key = "umb_dodge", bit = 1}, {key = "umb_global", bit = 2}}

function ext.umb_apply(c, active)
	if not active and not c.changed then return true end
	local w = ext.umb_find(c.key)
	if not w then
		if ext.umb_path[c.key] then ext.umb_probe_next = nil end
		return active or not c.changed
	end
	local enabled = w:Get()
	if type(enabled) ~= "boolean" then return false end
	if active then
		if enabled then
			c.changed = true
			w:Set(false)
			local after = w:Get()
			if after == true then c.changed, c.held = nil, nil end
			if after ~= false then return false end
			c.held = true
			return true, true
		end
		if c.changed then c.held = true end
	else
		if not enabled then w:Set(true) end
		if w:Get() ~= true then return false end
		c.held, c.changed = nil, nil
	end
	return true
end

function ext.umb_load()
	if ext.umb_mask then return end
	ext.umb_mask = 0
	local ok, v = pcall(Config.ReadInt, "dc_pilot", "umb_dodge_held", 0)
	if not ok or not (v == 1 or v == 2 or v == 3) then return end
	ext.umb_mask, ext.chg_off, ext.umb_retry = v, true, os.clock() + 5
	for _, c in ipairs(ext.umb_ctl) do
		if v == 3 or v == c.bit then c.changed, c.held = true, true end
	end
end

function ext.umb_sync(active)
	ext.probe_umbrella()
	local ok, toggled, owed, mask = true, false, false, 0
	for _, c in ipairs(ext.umb_ctl) do
		local called, matched, flip = pcall(ext.umb_apply, c, active)
		if flip then toggled = true end
		if not called or not matched then ok = false end
		if c.held then mask = mask + c.bit end
		if c.changed then owed = true end
	end
	if mask ~= ext.umb_mask then
		local wrote, accepted = pcall(Config.WriteInt, "dc_pilot", "umb_dodge_held", mask)
		local read, kept = pcall(Config.ReadInt, "dc_pilot", "umb_dodge_held", -1)
		if wrote and accepted ~= false and read and kept == mask then ext.umb_mask = mask end
	end
	ext.chg_off, ext.umb_owed = mask > 0 or nil, owed
	return ok, toggled
end

function ext.chg_dodger(off)
	ext.umb_load()
	local tc = os.clock()
	if off then
		if run.err_umb then return false end
		if ext.umb_live and tc < (ext.chg_chk or 0) then return not ext.umb_blocked end
		ext.chg_chk, ext.umb_live = tc + 0.25, true
		local ok, toggled = ext.umb_sync(true)
		if not ok and not ext.umb_blocked then Log.Write("[CarnivalPilot] Waiting for exclusive control of movement.") end
		ext.umb_blocked = not ok
		if toggled then
			log("charge: umbrella dodger paused")
			ext.umb_note = {at = tc, off = true, why = ext.custom_live and "custom" or "charge"}
		end
		ext.umb_notice()
		return ok
	end
	if ext.umb_live then ext.umb_live, ext.umb_blocked, ext.chg_chk, ext.umb_retry = nil, nil, 0, tc + 5 end
	if not ext.chg_off and not ext.umb_owed and ext.umb_mask == 0 then return true end
	if tc < (ext.chg_chk or 0) then return false end
	ext.chg_chk = tc + (tc > (ext.umb_retry or 0) and 2 or 0.25)
	local was = ext.chg_off
	local ok = ext.umb_sync(false)
	if ok and was then
		log("charge: umbrella dodger resumed")
		ext.umb_note = {at = tc, off = false}
	end
	ext.umb_notice()
	return ok
end

function shared.umbrella_hold()
	return ext.chg_dodger(true)
end

function ext.umb_notice()
	local on = ext.chg_off == true
	if ext.umb_shown == on then return end
	ext.umb_shown = on
	pcall(function()
		if on then
			ui.umb_status:ForceLocalization(language_code == "ru" and "Umbrella · доджер выключен скриптом" or "Umbrella · dodger disabled by script")
		end
		ui.umb_status:Visible(on)
	end)
end

pcall(function()
	ui.umb_back:SetCallback(function()
		if ext.custom() then shared.dodger_custom_off = true end
		ext.umb_probe_next, ext.chg_chk = nil, 0
		local ok, restored = pcall(ext.chg_dodger, false)
		if ok and restored then Log.Write("[CarnivalPilot] Umbrella dodger restored") end
	end)
end)

function ext.custom()
	return shared.dodger_custom ~= nil and shared.dodger_custom() == true
end

