__modules[#__modules + 1] = {"window", (function()
local window = {}
local PAGES = __require("assets.dc_menu")
local shared = __require("assets.dc_shared")

local lang_w = Menu.Find("SettingsHidden", "", "", "", "Main", "Language")
local lang_n = lang_w and lang_w:List()[lang_w:Get() + 1]
local RU = (lang_n and lang_n:match("%a+")) == "ru"
local function T(ru, en) return RU and ru or en end

local N = {
	BG = Color(0, 0, 0, 250), PANEL = Color(12, 12, 13, 255), SLOT = Color(22, 22, 24, 255), LINE = Color(32, 32, 34, 255),
	HOT = Color(255, 255, 255, 12), TEXT = Color(242, 242, 242, 255), MUTED = Color(142, 142, 146, 255), DIM = Color(88, 88, 92, 255),
	TRACK = Color(44, 44, 47, 255), ACCENT = Color(255, 90, 44, 255), ACCENT_HOT = Color(255, 122, 84, 255), ACCENT_SOFT = Color(255, 90, 44, 36),
	WIN = Color(104, 214, 150, 255), LOSE = Color(240, 100, 110, 255), WARN = Color(255, 185, 70, 255), SHADOW = Color(0, 0, 0, 130),
	KNOB = Color(255, 255, 255, 255),
}

local function load_font(name, weight, fallback)
	local ok, f = pcall(Render.LoadFont, name, Enum.FontCreate.FONTFLAG_ANTIALIAS, weight)
	if ok and f and f ~= 0 then return f end
	return fallback
end
local F = {}
F.w500 = load_font("Inter", Enum.FontWeight.MEDIUM)
F.w600 = load_font("Inter", Enum.FontWeight.SEMIBOLD, F.w500)
F.d500 = load_font("Bahnschrift", Enum.FontWeight.MEDIUM, F.w500)
F.d600 = load_font("Bahnschrift", Enum.FontWeight.SEMIBOLD, F.w600)
F.icon = load_font("FontAwesomeEx", 400, F.w500)

local st = {anim = {}, dt = 0}

local key_g
for _, tab in ipairs({"Main", ""}) do
	local okf, w = pcall(Menu.Find, "Miscellaneous", "Other", "Dark Carnival", tab, "Dodger", "Enable Dodger")
	if okf and w then
		local okc, g = pcall(Menu.Create, "Miscellaneous", "Other", "Dark Carnival", tab, "Dodger")
		if okc and g then key_g = g break end
	end
end
if not key_g then
	key_g = PAGES.group(PAGES.main, "Dodger")
	key_g:ForceLocalization(T("Доджер", "Dodger"))
end
local dkey_w = key_g:Find("Dodger Key") or key_g:Bind("Dodger Key", Enum.ButtonCode.KEY_NONE, "\u{f3ed}")
dkey_w:ForceLocalization(T("Клавиша доджера", "Dodger key"))
dkey_w:ToolTip(T("Включает и выключает доджер Umbrella (Dark Carnival → Доджер). В режиме «Свой» включает и выключает свой доджер", "Turns the Umbrella dodger on and off (Dark Carnival → Dodger). In Custom mode toggles the custom dodger"))
local dmode_w = key_g:Find("Dodger Mode") or key_g:Combo("Dodger Mode", {T("Umbrella (встроенный)", "Umbrella (built-in)"), T("Свой (by vovchikscripts & sawwex)", "Custom (by vovchikscripts & sawwex)")}, 0)
dmode_w:ForceLocalization(T("Режим доджера", "Dodger mode"))
dmode_w:ToolTip(T("Свой: бот сам уклоняется, доджер Umbrella держится выключенным, пока бот играет", "Custom: the bot dodges itself and keeps Umbrella's dodger off while it plays"))
shared.dodger_custom = function() return dmode_w:Get() == 1 and not shared.dodger_custom_off end
local DODGE_PATHS = {
	{"Miscellaneous", "Other", "Dark Carnival", "Main", "Dodger", "Enable Dodger"},
	{"Miscellaneous", "Other", "Dark Carnival", "", "Dodger", "Enable Dodger"},
	{"Miscellaneous", "Other", "Dark Carnival", "", "Main", "Enable Dodger"},
	{"Miscellaneous", "Dark Carnival", "", "", "Dodger", "Enable Dodger"},
	{"Miscellaneous", "Dark Carnival", "", "", "Main", "Enable Dodger"},
	{"Miscellaneous", "Dark Carnival", "Main", "", "Dodger", "Enable Dodger"},
	{"Miscellaneous", "Other", "Abuse Mini Games", "Dark Carnival", "Dodger", "Enable Dodger"},
}
local dodge_sw, dodge_retry = nil, 0
local function dodger()
	if dodge_sw then return dodge_sw end
	if os.clock() < dodge_retry then return nil end
	dodge_retry = os.clock() + 2
	for _, p in ipairs(DODGE_PATHS) do
		local ok, w = pcall(Menu.Find, table.unpack(p))
		if ok and w and w.Get then
			dodge_sw = w
			break
		end
	end
	return dodge_sw
end
dmode_w:SetCallback(function()
	if dmode_w:Get() ~= 1 then
		shared.dodger_custom_off = nil
		local dw = dodger()
		if dw then pcall(dw.Set, dw, true) end
	end
end)
local dstate_w = key_g:Find("Dodger State") or key_g:Label(T("Доджер: ищу…", "Dodger: looking…"))
local dstate_v = nil
local function dodger_label()
	local dw = dmode_w:Get() ~= 1 and dodger()
	local v = "none"
	if not dw and dmode_w:Get() == 1 then
		v = shared.dodger_custom_off and "c_off" or "c_on"
	elseif dw then
		local ok, on = pcall(dw.Get, dw)
		v = (ok and on) and "on" or "off"
	end
	if v == "c_on" or v == "c_off" then
		if v ~= dstate_v then
			dstate_v = v
			pcall(dstate_w.ForceLocalization, dstate_w, v == "c_on" and T("Свой доджер: включён", "Custom dodger: on") or T("Свой доджер: выключен (Umbrella)", "Custom dodger: off (Umbrella)"))
		end
		return
	end
	if v == dstate_v then return end
	dstate_v = v
	local s = v == "on" and T("Доджер сейчас: включён", "Dodger now: on") or (v == "off" and T("Доджер сейчас: выключен", "Dodger now: off") or T("Доджер Umbrella не найден в меню", "Umbrella dodger not found in the menu"))
	pcall(dstate_w.ForceLocalization, dstate_w, s)
end
local G = {ox = 0, oy = 0, s = 1, a = 1}
local function P(x, y) return Vec2(G.ox + x * G.s, G.oy + y * G.s) end
local function A(c, k) return Color(c.r, c.g, c.b, math.floor(c.a * G.a * (k or 1) + 0.5)) end
local function rect(x, y, w, h, c, r, k)
	Render.FilledRect(P(x, y), P(x + w, y + h), A(c, k), (r or 0) * G.s, r and Enum.DrawFlags.RoundCornersAll or Enum.DrawFlags.None)
end
local function outline(x, y, w, h, c, r)
	Render.Rect(P(x, y), P(x + w, y + h), A(c), (r or 0) * G.s, r and Enum.DrawFlags.RoundCornersAll or Enum.DrawFlags.None, 1)
end
local function circle(x, y, r, c, k) Render.FilledCircle(P(x, y), r * G.s, A(c, k)) end
local function px(size) return math.max(1, math.floor(size * G.s + 0.5)) end

local sizes, sizes_n, fits = {}, 0, {}
local function measure(font, size, str)
	local key = font .. ":" .. px(size) .. ":" .. str
	local v = sizes[key]
	if not v then
		if sizes_n > 3000 then sizes, sizes_n, fits = {}, 0, {} end
		v = Render.TextSize(font, px(size), str)
		sizes[key] = v
		sizes_n = sizes_n + 1
	end
	return v.x / G.s, v.y / G.s
end
local function text(font, size, str, x, y, c, align, k)
	if align then
		local w = measure(font, size, str)
		x = align == "center" and x - w / 2 or x - w
	end
	Render.Text(font, px(size), str, P(x, y), A(c, k))
end
local function fit(font, size, str, max_w)
	if measure(font, size, str) <= max_w then return str end
	local key = font .. ":" .. px(size) .. ":" .. math.floor(max_w) .. ":" .. str
	local v = fits[key]
	if v then return v end
	v = str
	local len = utf8.len(str) or #str
	while len > 1 do
		len = len - 1
		local cut = str:sub(1, (utf8.offset(str, len + 1) or (#str + 1)) - 1) .. "…"
		if measure(font, size, cut) <= max_w then
			v = cut
			break
		end
	end
	fits[key] = v
	return v
end

local KEYNAMES
local function key_name(code)
	if not KEYNAMES then
		KEYNAMES = {}
		pcall(function()
			for name, v in pairs(Enum.ButtonCode) do
				if KEYNAMES[v] == nil or name:match("^KEY_") then KEYNAMES[v] = name:gsub("^KEY_", ""):gsub("^BUTTON_CODE_.*$", "") end
			end
		end)
	end
	local n = code and KEYNAMES[code]
	if not n or n == "" or n == "NONE" then return T("не задана", "not set") end
	return n
end

local function msw(g, w) local ok, x = pcall(PAGES.find, PAGES.main, g, w) return ok and x or nil end
local W_ = {}
local function wget(k, g, w) if not W_[k] then W_[k] = msw(g, w) or false end return W_[k] or nil end
local HUD = {since = nil}
local function tween(key, target, speed)
	local v = st.anim[key]
	if v == nil then
		st.anim[key] = target
		return target
	end
	if v ~= target then
		v = v + (target - v) * (1 - math.exp(-(speed or 14) * st.dt))
		if math.abs(target - v) < 0.002 then v = target end
		st.anim[key] = v
	end
	return v
end
local DET = {
	deadline = {"дедлайн", "deadline"}, pack = {"через пачку", "through pack"}, wave = {"волна", "wave"}, greedy = {"добивает", "greedy"},
	door = {"дверь", "door"}, detour = {"в обход", "detour"}, holdout = {"удержание", "holdout"}, backstage = {"кулисы", "backstage"},
	wait = {"ожидание", "wait"}, retry = {"повтор", "retry"}, player = {"игрок", "player"}, channel = {"каст", "channel"},
	guard = {"охрана", "guard"}, peel = {"прикрытие", "peel"}, crystal = {"кристалл", "crystal"}, button = {"кнопка", "button"},
	rescue = {"спасение", "rescue"}, outpost = {"аванпост", "outpost"}, outpost_clear = {"зачистка", "outpost clear"},
	escort = {"сопровождение", "escort"}, defend = {"защита", "defend"}, capture = {"захват", "capture"},
}
local function det_text(d)
	local e = DET[d]
	if e then return T(e[1], e[2]) end
	return (d:gsub("_", " "))
end
local function hud_task(run, note)
	local names = shared.task_names
	local s = names and names[run.task] or tostring(run.task)
	local d = run.detail
	local tail
	if d ~= nil and d ~= "" then
		local dd = type(d) == "string" and det_text(d) or d
		if s:find("%%[sd]") then
			local ok, f = pcall(string.format, s, dd)
			if ok and f then s = f end
		else
			tail = tostring(dd)
		end
	end
	if note then s = s .. " · " .. note end
	if tail then s = s .. " · " .. tail end
	return s
end
local function exit_locked(run, gt)
	return run.to_exit_lock == true or (type(run.exit_commit_until) == "number" and gt ~= nil and gt < run.exit_commit_until)
end
local function move_note(run, gt)
	local note
	local lk = run.flee_lock
	if type(lk) == "table" and type(lk.t) == "number" and gt and lk.t > gt then
		if lk.tag == "breakout" then
			note = T("прорыв", "breakout")
		else
			note = string.format(T("кайт %.1fс", "kite %.1fs"), lk.t - gt)
		end
	end
	if exit_locked(run, gt) and run.task ~= "to_exit" and run.task ~= "backstage" then
		local c = T("выход решён", "exit locked")
		note = note and (note .. " · " .. c) or c
	end
	return note
end
local function room_name(enc)
	local n = enc:gsub("^combat_%d+_", ""):gsub("^combat_", ""):gsub("^bonus_", ""):gsub("^sideshow_", ""):gsub("^minigame_", ""):gsub("_", " ")
	n = n:gsub("(%a)([%w']*)", function(a, b) return a:upper() .. b end)
	return n
end
local function room_goal(o, lo)
	if o.DefeatBoss == false then return T("убить босса", "kill boss") end
	if o.Survive == false then return T("выжить", "survive") end
	if o.StandOnPressurePlate == false then return T("на плиту", "plates") end
	if o.OpenEliteChest == false then return T("сундук", "chest") end
	if o.GoShopping == false then return T("лавка", "shop") end
	if lo:find("^sideshow_") or lo:find("^minigame_") or lo:find("player_battle", 1, true) or lo:find("tight_rope", 1, true) then return T("мини-игра", "minigame") end
	if lo:find("^bonus_") then return T("бонус", "bonus") end
	if o.GetBackstage == false then return T("за кулисы", "backstage") end
	return nil
end
local function exit_open(run, o, lo, gt)
	if run.backstage_event then return true end
	if o.Survive == false or o.DefeatBoss == false then return false end
	if o.GetBackstage == true or run.backstage_open or run.boss_killed or run.arrow or o.Survive == true or o.DefeatBoss == true then return true end
	if o.StandOnPressurePlate == false then return false end
	if lo:find("^bonus_") or lo:find("^sideshow_") or lo:find("^minigame_") then
		return o.GetBackstage == false and gt ~= nil and type(run.stage_start_at) == "number" and gt - run.stage_start_at >= 4
	end
	if run.timed_stage then return false end
	return o.GetBackstage == false
end
local function exit_state(run, o, lo, gt)
	if run.task == "to_exit" or run.task == "backstage" or exit_locked(run, gt) then
		return T("к выходу", "heading out"), N.ACCENT
	end
	if exit_open(run, o, lo, gt) then
		return T("выход открыт", "exit open"), N.WIN
	end
	return T("выход закрыт", "exit closed"), N.DIM
end
local function hud_sample(run, on)
	local info = {}
	local okg, gt = pcall(GameRules.GetGameTime)
	gt = okg and type(gt) == "number" and gt or nil
	if on then info.note = move_note(run, gt) end
	local o = type(run.objectives) == "table" and run.objectives or {}
	local enc = type(run.encounter) == "string" and run.encounter or ""
	if run.in_airlock then
		info.room = T("Шлюз", "Airlock")
	elseif enc ~= "" then
		local lo = enc:lower()
		info.room = room_name(lo)
		info.boss = (lo:find("boss", 1, true) or lo:find("cogliacci", 1, true) or lo:find("aghanim", 1, true) or lo:find("ringmaster", 1, true)
			or run.had_boss_obj or o.DefeatBoss ~= nil) and true or false
		info.goal = room_goal(o, lo)
		info.exit, info.exit_c = exit_state(run, o, lo, gt)
	end
	local hero = Heroes.GetLocal()
	if not hero then return info end
	local alive = Entity.IsAlive(hero)
	if st.d_alive == true and not alive then
		st.deaths = (st.deaths or 0) + 1
		st.death_gt = gt
	end
	st.d_alive = alive
	info.deaths = st.deaths or 0
	local wl, wa = shared.wr_life, shared.wr_life_at
	if type(wl) == "number" and type(wa) == "number" and gt and wa <= gt and wa ~= st.life_stale and not (st.death_gt and st.death_gt >= wa) then
		info.lives = math.floor(wl)
	end
	local g = run.jr_gold and run.jr_gold()
	if type(g) == "number" then info.gold = math.floor(g) end
	if not alive then return info end
	local mhp = Entity.GetMaxHealth(hero) or 0
	info.hp = mhp > 0 and (Entity.GetHealth(hero) or 0) / mhp or nil
	local okn, near = pcall(NPCs.InRadius, Entity.GetAbsOrigin(hero), 900, Entity.GetTeamNum(hero), Enum.TeamType.TEAM_ENEMY)
	local n = 0
	if okn and type(near) == "table" then
		for _, u in ipairs(near) do
			if Entity.IsAlive(u) then n = n + 1 end
		end
	end
	info.near = n
	if n == 0 then return info end
	local tg = run.focus or (type(run.last_move) == "table" and run.last_move.attack_target) or nil
	if tg and Entities.Contains(tg) and Entity.IsAlive(tg) then
		local nm = tostring(NPC.GetUnitName(tg) or "")
		nm = nm:gsub("^npc_dota_dark_carnival_", ""):gsub("^npc_dota_", ""):gsub("_", " ")
		local tm = Entity.GetMaxHealth(tg) or 0
		info.tgt = nm ~= "" and nm or "?"
		info.tgt_hp = tm > 0 and (Entity.GetHealth(tg) or 0) / tm or nil
	end
	return info
end
local function pct(v) return string.format("%d%%", math.floor(v * 100 + 0.5)) end
local function hud_room(info, y, W)
	local right = W - 16
	if info.exit then
		local c = info.exit_c
		local ew = measure(F.w600, 11, info.exit) + 14
		rect(right - ew, y, ew, 18, Color(c.r, c.g, c.b, 30), 6)
		text(F.w600, 11, info.exit, right - ew / 2, y + 2, c, "center")
		right = right - ew - 6
	end
	local x = 16
	if info.boss then
		local bl = T("БОСС", "BOSS")
		local bw = measure(F.w600, 10, bl) + 10
		rect(x, y + 1, bw, 16, Color(N.LOSE.r, N.LOSE.g, N.LOSE.b, 40), 5)
		text(F.w600, 10, bl, x + bw / 2, y + 3, N.LOSE, "center")
		x = x + bw + 6
	end
	local room = fit(F.w600, 12, info.room, math.max(30, right - 6 - x))
	text(F.w600, 12, room, x, y + 2, N.TEXT)
	if info.goal then
		local gx = x + measure(F.w600, 12, room) + 6
		local gw = right - 6 - gx
		if gw > 30 then text(F.w500, 12, fit(F.w500, 12, "· " .. info.goal, gw), gx, y + 2, N.MUTED) end
	end
end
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
	local W = 272
	local h = math.floor(tween("hud_h", 112 + (show_room and 24 or 0) + (show_fight and 50 or 0) + (show_eco and 22 or 0), 12) + 0.5)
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
	rect(16, 66, W - 32, 1, N.LINE)
	local y, lim = 76, h - 30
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
	if HUD.since then
		local t = math.floor(os.clock() - HUD.since)
		text(F.w500, 12, T("В работе ", "Running ") .. string.format("%02d:%02d", math.floor(t / 60), t % 60), 16, fy, N.DIM)
	end
	local cm = dmode_w:Get() == 1
	local dw = cm or dodger()
	local don
	if cm then don = not shared.dodger_custom_off else don = dw and dw:Get() end
	if dw and (not don or os.clock() < (st.dodge_flash or 0)) then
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
		local dw = dmode_w:Get() ~= 1 and dodger()
		if not dw and dmode_w:Get() == 1 then
			shared.dodger_custom_off = not shared.dodger_custom_off or nil
			st.dodge_flash = os.clock() + 2
			Log.Write("[CarnivalPilot] custom dodger " .. (shared.dodger_custom_off and "off" or "on"))
		elseif dw then
			local on = not dw:Get()
			dw:Set(on)
			st.dodge_flash = os.clock() + 2
			Log.Write("[CarnivalPilot] dodger " .. (on and "on" or "off"))
		end
	end
	if os.clock() >= (st.lbl_next or 0) then
		st.lbl_next = os.clock() + 0.5
		pcall(dodger_label)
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
