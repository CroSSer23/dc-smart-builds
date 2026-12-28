__modules[#__modules + 1] = {"window", (function()
local window = {}
local PAGES = __require("assets.dc_menu")
local shared = __require("assets.dc_shared")

local RU = PAGES.is_ru
local function T(ru, en) return RU and ru or en end

local N = {
	SLOT = Color(22, 22, 24, 255), LINE = Color(32, 32, 34, 255),
	TEXT = Color(242, 242, 242, 255), MUTED = Color(142, 142, 146, 255), DIM = Color(88, 88, 92, 255),
	ACCENT = Color(255, 90, 44, 255), ACCENT_HOT = Color(255, 122, 84, 255),
	WIN = Color(104, 214, 150, 255), LOSE = Color(240, 100, 110, 255), WARN = Color(255, 185, 70, 255), SHADOW = Color(0, 0, 0, 130),
}

local function load_font(name, weight, fallback)
	local ok, f = pcall(Render.LoadFont, name, Enum.FontCreate.FONTFLAG_ANTIALIAS, weight)
	if ok and f and f ~= 0 then return f end
	return fallback
end
local F = {}
F.w500 = load_font("Inter", Enum.FontWeight.MEDIUM)
F.w600 = load_font("Inter", Enum.FontWeight.SEMIBOLD, F.w500)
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
dkey_w:ToolTip(__tipwrap(T("Включает и выключает доджер Umbrella (Dark Carnival → Доджер). В режиме «Свой» включает и выключает свой доджер", "Turns the Umbrella dodger on and off (Dark Carnival → Dodger). In Custom mode toggles the custom dodger")))
PAGES.brief({{dkey_w, Enum.ButtonCode.KEY_NONE}})
local dmode_w = key_g:Find("Dodger Mode") or key_g:Combo("Dodger Mode", {T("Umbrella (встроенный)", "Umbrella (built-in)"), T("Свой (by vovchikscripts & sawwex)", "Custom (by vovchikscripts & sawwex)")}, 0)
dmode_w:ForceLocalization(T("Режим доджера", "Dodger mode"))
dmode_w:ToolTip(__tipwrap(T("Свой: бот сам уклоняется, доджер Umbrella держится выключенным, пока бот играет", "Custom: the bot dodges itself and keeps Umbrella's dodger off while it plays")))
shared.dodger_custom = function() return dmode_w:Get() == 1 and not shared.dodger_custom_off end
shared.dodger_mode_ui = dmode_w
shared.auto_dodge_v4 = {Get = function() return not shared.dodger_custom_off end}
dmode_w:SetCallback(function()
	if dmode_w:Get() ~= 1 then
		shared.dodger_custom_off = nil
		local dw = shared.umbrella_dodger()
		if dw then pcall(dw.Set, dw, true) end
	end
end)
local dstate_w = key_g:Find("Dodger State") or key_g:Label(T("Доджер: ищу…", "Dodger: looking…"))
local dstate_v = nil
local function dodger_label()
	local dw = dmode_w:Get() ~= 1 and shared.umbrella_dodger()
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
local function hud_driver(run, gt)
	local task = run.task or ""
	if task == "paused" or task == "dodge_manual" then return T("игрок", "you"), N.WARN end
	if task == "dc_dodge" or task == "dodge" or task == "dodge_ext" then return T("уклонение", "dodger"), N.WARN end
	local cast = run.model_cast
	if cast and gt >= cast.t and gt - cast.t < 1.2 then return T("модель · ", "model · ") .. cast.name, N.ACCENT_HOT end
	if run.model_walked and gt >= run.model_walked and gt - run.model_walked < 0.6 then return T("модель · движение", "model · movement"), N.ACCENT_HOT end
	if shared.model_fault and shared.model_fault() then return T("правила · ошибка модели", "rules · model error"), N.LOSE end
	if shared.model_same and shared.model_same(run, gt) then return T("модель и правила заодно", "model and rules agree"), N.WIN end
	local brain = shared.brain_state and shared.brain_state()
	if brain and not brain.net then
		if brain.why == "file" then return T("правила · нет файла весов", "rules · no weights file"), N.LOSE end
		if brain.why == "hero" then return T("правила · нет весов героя", "rules · no hero weights"), N.WARN end
		return T("правила · файл весов не подходит", "rules · weights file does not fit"), N.LOSE
	end
	local seen = run.model_seen
	if seen and gt >= seen.at and gt - seen.at < 1 and (seen.want or seen.way) then return T("правила · модель следит", "rules · model ready"), N.TEXT end
	return T("правила бота", "bot rules"), N.TEXT
end
local AI_WORD = {to = {"к врагу", "to the enemy"}, away = {"от врага", "away"}, side = {"в сторону", "sideways"}, stand = {"стоять и бить", "stand and hit"}}
local AI_WHY = {
	exit = {"идёт к выходу", "heading to the exit"}, goal = {"цель комнаты", "room goal"}, dodge = {"уклонение", "dodging"},
	room = {"особая комната", "special room"}, stuck = {"героя держат", "hero is held"}, focus = {"важная цель", "priority target"},
	hold = {"держит точку", "holding a point"}, low = {"спасает героя", "saving the hero"}, hazard = {"опасная зона", "danger zone"},
	silent = {"модель молчит", "model is silent"}, unsure = {"мало уверенности", "not sure enough"}, long = {"долго без атаки", "too long without a hit"},
	wall = {"туда нельзя", "cannot go there"}, order = {"другой приказ в работе", "another order is active"},
}
local function hud_ai(run, gt)
	local seen = run.model_seen
	if not (seen and seen.tally and (seen.casts or seen.walks)) then return end
	local fresh = gt >= seen.at and gt - seen.at < 1
	local ai = {odds = fresh and seen.odds or nil, want = fresh and seen.want or nil, names = seen.brain.names}
	local made = seen.brain.made
	ai.file = string.format(T("%s · забегов %d · %s.%s %s:%s", "%s · runs %d · %s.%s %s:%s"), seen.brain.key, seen.brain.runs, made:sub(7, 8), made:sub(5, 6), made:sub(9, 10), made:sub(11, 12))
	local view = run.model_view
	if not seen.walks then
		ai.move, ai.move_c = T("выключено", "off"), N.MUTED
	elseif not (fresh and view and gt >= view.t and gt - view.t < 1) then
		ai.move, ai.move_c = fresh and T("ведут правила", "rules lead") or T("ждёт боя", "waiting for a fight"), N.MUTED
	else
		local w = AI_WORD[view.word]
		ai.move = w and string.format("%s %.0f%%", T(w[1], w[2]), (view.share or 0) * 100) or "—"
		ai.move_c = view.led and N.ACCENT_HOT or N.TEXT
		local y = AI_WHY[view.why]
		if view.led then ai.why, ai.why_c = T("модель ведёт героя", "model moves the hero"), N.ACCENT_HOT
		elseif shared.model_same and shared.model_same(run, gt) then ai.why, ai.why_c = T("бот делает то же", "bot does the same"), N.WIN
		elseif y then ai.why, ai.why_c = T("правила: ", "rules: ") .. T(y[1], y[2]), N.WARN
		else ai.why, ai.why_c = T("ведут правила", "rules lead"), N.WARN end
	end
	local n = seen.tally
	if n.all > 0 then
		ai.total = string.format(T("ведёт %d%%, заодно %d%%", "leads %d%%, agrees %d%%"), n.led * 100 // n.all, n.same * 100 // n.all)
		ai.count = string.format(T("шагов %d, умений %d", "moves %d, casts %d"), n.steps, n.casts)
	end
	return ai
end
local function hud_sample(run, on)
	local info = {}
	local okg, gt = pcall(GameRules.GetGameTime)
	gt = okg and type(gt) == "number" and gt or nil
	if on then
		info.note = move_note(run, gt)
		info.driver, info.driver_c = hud_driver(run, gt or 0)
		info.ai = hud_ai(run, gt or 0)
	end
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
