local function hud_tiles(info, y, W)
	local hp, th = info.hp, info.tgt_hp
	local cols = {
		{"HP", hp and pct(hp) or "—", hp and (hp < 0.35 and N.LOSE or (hp < 0.6 and N.WARN or N.TEXT)) or N.MUTED},
		{T("враги", "enemies"), tostring(info.near or 0), N.TEXT},
		{info.tgt or T("цель", "target"), th and pct(th) or "—", info.tgt and N.ACCENT_HOT or N.MUTED},
	}
	local cw3 = (W - 26) / 3
	for i, c in ipairs(cols) do
		local cx = 16 + (i - 1) * cw3
		rect(cx, y, cw3 - 6, 40, N.SLOT, 8)
		text(F.w500, 11, fit(F.w500, 11, c[1], cw3 - 26), cx + 10, y + 5, N.MUTED)
		text(F.d600, 15, c[2], cx + 10, y + 19, c[3])
	end
end
local function hud_eco(info, y, W)
	if info.gold then
		local lb = T("Золото", "Gold")
		text(F.w500, 12, lb, 16, y + 2, N.DIM)
		text(F.d600, 13, tostring(info.gold), 20 + measure(F.w500, 12, lb), y + 1, N.WARN)
	end
	local x = W - 16
	if info.deaths then
		local v = tostring(info.deaths)
		text(F.d600, 13, v, x, y + 1, info.deaths > 0 and N.LOSE or N.TEXT, "right")
		x = x - 4 - measure(F.d600, 13, v)
		text(F.w500, 12, T("Смерти", "Deaths"), x, y + 2, N.DIM, "right")
		x = x - 12 - measure(F.w500, 12, T("Смерти", "Deaths"))
	end
	if info.lives then
		local v = tostring(info.lives)
		text(F.d600, 13, v, x, y + 1, info.lives <= 1 and N.LOSE or N.WIN, "right")
		x = x - 4 - measure(F.d600, 13, v)
		text(F.w500, 12, T("Жизни", "Lives"), x, y + 2, N.DIM, "right")
	end
end

