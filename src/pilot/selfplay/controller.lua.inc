__modules[#__modules + 1] = {"selfplay", (function()
local selfplay = {}
local TEAM = __require("assets.dc_team")

local fight = __require("assets.dc_fight")
local net = __require("assets.dc_net")
local HERO_PLAN = __require("assets.dc_hero_plan")
local STATS = __require("assets.dc_stats")
local PAGES = __require("assets.dc_menu")
local shared = __require("assets.dc_shared")

local TEXT = {
	en = {
		group = "Bot", tasks = "Behavior in fights",
		leave_grp = "Disconnect & Leavers", compat_grp = "Control & Misc",
		enable = "Enable", enable_tip = "Runs the full match automatically.\nPause anytime with the key below or while holding Combo.",
		key = "Pause Key", key_tip = "Toggle pause during a match.",
		lock_camera = "Lock Camera", lock_camera_tip = "Follows your hero. Hold middle mouse to look around.",
		auto_dc_end = "Fast Leave After Match", auto_dc_end_tip = "Disconnects on the post-game screen so Auto-Search queues faster.",
		auto_dc_delay = "Leave Delay", auto_dc_delay_tip = "Seconds to wait after victory or defeat before disconnecting.",
		fight = "Cast Spells", fight_tip = "Uses abilities in combat and aims AoE at groups.",
		fight_style = "Combat Style", fight_style_tip = "Careful (old, pre-2.5) attacks less and plays safer: pulls back earlier, keeps more berth, saves ults for bosses. Aggressive (current) dives in the same way it does now. Greedy fights like Aggressive, and once the exit opens it stays near the exit for up to 150s and carefully kills small mobs around it. It stops for good after 30s with no mobs, below 40% HP, when HP drops fast or it gets surrounded, or with a big enemy within 700 or Roshan within 2200.",
		fight_style_modes = {"Careful (old)", "Aggressive (current)", "Greedy"},
		level = "Auto-Level", level_tip = "Levels ultimate first, then priority spells for your hero.",
		objectives = "Quests & Shop", objectives_tip = "Talks to NPCs, opens chests, buys items, steps on ready plates.",
		optional = "Bonus Tasks", optional_tip = "Cages, outposts, buttons, capture rings, crystals and VIP escort.",
		party_roles = "Party Roles", party_roles_tip = "Splits objectives across teammates: 1 per button, 2 capture / 2 guard on rings.\nCapturers fall back to fight or kite if swarmed or low HP.",
		sideshows = "Minigames", sideshows_tip = "Walks into bonus stages and steps on start buttons.\nSelf-Play does not play: Globe, Tightrope, Cannonball, Unicycle and Mystery Boxes are all played by Umbrella's built-in auto-play; the bot only walks in and waits out the round. Brawl is fought automatically.",
	spotlight = "Boss Spotlight", spotlight_tip = "Moves into Puppet King's safe ring when it spawns far away.",
		boss_coins = "Boss Coins", boss_coins_tip = "Collects coins dropped during boss phases and after the kill.",
		items = "Use Items", items_tip = "Activates combat and heal items. Keeps BKB and Manta for Dodger.",
		status = "Side Panel", status_tip = "Panel on the right during a match: what the bot does, time to death, HP, mobs, fight risk, dodger state.",
		dodge_yield = "Dodger Delay",
		dodge_yield_tip = "Pause duration after Umbrella Dodger moves your hero.",
		yield_manual = "Manual Override",
		yield_manual_tip = "Briefly pauses bot movement when you right-click.",
		safe_leave = "Auto Safe Leave",
		safe_leave_tip = "Leaves cleanly when the match becomes safe to leave.\nNever clicks Abandon; reconnects automatically if the button doesn't show.",
		auto_reconnect = "Auto Reconnect",
		auto_reconnect_tip = "Reconnects automatically after an unexpected disconnect.",
		session_lbl = "Status: ",
		sess = {
			idle = "Idle", in_match = "In match", in_safe = "Safe to leave",
			leaving = "Leaving...", waiting_play = "Loading menu",
			waiting_safe = "Waiting safe leave (%ds)", reconnecting = "Reconnecting...",
			reconnect_try = "Reconnect #%d", dc_off = "Disconnected",
		},
		auto_leave = "On Ally Leave",
		auto_leave_tip = "Disconnects if teammates abandon so the bot doesn't sit idle.\nPress Pause Key during countdown to cancel.",
		auto_leave_modes = {"Off", "When alone (3 left)", "2+ allies left", "Any ally left"},
		leave_dc_wait = "DC Timeout",
		leave_dc_wait_tip = "Wait time before treating a disconnected ally as a leaver.",
		leave_abandon = "Confirm in Menu",
		leave_abandon_tip = "Clicks Safe Leave in the main menu after disconnecting (never Abandon).",
		umb_off_warn = " · Dodger off",
		debug = "Console Log", debug_tip = "Prints bot actions to the Umbrella console.",
		state = {
			off = "paused", idle = "waiting", barrier = "waiting at barrier", fight = "fighting", approach = "closing in", hunt = "roaming", talk = "NPC: %s",
			shop = "shopping", plate = "ready", plate_go = "to plate", backstage = "to backstage", explore = "advancing",
			leaving = "leaving in %ds", wait = "waiting (%s)",
			chest = "opening chest", dead = "dead", pickup = "looting", paused = "paused (combo)", optional = "task: %s", sideshow = "minigame: %s", retreat = "retreating", hold = "holding", reposition = "positioning", spotlight = "to spotlight", spotlight_in = "in spotlight", dodge = "dodging", dodge_ext = "dodging", dodge_manual = "manual", to_exit = "to exit", pull = "pulling", cornered = "fighting out", kite = "kiting", breakout = "breaking out", evade = "evading",
		},
	},
	ru = {
		group = "Бот", tasks = "Поведение в бою",
		leave_grp = "Выход и ливеры", compat_grp = "Управление",
		enable = "Включить", enable_tip = "Полностью играет матч за вас.\nПауза по кнопке ниже или пока зажато комбо.",
		key = "Пауза", key_tip = "Временно поставить бота на паузу или продолжить.",
		lock_camera = "Камера на герое", lock_camera_tip = "Держит героя в центре экрана. Зажмите СКМ, чтобы осмотреться.",
		auto_dc_end = "Быстрый выход в конце", auto_dc_end_tip = "Сразу делает disconnect после матча, чтобы быстрее искать новый.",
		auto_dc_delay = "Задержка выхода", auto_dc_delay_tip = "Пауза на экране итогов перед выходом.",
		fight = "Скиллы в бою", fight_tip = "Использует способности и кидает AoE в скопления врагов.",
		fight_style = "Стиль боя", fight_style_tip = "Старый (до 2.5) — меньше агрессии: отступает раньше, держит дистанцию, бережёт ульту под босса. Нынешний — как сейчас, врывается в толпу. Жадина — дерётся как Нынешний, а после открытия выхода ещё до 150 с держится у выхода и аккуратно добивает мелких мобов рядом: бросает насовсем после 30 с без мобов, при ХП ниже 40%, при быстрой потере ХП или окружении, при крупном враге ближе 700 или Рошане ближе 2200.",
		fight_style_modes = {"Старый (аккуратный)", "Нынешний (агрессивный)", "Жадина (Greedy)"},
		level = "Прокачка скиллов", level_tip = "Автоматически качает ульту и приоритетные навыки героя.",
		objectives = "Квесты и лавка", objectives_tip = "NPC, сундуки, автозакуп в лавке, плиты готовности и выход за кулисы.",
		optional = "Доп. задания", optional_tip = "Клетка, аванпосты, кнопки, захват точек, кристаллы и VIP.",
		party_roles = "Роли в пати", party_roles_tip = "Распределяет команду по целям: по 1 на кнопку, 2 захват / 2 охрана на точках.\nПри низком HP или толпе захватывающий отходит и отбивается.",
		sideshows = "Мини-игры", sideshows_tip = "Заходит на мини-игры и встаёт на стартовые кнопки.\nСам не играет: шары, канат, пушка, велик и шкатулки — встроенная автоигра Umbrella, бот только подходит и ждёт конца. Арену держит сам.",
	spotlight = "Прожектор босса", spotlight_tip = "Заводит героя в безопасный круг Короля кукол, если он далеко.",
		boss_coins = "Монеты с босса", boss_coins_tip = "Собирает монеты на фазах босса и сразу после его убийства.",
		items = "Предметы", items_tip = "Нажимает боевые и хил-предметы. BKB и Manta оставляет доджеру.",
		status = "Боковая панель", status_tip = "Панель справа в матче: что делает бот, время до смерти, HP, мобы, риск боя, состояние доджера.",
		dodge_yield = "Задержка под доджер",
		dodge_yield_tip = "На сколько мс бот уступает управление после уклонения доджера.",
		yield_manual = "Ручной перехват",
		yield_manual_tip = "Короткая пауза бота при ваших кликах мышью.",
		safe_leave = "Авто Safe Leave",
		safe_leave_tip = "Сам выходит, когда игру можно покинуть без штрафа.\nНикогда не жмёт Abandon — если кнопки нет, вернётся в матч.",
		auto_reconnect = "Авто-реконнект",
		auto_reconnect_tip = "Возвращает в игру после случайного разрыва связи.",
		session_lbl = "Статус: ",
		sess = {
			idle = "Ожидание", in_match = "В матче", in_safe = "Можно выйти",
			leaving = "Выход...", waiting_play = "Загрузка меню",
			waiting_safe = "Ждём выход (%dс)", reconnecting = "Переподключение...",
			reconnect_try = "Реконнект #%d", dc_off = "Отключён",
		},
		auto_leave = "Если тима ливнула",
		auto_leave_tip = "Выходит из матча при ливе союзников.\nОтмена — клавиша паузы во время отсчёта.",
		auto_leave_modes = {"Выкл", "Остался один (3)", "Вышли 2+", "Вышел любой"},
		leave_dc_wait = "Ждать дисконнект",
		leave_dc_wait_tip = "Через сколько секунд считать вылетевшего игрока ливером.",
		leave_abandon = "Подтверждать в меню",
		leave_abandon_tip = "После disconnect жмёт безопасный выход в меню (без Abandon).",
		umb_off_warn = " · Dodger выкл",
		debug = "Лог в консоль", debug_tip = "Выводит подробные действия бота в консоль Umbrella.",
		state = {
			off = "пауза", idle = "ждёт", barrier = "ждёт у барьера", fight = "бой", approach = "сближается", hunt = "ищет мобов", talk = "NPC: %s",
			shop = "в лавке", plate = "готов", plate_go = "к плите", backstage = "за кулисы", explore = "проходит вперёд",
			leaving = "выход через %dс", wait = "ждёт (%s)",
			chest = "сундук", dead = "мёртв", pickup = "лутает", paused = "пауза (комбо)", optional = "задание: %s", sideshow = "мини-игра: %s", retreat = "отходит", hold = "держит точку", reposition = "позиция", spotlight = "в прожектор", spotlight_in = "в прожекторе", dodge = "уклонение", dodge_ext = "уклонение", dodge_manual = "вручную", to_exit = "к выходу", pull = "кайт пачки", cornered = "отбивается", kite = "кайтит", breakout = "выходит из толпы", evade = "отбегает",
		},
	},
}

local language_setting = Menu.Find("SettingsHidden", "", "", "", "Main", "Language")
local language_name = language_setting and language_setting:List()[language_setting:Get() + 1]
local language_code = language_name and language_name:match("%a+")
local S = TEXT[language_code] or TEXT.en

local main = PAGES.group(PAGES.main, "Self-Play")
main:ForceLocalization(S.group)
local tasks = PAGES.group(PAGES.fight, "What It Does")
tasks:ForceLocalization(S.tasks)

local ui = {}
local function switch(group, id, default, icon, title, tip)
	local w = group:Find(id) or group:Switch(id, default, icon)
	w:ForceLocalization(title)
	w:ToolTip(tip)
	return w
end
do
	ui.enable = switch(main, "Enable", false, "\u{f544}", S.enable, S.enable_tip)
	ui.key = main:Find("Pause Key") or main:Bind("Pause Key", Enum.ButtonCode.KEY_F7, "\u{f04c}")
	ui.key:ForceLocalization(S.key)
	ui.key:ToolTip(S.key_tip)
	ui.lock_camera = switch(main, "Lock Camera on Hero", true, "\u{f030}", S.lock_camera, S.lock_camera_tip)
	ui.status = switch(main, "Show Status", true, "\u{f108}", S.status, S.status_tip)
	ui.show_round = switch(main, "Show Round", true, "\u{f024}", language_code == "ru" and "Номер этапа" or "Show Round",
		language_code == "ru" and "Номер этапа на боковой панели." or "Round number on the side panel.")
	ui.show_timer = switch(main, "Show Timer", true, "\u{f017}", language_code == "ru" and "Таймер фазы" or "Phase Timer",
		language_code == "ru" and "Время до конца фазы на боковой панели, последние 10 с красным." or "Time left in the phase on the side panel, red in the last 10 s.")

	ui.fight = switch(tasks, "Fight", true, "\u{f71d}", S.fight, S.fight_tip)
	ui.fight_style = tasks:Find("Combat Style") or tasks:Combo("Combat Style", S.fight_style_modes, 0)
	ui.fight_style:Icon("\u{f6e3}")
	ui.fight_style:ForceLocalization(S.fight_style)
	ui.fight_style:ToolTip(S.fight_style_tip)
	if #ui.fight_style:List() < #S.fight_style_modes then ui.fight_style:Update(S.fight_style_modes, ui.fight_style:Get()) end
	ui.items = switch(tasks, "Use Items", true, "\u{f290}", S.items, S.items_tip)
	ui.level = switch(tasks, "Level Spells", true, "\u{f062}", S.level, S.level_tip)
	ui.party_roles = switch(tasks, "Party Roles", true, "\u{f0c0}", S.party_roles, S.party_roles_tip)
	ui.ally_wind = switch(tasks, "Wind Waker Ally Lift", false, "\u{f72e}",
		language_code == "ru" and "Wind Waker: спасать союзника" or "Wind Waker: Lift Ally",
		language_code == "ru" and "Бросает Wind Waker на союзника, который не успевает уйти с линии колеса Коляччи. Своего героя не поднимает: от своих угроз уклоняется доджер."
			or "Casts Wind Waker on a teammate who cannot walk clear of a Cogliacci wheel lane. Never lifts your own hero: the dodger handles your own threats.")
	ui.meteor_auto = switch(tasks, "Meteor Hammer auto-use", false, "\u{f0e7}",
		language_code == "ru" and "Meteor Hammer: автоприменение" or "Meteor Hammer auto-use",
		language_code == "ru" and "Бот сам кастует Meteor Hammer по плотной группе врагов, стоя на месте, и не отдаёт приказы, пока идёт канал. Выключено: бот не использует предмет."
			or "The bot channels Meteor Hammer on a packed enemy group while standing still and holds its orders until the channel ends. Off: the bot never uses the item.")
	ui.chicken = switch(tasks, "Focus Bonus Chicken", false, "\u{f51e}",
		language_code == "ru" and "Фокус золотой курицы" or "Focus bonus chicken",
		language_code == "ru" and "Бить золотую курицу, когда она в радиусе атаки, HP выше 55% и это не бой с боссом."
			or "Hit the gold bonus chicken when it is in attack range, HP is above 55% and no boss fight is on.")
	ui.arena_tactics = switch(tasks, "Arena Tactics", false, utf8.char(0xf3ed), language_code == "ru" and "Тактика арены" or "Arena tactics",
		language_code == "ru" and "В арене союзного Legion Commander добивает самые быстрые цели; Axe, LC, Mars и Timbersaw первыми идут на элиток и дольше держат передовую." or "Inside an ally Legion Commander arena, finish the quickest kills first; Axe, LC, Mars and Timbersaw take elites first and hold the front longer.")
	ui.exp_tactics = switch(tasks, "Ported Tactics", false, "\u{f0c3}", language_code == "ru" and "Экспериментальная тактика" or "Ported tactics",
		language_code == "ru" and "Осторожнее вступает в бой на высокой сложности, Crystal Maiden катается на моноцикле во время Freezing Field, Marci бросает без видимых врагов, погоня за неуязвимым Коляччи."
			or "Engage less on high difficulty, Crystal Maiden rides the unicycle during Freezing Field, Marci throws with no enemy in sight, chase an untargetable Cogliacci.")
	ui.engage_gate = switch(tasks, "Engage Radius Gate", true, "\u{f05b}", language_code == "ru" and "Крупная цель только рядом" or "Big target only when close",
		language_code == "ru" and "Считать бой крупным, только если босс или элита в радиусе вступления героя или рядом 4+ врага. Выключено: любой крупный юнит в списке, как в 1.4.14 (предметы «big/danger», Refresher, пороги спасения)."
			or "Treat the fight as big only when a boss or elite is inside the hero's engage radius or 4+ enemies are close. Off: any big unit in the list counts, as in 1.4.14 (big/danger items, Refresher, save thresholds).")
	shared.dc_engage_gate_ui = ui.engage_gate
	ui.brain_only = switch(tasks, "Hero Brain Only", true, "\u{f5dc}", language_code == "ru" and "Только логика героя" or "Hero logic only",
		language_code == "ru" and "Спеллы, которыми управляет логика героя, не кастуются общим кастером, если логика героя отказалась. Выключено: общий кастер страхует, как в 1.4.14."
			or "Spells managed by the hero logic are not cast by the generic caster when the hero logic declines. Off: the generic caster backs it up, as in 1.4.14.")
	shared.dc_brain_only_ui = ui.brain_only
	ui.channel_guard = switch(tasks, "Channel Guard", true, "\u{f3ed}", language_code == "ru" and "Не начинать канал под колёсами" or "No channel under wheels",
		language_code == "ru" and "Не начинать канальные заклинания и предметы рядом с колёсами Коляччи, отскоками и линией Chain Frost. Выключено: каналы как в 1.4.14."
			or "Do not start channelled spells and items near Cogliacci wheels, bounces or the Chain Frost line. Off: channels as in 1.4.14.")
	shared.dc_channel_guard_ui = ui.channel_guard
	ui.ported_extra = switch(tasks, "Ported Pilot Changes", true, "\u{f0d0}", language_code == "ru" and "Новые приёмы пилота 1.4.15" or "1.4.15 pilot additions",
		language_code == "ru" and "Портированные в 1.4.15 приёмы: открывающая прокачка по реликвиям и сувенирам, ожидание приза на 1 уровне, добивание элиток, обход при застревании, пропуск яиц Broodmother при низком HP, рывок сквозь тела, остановка на плите, отсев повторных приказов, поздний выход, перехват у двери, поиск волны, фазы Коляччи, Slippers и Mortimer Kisses, моноцикл, поддержка союзников, кристаллы и канат. Выключи, чтобы вернуть поведение 1.4.14."
			or "Behaviour ported in 1.4.15: relic and souvenir skill openers, level 1 prize wait, elite finishing, approach detours, skipping Broodmother eggs at low HP, body-jam breakout, stopping on the plate, duplicate order filter, late exit, door intercept, wave search, Cogliacci phases, Slippers and Mortimer Kisses, unicycle, ally support, crystals and rope. Turn off to get 1.4.14 behaviour back.")
	local objg = PAGES.group(PAGES.fight, "Objectives")
	objg:ForceLocalization(language_code == "ru" and "Задания и события" or "Objectives & events")
	ui.objectives = switch(objg, "Objectives", true, "\u{f0ae}", S.objectives, S.objectives_tip)
	ui.optional = switch(objg, "Optional Objectives", true, "\u{f005}", S.optional, S.optional_tip)
	ui.sideshows = switch(objg, "Sideshows", true, "\u{f630}", S.sideshows, S.sideshows_tip)
	ui.uni_unstick = switch(objg, "Unicycle Wall Detour", true, "\u{f630}", language_code == "ru" and "Велик: объезд стены" or "Unicycle: wall detour",
		language_code == "ru" and "Если автоигра Umbrella на велике упёрлась в стену, бот на ~1 с сам уводит героя в сторону и придерживает её ордера. Выключи, чтобы велик полностью вела Umbrella"
			or "When Umbrella's unicycle auto-play is stuck on a wall, the bot steers the hero aside for ~1 s and holds Umbrella's orders. Turn off to leave the unicycle entirely to Umbrella")
	ui.spotlight = switch(objg, "Boss Spotlight", true, "\u{f185}", S.spotlight, S.spotlight_tip)
	ui.boss_coins = switch(objg, "Loot Boss Coins", true, "\u{f51e}", S.boss_coins, S.boss_coins_tip)
	ui.save_coffins = switch(objg, "Cogliacci: Save Ally Coffins", true, "\u{f21e}",
		language_code == "ru" and "Коляччи: спасать союзника из гроба" or "Cogliacci: Save Ally Coffins",
		language_code == "ru" and "Гроб с умершим союзником: если у Коляччи больше 50% HP и гроб ломается быстро, бот бьёт гроб, чтобы воскресить союзника. Выключи, чтобы всегда бить босса"
			or "Coffin holding a dead ally: if Cogliacci is above 50% HP and the coffin breaks quickly, the bot hits the coffin to revive the ally. Turn off to always hit the boss")
	DC_COMBAT.careful = function() return ui.fight_style == nil or ui.fight_style:Get() == 0 end

	local leave_g = PAGES.group(PAGES.service, "Auto-Leave")
	leave_g:ForceLocalization(S.leave_grp)
	ui.auto_dc_end = switch(leave_g, "Auto Disconnect End", true, "\u{f011}", S.auto_dc_end, S.auto_dc_end_tip)
	ui.auto_dc_delay = leave_g:Find("End Disconnect Delay") or leave_g:Slider("End Disconnect Delay", 1, 20, 3, "%ds")
	ui.auto_dc_delay:Icon("\u{f252}")
	ui.auto_dc_delay:ForceLocalization(S.auto_dc_delay)
	ui.auto_dc_delay:ToolTip(S.auto_dc_delay_tip)
	ui.safe_leave = switch(leave_g, "Safe Leave", true, "\u{f2f5}", S.safe_leave, S.safe_leave_tip)
	ui.auto_reconnect = switch(leave_g, "Auto Reconnect", true, "\u{f021}", S.auto_reconnect, S.auto_reconnect_tip)
	ui.auto_leave = leave_g:Find("Auto Leave") or leave_g:Combo("Auto Leave", S.auto_leave_modes, 1)
	ui.auto_leave:Icon("\u{f2f5}")
	ui.auto_leave:ForceLocalization(S.auto_leave)
	ui.auto_leave:ToolTip(S.auto_leave_tip)
	ui.leave_dc_wait = leave_g:Find("Disconnect Wait") or leave_g:Slider("Disconnect Wait", 60, 600, 240, "%ds")
	ui.leave_dc_wait:Icon("\u{f017}")
	ui.leave_dc_wait:ForceLocalization(S.leave_dc_wait)
	ui.leave_dc_wait:ToolTip(S.leave_dc_wait_tip)
	ui.leave_abandon = switch(leave_g, "Leave Lobby", true, "\u{f08b}", S.leave_abandon, S.leave_abandon_tip)
	ui.surrender = switch(leave_g, "Surrender Hopeless Solo", false, "\u{f024}",
		language_code == "ru" and "Выйти при затяжном соло-бое" or "Surrender Hopeless Solo",
		language_code == "ru" and "Если ты остался последним живым (тиммейты мертвы 20с+, жизней нет) и босса при текущем ДПС убивать дольше лимита, выходит из матча. Пауза отменяет."
			or "If you are the last one alive (teammates dead for 20s+, no lives left) and the boss would take longer than the limit to kill at your current DPS, leaves the match. Pause cancels.")
	ui.surrender_gear = ui.surrender:Gear("Surrender Settings")
	ui.surrender_time = ui.surrender_gear:Find("Max Kill Time") or ui.surrender_gear:Slider("Max Kill Time", 60, 900, 300, "%ds")
	ui.surrender_time:Icon("\u{f252}")
	ui.surrender_time:ForceLocalization(language_code == "ru" and "Макс. время убийства босса" or "Max Kill Time")
	ui.surrender_time:ToolTip(language_code == "ru" and "Расчётное время убийства босса при текущем ДПС (сек). Дольше: выход." or "Projected seconds to kill the boss at your current DPS. Above this: leave.")
	ui.leave_status = leave_g:Find("Session Status") or leave_g:Label(S.session_lbl .. S.sess.idle)
	pcall(function() ui.leave_status:ForceLocalization(S.session_lbl .. S.sess.idle) end)

	local compat_g = PAGES.group(PAGES.service, "Compatibility")
	compat_g:ForceLocalization(S.compat_grp)
	ui.yield_manual = switch(compat_g, "Yield to Manual Clicks", true, "\u{f245}", S.yield_manual, S.yield_manual_tip)
	ui.dodge_yield = compat_g:Find("Dodge Yield") or compat_g:Slider("Dodge Yield", 200, 1500, 550, "%dms")
	ui.dodge_yield:Icon("\u{f252}")
	ui.dodge_yield:ForceLocalization(S.dodge_yield)
	ui.dodge_yield:ToolTip(S.dodge_yield_tip)
	ui.umb_status = compat_g:Find("Umbrella dodger status") or compat_g:Label("Umbrella dodger status")
	ui.umb_back = compat_g:Find("Restore Umbrella dodger") or compat_g:Button("Restore Umbrella dodger", function() end)
	pcall(function()
		pcall(ui.umb_back.Icon, ui.umb_back, "\u{f2ea}")
		ui.umb_back:ForceLocalization(language_code == "ru" and "Вернуть доджер Umbrella" or "Restore Umbrella dodger")
		ui.umb_back:ToolTip(language_code == "ru" and "Включает обратно доджер Umbrella, если бот выключил его (заряд Бары, свой доджер) и не вернул. Если работает свой доджер, выключает его. Остальное продолжает работать."
			or "Turns Umbrella's dodger back on if the bot switched it off (Spirit Breaker charge, custom dodger) and did not restore it. Turns the custom dodger off if it is running. Everything else keeps running.")
		ui.umb_status:Visible(false)
	end)
	ui.debug = switch(compat_g, "Debug Log", false, "\u{f188}", S.debug, S.debug_tip)

	local ru = language_code == "ru"
	local pilot_g = PAGES.group(PAGES.main, "Pilot")
	pilot_g:ForceLocalization(ru and "Пилот" or "Pilot")
	ui.route = switch(pilot_g, "Show Route", false, "\u{f4d7}", ru and "Показывать маршрут" or "Show route",
		ru and "Риск пути от зелёного до красного. Серый означает отсутствие оценки. Синий круг отмечает цель, фиолетовый показывает манёвр."
		or "Risk runs from green to red. Gray means unknown. Blue marks the goal, purple a combat maneuver.")
	ui.precaution = switch(pilot_g, "Precaution Zones", false, "\u{f3ed}", ru and "Зоны предосторожности" or "Precaution Zones",
		ru and "Держит героя вне досягаемости Kidnap и Spirit Siphon, центра финала Cogliacci и вдали от союзников при заражении Life Stealer. Экспериментально."
		or "Keeps the hero out of Kidnap and Spirit Siphon reach, the Cogliacci finale centre, and away from allies while infested by Life Stealer. Experimental.")
	shared.dc_precaution_ui = ui.precaution
	PAGES.reveal(ui.status, {ui.show_round, ui.show_timer})
	PAGES.reveal(ui.auto_dc_end, {ui.auto_dc_delay})
	PAGES.reveal(ui.auto_leave, {ui.leave_dc_wait}, function(w) return w:Get() ~= 0 end)
end

local font = Render.LoadFont("Inter", Enum.FontCreate.FONTFLAG_ANTIALIAS, 600)

local TAG = "dc_selfplay"
local ORDER = Enum.UnitOrder
local ISSUER = Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY
local NPC_PREFIX = "npc_dota_dark_carnival_funhouse_event_npc_"
local SHOPKEEPER = NPC_PREFIX .. "funhouse_shopkeeper"
local PLATE = "modifier_dark_carnival_pressure_plate_standing"

local run = {
	on = false,
	task = "off", detail = nil,
	next_think = 0, next_order = 0, last_move = nil,
	arrow = nil, hints = {}, dialog = nil,
	talked = {}, visits = {}, train_blocked = {}, plate_try = 0, plate_spot = nil, plate_since = 0, airlock = nil,
	old_npcs = {}, old_airlocks = {}, old_npc_pts = {}, old_al_pts = {}, old_plate_pts = {},
	bad_airlocks = {}, entry_airlocks = {}, bad_airlock_npcs = {}, cur_airlock_seen = {npcs = {}, als = {}},
	objectives = {}, in_airlock = false, encounter = "",
}
shared.run = run
shared.task_names = S.state

local function now()
	return GameRules.GetGameTime()
end

local function in_mode()
	local tc = os.clock()
	if run._in_mode_t and tc < run._in_mode_t then return run._in_mode_v end
	local v = Engine.IsInGame() and Engine.GetLevelNameShort() == "camp"
	run._in_mode_v = v
	run._in_mode_t = tc + 0.25
	return v
end

local function log(...)
	local parts = {"[SelfPlay]", string.format("%.1f", GameRules.GetGameTime())}
	for i = 1, select("#", ...) do parts[#parts + 1] = tostring((select(i, ...))) end
	local line = table.concat(parts, " ")
	local ring = shared.dbg_ring
	if not ring then
		ring = {n = 0}
		shared.dbg_ring = ring
	end
	ring.n = ring.n + 1
	ring[(ring.n - 1) % 2000 + 1] = line
	if ui.debug:Get() then print(line) end
	local tc = os.clock()
	if tc >= (ring.flush_at or 0) then
		ring.flush_at = tc + 3
		local from = math.max((ring.flushed or 0) + 1, ring.n - 1999)
		local ok_d, dir = pcall(Engine.GetCheatDirectory)
		if ok_d and dir and from <= ring.n then
			local ok_w, werr = pcall(function()
			local path = dir .. "\\dc_selfplay_trace.log"
			local fh, ferr = io.open(path, "ab")
			if not fh and not ring.err_logged then
				ring.err_logged = true
				Log.Write("[SelfPlay] trace write failed: " .. tostring(ferr) .. " " .. path)
			end
			if fh then
				if (fh:seek("end") or 0) > 8000000 then
					fh:close()
					fh = io.open(path, "wb")
					from = math.max(1, ring.n - 1999)
				end
			end
			if fh then
				local buf = {}
				for i = from, ring.n do buf[#buf + 1] = ring[(i - 1) % 2000 + 1] end
				buf[#buf + 1] = ""
				fh:write(table.concat(buf, "\n"))
				fh:close()
				ring.flushed = ring.n
			end
			end)
			if not ok_w and not ring.err_logged then
				ring.err_logged = true
				Log.Write("[SelfPlay] trace write failed: " .. tostring(werr))
			end
		end
	end
end

local function set_task(task, detail)
	shared.cur_task, shared.cur_detail, shared.run_stage, shared.cur_objectives = task, detail, run.encounter, run.objectives
	shared.stage_boss_killed = run.boss_killed == true
	if task ~= run.task or detail ~= run.detail then
		local t_now = now()
		if task ~= run.task then
			local jr = run.jr
			if jr then
				jr.tt[run.task] = (jr.tt[run.task] or 0) + (t_now - (jr.task_at or t_now))
				jr.task_at = t_now
			end
			if run.task == "dodge_ext" and run.j_dodge_at then
				run.jl("j_yield_end", 0, string.format("%.2fs", t_now - run.j_dodge_at), "->", task, detail or "")
				run.j_dodge_at = nil
			end
			if task == "dodge_ext" then run.j_dodge_at = t_now end
		end
		local is_combat_flip = (task == "fight" or task == "approach" or task == "evade" or task == "kite")
			and (run.task == "fight" or run.task == "approach" or run.task == "evade" or run.task == "kite")
		if not is_combat_flip or (t_now - (run.last_cflip_log or 0)) >= 0.85 then
			log("task", task, detail or "")
			if is_combat_flip then run.last_cflip_log = t_now end
		end
	end
	run.task, run.detail = task, detail
end

run.jgate = {}

function run.jl(cat, gap, ...)
	if shared.journal == false then return end
	if gap > 0 then
		local tc = os.clock()
		if tc < (run.jgate[cat] or 0) then return end
		run.jgate[cat] = tc + gap
	end
	log(cat, ...)
end

shared.jlog = log

function run.jr_gold()
	local ok, g = pcall(function() return Player.GetTotalGold(Players.GetLocal()) end)
	return ok and g or nil
end

function run.jr_room(prev, cur)
	local t = now()
	local jr = run.jr
	if jr and prev ~= "" and shared.journal ~= false then
		jr.tt[run.task] = (jr.tt[run.task] or 0) + (t - (jr.task_at or t))
		local tt, src = {}, {}
		for k, v in pairs(jr.tt) do
			if v >= 0.5 then tt[#tt + 1] = {k, v} end
		end
		for k, v in pairs(jr.src) do src[#src + 1] = {k, v} end
		table.sort(tt, function(a, b) return a[2] > b[2] end)
		table.sort(src, function(a, b) return a[2] > b[2] end)
		local tp, sp = {}, {}
		for i = 1, math.min(8, #tt) do tp[i] = string.format("%s %.0fs", tostring(tt[i][1]), tt[i][2]) end
		for i = 1, math.min(5, #src) do sp[i] = string.format("%s %.0f", tostring(src[i][1]), src[i][2]) end
		local it, ip = {}, {}
		for k, v in pairs(jr.it or {}) do if v >= 0.5 then it[#it + 1] = {k, v} end end
		table.sort(it, function(a, b) return a[2] > b[2] end)
		for i = 1, math.min(3, #it) do ip[i] = string.format("%s %.0fs", tostring(it[i][1]), it[i][2]) end
		if jr.combat then log("j_uptime", prev, string.format("combat %.1fs after_cast %.1fs no_attack %.1fs", jr.combat, jr.casting or 0, jr.quiet or 0)) end
		log("j_room", prev, "round", tostring(shared.round_num or "?"),
			string.format("dur %.0fs idle %.0fs dmg %.0f deaths %d gold %s -> %s", t - jr.t0, jr.idle, jr.dmg, jr.deaths, tostring(jr.g0), tostring(run.jr_gold())),
			"| tasks:", table.concat(tp, ", "), "| idle_by:", table.concat(ip, ", "), "| hurt:", table.concat(sp, ", "),
			(jr.zero or 0) > 0 and ("| blocked " .. tostring(jr.zero)) or "")
	end
	run.jr = nil
	if cur ~= "" and shared.journal ~= false then
		run.jr = {t0 = t, task_at = t, tt = {}, src = {}, dmg = 0, idle = 0, deaths = 0, g0 = run.jr_gold()}
	end
end

local ext = {
	own_tags = {dc_selfplay = true, dc_combo = true, dc_sniper = true, dc_dodger = true, dc_helper = true, dark_carnival_tightrope = true,
		dc_build = true, dc_minions = true, dc_chan = true, dc_inv_orb = true, dc_inv = true, dc_kotl = true, dc_bex = true, dc_ac = true},
	yield_orders = {},
	move_orders = {},
	block_orders = {},
	cast_orders = {},
	ctrl_states = {},
	seen_logs = {},
	cb_hits = 0,
	own_added_seen = false,
	sent_pending = false,
	sent_confirmed = false,
	sent_at = 0,
	sent_kind = nil,
	block_cd = 0,
	reason = nil,
	target_pos = nil,
	target_started = 0,
	target_dist0 = 0,
	target_max_until = 0,
	prev_tpos_d = nil,
	stall_ticks = 0,
	last_trigger = -10,
	last_ext_cast = -10,
	last_manual_prep = -10,
	last_manual_order = nil,
	last_cmd = nil,
	prev_pos = nil,
	prev_t = -10,
	prev_dx = 0,
	prev_dy = 0,
	kin_streak = 0,
	kin_dir_x = 0,
	kin_dir_y = 0,
	kin_max_until = 0,
	umb_main = nil,
	umb_dodge = nil,
	umb_next_poll = 0,
	umb_warn_cached = false,
	umb_warn_logged = false,
	cb_dodger_next = 0,
	cb_dodger_state = nil,
	last_ds_all = 0,
	ds_mine_logged = false,
	ignore_until = 0,
	stuck_pos = nil,
	stuck_since = 0,
	leave_seen_allies = {},
	leave_dc_since = {},
	leave_start_t = nil,
	leave_countdown_at = nil,
	leave_next_poll = 0,
	leave_dash_until = 0,
	leave_dash_started = 0,
	leave_dash_next = 0,
	leave_dash_gc_sent = false,
	leave_dash_safe_gc = false,
	sess_safe = false,
	sess_safe_reason = nil,
	sess_want_leave = false,
	sess_was_dc = false,
	sess_next_tick = 0,
	sess_next_leave = 0,
	sess_next_press = 0,
	sess_next_reconn = 0,
	sess_reconn_tries = 0,
	sess_leave_since = nil,
	sess_idle_since = nil,
	sess_status = nil,
	dodge_ids = {},
}

do
	local function add_orders(dst, names)
		for _, k in ipairs(names) do
			local v = ORDER[k]
			if v ~= nil then dst[v] = true end
		end
	end
	add_orders(ext.yield_orders, {
		"DOTA_UNIT_ORDER_MOVE_TO_POSITION", "DOTA_UNIT_ORDER_MOVE_TO_TARGET",
		"DOTA_UNIT_ORDER_MOVE_TO_DIRECTION", "DOTA_UNIT_ORDER_ATTACK_MOVE",
		"DOTA_UNIT_ORDER_HOLD_POSITION", "DOTA_UNIT_ORDER_STOP",
		"DOTA_UNIT_ORDER_CAST_POSITION", "DOTA_UNIT_ORDER_CAST_TARGET",
		"DOTA_UNIT_ORDER_CAST_NO_TARGET", "DOTA_UNIT_ORDER_CAST_TOGGLE",
	})
	add_orders(ext.move_orders, {
		"DOTA_UNIT_ORDER_MOVE_TO_POSITION", "DOTA_UNIT_ORDER_MOVE_TO_TARGET",
		"DOTA_UNIT_ORDER_MOVE_TO_DIRECTION", "DOTA_UNIT_ORDER_HOLD_POSITION",
		"DOTA_UNIT_ORDER_STOP",
	})
	add_orders(ext.block_orders, {
		"DOTA_UNIT_ORDER_MOVE_TO_POSITION",
		"DOTA_UNIT_ORDER_ATTACK_MOVE", "DOTA_UNIT_ORDER_ATTACK_TARGET",
	})
	add_orders(ext.cast_orders, {
		"DOTA_UNIT_ORDER_CAST_POSITION", "DOTA_UNIT_ORDER_CAST_TARGET",
		"DOTA_UNIT_ORDER_CAST_NO_TARGET", "DOTA_UNIT_ORDER_CAST_TOGGLE",
	})
	local ms = Enum.ModifierState
	if ms then
		for _, k in ipairs({
			"MODIFIER_STATE_HEXED", "MODIFIER_STATE_ROOTED",
			"MODIFIER_STATE_COMMAND_RESTRICTED", "MODIFIER_STATE_FEARED",
			"MODIFIER_STATE_TAUNTED", "MODIFIER_STATE_OUT_OF_GAME",
			"MODIFIER_STATE_INVULNERABLE",
		}) do
			local v = ms[k]
			if v ~= nil then ext.ctrl_states[#ext.ctrl_states + 1] = v end
		end
	end
end

function ext.mode()
	return 0
end

function ext.enabled()
	return true
end

function ext.yield_s()
	local ms = tonumber(ui.dodge_yield:Get()) or 550
	if ms < 200 then ms = 200 elseif ms > 1500 then ms = 1500 end
	return ms / 1000
end

function ext.log_once(key, msg)
	if ext.seen_logs[key] then return end
	ext.seen_logs[key] = true
	if Log and Log.Write then Log.Write("[SelfPlay] " .. msg) else print("[SelfPlay] " .. msg) end
end

local function hero_restricted(hero)
	if NPC.IsStunned(hero) or __hero_channel_like(hero) or ext.charging(hero, now()) then return true end
	for _, st in ipairs(ext.ctrl_states) do
		if NPC.HasState(hero, st) then return true end
	end
	return false
end

function ext.probe_umbrella()
	if ext.umb_main and ext.umb_dodge then return end
	local tc = os.clock()
	if ext.umb_probe_next and tc < ext.umb_probe_next then return end
	ext.umb_probe_next = tc + 3
	local function find_switch(paths)
		for _, p in ipairs(paths) do
			local ok, w = pcall(Menu.Find, p[1], p[2], p[3], p[4], p[5], p[6])
			if ok and w and w.Get then return w end
		end
		return nil
	end
	ext.umb_main = ext.umb_main or find_switch({
		{"Miscellaneous", "Other", "Dark Carnival", "Main", "General", "Enable Dark Carnival"},
		{"Miscellaneous", "Other", "Dark Carnival", "", "Main", "Enable Dark Carnival"},
		{"Miscellaneous", "Other", "Dark Carnival", "Main", "Main", "Enable Dark Carnival"},
		{"Miscellaneous", "Dark Carnival", "", "", "Main", "Enable Dark Carnival"},
		{"Miscellaneous", "Dark Carnival", "Main", "", "Main", "Enable Dark Carnival"},
		{"Miscellaneous", "Other", "Dark Carnival", "", "General", "Enable Dark Carnival"},
		{"Miscellaneous", "Other", "Abuse Mini Games", "Dark Carnival", "Main", "Enable Dark Carnival"},
	})
	ext.umb_dodge = ext.umb_dodge or find_switch({
		{"Miscellaneous", "Other", "Dark Carnival", "", "Dodger", "Enable Dodger"},
		{"Miscellaneous", "Other", "Dark Carnival", "", "Main", "Enable Dodger"},
		{"Miscellaneous", "Other", "Dark Carnival", "Main", "Dodger", "Enable Dodger"},
		{"Miscellaneous", "Dark Carnival", "", "", "Dodger", "Enable Dodger"},
		{"Miscellaneous", "Dark Carnival", "", "", "Main", "Enable Dodger"},
		{"Miscellaneous", "Dark Carnival", "Main", "", "Dodger", "Enable Dodger"},
		{"Miscellaneous", "Other", "Abuse Mini Games", "Dark Carnival", "Dodger", "Enable Dodger"},
	})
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

function ext.chg_dodger(off)
	if off then
		if ext.chg_off then
			local tc = os.clock()
			if not ext.custom() or tc < (ext.chg_chk or 0) then return end
			ext.chg_chk = tc + 0.5
			local w = ext.umb_dodge
			local ok, v = pcall(w.Get, w)
			if ok and v == true then pcall(w.Set, w, false) end
			return
		end
		ext.probe_umbrella()
		local w = ext.umb_dodge
		if not w then return end
		local ok, v = pcall(w.Get, w)
		if ok and ((v == true and pcall(w.Set, w, false)) or (v == false and ext.custom())) then
			ext.chg_off = true
			pcall(Config.WriteInt, "dc_pilot", "umb_dodge_held", 1)
			log("charge: umbrella dodger paused")
			ext.umb_note = {at = os.clock(), off = true, why = ext.custom_live and "custom" or "charge"}
			ext.umb_notice()
		end
	elseif ext.chg_off then
		local w = ext.umb_dodge
		if w and not pcall(w.Set, w, true) then return end
		ext.chg_off = nil
		pcall(Config.WriteInt, "dc_pilot", "umb_dodge_held", 0)
		log("charge: umbrella dodger resumed")
		ext.umb_note = {at = os.clock(), off = false}
		ext.umb_notice()
	elseif not ext.held_chk then
		local ok, v = pcall(Config.ReadInt, "dc_pilot", "umb_dodge_held", 0)
		if not ok or v ~= 1 then ext.held_chk = true return end
		ext.probe_umbrella()
		local w = ext.umb_dodge
		if w and pcall(w.Set, w, true) then
			ext.held_chk = true
			pcall(Config.WriteInt, "dc_pilot", "umb_dodge_held", 0)
			log("umbrella dodger restored after unclean exit")
			ext.umb_note = {at = os.clock(), off = false}
		end
	end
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
		pcall(ext.chg_dodger, false)
		ext.umb_probe_next = nil
		ext.probe_umbrella()
		local w = ext.umb_dodge
		if w and pcall(w.Set, w, true) then
			ext.chg_off, ext.held_chk = nil, true
			pcall(Config.WriteInt, "dc_pilot", "umb_dodge_held", 0)
			Log.Write("[CarnivalPilot] Umbrella dodger restored")
		end
		ext.umb_notice()
	end)
end)

function ext.custom()
	return shared.dodger_custom ~= nil and shared.dodger_custom() == true
end

function ext.dodge_step(t, issued)
	if issued and run.anim and t < run.anim.t + run.anim.point then run.anim = nil end
	run.last_move, run.swing = nil, nil
	run.next_order = t + 0.06
	shared.dodge_until = t + 0.06
end

function ext.resume_after_dodge(t)
	run._was_dc_dodge = false
	run.next_order, run.next_think = 0, 0
	run.spot, run.mv, run.flee_lock, run.wd, run.path, run.progress, run.walk_detour, run.walk_direct = nil, nil, nil, nil, nil, nil, nil, nil
	run.breakout, run.body_jam, run.goal_stuck = nil, nil, nil
	shared.goal = nil
	if (shared.dodge_until or 0) <= t + 0.06 then shared.dodge_until = t end
end

function ext.release_dodge()
	ext.custom_live = false
	local dd = run._dodger
	if dd and dd.running then dd.reset() end
	if run._was_dc_dodge then ext.resume_after_dodge(now()) end
end

function ext.on_order(src, data)
	if not ext.enabled() or not data or not in_mode() then return end
	local id = type(data.identifier) == "string" and data.identifier or ""
	local hero = Heroes.GetLocal()
	if not hero or not Entity.IsAlive(hero) then return end
	if data.npc and data.npc ~= hero then return end
	local lp = Players.GetLocal()
	if data.player and lp and data.player ~= lp then return end

	local ord = data.order
	local t = now()
	if src == "prep" and id ~= TAG and not data.queue and (ext.block_orders[ord] or ext.yield_orders[ord])
		and not ((ord == ORDER.DOTA_UNIT_ORDER_CAST_NO_TARGET or ord == ORDER.DOTA_UNIT_ORDER_CAST_TOGGLE) and id ~= "" and not ext.dodge_ids[id]) then ext.foreign_t = t end
	local cmd = ext.last_cmd
	if data.npc ~= hero or (id ~= TAG and id ~= "dc_combo") or not ext.block_orders[ord] or data.queue then
		ext.last_cmd = nil
	elseif src == "prep" then
		local pos = data.position
		ext.last_cmd = {hero = hero, id = id, kind = ord, t = t, target = data.target,
			pos = pos and Vector(pos.x, pos.y, pos.z or 0), owned = false}
	elseif cmd and cmd.hero == hero and cmd.id == id and cmd.kind == ord
		and ((ord == ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET and cmd.target and cmd.target == data.target)
			or (ord ~= ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET and cmd.pos and data.position
				and cmd.pos.x == data.position.x and cmd.pos.y == data.position.y)) then
		cmd.owned = true
	else
		ext.last_cmd = nil
	end
	if id == TAG and src == "added" then
		ext.own_added_seen = true
		ext.sent_confirmed = true
		ext.sent_pending = false
		return
	end
	if ext.own_tags[id] then return end
	local is_manual = false
	if id == "" then
		local xp = type(XHelpers) == "table" and XHelpers.XPlayer
		local clicking = Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE1) or Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE2)
			or (type(xp) == "table" and type(xp.IsPlayerOrder) == "function" and select(2, pcall(xp.IsPlayerOrder, xp, data)) == true)
		if clicking or (src == "added" and t - ext.last_manual_prep < 0.09 and ord == ext.last_manual_order) then
			if src == "prep" then
				ext.last_manual_prep = t
				ext.last_manual_order = ord
			end
			if not (ui.enable:Get() and run.on and ui.yield_manual:Get()) then return end
			if not ext.yield_orders[ord] and ord ~= ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET then return end
			if t - (ext.manual_last or -10) > 0.35 then ext.manual_since = t end
			ext.manual_last = t
			local stream = t - (ext.manual_since or t)
			if stream > 3.0 then return end
			if stream > 0.4 and Entity.GetHealth(hero) < 0.4 * math.max(1, Entity.GetMaxHealth(hero))
				and #fight.enemies(hero, Entity.GetAbsOrigin(hero), 900) > 0 then return end
			is_manual = true
		else
			if not ext.yield_orders[ord] then return end
		end
	else
		if not ext.yield_orders[ord] then return end
		if ext.move_orders[ord] then
			ext.dodge_ids[id] = true
		elseif (ord == ORDER.DOTA_UNIT_ORDER_CAST_NO_TARGET or ord == ORDER.DOTA_UNIT_ORDER_CAST_TOGGLE) and not ext.dodge_ids[id]
			and not id:lower():find("dodg", 1, true) then
			return
		end
	end

	if not is_manual and ext.safe_no_dodge(t) then return end

	local tpos
	if (ord == ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION or ord == ORDER.DOTA_UNIT_ORDER_ATTACK_MOVE) and data.position then
		if data.position.x ~= 0 or data.position.y ~= 0 then tpos = data.position end
	elseif ord == ORDER.DOTA_UNIT_ORDER_MOVE_TO_TARGET and data.target and Entity.IsEntity(data.target) then
		tpos = Entity.GetAbsOrigin(data.target)
	end

	if not is_manual and (id ~= "" or ext.move_orders[ord]) then
		ext.cb_hits = ext.cb_hits + 1
	end
	local dur = ext.yield_s()
	if is_manual then dur = math.max(0.55, dur) end
	ext.trigger(src, t, ord, tpos, dur, is_manual, id, hero)
end

local function ext_clear_line(from, ux, uy, z)
	local px, py = -uy, ux
	for _, step_d in ipairs({60, 120, 180}) do
		local x, y = from.x + ux * step_d, from.y + uy * step_d
		if not GridNav.IsTraversable(Vector(x, y, z)) or (shared.blocked_at and shared.blocked_at(x, y)) then
			return false
		end
		if step_d <= 120 then
			for _, side in ipairs({-32, 32}) do
				local sx, sy = x + px * side, y + py * side
				if not GridNav.IsTraversable(Vector(sx, sy, z)) or (shared.blocked_at and shared.blocked_at(sx, sy)) then
					return false
				end
			end
		end
	end
	return true
end

function ext.post_dodge(hero, t, locked)
	local r = ext.wr_post
	if run.task == "paused" or run.dialog or ext.reason == "manual" or not Entity.IsAlive(hero) then
		ext.wr_post = nil
		return
	end
	if locked then
		if not r or not r.locked or t < r.at then
			if r and not r.locked and t >= r.start then
				run.jl("j_post_dodge", 0, string.format("idle %.3f cmd %.3f elapsed %.3f", r.idle, r.cmd or -1, t-r.start), "interrupted", run.task or "?")
			end
			r = {at=t, locked=true}
			ext.wr_post = r
		end
		if t < (shared.cog_until or 0) then r.wheel = true end
		return
	end
	if not r then return end
	local pos = Entity.GetAbsOrigin(hero)
	if not pos then ext.wr_post = nil return end
	if r.locked then
		ext.wr_released = t
		r.locked, r.start, r.prev, r.idle, r.x, r.y = false, t, t, 0, pos.x, pos.y
		r.tail = ext.last_trigger and ext.last_trigger >= r.at - 0.15 and t - ext.last_trigger or -1
		return
	end
	local dt = t - r.prev
	if dt < 0 or dt > 0.35 then ext.wr_post = nil return end
	if dt < 0.03 then return end
	local elapsed = t - r.start
	local moved = (pos.x-r.x)^2 + (pos.y-r.y)^2 >= 25
	local cast = (fight.last_cast_at or -99) >= r.start
	local busy = hero_restricted(hero)
	local active = moved or NPC.IsAttacking(hero) or cast or busy
	if not active then r.idle = r.idle + dt end
	r.prev = t
	if not r.cmd and (run.last_order_t or -99) >= r.start then r.cmd = run.last_order_t - r.start end
	if active or elapsed >= 5 then
		local why = moved and "move" or cast and "cast" or busy and "control" or active and "attack" or "timeout"
		run.jl("j_post_dodge", 0, string.format("hold %.3f tail %.3f idle %.3f cmd %.3f elapsed %.3f", r.start-r.at, r.tail, r.idle, r.cmd or -1, elapsed), why, run.task or "?", r.wheel and "wheel" or "normal")
		ext.wr_post = nil
	end
end

function ext.tick(hero, t)
	if not ext.enabled() then return end
	ext.chg_dodger(ext.charging(hero, t) or ext.custom_live or ext.custom())
	if not Entity.IsAlive(hero) then
		ext.prev_pos = nil
		ext.target_pos = nil
		ext.sent_pending = false
		ext.kin_streak = 0
		ext.stuck_pos = nil
		ext.stuck_since = 0
		return
	end
	local pos = Entity.GetAbsOrigin(hero)

	if ext.safe_no_dodge(t) and ext.reason ~= "manual" then
		ext.clear_dodge()
		ext.prev_pos = pos
		ext.prev_t = t
		return
	end

	local ds = DODGER_SLEEPS
	if type(ds) == "table" and ext.running_dodger(t) ~= false then
		local destroying_mine = false
		if type(ds.is_destroying_mine) == "function" then
			local ok_m, dm = pcall(ds.is_destroying_mine, hero)
			destroying_mine = (ok_m and dm == true)
		end
		if destroying_mine then
			ext.trigger("dodger_mine", t, nil, nil, 0.28, false, "dodger_mine", hero)
		else
			local all_t = tonumber(ds.ALL) or 0
			local ok_gt, gt = pcall(GameRules.GetGameTime)
			gt = (ok_gt and type(gt) == "number") and gt or 0
			if all_t <= gt or all_t < (ext.last_ds_all or 0) - 5 then
				ext.last_ds_all = all_t
			elseif all_t > (ext.last_ds_all or 0) + 0.01 then
				local rem = all_t - gt
				ext.last_ds_all = all_t
				if rem > 0 and not hero_restricted(hero) then
					local in_bonus = run.encounter ~= "" and run.encounter:find("^bonus_") ~= nil
					local near_threat = in_bonus or (t < (shared.dodge_until or 0))
						or (shared.danger_at and (shared.danger_at(pos.x, pos.y, true) or 0) > 0)
						or #fight.enemies(hero, pos, 1600) > 0
					if near_threat then
						ext.trigger("dodger_sleep", t, nil, nil, math.min(rem + 0.05, 2.5), false, "dodger_sleep", hero)
					end
				end
			end
		end
	end

	if ext.sent_pending and ext.own_added_seen and not ext.sent_confirmed and t - ext.sent_at >= 0.18 then
		local age = t - ext.sent_at
		local sk = ext.sent_kind
		ext.sent_pending = false
		if age < 0.45 and t >= ext.block_cd and ext.block_orders[sk] and not hero_restricted(hero) then
			local in_bonus = run.encounter ~= "" and run.encounter:find("^bonus_") ~= nil
			local near_threat = in_bonus or (shared.danger_at and (shared.danger_at(pos.x, pos.y, true) or 0) > 0)
				or #fight.enemies(hero, pos, 1500) > 0
			if near_threat then
				ext.block_cd = t + 0.30
				ext.trigger("blocked", t, sk, nil, math.min(ext.yield_s(), 0.45), false, "order_blocked", hero)
			end
		end
	elseif ext.sent_pending and t - ext.sent_at >= 0.5 then
		ext.sent_pending = false
	end

	local dodging = t < (shared.dodge_until or 0)
	if dodging and ext.target_pos then
		local d = (ext.target_pos - pos):Length2D()
		if d > 60 and NPC.IsRunning(hero) and t < ext.target_max_until then
			if not ext.prev_tpos_d or d < ext.prev_tpos_d - 6 then
				ext.stall_ticks = 0
				local next_u = math.min(ext.target_max_until, t + 0.25)
				if next_u > (shared.dodge_until or 0) then shared.dodge_until = next_u end
			else
				ext.stall_ticks = ext.stall_ticks + 1
			end
			ext.prev_tpos_d = d
		elseif (d <= 60 or not NPC.IsRunning(hero)) and t - ext.target_started >= (d <= 60 and 0.15 or 0.45) then
			shared.dodge_until = math.min(shared.dodge_until or t, t + 0.10)
			ext.target_pos = nil
			ext.prev_tpos_d = nil
		end
	elseif not dodging then
		ext.target_pos = nil
		ext.prev_tpos_d = nil
		ext.reason = nil
		ext.kin_max_until = 0
	end

	local is_phys_bonus = run.encounter ~= "" and run.encounter:find("^bonus_") ~= nil and run.encounter ~= "bonus_player_battle"
	local skip_kin = run.task == "sideshow" or is_phys_bonus or run.in_airlock
		or run.dialog ~= nil or hero_restricted(hero) or (t - ext.last_ext_cast < 0.5) or ext.custom()
	if ext.prev_pos and not skip_kin then
		local dt = t - ext.prev_t
		if dt >= 0.06 and dt <= 0.30 then
			local dx, dy = pos.x - ext.prev_pos.x, pos.y - ext.prev_pos.y
			local step = math.sqrt(dx * dx + dy * dy)
			if step > 220 then
				ext.kin_streak = 0
			elseif dodging and ext.kin_max_until > t and not ext.target_pos and NPC.IsRunning(hero) and step >= 26 then
				local ux, uy = dx / step, dy / step
				if ux * ext.kin_dir_x + uy * ext.kin_dir_y > 0.65 then
					local next_u = math.min(ext.kin_max_until, t + 0.22)
					if next_u > (shared.dodge_until or 0) then shared.dodge_until = next_u end
				end
			elseif not dodging and ext.last_cmd and ext.last_cmd.id ~= "dc_combo" and NPC.IsRunning(hero) and step >= 26 then
				local cmd = ext.last_cmd
				local age = t - cmd.t
				if age >= 0.14 and age <= 1.2 then
					local ux, uy = dx / step, dy / step
					local pstep = math.sqrt(ext.prev_dx * ext.prev_dx + ext.prev_dy * ext.prev_dy)
					local aligned = pstep < 10 or ((ux * ext.prev_dx + uy * ext.prev_dy) / pstep > 0.5)
					local suspect = nil
					if cmd.kind == ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET and cmd.target and Entity.IsEntity(cmd.target) and Entity.IsAlive(cmd.target) then
						local tp = Entity.GetAbsOrigin(cmd.target)
						local tx, ty = tp.x - ext.prev_pos.x, tp.y - ext.prev_pos.y
						local td = math.sqrt(tx * tx + ty * ty)
						local ar = (NPC.GetAttackRange(hero) or 150) + (NPC.GetHullRadius(hero) or 24) + (NPC.GetHullRadius(cmd.target) or 24)
						if td > 1 and td <= ar + 75 and (ux * tx + uy * ty) / td < 0.25 then
							suspect = "kin_atk"
						end
					elseif ext.cb_hits == 0 and step >= 34 and cmd.pos
						and (cmd.kind == ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION or cmd.kind == ORDER.DOTA_UNIT_ORDER_ATTACK_MOVE) then
						local tx, ty = cmd.pos.x - ext.prev_pos.x, cmd.pos.y - ext.prev_pos.y
						local td = math.sqrt(tx * tx + ty * ty)
						if td > 140 then
							local cux, cuy = tx / td, ty / td
							if (ux * cux + uy * cuy) < -0.087 and ext_clear_line(ext.prev_pos, cux, cuy, pos.z) then
								suspect = "kin_move"
							end
						end
					end
					if suspect and aligned then
						ext.kin_streak = ext.kin_streak + 1
						if ext.kin_streak >= 2 then
							local dur = ext.yield_s()
							ext.kin_dir_x, ext.kin_dir_y = ux, uy
							ext.kin_max_until = t + math.max(0.85, dur * 1.6)
							ext.trigger(suspect, t, "kinematic", nil, dur, false, suspect, hero)
						end
					else
						ext.kin_streak = 0
					end
				else
					ext.kin_streak = 0
				end
			else
				ext.kin_streak = 0
			end
			ext.prev_dx, ext.prev_dy = dx, dy
		else
			ext.kin_streak = 0
			ext.prev_dx, ext.prev_dy = 0, 0
		end
	else
		ext.kin_streak = 0
	end
	ext.prev_pos = Vector(pos.x, pos.y, pos.z)
	ext.prev_t = t
end

function ext.reset()
	ext.chg_dodger(false)
	ext.chg_t, ext.chg_since = nil, nil
	ext.wr_post, ext.wr_guard, ext.wr_released, run.combat_approach = nil, nil, nil, nil
	ext.sent_pending = false
	ext.sent_confirmed = false
	ext.sent_kind = nil
	ext.reason = nil
	ext.target_pos = nil
	ext.prev_tpos_d = nil
	ext.stall_ticks = 0
	ext.last_cmd = nil
	ext.prev_pos = nil
	ext.prev_t = -10
	ext.prev_dx, ext.prev_dy = 0, 0
	ext.kin_streak = 0
	ext.kin_max_until = 0
	ext.cb_hits = 0
	ext.own_added_seen = false
	ext.seen_logs = {}
	ext.umb_warn_logged = false
	ext.ignore_until = 0
	ext.xr_t, ext.xr_d, ext.xr_last = nil, nil, nil
	ext.stuck_pos = nil
	ext.stuck_since = 0
	ext.leave_seen_allies = {}
	ext.leave_dc_since = {}
	ext.leave_start_t = nil
	ext.leave_countdown_at = nil
	ext.leave_next_poll = 0
	ext.leave_source, ext.sess_safe, ext.sess_safe_reason = nil, false, nil
	ext.last_trigger, ext.last_ext_cast, ext.last_manual_prep, ext.last_manual_order = -10, -10, -10, nil
	ext.block_cd, ext.umb_next_poll = 0, 0
	ext.foreign_t, ext.manual_last, ext.manual_since, ext.break_last, ext.break_n = nil, nil, nil, nil, nil
	ext.other_yield, ext.uni_yield = nil, nil
	ext.dodge_ids = {}
	shared.dodge_until = 0
end

ext.SAFE_CHAT_EVENTS = {
	[21] = true, CHAT_MESSAGE_SAFE_TO_LEAVE = true,
	[40] = true, CHAT_MESSAGE_SAFE_TO_LEAVE_ABANDONER = true,
	[48] = true, CHAT_MESSAGE_SAFE_TO_LEAVE_ABANDONER_EARLY = true,
	[82] = true, CHAT_MESSAGE_CAN_QUIT_WITHOUT_ABANDON = true,
}
ext.UNSAFE_CHAT_EVENTS = {
	[83] = true, CHAT_MESSAGE_RANKED_GAME_STILL_SCORED_LEAVERS_GET_LOSS = true,
}

function ext.on_chat_event(kind)
	if kind == nil then return end
	if not in_mode() then return end
	if ext.SAFE_CHAT_EVENTS[kind] then
		if not ext.sess_safe then
			Log.Write("[SelfPlay session] Матч Safe to Leave (chat event " .. tostring(kind) .. ")")
		end
		ext.sess_safe = true
		ext.sess_safe_reason = "chat:" .. tostring(kind)
	elseif ext.UNSAFE_CHAT_EVENTS[kind] then
		if ext.sess_safe then
			Log.Write("[SelfPlay session] Получено chat event 83 (still scored); снимаем флаг safe до проверки DOTAPlay")
		end
		ext.sess_safe, ext.sess_safe_reason = false, nil
		if ext.leave_source == "chat" then
			ext.leave_countdown_at, ext.sess_want_leave = nil, false
		end
	end
end

function ext.hope_clear()
	local h = ext.hope
	if h then h.samples, h.alone_since, h.bad_since = {}, nil, nil end
	if ext.hopeless_at then
		ext.hopeless_at = nil
		if ext.leave_source == "solo" then ext.leave_countdown_at, ext.leave_source = nil, nil end
		Log.Write("[SelfPlay] Слив отменён: ситуация изменилась.")
	end
end

function ext.check_hopeless_solo(hero, t, boss)
	local h = ext.hope
	if not h then
		h = {samples = {}, next = 0}
		ext.hope = h
	end
	if not (ui.surrender and ui.surrender:Get()) then
		if h.alone_since or ext.hopeless_at then ext.hope_clear() end
		return
	end
	local gap = h.seen ~= nil and (t - h.seen > 3 or t < h.seen)
	h.seen = t
	if gap or GameRules.IsPaused() then
		h.next = 0
		if h.alone_since or ext.hopeless_at then ext.hope_clear() end
		return
	end
	if t < h.next and h.next - t <= 1.5 then return end
	h.next = t + 1.0
	if run.in_airlock or not Entity.IsAlive(hero)
		or not (boss and Entity.IsEntity(boss) and Entity.IsAlive(boss)) then
		ext.hope_clear()
		return
	end
	local my_team = Entity.GetTeamNum(hero)
	local allies, alive = 0, 0
	for _, a in ipairs(Heroes.GetAll() or {}) do
		if a and a ~= hero and Entity.IsEntity(a) and Entity.GetTeamNum(a) == my_team
			and not NPC.IsIllusion(a) and not Entity.IsDormant(a) then
			allies = allies + 1
			local rv = not Entity.IsAlive(a) and NPC.GetAbility(a, "dark_carnival_respawn")
			if Entity.IsAlive(a) or (rv and not Ability.IsHidden(rv)) then alive = alive + 1 end
		end
	end
	if allies == 0 or alive > 0 then
		ext.hope_clear()
		return
	end
	h.alone_since = h.alone_since or t
	if t - h.alone_since < 20 then return end
	local inv = Enum.ModifierState and Enum.ModifierState.MODIFIER_STATE_INVULNERABLE
	if inv and NPC.HasState(boss, inv) then
		h.samples, h.bad_since = {}, nil
		return
	end
	local hp, mx = Entity.GetHealth(boss) or 0, Entity.GetMaxHealth(boss) or 1
	local s = h.samples
	s[#s + 1] = {t = t, hp = hp}
	while #s > 0 and t - s[1].t > 40 do table.remove(s, 1) end
	if #s < 2 or t - s[1].t < 15 then return end
	local dps = (s[1].hp - hp) / (t - s[1].t)
	local limit = (ui.surrender_time and ui.surrender_time:Get()) or 300
	local proj = dps > 1 and (hp / dps) or 1e9
	if not (proj > limit and (hp / math.max(1, mx)) > 0.15) then
		h.bad_since = nil
		if ext.hopeless_at then ext.hope_clear() end
		return
	end
	h.bad_since = h.bad_since or t
	if t - h.bad_since >= 10 and not ext.hopeless_at then
		local ok_m, mid = pcall(GameRules.GetMatchID)
		if ext.leave_failed_match and ok_m and mid == ext.leave_failed_match then return end
		ext.hopeless_at = t + 6
		Log.Write(string.format("[SelfPlay] Слив: один в живых, босс %d/%d HP, ДПС %.0f, нужно ~%s с (лимит %d). Выход через 6с (пауза = отмена).",
			math.floor(hp), math.floor(mx), dps, proj > 1e8 and "inf" or tostring(math.floor(proj)), math.floor(limit)))
	end
end

function ext.set_session_status(text)
	if ext.sess_status == text then return end
	ext.sess_status = text
	if ui.leave_status then
		pcall(function() ui.leave_status:ForceLocalization(S.session_lbl .. text) end)
	end
end

function ext.activate_play_btn(play, id)
	if not (play and Engine and Engine.RunScript) then return false end
	local js = "(function(){var b=$('#" .. id .. "');if(b&&b.IsValid&&b.IsValid()&&b.visible!==false&&b.enabled!==false){$.DispatchEvent('Activated',b,'mouse');return;}var c=$.GetContextPanel();if(c&&c.FindChildTraverse){var p=c.FindChildTraverse('" .. id .. "');if(p&&p.IsValid&&p.IsValid()&&p.visible!==false&&p.enabled!==false){$.DispatchEvent('Activated',p,'mouse');}}})();"
	local ok = pcall(Engine.RunScript, js, play)
	return ok == true
end

function ext.press_safe_leave(play, allow_leave_button, open)
	shared.tg_safe_leave = true
	if not (Engine and Engine.RunScript) then return end
	local js = string.format([[(function(){
		var play = $.GetContextPanel(), root = play;
		while (root.GetParent()) root = root.GetParent();
		var pm = root.FindChildTraverse('PopupManager');
		if (!pm || play.BHasClass('CanAbandonGame')) return;
		function shown(p) {
			return p && p.IsValid() && p.visible && p.actuallayoutwidth > 2 && p.actuallayoutheight > 2;
		}
		var popup, flow = '%s', key = 'CarnivalPilotLeaveFlow';
		for (var i = 0; i < pm.GetChildCount(); i++) {
			var child = pm.GetChild(i);
			if (!shown(child)) continue;
			if (popup) {
				play.SetAttributeString(key, '');
				return;
			}
			popup = child;
		}
		if (popup) {
			if (play.GetAttributeString(key, '') !== flow) return;
			var leaveDialog = /^(?:DOTAPopup|Popup)(?:Confirm)?(?:SafeLeave|LeaveGame|SafeLeaveGame)$/;
			if ((!leaveDialog.test(popup.id) && !leaveDialog.test(popup.paneltype))
				|| shown(popup.FindChildTraverse('AbandonButton'))) {
				play.SetAttributeString(key, '');
				return;
			}
			var ids = ['SafeLeaveButton', 'LeaveButton', 'OKButton', 'ConfirmButton', 'SubmitButton'];
			for (var j = 0; j < ids.length; j++) {
				var confirm = popup.FindChildTraverse(ids[j]);
				if (shown(confirm) && confirm.enabled) {
					play.SetAttributeString(key, '');
					$.DispatchEvent('Activated', confirm, 'mouse');
					return;
				}
			}
		} else if (%s) {
			var button = play.FindChildTraverse('SafeLeaveButton');
			if ((!shown(button) || !button.enabled) && %s) button = play.FindChildTraverse('LeaveGameButton');
			if (shown(button) && button.enabled) {
				play.SetAttributeString(key, flow);
				$.DispatchEvent('Activated', button, 'mouse');
			}
		}
	})();]], tostring(ext.leave_dash_started), tostring(open), tostring(allow_leave_button))
	pcall(Engine.RunScript, js, play)
end

local function combo_held()
	if run._combo_en == nil then
		run._combo_en = PAGES.find(PAGES.fight, "Combo", "Enable") or false
	end
	local enabled = run._combo_en
	return enabled ~= false and enabled:Get() and shared.combo_down ~= nil and shared.combo_down()
end

function ext.check_auto_leave(hero, t)
	if not ui.enable:Get() or not run.on or GameRules.IsPaused() or combo_held() then
		ext.leave_countdown_at = nil
		return false
	end
	if in_mode() then ext.sess_was_dc = true end

	local safe_on = ui.safe_leave and ui.safe_leave:Get()
	local mode = ui.auto_leave and ui.auto_leave:Get() or 0
	if ext.leave_source == "chat" and not (safe_on and ext.sess_safe)
		or ext.leave_source == "allies" and mode == 0 then
		ext.leave_countdown_at = nil
	end
	local real_now = os.clock()
	if real_now < (ext.sess_next_leave or 0) then return false end
	local safe_go = safe_on and ext.sess_safe
	if safe_go and ext.safe_failed_match then
		local ok_sf, sfid = pcall(GameRules.GetMatchID)
		if (ok_sf and sfid == ext.safe_failed_match) or (ext.safe_failed_match == -1 and real_now - (ext.safe_failed_at or 0) < 1800) then safe_go = false end
	end
	if safe_go then
		if not ext.leave_countdown_at then
			ext.leave_countdown_at, ext.leave_source = t + 5, "chat"
			ext.leave_dash_safe_gc = false
			Log.Write("[SelfPlay session] Safe to Leave — выход через 5с (нажмите паузу для отмены).")
		end
	elseif ext.hopeless_at then
		if ext.leave_source == "solo" and not ext.leave_countdown_at then
			ext.hope_clear()
			return false
		end
		ext.leave_countdown_at, ext.leave_source = ext.hopeless_at, "solo"
		ext.leave_dash_safe_gc = false
	else
		if mode == 0 then
			ext.leave_countdown_at = nil
			return false
		end
		if ext.leave_failed_match then
			local ok_fm, fmid = pcall(GameRules.GetMatchID)
			if ok_fm and fmid == ext.leave_failed_match then
				ext.leave_countdown_at = nil
				return false
			end
		end
		if not ext.leave_start_t then ext.leave_start_t = t end
		if t >= (ext.leave_next_poll or 0) or (ext.leave_countdown_at and t >= ext.leave_countdown_at) then
			local checked = false
			ext.leave_next_poll = t + 1.5
			local lp = Players.GetLocal()
			local my_team = hero and Entity.GetTeamNum(hero) or (lp and Entity.GetTeamNum(lp))
			if my_team and Players and Players.GetAll and Player and Player.GetPlayerData then
				local ok_all, plist = pcall(Players.GetAll)
				if ok_all and type(plist) == "table" then
					checked = true
					local seen = ext.leave_seen_allies
					local dc_since = ext.leave_dc_since
					local dc_wait = ui.leave_dc_wait and ui.leave_dc_wait:Get() or 240
					local total, left_cnt, abandoned_cnt = 0, 0, 0
					for _, p in ipairs(plist) do
						if p ~= lp then
							local ok_tm, pteam = pcall(Entity.GetTeamNum, p)
							if ok_tm and pteam == my_team then
								local ok_pd, pd = pcall(Player.GetPlayerData, p)
								if ok_pd and type(pd) == "table" and pd.valid ~= false and not pd.fakeClient then
									local ok_id, pid = pcall(Player.GetPlayerID, p)
									local key = (ok_id and pid ~= nil) and pid or Entity.GetIndex(p)
									local cs = tonumber(pd.connectionState) or 0
									if cs == 2 or cs == 3 or cs == 4 or cs == 6 then
										seen[key] = true
									end
									if seen[key] then
										total = total + 1
										if cs == 4 or cs == 6 then
											left_cnt = left_cnt + 1
											abandoned_cnt = abandoned_cnt + 1
											dc_since[key] = nil
										elseif cs == 3 then
											if not dc_since[key] then dc_since[key] = t end
											if t - dc_since[key] >= dc_wait then
												left_cnt = left_cnt + 1
											end
										else
											dc_since[key] = nil
										end
									end
								end
							end
						end
					end
					local need = (mode == 1 and total) or (mode == 2 and 2) or 1
					local triggered = (t - ext.leave_start_t >= 45) and total >= 1 and left_cnt >= need
					if triggered then
						ext.leave_dash_safe_gc = (total >= 1 and abandoned_cnt >= total)
						if not ext.leave_countdown_at then
							ext.leave_countdown_at, ext.leave_source = t + 15, "allies"
							Log.Write(string.format(
								"[SelfPlay] Авто-выход через 15с: вышли %d/%d союзников (abandon=%d). Нажмите паузу для отмены.",
								math.floor(left_cnt), math.floor(total), math.floor(abandoned_cnt)))
						end
					elseif ext.leave_countdown_at then
						Log.Write("[SelfPlay] Авто-выход отменён: союзник вернулся в игру.")
						ext.leave_countdown_at = nil
					end
				end
			end
			if not checked then ext.leave_countdown_at = nil end
		end
	end
	if ext.leave_countdown_at then
		local rem = math.ceil(ext.leave_countdown_at - t)
		if rem <= 0 then
			ext.leave_countdown_at = nil
			ext.sess_want_leave = (ui.leave_abandon == nil or ui.leave_abandon:Get())
			ext.sess_leave_since = nil
			ext.sess_next_press = 0
			ext.sess_next_leave = real_now + 10
			ext.leave_dash_started = real_now
			ext.leave_dash_until = real_now + 35
			ext.leave_dash_gc_sent = false
			local ok_dm, dmid = pcall(GameRules.GetMatchID)
			ext.leave_dc_match = ((ext.leave_source == "allies" or ext.leave_source == "solo") and ok_dm and dmid ~= nil and dmid ~= 0) and dmid or nil
			ext.hopeless_at = nil
			shared.leaving_at = os.clock()
			ext.leave_dc_chat = ext.leave_source == "chat" and ((ok_dm and dmid ~= nil and dmid ~= 0) and dmid or -1) or nil
			if ext.leave_source == "solo" then ext.leave_source = nil end
			Log.Write(string.format("[SelfPlay session] Выполняем disconnect (safe=%s, reason=%s).",
				tostring(ext.sess_safe), tostring(ext.sess_safe_reason or "allies_left")))
			if Engine and Engine.ExecuteCommand then
				pcall(Engine.ExecuteCommand, "disconnect")
			end
			return true
		end
		set_task("leaving", math.max(1, rem))
	end
	return false
end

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


local function order(kind, target, pos, ability, skip_clip)
	local hero, player = hero_and_player()
	if not hero or not player then return false end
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
	if run._dodger and shared.dc_dodger_native_active and not skip_clip and run.encounter ~= "bonus_tight_rope" and ext.custom()
		and (kind == ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION or kind == ORDER.DOTA_UNIT_ORDER_ATTACK_MOVE or (kind == ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET and target)) then
		local act, np = run._dodger.filter_order(hero, kind, target, pos, run._dctx and run._dctx.diff or 3, run._dctx)
		if act == "block" then
			if NPC.IsRunning(hero) and t >= (run.hazard_hold or 0) then
				run.hazard_hold = t + 0.15
				pcall(Player.PrepareUnitOrders, player, ORDER.DOTA_UNIT_ORDER_HOLD_POSITION, nil, Vector(0, 0, 0), nil, ISSUER, hero, false, false, cb, true, TAG)
			end
			run.last_move, shared.goal = nil, nil
			run.next_order = t + 0.06
			return false
		elseif act == "redirect" and np then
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
	local ok_nm, nm = pcall(function()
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
		run.recent_dispatch = {hero = hero, at = t, kind = kind, room = run.encounter, task = run.task, pos = pos, target = target}
	end
	run.next_order = now() + 0.15
	run.last_order_t = now()
	return true
end

local function move_to(pos, attack_move)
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
	if last and last.pos and last.attack == attack_move and (last.pos - pos):Length2D() < 60 and t < (last.until_t or 0) then
		if NPC.IsRunning(hero) then return end
		if NPC.IsStunned(hero) and last.sent_t and t >= last.sent_t and t < last.sent_t + 0.45 then return end
	end
	if order(attack_move and ORDER.DOTA_UNIT_ORDER_ATTACK_MOVE or ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, pos) ~= true then return end
	run.last_move = {pos = pos, attack = attack_move, until_t = t + 1.5, sent_t = t}
	shared.goal = {x = pos.x, y = pos.y, until_t = t + 2}
end

local path_length

