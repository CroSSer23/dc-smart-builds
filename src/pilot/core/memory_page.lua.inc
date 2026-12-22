__modules[#__modules + 1] = {"memory_page", (function()
local M = {}
local P = __require("assets.dc_menu")
local shared = __require("assets.dc_shared")
local memory, bot, shop = shared.run_memory, P.bot_ui, P.shop_ui or {}
if not memory or not bot then return M end
local ru, names = P.is_ru, P.hero_names or {}
local function tr(a, b) if ru then return a else return b end end

local function group(id, title)
	local g = P.group(P.memory, id)
	g:ForceLocalization(title)
	return g
end
local texts, seen = {}, {}
local function text(w, s)
	if texts[w] ~= s then texts[w] = s w:ForceLocalization(s) end
end
local function show(w, on)
	if seen[w] ~= on then seen[w] = on w:Visible(on) end
end
local function label(g, id) return g:Find(id) or g:Label(id) end
local function button(g, id, icon, title, tip, cb)
	local b = g:Find(id) or g:Button(id, function() end)
	pcall(b.Icon, b, icon)
	text(b, title)
	b:ToolTip(__tipwrap(tip))
	b:SetCallback(cb)
	return b
end
local function runs_word(n)
	if not ru then return n .. (n == 1 and " run" or " runs") end
	local tens, ones = n % 100, n % 10
	if tens >= 11 and tens <= 14 then return n .. " игр" end
	return n .. (ones == 1 and " игра" or ones >= 2 and ones <= 4 and " игры" or " игр")
end
local function percent(p) return math.floor(p.wins * 100 / math.max(1, p.wins + p.losses) + 0.5) end
local function hero_name(hero, difficulty)
	local key = tostring(hero):gsub("^npc_dota_hero_", ""):gsub("_dc$", "")
	return (names[key] or key:gsub("_", " "):gsub("%f[%a]%a", string.upper)) .. " D" .. tostring(difficulty)
end

local lessons = group("Run Memory", tr("Память бота", "Bot memory"))
local switch = lessons:Find("Learn From Runs") or lessons:Switch("Learn From Runs", false, "\u{f5dc}")
switch:ForceLocalization(tr("Учиться на прошлых играх", "Learn from past runs"))
switch:ToolTip(__tipwrap(tr("Бот запоминает, от чего чаще умирал на этом герое и сложности, и в следующих играх действует чуть осторожнее. Изменения небольшие. Начинает работать со следующей игры, выключается сразу. Нужна включённая запись забегов (Выход и сервис).",
	"The bot remembers what killed it most on this hero and difficulty and plays slightly safer in later runs. The changes are small. Starts with the next run, turns off at once. Needs \"Record runs\" (Leave & Service).")))
memory.enabled = function() return switch:Get() == true end
local status, effect = label(lessons, "Memory Status"), label(lessons, "Memory Effect")
local FORGET, ERASE = tr("Забыть уроки этого героя", "Forget lessons for this hero"), tr("Стереть всю память и статистику", "Erase all memory and statistics")
local AGAIN = tr("Нажмите ещё раз, чтобы подтвердить", "Click again to confirm")
local function reading()
	return Engine.IsInGame() and tr("Читаю старые игры. Нужно выйти в меню Dota", "Reading old runs. Go to the Dota main menu")
		or tr("Читаю старые игры…", "Reading old runs…")
end
local EMPTY = tr("Игр пока нет", "No runs yet")
local pending, undo, refresh

local function subject()
	local c = memory.current
	if c then
		local p = memory.profile(c.hero, c.difficulty)
		if p or memory.active() then return c.hero, c.difficulty, p end
	end
	local last = memory.recent(1)[1]
	if last then return last.hero, last.difficulty, memory.profile(last.hero, last.difficulty) end
end
local function confirm(id, what, act)
	local t = os.clock()
	if pending and pending.id == id and pending.what == what and t < pending.until_t then
		pending = nil
		act()
	else
		pending = {id = id, what = what, until_t = t + 4, title = AGAIN}
	end
	refresh()
end
local forget = button(lessons, "Forget Hero", "\u{f2ea}", FORGET,
	tr("Обнуляет уроки для показанного героя и сложности. Статистика останется. Текущая игра доиграется как началась.",
		"Clears lessons for the shown hero and difficulty. Statistics stay. The current run finishes as it started."), function()
		local hero, difficulty, p = subject()
		if not memory.ready() or not p then
			pending = {id = "hero", until_t = os.clock() + 4, title = memory.ready() and EMPTY or reading()}
			return refresh()
		end
		confirm("hero", hero_name(hero, difficulty), function() memory.reset(hero, difficulty) end)
	end)
local erase = button(lessons, "Forget All", "\u{f2ed}", ERASE,
	tr("Удаляет уроки всех героев и всю статистику на этой странице. Файл журнала забегов не удаляется.",
		"Deletes lessons of all heroes and all statistics on this page. The run journal file is not deleted."),
	function() confirm("all", "all", function() memory.reset_all() end) end)

local CAUSES = {"crowd", "exit", "boss", "blocked", "combat", "unknown"}
local CAUSE = tr({crowd = "окружение", exit = "у выхода", boss = "босс", blocked = "застревание", combat = "обычный бой", unknown = "неизвестно"},
	{crowd = "surrounded", exit = "at the exit", boss = "boss", blocked = "stuck", combat = "ordinary fight", unknown = "unknown"})
local stats = group("Run Statistics", tr("Статистика", "Statistics"))
local total, deaths = label(stats, "Stats Total"), label(stats, "Stats Deaths")
local filter = stats:Find("Stats Difficulty") or stats:Combo("Stats Difficulty", {tr("Все", "All"), "D1", "D2", "D3", "D4", "D5", "D6+"}, 0)
filter:ForceLocalization(tr("Сложность", "Difficulty"))
filter:ToolTip(__tipwrap(tr("Какие игры показать в списке героев.", "Which runs to show in the hero list.")))
local top, last_runs = {}, {}
for i = 1, 5 do top[i] = label(stats, "Top Hero " .. i) end
for i = 1, 5 do last_runs[i] = label(stats, "Last Run " .. i) end

local function greedy() return bot.fight_style ~= nil and bot.fight_style:Get() == 2 end
local function effect_text(p)
	if not memory.enabled() then return tr("Память выключена, бот играет как обычно", "Memory is off, the bot plays as usual") end
	if not memory.recording() then return tr("Включите «Записывать забеги», без этого память не работает", "Turn on \"Record runs\", memory does not work without it") end
	local now, parts = memory.active(), {}
	local l = now or p and p.levels or {}
	local crowd, exit, boss = l.crowd or 0, l.exit or 0, l.boss or 0
	if crowd > 0 then parts[#parts + 1] = string.format(tr("берёт толпу меньше на %d%%", "takes %d%% smaller crowds"), 6 * crowd) end
	if exit > 0 then
		local lead = string.format("%g", 1.25 * exit)
		if ru then lead = lead:gsub("%.", ",") end
		parts[#parts + 1] = string.format(tr("идёт к выходу раньше на %s с", "heads to the exit %s s earlier"), lead)
			.. (greedy() and tr(" (в стиле «Жадина» почти без изменений)", " (barely changes in Greedy style)") or "")
	end
	if boss > 0 then parts[#parts + 1] = string.format(tr("с боссом осторожничает ниже %d%% здоровья", "plays the boss safer below %d%% HP"), 45 + 3 * boss) end
	if #parts == 0 then return tr("Менять нечего, бот играет как обычно", "Nothing to change, the bot plays as usual") end
	return (now and "" or tr("Со следующей игры: ", "From the next run: ")) .. table.concat(parts, "; ")
end
local function draw_lessons()
	local hero, difficulty, p = subject()
	if not memory.ready() then
		text(status, reading())
	elseif not hero then
		text(status, EMPTY)
	else
		local l = p and p.levels or {crowd = 0, exit = 0, boss = 0}
		text(status, string.format(tr("%s: толпа %d/3, выход %d/3, босс %d/3 · %s", "%s: crowd %d/3, exit %d/3, boss %d/3 · %s"),
			hero_name(hero, difficulty), l.crowd, l.exit, l.boss, runs_word(p and p.wins + p.losses or 0)))
	end
	show(effect, memory.ready())
	text(effect, effect_text(p))
	text(forget, pending and pending.id == "hero" and pending.title or FORGET)
	text(erase, pending and pending.id == "all" and pending.title or ERASE)
end
local function draw_stats()
	local t = memory.totals()
	local any = memory.ready() and t.runs > 0
	text(total, not memory.ready() and reading() or not any and EMPTY
		or string.format(tr("Игр %d · побед %d · поражений %d · %d%% побед", "%s · %d won · %d lost · %d%% won"),
			ru and t.runs or runs_word(t.runs), t.wins, t.losses, percent(t)))
	local main
	for _, c in ipairs(CAUSES) do
		local n = t.causes[c] or 0
		if n > 0 and (not main or n > t.causes[main]) then main = c end
	end
	text(deaths, tr("Смертей ", "") .. t.deaths .. tr("", t.deaths == 1 and " death" or " deaths")
		.. (main and tr(" · чаще всего: ", " · mostly: ") .. CAUSE[main] or ""))
	show(deaths, any)
	show(filter, any)
	local pick, rows = filter:Get(), {}
	for _, p in ipairs(any and memory.profiles() or {}) do
		if pick == 0 or p.difficulty == pick or (pick == 6 and p.difficulty > 6) then rows[#rows + 1] = p end
	end
	for i, w in ipairs(top) do
		local p = rows[i]
		if p then
			text(w, string.format(tr("%d. %s · %s · %d%% побед · раунд %d", "%d. %s · %s · %d%% won · round %d"),
				i, hero_name(p.hero, p.difficulty), runs_word(p.wins + p.losses), percent(p), p.best_round))
		elseif i == 1 then
			text(w, tr("Нет игр на этой сложности", "No runs at this difficulty"))
		end
		show(w, p ~= nil or (any and i == 1))
	end
	local recent = any and memory.recent(5) or {}
	for i, w in ipairs(last_runs) do
		local e = recent[i]
		if e then
			local r = e.run
			text(w, string.format(tr("%s · %s · раунд %d · смертей %d · %d мин", "%s · %s · round %d · %d %s · %d min"),
				hero_name(e.hero, e.difficulty), r.result == "win" and tr("победа", "won") or tr("поражение", "lost"), r.round, r.deaths,
				ru and math.floor(r.duration / 60 + 0.5) or r.deaths == 1 and "death" or "deaths", math.floor(r.duration / 60 + 0.5)))
		end
		show(w, e ~= nil)
	end
end

local style = group("Play Style", tr("Стиль игры", "Play style"))
local STYLES = tr({"Осторожный", "Обычный", "Напористый"}, {"Careful", "Balanced", "Push"})
local STYLE_TIP = tr("Меняет стиль боя, фарм у открытых ворот, дополнительные задания, живучие предметы и число сердец. Любой стиль включает покупку жизней и «Сердца только перед боссом». Обычный возвращает исходные значения скрипта. Мини-игры и быстрый старт не меняет.",
	"Changes combat style, farming at the open gate, optional objectives, tank items and heart targets. Every style turns on buying lives and \"Hearts only before a boss\". Balanced restores the script defaults. Leaves minigames and Quick start alone.")
local preset = style:Find("Style Preset") or style:Combo("Style Preset", STYLES, 1)
pcall(preset.Icon, preset, "\u{f1de}")
preset:ForceLocalization(tr("Стиль", "Style"))
preset:ToolTip(__tipwrap(STYLE_TIP))
local ROWS = {
	{"fight_style", bot.fight_style, {0, 0, 1}, 2},
	{"exit_farm", bot.exit_farm, {false, true, true}},
	{"optional", bot.optional, {false, true, true}},
	{"survivability", shop.survivability, {true, false, false}},
	{"max_lives", shop.max_lives, {true, true, true}},
	{"hearts_regular", shop.hearts_regular, {3, 2, 1}, 4},
	{"hearts_boss", shop.hearts_boss, {4, 4, 4}, 4},
	{"boss_lives", shop.boss_lives, {true, true, true}},
}
local function snapshot()
	local out = {}
	for i, r in ipairs(ROWS) do
		local v = r[2]:Get()
		assert(type(v) == type(r[3][1]))
		if r[4] then v = assert(math.tointeger(v)) end
		out[i] = v
	end
	return out
end
local function write(i, v)
	local w = ROWS[i][2]
	if w:Get() ~= v then w:Set(v) end
	assert(w:Get() == v)
end
local function put(values)
	local ok, before = pcall(snapshot)
	if not ok then return "bad" end
	local changed = false
	for i, v in ipairs(values) do changed = changed or before[i] ~= v end
	if not changed then return "same" end
	for i, v in ipairs(values) do
		if not pcall(write, i, v) then
			local clean = true
			for j, old in ipairs(before) do clean = pcall(write, j, old) and clean end
			return clean and "restored" or "broken"
		end
	end
	return "ok", before
end
local function save_undo()
	local parts = {}
	for i, r in ipairs(undo and ROWS or {}) do
		local v = undo[i]
		if type(v) == "boolean" then v = v and 1 or 0 end
		parts[i] = r[1] .. "=" .. v
	end
	pcall(Config.WriteString, "dc_pilot_memory", "style_undo", table.concat(parts, "|"))
end
local function load_undo()
	local ok, raw = pcall(Config.ReadString, "dc_pilot_memory", "style_undo", "")
	if not ok or type(raw) ~= "string" or raw == "" or #raw > 256 then return nil end
	local parts, out = {}, {}
	for part in (raw .. "|"):gmatch("(.-)|") do parts[#parts + 1] = part end
	if #parts ~= #ROWS then return nil end
	for i, r in ipairs(ROWS) do
		local name, digit = parts[i]:match("^([a-z_]+)=(%d)$")
		local v = tonumber(digit)
		if name ~= r[1] or v > (r[4] or 1) then return nil end
		if not r[4] then v = v == 1 end
		out[i] = v
	end
	return out
end
undo = load_undo()
local result
local NOTES = {
	bad = tr("Не удалось применить", "Could not apply"),
	same = tr("Уже так настроено", "Already set"),
	restored = tr("Не удалось применить, настройки возвращены", "Could not apply, settings restored"),
	broken = tr("Проверьте настройки вручную", "Check settings manually"),
}
button(style, "Apply Style", "\u{f00c}", tr("Применить стиль", "Apply style"), STYLE_TIP, function()
	local k = (preset:Get() or 1) + 1
	if not STYLES[k] then return end
	local values = {}
	for i, r in ipairs(ROWS) do values[i] = r[3][k] end
	local out, before = put(values)
	if out == "ok" then
		undo = before
		save_undo()
	end
	text(result, NOTES[out] or tr("Включён стиль: ", "Style set: ") .. STYLES[k])
	refresh()
end)
local undo_btn = button(style, "Undo Style", "\u{f0e2}", tr("Вернуть как было", "Undo"),
	tr("Возвращает значения, которые были перед последним применением стиля.", "Restores the values from before the last Apply."), function()
		if not undo then return end
		local out = put(undo)
		if out == "ok" or out == "same" then
			undo = nil
			save_undo()
			text(result, tr("Прежние настройки возвращены", "Previous settings restored"))
		else
			text(result, NOTES[out])
		end
		refresh()
	end)
result = label(style, "Style Result")
text(result, tr("Выберите стиль и нажмите «Применить стиль»", "Choose a style and press Apply style"))

local stop = group("Emergency Stop", tr("Аварийная остановка", "Emergency stop"))
local key = stop:Find("Emergency Stop Key") or stop:Bind("Emergency Stop Key", Enum.ButtonCode.KEY_NONE, "\u{f256}")
key:ForceLocalization(tr("Клавиша остановки", "Stop key"))
key:ToolTip(__tipwrap(tr("Сразу выключает автоигру, управление остаётся у вас. Ничего не включает. Не срабатывает, пока открыт чат, магазин или консоль. Чтобы продолжить, включите автоигру в меню. Ручной доджер тоже выключается, его вернёт «Ручная игра» в быстром старте.",
	"Turns autoplay off at once and leaves you in control. Never turns anything on. Ignored while chat, shop or console is open. Enable autoplay in the menu to continue. The manual dodger stops too, Manual play in Quick start turns it back on.")))
local function halt()
	if bot.enable:Get() then
		bot.enable:Set(false)
		Log.Write("[CarnivalPilot] emergency stop, autoplay off")
	end
	if shared.run then shared.run.on = false end
	shared.sp_on = false
	shared.halted = Engine.IsInGame() == true or nil
end

local shown, next_check
function refresh()
	if pending and os.clock() >= pending.until_t then pending = nil end
	local state = table.concat({memory.revision, tostring(memory.ready() or Engine.IsInGame()), tostring(memory.enabled()), tostring(memory.recording()), tostring(greedy()), filter:Get(),
		tostring(memory.active() ~= nil), pending and pending.id .. pending.title or "", tostring(undo ~= nil)}, "|")
	if state == shown then return end
	shown = state
	draw_lessons()
	draw_stats()
	show(undo_btn, undo ~= nil)
end
refresh()
function M.OnFrame()
	if key:IsPressed() and not (Input.IsInputCaptured and Input.IsInputCaptured()) then halt() end
	if not Menu.Opened() then return end
	local t = os.clock()
	if next_check and t < next_check then return end
	next_check = t + 0.25
	refresh()
end
function M.OnGameEnd() shared.halted = nil end
return M
end)()}