local function hud_model(ai, y, W)
	local function row(name, value, c)
		text(F.w500, 12, name, 16, y, N.DIM)
		text(F.w600, 12, fit(F.w600, 12, value or "—", W - 44 - measure(F.w500, 12, name)), W - 16, y, c or N.MUTED, "right")
		y = y + 19
	end
	row(T("Модель хочет", "Model wants"), ai.move, ai.move_c)
	row(T("Решение", "Decision"), ai.why, ai.why_c)
	local shown = {}
	for i = 1, 4 do
		if ai.names[i] then shown[#shown + 1] = i end
	end
	local cw3 = (W - 26) / math.max(1, #shown)
	for place, i in ipairs(shown) do
		local name = ai.names[i]
		local p = ai.odds and string.format("%.0f%%", ai.odds[i] * 100) or "—"
		local hot = ai.want and ai.want[i]
		local x = 16 + (place - 1) * cw3
		rect(x, y, cw3 - 6, 20, N.SLOT, 6)
		text(F.w500, 10, fit(F.w500, 10, name, cw3 - 18 - measure(F.w600, 11, p)), x + 6, y + 4, hot and N.TEXT or N.DIM)
		text(F.w600, 11, p, x + cw3 - 12, y + 3, hot and N.ACCENT_HOT or N.MUTED, "right")
	end
	y = y + 26
	row(T("За матч", "This match"), ai.total, N.TEXT)
	row(T("Сделала сама", "Did itself"), ai.count, N.TEXT)
	row(T("Веса", "Weights"), ai.file, N.TEXT)
end
local function draw_hud()
	if not Engine.IsInGame() or shared.level() ~= "camp" then
		HUD.since = nil
		st.deaths, st.d_alive, st.info, st.death_gt = 0, nil, nil, nil
		st.life_stale = shared.wr_life_at
		return
	end
	local hw = wget("status", "Self-Play", "Show Status")
	if not (hw and hw:Get()) then return end
	local run = shared.run
	if not run then return end
	local ew = wget("enable", "Self-Play", "Enable")
	local enabled = ew and ew:Get()
	local on = run.on and true or false
	if on and not HUD.since then HUD.since = os.clock() end
	if not on then HUD.since = nil end
	if os.clock() >= (st.info_next or 0) then
		st.info_next = os.clock() + 0.25
		local oki, inf = pcall(hud_sample, run, on)
		st.info = oki and inf or nil
	end
	local info = st.info or {}
	local show_room = info.room ~= nil
	local show_fight = (info.near or 0) > 0
	local show_eco = info.gold ~= nil or info.deaths ~= nil
	local screen = Render.ScreenSize()
	local s = math.max(0.6, screen.y / 1080) * 0.92
	local W = info.ai and 320 or 272
	local h = math.floor(tween("hud_h", 132 + (info.ai and 129 or 0) + (show_room and 24 or 0) + (show_fight and 50 or 0) + (show_eco and 22 or 0), 12) + 0.5)
	G.s, G.a = s, 1
	G.ox = math.floor(screen.x - (W + 18) * s)
	G.oy = math.floor(screen.y * 0.28)
	local state, col
	if on then
		state, col = T("Работает", "Running"), N.WIN
	elseif enabled then
		state, col = T("Ожидание", "Waiting"), N.WARN
	else
		state, col = T("Выключен", "Off"), N.MUTED
	end
	Render.Shadow(P(0, 0), P(W, h), A(N.SHADOW), 22 * s, 14 * s)
	rect(0, 0, W, h, Color(8, 8, 9, 232), 14)
	outline(0, 0, W, h, N.LINE, 14)
	rect(0, 16, 3, h - 32, col, 2)
	local pulse = on and (0.55 + 0.45 * math.sin(os.clock() * 4)) or 1
	circle(20, 21, 4.5, col, pulse)
	text(F.d600, 14, "Carnival Pilot", 32, 13, N.TEXT)
	local sw_w = measure(F.w600, 12, state) + 18
	rect(W - 14 - sw_w, 10, sw_w, 22, Color(col.r, col.g, col.b, 36), 7)
	text(F.w600, 12, state, W - 14 - sw_w / 2, 14, col, "center")
	local task = on and hud_task(run, info.note) or (enabled and T("Ждёт, пока можно будет действовать", "Waiting until it can act") or T("Включи бота: Dark Carnival → Главная", "Enable the bot: Dark Carnival → Autoplay"))
	local rt = st.rt
	if os.clock() >= (st.rt_next or 0) then
		st.rt_next = os.clock() + 0.2
		rt = nil
		local gm = on and run.gamemode
		if gm and Entities.Contains(gm) then
			local rws, tws = wget("round", "Self-Play", "Show Round"), wget("timer", "Self-Play", "Show Timer")
			local rn = rws and rws:Get() and Entity.GetField(gm, "m_nCurrentRoundNumber")
			local left = tws and tws:Get() and Entity.GetField(gm, "m_nPhaseTimeLeft")
			local tag = type(rn) == "number" and rn > 0 and string.format(T("ЭТАП %02d", "ROUND %02d"), math.floor(rn)) or nil
			local sec = type(left) == "number" and left >= 0 and math.ceil(left) or nil
			if tag or sec then
				rt = {tag = tag, clock = sec and string.format("%02d:%02d", sec // 60, sec % 60), urgent = sec ~= nil and sec <= 10}
			end
		end
		st.rt = rt
	end
	local rw = 0
	if rt then
		local x = W - 16
		if rt.clock then
			local cw = measure(F.d600, 12, rt.clock) + 12
			rect(x - cw, 40, cw, 18, rt.urgent and Color(86, 45, 50, 255) or N.SLOT, 5)
			text(F.d600, 12, rt.clock, x - cw / 2, 42, rt.urgent and N.LOSE or N.TEXT, "center")
			x = x - cw - 6
		end
		if rt.tag then
			text(F.w600, 11, rt.tag, x, 43, N.DIM, "right")
			x = x - measure(F.w600, 11, rt.tag) - 6
		end
		rw = W - 16 - x
	end
	text(F.w500, 13, fit(F.w500, 13, task, math.max(40, W - 32 - rw)), 16, 42, N.MUTED)
	local who = T("Управляет", "In control")
	text(F.w500, 12, who, 16, 62, N.DIM)
	text(F.w600, 12, fit(F.w600, 12, on and info.driver or T("игрок", "you"), W - 44 - measure(F.w500, 12, who)), W - 16, 62, on and info.driver_c or N.TEXT, "right")
	rect(16, 86, W - 32, 1, N.LINE)
	local y, lim = 96, h - 30
	if info.ai then
		if y + 117 <= lim then
			pcall(hud_model, info.ai, y, W)
			rect(16, y + 120, W - 32, 1, N.LINE)
		end
		y = y + 129
	end
	if show_room then
		if y + 18 <= lim then pcall(hud_room, info, y, W) end
		y = y + 24
	end
	if show_fight then
		if y + 40 <= lim then pcall(hud_tiles, info, y, W) end
		y = y + 50
	end
	if show_eco and y + 16 <= lim then pcall(hud_eco, info, y, W) end
	local fy = h - 26
	if st.dc_twin then
		text(F.w500, 12, fit(F.w500, 12, T("Загружен dark_carnival.lua", "dark_carnival.lua loaded"), W - 130), 16, fy, N.WARN)
	elseif HUD.since then
		local t = math.floor(os.clock() - HUD.since)
		text(F.w500, 12, T("В работе ", "Running ") .. string.format("%02d:%02d", math.floor(t / 60), t % 60), 16, fy, N.DIM)
	end
	local cm = dmode_w:Get() == 1
	local don
	if cm then don = not shared.dodger_custom_off else don = dstate_v == "on" end
	if (cm or don or dstate_v == "off") and (not don or os.clock() < (st.dodge_flash or 0)) then
		local dl = cm and (don and T("Свой доджер вкл", "Custom on") or T("Свой доджер выкл", "Custom off"))
			or (don and T("Доджер вкл", "Dodger on") or T("Доджер выкл", "Dodger off"))
		local dc = don and N.WIN or N.LOSE
		local dwid = measure(F.w600, 11, dl) + 14
		rect(W - 16 - dwid, fy - 3, dwid, 18, Color(dc.r, dc.g, dc.b, 36), 6)
		text(F.w600, 11, dl, W - 16 - dwid / 2, fy - 1, dc, "center")
	else
		local dk = dkey_w:Get()
		if dk and dk ~= 0 and key_name(dk) ~= T("не задана", "not set") then text(F.w500, 12, key_name(dk) .. T(" · доджер", " · dodger"), W - 16, fy, N.DIM, "right") end
	end
end

function window.OnFrame()
	st.dt = math.min(0.2, math.max(0, GlobalVars.GetAbsFrameTime() or 0))
	if dkey_w:IsPressed() and not Input.IsInputCaptured() then
		local dw = dmode_w:Get() ~= 1 and shared.umbrella_dodger()
		if not dw and dmode_w:Get() == 1 then
			shared.dodger_custom_off = not shared.dodger_custom_off or nil
			st.dodge_flash = os.clock() + 2
			Log.Write("[CarnivalPilot] custom dodger " .. (shared.dodger_custom_off and "off" or "on"))
		elseif dw then
			local on = not dw:Get()
			dw:Set(on)
			pcall(dodger_label)
			st.dodge_flash = os.clock() + 2
			Log.Write("[CarnivalPilot] dodger " .. (on and "on" or "off"))
		end
	end
	if os.clock() >= (st.lbl_next or 0) then
		st.lbl_next = os.clock() + 0.5
		pcall(dodger_label)
		if not st.dc_twin and os.clock() >= (st.dc_twin_at or 0) then
			st.dc_twin_at = os.clock() + 5
			for _, page in ipairs({"Autoplay", "Бот"}) do
				local okf, w = pcall(Menu.Find, "Miscellaneous", "Other", "Dark Carnival", page, "Compatibility", "Yield to Manual Clicks")
				if okf and w and not st.dc_twin then
					st.dc_twin = true
					Log.Write("[CarnivalPilot] warning: dark_carnival.lua is loaded together with Carnival Pilot, both scripts can send orders")
				end
			end
		end
		if PAGES.sync_folds then pcall(PAGES.sync_folds) end
	end
	local okh, errh = pcall(draw_hud)
	if not okh and errh ~= st.hud_err then
		st.hud_err = errh
		Log.Write("[CarnivalPilot] hud: " .. tostring(errh))
	end
end

return window
end)()}
