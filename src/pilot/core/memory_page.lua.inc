__modules[#__modules + 1] = {"memory_page", (function()
local M = {}
local P = __require("assets.dc_menu")
local shared = __require("assets.dc_shared")
local memory, bot = shared.run_memory, P.bot_ui
if not memory or not bot then return M end
local ru, names = P.is_ru, P.hero_names or {}
local function tr(a, b) if ru then return a else return b end end

local function group(id, title, page)
	local g = P.group(page or P.service, id)
	g:ForceLocalization(title)
	return g
end
local texts, tips, seen = {}, {}, {}
local function text(w, s, tip)
	if texts[w] ~= s then texts[w] = s w:ForceLocalization(s) end
	if tip and tips[w] ~= tip then tips[w] = tip w:ToolTip(__tipwrap(tip)) end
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
local old = P.group(P.memory, "Run Memory")
local switch = P.moved_switch(old, lessons, "Learn From Runs", false, "\u{f5dc}")
P.retire(old)
switch:ForceLocalization(tr("Учиться на прошлых играх", "Learn from past runs"))
switch:ToolTip(__tipwrap(tr("Бот запоминает, от чего чаще умирал на этом герое и сложности, и в следующих играх действует чуть осторожнее. Изменения небольшие. Начинает работать со следующей игры, выключается сразу. Нужна включённая запись забегов (Выход и сервис).",
	"The bot remembers what killed it most on this hero and difficulty and plays slightly safer in later runs. The changes are small. Starts with the next run, turns off at once. Needs \"Record runs\".")))
memory.enabled = function() return switch:Get() == true end
local status, effect = label(lessons, "Memory Status"), label(lessons, "Memory Effect")
local rows = {crowd = label(lessons, "Memory Crowd"), exit = label(lessons, "Memory Exit"), boss = label(lessons, "Memory Boss")}
rows.crowd:ToolTip(__tipwrap(tr("Чем выше уровень, тем меньшие пачки берёт бот и тем раньше отходит с низким здоровьем.",
	"The higher the level, the smaller the packs the bot takes and the earlier it backs off on low health.")))
rows.exit:ToolTip(__tipwrap(tr("На сколько раньше бот идёт к выходу. В стиле боя «Жадина» почти не меняется.",
	"How much earlier the bot heads to the exit. Barely changes with the Greedy combat style.")))
rows.boss:ToolTip(__tipwrap(tr("Ниже этого здоровья бот перестаёт рисковать с боссом. Обычно 45%.",
	"Below this health the bot stops taking risks with a boss. Normally 45%.")))
local FORGET, ERASE = tr("Забыть уроки этого героя", "Forget lessons for this hero"), tr("Стереть память и статистику", "Erase memory and statistics")
local AGAIN = tr("Нажмите ещё раз", "Click again to confirm")
local function reading()
	return Engine.IsInGame() and tr("Прочту старые игры в меню Dota", "Old runs load in the Dota menu")
		or tr("Читаю старые игры…", "Reading old runs…")
end
local EMPTY = tr("Игр пока нет", "No runs yet")
local pending, refresh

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
P.brief({{switch, false}, {forget}, {erase}}, lessons)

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

local function level_text(cause, level)
	local names = tr({crowd = "Толпа", exit = "Выход", boss = "Босс"}, {crowd = "Crowd", exit = "Exit", boss = "Boss"})
	local head = names[cause] .. " " .. level .. "/3"
	if level == 0 then return head end
	if cause == "crowd" then return head .. string.format(tr(": пачки меньше на %d%%", ": %d%% smaller packs"), 6 * level) end
	if cause == "boss" then return head .. string.format(tr(": осторожно до %d%% HP", ": careful below %d%% HP"), 45 + 3 * level) end
	local lead = string.format("%g", 1.25 * level)
	if ru then lead = lead:gsub("%.", ",") end
	return head .. string.format(tr(": раньше на %s с", ": %s s earlier"), lead)
end
local function effect_text(l)
	if not memory.enabled() then return tr("Память выключена", "Memory is off") end
	if not memory.recording() then return tr("Включите «Записывать забеги»", "Turn on \"Record runs\"") end
	if l.crowd + l.exit + l.boss == 0 then return tr("Бот играет как обычно", "The bot plays as usual") end
	return memory.active() and tr("Действует в этой игре", "Active in this run") or tr("Начнёт со следующей игры", "Starts with the next run")
end
local function draw_lessons()
	local hero, difficulty, p = subject()
	if not memory.ready() then
		text(status, reading())
	elseif not hero then
		text(status, EMPTY)
	else
		text(status, hero_name(hero, difficulty) .. " · " .. runs_word(p and p.wins + p.losses or 0))
	end
	local l = memory.active() or p and p.levels or {crowd = 0, exit = 0, boss = 0}
	local any = memory.ready() and hero ~= nil
	for cause, w in pairs(rows) do
		text(w, level_text(cause, l[cause]))
		show(w, any)
	end
	show(effect, memory.ready())
	text(effect, effect_text(l))
	text(forget, pending and pending.id == "hero" and pending.title or FORGET)
	text(erase, pending and pending.id == "all" and pending.title or ERASE)
end
local function draw_stats()
	local t = memory.totals()
	local any = memory.ready() and t.runs > 0
	text(total, not memory.ready() and reading() or not any and EMPTY
		or string.format(tr("Побед %d из %d (%d%%)", "Won %d of %d (%d%%)"), t.wins, t.runs, percent(t)))
	local main
	for _, c in ipairs(CAUSES) do
		local n = t.causes[c] or 0
		if n > 0 and (not main or n > t.causes[main]) then main = c end
	end
	text(deaths, tr("Смертей ", "") .. t.deaths .. tr("", t.deaths == 1 and " death" or " deaths")
		.. (main and tr(" · чаще: ", " · mostly: ") .. CAUSE[main] or ""))
	show(deaths, any)
	show(filter, any)
	local pick, rows = filter:Get(), {}
	for _, p in ipairs(any and memory.profiles() or {}) do
		if pick == 0 or p.difficulty == pick or (pick == 6 and p.difficulty > 6) then rows[#rows + 1] = p end
	end
	for i, w in ipairs(top) do
		local p = rows[i]
		if p then
			text(w, string.format(tr("%s · побед %d из %d", "%s · won %d of %d"), hero_name(p.hero, p.difficulty), p.wins, p.wins + p.losses),
				string.format(tr("%d%% побед, лучший раунд %d", "%d%% won, best round %d"), percent(p), p.best_round))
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
			text(w, (r.result == "win" and tr("Победа", "Won") or tr("Поражение", "Lost")) .. " · " .. hero_name(e.hero, e.difficulty),
				string.format(tr("Раунд %d · смертей %d · %d мин", "Round %d · deaths %d · %d min"), r.round, r.deaths, math.floor(r.duration / 60 + 0.5)))
		end
		show(w, e ~= nil)
	end
end

local stop = group("Emergency Stop", tr("Аварийная остановка", "Emergency stop"), P.main)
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
	local state = table.concat({memory.revision, tostring(memory.ready() or Engine.IsInGame()), tostring(memory.enabled()), tostring(memory.recording()), filter:Get(),
		tostring(memory.active() ~= nil), pending and pending.id .. pending.title or ""}, "|")
	if state == shown then return end
	shown = state
	draw_lessons()
	draw_stats()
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
