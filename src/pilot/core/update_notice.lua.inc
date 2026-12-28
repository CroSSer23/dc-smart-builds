__modules[#__modules + 1] = {"update_notice", (function()
local notice = {}
local PAGES = __require("assets.dc_menu")
local shared = __require("assets.dc_shared")
local CFG = "dc_pilot_update"
local function T(ru, en) return PAGES.is_ru and ru or en end

local function font(name, weight, fallback)
	local ok, f = pcall(Render.LoadFont, name, Enum.FontCreate.FONTFLAG_ANTIALIAS, weight)
	return ok and f and f ~= 0 and f or fallback
end
local F = {}
F.text = font("Inter", Enum.FontWeight.MEDIUM)
F.head = font("Inter", Enum.FontWeight.SEMIBOLD, F.text)
local C = {BACK = Color(22, 22, 24, 245), LINE = Color(52, 52, 56, 255), TEXT = Color(242, 242, 242, 255), MUTED = Color(170, 170, 176, 255),
	HOT = Color(255, 90, 44, 255), HOVER = Color(255, 122, 84, 255), QUIET = Color(44, 44, 48, 255), QUIET_HOVER = Color(62, 62, 68, 255)}

local hidden, since, hits, pressed = {}, {}, {}, false
local fresh = Config.ReadString(CFG, "welcomed", "") ~= DC_VERSION
local updated = fresh and shared.update_state ~= nil and shared.update_state().just
if fresh then Config.WriteString(CFG, "welcomed", DC_VERSION) end

local function percent(p) return p and string.format(" %d%%", p) or "" end

local function card()
	local s = shared.update_state and shared.update_state()
	if not s then return end
	local id = "script " .. tostring(s.version)
	if s.script == "done" then
		if s.auto then
			return {id = id .. " done", head = T("Обновление " .. s.version .. " скачано", "Update " .. s.version .. " downloaded"),
				text = s.in_game and T("Включится после матча", "Starts after this match") or T("Перезагружаю скрипты", "Reloading scripts"), ttl = 12}
		end
		return {id = id .. " done", head = T("Обновление " .. s.version .. " скачано", "Update " .. s.version .. " downloaded"),
			text = T("Перезагрузите скрипты, чтобы оно заработало", "Reload scripts to start using it"), yes = T("Перезагрузить", "Reload"), act = s.act}
	elseif s.script == "loading" and not hidden[id] then
		return {id = id, head = T("Скачиваю обновление ", "Downloading update ") .. s.version .. percent(s.pct), text = T("Сейчас стоит ", "Installed: ") .. DC_VERSION}
	elseif s.waits and not hidden[id] then
		return {id = id, head = T("Вышло обновление Carnival Pilot ", "Carnival Pilot update ") .. s.version .. T("", " is out"),
			text = s.err or T("Сейчас стоит ", "Installed: ") .. DC_VERSION, yes = s.err and T("Повторить", "Retry") or T("Обновить", "Update"), act = s.act}
	end
	id = "weights " .. tostring(s.stamp)
	if s.weights == "loading" then
		return {id = id, head = T("Скачиваю новые веса модели", "Downloading new model weights") .. percent(s.w_pct), text = T("Скрипт уже последней версии", "The script is up to date")}
	elseif s.weights == "done" then
		return {id = id .. " done", head = T("Веса модели обновлены", "Model weights updated"), text = T("Перезагружать ничего не нужно", "No reload needed"), ttl = 8}
	elseif s.w_waits then
		return {id = id, head = T("Вышли новые веса модели", "New model weights are out"), text = s.w_err or T("Скрипт уже последней версии", "The script is up to date"),
			yes = s.w_err and T("Повторить", "Retry") or T("Обновить", "Update"), act = s.act_weights}
	elseif updated then
		return {id = "welcome", head = T("Carnival Pilot обновлён до ", "Carnival Pilot updated to ") .. DC_VERSION, text = T("Можно играть", "Ready to play"), ttl = 8}
	end
end

local function button(x, y, w, h, label, k, hot, act)
	local over = Input.IsCursorInRect(x, y, w, h) == true
	Render.FilledRect(Vec2(x, y), Vec2(x + w, y + h), hot and (over and C.HOVER or C.HOT) or (over and C.QUIET_HOVER or C.QUIET), 6 * k, Enum.DrawFlags.RoundCornersAll)
	local size = Render.TextSize(F.head, math.floor(14 * k), label)
	Render.Text(F.head, math.floor(14 * k), label, Vec2(x + (w - size.x) / 2, y + (h - size.y) / 2), C.TEXT)
	hits[#hits + 1] = {x, y, w, h, act}
end

function notice.OnFrame()
	hits = {}
	local c = card()
	if not c or hidden[c.id] then return end
	local t = os.clock()
	since[c.id] = since[c.id] or t
	local ttl = c.ttl or Engine.IsInGame() == true and 20
	if ttl and t - since[c.id] > ttl then
		hidden[c.id] = c.ttl ~= nil or nil
		return
	end
	local screen = Render.ScreenSize()
	local k = math.max(0.8, screen.y / 1080)
	local head, text = math.floor(17 * k), math.floor(14 * k)
	local a, b = Render.TextSize(F.head, head, c.head), Render.TextSize(F.text, text, c.text)
	local w, h = math.max(340 * k, a.x + 40 * k, b.x + 40 * k), (c.ttl and 72 or 118) * k
	local x, y = math.floor((screen.x - w) / 2), math.floor(110 * k)
	Render.FilledRect(Vec2(x, y), Vec2(x + w, y + h), C.BACK, 10 * k, Enum.DrawFlags.RoundCornersAll)
	Render.Rect(Vec2(x, y), Vec2(x + w, y + h), C.LINE, 10 * k, Enum.DrawFlags.RoundCornersAll, 1)
	Render.Text(F.head, head, c.head, Vec2(x + 20 * k, y + 14 * k), C.TEXT)
	Render.Text(F.text, text, c.text, Vec2(x + 20 * k, y + 40 * k), C.MUTED)
	if c.ttl then return end
	local bw, by = (w - 52 * k) / 2, y + 72 * k
	if c.yes then button(x + 20 * k, by, bw, 32 * k, c.yes, k, true, c.act) end
	button(x + w - 20 * k - bw, by, bw, 32 * k, c.yes and T("Позже", "Later") or T("Скрыть", "Hide"), k, false, function() hidden[c.id] = true end)
end

function notice.OnKeyEvent(data)
	if not data or data.key ~= Enum.ButtonCode.KEY_MOUSE1 then return end
	if data.event == Enum.EKeyEvent.EKeyEvent_KEY_UP and pressed then
		pressed = false
		return false
	end
	if data.event ~= Enum.EKeyEvent.EKeyEvent_KEY_DOWN then return end
	pressed = false
	for _, r in ipairs(hits) do
		if Input.IsCursorInRect(r[1], r[2], r[3], r[4]) then
			hits, pressed = {}, true
			r[5]()
			return false
		end
	end
end
return notice
end)()}
