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

local function stalled(pos, goal, patience, loiter)
	local p = run.progress
	local d = path_length and path_length(pos, goal) or (pos - goal):Length2D()
	local t = now()
	if not p or (p.goal - goal):Length2D() > 200 then
		p = {goal = goal, best = d, best_pos = pos, since = t, move_x = pos.x, move_y = pos.y, moved_at = t}
		run.progress = p
	end
	if math.sqrt((pos.x - p.move_x) ^ 2 + (pos.y - p.move_y) ^ 2) > 100 then
		p.move_x, p.move_y, p.moved_at = pos.x, pos.y, t
	end
	if d < p.best - 100 then p.best, p.best_pos, p.since = d, pos, t end
	local still_walking = (t - p.moved_at) < 3.5 and (t - p.since) < (patience or 6) * 2.5
	if loiter and d > 700 then
		local L = run.loiter
		if (run.atk_order_t or 0) > t then run.atk_order_t = nil end
		if not L or t - L.last > 2.5 or t < L.last then
			L = {x = pos.x, y = pos.y, t = t, last = t, hold = 0}
			run.loiter = L
		end
		L.last = t
		if t < L.hold and L.fired and L.fired ~= loiter then
			L.fired = nil
			return true, p.best_pos, t - p.since
		end
		if not L.g then L.g, L.b = goal, d elseif (goal - L.g):Length2D() > 200 then L.mix = true end
		if (pos.x - L.x) ^ 2 + (pos.y - L.y) ^ 2 > 810000 or (run.atk_order_t or 0) > L.t or (not L.mix and d < L.b - 400) then
			L.x, L.y, L.t, L.g, L.b, L.mix = pos.x, pos.y, t, goal, d, nil
		elseif t - L.t > (patience or 6) + 4 then
			log("loiter: no net progress", loiter, string.format("%.1fs near %.0f,%.0f", t - L.t, L.x, L.y))
			L.hold, L.fired, L.x, L.y, L.t, L.g, L.mix = t + 1.5, loiter, pos.x, pos.y, t, nil, nil
			return true, p.best_pos, t - p.since
		end
	end
	return (not still_walking) and (t - p.since > (patience or 6)), p.best_pos, t - p.since
end

local walk_to

local function talk_to(npc)
	local last = run.last_move
	local t = now()
	local hero = Heroes.GetLocal()
	local pos, npos = Entity.GetAbsOrigin(hero), Entity.GetAbsOrigin(npc)
	local d = (npos - pos):Length2D()
	if d > 400 and (t >= (run.talk_direct_until or 0) or run.talk_direct_npc ~= Entity.GetIndex(npc)) then
		local w, dt = run.walk, run.walk_detour
		local is_shop = NPC.GetUnitName(npc) == SHOPKEEPER
		local blocked = (dt ~= nil and (dt.goal - npos):Length2D() < 340) or (w ~= nil and (w.goal - npos):Length2D() < 160 and (w.stalls or 0) > 0)
		if blocked or (is_shop and d > 1200) or stalled(pos, npos, 3) then
			run.talk_direct_until, run.talk_direct_npc, run.progress, run.walk_detour, run.path, last = t + 20, Entity.GetIndex(npc), nil, nil, nil, nil
			log(is_shop and "shop: engine walk" or "talk: engine walk", string.format("d=%.0f", d), blocked and "blocked" or "")
		else
			walk_to(npos)
			return
		end
	end
	if last and last.npc == npc and t < (last.until_t or 0) then return end
	order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_TARGET, npc)
	run.last_move = {npc = npc, pos = Entity.GetAbsOrigin(npc), until_t = t + 1.5}
end

local plates = {}

local hud_cache = {}
local function hud_panel(id)
	local p = hud_cache[id]
	if p and p:IsValid() then return p end
	local root = Panorama.GetPanelByName("DotaHud", false)
	p = root and root:FindChildTraverse(id)
	hud_cache[id] = p
	return p
end

local function read_hud()
	local was_airlock = run.in_airlock
	local game_hud = hud_panel("DarkCarnivalGameHUD")
	run.in_airlock = ext.airlock_hud(game_hud ~= nil and game_hud:HasClass("Airlock"))
	shared.in_airlock = run.in_airlock
	if run.in_airlock and not was_airlock then
		run.exit_push, run.exit_push_ban, run.exit_blocked_goal, run.route_deadline = nil, nil, nil, nil
		run.route_grid, run.bad_targets, run.nav_stick = nil, nil, nil
		local hero = Heroes.GetLocal()
		ext.clear_dodge()
		run.talked, run.visits, run.talk_retries, run.shop_finishes = {}, {}, {}, {}
		run.talk_watch, run.airlock_at, run.backstage_since, run.plate_direct_until = nil, now(), nil, nil
		run.talk_direct_until, run.shop_closed, run.walk_direct = nil, nil, nil
		run.barrier_cache, run.barrier_locked, run.barrier_tgt, run.in_vestibule, run.exit_commit_until = nil, nil, nil, nil, nil
		run.to_exit_lock, run.flee_lock, run.breakout, run.body_jam, run.body_trapped_until, run.body_trapped_pos, run.exit_jam = nil, nil, nil, nil, nil, nil, nil
		run.plate_unmet_since, run.shop_click_at = nil, nil
		run.wall_cells, run.path, run.last_move = nil, nil, nil
		run.plate_try, run.plate_spot, run.plate_arrived = 0, nil, nil
		run.backstage_open, run.ten_left, run.timed_stage = false, nil, nil
		run.boss_samples, run.boss_hopeless, run.survive_boss = nil, nil, nil
		run.stage_teleported = false
		run.airlock, run.arrow, run.exit_cache, run.exit_last = nil, nil, nil, nil
		run.exit_min_dist, run.finale_commit_until = nil, nil
		run.wall_cells, run.wall_version = nil, (run.wall_version or 0) + 1
		run.path, run.progress, run.spot, run.last_move = nil, nil, nil, nil
		run.bad_airlocks, run.entry_airlocks = {}, {}
		run.bad_airlock_npcs, run.cur_airlock_seen, run.approach_watch, run.explore_pt, run.explore_prev = {}, {npcs = {}, als = {}}, nil, nil, nil
		run.explore_steps, run.plate_settled, run.plate_recheck, run.plate_ready_cnt = 0, nil, nil, 0
		run.plate_lock_until = nil
		run.opened_chests, run.chest_watch, run.chest_loot_until = {}, nil, nil
		run.pickup_watch, run.pickup_skip_temp, run.pickup_skip, run.pickup_meta = nil, {}, {}, nil
		run.loot_crate_skip, run.quest_chest_retry = nil, nil
		run.airlock_entry = hero and Entity.GetAbsOrigin(hero) or nil
		run.last_al_pos = run.airlock_entry
		if run.airlock_entry and plates.mark_entry_airlock then
			plates.mark_entry_airlock(run.airlock_entry)
		end
		Config.WriteString("dc_shared", "shop_done", "")
	elseif run.in_airlock and was_airlock then
		local hero = Heroes.GetLocal()
		if hero then
			local hpos = Entity.GetAbsOrigin(hero)
			if run.last_al_pos and (hpos - run.last_al_pos):Length2D() > 1400 then
				if plates.retire_airlock then plates.retire_airlock() end
				run.airlock_entry = hpos
				run.bad_airlocks, run.entry_airlocks, run.bad_airlock_npcs = {}, {}, {}
				run.cur_airlock_seen, run.approach_watch, run.explore_pt = {npcs = {}, als = {}}, nil, nil
		run.explore_steps, run.plate_settled, run.plate_recheck, run.plate_ready_cnt = 0, nil, nil, 0
				run.plate_spot, run.plate_arrived, run.path = nil, nil, nil
			run.nav_stick = nil
				run.nav_cache, run.nav_cache_n, run.path_ok_cache, run.ent_cache, run.walk_detour, run.walk_osc = nil, 0, nil, nil, nil, nil
				if plates.mark_entry_airlock then plates.mark_entry_airlock(hpos) end
			end
			run.last_al_pos = hpos
			if plates.track_airlock_entities then plates.track_airlock_entities(hero) end
		end
	elseif was_airlock and not run.in_airlock then
		run.barrier_cache, run.barrier_locked, run.barrier_tgt, run.in_vestibule, run.exit_commit_until = nil, nil, nil, nil, nil
		run.to_exit_lock, run.flee_lock, run.breakout, run.body_jam, run.body_trapped_until, run.body_trapped_pos, run.exit_jam = nil, nil, nil, nil, nil, nil, nil
		run.exit_min_dist, run.finale_commit_until = nil, nil
		run.plate_unmet_since, run.shop_click_at = nil, nil
		run.wall_cells, run.path, run.last_move, run.channel_wait = nil, nil, nil, nil
		if plates.retire_airlock then plates.retire_airlock() end
		local lh = Heroes.GetLocal()
		run.stage_start_at = now()
		run.stage_start_pos = lh and Entity.GetAbsOrigin(lh) or run.last_al_pos
		run.stage_teleported = false
		run.backstage_open, run.backstage_event, run.ten_left, run.backstage_since, run.timed_stage, run.greedy_until = false, false, nil, nil, nil, nil
		run.had_boss_obj, run.had_survive_obj, run.boss_killed, run.boss_killed_at = false, false, false, nil
		run.boss_samples, run.boss_hopeless, run.survive_boss = nil, nil, nil
		run.last_boss_pos, run.boss_center_pt = nil, nil
		run.opened_chests, run.chest_watch, run.chest_loot_until = {}, nil, nil
		run.loot_crate_skip, run.quest_chest_retry = nil, nil
		run.pickup_watch, run.pickup_skip_temp, run.pickup_skip, run.pickup_meta = nil, {}, {}, nil
		run.airlock, run.arrow, run.exit_cache, run.exit_last = nil, nil, nil, nil
		run.hold, run.hold_override, run.safe = nil, nil, nil
		run.plate_try, run.plate_spot, run.plate_arrived, run.plate_direct_until, run.plate_lock_until = 0, nil, nil, nil, nil
		run.wall_cells, run.wall_version = nil, (run.wall_version or 0) + 1
		run.nav_cache, run.nav_cache_n, run.path_ok_cache, run.walk_detour, run.walk_direct, run.walk_osc = nil, 0, nil, nil, nil, nil
		run.route_grid, run.bad_targets, run.nav_stick = nil, nil, nil
		run.ent_cache = nil
		run.path, run.progress, run.spot, run.last_move = nil, nil, nil, nil
		run.airlock_entry, run.entry_airlocks, run.bad_airlocks = nil, {}, {}
		run.bad_airlock_npcs, run.cur_airlock_seen, run.approach_watch, run.explore_pt, run.last_al_pos, run.explore_prev = {}, {npcs = {}, als = {}}, nil, nil, nil, nil
		run.explore_steps, run.plate_settled, run.plate_recheck, run.plate_ready_cnt = 0, nil, nil, 0
		run.plate_avoid, run.plate_entered_at, run.plate_overlap_since = nil, nil, nil
		run.escort_vip, run.escort_since, run.escort_rocks, run.escort_watch, run.escort_roam, run.escort_waiting = nil, nil, nil, nil, nil, nil
		if run.side_reset then run.side_reset() end
		if run.sready_reset then run.sready_reset(run.encounter or "") end
		if plates.get_scene_lists then plates.get_scene_lists(true) end
	end
	local prev_enc = run.encounter or ""
	run.encounter = ""
	for _, class in ipairs(game_hud and game_hud:GetClassList() or {}) do
		if class:find("^combat_") or class:find("^bonus_") or class:find("^sideshow_") or class:find("^minigame_") then
			run.encounter = class
		end
	end
	do
		local lh_tp = Heroes.GetLocal()
		if lh_tp and Entity.IsAlive(lh_tp) then
			local hp_tp = Entity.GetAbsOrigin(lh_tp)
			local jump = run.last_hero_pos and (hp_tp - run.last_hero_pos):Length2D() or 0
			local room_changed = was_airlock or (run.encounter ~= "" and run.encounter ~= prev_enc)
			if was_airlock or run.in_airlock or run.encounter ~= prev_enc then fight.last_blink = nil end
			if jump > 950 then
				local blink = fight.last_blink
				fight.last_blink = nil
				local age = blink and now() - blink.at
				local landed = blink and blink.hero == lh_tp and age >= 0 and age <= 1.5
					and (hp_tp.x - blink.x)^2 + (hp_tp.y - blink.y)^2 <= 160^2
				if not run.in_airlock and (room_changed or not landed) then
					run.prev_room_pos = Vector(run.last_hero_pos.x, run.last_hero_pos.y, run.last_hero_pos.z or 0)
					if plates.retire_airlock then plates.retire_airlock(run.prev_room_pos) end
					run.stage_start_pos = hp_tp
					run.stage_start_at = now()
					run.stage_teleported = true
					run.plate_spot, run.plate_arrived, run.plate_avoid, run.plate_lock_until = nil, nil, nil, nil
					run.airlock, run.path, run.progress, run.walk_detour, run.walk_direct = nil, nil, nil, nil, nil
					run.nav_cache, run.nav_cache_n, run.path_ok_cache, run.ent_cache = nil, 0, nil, nil
					run.boss_center_pt, run.pickup_watch, run.pickup_meta = nil, nil, nil
					if run.side_reset then run.side_reset() end
					if run.sready_reset then run.sready_reset(run.encounter or "") end
					if plates.get_scene_lists then plates.get_scene_lists(true) end
					run._obj_hud_next = 0
				elseif landed then
					run.path, run.progress, run.walk_detour, run.walk_direct = nil, nil, nil, nil
				end
			end
			if run.died_at then
				if (run.stage_start_at or 0) > run.died_at then run.stage_start_pos = hp_tp end
				run.died_at = nil
			end
			run.last_hero_pos = hp_tp
		elseif lh_tp then
			run.last_hero_pos = nil
			run.died_at = run.died_at or now()
		end
	end
	if run.encounter ~= prev_enc then
		run.jr_room(prev_enc, run.encounter)
		run.j_focus, run.j_focus_nm = nil, nil
		run.plate_avoid, run.plate_entered_at, run.plate_overlap_since, run.plate_lock_until = nil, nil, nil, nil
		run.nav_cache, run.nav_cache_n, run.path_ok_cache, run.ent_cache = nil, 0, nil, nil
		run.boss_center_pt, run.last_boss_pos, run.pickup_watch, run.brawl_state, run.brawl_done, run.last_ping = nil, nil, nil, nil, false, nil
		local entering_bonus = run.encounter:find("^bonus_") or run.encounter:find("^sideshow_") or run.encounter:find("^minigame_")
		local leaving_bonus = prev_enc:find("^bonus_") or prev_enc:find("^sideshow_") or prev_enc:find("^minigame_")
		if (entering_bonus or leaving_bonus) and run.side_reset then
			run.side_reset()
		end
		if entering_bonus then
			if plates.retire_airlock and run.prev_room_pos then plates.retire_airlock(run.prev_room_pos) end
			if run.sready_reset then run.sready_reset(run.encounter) end
			if plates.clear_nav_cache then plates.clear_nav_cache() elseif plates.get_scene_lists then plates.get_scene_lists(true) end
			local lh_b = Heroes.GetLocal()
			if lh_b then run.stage_start_pos = Entity.GetAbsOrigin(lh_b) end
			run.stage_start_at = now()
			log("encounter bonus enter", run.encounter)
		end
	end
	fight.brawl = run.encounter == "bonus_player_battle" and not run.brawl_done
		and (run.brawl_state ~= nil and run.brawl_state.started == true and not run.brawl_state.done)
		and not run.backstage_open
	local t_hud = os.clock()
	if run.in_airlock ~= was_airlock or run.encounter ~= prev_enc or t_hud >= (run._obj_hud_next or 0) then
		run._obj_hud_next = t_hud + 0.25
		local list = hud_panel("StageObjectiveList")
		local out = {}
		if list then
			for i = 0, list:GetChildCount() - 1 do
				local entry = list:GetChild(i)
				if entry and entry:IsVisible() then
					for _, class in ipairs(entry:GetClassList() or {}) do
						local kind = class:match("^DarkCarnival_StageObjective_(%w+)$")
						if kind then
							local done = entry:HasClass("Complete")
							if out[kind] == nil then
								out[kind] = done
							else
								out[kind] = out[kind] and done
							end
						end
					end
				end
			end
		end
		if prev_enc == run.encounter and run.objectives and run.objectives.Survive == false and out.Survive == nil and out.DefeatBoss == nil
			and not run.backstage_event and not run.in_airlock then
			local gm = run.gamemode
			local left = gm and Entities.Contains(gm) and Entity.GetField(gm, "m_nPhaseTimeLeft")
			if type(left) == "number" and left > 3 then out.Survive = false end
		end
		run.objectives = out
	end
	local out = run.objectives or {}
	if out.Survive ~= nil or out.DefeatBoss ~= nil then run.timed_stage = true end
	if out.DefeatBoss == false then run.had_boss_obj = true end
	if out.Survive == false then run.had_survive_obj = true end
	local enc_fb = (run.encounter or ""):lower()
	local is_final_enc = (enc_fb:find("cogliacci_transformed", 1, true) or enc_fb:find("ringmaster", 1, true) or enc_fb:find("final", 1, true)) ~= nil
	if out.DefeatBoss == true then
		if not run.boss_killed then run.boss_killed_at = now() end
		run.boss_killed = true
		shared.boss_killed = true
		if is_final_enc then shared.final_boss_killed = true end
		run.backstage_open = true
	elseif run.had_boss_obj and out.DefeatBoss == nil and out.Survive == nil and out.GetBackstage == false then
		run.boss_killed = true
		shared.boss_killed = true
		if is_final_enc then shared.final_boss_killed = true end
		run.backstage_open = true
	elseif run.had_survive_obj and out.Survive == nil and out.DefeatBoss == nil and out.GetBackstage == false then
		run.backstage_open = true
	end
	if out.Survive == false and out.DefeatBoss == nil and run.backstage_open and not run.backstage_event and not run.arrow then
		local gm = run.gamemode
		local tl = (gm and Entities.Contains(gm)) and Entity.GetField(gm, "m_nPhaseTimeLeft") or nil
		if type(tl) == "number" and tl > 3 then
			run.backstage_open = false
		end
	end
	if out.DefeatBoss == false and (run.backstage_open or run.boss_killed) and not run.backstage_event and not run.arrow then
		run.backstage_open, run.boss_killed, run.backstage_since = false, false, nil
	end
end

local function backstage_open()
	if run.backstage_event then return true end
	if run.objectives.Survive == false or run.objectives.DefeatBoss == false then return false end
	if run.objectives.GetBackstage == true then return true end
	if run.backstage_open or run.boss_killed or run.objectives.Survive == true or run.objectives.DefeatBoss == true then return true end
	if run.arrow then return true end
	if run.objectives.StandOnPressurePlate == false then return false end
	local enc = (run.encounter or ""):lower()
	local is_bonus = enc:find("^bonus_") ~= nil or enc:find("^sideshow_") ~= nil or enc:find("^minigame_") ~= nil
	if is_bonus then
		if run.objectives.GetBackstage == false and (now() - (run.stage_start_at or 0)) >= 4.0 then
			return true
		end
		return false
	end
	if run.timed_stage then return false end
	return run.objectives.GetBackstage == false
end

local function wants(kind)
	return run.objectives[kind] == false
end

local function on_event(name, data)
	local hero = Heroes.GetLocal()
	local lp = Players and Players.GetLocal and Players.GetLocal() or nil
	local my_pid = lp and Player and Player.GetPlayerID and Player.GetPlayerID(lp) or nil
	local pid_ok = my_pid == nil or (data.player_id == nil or data.player_id == my_pid)
	local mine = hero and pid_ok and (data.entindex_hero == nil or data.entindex_hero == Entity.GetIndex(hero))
	log("event", name, data.notification_type or data.event_npc_name or "")
	if name == "dark_carnival_show_airlock_arrow" or name == "dark_carnival_hide_airlock_arrow" then
		local a_pid, a_idx = tonumber(data.player_id), tonumber(data.entindex_hero)
		if a_pid and a_pid >= 0 and my_pid and a_pid ~= my_pid then return end
		if a_idx and a_idx > 0 and hero and a_idx ~= Entity.GetIndex(hero) then return end
	end
	if name == "dark_carnival_show_airlock_arrow" then
		local ax, ay, az = tonumber(data.x) or 0, tonumber(data.y) or 0, tonumber(data.z) or 0
		if math.abs(ax) + math.abs(ay) <= 64 then
			log("show_airlock_arrow ignored: junk coordinates", string.format("%.0f,%.0f", ax, ay))
		else
			if not run.arrow then run.arrow_at = now() end
			run.arrow = Vector(ax, ay, az)
			run.exit_last = run.arrow
			run.exit_cache = {pos = run.arrow, until_t = now() + 2.5}
			if run.objectives.Survive ~= false then
				run.backstage_open = true
				run.backstage_event = true
				if run.had_boss_obj or run.objectives.DefeatBoss ~= nil then run.boss_killed = true end
				if plates.clear_nav_cache then plates.clear_nav_cache() end
			end
		end
	elseif name == "dark_carnival_hide_airlock_arrow" then
		run.arrow_hide_at = now()
		if run.arrow then run.exit_last = run.arrow end
		run.arrow = nil
	elseif name == "dark_carnival_ping" then
		local px, py, pz = tonumber(data.x or data.pos_x), tonumber(data.y or data.pos_y), tonumber(data.z or data.pos_z) or 0
		if px and py and (px ~= 0 or py ~= 0) then
			run.last_ping = {pos = Vector(px, py, pz), at = now()}
		end
	elseif name == "dark_carnival_show_direction_hint" then
		run.hints[data.hint_id or 0] = {pos = Vector(data.x or 0, data.y or 0, data.z or 0), entindex = data.entindex}
	elseif name == "dark_carnival_hide_direction_hint" then
		run.hints[data.hint_id or 0] = nil
	elseif name == "interact_event_npc" and mine then
		local idx = data.entindex_event_npc or -1
		local npc_name = data.event_npc_name or ""
		if npc_name == SHOPKEEPER then
			local ui_root = hud_panel("CustomUIRoot")
			local ok_so, shop_vis = false, false
			if ui_root then ok_so, shop_vis = pcall(ui_root.HasClass, ui_root, "ShopIsOpen") end
			if not (ok_so and shop_vis) then
				local on_plate_now = hero and NPC.HasModifier(hero, PLATE)
				local already_done = run.shop_finishes and (run.shop_finishes[idx] or 0) > 0
				local recent_click = (now() - (run.shop_click_at or -99)) <= 3.8
				local manual_click = not recent_click and now() - (ext.last_manual_prep or -99) <= 10
				local near_shop = false
				if hero and ((recent_click and not on_plate_now and not already_done) or manual_click) then
					local hpos = Entity.GetAbsOrigin(hero)
					local reach = manual_click and 650 or 460
					for _, u in ipairs(fight.world()) do
						if (idx > 0 and Entity.GetIndex(u) == idx) or NPC.GetUnitName(u) == SHOPKEEPER then
							if (Entity.GetAbsOrigin(u) - hpos):Length2D() <= reach then near_shop = true break end
						end
					end
				end
				if not near_shop then return end
				log("shop: dialog accepted", manual_click and "manual" or "self", idx)
			end
			shared.shop_entindex = idx
			Config.WriteString("dc_shared", "shop_done", "")
		end
		run.talk_watch = nil
		run.dialog = {npc = npc_name, entindex = idx, opened = now(), visit = (run.visits[idx] or 0) + 1}
		run.visits[idx] = run.dialog.visit
	elseif name == "interact_event_npc_response" and mine then
		local is_dismiss = (data.dismiss or 0) == 1 or (data.event_npc_response or 0) == 0
		if is_dismiss then
			if run.dialog and run.dialog.npc == SHOPKEEPER then
				local ui_root = hud_panel("CustomUIRoot")
				local ok_so, shop_vis = false, false
				if ui_root then ok_so, shop_vis = pcall(ui_root.HasClass, ui_root, "ShopIsOpen") end
				if ok_so and shop_vis then return end
				shared.shop_entindex = nil
			end
			run.dialog = nil
			run.last_dialog_end = now()
		elseif run.dialog and run.dialog.npc ~= SHOPKEEPER and run.dialog.picked then
			run.dialog.picked = math.min(run.dialog.picked, now() - 0.45)
		end
	elseif name == "dark_carnival_respawn_used" then
		local explicit_other = hero and data.entindex_hero ~= nil and data.entindex_hero ~= Entity.GetIndex(hero)
		if not explicit_other and run.revive_cast then
			run.revive_cast = "done"
			run.revive_done_at = now()
		end
	elseif name == "ui_notification" and data.notification_type == 1 then
		run.ten_left = now()
	elseif name == "ui_notification" and data.notification_type == 2 then
		run.backstage_open = true
		run.backstage_event = true
		fight.brawl = false
		if run.encounter == "bonus_player_battle" or run.brawl_state then
			run.brawl_done = true
			if run.brawl_state then run.brawl_state.done = true end
		end
		run.barrier_cache, run.barrier_locked, run.barrier_tgt, run.in_vestibule = nil, nil, nil, nil
		if plates.clear_nav_cache then plates.clear_nav_cache() else run.wall_cells, run.path, run.last_move = nil, nil, nil end
		run.last_move = nil
		if run.had_boss_obj or run.objectives.DefeatBoss ~= nil then
			if not run.boss_killed then run.boss_killed_at = now() end
			run.boss_killed = true
			shared.boss_killed = true
			local enc_fb = (run.encounter or ""):lower()
			if enc_fb:find("cogliacci_transformed", 1, true) or enc_fb:find("ringmaster", 1, true) or enc_fb:find("final", 1, true) then shared.final_boss_killed = true end
		end
	elseif name == "ui_notification" and data.notification_type == 0 then
		local prev_exit = run.exit_last or (run.exit_cache and run.exit_cache.pos) or run.last_al_pos or (hero and Entity.GetAbsOrigin(hero) or nil)
		if prev_exit then run.prev_room_pos = Vector(prev_exit.x, prev_exit.y, prev_exit.z or 0) end
		if plates.retire_airlock then plates.retire_airlock() end
		run.backstage_open, run.backstage_event, run.ten_left, run.exit_cache, run.walls, run.stuck_dirs, run.ground = false, false, nil, nil, nil, nil, nil
		run.exit_push, run.exit_push_ban, run.exit_blocked_goal = nil, nil, nil
		run.route_grid, run.bad_targets, run.route_deadline = nil, nil, nil
		run.barrier_cache, run.barrier_locked, run.barrier_tgt, run.in_vestibule, run.exit_commit_until, run.wall_cells, run.path = nil, nil, nil, nil, nil, nil, nil
		run.to_exit_lock, run.flee_lock, run.breakout, run.body_jam, run.body_trapped_until, run.body_trapped_pos, run.exit_jam = nil, nil, nil, nil, nil, nil, nil
		run.chest_stick = nil
		run.nav_stick = nil
	run.plate_unmet_since = nil
		run.had_boss_obj, run.had_survive_obj, run.boss_killed, run.boss_killed_at = false, false, false, nil
		local in_brawl_n0 = (run.encounter == "bonus_player_battle")
		if in_brawl_n0 and run.brawl_state then
			if run.brawl_state.done or run.brawl_done then
				run.brawl_done = true
				run.brawl_state.done = true
				fight.brawl = false
			elseif run.brawl_state.started then
				fight.brawl = true
			elseif (run.brawl_state.max_ready or 0) >= 2
				or (run.brawl_state.saw_ready and (now() - (run.brawl_state.entered or now())) >= 4.0) then
				run.brawl_state.started = true
				run.brawl_state.started_at = now()
				fight.brawl = true
				log("brawl: FIGHT started (ui_notification 0)")
			else
				fight.brawl = false
			end
		elseif not in_brawl_n0 then
			run.brawl_state, run.brawl_done, run.last_ping = nil, false, nil
		end
		run.last_boss_pos, run.boss_center_pt = nil, nil
		run.opened_chests, run.chest_watch, run.chest_loot_until, run.channel_wait = {}, nil, nil, nil
		run.loot_crate_skip, run.quest_chest_retry = nil, nil
		run.obj_done, run.outpost_abort_at, run.op_target, run.op_tries = nil, nil, nil, nil
		run.pickup_watch, run.pickup_skip_temp, run.pickup_skip, run.pickup_meta = nil, {}, {}, nil
		run.stage_start_at = now()
		run.stage_start_pos = hero and Entity.GetAbsOrigin(hero) or run.stage_start_pos
		if run.stage_start_pos and plates.is_old_point and plates.is_old_point(run.stage_start_pos, 650) then
			run.stage_teleported = false
		end
		run.mbox_picking = false
		shared.mbox_pick_phase = nil
		run.exit_last = nil
		run.wall_cells, run.wall_version, run.path, run.progress, run.hold_override = nil, (run.wall_version or 0) + 1, nil, nil, nil
		run.nav_cache, run.nav_cache_n, run.path_ok_cache, run.walk_detour, run.ent_cache = nil, 0, nil, nil, nil
		run.safe, run.hold, run.goal_stuck, run.wall_reset_at = nil, nil, nil, nil
		run.talked, run.visits, run.talk_retries, run.talk_watch, run.shop_finishes = {}, {}, {}, nil, {}
		run.plate_try, run.plate_spot, run.airlock, run.plate_arrived, run.airlock_at, run.last_dialog_end, run.plate_lock_until = 0, nil, nil, nil, nil, nil, nil
		run.airlock_entry, run.entry_airlocks, run.bad_airlocks = nil, {}, {}
		run.backstage_since, run.plate_direct_until, run.talk_direct_until, run.shop_closed, run.walk_direct, run.greedy_until = nil, nil, nil, nil, nil, nil
		Config.WriteString("dc_shared", "shop_done", "")
		run.hints = {}
		run.boss_samples, run.boss_hopeless, run.survive_boss, run.timed_stage, run.arrow = nil, nil, nil, nil, nil
		run.rope_fresh = true
		run.escort_vip, run.escort_since, run.escort_rocks, run.escort_watch, run.escort_roam, run.escort_waiting, run.next_channel_click = nil, nil, nil, nil, nil, nil, nil
		if not (in_brawl_n0 and (run.brawl_done or (run.brawl_state and (run.brawl_state.started or run.brawl_state.done)))) then
			if run.side_reset then run.side_reset() end
			if run.sready_reset then run.sready_reset(run.encounter or "") end
		end
		if plates.clear_nav_cache then plates.clear_nav_cache() elseif plates.get_scene_lists then plates.get_scene_lists(true) end
	elseif name == "ui_notification" and data.notification_type == 18 then
		run.mbox_picking = false
		shared.mbox_pick_phase = nil
		if run.mbox_on_notif then run.mbox_on_notif(18) end
	elseif name == "ui_notification" and data.notification_type == 7 then
		run.mbox_picking = true
		shared.mbox_pick_phase = now()
		if run.mbox_on_notif then run.mbox_on_notif(7) end
	elseif name == "ui_notification" and data.notification_type == 15 and hero then
		run.survey_optional_at = now() + 2
	elseif name == "ui_notification" and (data.notification_type == 16 or data.notification_type == 21 or data.notification_type == 22) then
		if data.notification_type == 16 and tonumber(data.objective_type) == 5 then
			run.outposts_cleared = (run.encounter or "") .. "@" .. tostring(run.stage_start_at)
			run.channel_wait, run.op_target, run.op_hp = nil, nil, nil
			__reset_pchan(1.0)
			run.next_think = 0
			log("outposts complete", run.encounter)
		end
		local kv = {}
		for k, v in pairs(data) do kv[#kv + 1] = tostring(k) .. "=" .. tostring(v) end
		log("notif", data.notification_type, table.concat(kv, " "))
	end
end

local function survey_optional(hero)
	if not (run.survey_optional_at and now() >= run.survey_optional_at) then return end
	run.survey_optional_at = nil
	if not ui.debug:Get() then return end
	local team = Entity.GetTeamNum(hero)
	local seen = {}
	for _, npc in ipairs(fight.world()) do
		local name = NPC.GetUnitName(npc) or ""
		local objective_like = name:find("vip") or name:find("prison") or name:find("outpost") or name:find("crystal")
			or name:find("button") or name:find("capture") or name:find("retrieval") or name:find("escort")
		if name:find("dark_carnival", 1, true) and not name:find("funhouse_event_npc", 1, true)
			and (Entity.GetTeamNum(npc) == team or Entity.GetTeamNum(npc) == 4 or objective_like) then
			local m = NPC.GetModifierByIndex(npc, 0)
			local key = name .. "/" .. (m and Modifier.GetName(m) or "")
			seen[key] = (seen[key] or 0) + 1
		end
	end
	local parts = {}
	for k, n in pairs(seen) do parts[#parts + 1] = n .. "x " .. k end
	table.sort(parts)
	log("optional units", table.concat(parts, ", "))
end

function selfplay.OnUnitAnimation(data)
	if not run.on or not data or not data.unit then return end
	local hidx = run._hero_idx
	if not hidx or Entity.GetIndex(data.unit) ~= hidx then return end
	local seq = string.lower(data.sequenceName or "")
	if seq:find("attack", 1, true) then
		local rate = (data.playbackRate and data.playbackRate > 0) and data.playbackRate or 1
		run.anim = {t = now(), point = (data.castpoint or 0.3) / rate}
		run.attacks = (run.attacks or 0) + 1
	end
end

function selfplay.OnEntityHurt(data)
	local jr = run.jr
	if not (run._ui_debug or jr) or not data or not data.target or not data.damage then return end
	local hidx = run._hero_idx
	if not hidx or Entity.GetIndex(data.target) ~= hidx then return end
	local src = data.source and Entities.Contains(data.source) and Entity.IsNPC(data.source) and NPC.GetUnitName(data.source) or "?"
	src = src:gsub("^npc_dota_", ""):gsub("^dark_carnival_", "")
	local key = data.ability and Entities.Contains(data.ability) and (src .. "/" .. Ability.GetName(data.ability):gsub("^dark_carnival_", "")) or src
	if jr then
		if data.damage > 0 then
			if not jr.ev then jr.ev, jr.dmg, jr.src = true, 0, {} end
			jr.dmg = jr.dmg + data.damage
			jr.src[key] = (jr.src[key] or 0) + data.damage
		else
			jr.zero = (jr.zero or 0) + 1
		end
	end
	if not run._ui_debug then return end
	run.hurt = run.hurt or {}
	run.hurt[key] = (run.hurt[key] or 0) + data.damage
end

function selfplay.OnPostReceivedNetMessage(msg)
	if not msg then return end
	if msg.message_id == 466 then
		local kind = net.parse_chat_event(msg)
		if kind ~= nil then ext.on_chat_event(kind) end
		return
	end
	if msg.message_id ~= 148 or not in_mode() then return end
	local name, data = net.parse(msg)
	if name then on_event(name, data or {}) end
end

function selfplay.OnChatEvent(data)
	if data and data.type ~= nil then ext.on_chat_event(data.type) end
end

local function hero_key(hero)
	return NPC.GetUnitName(hero):gsub("^npc_dota_hero_", "")
end

plates.SOUV = {
	kunkka = {{"captains_wheel", "ghostship", "torrent"}, {"tiny_boat", "torrent", "ghostship"}, {"sea_legs", "torrent", "x_marks_the_spot"}, {"claddish_cutlass", "tidebringer"}},
	legion_commander = {{"commanders_warhorn", "gladiators_unite"}, {"pyrebrand", "press_the_attack"}, {"bronze_legion_emblem", "overwhelming_odds"}, {"stonehall_gauntlet", "moment_of_courage"}},
	dark_seer = {{"pocket_mirror", "wall_of_replica", "ion_shell"}, {"damathryx_belt", "surge", "ion_shell"}, {"quantum_knuckles", "vacuum", "ion_shell"}, {"ishkafels_kaleidoscope", "ion_shell"}},
	lina = {{"splintered_bolt", "laguna_blade"}, {"dancing_dragon", "dragon_slave", "light_strike_array"}, {"brightest_core", "light_strike_array"}, {"smoldering_soul", "fiery_soul", "dragon_slave"}},
	kez = {{"kraws_old_faithful", "grappling_claw", "raptor_dance"}, {"shadowhawks_charm", "ravens_veil"}, {"adepts_talon", "shodo_sai"}, {"resonant_uchigatana", "echo_slash"}},
	shredder = {{"warped_saw", "chakram"}, {"barbed_plate", "reactive_armor", "chakram"}, {"lifeline_chain", "timber_chain"}, {"whirlwind_rig", "timber_chain", "whirling_death"}},
	muerta = {{"veilwalkers_shroud", "pierce_the_veil"}, {"revenant_charm", "the_calling"}, {"deadeye_flintlocks", "dead_shot", "gunslinger"}, {"restless_round", "dead_shot", "the_calling"}},
	techies = {{"bombastic_ordnance", "land_mines"}, {"medic_spring", "suicide"}, {"spare_coil", "reactive_tazer"}, {"cluster_charge", "sticky_bomb"}},
	sniper = {{"training_scope", "assassinate"}, {"drum_magazine", "take_aim"}, {"sawed_off_barrel", "headshot"}, {"flak_bombs", "shrapnel"}},
	snapfire = {{"autocannon", "mortimer_kisses", "scatterblast"}, {"dragon_shells", "scatterblast", "mortimer_kisses"}, {"spread_shooter", "lil_shredder"}, {"sugarsnaps", "firesnap_cookie"}},
	void_spirit = {{"dimensional_blade", "astral_step"}, {"aether_echoes", "astral_step", "aether_remnant"}, {"rift_aid_kit", "dissimilate"}, {"reverberating_gloves", "resonant_pulse"}},
	mirana = {{"sunburst_quiver", "solar_flare", "celestial_quiver"}, {"starcallers_sight", "starfall"}, {"moonlit_fletching", "arrow"}, {"moonstrider_saddle", "leap"}},
	troll_warlord = {{"hypnotic_salts", "battle_trance"}, {"trick_hatchets", "whirling_axes_ranged", "whirling_axes_melee"}, {"berserkers_kit", "whirling_axes_ranged", "berserkers_rage"}, {"rage_band", "fervor"}},
	axe = {{"raging_rotor", "counter_helix"}, {"red_mist_war_drum", "counter_helix", "berserkers_call"}, {"executioners_whetstone", "culling_blade", "counter_helix"}, {"bloody_stew", "battle_hunger"}},
	marci = {{"springstep_boots", "companion_run", "unleash"}, {"tempest_wraps", "unleash"}, {"porters_gauntlets", "grapple"}, {"royal_escort_sash", "bodyguard"}},
	arc_warden = {{"attunement_core", "tempest_double"}, {"flux_repulsor", "flux"}, {"double_bubble", "magnetic_field"}, {"blastfire_wraith", "spark_wraith"}},
	dazzle = {{"nothl_sigil", "nothl_projection"}, {"dezun_charm", "shadow_wave"}, {"gravediggers_cloak", "shallow_grave"}, {"hexbloom_orchid", "poison_touch"}},
	ursa = {{"rampage_paws", "earthshock", "enrage"}, {"bear_scouts_sash", "fury_swipes"}, {"dirty_claws", "earthshock", "fury_swipes"}, {"sharp_shredders", "overpower"}},
	oracle = {{"false_prophets_manuscripts", "false_promise"}, {"wheel_of_fortune", "fortunes_end"}, {"fatespinners_threads", "fates_edict", "purifying_flames"}, {"pyromancers_flint", "purifying_flames"}},
	keeper_of_the_light = {{"wizards_staff", "spirit_form"}, {"celestial_saddle", "illuminate"}, {"sanctified_shroud", "blinding_light"}, {"prayer_beads", "chakra_magic"}},
	windrunner = {{"sunbreeze_twine", "shackleshot"}, {"behemoths_sinew", "powershot"}, {"bladed_fletchettes", "windrun"}, {"scattering_prism", "focusfire"}},
	mars = {{"boomstick", "spear"}, {"total_rebuke", "gods_rebuke"}, {"legion_standard", "bulwark"}, {"colosseum", "arena_of_blood"}},
	dawnbreaker = {{"gleaming_hammer", "celestial_hammer", "solar_guardian"}, {"pulsar_explosion", "solar_guardian"}, {"sunward_armor", "fire_wreath", "luminosity"}, {"solar_battery", "luminosity"}},
	bex = {{"engorgers_orb", "howling_mass"}, {"bloated_bilesac", "cosmic_horrors"}, {"fertile_wraps", "eldritch_grasp", "cosmic_horrors"}, {"curse_whistle", "shriek"}},
}

function plates.relic_on(hero, key)
	local stem = "dark_carnival_relic_" .. key
	return NPC.HasModifier(hero, "modifier_item_" .. stem) or NPC.HasModifier(hero, "modifier_" .. stem)
		or NPC.GetItem(hero, "item_" .. stem, true) ~= nil
end

function plates.skill_open(hero, key, lvl, t)
	local function get(id)
		local nm = key .. "_" .. id
		return NPC.GetAbility(hero, nm .. "_dc") or NPC.GetAbility(hero, nm)
	end
	local function free(ab, any)
		if ab and (any or Ability.GetLevel(ab) == 0) and not Ability.IsHidden(ab) and Ability.CanBeUpgraded(ab)
			and t >= (run.train_blocked[Entity.GetIndex(ab)] or 0) then return ab end
		return nil
	end
	local function first(id) return free(get(id)) end
	local function any(id) return free(get(id), true) end
	local has = plates.relic_on
	if key == "marci" and lvl >= 2 then
		local ab = any("unleash") or first("companion_run")
		if ab then return ab, "marci" end
	end
	for _, plan in ipairs(plates.SOUV[key] or {}) do
		if has(hero, plan[1]) then
			for i = 2, #plan do
				local ab = first(plan[i])
				if ab then return ab, "souvenir " .. plan[1] end
			end
		end
	end
	if key == "bex" and lvl >= 3 then
		local grip, q, e = first("eldritch_grasp"), get("cosmic_horrors"), get("shriek")
		if grip and not (lvl >= 6 and any("howling_mass")) and q and e and Ability.GetLevel(q) > 0 and Ability.GetLevel(e) > 0
			and (lvl >= 4 or has(hero, "deploy_turrets") or has(hero, "supernova")) then
			return grip, "early grasp"
		end
	elseif key == "techies" and lvl >= 4 then
		local w = first("reactive_tazer")
		if w and not (lvl >= 6 and any("land_mines")) then return w, "early disarm" end
	elseif key == "spirit_breaker" then
		local ab = (has(hero, "planeshifting_gauntlets") and first("nether_strike"))
			or first("greater_bash") or (has(hero, "imperators_regalia") and first("bulldoze"))
			or first("charge_of_darkness") or first("bulldoze")
		if ab then return ab, "sb_open" end
	elseif key == "crystal_maiden" then
		local ab = (has(hero, "arctic_coat") and first("freezing_field"))
			or (has(hero, "miniature_igloo") and first("frostbite"))
			or first("crystal_nova") or first("frostbite") or first("brilliance_aura")
		if ab then return ab, "cm_open" end
	elseif key == "gyrocopter" then
		local radio = has(hero, "aviators_radio")
		local ab = ((radio or has(hero, "wingmans_badge")) and first("call_down")) or (radio and first("homing_missile"))
			or (has(hero, "rocket_rig") and first("rocket_barrage"))
			or first("flak_cannon") or first("rocket_barrage") or first("homing_missile")
		if ab then return ab, "gyro_open" end
	elseif key == "hoodwink" then
		local calt, bnet, lens, seed = has(hero, "conifer_caltrops"), has(hero, "bandits_net"), has(hero, "squirrel_scope"), has(hero, "seed_repeater")
		if calt or bnet or lens or seed then
			local ab = (lens and first("sharpshooter")) or (bnet and first("bushwhack"))
				or first("acorn_shot") or (calt and first("scurry")) or first("bushwhack")
				or first("scurry") or any("sharpshooter") or (bnet and not calt and any("bushwhack"))
				or any("acorn_shot") or (calt and any("scurry"))
			if ab then return ab, "hw_relic" end
		end
	elseif key == "venomancer" then
		for _, id in ipairs({"noxious_plague", "plague_ward", "snakekiss", "venomous_gale"}) do
			local ab = first(id)
			if ab then return ab, "veno_open" end
		end
	elseif key == "largo" then
		local ab = first("amphibian_rhapsody")
		if ab then return ab, "largo_rescue" end
	end
	return nil
end

function plates.wait_prize(hero, t)
	if NPC.GetCurrentLevel(hero) ~= 1 then return false end
	local obj = run.objectives or {}
	local enc = run.encounter or ""
	if obj.Survive == false or obj.DefeatBoss == false or enc:find("^combat_") then return false end
	local w = run.skill_prize
	if not w or w.hero ~= hero or t < w.start then
		w = {hero = hero, start = t}
		run.skill_prize = w
	end
	if w.done or t - w.start >= 14 then return false end
	if obj.ClaimDoorPrize == false then
		w.last = t
		return true
	end
	if not w.last and not run.in_airlock and obj.ClaimDoorPrize == nil and enc ~= "" then return false end
	if t - (w.last or w.start) < 1.12 then
		if not w.poll or t >= w.poll then
			w.poll = t + 0.12
			for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
				local nm = Modifier.GetName(m) or ""
				if nm:find("^modifier_item_dark_carnival_relic_") or nm:find("^modifier_dark_carnival_relic_") then
					w.done = true
					return false
				end
			end
		end
		return true
	end
	w.done = true
	return false
end

local function next_skill(hero)
	local t = now()
	local h_lvl = NPC.GetCurrentLevel(hero)
	local npc_name = NPC.GetUnitName(hero)
	local hkey = hero_key(hero)
	local is_invoker = hkey == "invoker"
	local INVOKED_SPELLS = {
		invoker_sun_strike = true, invoker_cataclysm = true, invoker_chaos_meteor = true,
		invoker_emp = true, invoker_tornado = true, invoker_deafening_blast = true,
		invoker_cold_snap = true, invoker_forge_spirit = true, invoker_alacrity = true,
		invoker_ghost_walk = true, invoker_ice_wall = true,
	}
	local function invoke_locked(nm)
		if not is_invoker or not nm then return false end
		local ln = nm:lower()
		if ln:find("_dc$") then ln = ln:gsub("_dc$", "") end
		if INVOKED_SPELLS[ln] then return true end
		return false
	end
	local function train_skipped(nm)
		if not nm or nm == "" then return false end
		local ln = nm:lower()
		if ln:find("largo", 1, true) and (ln:find("frogstomp", 1, true) or ln:find("croak", 1, true)
			or ln:find("lick", 1, true) or ln:find("amphibian", 1, true) or ln:find("rhapsody", 1, true)) then
			return false
		end
		if is_invoker and (ln:find("^invoker_quas") or ln:find("^invoker_wex")
			or ln:find("^invoker_exort") or ln:find("^invoker_invoke")) then
			return false
		end
		if ln:find("timber_chain", 1, true) then return false end
		return fight.skipped(nm)
	end

	if hkey:gsub("_dc$", "") == "axe" then
		local drum = "item_dark_carnival_relic_red_mist_war_drum"
		local equipped = (NPC.HasModifier and NPC.HasModifier(hero, "modifier_" .. drum))
			or (NPC.GetItem and NPC.GetItem(hero, drum, true))
		local call
		for i=0,5 do
			local ab = NPC.GetAbilityByIndex(hero, i)
			if ab and not Ability.IsHidden(ab) and Ability.CanBeUpgraded(ab)
				and t >= (run.train_blocked[Entity.GetIndex(ab)] or 0) then
				if Ability.IsUltimate(ab) then return ab, "plan" end
				if (Ability.GetName(ab) or ""):gsub("_dc$", "") == "axe_berserkers_call"
					and (equipped or (h_lvl >= 2 and Ability.GetLevel(ab) == 0)) then call = ab end
			end
		end
		if call then return call, "plan" end
	end

	local view = STATS and STATS.view and STATS.view(npc_name) or nil
	local sorder = view and view.data and view.data.skill_order
	if type(sorder) == "table" and #sorder > 0 then
		local by_name = {}
		local spent = 0
		local counted = {}
		for i = 0, 23 do
			local ab = NPC.GetAbilityByIndex(hero, i)
			if ab and not Ability.IsHidden(ab) then
				local nm = Ability.GetName(ab)
				if nm and nm ~= "" and not nm:find("^seasonal_") then
					by_name[nm] = ab
					local base = nm:gsub("_dc$", "")
					if not by_name[base] then by_name[base] = ab end
				end
			end
		end
		local function resolve_ab(raw)
			if type(raw) ~= "string" then return nil end
			return by_name[raw] or by_name[raw:gsub("_dc$", "")] or by_name[raw .. "_dc"]
		end
		for _, raw in ipairs(sorder) do
			local ab = resolve_ab(raw)
			if ab and not counted[ab] then
				counted[ab] = true
				spent = spent + Ability.GetLevel(ab)
			end
		end
		local free = math.max(1, Hero.GetAbilityPoints(hero) or 1)
		local win_end = math.min(#sorder, spent + free)
		local function pick_from_range(limit)
			local want, chosen, chosen_ult = {}, nil, false
			for i = 1, limit do
				local ab = resolve_ab(sorder[i])
				if ab then
					want[ab] = (want[ab] or 0) + 1
					local cur_lvl = Ability.GetLevel(ab)
					if want[ab] > cur_lvl then
						local idx = Entity.GetIndex(ab)
						local blocked = run.train_blocked[idx]
						local nm = Ability.GetName(ab) or ""
						local is_dead_talent = nm:find("^special_bonus") ~= nil and nm:find("^special_bonus_attributes") == nil
						local skip_early = train_skipped(nm) and h_lvl < 12
						if (not is_dead_talent) and Ability.CanBeUpgraded(ab) and not (blocked and t < blocked) and not skip_early and not invoke_locked(nm) then
							local is_ult = Ability.IsUltimate(ab)
							if not chosen or (is_ult and not chosen_ult) then
								chosen, chosen_ult = ab, is_ult
							end
						end
					end
				end
			end
			return chosen
		end
		local brain_pick = pick_from_range(win_end) or (win_end < #sorder and pick_from_range(#sorder) or nil)
		if brain_pick then
			return brain_pick, "brain"
		end
	end

	if ui.ported_extra:Get() then
		local op_ab, op_tag = plates.skill_open(hero, (hkey:gsub("_dc$", "")), h_lvl, t)
		if op_ab then return op_ab, op_tag end
	end

	local plan = HERO_PLAN[hkey]
	local order_of = {}
	if plan then
		for i, name in ipairs(plan.abilities) do order_of[name] = i end
	end
	local best, best_rank
	for i = 0, 23 do
		local ab = NPC.GetAbilityByIndex(hero, i)
		local blocked = ab and run.train_blocked[Entity.GetIndex(ab)]
		if ab and Ability.CanBeUpgraded(ab) and not Ability.IsHidden(ab) and not (blocked and t < blocked) and not invoke_locked(Ability.GetName(ab)) then
			local name = Ability.GetName(ab)
			local short = name:gsub("^dc_", ""):gsub("^" .. hkey .. "_", ""):gsub("_dc$", "")
			local rank
			if name:find("^special_bonus_attributes") then
				rank = 700
			elseif name:find("^special_bonus") then
				rank = nil
			elseif name:find("^seasonal_") then
				rank = nil
			elseif train_skipped(name) then
				rank = h_lvl >= 12 and 950 or nil
			elseif Ability.IsUltimate(ab) then
				rank = 0
			elseif order_of[short] then
				local level = Ability.GetLevel(ab)
				rank = level == 0 and (10 + order_of[short]) or (20 + order_of[short] * 10 + level)
			else
				local info = fight.spell_info(ab)
				local damaging = info and (info.kind == "around" or info.kind == "ground" or info.kind == "line" or info.kind == "unit")
				rank = (Ability.GetLevel(ab) == 0 and 50 or 100) + (damaging and 0 or 50) + Ability.GetLevel(ab) * 5 + i
			end
			if rank and (not best_rank or rank < best_rank) then best, best_rank = ab, rank end
		end
	end
	return best, "plan"
end

local function level_up(hero)
	local points = Hero.GetAbilityPoints(hero)
	local last = run.last_train
	if last and now() - last.t < 0.6 then return false end
	if last and points >= last.points then
		run.train_fails = run.train_fails or {}
		local fc = (run.train_fails[last.index] or 0) + 1
		run.train_fails[last.index] = fc
		local cd = fc == 1 and 10 or (fc == 2 and 45 or 120)
		run.train_blocked[last.index] = now() + cd
	elseif last and points < last.points and run.train_fails then
		run.train_fails[last.index] = nil
	end
	run.last_train = nil
	if points <= 0 or (ui.ported_extra:Get() and plates.wait_prize(hero, now())) then return false end
	local ab, src_tag = next_skill(hero)
	if not ab then return false end
	order(ORDER.DOTA_UNIT_ORDER_TRAIN_ABILITY, nil, nil, ab)
	run.last_train = {index = Entity.GetIndex(ab), points = points, t = now()}
	if Log and Log.Write then
		Log.Write(string.format("[SelfPlay] Прокачка: %s -> ур.%d (%s)",
			tostring(Ability.GetName(ab) or "?"), math.floor((Ability.GetLevel(ab) or 0) + 1),
			src_tag == "brain" and "dc-build-brain" or src_tag == "plan" and "HERO_PLAN" or tostring(src_tag)))
	end
	return true
end

local function nearest_npc(hero, match, radius)
	local pos = Entity.GetAbsOrigin(hero)
	local best, pick = radius or math.huge, nil
	local w = fight.world()
	local nc = run._nn_cache
	if not nc or nc.w ~= w then
		local ns, nm, og, xs, ys = {}, {}, {}, {}, {}
		local k = 0
		for _, npc in ipairs(w) do
			if Entity.IsAlive(npc) and not Entity.IsDormant(npc) then
				local name = NPC.GetUnitName(npc)
				local o = name and Entity.GetAbsOrigin(npc)
				if o then
					k = k + 1
					ns[k], nm[k], og[k], xs[k], ys[k] = npc, name, o, o.x, o.y
				end
			end
		end
		nc = {w = w, n = k, ns = ns, nm = nm, og = og, xs = xs, ys = ys}
		run._nn_cache = nc
	end
	local px, py = pos.x, pos.y
	local ns, nm, og, xs, ys = nc.ns, nc.nm, nc.og, nc.xs, nc.ys
	for i = 1, nc.n do
		local dx, dy = xs[i] - px, ys[i] - py
		local lim = best + 1
		if dx * dx + dy * dy < lim * lim then
			local d = (og[i] - pos):Length2D()
			if d < best and match(nm[i], ns[i]) then best, pick = d, ns[i] end
		end
	end
	return pick, best
end


function plates.clear_nav_cache()
	run.nav_cache, run.nav_cache_n, run.path_ok_cache, run.tree_cache, run.gnav_fast = nil, 0, nil, nil, nil
	run.path, run.nav_stick, run.walk_detour, run.walk_direct = nil, nil, nil, nil
	run.wall_cells, run.wall_version = nil, (run.wall_version or 0) + 1
	run.ent_cache = nil
	if plates.get_scene_lists then plates.get_scene_lists(true) end
end

function plates.start_is_old()
	if not run.stage_start_pos then return false end
	if plates.is_old_point and plates.is_old_point(run.stage_start_pos, 650) then return true end
	return not run.stage_teleported
end

function plates.ally_info(hero)
	local team = Entity.GetTeamNum(hero)
	local peers, ready = {}, {}
	local skip_entry = (not run.in_airlock) and (not backstage_open())
	local start_old = skip_entry and plates.start_is_old()
	local tp_fresh = skip_entry and run.stage_teleported and (now() - (run.stage_start_at or 0)) < 2.5
	local function at_old_start(p)
		if not skip_entry or not p then return false end
		if plates.is_old_point and plates.is_old_point(p, 520) then return true end
		if start_old and run.stage_start_pos and (p - run.stage_start_pos):Length2D() < 560 then return true end
		if tp_fresh and run.stage_start_pos and (p - run.stage_start_pos):Length2D() < 260 then return true end
		return false
	end
	for _, u in ipairs(fight.heroes()) do
		if u ~= hero and Entity.IsAlive(u) and Entity.GetTeamNum(u) == team and NPC.IsHero(u) and not NPC.IsIllusion(u) then
			local p = Entity.GetAbsOrigin(u)
			local is_rope_r = NPC.HasModifier(u, "modifier_dark_carnival_tight_rope_ready")
			local is_r = is_rope_r or (NPC.HasModifier(u, PLATE) and not at_old_start(p))
			local e = {unit = u, pos = p, ready = is_r, old_start = at_old_start(p)}
			peers[#peers + 1] = e
			if is_r then ready[#ready + 1] = e end
		end
	end
	local cluster_center, cluster_n = nil, 0
	for pass = 1, 2 do
		for i = 1, #peers do
			if pass == 2 or not peers[i].old_start then
				local sx, sy, sz, cnt = peers[i].pos.x, peers[i].pos.y, peers[i].pos.z, 1
				for j = 1, #peers do
					if j ~= i and (pass == 2 or not peers[j].old_start) and (peers[j].pos - peers[i].pos):Length2D() <= 780 then
						sx, sy, sz, cnt = sx + peers[j].pos.x, sy + peers[j].pos.y, sz + peers[j].pos.z, cnt + 1
					end
				end
				if cnt >= 2 and cnt > cluster_n then
					cluster_n = cnt
					cluster_center = Vector(sx / cnt, sy / cnt, sz / cnt)
				end
			end
		end
		if cluster_center then break end
	end
	return peers, ready, cluster_center, cluster_n
end

plates._model_fields = {
	"CBodyComponent.m_modelState.m_ModelName",
	"m_CBodyComponent.m_modelState.m_ModelName",
	"m_CBodyComponent.m_skeletonInstance.m_modelState.m_ModelName",
	"m_skeletonInstance.m_modelState.m_ModelName",
	"m_ModelName",
}
plates._generic_prop_names = {
	prop_dynamic = true,
	prop_dynamic_override = true,
	prop_physics = true,
	info_target = true,
	dota_item_drop = true,
	trigger_dota = true,
	env_deferred_light = true,
}

function plates.prop_model(e)
	if not e then return nil end
	local ec = run.ent_cache
	local idx = Entity.GetIndex and Entity.GetIndex(e) or nil
	if ec and idx then
		ec.models = ec.models or {}
		local cached = ec.models[idx]
		if cached ~= nil then return cached or nil end
	end
	local res = nil
	if Entity.GetModelName then
		local ok, m = pcall(Entity.GetModelName, e)
		if ok and type(m) == "string" and m ~= "" then res = m:lower() end
	end
	if not res and Entity.GetField then
		if plates._model_field then
			local ok, m = pcall(Entity.GetField, e, plates._model_field, false)
			if ok and type(m) == "string" and m ~= "" then res = m:lower() end
		end
		if not res then
			for _, fld in ipairs(plates._model_fields) do
				if fld ~= plates._model_field then
					local ok, m = pcall(Entity.GetField, e, fld, false)
					if ok and type(m) == "string" and m ~= "" then
						plates._model_field = fld
						res = m:lower()
						break
					end
				end
			end
		end
	end
	if not res and Entity.GetUnitName then
		local ok, un = pcall(Entity.GetUnitName, e)
		if ok and type(un) == "string" and un ~= "" then
			local lun = un:lower()
			if not plates._generic_prop_names[lun] then res = lun end
		end
	end
	if not res and Entity.GetUnitDesignerName then
		local ok, dn = pcall(Entity.GetUnitDesignerName, e)
		if ok and type(dn) == "string" and dn ~= "" then
			local ldn = dn:lower()
			if not plates._generic_prop_names[ldn] then res = ldn end
		end
	end
	if ec and idx then
		ec.models = ec.models or {}
		ec.models[idx] = res or false
	end
	return res
end

function plates.entity_tag(e)
	if not e then return "" end
	local parts = {}
	if Entity.GetUnitName then
		local ok, un = pcall(Entity.GetUnitName, e)
		if ok and type(un) == "string" and un ~= "" then parts[#parts + 1] = un:lower() end
	elseif Entity.IsNPC and Entity.IsNPC(e) then
		local ok, un = pcall(NPC.GetUnitName, e)
		if ok and type(un) == "string" and un ~= "" then parts[#parts + 1] = un:lower() end
	end
	if Entity.GetUnitDesignerName then
		local ok, dn = pcall(Entity.GetUnitDesignerName, e)
		if ok and type(dn) == "string" and dn ~= "" then
			local ldn = dn:lower()
			if parts[1] ~= ldn then parts[#parts + 1] = ldn end
		end
	end
	local mdl = plates.prop_model(e)
	if mdl and mdl ~= "" and parts[1] ~= mdl and parts[2] ~= mdl then
		parts[#parts + 1] = mdl
	end
	return table.concat(parts, " ")
end

function plates.is_button_model(m)
	if not m then return false end
	return m:find("pressure_trigger", 1, true) ~= nil
		or m:find("ancient_trigger", 1, true) ~= nil
		or m:find("button", 1, true) ~= nil
		or m:find("pressure_plate", 1, true) ~= nil
		or m:find("floor_plate", 1, true) ~= nil
		or m:find("ready_pad", 1, true) ~= nil
		or m:find("start_pad", 1, true) ~= nil
		or m:find("star_pad", 1, true) ~= nil
end

function plates.get_scene_lists(force)
	local t = now()
	local ec = run.ent_cache
	if not force and ec and t < ec.until_t then
		return ec.props, ec.airlocks
	end
	local props, airlocks, globe_balls, cannons, holdout_logic = {}, {}, {}, {}, nil
	for _, e in ipairs(fight.entities()) do
		local cls = Entity.GetClassName(e)
		if cls == "C_DynamicProp" then
			props[#props + 1] = e
		elseif cls == "CDOTA_DarkCarnival_Logic_Airlock" then
			airlocks[#airlocks + 1] = e
		elseif cls == "CDOTA_DarkCarnival_RollingGlobeBall" then
			globe_balls[#globe_balls + 1] = e
		elseif cls == "CDOTA_DarkCarnival_HeroCannonballCannon" then
			cannons[#cannons + 1] = e
		elseif cls and cls:lower():find("holdout", 1, true) then
			holdout_logic = e
		end
	end
	run.ent_cache = {props = props, airlocks = airlocks, globe_balls = globe_balls, cannons = cannons, holdout_logic = holdout_logic, until_t = t + 1.5}
	return props, airlocks
end

function plates.get_globe_balls(force)
	plates.get_scene_lists(force)
	return (run.ent_cache and run.ent_cache.globe_balls) or {}
end

function plates.get_cannons(force)
	plates.get_scene_lists(force)
	return (run.ent_cache and run.ent_cache.cannons) or {}
end

function plates.find_cluster(hero, prefer_pos, max_dist, avoid_pos, avoid_r)
	local hpos = Entity.GetAbsOrigin(hero)
	local peers, ready, team_c = plates.ally_info(hero)
	local ref = (ready[1] and ready[1].pos) or prefer_pos or team_c or hpos
	local rad = max_dist or 3800
	local all_props = plates.get_scene_lists()
	local btn_props, any_props = {}, {}
	for _, e in ipairs(all_props) do
		if Entities.Contains(e) then
			local o = Entity.GetAbsOrigin(e)
			if (o - hpos):Length2D() <= rad or (o - ref):Length2D() <= 1400 then
				if GridNav.IsTraversable(o) then
					local m = plates.prop_model(e)
					if plates.is_button_model(m) then
						btn_props[#btn_props + 1] = o
					end
					any_props[#any_props + 1] = o
				end
			end
		end
	end
	local props = (#btn_props >= 3) and btn_props or any_props
	local n = #props
	if n < 3 then return {} end
	local pxs, pys, pzs = {}, {}, {}
	for i = 1, n do
		local p = props[i]
		pxs[i], pys[i], pzs[i] = p.x, p.y, p.z
	end
	local visited = {}
	local best_pts, best_score = nil, math.huge
	for i = 1, n do
		if not visited[i] then
			local comp = {i}
			visited[i] = true
			local head = 1
			while head <= #comp do
				local ci = comp[head]
				head = head + 1
				local x0, y0, z0 = pxs[ci], pys[ci], pzs[ci]
				for j = 1, n do
					if not visited[j] then
						if math.abs(pzs[j] - z0) < 40 then
							local ddx, ddy = pxs[j] - x0, pys[j] - y0
							local d = math.sqrt(ddx * ddx + ddy * ddy)
							if d >= 85 and d <= 340 then
								visited[j] = true
								comp[#comp + 1] = j
							end
						end
					end
				end
			end
			if #comp >= 3 and #comp <= 6 then
				local pts = {}
				local cx, cy, cz = 0, 0, 0
				for _, idx in ipairs(comp) do
					local p = props[idx]
					pts[#pts + 1] = p
					cx, cy, cz = cx + p.x, cy + p.y, cz + p.z
				end
				cx, cy, cz = cx / #pts, cy / #pts, cz / #pts
				local cvec = Vector(cx, cy, cz)
				local spread = 0
				for _, p in ipairs(pts) do
					local sd = (p - cvec):Length2D()
					if sd > spread then spread = sd end
				end
				if spread <= 460 then
					local skip = avoid_pos and avoid_r and (cvec - avoid_pos):Length2D() < avoid_r
					local has_ready = false
					for _, rp in ipairs(ready) do
						if (rp.pos - cvec):Length2D() <= 550 then has_ready = true break end
					end
					local any_path = true
					if not skip and not has_ready then
						local old_r = run.in_airlock and 290 or ((not backstage_open()) and 520 or 0)
						if old_r > 0 and plates.is_old_point and plates.is_old_point(cvec, old_r) then skip = true end
						if not skip and run.in_airlock and plates.path_ok then
							any_path = false
							for _, pt in ipairs(pts) do
								if plates.path_ok(hpos, pt) then any_path = true break end
							end
						end
					end
					if not skip then
						local sc = (cvec - ref):Length2D()
						if #pts == 4 then sc = sc - 950 end
						if has_ready then sc = sc - 4200 end
						if not any_path then sc = sc + 3800 end
						if run.in_airlock and not has_ready and plates.point_visible then
							local vis = plates.point_visible(cvec)
							if vis == false then sc = sc + 2600 end
						end
						if team_c and (team_c - cvec):Length2D() <= 680 then sc = sc - 1400 end
						if not run.in_airlock and run.safe and (cvec - run.safe):Length2D() < 700 then sc = sc + 1600 end
						if sc < best_score then best_score, best_pts = sc, pts end
					end
				end
			end
		end
	end
	if not best_pts then return {} end
	table.sort(best_pts, function(a, b)
		local oa, ob = false, false
		for _, pe in ipairs(peers) do
			if (pe.pos - a):Length2D() < 88 then oa = true end
			if (pe.pos - b):Length2D() < 88 then ob = true end
		end
		if oa ~= ob then return not oa end
		return (a - hpos):Length2D() < (b - hpos):Length2D()
	end)
	return best_pts
end

function plates.mark_entry_airlock(entry_pos)
	run.entry_airlocks = run.entry_airlocks or {}
	if not entry_pos then return end
	for _, e in ipairs(fight.entities()) do
		if Entity.GetClassName(e) == "CDOTA_DarkCarnival_Logic_Airlock" then
			local o = Entity.GetAbsOrigin(e)
			if o and (o - entry_pos):Length2D() < 560 then
				run.entry_airlocks[Entity.GetIndex(e)] = o
			end
		end
	end
end

function plates.is_entry_airlock(e, o)
	if not run.in_airlock or not e then return false end
	o = o or Entity.GetAbsOrigin(e)
	if not o then return false end
	if run.entry_airlocks then
		local prev = run.entry_airlocks[Entity.GetIndex(e)]
		if prev and (o - prev):Length2D() < 280 then return true end
	end
	return run.airlock_entry ~= nil and (o - run.airlock_entry):Length2D() < 560
end

function plates.point_visible(o)
	if not o then return nil end
	local fow = FogOfWar
	if fow and fow.IsPointVisible then
		local ok, res = pcall(fow.IsPointVisible, o)
		if ok and type(res) == "boolean" then return res end
	end
	return nil
end

local function push_old_pt(list, o, min_sep)
	if not o then return end
	local sep = min_sep or 110
	for _, p in ipairs(list) do
		if (o.x - p.x) ^ 2 + (o.y - p.y) ^ 2 < sep * sep and math.abs((o.z or 0) - (p.z or 0)) < 120 then
			return
		end
	end
	list[#list + 1] = {x = o.x, y = o.y, z = o.z or 0}
end

function plates.is_old_point(o, rad)
	if not o then return false end
	local r2 = (rad or 210) ^ 2
	if run.old_npc_pts then
		for _, p in ipairs(run.old_npc_pts) do
			local dx, dy = o.x - p.x, o.y - p.y
			if dx * dx + dy * dy <= r2 and math.abs((o.z or 0) - p.z) < 160 then
				return true
			end
		end
	end
	if run.old_plate_pts then
		for _, p in ipairs(run.old_plate_pts) do
			local dx, dy = o.x - p.x, o.y - p.y
			if dx * dx + dy * dy <= 110 * 110 and math.abs((o.z or 0) - p.z) < 160 then
				return true
			end
		end
	end
	if run.old_al_pts then
		for _, p in ipairs(run.old_al_pts) do
			local dx, dy = o.x - p.x, o.y - p.y
			if dx * dx + dy * dy <= r2 and math.abs((o.z or 0) - p.z) < 820 then
				return true
			end
		end
	end
	return false
end

function plates.is_old_npc(npc)
	if not npc then return false end
	local o = Entity.GetAbsOrigin(npc)
	if not o then return false end
	if run.old_npcs then
		local old = run.old_npcs[Entity.GetIndex(npc)]
		if old and (o - old):Length2D() < 280 then return true end
	end
	if run.old_npc_pts then
		for _, p in ipairs(run.old_npc_pts) do
			local dx, dy = o.x - p.x, o.y - p.y
			if dx * dx + dy * dy <= 210 * 210 and math.abs((o.z or 0) - p.z) < 160 then
				return true
			end
		end
	end
	return false
end

function plates.is_bad_npc(npc)
	if not npc or not run.bad_airlock_npcs then return false end
	local t = now()
	local idx = Entity.GetIndex(npc)
	local rec = run.bad_airlock_npcs[idx]
	if rec and t < rec.until_t then return true end
	local o = Entity.GetAbsOrigin(npc)
	if o then
		for _, r in pairs(run.bad_airlock_npcs) do
			if t < r.until_t and r.pos then
				local dx, dy = o.x - r.pos.x, o.y - r.pos.y
				if dx * dx + dy * dy <= 165 * 165 then return true end
			end
		end
	end
	return false
end

function plates.ban_npc(npc, dur, reason)
	if not npc then return end
	run.bad_airlock_npcs = run.bad_airlock_npcs or {}
	local idx = Entity.GetIndex(npc)
	local o = Entity.GetAbsOrigin(npc)
	run.bad_airlock_npcs[idx] = {until_t = now() + (dur or 45), pos = o and {x = o.x, y = o.y, z = o.z or 0} or nil}
	log("airlock: banned unreachable target", NPC.GetUnitName(npc) or "?", idx, reason or "wall")
end

function plates.track_airlock_entities(hero)
	if not run.in_airlock or not hero then return end
	local t = now()
	if t < (run.next_al_track or 0) then return end
	run.next_al_track = t + 0.8
	if type(run.cur_airlock_seen) ~= "table" or type(run.cur_airlock_seen.npcs) ~= "table" or type(run.cur_airlock_seen.als) ~= "table" then
		run.cur_airlock_seen = {npcs = {}, als = {}}
	end
	local seen_n = run.cur_airlock_seen.npcs
	local seen_a = run.cur_airlock_seen.als
	local hpos = Entity.GetAbsOrigin(hero)
	for _, n in ipairs(fight.world()) do
		if Entity.IsAlive(n) and not Entity.IsDormant(n) then
			local nm = NPC.GetUnitName(n) or ""
			if nm:find(NPC_PREFIX, 1, true) == 1 or nm == SHOPKEEPER or nm == "npc_dota_dark_carnival_shrine"
				or nm == "npc_dota_dark_carnival_elite_chest" or nm:find("door_prize", 1, true)
				or nm == "npc_dota_building_airlock_indicator" then
				local o = Entity.GetAbsOrigin(n)
				if o and (o - hpos):Length2D() < 1600 and plates.point_visible(o) ~= false then
					seen_n[Entity.GetIndex(n)] = o
				end
			end
		end
	end
	local _, airlocks = plates.get_scene_lists()
	for _, e in ipairs(airlocks) do
		if Entities.Contains(e) and not Entity.IsDormant(e) then
			local o = Entity.GetAbsOrigin(e)
			if o and (o - hpos):Length2D() < 1600 and plates.point_visible(o) ~= false then
				seen_a[Entity.GetIndex(e)] = o
			end
		end
	end
end

function plates.retire_airlock(origin_override)
	run.old_npcs = run.old_npcs or {}
	run.old_airlocks = run.old_airlocks or {}
	run.old_npc_pts = run.old_npc_pts or {}
	run.old_al_pts = run.old_al_pts or {}
	run.old_plate_pts = run.old_plate_pts or {}
	if run.cur_airlock_seen then
		for idx, o in pairs(run.cur_airlock_seen.npcs or {}) do
			run.old_npcs[idx] = o
			push_old_pt(run.old_npc_pts, o, 110)
		end
		for idx, o in pairs(run.cur_airlock_seen.als or {}) do
			run.old_airlocks[idx] = o
			push_old_pt(run.old_al_pts, o, 140)
		end
	end
	if run.airlock and Entities.Contains(run.airlock) then
		local o = Entity.GetAbsOrigin(run.airlock)
		run.old_airlocks[Entity.GetIndex(run.airlock)] = o
		push_old_pt(run.old_al_pts, o, 140)
	end
	for idx, o in pairs(run.entry_airlocks or {}) do
		run.old_airlocks[idx] = o
		push_old_pt(run.old_al_pts, o, 140)
	end
	local hero = Heroes.GetLocal()
	local hpos = origin_override or (hero and Entity.GetAbsOrigin(hero)) or nil
	local ref = origin_override or run.airlock_entry or hpos
	local function near_room(o, r)
		if not o then return false end
		if ref and (o - ref):Length2D() < r then return true end
		if not origin_override and hpos and (o - hpos):Length2D() < r then return true end
		return false
	end
	if ref or hpos then
		local anchor_p = ref or hpos
		local retired_als = {}
		local all_ents = fight.entities()
		for _, e in ipairs(all_ents) do
			if Entity.GetClassName(e) == "CDOTA_DarkCarnival_Logic_Airlock" then
				local o = Entity.GetAbsOrigin(e)
				if near_room(o, 1100) then
					run.old_airlocks[Entity.GetIndex(e)] = o
					push_old_pt(run.old_al_pts, o, 140)
					retired_als[#retired_als + 1] = o
				end
			end
		end
		if #retired_als > 0 then
			for _, e in ipairs(all_ents) do
				if Entity.GetClassName(e) == "C_DynamicProp" then
					local o = Entity.GetAbsOrigin(e)
					if o and plates.is_button_model(plates.prop_model(e)) then
						for _, ao in ipairs(retired_als) do
							if (o - ao):Length2D() <= 460 then
								push_old_pt(run.old_plate_pts, o, 75)
								break
							end
						end
					end
				end
			end
		end
		for _, n in ipairs(fight.world()) do
			if Entity.IsAlive(n) then
				local nm = NPC.GetUnitName(n) or ""
				if nm:find(NPC_PREFIX, 1, true) == 1 or nm == SHOPKEEPER or nm == "npc_dota_dark_carnival_shrine"
					or nm == "npc_dota_dark_carnival_elite_chest" or nm:find("door_prize", 1, true)
					or nm == "npc_dota_building_airlock_indicator" then
					local o = Entity.GetAbsOrigin(n)
					local vis = plates.point_visible(o)
					local is_lit = not Entity.IsDormant(n) and vis ~= false
					local in_cur = (is_lit and near_room(o, 2600) and (not plates.near_path_ok or plates.near_path_ok(anchor_p, o, 220)))
						or near_room(o, 650)
					if in_cur then
						run.old_npcs[Entity.GetIndex(n)] = o
						push_old_pt(run.old_npc_pts, o, 110)
					end
				end
			end
		end
	end
end

local function find_airlock(hero)
	local peers, ready, team_c = plates.ally_info(hero)
	local hpos = Entity.GetAbsOrigin(hero)
	local bad_map = run.bad_airlocks or {}
	local old_map = run.old_airlocks or {}
	local function is_old_al(e, o)
		local prev = old_map[Entity.GetIndex(e)]
		if prev ~= nil and (o - prev):Length2D() < 280 then return true end
		if run.old_al_pts then
			for _, p in ipairs(run.old_al_pts) do
				local dx, dy = o.x - p.x, o.y - p.y
				if dx * dx + dy * dy <= 310 * 310 and math.abs((o.z or 0) - p.z) < 160 then
					return true
				end
			end
		end
		return false
	end
	local function ready_near(o)
		for _, rp in ipairs(ready) do
			if (rp.pos - o):Length2D() <= 680 then return true end
		end
		return false
	end
	if run.in_airlock and run.airlock and Entities.Contains(run.airlock) then
		local cidx = Entity.GetIndex(run.airlock)
		local cached_o = Entity.GetAbsOrigin(run.airlock)
		local bad = bad_map[cidx] == true or is_old_al(run.airlock, cached_o)
			or (plates.is_entry_airlock(run.airlock, cached_o) and not ready_near(cached_o))
		for _, rp in ipairs(ready) do
			if (rp.pos - cached_o):Length2D() > 700 then bad = true break end
		end
		if not bad and not ready[1] and team_c and run.airlock_entry then
			local td = (team_c - run.airlock_entry):Length2D()
			local cd = (cached_o - run.airlock_entry):Length2D()
			if td > cd + 700 and (team_c - cached_o):Length2D() > 800 then bad = true end
		end
		if not bad then return run.airlock end
		run.airlock = nil
	end
	local anchor = Entity.GetAbsOrigin(hero)
	if ready[1] then
		anchor = ready[1].pos
	elseif run.in_airlock then
		local entry = run.airlock_entry
		local npc = nearest_npc(hero, function(name, n)
			if not (name:find(NPC_PREFIX, 1, true) == 1 or name == SHOPKEEPER) then return false end
			if plates.is_old_npc(n) or plates.is_bad_npc(n) then return false end
			local no = Entity.GetAbsOrigin(n)
			if plates.point_visible(no) == false then return false end
			if plates.near_path_ok and not plates.near_path_ok(hpos, no, 150) then return false end
			return not entry or (no - entry):Length2D() > 380
		end, 4600) or nearest_npc(hero, function(name, n)
			if not (name:find(NPC_PREFIX, 1, true) == 1 or name == SHOPKEEPER) then return false end
			if plates.is_old_npc(n) or plates.is_bad_npc(n) then return false end
			local no = Entity.GetAbsOrigin(n)
			if plates.near_path_ok and not plates.near_path_ok(hpos, no, 150) then return false end
			return true
		end, 4600)
		if team_c and entry and (team_c - entry):Length2D() > 500 then
			anchor = team_c
		elseif npc then
			anchor = Entity.GetAbsOrigin(npc)
		elseif team_c then
			anchor = team_c
		elseif entry then
			local best_p, best_pd = nil, 450
			for _, pe in ipairs(peers) do
				local pd = (pe.pos - entry):Length2D()
				if pd > best_pd then best_p, best_pd = pe.pos, pd end
			end
			if best_p then anchor = best_p end
		end
	elseif run.arrow then
		anchor = run.arrow
	elseif team_c then
		anchor = team_c
	end
	local cands = {}
	local _, airlocks = plates.get_scene_lists()
	for _, e in ipairs(airlocks) do
		if Entities.Contains(e) then
			local o = Entity.GetAbsOrigin(e)
			local d = (o - anchor):Length2D()
			if d < 5800 then
				cands[#cands + 1] = {
					e = e, o = o, d = d,
					bad = bad_map[Entity.GetIndex(e)] == true,
					old = is_old_al(e, o),
					entry = plates.is_entry_airlock(e, o),
				}
			end
		end
	end
	local has_non_spawn = false
	if not run.in_airlock and run.safe and not ready[1] then
		for _, c in ipairs(cands) do
			if (c.o - run.safe):Length2D() > 850 and not c.old then has_non_spawn = true break end
		end
	end
	local best, pick = math.huge, nil
	for _, c in ipairs(cands) do
		local skip = false
		local sc = c.d
		if run.in_airlock then
			if (c.entry or c.old or c.bad) and not ready_near(c.o) then skip = true end
			if not skip and not ready_near(c.o) and plates.near_path_ok and not plates.near_path_ok(hpos, c.o, 220) then
				sc = sc + 3400
			end
		elseif not ready[1] then
			if c.old or c.bad then skip = true end
			if has_non_spawn and (c.o - run.safe):Length2D() < 750 then skip = true end
		end
		if run.in_airlock and not ready_near(c.o) and plates.point_visible(c.o) == false then
			sc = sc + 2600
		end
		if not skip and sc < best then
			best, pick = sc, c.e
		end
	end
	if run.in_airlock then run.airlock = pick end
	return pick
end

function plates.item_name(e)
	local function read(get)
		if not get then return nil end
		local ok, it = pcall(get, e)
		if not (ok and it) then return nil end
		local ok_n, n = pcall(Ability.GetName, it)
		if ok_n and type(n) == "string" and n ~= "" then return n:lower() end
	end
	return read(PhysicalItem and PhysicalItem.GetItem) or read(PhysicalItems and PhysicalItems.GetItem) or ""
end

function plates.pickup_desc(e)
	local parts = {}
	local cn = Entity.GetClassName(e)
	if cn and cn ~= "" then parts[#parts + 1] = cn:lower() end
	local un = Entity.GetUnitName and Entity.GetUnitName(e)
	if type(un) == "string" and un ~= "" then parts[#parts + 1] = un:lower() end
	local inm = plates.item_name(e)
	if inm ~= "" then parts[#parts + 1] = inm end
	if Entity.GetModelName then
		local ok_m, m = pcall(Entity.GetModelName, e)
		if ok_m and type(m) == "string" and m ~= "" then parts[#parts + 1] = m:lower() end
	end
	if Entity.GetField then
		for _, fld in ipairs({"m_szPickupName", "m_strPickupName", "m_iszPickupName", "m_szItemName", "m_hItem"}) do
			local ok_f, fv = pcall(Entity.GetField, e, fld, false)
			if ok_f and fv then
				if type(fv) == "string" and fv ~= "" then
					parts[#parts + 1] = fv:lower()
				elseif type(fv) == "userdata" and Entity.IsEntity and Entity.IsEntity(fv) then
					local ok_an, an = pcall(Ability.GetName, fv)
					if ok_an and type(an) == "string" and an ~= "" then parts[#parts + 1] = an:lower() end
				end
			end
		end
	end
	return table.concat(parts, " ")
end

function plates.classify_pickup(e)
	local s = plates.pickup_desc(e)
	if s:find("extra_life", 1, true) or s:find("bonus_life", 1, true) or s:find("life_pickup", 1, true)
		or s:find("item_dark_carnival_life", 1, true) or s:find("revive", 1, true) or s:find("aegis", 1, true)
		or s:find("1up", 1, true) or s:find("heart_container", 1, true) or s:find("phoenix_ash", 1, true) then
		return "life", s
	end
	if s:find("affix", 1, true) or s:find("scroll", 1, true) or s:find("augment", 1, true)
		or s:find("socket_tool", 1, true) or s:find("relic_", 1, true) or s:find("souvenir", 1, true) then
		return "affix", s
	end
	if s:find("coin", 1, true) or s:find("gold", 1, true) or s:find("bag_of_gold", 1, true)
		or s:find("goblins_greed", 1, true) or s:find("treasure", 1, true) or s:find("jackpot", 1, true)
		or s:find("ticket", 1, true) or s:find("cog", 1, true) or s:find("gem", 1, true)
		or s:find("bounty", 1, true) or s:find("dollar", 1, true) or s:find("money", 1, true) then
		return "coin", s
	end
	if s:find("tome", 1, true) or s:find("aghanim", 1, true) or s:find("shard", 1, true)
		or s:find("xp_pickup", 1, true) or s:find("wisdom", 1, true) or s:find("book", 1, true)
		or s:find("attribute", 1, true) or s:find("star", 1, true) or s:find("cheese", 1, true) then
		return "tome", s
	end
	if s:find("mana", 1, true) or s:find("mp_orb", 1, true) or s:find("mp_pot", 1, true)
		or s:find("clarity", 1, true) or s:find("mango", 1, true) or s:find("famango", 1, true)
		or s:find("blue_potion", 1, true) or s:find("potion_blue", 1, true) or s:find("orb_blue", 1, true)
		or s:find("bottle_mp", 1, true) or s:find("arcane_orb", 1, true) or s:find("soda", 1, true) then
		return "mana", s
	end
	if s:find("health", 1, true) or s:find("heal", 1, true) or s:find("hp_orb", 1, true) or s:find("hp_pot", 1, true)
		or s:find("salve", 1, true) or s:find("flask", 1, true) or s:find("tango", 1, true)
		or s:find("faerie", 1, true) or s:find("meat", 1, true) or s:find("drumstick", 1, true)
		or s:find("turkey", 1, true) or s:find("chicken", 1, true) or s:find("ham", 1, true)
		or s:find("apple", 1, true) or s:find("cake", 1, true) or s:find("food", 1, true)
		or s:find("candy_heal", 1, true) or s:find("lollipop", 1, true) or s:find("popcorn", 1, true)
		or s:find("hotdog", 1, true) or s:find("pretzel", 1, true) or s:find("red_potion", 1, true)
		or s:find("potion_red", 1, true) or s:find("potion_green", 1, true) or s:find("green_potion", 1, true)
		or s:find("orb_red", 1, true) or s:find("orb_green", 1, true) or s:find("cube_green", 1, true)
		or s:find("green_cube", 1, true) or s:find("heal_box", 1, true) or s:find("hp_box", 1, true)
		or s:find("medkit", 1, true) or s:find("candy", 1, true) or s:find("berry", 1, true)
		or s:find("lotus", 1, true) or s:find("cookie", 1, true) or s:find("donut", 1, true)
		or s:find("elixir", 1, true) or s:find("present", 1, true) or s:find("gift", 1, true)
		or s:find("regen", 1, true) or s:find("heart_small", 1, true) or s:find("bottle_hp", 1, true) then
		return "hp", s
	end
	if s:find("banana", 1, true) or s:find("peel", 1, true) or s:find("bomb", 1, true)
		or s:find("mine", 1, true) or s:find("trap", 1, true) or s:find("hazard", 1, true) then
		return "hazard", s
	end
	if s:find("life", 1, true) then return "life", s end
	return "other", s
end

function plates.is_other_owner(hero, e)
	if not (Entity.GetField and hero and e) then return false end
	local my_pid = nil
	if Hero and Hero.GetPlayerID then
		local ok_p, pid = pcall(Hero.GetPlayerID, hero)
		if ok_p and type(pid) == "number" and pid >= 0 then my_pid = pid end
	end
	if not my_pid then
		local ok_p, pid = pcall(Entity.GetField, hero, "m_iPlayerID", false)
		if ok_p and type(pid) == "number" and pid >= 0 then my_pid = pid end
	end
	if my_pid then
		for _, fld in ipairs({"m_iOwnerPlayerID", "m_nPlayerOwnerID", "m_nTargetPlayerID", "m_iPlayerOwnerID", "m_iPlayerID"}) do
			local ok_f, ov = pcall(Entity.GetField, e, fld, false)
			if ok_f and type(ov) == "number" and ov >= 0 and ov ~= my_pid then
				return true
			end
		end
	end
	return false
end

function plates.mana_frac(hero)
	local mm = NPC.GetMaxMana and NPC.GetMaxMana(hero) or 0
	if not mm or mm <= 1 then return 1.0 end
	local m = NPC.GetMana and NPC.GetMana(hero) or 0
	return m / mm
end

function plates.exit_drop(pos, pt, kind, hp, exit, left, speed)
	if not exit or not left or left > 14 then return true end
	local direct = (exit - pos):Length2D()
	local d = (pt - pos):Length2D()
	local remaining = (pt - exit):Length2D()
	local need = kind == "hp" and hp < 0.44 or kind == "life"
	if d <= 105 then return true end
	if remaining > direct + (need and 95 or 32) then return false end
	local room = math.max(0, (left - 2.1) * math.max(160, speed or 300) - 1.22 * direct)
	return d + remaining - direct <= math.min(need and 270 or 135, room + 28)
end

local function nearest_pickup(hero, radius, opts)
	local t = now()
	local scan_interval = (opts and opts.fast) and 0.35 or 0.75
	if t >= (run.next_pickup_scan or 0) then
		run.next_pickup_scan = t + scan_interval
		local list, seen = {}, {}
		local all_e = fight.entities()
		if type(all_e) == "table" then
			for _, e in pairs(all_e) do
				if e and Entity.IsEntity(e) then
					local cn = Entity.GetClassName(e) or ""
					local is_phys = (cn == "CDOTA_Item_Physical" or cn == "C_DOTA_Item_Physical")
					if cn == "CDOTA_DarkCarnival_Pickup" or cn == "C_DOTA_DarkCarnival_Pickup" or is_phys then
						local idx = Entity.GetIndex(e)
						if not seen[idx] then
							seen[idx] = true
							list[#list + 1] = {e = e, idx = idx, phys = is_phys}
						end
					end
				end
			end
		end
		local plist = fight.physical_items()
		if type(plist) == "table" then
			for _, pi in pairs(plist) do
				if pi and Entity.IsEntity(pi) then
					local idx = Entity.GetIndex(pi)
					if not seen[idx] then
						seen[idx] = true
						list[#list + 1] = {e = pi, idx = idx, phys = true}
					end
				end
			end
		end
		run.pickups = list
	end
	run.pickup_skip = run.pickup_skip or {}
	run.pickup_skip_temp = run.pickup_skip_temp or {}
	run.pickup_meta = run.pickup_meta or {}
	local pos = Entity.GetAbsOrigin(hero)
	local hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
	local mp = plates.mana_frac(hero)
	local include_phys = opts == nil or opts.include_physical ~= false
	local coins_only = opts and opts.coins_only == true
	local heal_priority = opts and opts.heal_priority == true
	local heal_only = opts and opts.heal_only == true
	local check_path = opts and opts.check_path == true
	local safe_only = opts and opts.safe_only == true
	local allow_hp_t = (opts and opts.hp_thresh) or 0.86
	local allow_mp_t = (opts and opts.mp_thresh) or 0.86
	local best_sc, pick, pick_info = math.huge, nil, nil
	for _, rec in ipairs(run.pickups or {}) do
		local e, idx = rec.e, rec.idx
		if (include_phys or not rec.phys)
			and Entities.Contains(e) and not Entity.IsDormant(e)
			and run.pickup_skip[idx] ~= e
			and not (run.pickup_skip_temp[idx] and t < run.pickup_skip_temp[idx]) then
			local o = Entity.GetAbsOrigin(e)
			if o and math.abs((o.z or pos.z) - pos.z) <= 280 then
				local d = (o - pos):Length2D()
				if d <= radius then
					local meta = run.pickup_meta[idx]
					if not meta or meta.e ~= e or (meta.retry and t >= meta.retry) then
						local other_own = plates.is_other_owner(hero, e)
						local k_p, d_p = nil, nil
						if not other_own then k_p, d_p = plates.classify_pickup(e) end
						meta = {e = e, other = other_own, kind = k_p, desc = d_p, retry = k_p == "other" and t + 0.25 or nil}
						run.pickup_meta[idx] = meta
					end
					if meta.other then
						run.pickup_skip[idx] = e
					elseif plates.is_old_point(o, 220) then
						run.pickup_skip[idx] = e
					else
						local kind, desc = meta.kind, meta.desc
						if kind == "other" and ui.debug and ui.debug:Get() then
							run.pickup_seen_dbg = run.pickup_seen_dbg or {}
							if not run.pickup_seen_dbg[desc] then
								run.pickup_seen_dbg[desc] = true
								log("pickup dbg", desc:sub(1, 90))
							end
						end
						local skip_kind = (kind == "hazard")
							or (kind == "hp" and (hp >= allow_hp_t or (not heal_only and TEAM.should_yield_hp_orb(hero, o))))
							or (kind == "mana" and mp >= allow_mp_t)
							or (heal_only and kind ~= "hp" and kind ~= "life")
							or (kind == "other" and not rec.phys and hp >= 0.84 and mp >= 0.78 and d > 180)
							or (coins_only and kind ~= "coin" and kind ~= "life" and kind ~= "tome" and kind ~= "affix" and (kind ~= "other" or not rec.phys))
						if not skip_kind and heal_only and safe_only and #fight.enemies(hero, o, 350) > 0 then skip_kind = true end
						if not skip_kind and opts and opts.exit_pos and ((kind == "hp" and hp >= 0.72) or (kind == "mana" and mp >= 0.5) or (kind == "other" and hp >= 0.72 and mp >= 0.5)) then
							local d_me_ex = (pos - opts.exit_pos):Length2D()
							local d_it_ex = (o - opts.exit_pos):Length2D()
							if d_it_ex > d_me_ex + 200 and d > 180 then
								skip_kind = true
							end
						end
						if not skip_kind and opts and opts.exit_left and not plates.exit_drop(pos, o, kind, hp, opts.exit_pos, opts.exit_left, NPC.GetMoveSpeed(hero)) then
							skip_kind = true
						end
						if not skip_kind and rec.phys and kind == "affix" then
							local has_free = false
							for sl = 0, 8 do
								if not NPC.GetItemByIndex(hero, sl) then has_free = true; break end
							end
							if not has_free then skip_kind = true end
						end
						if not skip_kind and safe_only and shared.danger_at and (shared.danger_at(o.x, o.y) or 0) > 0.25 then
							skip_kind = true
						end
						if not skip_kind and check_path then
							if not plates.near_path_ok(pos, o, 110) then
								skip_kind = true
							end
						end
						if not skip_kind then
							local bonus
							if heal_priority and hp < 0.58 then
								bonus = (kind == "hp" and -1400)
									or (kind == "life" and -900)
									or (kind == "other" and -480)
									or (kind == "coin" and -160)
									or 0
							else
								bonus = (kind == "life" and -420)
									or (kind == "coin" and -90)
									or (kind == "affix" and -220)
									or (kind == "tome" and -200)
									or (kind == "hp" and hp < 0.48 and -520)
									or 0
							end
							local sc = d + bonus
							if sc < best_sc then
								best_sc, pick, pick_info = sc, e, {idx = idx, phys = rec.phys, kind = kind, pos = o, d = d}
							end
						end
					end
				end
			end
		end
	end
	return pick, pick_info
end

function plates.loot_route(hero, pos, o, kind, t)
	if run.in_airlock then return true end
	local hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
	local dx, dy = o.x - pos.x, o.y - pos.y
	local len2 = dx * dx + dy * dy
	local d = math.sqrt(len2)
	local heal = kind == "hp"
	local recent = run.hit_at and t >= run.hit_at and t - run.hit_at < 2.6
	if hp < 0.40 and recent and not heal and d > 65 then return false end
	if d <= 48 then return true end
	local danger = shared.danger_at
	if danger then
		local steps = math.min(22, math.ceil(d / 110))
		for i = 1, steps do
			if (danger(pos.x + dx * i / steps, pos.y + dy * i / steps) or 0) > 0.25 then return false end
		end
	end
	if hp > 0.46 then return true end
	local lead = math.min(0.7, d / math.max(220, NPC.GetMoveSpeed(hero) or 300))
	local nearby = 0
	for _, u in ipairs(fight.enemies(hero, pos, d + 1100)) do
		if not (u.decoy or u.attack_only or u.visible == false) then
			local ux, uy = u.x - pos.x, u.y - pos.y
			if ux * ux + uy * uy < 422500 then nearby = nearby + 1 end
			local tx, ty = ux + (u.vx or 0) * lead, uy + (u.vy or 0) * lead
			local approaching = tx * dx + ty * dy
			local f = math.min(1, math.max(0, approaching / len2))
			local r = u.big and 690 or (hp < 0.22 and 560 or 375)
			if (approaching > 0 and (tx - dx * f) ^ 2 + (ty - dy * f) ^ 2 < r * r)
				or (ux * dx + uy * dy > 0 and (ux - dx) ^ 2 + (uy - dy) ^ 2 < r * r) then return false end
		end
	end
	if nearby > 0 and not heal then return false end
	return nearby < 4 or (heal and d <= 185)
end

function plates.approach_pickup(hero, e, info, max_walk_s)
	if not (e and Entities.Contains(e) and not Entity.IsDormant(e)) then
		run.pickup_watch = nil
		return false
	end
	local t = now()
	local idx = (info and info.idx) or Entity.GetIndex(e)
	local o = (info and info.pos) or Entity.GetAbsOrigin(e)
	local is_phys = info and info.phys == true
	local kind = (info and info.kind) or "other"
	local pos = Entity.GetAbsOrigin(hero)
	local d = (o - pos):Length2D()
	run.pickup_skip = run.pickup_skip or {}
	run.pickup_skip_temp = run.pickup_skip_temp or {}
	if not plates.loot_route(hero, pos, o, kind, t)
		or (kind ~= "hp" and not run.in_airlock and ext.loot_unsafe(hero, fight.enemies(hero, pos, 650))) then
		run.pickup_skip_temp[idx] = t + 0.85
		if run.pickup_watch and run.pickup_watch.idx == idx then
			run.pickup_watch, run.last_move, run.path = nil, nil, nil
		end
		return false
	end

	local pw = run.pickup_watch
	if not pw or pw.idx ~= idx or t - (pw.seen or t) > 1.0 then
		pw = {idx = idx, started = t, arrived = nil, clicked = 0, last_pos = pos, move_t = t}
		run.pickup_watch = pw
	end
	pw.seen = t
	if (pos - pw.last_pos):Length2D() > 38 then
		pw.last_pos, pw.move_t = pos, t
	end
	local arrive_r = is_phys and 175 or 72
	if d <= arrive_r then
		pw.arrived = pw.arrived or t
		local hold_s = t - pw.arrived
		local max_hold = is_phys and 1.15 or 0.90
		if hold_s >= max_hold then
			local hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
			local mp = plates.mana_frac(hero)
			if not is_phys and kind == "other" and (hp >= 0.94 or mp >= 0.94) then
				run.pickup_skip_temp[idx] = t + 10.0
				log("pickup: temp skip full-resource orb", idx)
			else
				run.pickup_skip[idx] = e
				log("pickup: skipping unpickable/ally drop", kind, idx)
			end
			run.pickup_watch = nil
			return false
		end
	elseif (t - pw.started > (max_walk_s or 4.0)) or (t - pw.move_t > 2.0 and not NPC.IsStunned(hero)) then
		run.pickup_skip_temp[idx] = t + 10.0
		run.pickup_watch = nil
		log("pickup: skipping unreachable drop", kind, idx)
		return false
	end

	set_task("pickup")
	if is_phys and d <= 260 then
		if t >= (pw.clicked or 0) then
			pw.clicked = t + 0.45
			if ORDER.DOTA_UNIT_ORDER_PICKUP_ITEM then
				order(ORDER.DOTA_UNIT_ORDER_PICKUP_ITEM, e)
			else
				order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_TARGET, e)
			end
		end
	elseif d <= 130 then
		move_to(o, false)
	else
		walk_to(o, false)
	end
	return true
end

function plates.loot_low(hero, drop_r, crate_r)
	local pos = Entity.GetAbsOrigin(hero)
	local ldrop, linfo = nearest_pickup(hero, drop_r, {fast = true, safe_only = true, include_physical = true, hp_thresh = 0.9, mp_thresh = 0.9})
	if ldrop and linfo and (linfo.kind == "hp" or linfo.kind == "mana" or linfo.kind == "life" or (linfo.kind == "other" and not linfo.phys))
		and plates.approach_pickup(hero, ldrop, linfo, 3.6) then
		return true
	end
	local lskip = run.loot_crate_skip or {}
	run.loot_crate_skip = lskip
	local lcrate = nearest_npc(hero, function(name, n)
		return (name == "npc_dota_crate" or name == "npc_dota_vase") and not lskip[n]
			and math.abs((Entity.GetAbsOrigin(n).z or pos.z) - pos.z) <= 280
	end, crate_r)
	if not lcrate then return false end
	return plates.hit_crate(hero, lcrate)
end

function plates.hit_crate(hero, crate)
	set_task("pickup")
	local lm = run.last_move
	if lm and lm.attack_target == crate then
		if now() > (lm.until_t or 0) + 3 then
			run.loot_crate_skip = run.loot_crate_skip or {}
			run.loot_crate_skip[crate] = true
		elseif not NPC.IsAttacking(hero) and not NPC.IsRunning(hero) then
			order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, crate)
		end
	else
		order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, crate)
		run.last_move = {attack_target = crate, pos = Entity.GetAbsOrigin(crate), until_t = now() + 3}
	end
	return true
end

local function phase_left()
	local gm = run.gamemode
	if not (gm and Entities.Contains(gm)) then
		gm = nil
		if now() >= (run.next_gm_scan or 0) then
			run.next_gm_scan = now() + 5
			for _, e in ipairs(fight.entities()) do
				if Entities.Contains(e) and Entity.GetClassName(e) == "CDOTA_DarkCarnival_GameMode" then gm = e break end
			end
		end
		run.gamemode = gm
	end
	if gm then
		local rn = Entity.GetField(gm, "m_nCurrentRoundNumber")
		if type(rn) == "number" and rn > 0 then shared.round_num = rn end
	end
	local left = gm and Entity.GetField(gm, "m_nPhaseTimeLeft")
	if type(left) == "number" and left >= 0 then
		run.route_deadline = now() + left
		return left
	end
	if run.ten_left then return math.max(0, 10 - (now() - run.ten_left)) end
	return nil
end

function ext.al_live(radius)
	local hero = Heroes.GetLocal()
	if not hero or not Entity.IsAlive(hero) then return nil end
	for _, u in ipairs(fight.enemies(hero, Entity.GetAbsOrigin(hero), radius)) do
		local nm = (u.name or ""):lower()
		if not u.attack_only and not u.prio_destroy and u.visible ~= false and not nm:find("crate", 1, true)
			and not nm:find("vase", 1, true) and not nm:find("chest", 1, true) and not nm:find("dummy", 1, true) then
			return true
		end
	end
	return false
end

function ext.airlock_hud(raw)
	if not raw then
		run.al_clock, run.al_suspect, run.al_wave, run.al_calm, run.al_poll = nil, nil, nil, nil, nil
		return false
	end
	local t = now()
	local left = phase_left()
	local prev = run.al_clock
	if left then
		run.al_clock = left
		if prev and prev <= 8 and left >= 40 and left <= 180 and (run.al_wave or (run.airlock_at and t - run.airlock_at >= 8)) then
			run.al_suspect = t + 15
			run._obj_hud_next = 0
		end
	end
	if run.al_wave then
		if t < run.al_wave and t > run.al_wave - 190 then
			if run.al_suspect then
				if left and t <= run.al_suspect and ext.al_live(850) then
					run.al_wave, run.al_suspect, run.al_calm, run.al_poll = t + left + 3, nil, nil, nil
					run.dialog = nil
					log("airlock: timer restarted with enemies nearby, resuming combat")
					return false
				end
				if run.al_suspect > run.al_wave then run.al_wave = run.al_suspect end
			end
			local calm = run.al_calm and t >= run.al_calm and t - run.al_calm >= 4
			if not run.al_poll or t >= run.al_poll or run.al_poll - t > 1.5 then
				run.al_poll = t + 1
				local live = ext.al_live(calm and 850 or 1600)
				if live == false then run.al_calm = run.al_calm or t
				elseif live or not calm then
					if calm then log("airlock: enemies back, resuming combat") end
					run.al_calm = nil
				end
			end
			if not run.al_calm or t - run.al_calm < 4 or t < run.al_calm then return false end
			if not run.in_airlock then log("airlock: wave cleared, back to airlock") end
			return true
		end
		run.al_wave, run.al_suspect, run.al_calm, run.al_poll = nil, nil, nil, nil
	end
	if not run.al_suspect then return true end
	if t > run.al_suspect or t < run.al_suspect - 16 then
		run.al_suspect = nil
		return true
	end
	if not ext.al_live(850) then return true end
	run.al_wave, run.al_suspect = t + (left or 120) + 3, nil
	run.dialog = nil
	log("airlock: timer restarted with enemies nearby, resuming combat")
	return false
end

function plates.travel_time(hero, from, to)
	if not to then return math.huge end
	local ok, length = plates.path_ok(from, to)
	local speed = math.max(100, NPC.GetMoveSpeed(hero) or 300)
	if not ok then return 1.6 * (to - from):Length2D() / speed end
	return math.max(1.2 * length, 1.35 * (to - from):Length2D()) / speed
end

function plates.boss_clock(samples, hp, maxhp, t, left, hero_hp, allies, leaving)
	if left > 32 or hp <= math.max(350, maxhp * 0.075) then return false, 0 end
	local first = samples[1]
	if not first or t < first.t then return false, 0 end
	local age = t - first.t
	local critical = hero_hp < 0.39
	local deadline = critical and 28 or (hero_hp < 0.62 and 21 or 15)
	if leaving then deadline = math.max(deadline, 25) end
	if left > deadline or age < math.min(critical and 6 or 10, math.max(2.5, left * 0.65)) then return false, 0 end
	local recent = first
	for i = #samples, 1, -1 do
		if t - samples[i].t >= 5 then
			recent = samples[i]
			break
		end
	end
	local rate = math.max(0, (first.hp - hp) / age, (recent.hp - hp) / math.max(1, t - recent.t))
	local margin = (allies >= 2 and 1.75 or 1.45) * (leaving and 0.85 or 1)
	if hp <= math.max(rate * math.max(1, left) * margin, maxhp * 0.13) then return false, rate end
	return true, rate
end

local function boss_out_of_reach(hero)
	local left = phase_left()
	local gm = run.gamemode
	local round = gm and Entities.Contains(gm) and Entity.GetField(gm, "m_nCurrentRoundNumber")
	local enc = (run.encounter or ""):lower()
	if type(round) ~= "number" or round < 1 or round >= 12 or not left or left <= 0 or left > 52
		or enc:find("final", 1, true) or enc:find("cogliacci", 1, true) or enc:find("ringmaster", 1, true)
		or run.backstage_event or run.in_airlock then
		run.boss_samples, run.boss_hopeless = nil, false
		return false
	end
	local t, w = now(), run.boss_samples
	if not w or w.room ~= enc or w.round ~= round or t < w.at or left > (w.left or left) + 3 then
		w = {room = enc, round = round, at = t, left = left, series = {}}
		run.boss_samples, run.boss_hopeless = w, false
	elseif t - w.at < 0.38 then
		return run.boss_hopeless == true
	end
	w.at, w.left = t, left
	local pos = Entity.GetAbsOrigin(hero)
	local ratio = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
	local found, hopeless, remain, damage, seen = false, true, 0, 0, {}
	for _, u in ipairs(fight.enemies(hero, pos, 14000)) do
		if u.npc and Entities.Contains(u.npc) and not (u.decoy or u.prio_destroy) then
			local name = u.name or NPC.GetUnitName(u.npc) or ""
			if name:find("_automaton$") or NPC.IsBoss(u.npc) or name:find("_boss_", 1, true) then
				if name:find("cogliacci", 1, true) or name:find("ringmaster", 1, true) or name:find("final", 1, true) then
					run.boss_samples, run.boss_hopeless = nil, false
					return false
				end
				found = true
				if u.visible == false or not fight.hittable(u.npc) or not u.hp or u.hp <= 0 then
					hopeless = false
				else
					local id = Entity.GetIndex(u.npc)
					local maxhp = math.max(1, Entity.GetMaxHealth(u.npc) or 0)
					local data = w.series[id]
					if not data or data.npc ~= u.npc or data.maxhp ~= maxhp then
						data = {npc = u.npc, maxhp = maxhp, samples = {}}
						w.series[id] = data
					end
					local samples = data.samples
					if #samples == 0 or t - samples[#samples].t >= 0.95 then samples[#samples + 1] = {t = t, hp = u.hp} end
					while #samples > 1 and t - samples[1].t > 22 do table.remove(samples, 1) end
					seen[id] = true
					local allies = 0
					if left <= 32 then
						for _, ally in ipairs(Heroes.InRadius(Vector(u.x, u.y, u.z or 0), 1800, Entity.GetTeamNum(hero), Enum.TeamType.TEAM_FRIEND, true, true) or {}) do
							if ally ~= hero and Entities.Contains(ally) and Entity.IsAlive(ally) and not NPC.IsIllusion(ally) then allies = allies + 1 end
						end
					end
					local skip, rate = plates.boss_clock(samples, u.hp, maxhp, t, left, ratio, allies, run.boss_hopeless)
					remain, damage = remain + u.hp, damage + rate
					if not skip then hopeless = false end
				end
			end
		end
	end
	for id, data in pairs(w.series) do
		if not seen[id] and t - data.samples[#data.samples].t > 2 then w.series[id] = nil end
	end
	hopeless = found and hopeless
	if hopeless ~= run.boss_hopeless then
		log("boss", hopeless and "out of reach, surviving the clock" or "within reach", string.format("hp %.0f, %.0f/s, %.0fs left", remain, damage, left))
	end
	run.boss_hopeless = hopeless
	return hopeless
end

local GRID = 64
local function cell_of(v) return math.floor(v / GRID) end
local function grid_key(cx, cy) return (cx + 1024) * 4096 + (cy + 1024) end

local function wall_cell_blocked(cells, k, t)
	if not cells then return false end
	local exp = cells[k]
	return exp ~= nil and t < exp
end

local function learn_wall_cell(x, y, ttl)
	local key = grid_key(cell_of(x), cell_of(y))
	local lh = Heroes.GetLocal()
	local lp = lh and Entity.GetAbsOrigin(lh)
	if lp and key == grid_key(cell_of(lp.x), cell_of(lp.y)) then return end
	run.wall_cells = run.wall_cells or {}
	local t = now()
	local ttl_eff = ttl or 45
	if run.wall_hits_of ~= run.wall_cells then run.wall_hits, run.wall_hits_of = {}, run.wall_cells end
	local hit = run.wall_hits[key]
	if not hit then run.wall_hits[key] = {1, t} elseif t - hit[2] > 1 then hit[1], hit[2] = hit[1] + 1, t end
	if run.backstage_since or run.timed_stage then ttl_eff = math.min(ttl_eff, 8) end
	local until_t = t + ttl_eff
	local cur = run.wall_cells[key]
	if cur and cur > t then
		run.wall_cells[key] = math.max(cur, until_t)
		return
	end
	run.wall_cells[key] = until_t
	run.wall_version = (run.wall_version or 0) + 1
	if t >= (run.wall_reset_at or 0) + 3 then run.wall_reset_at = t + 3 end
end

shared.learn_wall = learn_wall_cell
shared.blocked_at = function(x, y)
	return wall_cell_blocked(run.wall_cells, grid_key(cell_of(x), cell_of(y)), now())
end

function plates.get_tree_cache()
	local f = GlobalVars.GetFrameCount()
	local tc = run.tree_cache
	if tc and tc.last_f == f then return tc end
	local t = now()
	local hero = Heroes.GetLocal()
	local hpos = hero and Entity.GetAbsOrigin(hero) or nil
	if tc and t < tc.until_t then
		if not hpos or not tc.hx then tc.last_f = f; return tc end
		local dx, dy = hpos.x - tc.hx, hpos.y - tc.hy
		if dx * dx + dy * dy <= 750 * 750 then tc.last_f = f; return tc end
	end
	if not run._map_tree_chunks and Trees and Trees.GetAll then
		local chunks = {}
		for _, tr in ipairs(Trees.GetAll()) do
			if tr and Entity.IsEntity(tr) then
				local o = Entity.GetAbsOrigin(tr)
				if o then
					local ck = grid_key(math.floor(o.x / 2048), math.floor(o.y / 2048))
					local list = chunks[ck]
					if not list then list = {}; chunks[ck] = list end
					list[#list + 1] = tr
					list[#list + 1] = o.x
					list[#list + 1] = o.y
				end
			end
		end
		if next(chunks) ~= nil then run._map_tree_chunks = chunks end
	end
	local cells, buckets = {}, {}
	local function stamp_xy(ox, oy)
		local bx, by = math.floor(ox / 256), math.floor(oy / 256)
		local bk = grid_key(bx, by)
		local list = buckets[bk]
		if not list then list = {}; buckets[bk] = list end
		list[#list + 1] = ox
		list[#list + 1] = oy
		local cx0, cy0 = cell_of(ox), cell_of(oy)
		for dx = -1, 1 do
			for dy = -1, 1 do
				local cx, cy = cx0 + dx, cy0 + dy
				local px, py = cx * GRID + 32, cy * GRID + 32
				local ddx, ddy = px - ox, py - oy
				if ddx * ddx + ddy * ddy <= 72 * 72 then
					cells[grid_key(cx, cy)] = true
				end
			end
		end
	end
	local chunks = run._map_tree_chunks
	if chunks and hpos then
		local hx, hy = hpos.x, hpos.y
		local cx0, cy0 = math.floor(hx / 2048), math.floor(hy / 2048)
		local check_act = Tree and Tree.IsActive or nil
		local r2 = 2600 * 2600
		for dx = -1, 1 do
			for dy = -1, 1 do
				local list = chunks[grid_key(cx0 + dx, cy0 + dy)]
				if list then
					for i = 1, #list, 3 do
						local ox, oy = list[i + 1], list[i + 2]
						local ddx, ddy = ox - hx, oy - hy
						if ddx * ddx + ddy * ddy <= r2 then
							local tr = list[i]
							if (not check_act) or (Entity.IsEntity(tr) and check_act(tr)) then
								stamp_xy(ox, oy)
							end
						end
					end
				end
			end
		end
	end
	if TempTrees and TempTrees.GetAll and ((not TempTrees.Count) or TempTrees.Count() > 0) then
		local hx, hy = hpos and hpos.x or 0, hpos and hpos.y or 0
		for _, tr in ipairs(TempTrees.GetAll()) do
			if tr and Entity.IsEntity(tr) then
				local o = Entity.GetAbsOrigin(tr)
				if o and ((not hpos) or ((o.x - hx) ^ 2 + (o.y - hy) ^ 2 <= 2600 * 2600)) then
					stamp_xy(o.x, o.y)
				end
			end
		end
	end
	tc = {
		cells = cells, buckets = buckets, empty = (next(buckets) == nil),
		hx = hpos and hpos.x or nil, hy = hpos and hpos.y or nil,
		last_f = f,
		until_t = t + 2.5,
	}
	run.tree_cache = tc
	return tc
end

function plates.tree_blocked_pt(x, y, rad)
	local tc = plates.get_tree_cache()
	if not tc or tc.empty then return false end
	local buckets = tc.buckets
	local r = rad or 68
	local r2 = r * r
	local bx, by = math.floor(x / 256), math.floor(y / 256)
	for dx = -1, 1 do
		for dy = -1, 1 do
			local list = buckets[grid_key(bx + dx, by + dy)]
			if list then
				for i = 1, #list, 2 do
					local ddx, ddy = list[i] - x, list[i + 1] - y
					if ddx * ddx + ddy * ddy < r2 then return true end
				end
			end
		end
	end
	return false
end

function plates.grid_ok(x, y, z)
	local gc = run.gnav_fast
	local f = GlobalVars.GetFrameCount()
	if not gc or gc.n > 10000 then
		gc = {map = {}, n = 0, last_f = f, until_t = now() + 0.5}
		run.gnav_fast = gc
	elseif gc.last_f ~= f then
		local t = now()
		if t >= gc.until_t then
			gc = {map = {}, n = 0, last_f = f, until_t = t + 0.5}
			run.gnav_fast = gc
		else
			gc.last_f = f
		end
	end
	local cx, cy = cell_of(x), cell_of(y)
	local k = grid_key(cx, cy)
	local v = gc.map[k]
	if v == nil then
		v = GridNav.IsTraversable(Vector(cx * GRID + 32, cy * GRID + 32, z))
		gc.map[k] = v
		gc.n = gc.n + 1
	end
	return v
end

shared.nav_grid_ok, shared.nav_tree_blocked = plates.grid_ok, plates.tree_blocked_pt

function plates.traversable_xyz(x, y, z, tree_rad)
	if not plates.grid_ok(x, y, z) then return false end
	return not plates.tree_blocked_pt(x, y, tree_rad or 68)
end

function plates.traversable(v, tree_rad)
	if not v then return false end
	return plates.traversable_xyz(v.x, v.y, v.z, tree_rad)
end

local function heap_push(hn, hf, node, f)
	local n = #hn + 1
	hn[n], hf[n] = node, f
	while n > 1 do
		local up = n // 2
		if hf[up] <= f then break end
		hn[n], hf[n] = hn[up], hf[up]
		n = up
	end
	hn[n], hf[n] = node, f
end
local function heap_pop(hn, hf)
	local size = #hn
	if size == 0 then return nil end
	local top = hn[1]
	local ln, lf = hn[size], hf[size]
	hn[size], hf[size] = nil, nil
	size = size - 1
	if size > 0 then
		local n = 1
		while true do
			local l = n * 2
			if l > size then break end
			local r = l + 1
			local m = (r <= size and hf[r] < hf[l]) and r or l
			if lf <= hf[m] then break end
			hn[n], hf[n] = hn[m], hf[m]
			n = m
		end
		hn[n], hf[n] = ln, lf
	end
	return top
end

local STEPS = {{1, 0, 1}, {-1, 0, 1}, {0, 1, 1}, {0, -1, 1}, {1, 1, 1.414}, {1, -1, 1.414}, {-1, 1, 1.414}, {-1, -1, 1.414}}

local function snap_walkable(cx, cy, ref_x, ref_y, max_r, is_free)
	if is_free(cx, cy) then return cx, cy end
	local bx, by, best_sc = nil, nil, math.huge
	for r = 1, max_r do
		for dx = -r, r do
			for dy = -r, r do
				if math.abs(dx) == r or math.abs(dy) == r then
					local nx, ny = cx + dx, cy + dy
					if is_free(nx, ny) then
						local sc = (dx * dx + dy * dy) * 100 + math.abs(nx - ref_x) + math.abs(ny - ref_y)
						if sc < best_sc then bx, by, best_sc = nx, ny, sc end
					end
				end
			end
		end
		if bx then return bx, by end
	end
	return cx, cy
end

function plates.route_scale(t)
	if not run.route_grid or t >= (run.route_until or 0) or run.in_airlock or run.ten_left
		or t < (run.finale_commit_until or 0) then return 0 end
	local left = (run.route_deadline or math.huge) - t
	if left >= 0 and left <= 10 then return 0 end
	return run.backstage_since and 0.48 or 1.65
end

function plates.hot_segment(a, b, goal, scale)
	if scale <= 0 then return false end
	local dx, dy = b.x - a.x, b.y - a.y
	local len = math.max(1, math.sqrt(dx * dx + dy * dy))
	for d = math.min(80, len), math.min(1500, len), 80 do
		local x, y = a.x + dx * d / len, a.y + dy * d / len
		local gap = math.max(math.abs(goal.x - x), math.abs(goal.y - y))
		if run.route_risk(x, y) * scale * math.min(1, gap / 380) > 0.32 then return true end
	end
	return false
end

local function find_path(from, goal, scale, loose_diag, max_budget, max_pad, max_sec)
	local z = from.z
	local t = now()
	local sx, sy, gx, gy = cell_of(from.x), cell_of(from.y), cell_of(goal.x), cell_of(goal.y)
	local pad = max_pad or 38
	local minx, maxx = math.min(sx, gx) - pad, math.max(sx, gx) + pad
	local miny, maxy = math.min(sy, gy) - pad, math.max(sy, gy) + pad
	local walls = run.wall_cells
	local tree_cells = plates.get_tree_cache().cells
	local nav = run.nav_cache
	local nav_n = run.nav_cache_n or 0
	if not nav or nav_n > 14000 or t >= (nav.until_t or 0) then
		nav, nav_n = {until_t = t + 0.5}, 0
		run.nav_cache = nav
	end
	local function raw_free(cx, cy)
		local k = grid_key(cx, cy)
		if tree_cells and tree_cells[k] then return false end
		local v = nav[k]
		if v == nil then
			v = GridNav.IsTraversable(Vector(cx * GRID + 32, cy * GRID + 32, z))
			nav[k] = v
			nav_n = nav_n + 1
		end
		return v
	end
	local function free(cx, cy)
		if cx < minx or cx > maxx or cy < miny or cy > maxy then return false end
		local k = grid_key(cx, cy)
		if walls and wall_cell_blocked(walls, k, t) then return false end
		return raw_free(cx, cy)
	end
	sx, sy = snap_walkable(sx, sy, gx, gy, 2, free)
	local ogx, ogy = gx, gy
	gx, gy = snap_walkable(gx, gy, sx, sy, 4, free)
	if not free(gx, gy) or not free(sx, sy) then
		run.nav_cache_n = nav_n
		return nil, nil, false
	end
	local snapped_goal = (gx ~= ogx or gy ~= ogy)
	local start, target = grid_key(sx, sy), grid_key(gx, gy)
	if start == target then
		run.nav_cache_n = nav_n
		return {snapped_goal and Vector(gx * GRID + 32, gy * GRID + 32, z) or goal}, (goal - from):Length2D(), false
	end
	local function wall_pen(cx, cy)
		local blk = 0
		if not raw_free(cx + 1, cy) then blk = blk + 1 end
		if not raw_free(cx - 1, cy) then blk = blk + 1 end
		if not raw_free(cx, cy + 1) then blk = blk + 1 end
		if not raw_free(cx, cy - 1) then blk = blk + 1 end
		if blk == 0 then return 0 end
		if blk == 1 then return 0.45 end
		return 0.95
	end
	local g, came, closed = {[start] = 0}, {}, {}
	local cx_of, cy_of = {[start] = sx}, {[start] = sy}
	local hn, hf = {}, {}
	heap_push(hn, hf, start, 0)
	local found, timed_out, budget = false, false, max_budget or 1600
	local deadline = os.clock() + (max_sec or 0.0045)
	while budget > 0 do
		if (budget % 32) == 0 and os.clock() >= deadline then
			timed_out = true
			break
		end
		local k = heap_pop(hn, hf)
		if not k then break end
		if k == target then found = true break end
		if not closed[k] then
			closed[k] = true
			budget = budget - 1
			local x, y = cx_of[k], cy_of[k]
			local gk = g[k]
			for i = 1, 8 do
				local s = STEPS[i]
				local nx, ny = x + s[1], y + s[2]
				local nk = grid_key(nx, ny)
				if not closed[nk] then
					local diag_ok = s[3] == 1
						or (loose_diag and (free(x + s[1], y) or free(x, y + s[2])))
						or (free(x + s[1], y) and free(x, y + s[2]))
					if diag_ok and (nk == target or free(nx, ny)) then
						local wpen = (nk == target) and 0 or wall_pen(nx, ny)
						local cost = gk + s[3] + wpen
						if scale > 0 then
							local gap = math.max(math.abs(nx - gx), math.abs(ny - gy))
							cost = cost + s[3] * scale * math.min(1, gap / 6) * run.route_risk(nx * GRID + 32, ny * GRID + 32)
						end
						local prev = g[nk]
						if not prev or cost < prev then
							g[nk], came[nk], cx_of[nk], cy_of[nk] = cost, k, nx, ny
							local hx, hy = math.abs(nx - gx), math.abs(ny - gy)
							heap_push(hn, hf, nk, cost + math.max(hx, hy) + 0.414 * math.min(hx, hy))
						end
					end
				end
			end
		end
	end
	run.nav_cache_n = nav_n
	if not found then return nil, nil, (not timed_out) and (budget > 0) end
	local rev = {}
	local k = target
	while k do
		rev[#rev + 1] = k
		k = came[k]
	end
	local ncells = #rev
	local cells = {}
	for i = 1, ncells do cells[i] = rev[ncells - i + 1] end
	local points = {}
	for i = 2, ncells do
		local a, b, c = cells[i - 1], cells[i], cells[i + 1]
		local turn = not c or (cx_of[b] - cx_of[a] ~= cx_of[c] - cx_of[b]) or (cy_of[b] - cy_of[a] ~= cy_of[c] - cy_of[b])
		if turn then points[#points + 1] = Vector(cx_of[b] * GRID + 32, cy_of[b] * GRID + 32, z) end
	end
	local final_pt = snapped_goal and Vector(gx * GRID + 32, gy * GRID + 32, z) or goal
	if #points == 0 then return {final_pt}, (final_pt - from):Length2D(), false end
	points[#points] = final_pt
	local total, prev = 0, from
	for _, pt in ipairs(points) do
		total, prev = total + (pt - prev):Length2D(), pt
	end
	return points, total, false
end

local function clear_line(a, b)
	local dx, dy, dz = b.x - a.x, b.y - a.y, (b.z or a.z) - a.z
	local steps = math.max(1, math.ceil(math.sqrt(dx * dx + dy * dy) / 24))
	local cells = run.wall_cells
	local t = cells and now() or 0
	for i = 1, steps do
		local k = i / steps
		local x, y, z = a.x + dx * k, a.y + dy * k, a.z + dz * k
		if not plates.traversable_xyz(x, y, z, 64) then return false end
		if cells and wall_cell_blocked(cells, grid_key(cell_of(x), cell_of(y)), t) then return false end
	end
	return true
end

function plates.clear_line_wide(a, b, half_w)
	local dx, dy, dz = b.x - a.x, b.y - a.y, (b.z or a.z) - a.z
	local dist = math.sqrt(dx * dx + dy * dy)
	if dist < 1 then return true end
	local hw = half_w or 26
	local px, py = (-dy / dist) * hw, (dx / dist) * hw
	local steps = math.max(1, math.ceil(dist / 28))
	local cells = run.wall_cells
	local t = cells and now() or 0
	for i = 1, steps do
		local k = i / steps
		local x, y, z = a.x + dx * k, a.y + dy * k, a.z + dz * k
		if not plates.traversable_xyz(x, y, z, 66) then return false end
		if cells and wall_cell_blocked(cells, grid_key(cell_of(x), cell_of(y)), t) then return false end
		if i < steps then
			if not plates.traversable_xyz(x + px, y + py, z, 52) then return false end
			if not plates.traversable_xyz(x - px, y - py, z, 52) then return false end
		end
	end
	return true
end

function plates.nudge_center(pt)
	if not pt then return pt end
	local z = pt.z or 0
	local ox, oy, blocked = 0, 0, 0
	for _, d in ipairs({{42, 0}, {-42, 0}, {0, 42}, {0, -42}}) do
		if plates.traversable_xyz(pt.x + d[1], pt.y + d[2], z, 66) then
			ox, oy = ox + d[1], oy + d[2]
		else
			blocked = blocked + 1
		end
	end
	if blocked == 0 or (ox == 0 and oy == 0) then return pt end
	local len = math.sqrt(ox * ox + oy * oy)
	local nx, ny = pt.x + (ox / len) * 26, pt.y + (oy / len) * 26
	return plates.traversable_xyz(nx, ny, z, 66) and Vector(nx, ny, z) or pt
end

function plates.simplify_path(pos, raw_path)
	if not raw_path or #raw_path == 0 then return nil, 0 end
	local out = {}
	local prev = pos
	local total = 0
	local n = #raw_path
	for i = 1, n do
		local pt = raw_path[i]
		local d = (pt - prev):Length2D()
		local is_corner = false
		if i < n and d >= 55 then
			local nxt = raw_path[i + 1]
			local dx1, dy1 = pt.x - prev.x, pt.y - prev.y
			local dx2, dy2 = nxt.x - pt.x, nxt.y - pt.y
			local l1 = math.sqrt(dx1 * dx1 + dy1 * dy1)
			local l2 = math.sqrt(dx2 * dx2 + dy2 * dy2)
			if l1 > 1 and l2 > 1 and ((dx1 * dx2 + dy1 * dy2) / (l1 * l2)) < 0.92 then
				is_corner = true
			end
		end
		if i == n or d >= 110 or is_corner then
			local kept = (i == n) and pt or plates.nudge_center(pt)
			out[#out + 1] = kept
			total = total + (kept - prev):Length2D()
			prev = kept
		end
	end
	if #out == 0 then return {raw_path[n]}, (raw_path[n] - pos):Length2D() end
	return out, total
end

function plates.path_hits_walls(raw_path, t, from)
	if not raw_path then return false end
	local cells = run.wall_cells
	local has_walls = cells and next(cells) ~= nil
	local trees = TempTrees and TempTrees.Count and TempTrees.Count() > 0 and plates.get_tree_cache().cells
	if not has_walls and not trees then return false end
	local prev = from or raw_path[1]
	for _, pt in ipairs(raw_path) do
		local dx, dy = pt.x - prev.x, pt.y - prev.y
		local steps = math.max(1, math.ceil(math.sqrt(dx * dx + dy * dy) / 24))
		for i = 1, steps do
			local x, y = prev.x + dx * i / steps, prev.y + dy * i / steps
			local k = grid_key(cell_of(x), cell_of(y))
			if (has_walls and wall_cell_blocked(cells, k, t)) or (trees and trees[k]) then return true end
		end
		prev = pt
	end
	return false
end

local function snap_goal_traversable(pos, goal, max_r)
	if GridNav.IsTraversable(goal) then return goal end
	local dx, dy = pos.x - goal.x, pos.y - goal.y
	local dl = math.sqrt(dx * dx + dy * dy)
	local base_a = dl > 1 and math.atan(dy, dx) or 0
	local best, best_d = nil, math.huge
	for _, r in ipairs({80, 160, 250, 360, max_r or 480}) do
		for k = 0, 7 do
			local ang = base_a + (k == 0 and 0 or ((k % 2 == 1 and 1 or -1) * math.ceil(k / 2) * 0.78539816))
			local cand = Vector(goal.x + math.cos(ang) * r, goal.y + math.sin(ang) * r, goal.z or pos.z)
			if GridNav.IsTraversable(cand) then
				local dc = (cand - goal):Length2D()
				if dc < best_d then
					best, best_d = cand, dc
				end
			end
		end
		if best then return best end
	end
	return goal
end

function plates.unlearn_walls_along(from, pts)
	local cells = run.wall_cells
	if not cells or not pts then return false end
	local hits, t = run.wall_hits_of == cells and run.wall_hits or nil, now()
	local cleared = false
	local ax, ay = from.x, from.y
	for i = 1, #pts do
		local dx, dy = pts[i].x - ax, pts[i].y - ay
		local n = math.max(1, math.ceil(math.sqrt(dx * dx + dy * dy) / (GRID * 0.5)))
		for s = 0, n do
			local cx, cy = cell_of(ax + dx * s / n), cell_of(ay + dy * s / n)
			for ox = -1, 1 do
				for oy = -1, 1 do
					local k = grid_key(cx + ox, cy + oy)
					local h = hits and hits[k]
					if cells[k] and not (h and (h[1] >= 2 or t - h[2] < 10)) then
						cells[k] = nil
						cleared = true
					end
				end
			end
		end
		ax, ay = pts[i].x, pts[i].y
	end
	if cleared then run.wall_version = (run.wall_version or 0) + 1 end
	return cleared
end

local function ensure_path(pos, goal, force, slot)
	slot = slot or "path"
	local t = now()
	local c = run[slot]
	local d_goal = (goal - pos):Length2D()
	local goal_tol = math.min(180, math.max(55, d_goal * 0.14))
	local scale = plates.route_scale(t)
	if not force and c and t < c.until_t and (c.goal - goal):Length2D() < goal_tol and c.walls == (run.wall_version or 0)
		and c.scale == scale and not (c.points and not c.dead and (c.points[#c.points] - pos):Length2D() < 40 and d_goal > 140) then
		return c
	end
	local old = not force and c and c.points and #c.points > 0 and not c.dead and c.walls == (run.wall_version or 0)
		and (c.goal - goal):Length2D() < goal_tol and (c.points[#c.points] - pos):Length2D() >= 40 and (scale > 0 or (c.scale or 0) <= 0) and c or nil
	local points, plen, used_native
	local native_path = GridNav.BuildPath(pos, goal, false)
	if not (native_path and #native_path > 0 and ((native_path[#native_path] - goal):Length2D() < 520 or (native_path[#native_path] - goal):Length2D() < d_goal - 200)) then
		local snapped = snap_goal_traversable(pos, goal, 480)
		if snapped ~= goal then
			local np2 = GridNav.BuildPath(pos, snapped, false)
			if np2 and #np2 > 0 then native_path = np2 end
		end
	end
	local native_last = native_path and #native_path > 0 and native_path[#native_path] or nil
	local native_progress = native_last and ((native_last - goal):Length2D() < d_goal - 180 and (native_last - pos):Length2D() > 150) or false
	local native_ok = native_last and ((native_last - goal):Length2D() < 540 or native_progress)
		and (d_goal <= 140 or (native_last - pos):Length2D() >= 40)
		and not plates.path_hits_walls(native_path, t, pos)
	local hot = false
	if native_ok then
		points, plen = plates.simplify_path(pos, native_path)
		if plates.path_hits_walls(points, t, pos) then
			points, plen = nil, nil
		elseif scale > 0 then
			local prev = pos
			for i = 1, math.min(#points, 12) do
				if plates.hot_segment(prev, points[i], goal, scale) then hot = true break end
				prev = points[i]
			end
		end
	end
	used_native = points ~= nil
	if not points or hot then
		local pts, len = find_path(pos, goal, scale, false, 1600, 36, 0.004)
		if not pts and not points then
			pts, len = find_path(pos, goal, scale, true, 1000, 30, 0.0025)
		end
		if pts then points, plen, used_native = pts, len, false end
	end
	if not points and native_last and t >= (run.wall_reset_at or 0)
		and ((native_last - goal):Length2D() < 540 or native_progress) and (d_goal <= 140 or (native_last - pos):Length2D() >= 40)
		and plates.unlearn_walls_along(pos, native_path) then
		run.wall_reset_at = t + 6
		log("nav: unlearned walls along engine route")
		points, plen = plates.simplify_path(pos, native_path)
		if plates.path_hits_walls(points, t, pos) then points, plen = nil, nil end
		used_native = points ~= nil
	end
	if old and points and plen and old.walls == (run.wall_version or 0) then
		local oi = math.max(1, math.min(#old.points, old.idx or 1))
		local rest = table.move(old.points, oi, #old.points, 1, {})
		local orem = (rest[1] - pos):Length2D()
		for i = 2, #rest do orem = orem + (rest[i] - rest[i - 1]):Length2D() end
		local keep = plen >= orem * 0.8 and not plates.path_hits_walls(rest, t, pos)
			and ((rest[1] - pos):Length2D() < 60 or plates.clear_line_wide(pos, rest[1], 20))
		local prev = pos
		for i = 1, math.min(#rest, 12) do
			if not keep then break end
			if plates.hot_segment(prev, rest[i], goal, scale) then keep = false end
			prev = rest[i]
		end
		if keep then
			old.until_t, old.scale = t + (scale > 0 and 0.85 or 2.2), scale
			return old
		end
	end
	local ttl = points and (scale > 0 and 0.85 or 2.2) or 1.2
	c = {goal = goal, until_t = t + ttl, built_at = t, points = points, idx = 1, len = plen,
		walls = run.wall_version or 0, native = used_native, scale = scale,
		dead = points ~= nil and (points[#points] - pos):Length2D() < 40 and d_goal > 140}
	run[slot] = c
	return c
end

path_length = function(pos, goal)
	local main = run.path
	local own = main and main.goal and (main.goal - goal):Length2D() < 55
	local c = ensure_path(pos, goal, false, not own and "len_path" or nil)
	if not own then
		local lp, li = c and c.points, c and c.idx or 1
		while lp and li < #lp and (lp[li + 1] - pos):Length2D() <= (lp[li + 1] - lp[li]):Length2D() do li = li + 1 end
		if c then c.idx = li end
	end
	local points = c and c.points
	if not points or #points == 0 then return (goal - pos):Length2D() end
	local idx = math.max(1, math.min(#points, c.idx or 1))
	local sum = (points[idx] - pos):Length2D()
	for i = idx + 1, #points do
		sum = sum + (points[i] - points[i - 1]):Length2D()
	end
	return sum + (points[#points] - goal):Length2D()
end

function plates.path_ok(from, to)
	if not from or not to then return false, math.huge, false end
	local d = (to - from):Length2D()
	local t = now()
	if d <= 180 and not plates.path_hits_walls({to}, t, from) then return true, d, false end
	local cache = run.path_ok_cache
	if not cache or (cache._n or 0) > 220 or cache.walls ~= run.wall_version then
		cache = {_n = 0, walls = run.wall_version}
		run.path_ok_cache = cache
	end
	local key = string.format("%d:%d:%d:%d",
		math.floor(from.x / 128), math.floor(from.y / 128),
		math.floor(to.x / 128), math.floor(to.y / 128))
	local hit = cache[key]
	if hit and t < hit.until_t then
		return hit.ok, hit.len, hit.ex
	end
	local ok, len, ex = false, math.huge, false
	local bp = GridNav.BuildPath(from, to, false)
	if bp and #bp > 0 and (bp[#bp] - to):Length2D() <= 220 and not plates.path_hits_walls(bp, t, from)
		and (bp[#bp] - from):Length2D() >= 40 then
		local sum, prev = 0, from
		for i = 1, #bp do
			sum = sum + (bp[i] - prev):Length2D()
			prev = bp[i]
		end
		ok, len, ex = true, sum, false
	else
		local pts, plen, ex2 = find_path(from, to, 0, true, 650, 18, 0.0025)
		ok = pts ~= nil and (pts[#pts] - to):Length2D() <= 220 and (pts[#pts] - from):Length2D() >= 40
		len = ok and (plen or d) or math.huge
		ex = ex2 == true
	end
	cache[key] = {ok = ok, len = len, ex = ex, until_t = t + (ok and 3.5 or 2.8)}
	cache._n = (cache._n or 0) + 1
	return ok, len, ex
end

function plates.near_path_ok(from, to, rad)
	local ok, plen, ex = plates.path_ok(from, to)
	if ok or ex then return ok, plen end
	local r = rad or 150
	for k = 0, 3 do
		local ang = k * 1.5707963
		local cand = Vector(to.x + math.cos(ang) * r, to.y + math.sin(ang) * r, to.z or 0)
		if GridNav.IsTraversable(cand) then
			local ok2, plen2, ex2 = plates.path_ok(from, cand)
			if ok2 then return true, plen2 end
			if ex2 then return false, math.huge end
		end
	end
	return false, math.huge
end

function plates.watch_approach(hero, npc, label)
	if not hero or not npc then return false end
	local t = now()
	local idx = Entity.GetIndex(npc)
	local hpos = Entity.GetAbsOrigin(hero)
	local npos = Entity.GetAbsOrigin(npc)
	local d = (npos - hpos):Length2D()
	local aw = run.approach_watch
	if not aw or aw.idx ~= idx then
		run.approach_watch = {idx = idx, best_d = d, best_t = t, started = t}
		return true
	end
	if d < aw.best_d - 75 or d <= 215 then
		aw.best_d = math.min(aw.best_d, d)
		aw.best_t = t
		return true
	end
	if hero_restricted(hero) or run.dialog ~= nil or (t < (run.talk_direct_until or 0) and run.talk_direct_npc == idx and NPC.IsRunning(hero)) then
		aw.best_t = t
		return true
	end
	if run.in_airlock and d > 215 and t - aw.best_t >= 3.2 then
		local vis_close = d <= 900 and plates.point_visible(npos) ~= false
		if d > 420 then
			local ux, uy = (npos.x - hpos.x) / math.max(d, 1), (npos.y - hpos.y) / math.max(d, 1)
			local px, py = -uy, ux
			for _, sd in ipairs({85, 145}) do
				learn_wall_cell(hpos.x + ux * sd, hpos.y + uy * sd, 40)
				learn_wall_cell(hpos.x + ux * sd + px * 58, hpos.y + uy * sd + py * 58, 35)
				learn_wall_cell(hpos.x + ux * sd - px * 58, hpos.y + uy * sd - py * 58, 35)
			end
		end
		local ban_dur = vis_close and 8 or 45
		plates.ban_npc(npc, ban_dur, string.format("fence_stall(%s d=%.0f)", tostring(label or "npc"), d))
		run.approach_watch = nil
		run.talk_watch = nil
		run.talk_direct_until = nil
		run.path, run.progress, run.last_move = nil, nil, nil
		return false
	end
	return true
end

function plates.barrier_wait_spot(hero, entry_ref)
	if not hero then return nil end
	local t = now()
	local pos = Entity.GetAbsOrigin(hero)
	local cache = run.barrier_cache
	if cache and t < cache.until_t and (cache.from - pos):Length2D() < 260 then
		return cache.pos
	end
	local z = pos.z
	local entry = entry_ref or run.airlock_entry or run.safe
	local fwd_tgt, fwd_d = nil, math.huge
	for _, n in ipairs(fight.world()) do
		if n ~= hero and Entity.IsAlive(n) and not Entity.IsDormant(n) and not plates.is_old_npc(n) and not plates.is_bad_npc(n) then
			local nm = NPC.GetUnitName(n) or ""
			local idx = Entity.GetIndex(n)
			local is_fwd = ((nm == SHOPKEEPER)
				and not ((run.objectives and run.objectives.GoShopping == true) or run.talked[idx] or (run.visits and (run.visits[idx] or 0) > 0) or (run.shop_finishes and (run.shop_finishes[idx] or 0) > 0)))
				or ((nm:find(NPC_PREFIX, 1, true) == 1) and not (run.talked[idx] or (run.visits and (run.visits[idx] or 0) > 0)))
				or ((nm == "npc_dota_dark_carnival_elite_chest")
					and not ((run.objectives and run.objectives.OpenEliteChest == true) or (run.opened_chests and run.opened_chests[idx])))
				or (nm:find("door_prize", 1, true) ~= nil)
				or (nm:find("airlock", 1, true) ~= nil and not plates.is_old_point(Entity.GetAbsOrigin(n), 360) and not plates.is_entry_airlock(n, Entity.GetAbsOrigin(n)))
			if is_fwd then
				local o = Entity.GetAbsOrigin(n)
				if math.abs(o.z - z) <= 260 then
					local d = (o - pos):Length2D()
					if d > 180 and d <= 4800 and d < fwd_d then
						if not entry or (o - entry):Length2D() > (pos - entry):Length2D() - 80 then
							fwd_tgt, fwd_d = o, d
						end
					end
				end
			end
		end
	end
	if not fwd_tgt and run.hints then
		for _, h in pairs(run.hints) do
			local ho = h.pos
			if ho and (math.abs(ho.x) > 1 or math.abs(ho.y) > 1) and math.abs((ho.z or z) - z) <= 260 then
				local d = (ho - pos):Length2D()
				if d > 220 and d <= 4800 and d < fwd_d then
					if not entry or (ho - entry):Length2D() > (pos - entry):Length2D() then
						fwd_tgt, fwd_d = ho, d
					end
				end
			end
		end
	end

	local sx, sy = cell_of(pos.x), cell_of(pos.y)
	local q = {{sx, sy, 0}}
	local vis_map = {[grid_key(sx, sy)] = true}
	local cells = run.wall_cells
	local head = 1
	local dirs = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}}
	local best_pt, best_sc = nil, -math.huge
	local function open_neighbors(cx, cy)
		local cnt = 0
		for ni = 1, 4 do
			local nv = Vector((cx + dirs[ni][1] + 0.5) * GRID, (cy + dirs[ni][2] + 0.5) * GRID, z)
			if GridNav.IsTraversable(nv) then cnt = cnt + 1 end
		end
		return cnt
	end
	local shrine_pos = nil
	local sn = nearest_npc(hero, function(nm) return nm == "npc_dota_dark_carnival_shrine" end, 1100)
	if sn then shrine_pos = Entity.GetAbsOrigin(sn) end

	while head <= #q and head <= 320 do
		local cur = q[head]
		head = head + 1
		local cx, cy, dist = cur[1], cur[2], cur[3]
		if dist >= 1 and dist <= 22 then
			local wx, wy = (cx + 0.5) * GRID, (cy + 0.5) * GRID
			local wv = Vector(wx, wy, z)
			local is_back_arena = run.safe and entry and (wv - run.safe):Length2D() + 60 < (entry - run.safe):Length2D()
			if not is_back_arena and not plates.is_old_point(wv, 220) then
				local nbrs = open_neighbors(cx, cy)
				local sc
				if fwd_tgt then
					local df = (wv - fwd_tgt):Length2D()
					sc = -df + nbrs * 14
					if entry then sc = sc + math.min(260, (wv - entry):Length2D() * 0.25) end
				else
					local de = entry and (wv - entry):Length2D() or 0
					sc = de * 1.15 + nbrs * 18 + wx * 0.0001 + wy * 0.00001
					if shrine_pos then sc = sc + math.min(320, (wv - shrine_pos):Length2D() * 0.42) end
					if nbrs == 3 then sc = sc + 55 end
				end
				if sc > best_sc then
					best_sc, best_pt = sc, wv
				end
			end
		end
		if dist < 22 then
			for _, dv in ipairs(dirs) do
				local nx, ny = cx + dv[1], cy + dv[2]
				local nk = grid_key(nx, ny)
				if not vis_map[nk] and not wall_cell_blocked(cells, nk, t) then
					local nv = Vector((nx + 0.5) * GRID, (ny + 0.5) * GRID, z)
					if GridNav.IsTraversable(nv) and (fwd_tgt or plates.point_visible(nv) ~= false or dist <= 7) then
						vis_map[nk] = true
						q[#q + 1] = {nx, ny, dist + 1}
					end
				end
			end
		end
	end
	if best_pt and (not entry or (best_pt - entry):Length2D() >= 110) then
		run.barrier_cache = {pos = best_pt, from = pos, until_t = t + 0.30}
		return best_pt
	end
	run.barrier_cache = {pos = nil, from = pos, until_t = t + 0.30}
	return nil
end

function plates.find_roshan(hero)
	if not hero then return nil, nil, math.huge end
	local t = now()
	local pos = Entity.GetAbsOrigin(hero)
	local rc = run.roshan_cache
	if rc and t < rc.until_t then
		local rn = rc.npc
		if rn and Entities.Contains(rn) and Entity.IsAlive(rn) and not Entity.IsDormant(rn) then
			local rp = Entity.GetAbsOrigin(rn)
			if rp then return rn, rp, (rp - pos):Length2D() end
		end
		return nil, nil, math.huge
	end
	local found = nil
	for _, n in ipairs(fight.world()) do
		if n ~= hero and Entity.IsAlive(n) and not Entity.IsDormant(n) and not NPC.IsHero(n) then
			local nm = (NPC.GetUnitName(n) or ""):lower()
			if nm == "npc_dota_cosmic_roshan" or (nm:find("roshan", 1, true) and not Entity.IsSameTeam(hero, n)) then
				found = n
				break
			end
		end
	end
	run.roshan_cache = {npc = found, until_t = t + 0.25}
	if found then
		local rp = Entity.GetAbsOrigin(found)
		if rp then return found, rp, (rp - pos):Length2D() end
	end
	return nil, nil, math.huge
end

function plates.roshan_escape_pt(pos, goal, rpos)
	if not (pos and rpos) then return nil end
	local rdist = (rpos - pos):Length2D()
	if rdist >= 760 then
		run.roshan_steer = nil
		return nil
	end
	local z = pos.z
	local t = now()
	local function open_xy(x, y)
		return GridNav.IsTraversable(Vector(x, y, z)) and not shared.blocked_at(x, y) and not plates.tree_blocked_pt(x, y, 64)
	end
	local ux, uy, glen = 0, 0, 0
	if goal then
		local gdx, gdy = goal.x - pos.x, goal.y - pos.y
		glen = math.sqrt(gdx * gdx + gdy * gdy)
		if glen > 1 then ux, uy = gdx / glen, gdy / glen end
	end
	local need_steer = rdist < 560
	if goal and glen > 1 then
		local rx, ry = rpos.x - pos.x, rpos.y - pos.y
		local proj = rx * ux + ry * uy
		local perp = math.abs(rx * (-uy) + ry * ux)
		local cp = math.max(0, math.min(glen, proj))
		local seg_d = math.sqrt((rx - ux * cp) ^ 2 + (ry - uy * cp) ^ 2)
		if (glen < rdist and seg_d >= 460) or (rdist > 1 and -proj / rdist > 0.35) then
			local clear = true
			local chk = math.min(320, glen)
			for i = 1, math.ceil(chk / 48) do
				local d = math.min(i * 48, chk)
				if not open_xy(pos.x + ux * d, pos.y + uy * d) then
					clear = false
					break
				end
			end
			if clear then
				run.roshan_steer = nil
				return nil
			end
		end
		if not need_steer and proj > 0 and proj < math.min(glen, 780) and perp < 490 then need_steer = true end
	end
	if not need_steer then
		run.roshan_steer = nil
		return nil
	end
	local st = run.roshan_steer
	if st and (st.stage ~= run.stage_start_at or t < (st.last_t or 0)) then st = nil end
	if st and st.pt and t < st.until_t then
		local sdx, sdy = st.pt.x - pos.x, st.pt.y - pos.y
		local sdist = math.sqrt(sdx * sdx + sdy * sdy)
		if sdist > 120 then
			local sux, suy = sdx / sdist, sdy / sdist
			local ok_st, min_st = true, math.huge
			for i = 1, math.ceil(sdist / 48) do
				local d = math.min(sdist, i * 48)
				local tx, ty = pos.x + sux * d, pos.y + suy * d
				if not open_xy(tx, ty) then
					ok_st = false
					break
				end
				local rd = math.sqrt((tx - rpos.x) ^ 2 + (ty - rpos.y) ^ 2)
				if rd < min_st then min_st = rd end
			end
			if ok_st and min_st >= 460 and (not goal or (st.pt - goal):Length2D() < glen + 70) then return st.pt end
		end
	end
	local prev_dx, prev_dy = nil, nil
	if st and st.dx and t - (st.last_t or 0) < 1.6 then prev_dx, prev_dy = st.dx, st.dy end
	local base_a = goal and math.atan(goal.y - pos.y, goal.x - pos.x) or math.atan(pos.y - rpos.y, pos.x - rpos.x)
	local best_pt, best_sc, best_ca, best_sa = nil, -math.huge, nil, nil
	for k = 0, 15 do
		local a = base_a + k * (math.pi / 8)
		local ca, sa = math.cos(a), math.sin(a)
		local reach = 0
		local min_r = math.huge
		for dist_r = 48, 480, 48 do
			local tx, ty = pos.x + ca * dist_r, pos.y + sa * dist_r
			if not open_xy(tx, ty) then break end
			local rd = math.sqrt((tx - rpos.x) ^ 2 + (ty - rpos.y) ^ 2)
			if rd < min_r then min_r = rd end
			reach = dist_r
		end
		if reach >= 160 then
			local fx, fy = pos.x + ca * reach, pos.y + sa * reach
			local end_r = math.sqrt((fx - rpos.x) ^ 2 + (fy - rpos.y) ^ 2)
			local g_gain = goal and (glen - math.sqrt((goal.x - fx) ^ 2 + (goal.y - fy) ^ 2)) or 0
			local sc = math.min(end_r, 850) * 2.4 + math.min(min_r, 620) * 1.6 + g_gain * 1.15 + reach * 0.35
			if goal and glen > 1 then
				sc = math.min(end_r, 640) * 1.5 + math.min(min_r, 540) * 1.8 + g_gain * 3.1 + reach * 0.25
				if g_gain < -70 then sc = sc - 480 end
			end
			if min_r < 460 then sc = sc - 1800 - (460 - min_r) * 6 end
			if prev_dx then
				local dot_p = ca * prev_dx + sa * prev_dy
				sc = sc + (dot_p >= 0 and dot_p * 420 or (dot_p * 250 - 850))
			end
			if sc > best_sc then
				best_sc, best_ca, best_sa = sc, ca, sa
				best_pt = Vector(fx, fy, z)
			end
		end
	end
	if not best_pt then
		run.roshan_steer = nil
		return nil
	end
	local final_pt = plates.nudge_center(best_pt) or best_pt
	if (final_pt - rpos):Length2D() < 460 or (final_pt - best_pt):Length2D() > 75 then final_pt = best_pt end
	run.roshan_steer = {stage = run.stage_start_at, pt = final_pt, dx = best_ca, dy = best_sa, until_t = t + 0.55, last_t = t}
	return final_pt
end

function plates.backstage_interior_done()
	if not run.in_airlock then return false end
	if run.shop_closed and run.airlock_at and run.shop_closed >= run.airlock_at - 1 then return true end
	if run.shop_finishes and next(run.shop_finishes) ~= nil then return true end
	if run.talked and next(run.talked) ~= nil then return true end
	local obj = run.objectives
	if obj and run.airlock_at and (now() - run.airlock_at) > 1.5
		and (obj.GoShopping == true or obj.TalkToEventNPC == true or obj.OpenEliteChest == true) then
		return true
	end
	return false
end

function plates.step_to_barrier(hero, entry_ref)
	if not hero then return false end
	local t = now()
	local pos = Entity.GetAbsOrigin(hero)
	if run.task == "plate" or run.task == "plate_go" then return false end
	if plates.backstage_interior_done() then
		run.barrier_locked, run.barrier_tgt, run.barrier_walk_since = nil, nil, nil
		return false
	end
	local peers = plates.ally_info(hero)
	local my_de = entry_ref and (pos - entry_ref):Length2D() or 0
	for _, pe in ipairs(peers) do
		if pe.pos and entry_ref and (pe.pos - entry_ref):Length2D() > my_de + 220 and (pe.pos - pos):Length2D() > 180 then
			run.barrier_locked, run.barrier_cache, run.wall_cells = nil, nil, nil
			return false
		end
	end
	local bspot = plates.barrier_wait_spot(hero, entry_ref)
	if not bspot then
		run.barrier_locked = nil
		return false
	end
	local bl = run.barrier_locked
	if bl and bl.spot then
		local new_de = entry_ref and (bspot - entry_ref):Length2D() or (bspot - pos):Length2D()
		local old_de = entry_ref and (bl.spot - entry_ref):Length2D() or 0
		if (entry_ref and new_de > old_de + 160) or ((not entry_ref) and (bspot - bl.spot):Length2D() > 210) then
			run.barrier_locked, run.wall_cells = nil, nil
			bl = nil
		end
	end
	if bl and t >= bl.until_t then
		run.barrier_locked, run.barrier_walk_since, run.progress = nil, nil, nil
		bl = nil
	end
	if bl and t < bl.until_t and (bl.pos - pos):Length2D() < 130 then
		set_task("barrier")
		return true
	end
	local function hold_at_barrier()
		if NPC.IsRunning(hero) and t >= (run.curtain_hold_t or 0) then
			run.curtain_hold_t = t + 0.60
			run.last_move, run.path = nil, nil
			order(ORDER.DOTA_UNIT_ORDER_HOLD_POSITION)
		end
		set_task("barrier")
		return true
	end
	local bd = (bspot - pos):Length2D()
	if bd <= 112 then
		run.explore_pt = nil
		run.barrier_locked = {pos = Vector(pos.x, pos.y, pos.z), spot = bspot, until_t = t + 2.0}
		return hold_at_barrier()
	end
	if run.barrier_tgt and entry_ref and GridNav.IsTraversable(run.barrier_tgt)
		and (run.barrier_tgt - pos):Length2D() <= 1250 then
		local td = (run.barrier_tgt - entry_ref):Length2D()
		local nd = (bspot - entry_ref):Length2D()
		if nd <= td + 220 then
			bspot = run.barrier_tgt
			bd = (bspot - pos):Length2D()
		end
	end
	run.barrier_tgt = bspot
	if bd <= 1250 then
		if run.task ~= "barrier" or not run.barrier_walk_since then
			run.barrier_walk_since = t
			run.progress = nil
		end
		local moved_from_entry = (not entry_ref) or (my_de >= 140)
		if t - run.barrier_walk_since >= 1.5 and stalled(pos, bspot, 1.5) then
			if moved_from_entry then
				run.barrier_locked = {pos = Vector(pos.x, pos.y, pos.z), spot = bspot, until_t = t + 2.0}
				run.barrier_walk_since, run.progress = nil, nil
				run.explore_pt = nil
				return hold_at_barrier()
			end
			return false
		end
		set_task("barrier")
		if bd <= 165 then move_to(bspot, false) else walk_to(bspot, false) end
		return true
	end
	return false
end

function plates.explore_corridor(hero)
	if not hero or (not run.in_airlock and not run.in_vestibule) then return false end
	local t = now()
	local pos = Entity.GetAbsOrigin(hero)
	local peers, ready = plates.ally_info(hero)
	if run.in_airlock and (ready[1] or run.plate_settled or (run.airlock and Entities.Contains(run.airlock))) then
		run.explore_pt = nil
		set_task("wait", "backstage")
		return true
	end
	if plates.step_to_barrier(hero, run.airlock_entry) then return true end
	local post_shop = plates.backstage_interior_done()
	if (run.explore_steps or 0) >= ((post_shop or wants("StandOnPressurePlate")) and 6 or 2) then
		local any_near_ally = false
		for _, pe in ipairs(peers) do
			if (pe.pos - pos):Length2D() <= 1600 then any_near_ally = true break end
		end
		if any_near_ally or (run.airlock_at and t - run.airlock_at >= 14) then
			run.explore_pt = nil
			set_task("wait", "backstage")
			return true
		end
	end
	local entry = run.airlock_entry
	local ep = run.explore_pt
	if ep and (ep.pos - pos):Length2D() <= 140 then
		run.explore_pt = nil
		if run.explore_next and run.explore_next > t + 0.35 then run.explore_next = t + 0.35 end
		ep = nil
	end
	if ep and t < ep.until_t and (ep.pos - pos):Length2D() > 140 then
		if ep.last_d and (ep.pos - pos):Length2D() > ep.last_d - 40 and t - ep.last_t > 2.4 then
			local dd = (ep.pos - pos):Length2D()
			local ux, uy = (ep.pos.x - pos.x) / math.max(dd, 1), (ep.pos.y - pos.y) / math.max(dd, 1)
			learn_wall_cell(pos.x + ux * 85, pos.y + uy * 85, 35)
			run.explore_pt = nil
		else
			local cur_d = (ep.pos - pos):Length2D()
			if not ep.last_d or cur_d < ep.last_d - 40 then ep.last_d, ep.last_t = cur_d, t end
			set_task("explore")
			walk_to(ep.pos, false)
			return true
		end
	end
	if run.explore_next and t < run.explore_next then
		set_task("wait", "backstage")
		return true
	end
	run.explore_next = t + 4.0
	run.explore_steps = (run.explore_steps or 0) + 1
	local sx, sy = cell_of(pos.x), cell_of(pos.y)
	local q = {{sx, sy, 0}}
	local vis_map = {[grid_key(sx, sy)] = true}
	local best_pt, best_sc = nil, -math.huge
	local cells = run.wall_cells
	local z = pos.z
	local head = 1
	local dirs = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}}
	while head <= #q and head <= 220 do
		local cur = q[head]
		head = head + 1
		local cx, cy, dist = cur[1], cur[2], cur[3]
		if dist >= 5 and dist <= 18 then
			local wx, wy = (cx + 0.5) * GRID, (cy + 0.5) * GRID
			local wv = Vector(wx, wy, z)
			local skip = plates.is_old_point(wv, 320)
				or (run.explore_prev and (wv - run.explore_prev):Length2D() < 340)
			if not skip and run.bad_airlock_npcs then
				for _, r in pairs(run.bad_airlock_npcs) do
					if t < r.until_t and r.pos and (wx - r.pos.x) ^ 2 + (wy - r.pos.y) ^ 2 < 420 * 420 then
						skip = true; break
					end
				end
			end
				if not skip then
				local sc = dist * 42
				if entry then sc = sc + (wv - entry):Length2D() * 0.9 end
				if run.safe then sc = sc + math.min(420, (wv - run.safe):Length2D() * 0.10) end
				local pv = plates.point_visible(wv)
				if pv == true then sc = sc + 350 elseif pv == false then sc = sc - 180 end
				if sc > best_sc then best_sc, best_pt = sc, wv end
			end
		end
		if dist < 18 then
			for _, dv in ipairs(dirs) do
				local nx, ny = cx + dv[1], cy + dv[2]
				local nk = grid_key(nx, ny)
				if not vis_map[nk] and not wall_cell_blocked(cells, nk, t) then
					local nv = Vector((nx + 0.5) * GRID, (ny + 0.5) * GRID, z)
					if GridNav.IsTraversable(nv) then
						vis_map[nk] = true
						q[#q + 1] = {nx, ny, dist + 1}
					end
				end
			end
		end
	end
	if best_pt and (best_pt - pos):Length2D() > 260 then
		local min_gain = (post_shop and wants("StandOnPressurePlate")) and -120 or 140
		if entry and (best_pt - entry):Length2D() < (pos - entry):Length2D() + min_gain and (pos - entry):Length2D() > 850 then
			return false
		end
		run.explore_prev = Vector(pos.x, pos.y, pos.z)
		run.explore_pt = {pos = best_pt, until_t = t + 5.5, last_d = (best_pt - pos):Length2D(), last_t = t}
		set_task("explore")
		walk_to(best_pt, false)
		log("airlock: exploring open corridor", string.format("%.0f,%.0f", best_pt.x, best_pt.y))
		return true
	end
	return false
end

local function creep_toward(pos, goal, max_dist)
	local dx, dy = goal.x - pos.x, goal.y - pos.y
	local len = math.max(1, math.sqrt(dx * dx + dy * dy))
	local ux, uy = dx / len, dy / len
	local walls = run.wall_cells
	local t = now()
	local best = nil
	local limit = math.min(len, max_dist or 1500)
	for d = 0, limit, 30 do
		local cx, cy = pos.x + ux * d, pos.y + uy * d
		if not plates.traversable_xyz(cx, cy, pos.z, 64) then break end
		if walls and wall_cell_blocked(walls, grid_key(cell_of(cx), cell_of(cy)), t) then break end
		best = Vector(cx, cy, pos.z)
	end
	return best
end

local pick_skirt_detour

local function waypoint(pos, goal)
	local t = now()
	local wd_act = run.walk_detour
	if wd_act and t < wd_act.until_t and (wd_act.goal - goal):Length2D() < 340
		and (wd_act.pt - pos):Length2D() > 85 and plates.clear_line_wide(pos, wd_act.pt, 22) then
		return wd_act.pt
	end
	local stick = run.nav_stick
	local scale = plates.route_scale(t)
	if stick and t < stick.until_t and (stick.goal - goal):Length2D() < 120
		and (stick.pos - pos):Length2D() > 60 and stick.walls == run.wall_version and stick.scale == scale
		and (plates.clear_line_wide(pos, stick.pos, 20) or clear_line(pos, stick.pos)) then
		return stick.pos
	end
	run.nav_stick = nil
	if (pos - goal):Length2D() <= 900 and plates.clear_line_wide(pos, goal, 26)
		and not plates.hot_segment(pos, goal, goal, scale) then
		if run.backstage_since and t >= (run.exit_push_ban or 0) then
			local dx, dy = goal.x - pos.x, goal.y - pos.y
			local dl = math.sqrt(dx * dx + dy * dy)
			if dl > 1 then return Vector(goal.x + dx / dl * 150, goal.y + dy / dl * 150, goal.z) end
		end
		return goal
	end
	local c = ensure_path(pos, goal, false)
	local points = c.points
	if not points or #points == 0 then
		local creep = creep_toward(pos, goal, 1500)
		local creep_d = creep and (creep - pos):Length2D() or 0
		if (not run.in_airlock) and (goal - pos):Length2D() > 320
			and ((not creep) or ((creep - goal):Length2D() > 320 and creep_d < 280)) then
			local sk = pick_skirt_detour(pos, goal, run.detour_side or 1)
			if sk and (sk - pos):Length2D() > 70 then
				sk = plates.nudge_center(sk)
				run.nav_stick = {goal = goal, pos = sk, until_t = t + 1.2, walls = run.wall_version, scale = scale}
				return sk
			end
		end
		if creep and creep_d > 70 then return plates.nudge_center(creep) end
		return pos
	end
	local function choose(path)
		local pts = path.points
		local idx = math.max(1, math.min(#pts, path.idx or 1))
		while idx < #pts do
			local dp = (pts[idx] - pos):Length2D()
			if dp < 55 or (dp < 115 and plates.clear_line_wide(pos, pts[idx + 1], 24)
				and not plates.hot_segment(pos, pts[idx + 1], goal, scale)) then
				idx = idx + 1
			else
				break
			end
		end
		local pick
		for pass = 1, 2 do
			for i = idx, math.min(#pts, idx + 8) do
				if i > idx and plates.hot_segment(pos, pts[i], goal, scale) then break end
				if (pass == 1 and plates.clear_line_wide(pos, pts[i], 26)) or (pass == 2 and clear_line(pos, pts[i])) then
					pick = i
				elseif pick then
					break
				end
			end
			if pick then break end
		end
		return pick, idx
	end
	local pick, idx = choose(c)
	if not pick and t - c.built_at >= 0.45 then
		c = ensure_path(pos, goal, true)
		points = c.points
		if not points or #points == 0 then return creep_toward(pos, goal, 1500) or pos end
		pick, idx = choose(c)
	end
	c.idx = pick or idx
	local chosen = points[c.idx]
	if c.idx < #points then
		local centered = plates.nudge_center(chosen)
		if clear_line(pos, centered) then chosen = centered end
	end
	if not pick and plates.path_hits_walls({chosen}, t, pos)
		and not wall_cell_blocked(run.wall_cells, grid_key(cell_of(pos.x), cell_of(pos.y)), t)
		and plates.path_hits_walls({chosen}, t, Vector(cell_of(pos.x) * GRID + 32, cell_of(pos.y) * GRID + 32, pos.z)) then return pos end
	run.nav_stick = {goal = goal, pos = chosen, until_t = t + (scale > 0 and 0.65 or 1.8),
		walls = run.wall_version, scale = scale}
	return chosen
end

pick_skirt_detour = function(pos, goal, prefer_side)
	local base_a = math.atan(goal.y - pos.y, goal.x - pos.x)
	local side = prefer_side or 1
	local offsets = {0.65, 1.05, 1.48, 1.92, 2.35}
	local best_pt, best_sc = nil, -math.huge
	local z = pos.z
	local cells = run.wall_cells
	local t = now()
	local scale = plates.route_scale(t)
	for _, sgn in ipairs({side, -side}) do
		for _, off in ipairs(offsets) do
			local a = base_a + sgn * off
			local ca, sa = math.cos(a), math.sin(a)
			local reach = 0
			for dist_r = 64, 480, 48 do
				local tx, ty = pos.x + ca * dist_r, pos.y + sa * dist_r
				if not plates.traversable(Vector(tx, ty, z), 66)
					or (cells and wall_cell_blocked(cells, grid_key(cell_of(tx), cell_of(ty)), t)) then
					break
				end
				reach = dist_r
			end
			if reach >= 160 then
				local fx, fy = pos.x + ca * reach, pos.y + sa * reach
				local open_tip = 0
				for k = 0, 7 do
					local ka = k * 0.78539816
					if plates.traversable(Vector(fx + math.cos(ka) * 112, fy + math.sin(ka) * 112, z), 66) then
						open_tip = open_tip + 1
					end
				end
				local fwd = 0
				local gdx, gdy = goal.x - fx, goal.y - fy
				local gd = math.max(1, math.sqrt(gdx * gdx + gdy * gdy))
				local gcx, gcy = gdx / gd, gdy / gd
				for fd = 64, 320, 64 do
					if plates.traversable(Vector(fx + gcx * fd, fy + gcy * fd, z), 66) then
						fwd = fd
					else
						break
					end
				end
				local sc = reach * 1.15 + open_tip * 68 + fwd * 1.35 + (sgn == side and 95 or 0) - off * 55
				if scale > 0 then sc = sc - 220 * scale * run.route_risk(fx, fy) end
				if sc > best_sc then
					best_sc = sc
					best_pt = Vector(fx, fy, z)
				end
			end
		end
	end
	return best_pt
end

function plates.door_through_pt(hero, exit_goal, sweep_step)
	if not (hero and exit_goal) then return exit_goal end
	local hpos = Entity.GetAbsOrigin(hero)
	local anchor = run.safe or run.stage_start_pos or hpos
	if (anchor - exit_goal):Length2D() < 260 then anchor = hpos end
	local dx, dy = exit_goal.x - anchor.x, exit_goal.y - anchor.y
	local len = math.sqrt(dx * dx + dy * dy)
	if len < 1 then return exit_goal end
	local ix, iy = dx / len, dy / len
	local px, py = -iy, ix
	local lane = ((Entity.GetIndex(hero) % 3) - 1) * 50
	local fwd_opts = (sweep_step == 1 and {260, 200, 140})
		or (sweep_step == 2 and {220, 160, 100})
		or {185, 240, 120}
	local lat_off = (sweep_step == 2 and (lane >= 0 and -85 or 85)) or lane
	for _, fd in ipairs(fwd_opts) do
		local cand = Vector(exit_goal.x + ix * fd + px * lat_off, exit_goal.y + iy * fd + py * lat_off, exit_goal.z)
		if not GridNav.IsTraversable or GridNav.IsTraversable(cand) then
			return cand
		end
	end
	for _, fd in ipairs(fwd_opts) do
		local cand = Vector(exit_goal.x + ix * fd, exit_goal.y + iy * fd, exit_goal.z)
		if not GridNav.IsTraversable or GridNav.IsTraversable(cand) then
			return cand
		end
	end
	return exit_goal
end

function plates.try_exit_push(pos, goal, dist, t)
	if t < (run.exit_push_ban or 0) or t < (shared.dodge_until or 0) or t < (shared.cog_until or 0) then return false end
	local ep = run.exit_push
	if ep and t - (ep.seen_t or t) > 0.6 then ep.best, ep.chk_t = dist, t end
	if not ep then
		ep = {goal = goal, until_t = t + 3.0, best = dist, chk_t = t}
		run.exit_push = ep
		log("exit: pushing through the open gate directly", string.format("dist=%.0f", dist))
	end
	ep.seen_t = t
	if dist < ep.best - 30 then
		ep.best, ep.chk_t = dist, t
		ep.until_t = math.max(ep.until_t, t + 1.5)
	end
	if t - ep.chk_t > 1.3 then
		run.exit_push, run.exit_push_ban, run.exit_blocked_goal = nil, t + 2.5, goal
		run.walk_direct, run.path, run.nav_stick, run.last_move = nil, nil, nil, nil
		local f = math.min(1, 86 / math.max(1, dist))
		learn_wall_cell(pos.x + (goal.x - pos.x) * f, pos.y + (goal.y - pos.y) * f, 2.5)
		log("exit: direct push stalled, back to A*", string.format("dist=%.0f", dist))
		return false
	end
	set_task("backstage")
	local dest = goal
	if run.backstage_open and not run.in_vestibule and dist <= 780 and dist > 145 then
		local hero = Heroes.GetLocal()
		if hero and Entities.Contains(hero) then
			local pt = plates.door_through_pt(hero, goal, 0)
			if plates.clear_line_wide(pos, pt, 22) then dest = pt end
		end
	end
	move_to(dest, false)
	return true
end

function run.exit_redirect(pos, goal)
	local step = waypoint(pos, goal)
	if (step - goal):Length2D() >= 48 and (step - pos):Length2D() >= 40 then return step end
	return pick_skirt_detour(pos, goal, run.detour_side or 1)
end

walk_to = function(goal, attack_move)
	local hero = Heroes.GetLocal()
	local pos = Entity.GetAbsOrigin(hero)
	local t = now()
	local banned = t < (run.exit_push_ban or 0)
	local function direct_ok(pt)
		return not banned and not plates.path_hits_walls({pt}, t, pos)
	end
	local dt = run.walk_detour
	if dt then
		if t >= dt.until_t or (dt.goal - goal):Length2D() > 340 or (dt.pt - pos):Length2D() < 115
			or plates.path_hits_walls({dt.pt}, t, pos) then
			run.walk_detour = nil
			run.path = nil
		else
			if t - dt.chk_t > 1.25 then
				local dm = math.sqrt((pos.x - dt.chk_x) ^ 2 + (pos.y - dt.chk_y) ^ 2)
				if dm < 38 and not NPC.IsStunned(hero) then
					run.walk_detour = nil
					run.detour_side = -(dt.side or 1)
					run.path = nil
				else
					dt.chk_x, dt.chk_y, dt.chk_t = pos.x, pos.y, t
				end
			end
			if run.walk_detour then
				move_to(dt.pt, attack_move)
				return
			end
		end
	end

	local wd = run.walk_direct
	if wd and t < wd.until_t and (wd.goal - goal):Length2D() < 260 and direct_ok(wd.pt or goal) then
		if not (wd.chk_t and wd.chk_x and wd.chk_y) then wd.chk_x, wd.chk_y, wd.chk_t = pos.x, pos.y, t end
		if t - wd.chk_t > 1.45 then
			local dm = math.sqrt((pos.x - wd.chk_x) ^ 2 + (pos.y - wd.chk_y) ^ 2)
			if dm < 38 and not NPC.IsStunned(hero) then
				run.walk_direct = nil
				local dside = -(run.detour_side or 1)
				run.detour_side = dside
				local sk = pick_skirt_detour(pos, goal, dside)
				if sk then
					run.walk_detour = {goal = goal, pt = sk, side = dside, until_t = t + 3.2, chk_x = pos.x, chk_y = pos.y, chk_t = t}
					move_to(sk, attack_move)
					return
				end
			else
				wd.chk_x, wd.chk_y, wd.chk_t = pos.x, pos.y, t
			end
		end
		if run.walk_direct and wd.pt and (wd.pt - pos):Length2D() < 110 then
			run.walk_direct = nil
		end
		if run.walk_direct then
			move_to(wd.pt or goal, attack_move)
			return
		end
	else
		run.walk_direct = nil
	end

	local d_goal_now = (goal - pos):Length2D()
	if not banned and d_goal_now > 450 and not attack_move and not NPC.IsStunned(hero) and t >= (shared.dodge_until or 0) + 0.6
		and not run.in_airlock and #fight.enemies(hero, pos, 700) == 0 then
		local osc = run.walk_osc
		if not osc or (osc.goal - goal):Length2D() > 260 or d_goal_now < (osc.best_d - 220) or t - (osc.seen or osc.t) > 0.6 then
			run.walk_osc = {goal = goal, x = pos.x, y = pos.y, best_d = d_goal_now, t = t, seen = t}
		elseif t - osc.t >= 3.6 and math.sqrt((pos.x - osc.x) ^ 2 + (pos.y - osc.y) ^ 2) < 520 then
			run.walk_osc = {goal = goal, x = pos.x, y = pos.y, best_d = d_goal_now, t = t + 1.0}
			run.nav_stick, run.walk_detour, run.path = nil, nil, nil
			local snapped_g = snap_goal_traversable(pos, goal, 480)
			local bp = GridNav.BuildPath(pos, snapped_g, false)
			local engine_pt = snapped_g
			if bp and #bp >= 2 and not plates.path_hits_walls(bp, t, pos) then
				local far
				for _, bpt in ipairs(bp) do
					local bd = (bpt - pos):Length2D()
					if bd > 950 then break end
					if bd >= 120 then far = bpt end
				end
				engine_pt = far or bp[3] or bp[2]
			end
			if direct_ok(engine_pt) then
				run.walk_direct = {goal = goal, pt = engine_pt, until_t = t + 2.5, chk_x = pos.x, chk_y = pos.y, chk_t = t}
				log("walk: anti-oscillation -> native bridge route", string.format("%.0f,%.0f", engine_pt.x, engine_pt.y))
				move_to(engine_pt, attack_move)
				return
			end
		else
			osc.seen = t
		end
	else
		run.walk_osc = nil
	end

	local w = run.walk
	if not w or (w.goal - goal):Length2D() > 160 or t - w.t > 3.2 then
		w = {goal = goal, x = pos.x, y = pos.y, t = t, stalls = 0}
		run.walk = w
	elseif t - w.t > 1.05 then
		local moved = math.sqrt((pos.x - w.x) ^ 2 + (pos.y - w.y) ^ 2)
		local holding = t < (run.hazard_hold or 0) + 1 or t < (shared.dodge_until or 0) + 1
		if moved < 26 and not holding and not NPC.IsStunned(hero) and (goal - pos):Length2D() > 140 then
			w.stalls = (w.stalls or 0) + 1
			run.nav_stick = nil
			local ahead = w.next or goal
			local dx, dy = ahead.x - pos.x, ahead.y - pos.y
			local len = math.max(1, math.sqrt(dx * dx + dy * dy))
			local ux, uy = dx / len, dy / len
			local x, y = pos.x + ux * 78, pos.y + uy * 78
			local mobs_ahead = #fight.enemies(hero, Vector(x, y, pos.z), 230)
			local open_n = 0
			for _, s in ipairs(STEPS) do
				if GridNav.IsTraversable(Vector(pos.x + s[1] * GRID, pos.y + s[2] * GRID, pos.z)) then
					open_n = open_n + 1
				end
			end
			local ally_near = false
			local team = Entity.GetTeamNum(hero)
			for _, u in ipairs(fight.heroes()) do
				if u ~= hero and Entities.Contains(u) and Entity.IsAlive(u) and Entity.GetTeamNum(u) == team and NPC.IsHero(u)
					and (Entity.GetAbsOrigin(u) - Vector(x, y, pos.z)):Length2D() < 135 then
					ally_near = true
					break
				end
			end
			local function next_skirt_side()
				local sk = run.skirt
				local dist_now = (goal - pos):Length2D()
				if sk and dist_now < (sk.best or dist_now) - 40 then
					sk.best, sk.until_t = dist_now, t + 3.5
				elseif not sk or t >= sk.until_t then
					local side = -((sk and sk.side) or run.detour_side or 1)
					sk = {side = side, until_t = t + 3.5, best = dist_now}
					run.skirt = sk
				end
				local dside = sk.side
				run.detour_side = dside
				return dside
			end
			if mobs_ahead > 0 then
				attack_move = true
			elseif run.backstage_since or run.task == "sideshow" then
				local dist_g = (goal - pos):Length2D()
				if dist_g <= 460 and direct_ok(goal) then
					local ok_g = goal
					if run.backstage_since then
						local dx, dy = goal.x - pos.x, goal.y - pos.y
						local dl = math.sqrt(dx * dx + dy * dy)
						if dl > 1 then ok_g = Vector(goal.x + dx / dl * 150, goal.y + dy / dl * 150, goal.z) end
					end
					run.walk_direct = {goal = ok_g, until_t = t + 2.2, chk_x = pos.x, chk_y = pos.y, chk_t = t}
					run.path = nil
					log(run.backstage_since and "exit rush: direct engine route through the arch" or "sideshow: direct engine route")
					w.x, w.y, w.t = pos.x, pos.y, t
					move_to(ok_g, attack_move)
					return
				end
				local dside = next_skirt_side()
				local detour_pt = nil
				local bp = GridNav.BuildPath(pos, goal, false)
				if bp and #bp >= 2 then
					for _, bpt in ipairs(bp) do
						local bd = (bpt - pos):Length2D()
						if bd >= 180 and bd <= 620 and clear_line(pos, bpt) then
							detour_pt = plates.nudge_center(bpt)
							break
						end
					end
					if not detour_pt then
						for _, bpt in ipairs(bp) do
							local bd = (bpt - pos):Length2D()
							if bd >= 180 and bd <= 620 and direct_ok(bpt) then
								detour_pt = plates.nudge_center(bpt)
								break
							end
						end
					end
				end
				if not detour_pt or (detour_pt - pos):Length2D() < 120 then
					detour_pt = pick_skirt_detour(pos, goal, dside)
					if detour_pt then detour_pt = plates.nudge_center(detour_pt) end
				end
				run.path = nil
				w.x, w.y, w.t = pos.x, pos.y, t
				if detour_pt then
					run.walk_detour = {goal = goal, pt = detour_pt, side = dside, until_t = t + 2.4, chk_x = pos.x, chk_y = pos.y, chk_t = t}
					log("exit rush: wall skirt ->", string.format("%.0f,%.0f", detour_pt.x, detour_pt.y))
					move_to(detour_pt, attack_move)
					return
				end
				if direct_ok(goal) then
					run.walk_direct = {goal = goal, until_t = t + 1.6, chk_x = pos.x, chk_y = pos.y, chk_t = t}
					move_to(goal, attack_move)
					return
				end
			elseif (open_n <= 2 or ally_near) and direct_ok(goal) then
				run.walk_direct = {goal = goal, until_t = t + 2.4, chk_x = pos.x, chk_y = pos.y, chk_t = t}
				run.path = nil
				log("walk: narrow bridge, brief engine route")
				w.x, w.y, w.t = pos.x, pos.y, t
				move_to(goal, attack_move)
				return
			elseif w.stalls == 1 and open_n >= 4 then
				local ba = math.atan(uy, ux)
				local wttl = run.timed_stage and 8 or 40
				learn_wall_cell(pos.x + ux * 68, pos.y + uy * 68, wttl)
				learn_wall_cell(pos.x + ux * 108, pos.y + uy * 108, wttl)
				learn_wall_cell(pos.x + math.cos(ba + 0.65) * 76, pos.y + math.sin(ba + 0.65) * 76, math.min(wttl, 32))
				learn_wall_cell(pos.x + math.cos(ba - 0.65) * 76, pos.y + math.sin(ba - 0.65) * 76, math.min(wttl, 32))
				run.path = nil
				log("walk blocked at", string.format("%.0f,%.0f", x, y), "- marking arc & rerouting")
			else
				learn_wall_cell(x, y, run.timed_stage and 8 or 40)
				run.path = nil
				local dside = next_skirt_side()
				local detour_pt = nil
				local bp = GridNav.BuildPath(pos, goal, false)
				if bp and #bp >= 2 then
					local ga = math.atan(goal.y - pos.y, goal.x - pos.x)
					for _, bpt in ipairs(bp) do
						local bd = (bpt - pos):Length2D()
						if bd >= 160 and bd <= 560 and clear_line(pos, bpt) then
							local da = math.abs(math.atan(math.sin(math.atan(bpt.y - pos.y, bpt.x - pos.x) - ga),
								math.cos(math.atan(bpt.y - pos.y, bpt.x - pos.x) - ga)))
							if da > 0.42 then detour_pt = plates.nudge_center(bpt) break end
						end
					end
				end
				detour_pt = detour_pt or pick_skirt_detour(pos, goal, dside)
				if detour_pt then
					detour_pt = plates.nudge_center(detour_pt)
					run.walk_detour = {goal = goal, pt = detour_pt, side = dside, until_t = t + 3.0, chk_x = pos.x, chk_y = pos.y, chk_t = t}
					log("walk: cliff/wall skirt ->", string.format("%.0f,%.0f", detour_pt.x, detour_pt.y))
					w.x, w.y, w.t = pos.x, pos.y, t
					move_to(detour_pt, attack_move)
					return
				end
				if direct_ok(goal) then
					run.walk_direct = {goal = goal, until_t = t + 2.0, chk_x = pos.x, chk_y = pos.y, chk_t = t}
					w.x, w.y, w.t = pos.x, pos.y, t
					move_to(goal, attack_move)
					return
				end
			end
		elseif moved >= 70 then
			w.stalls = 0
		end
		w.x, w.y, w.t = pos.x, pos.y, t
	end
	local step = waypoint(pos, goal)
	if (step - pos):Length2D() < 40 and (goal - pos):Length2D() > 140 then
		run.path, run.nav_stick = nil, nil
		if run.backstage_since or run.task == "sideshow" then
			local bp = GridNav.BuildPath(pos, goal, false)
			local pick_bp = nil
			if bp and #bp >= 2 then
				for _, bpt in ipairs(bp) do
					local bd = (bpt - pos):Length2D()
					if bd >= 140 and bd <= 620 and clear_line(pos, bpt) then pick_bp = plates.nudge_center(bpt) break end
				end
				if not pick_bp then
					for _, bpt in ipairs(bp) do
						if (bpt - pos):Length2D() >= 110 and direct_ok(bpt) then pick_bp = plates.nudge_center(bpt) break end
					end
				end
			end
			if not pick_bp then
				local sk = pick_skirt_detour(pos, goal, run.detour_side or 1)
				if sk then pick_bp = plates.nudge_center(sk) end
			end
			step = pick_bp or (((goal - pos):Length2D() <= 520 and direct_ok(goal)) and goal or step)
		elseif not run.in_airlock then
			local dside = run.detour_side or 1
			local sk = pick_skirt_detour(pos, goal, dside)
			if sk then
				sk = plates.nudge_center(sk)
				run.walk_detour = {goal = goal, pt = sk, side = dside, until_t = t + 2.6, chk_x = pos.x, chk_y = pos.y, chk_t = t}
				step = sk
			end
		end
	end
	w.next = step
	move_to(step, attack_move)
end

local function exit_spot(hero, allow_fallback)
	if run.arrow then return run.arrow end
	local cached = run.exit_cache
	local spot = nil
	if cached and now() < cached.until_t then
		spot = cached.pos
	else
		local safe = run.safe
		local pick = nearest_npc(hero, function(name, npc)
			if name ~= "npc_dota_building_airlock_indicator" or plates.is_old_npc(npc) then return false end
			return not safe or (Entity.GetAbsOrigin(npc) - safe):Length2D() > 1500
		end)
		if not pick and safe then
			local farthest, far_d = nil, 450
			for _, npc in ipairs(fight.world()) do
				if Entity.IsAlive(npc) and NPC.GetUnitName(npc) == "npc_dota_building_airlock_indicator" and not plates.is_old_npc(npc) then
					local no = Entity.GetAbsOrigin(npc)
					if not plates.is_old_point(no, 420) then
						local d = (no - safe):Length2D()
						if d > far_d then farthest, far_d = npc, d end
					end
				end
			end
			pick = farthest
		end
		spot = pick and Entity.GetAbsOrigin(pick)
		if spot then run.exit_last = spot else spot = run.exit_last end
		run.exit_cache = {pos = spot, until_t = now() + 2.5}
	end
	if spot or not allow_fallback then return spot end
	local hpos = Entity.GetAbsOrigin(hero)
	local peers, rpeers, team_c = plates.ally_info(hero)
	for _, rp in ipairs(rpeers) do
		if rp.pos and not plates.is_old_point(rp.pos, 420) then return rp.pos end
	end
	local al = find_airlock(hero)
	if al and Entities.Contains(al) then
		local ao = Entity.GetAbsOrigin(al)
		if ao and not plates.is_old_point(ao, 420)
			and (not run.safe or (ao - run.safe):Length2D() > 500)
			and (not plates.near_path_ok or plates.near_path_ok(hpos, ao, 160)) then
			return ao
		end
	end
	local next_npc = nearest_npc(hero, function(name, n)
		if plates.is_old_npc(n) or plates.is_bad_npc(n) then return false end
		local is_room = (name == SHOPKEEPER) or (name:find(NPC_PREFIX, 1, true) == 1)
			or (name == "npc_dota_dark_carnival_elite_chest") or (name:find("door_prize", 1, true) ~= nil)
		if not is_room then return false end
		local no = Entity.GetAbsOrigin(n)
		if plates.is_old_point(no, 420) then return false end
		return (not plates.near_path_ok) or plates.near_path_ok(hpos, no, 160)
	end, 4800)
	if next_npc then
		return Entity.GetAbsOrigin(next_npc)
	end
	if team_c and (team_c - hpos):Length2D() > 300 and not plates.is_old_point(team_c, 420)
		and ((not run.safe) or (team_c - run.safe):Length2D() > (hpos - run.safe):Length2D() + 140)
		and ((not plates.near_path_ok) or plates.near_path_ok(hpos, team_c, 160)) then
		return team_c
	end
	local lead_p, lead_d = nil, (run.safe and (hpos - run.safe):Length2D() + 180 or 320)
	for _, pe in ipairs(peers) do
		if pe.pos and not plates.is_old_point(pe.pos, 420) and (pe.pos - hpos):Length2D() > 300 then
			local pd = run.safe and (pe.pos - run.safe):Length2D() or (pe.pos - hpos):Length2D()
			if pd > lead_d and ((not plates.near_path_ok) or plates.near_path_ok(hpos, pe.pos, 160)) then
				lead_p, lead_d = pe.pos, pd
			end
		end
	end
	if lead_p then return lead_p end
	return nil
end

local function hint_spot(hero)
	if not run.hints then return nil end
	local pos = Entity.GetAbsOrigin(hero)
	local best, best_d
	for _, h in pairs(run.hints) do
		local p = h.pos
		if h.entindex and h.entindex > 0 then
			local e = Entity.Get(h.entindex)
			if e and Entity.IsEntity(e) and Entity.IsAlive(e) then p = Entity.GetAbsOrigin(e) end
		end
		if p and (math.abs(p.x) + math.abs(p.y)) > 64 then
			local d = (p - pos):Length2D()
			if d > 180 and (not best_d or d < best_d) then best, best_d = p, d end
		end
	end
	return best
end

local function hold_spot(exit, hero_pos)
	local over = run.hold_override
	if over and now() < over.until_t then return over.pos end
	local cached = run.hold
	if cached and (not cached.retry or now() < cached.retry) and (cached.exit - exit):Length2D() < 50 then return cached.pos end
	local from = hero_pos or run.safe or exit
	local dx, dy = from.x - exit.x, from.y - exit.y
	local len = math.sqrt(dx * dx + dy * dy)
	local base_a = len > 1 and math.atan(dy, dx) or 0
	local spot = nil
	if len > 1 then
		for _, d in ipairs({420, 540, 280}) do
			local p = Vector(exit.x + dx / len * d, exit.y + dy / len * d, exit.z)
			if GridNav.IsTraversable(p) and clear_line(exit, p) and (not hero_pos or plates.path_ok(hero_pos, p)) then
				spot = p
				break
			end
		end
	end
	if not spot then
		local best_p, best_sc = nil, math.huge
		for _, d in ipairs({420, 300, 620}) do
			for k = 0, 4 do
				local ang = base_a + (k == 0 and 0 or ((k % 2 == 1 and 1 or -1) * math.ceil(k / 2) * 0.78539816))
				local p = Vector(exit.x + math.cos(ang) * d, exit.y + math.sin(ang) * d, exit.z)
				if (p.x - exit.x) * dx + (p.y - exit.y) * dy >= 0
					and GridNav.IsTraversable(p) and ((not hero_pos) or plates.path_ok(hero_pos, p)) then
					local sc = d + math.abs(math.atan(math.sin(ang - base_a), math.cos(ang - base_a))) * 140
					if sc < best_sc then best_p, best_sc = p, sc end
				end
			end
			if best_p then break end
		end
		spot = best_p
	end
	if not hero_pos then return spot or run.safe end
	local keep = cached and (cached.exit - exit):Length2D() < 50 and cached or nil
	if not spot then
		run.hold = {exit = exit, pos = hero_pos, retry = now() + 1, prepare_at = keep and keep.prepare_at, crowd_approach = keep and keep.crowd_approach}
		return hero_pos
	end
	run.hold = {exit = exit, pos = spot, prepare_at = keep and keep.prepare_at, crowd_approach = keep and keep.crowd_approach}
	return spot
end

local function plate_spots(hero, airlock)
	local _, ready, team_c = plates.ally_info(hero)
	local c = airlock and Entity.GetAbsOrigin(airlock) or nil
	local avoid_p = run.in_airlock and run.airlock_entry or ((not backstage_open() and plates.start_is_old()) and run.stage_start_pos or nil)
	local avoid_r = run.in_airlock and 560 or 680
	if ready[1] and (not c or (ready[1].pos - c):Length2D() > 550) then
		local cl = plates.find_cluster(hero, ready[1].pos, 4200, avoid_p, avoid_r)
		if #cl >= 2 then return cl end
	end
	if not c then
		return plates.find_cluster(hero, run.arrow or team_c, 4800, avoid_p, avoid_r)
	end
	local anchor = (ready[1] and ready[1].pos) or team_c or Entity.GetAbsOrigin(hero)
	local npc = nearest_npc(hero, function(name, n)
		return (name:find(NPC_PREFIX, 1, true) == 1 or name == SHOPKEEPER) and not plates.is_old_npc(n)
	end, 4200)
	if npc and not ready[1] and run.in_airlock then anchor = Entity.GetAbsOrigin(npc) end
	local rx, ry = anchor.x - c.x, anchor.y - c.y
	if math.abs(rx) >= math.abs(ry) then rx, ry = rx > 0 and 1 or -1, 0 else rx, ry = 0, ry > 0 and 1 or -1 end
	local front, both = {}, {}
	local entry = run.in_airlock and run.airlock_entry or nil
	local all_props = plates.get_scene_lists()
	for _, e in ipairs(all_props) do
		if Entities.Contains(e) then
			local o = Entity.GetAbsOrigin(e)
			local d_entry = entry and (o - entry):Length2D() or 9999
			if d_entry >= 260 then
				local dx, dy = o.x - c.x, o.y - c.y
				local d = math.sqrt(dx * dx + dy * dy)
				if d_entry >= 320 and d > 95 and d < 580 and dx * rx + dy * ry > 5 and GridNav.IsTraversable(o) then
					front[#front + 1] = o
				end
				if d > 85 and d < 760 and GridNav.IsTraversable(o) then both[#both + 1] = o end
			end
		end
	end
	if #front >= 2 then return front end
	local paired = {}
	for i, a in ipairs(both) do
		for j, b in ipairs(both) do
			if i ~= j and math.abs(a.z - b.z) < 40 then
				local pd = (a - b):Length2D()
				if pd >= 85 and pd <= 340 then paired[#paired + 1] = a break end
			end
		end
	end
	if #paired >= 2 then return paired end
	if #front > 0 then return front end
	local cl = plates.find_cluster(hero, run.arrow or team_c or c, 4800, avoid_p, avoid_r)
	if #cl >= 2 then return cl end
	return both
end

function plates.assign_spot(hero, peers, points)
	if #points <= 1 then return points[1] end
	local options, assigned, used = {}, {}, {}
	local function add_opts(u, origin)
		local id = Entity.GetIndex(u)
		for _, pt in ipairs(points) do
			local d = (pt - origin):Length2D()
			if u == hero or (d <= 1150 and math.abs(pt.z - origin.z) <= 90) then
				options[#options + 1] = {id = id, pt = pt, distance = math.floor(d / 24)}
			end
		end
	end
	add_opts(hero, Entity.GetAbsOrigin(hero))
	for _, peer in ipairs(peers) do
		if not peer.ready and not peer.old_start and not NPC.HasModifier(peer.unit, PLATE) then add_opts(peer.unit, peer.pos) end
	end
	table.sort(options, function(a, b)
		if a.distance ~= b.distance then return a.distance < b.distance end
		if a.id ~= b.id then return a.id < b.id end
		if a.pt.x ~= b.pt.x then return a.pt.x < b.pt.x end
		return a.pt.y < b.pt.y
	end)
	local me, closest_pt = Entity.GetIndex(hero), nil
	for _, pick in ipairs(options) do
		if pick.id == me and not closest_pt then closest_pt = pick.pt end
		if not assigned[pick.id] and not used[pick.pt] then
			if pick.id == me then return pick.pt end
			assigned[pick.id], used[pick.pt] = true, true
		end
	end
	return closest_pt
end

local function stand_on_plate(hero, max_anchor, max_radius)
	local t = now()
	local pos = Entity.GetAbsOrigin(hero)
	local peers, ready, team_c = plates.ally_info(hero)
	local entry = run.in_airlock and run.airlock_entry or nil
	local my_idx = Entity.GetIndex(hero)
	local function in_bounds(pt)
		if not pt then return false end
		if max_anchor and max_radius then
			return (pt - max_anchor):Length2D() <= max_radius
		end
		return true
	end
	if #ready ~= (run.plate_ready_cnt or 0) then
		run.plate_ready_cnt = #ready
		if #ready > 0 then
			run.plate_settled = nil
			run.plate_recheck = nil
		end
	end
	if run.plate_spot and not in_bounds(run.plate_spot) then
		run.plate_spot, run.plate_arrived = nil, nil
	end

	run.plate_peer_t = run.plate_peer_t or {}
	local active_peer_ids = {}
	for _, pe in ipairs(peers) do
		local pid = Entity.GetIndex(pe.unit)
		active_peer_ids[pid] = true
		local rec = run.plate_peer_t[pid]
		if not rec or (pe.pos - rec.pos):Length2D() > 38 then
			run.plate_peer_t[pid] = {pos = pe.pos, since = t}
		end
	end
	for pid in pairs(run.plate_peer_t) do
		if not active_peer_ids[pid] then run.plate_peer_t[pid] = nil end
	end

	if run.plate_avoid then
		local kept = {}
		for _, av in ipairs(run.plate_avoid) do
			if t < av.until_t then kept[#kept + 1] = av end
		end
		run.plate_avoid = kept
	end
	local function is_avoided(pt)
		for _, av in ipairs(run.plate_avoid or {}) do
			if (av.pos - pt):Length2D() < 86 then return true end
		end
		return false
	end
	local function plate_occupied(pt, rad)
		local r = rad or 82
		for _, pe in ipairs(peers) do
			if (pe.pos - pt):Length2D() < r and math.abs(pe.pos.z - pt.z) <= 65 then
				return true, pe
			end
		end
		return false, nil
	end
	local function ally_heading_to(pt)
		local my_d = (pt - pos):Length2D()
		for _, pe in ipairs(peers) do
			if NPC.IsRunning(pe.unit) then
				local pd = (pt - pe.pos):Length2D()
				if pd < my_d - 110 and pd < 280 then
					local fwd = Entity.GetRotation(pe.unit):GetForward()
					local dx, dy = (pt.x - pe.pos.x) / math.max(pd, 1), (pt.y - pe.pos.y) / math.max(pd, 1)
					if dx * fwd.x + dy * fwd.y > 0.86 then return true end
				end
			end
		end
		return false
	end

	local has_plate_mod = NPC.HasModifier(hero, PLATE)
	if has_plate_mod and wants("StandOnPressurePlate") then
		run.plate_unmet_since = run.plate_unmet_since or t
		local unmet_s = t - run.plate_unmet_since
		local far_ready_ally, far_allies = false, 0
		for _, pe in ipairs(peers) do
			local pd = (pe.pos - pos):Length2D()
			if pd > 420 and NPC.HasModifier(pe.unit, PLATE) then far_ready_ally = true end
			if pd > 500 then far_allies = far_allies + 1 end
		end
		local on_old_spot = plates.is_old_point(pos, (not run.in_airlock and not backstage_open()) and 520 or 320)
			or ((not run.in_airlock and not backstage_open() and plates.start_is_old()) and run.stage_start_pos ~= nil and (pos - run.stage_start_pos):Length2D() < 560)
			or (run.in_airlock and entry ~= nil and (pos - entry):Length2D() < 260)
		local stale_plate = false
		if not run.in_airlock then
			if on_old_spot or far_ready_ally or far_allies >= 2 then
				stale_plate = true
			end
		else
			if unmet_s >= 2.2 and (far_ready_ally or on_old_spot) then
				stale_plate = true
			end
		end
		if stale_plate then
			run.plate_avoid = run.plate_avoid or {}
			if not is_avoided(pos) then
				run.plate_avoid[#run.plate_avoid + 1] = {pos = Vector(pos.x, pos.y, pos.z), until_t = t + 14.0}
			end
			run.plate_spot, run.plate_arrived, run.plate_overlap_since, run.plate_entered_at = nil, nil, nil, nil
			run.plate_settled, run.plate_recheck, run.plate_unmet_since = nil, nil, nil
			run.plate_direct_until = nil
			if not run.stale_plate_log_at or t - run.stale_plate_log_at > 2.5 then
				run.stale_plate_log_at = t
				log("plate: ignoring stale PLATE (objective still incomplete)", string.format("old=%s far_r=%s far=%d", tostring(on_old_spot), tostring(far_ready_ally), far_allies))
			end
			has_plate_mod = false
		end
	else
		run.plate_unmet_since = nil
	end

	if has_plate_mod then
		run.plate_entered_at = run.plate_entered_at or t
		local sharer, sharer_d = nil, 76
		for _, pe in ipairs(peers) do
			if not NPC.IsRunning(pe.unit) and NPC.HasModifier(pe.unit, PLATE) then
				local pd = (pe.pos - pos):Length2D()
				if pd < sharer_d and math.abs(pe.pos.z - pos.z) <= 65 then
					sharer, sharer_d = pe, pd
				end
			end
		end
		if sharer then
			run.plate_overlap_since = run.plate_overlap_since or t
			local overlap_age = t - run.plate_overlap_since
			local sid = Entity.GetIndex(sharer.unit)
			local s_since = (run.plate_peer_t[sid] and run.plate_peer_t[sid].since) or t
			local i_arrived_later = run.plate_entered_at > s_since + 0.45
			local tie_lose = math.abs(run.plate_entered_at - s_since) <= 0.45 and my_idx > sid
			local should_yield = (i_arrived_later and overlap_age >= 0.65)
				or (tie_lose and overlap_age >= 1.15)
				or (overlap_age >= 2.60)
			if should_yield then
				run.plate_avoid = run.plate_avoid or {}
				run.plate_avoid[#run.plate_avoid + 1] = {pos = Vector(pos.x, pos.y, pos.z), until_t = t + 7.5}
				run.plate_spot, run.plate_arrived, run.plate_overlap_since, run.plate_entered_at = nil, nil, nil, nil
				run.plate_direct_until = t + 3.5
				log("plate: yielding shared button to ally", string.format("d=%.0f overlap=%.1fs", sharer_d, overlap_age))
			else
				run.plate_since = t
				set_task("plate")
				return true
			end
		else
			run.plate_overlap_since = nil
			run.plate_since = t
			run.plate_direct_until = nil
			if run.in_airlock and NPC.IsRunning(hero) and t >= (run.plate_stop_at or 0) and not fight.busy(hero) and ui.ported_extra:Get() then
				run.plate_stop_at = t + 0.21
				if order(ORDER.DOTA_UNIT_ORDER_STOP) then run.path, run.progress, run.last_move = nil, nil, nil end
			end
			set_task("plate")
			return true
		end
	else
		run.plate_entered_at = nil
		run.plate_overlap_since = nil
	end

	if run.plate_spot then
		local occ, pe = plate_occupied(run.plate_spot, 74)
		local hard_taken = occ and pe and (NPC.HasModifier(pe.unit, PLATE) or not NPC.IsRunning(pe.unit))
		local soft_bad = is_avoided(run.plate_spot) and t >= (run.plate_lock_until or 0)
		if hard_taken or soft_bad then
			local cur_d = (run.plate_spot - pos):Length2D()
			if cur_d > 50 or not NPC.HasModifier(hero, PLATE) then
				run.plate_spot, run.plate_arrived, run.plate_lock_until = nil, nil, nil
			end
		end
	end
	if run.plate_spot and ready[1] and (ready[1].pos - run.plate_spot):Length2D() > 580 then
		local any_near = false
		for _, rp in ipairs(ready) do
			if (rp.pos - run.plate_spot):Length2D() <= 950 then any_near = true break end
		end
		if not any_near then
			run.airlock, run.plate_spot, run.plate_arrived, run.plate_try = nil, nil, nil, 0
		end
	end
	if run.plate_spot and team_c and (team_c - run.plate_spot):Length2D() > 750
		and ((not run.in_airlock and (run.plate_try or 0) >= 2)
			or (entry and (team_c - entry):Length2D() > (run.plate_spot - entry):Length2D() + 400)) then
		run.airlock, run.plate_spot, run.plate_arrived, run.plate_try = nil, nil, nil, 0
	end
	if entry and run.plate_spot and (run.plate_spot - entry):Length2D() < 460
		and not (ready[1] and (ready[1].pos - entry):Length2D() < 560) then
		if run.airlock and Entities.Contains(run.airlock) and plates.is_entry_airlock(run.airlock) then
			run.bad_airlocks = run.bad_airlocks or {}
			run.bad_airlocks[Entity.GetIndex(run.airlock)] = true
		end
		run.airlock, run.plate_spot, run.plate_arrived, run.path = nil, nil, nil, nil
		run.nav_stick = nil
	end
	local airlock = find_airlock(hero)
	if airlock and not in_bounds(Entity.GetAbsOrigin(airlock)) then airlock = nil end
	if airlock and not run.in_airlock and not backstage_open() and plates.start_is_old() and run.stage_start_pos then
		if (Entity.GetAbsOrigin(airlock) - run.stage_start_pos):Length2D() < 1100 then
			airlock = nil
		end
	end
	if run.plate_settled and run.in_airlock and not max_anchor then
		if #ready > 0 or t >= (run.plate_recheck or 0) then
			run.plate_settled, run.plate_recheck = nil, nil
		else
			set_task("wait", "backstage")
			return true
		end
	end
	if run.plate_spot and (run.plate_spot - pos):Length2D() < 48 then
		run.plate_arrived = run.plate_arrived or t
	end
	local done_here = run.plate_arrived and t - run.plate_arrived > 1.75
	if not run.plate_spot or done_here or t - run.plate_since > 11.5 then
		if done_here and run.plate_spot then
			run.plate_avoid = run.plate_avoid or {}
			run.plate_avoid[#run.plate_avoid + 1] = {pos = Vector(run.plate_spot.x, run.plate_spot.y, run.plate_spot.z), until_t = t + 11.0}
		end
		run.plate_arrived = nil
		run.plate_spot = nil
		run.plate_spot_advance = nil
		run.plate_lock_until = nil
		local spots = {}
		if (run.plate_try or 0) >= 3 and not max_anchor then
			local avoid = entry or (airlock and Entity.GetAbsOrigin(airlock)) or pos
			if airlock and Entities.Contains(airlock) and entry
				and (Entity.GetAbsOrigin(airlock) - entry):Length2D() < 700 then
				run.bad_airlocks = run.bad_airlocks or {}
				run.bad_airlocks[Entity.GetIndex(airlock)] = true
			end
			run.airlock = nil
			spots = plates.find_cluster(hero, (ready[1] and ready[1].pos) or team_c or run.arrow, 4800, avoid, 620)
			if #spots == 0 then
				spots = plates.find_cluster(hero, (ready[1] and ready[1].pos) or team_c or run.arrow, 4800)
			end
		end
		if #spots == 0 then
			spots = plate_spots(hero, airlock)
		end
		local bounded, fallback_bounded = {}, {}
		local skip_entry_r = (not run.in_airlock and not backstage_open()) and 560 or 220
		local plate_max_dz = (not run.in_airlock and wants("StandOnPressurePlate")) and 520 or 180
		for _, sp in ipairs(spots) do
			local near_start = (not run.in_airlock and not backstage_open() and plates.start_is_old() and run.stage_start_pos ~= nil)
				and (sp - run.stage_start_pos):Length2D() < 560
			if in_bounds(sp) and math.abs((sp.z or pos.z) - pos.z) <= plate_max_dz
				and not plates.is_old_point(sp, skip_entry_r) and not near_start then
				local sd = (sp - pos):Length2D()
				local max_out = (wants("StandOnPressurePlate") or #fight.enemies(hero, pos, 2000) == 0) and 3800 or 1600
				local far_outside = (not run.in_airlock) and (not ready[1]) and sd > max_out
				if not far_outside then
					local pok, plen = true, sd
					if sd > 140 then
						pok, plen = plates.near_path_ok(pos, sp, 95)
					end
					if pok and plen <= sd * 2.8 + 750 then
						bounded[#bounded + 1] = sp
					elseif pok then
						fallback_bounded[#fallback_bounded + 1] = sp
					end
				end
			end
		end
		spots = #bounded > 0 and bounded or fallback_bounded
		if run.in_airlock and not max_anchor and #ready == 0 and #spots > 0 and (run.plate_try or 0) >= math.max(6, #spots + 2) then
			run.plate_settled = true
			run.plate_recheck = t + 4.5
			run.plate_try = 0
			run.plate_spot = nil
			set_task("wait", "backstage")
			return true
		end
		local free_spots, backup_free = {}, {}
		for _, sp in ipairs(spots) do
			if not plate_occupied(sp, 82) then
				if not is_avoided(sp) and not ally_heading_to(sp) then
					free_spots[#free_spots + 1] = sp
				elseif not is_avoided(sp) then
					backup_free[#backup_free + 1] = sp
				end
			end
		end
		if #free_spots == 0 then free_spots = backup_free end
		if #free_spots == 0 then
			for _, sp in ipairs(spots) do
				if not plate_occupied(sp, 72) then
					free_spots[#free_spots + 1] = sp
				end
			end
		end
		if #free_spots == 0 and #ready >= 3 then
			for i = 1, #ready do
				for j = i + 1, #ready do
					for k = j + 1, #ready do
						local pts = {ready[i].pos, ready[j].pos, ready[k].pos}
						for ci = 1, 3 do
							local c = pts[ci]
							local a = pts[ci % 3 + 1]
							local b = pts[(ci + 1) % 3 + 1]
							local ax, ay = a.x - c.x, a.y - c.y
							local bx, by = b.x - c.x, b.y - c.y
							local la, lb = math.sqrt(ax * ax + ay * ay), math.sqrt(bx * bx + by * by)
							if la >= 90 and la <= 1900 and lb >= 90 and lb <= 1900 then
								if math.abs((ax * bx + ay * by) / (la * lb)) <= 0.30 then
									local f = Vector(a.x + b.x - c.x, a.y + b.y - c.y, (a.z + b.z + c.z) / 3)
									if not plate_occupied(f, 80) and GridNav.IsTraversable(f) then
										free_spots[#free_spots + 1] = f
									end
								end
							end
						end
					end
				end
			end
		end
		if #free_spots == 0 and #ready >= 2 then
			for i = 1, #ready do
				for j = i + 1, #ready do
					local dx, dy = ready[j].pos.x - ready[i].pos.x, ready[j].pos.y - ready[i].pos.y
					local sd = math.sqrt(dx * dx + dy * dy)
					if sd >= 95 and sd <= 520 then
						for _, cand in ipairs({
							Vector(ready[i].pos.x - dx, ready[i].pos.y - dy, ready[i].pos.z),
							Vector(ready[j].pos.x + dx, ready[j].pos.y + dy, ready[j].pos.z),
							Vector((ready[i].pos.x + ready[j].pos.x) * 0.5, (ready[i].pos.y + ready[j].pos.y) * 0.5, ready[i].pos.z),
						}) do
							if not plate_occupied(cand, 80) and GridNav.IsTraversable(cand) then
								free_spots[#free_spots + 1] = cand
							end
						end
					end
				end
			end
		end

		if #free_spots > 0 then
			table.sort(free_spots, function(a, b)
				local da, db = (a - pos):Length2D(), (b - pos):Length2D()
				if math.abs(da - db) > 90 then return da < db end
				if math.abs(a.x - b.x) > 25 then return a.x < b.x end
				return a.y < b.y
			end)
			if (run.plate_try or 0) == 0 and #free_spots >= 2 then
				run.plate_spot = plates.assign_spot(hero, peers, free_spots) or free_spots[1]
			else
				run.plate_spot = free_spots[1]
			end
			run.plate_lock_until = t + 2.2
		elseif ready[1] and in_bounds(ready[1].pos)
			and not plates.is_old_point(ready[1].pos, skip_entry_r)
			and not ((not run.in_airlock and not backstage_open() and plates.start_is_old() and run.stage_start_pos ~= nil) and (ready[1].pos - run.stage_start_pos):Length2D() < 560) then
			local rp = ready[1].pos
			local chosen
			for step_r = 1, 2 do
				local rad = step_r == 1 and 185 or 270
				for k = 0, 7 do
					local ang = math.rad(45 * ((run.plate_try + k) % 8))
					local cand = Vector(rp.x + math.cos(ang) * rad, rp.y + math.sin(ang) * rad, rp.z)
					if in_bounds(cand) and not plate_occupied(cand, 80) and not is_avoided(cand) and GridNav.IsTraversable(cand) then
						chosen = cand
						break
					end
				end
				if chosen then break end
			end
			if chosen then run.plate_spot = chosen end
		elseif team_c and in_bounds(team_c) and (team_c - pos):Length2D() > 300
			and not plates.is_old_point(team_c, skip_entry_r)
			and not ((not run.in_airlock and not backstage_open() and plates.start_is_old() and run.stage_start_pos ~= nil) and (team_c - run.stage_start_pos):Length2D() < 560)
			and (not entry or (team_c - entry):Length2D() > (pos - entry):Length2D() + 120) then
			run.plate_spot = team_c
			run.plate_spot_advance = (#ready == 0) or nil
		elseif airlock and (run.plate_try or 0) < 4 then
			local c = Entity.GetAbsOrigin(airlock)
			for k = 0, 7 do
				local angle = math.rad(45 * ((run.plate_try + k) % 8) + 22.5 * math.floor(run.plate_try / 8))
				local cand = Vector(c.x + math.cos(angle) * 195, c.y + math.sin(angle) * 195, c.z)
				if in_bounds(cand) and not plate_occupied(cand, 118) and not is_avoided(cand) and GridNav.IsTraversable(cand) then
					run.plate_spot = cand
					break
				end
			end
		elseif airlock and run.in_airlock and not max_anchor then
			run.plate_settled = true
			run.plate_recheck = t + 4.5
			run.plate_try = 0
			set_task("wait", "backstage")
			return true
		elseif run.in_airlock and not max_anchor then
			local dest = nil
			local my_de = entry and (pos - entry):Length2D() or 0
			if entry then
				local best_pd = math.max(460, my_de + 180)
				for _, pe in ipairs(peers) do
					local pd = (pe.pos - entry):Length2D()
					if pd > best_pd and not plates.is_old_point(pe.pos, 260) and plates.path_ok(pos, pe.pos) then
						dest, best_pd = pe.pos, pd
					end
				end
			end
			if not dest then
				local npc = nearest_npc(hero, function(name, n)
					if plates.is_old_npc(n) or plates.is_bad_npc(n) then return false end
					local idx = Entity.GetIndex(n)
					local is_shop = name == SHOPKEEPER
					local is_chest = name == "npc_dota_dark_carnival_elite_chest"
					local is_ev = name:find(NPC_PREFIX, 1, true) == 1
					if not (is_shop or is_chest or is_ev or name:find("door_prize", 1, true)) then return false end
					if is_shop and ((run.objectives and run.objectives.GoShopping == true) or run.talked[idx]
						or (run.visits and (run.visits[idx] or 0) > 0) or (run.shop_finishes and (run.shop_finishes[idx] or 0) > 0)) then return false end
					if is_chest and ((run.objectives and run.objectives.OpenEliteChest == true) or (run.opened_chests and run.opened_chests[idx])) then return false end
					if is_ev and (run.talked[idx] or (run.visits and (run.visits[idx] or 0) > 0)) then return false end
					local no = Entity.GetAbsOrigin(n)
					if entry and (no - entry):Length2D() <= math.max(380, my_de + 180) then return false end
					if plates.point_visible(no) == false then return false end
					return plates.path_ok(pos, no)
				end, 4800)
				if npc and (Entity.GetAbsOrigin(npc) - pos):Length2D() > 260 then
					dest = Entity.GetAbsOrigin(npc)
				end
			end
			if dest then
				run.plate_spot = dest
				run.plate_spot_advance = true
				log("plate: advancing into backstage", string.format("%.0f,%.0f", dest.x, dest.y))
			else
				return false
			end
		else
			return false
		end
		if not run.plate_spot then return false end
		run.plate_try = run.plate_try + 1
		run.plate_since = t
	end
	if not run.plate_spot then return false end
	local pd_spot = (run.plate_spot - pos):Length2D()
	if run.plate_spot_advance and pd_spot <= 130 then
		run.plate_spot, run.plate_arrived, run.plate_spot_advance = nil, nil, nil
		return false
	end
	if pd_spot <= 26 then
		set_task("plate", "wait")
		return true
	end
	set_task("plate_go")
	if pd_spot <= 420 then
		move_to(run.plate_spot, false)
		return true
	end
	if run.in_airlock and pd_spot > 320 and t - (run.plate_since or t) > 5.8 and stalled(pos, run.plate_spot, 4.8) then
		local ux, uy = (run.plate_spot.x - pos.x) / math.max(pd_spot, 1), (run.plate_spot.y - pos.y) / math.max(pd_spot, 1)
		learn_wall_cell(pos.x + ux * 85, pos.y + uy * 85, 35)
		learn_wall_cell(pos.x + ux * 145, pos.y + uy * 145, 35)
		run.plate_avoid = run.plate_avoid or {}
		run.plate_avoid[#run.plate_avoid + 1] = {pos = Vector(run.plate_spot.x, run.plate_spot.y, run.plate_spot.z), until_t = t + 16}
		if run.airlock and Entities.Contains(run.airlock) and (Entity.GetAbsOrigin(run.airlock) - run.plate_spot):Length2D() < 550 then
			run.bad_airlocks = run.bad_airlocks or {}
			run.bad_airlocks[Entity.GetIndex(run.airlock)] = true
			run.airlock = nil
		end
		log("plate: banned unreachable plate behind fence", string.format("d=%.0f", pd_spot))
		run.plate_spot, run.plate_arrived, run.plate_direct_until, run.path, run.progress = nil, nil, nil, nil, nil
		return false
	end
	if t < (run.plate_direct_until or 0) then
		move_to(run.plate_spot, false)
	elseif stalled(pos, run.plate_spot, 2.0) then
		run.plate_direct_until = t + 6
		run.progress = nil
		log("plate: own path stalled, letting engine walk around obstacle")
		move_to(run.plate_spot, false)
	else
		walk_to(run.plate_spot)
	end
	return true
end

local function published_pick(entindex)
	local text = Config.ReadString("dc_shared", "npc_pick", "")
	local idx, option = text:match("^(%-?%d+):(%-?%d+)$")
	if tonumber(idx) == entindex then return tonumber(option) end
	return nil
end

function ext.shop_early_close(d, t, sd)
	local done = sd ~= "" and (sd == tostring(d.entindex) or sd == "-1")
	if done or d.review or not run.in_airlock or not run.airlock_at or t - (d.opened or t) >= 3.5
		or next(run.shop_finishes or {}) ~= nil or run.shop_retry_used == run.airlock_at then return end
	run.shop_premature, run.shop_retry_used, run.shop_closed = run.airlock_at, run.airlock_at, t - 2.6
	log("shop: early close, one retry", d.entindex)
end

function ext.shop_retry(hero)
	if not run.in_airlock or not run.shop_premature or run.shop_premature ~= run.airlock_at then return false end
	if NPC.HasModifier(hero, PLATE) or (run.objectives and run.objectives.StandOnPressurePlate == true) or (phase_left() or 99) <= 15 then
		run.shop_premature = nil
		return false
	end
	return true
end

function ext.shop_reviewing(hero, d)
	run.shop_premature = nil
	if d.review == nil then
		d.review = (run.in_airlock and NPC.HasModifier(hero, PLATE) and (run.shop_finishes and run.shop_finishes[d.entindex] or 0) > 0) or false
		if d.review then log("shop: player reopened finished shop, leaving it open", d.entindex) end
	end
	if d.review then set_task("shop", "player") end
	return d.review
end

function ext.chest_before_shop(hero, d, t, sd)
	if sd ~= "" or not run.in_airlock or not run.airlock_at or not ui.objectives:Get() or t - (d.opened or t) > 7
		or run.chest_detour == run.airlock_at or next(run.shop_finishes or {}) ~= nil
		or not (run.objectives and run.objectives.OpenEliteChest == true)
		or NPC.IsChannellingAbility(hero) or NPC.IsStunned(hero) or NPC.HasModifier(hero, PLATE)
		or (phase_left() or 99) <= 15 then return false end
	local item, info = nearest_pickup(hero, 1600, {fast = true, coins_only = true, check_path = true, safe_only = true, include_physical = true})
	if not item or not info or (info.kind ~= "life" and info.kind ~= "affix") then return false end
	if ext.loot_unsafe(hero, fight.enemies(hero, Entity.GetAbsOrigin(hero), 650)) then return false end
	run.chest_detour = run.airlock_at
	log("shop: first collect chest drop", info.kind, info.idx)
	net.pick_option(0, d.entindex)
	shared.shop_entindex, run.dialog = nil, nil
	run.shop_premature, run.shop_retry_used, run.shop_closed = run.airlock_at, run.airlock_at, t - 2.8
	run.chest_loot_until, run.next_pickup_scan = t + 8, 0
	Config.WriteString("dc_shared", "shop_done", "")
	plates.approach_pickup(hero, item, info, 6.0)
	return true
end

local function handle_dialog(hero)
	local d = run.dialog
	if not d then return false end
	local t = now()
	if d.npc == SHOPKEEPER then
		set_task("shop")
		local ui_root = hud_panel("CustomUIRoot")
		local ok_so, shop_vis = false, true
		if ui_root then ok_so, shop_vis = pcall(ui_root.HasClass, ui_root, "ShopIsOpen") end
		if ok_so and not shop_vis and t - d.opened > 2.2 then
			local sd0 = Config.ReadString("dc_shared", "shop_done", "")
			if sd0 ~= "" and (sd0 == tostring(d.entindex) or sd0 == "-1") then
				run.shop_finishes = run.shop_finishes or {}
				run.shop_finishes[d.entindex] = (run.shop_finishes[d.entindex] or 0) + 1
				Config.WriteString("dc_shared", "shop_done", "")
			end
			shared.shop_entindex = nil
			run.dialog = nil
			run.shop_closed = t
			ext.shop_early_close(d, t, sd0)
			return false
		end
		if ext.shop_reviewing(hero, d) then return true end
		local sd = Config.ReadString("dc_shared", "shop_done", "")
		if ext.chest_before_shop(hero, d, t, sd) then return true end
		local done = sd ~= "" and (sd == tostring(d.entindex) or sd == "-1")
		local shop_busy = shared.shop_active_at and (os.clock() - shared.shop_active_at < 9.0)
		if run._build_en == nil then run._build_en = PAGES.find(PAGES.shop, "Build Helper", "Enable") or false end
		local shop_limit = shop_busy and 54 or ((run._build_en and not run._build_en:Get()) and 1.5 or 26)
		if (done and t - d.opened > 1.2) or t - d.opened > shop_limit then
			net.pick_option(0, d.entindex)
			run.shop_finishes = run.shop_finishes or {}
			run.shop_finishes[d.entindex] = (run.shop_finishes[d.entindex] or 0) + 1
			Config.WriteString("dc_shared", "shop_done", "")
			shared.shop_entindex = nil
			run.dialog = nil
			run.shop_closed = t
			if ok_so and shop_vis and not NPC.HasModifier(hero, PLATE) and not (run.objectives and run.objectives.StandOnPressurePlate == true) then
				local hpos = Entity.GetAbsOrigin(hero)
				move_to(hpos + Vector(140, 0, 0), false)
			end
		end
		return true
	end
	set_task("talk", d.npc:gsub("^" .. NPC_PREFIX, ""))
	if d.picked then
		if t - d.picked > 0.72 then
			run.dialog = nil
			run.last_dialog_end = t
		end
		return true
	end
	local safe_only = d.npc:find("scrappy", 1, true) ~= nil or d.npc:find("life_broker", 1, true) ~= nil
	local is_tuner = d.npc:find("augment_tuner", 1, true) ~= nil
	local splashy = d.npc:find("splashy", 1, true) ~= nil
	local pick = published_pick(d.entindex)
	if pick == -1 and t - d.opened > 0.55 then
		log("pick safe walk-away", d.npc)
		run.talked[d.entindex] = "walked"
		run.last_dialog_end = t
		local pos = Entity.GetAbsOrigin(hero)
		move_to(pos + Vector(260, 0, 0), false)
		run.dialog = nil
		return true
	end
	if not pick and safe_only and t - d.opened > (d.visit > 1 and 0.85 or 1.15) then
		pick = 0
	end
	local need_talk = wants("TalkToEventNPC") or wants("ClaimDoorPrize")
	if not pick and not safe_only and not splashy and (need_talk or is_tuner or d.visit > 1) and t - d.opened > 1.10 then
		pick = 0
	end
	if not pick and not safe_only then
		local ln = d.npc:lower()
		local free = ln:find("zappy", 1, true) or ln:find("tonko", 1, true) or ln:find("bashy", 1, true)
			or ln:find("tubby", 1, true) or ln:find("ogre_magi", 1, true)
			or ln:find("ditto", 1, true) or ln:find("doozy", 1, true) or ln:find("scroll_dealer", 1, true)
			or ln:find("crumpy", 1, true) or ln:find("souvenir_dealer", 1, true) or ln:find("egg_keeper", 1, true) or ln:find("egg", 1, true)
		if free and t - d.opened > (d.visit > 1 and 1.0 or 1.35) then
			pick = 0
		end
	end
	if pick and pick >= 0 and t - d.opened > 0.45 then
		log("pick", pick, d.npc, shared.npc_opts and shared.npc_opts.ent == d.entindex and shared.npc_opts[pick] or "?")
		local ok_sv, record_sv = pcall(shared.wr_sv_dialog, d.npc, d.entindex, pick)
		net.pick_option(pick, d.entindex)
		if ok_sv and record_sv then pcall(record_sv) end
		d.picked = t
		run.talked[d.entindex] = ((safe_only or is_tuner) and pick == 0) and "dismiss" or true
		run.last_dialog_end = t
	elseif t - d.opened > 1.45 then
		if splashy or not need_talk then
			run.talked[d.entindex] = "walked"
		end
		run.last_dialog_end = t
		local pos = Entity.GetAbsOrigin(hero)
		move_to(pos + Vector(250, 0, 0), false)
		run.dialog = nil
	end
	return true
end

local function allowed_item(name, spec)
	spec = spec or fight.ITEMS[name]
	return spec ~= nil and not spec.dodge and (not spec.meteor or ui.meteor_auto:Get())
end

local fight_step, sustain

local function engage_limit(hero, hp)
	local level = NPC.GetCurrentLevel(hero)
	local limit = 2.5 + level * 0.5 + Entity.GetMaxHealth(hero) / 800
	if fight.brawl then limit = limit * 1.95 end
	if NPC.IsRanged(hero) then
		local pe = HERO_PLAN[hero_key(hero)]
		local is_caster = not (pe and pe.attacker)
		limit = limit * (is_caster and 0.64 or 0.76)
	elseif ui.arena_tactics and ui.arena_tactics:Get() and ext.is_melee_brawler(hero) then
		limit = limit * (run.frontline and 1.65 or 1.25)
	end
	limit = limit * math.min(DC_COMBAT.careful() and 0.78 or 1, (fight.brawl or not (ui.exp_tactics and ui.exp_tactics:Get())) and 1 or ext.diff_cfg().engage)
	return limit * (0.4 + 0.6 * hp)
end

local function crowd_weight(hero, units, radius)
	local pos = Entity.GetAbsOrigin(hero)
	local total = 0
	for _, u in ipairs(units) do
		if fight.dist(pos.x, pos.y, u.x, u.y) < radius then total = total + u.weight end
	end
	return total
end


local RING = {cos = {}, sin = {}}
for i = 0, 11 do
	local a = math.rad(i * 30)
	RING[i + 1] = a
	RING.cos[i + 1] = math.cos(a)
	RING.sin[i + 1] = math.sin(a)
end

local function hp_frac(npc)
	return Entity.GetHealth(npc) / math.max(1, Entity.GetMaxHealth(npc))
end

function ext.loot_unsafe(hero, near)
	if not near or #near == 0 then return false end
	local hp = hp_frac(hero)
	if hp > 0.40 and crowd_weight(hero, near, 650) < engage_limit(hero, hp) then return false end
	if run.task == "pickup" or run.pickup_watch then
		run.pickup_watch, run.path, run.last_move = nil, nil, nil
	end
	return true
end

function ext.has_relic(hero, key)
	local stem = "dark_carnival_relic_" .. key
	return NPC.HasModifier(hero, "modifier_item_" .. stem) or NPC.HasModifier(hero, "modifier_" .. stem)
		or NPC.GetItem(hero, "item_" .. stem, true) ~= nil
end

local CASTER_REACH = {
	npc_dota_dark_carnival_stun_frog = 650,
	npc_dota_dark_carnival_death_prophet = 750,
}

local SHOOTERS = {
	npc_dota_dark_carnival_bubble_frog = true,
}

local DECOY_KEYS = {"coffin", "casket", "tombstone", "crypt", "summon_box", "summoning"}

local DANGER_W = {
	{"death_prophet", 2.0},
	{"frog_shaman", 1.8},
	{"giga_melee_frog", 2.0},
	{"giga_frog", 1.8},
	{"bubble_frog", 1.6},
	{"bubble_cannon", 1.6},
	{"cosmic_horror", 1.6},
	{"side_gunner", 1.35},
	{"stun_frog", 1.5},
	{"pugna_automaton", 1.2},
	{"automaton", 1.5},
}

local CASTER_BOSS_KEYS = {"lich_automaton", "pugna_automaton", "morphling_automaton", "boss_cogliacci", "practice_cogliacci", "boss_aghanim"}

local function size_up(units, hero)
	local hmax = (hero and Entity.GetMaxHealth(hero)) or 700
	local hlvl = (hero and NPC.GetCurrentLevel(hero)) or 1
	local dmg_div = math.max(30, (hmax / 24) * (1 + math.min(hlvl, 30) * 0.04))
	local hero_hit = 55
	local hfrac_big = 1
	if hero then
		hero_hit = math.max(45, ((NPC.GetMinDamage(hero) or 0) + (NPC.GetBonusDamage(hero) or 0)))
		hfrac_big = (Entity.GetHealth(hero) or hmax) / math.max(1, hmax)
	end
	local big_push_base = (hmax < 1500) and 1.8 or ((hfrac_big < 0.35) and 1.5 or 1.0)
	local t_now = now()
	local sc = run._unit_stat_c
	if not sc or sc.n > 450 then sc = {n = 0}; run._unit_stat_c = sc end
	for i = 1, #units do
		local u = units[i]
		local npc = u.npc
		local name = u.name or NPC.GetUnitName(npc)
		local lname = name and name:lower() or ""
		u.decoy = false
		if not u.prio_destroy then
			for _, k in ipairs(DECOY_KEYS) do
				if lname:find(k, 1, true) then u.decoy = true break end
			end
		end
		u.caster_boss = false
		if u.big and not u.hero then
			for _, k in ipairs(CASTER_BOSS_KEYS) do
				if lname:find(k, 1, true) then u.caster_boss = true break end
			end
		end
		local idx = Entity.GetIndex(npc)
		local st = sc[idx]
		local dmg, ranged, atk_rng
		if st and st.npc == npc and t_now < st.until_t then
			dmg, ranged, atk_rng = st.dmg, st.ranged, st.atk_rng
		else
			dmg = (NPC.GetMinDamage(npc) or 0) + (NPC.GetBonusDamage(npc) or 0)
			ranged = NPC.IsRanged(npc) or SHOOTERS[name] == true
			atk_rng = NPC.GetAttackRange(npc) or 100
			if not st then sc.n = sc.n + 1 end
			sc[idx] = {npc = npc, dmg = dmg, ranged = ranged, atk_rng = atk_rng, until_t = t_now + 0.75}
		end
		if u.caster_boss then ranged = true end
		local base_w = u.hero and 4 or u.big and 2.8 or 1
		local big_push = u.big and big_push_base or 1.0
		local w = math.max(base_w, math.min(u.big and 9.0 or 5.5, dmg / dmg_div)) * big_push
		local uhp = u.hp or Entity.GetHealth(npc) or 0
		local htk = (uhp > 0) and (uhp / hero_hit) or 1
		u.hits_to_kill = htk
		if not u.hero and not u.big then
			if htk <= 1.6 then w = w * 0.38
			elseif htk <= 2.2 then w = w * 0.55
			elseif htk <= 4.2 then w = w * 0.76 end
		end
		if not u.hero and htk >= 8 and dmg >= dmg_div * 1.1 then w = w * 1.6 end
		if ranged then w = w * 0.6 end
		local dw = 1
		for _, kw in ipairs(DANGER_W) do
			if name and name:find(kw[1], 1, true) then dw = kw[2] break end
		end
		if dw ~= 1 then w = w * dw end
		u.reach = atk_rng + (u.hull or 24) + (ranged and 0 or 60)
		local cast = CASTER_REACH[name]
		if cast then
			u.reach = math.max(u.reach, cast)
			w = math.max(w, 2.5)
		end
		u.threat, u.ranged, u.caster = w, ranged, cast ~= nil
		if u.prio_destroy then
			u.hits_to_kill = u.attack_only and 4 or htk
			u.reach, u.threat, u.ranged, u.caster = 0, 0.25, true, false
		end
		if u.caster_boss then run.jl("j_caster_boss", 10, (lname:gsub("^npc_dota_", "")), string.format("threat %.1f reach %.0f", w, u.reach)) end
	end
end

local spot = {
	boss = nil, boss_next = 0, radius = 230,
	lights = {}, tracks = {}, particles = {}, hooks = {},
	active = false, aim = nil, best = nil, logged_far = 0, last_phase = 0,
}

function spot.reset()
	spot.boss, spot.boss_next, spot.radius = nil, 0, 230
	spot.lights, spot.tracks, spot.particles, spot.hooks = {}, {}, {}, {}
	spot.active, spot.aim, spot.best, spot.logged_far, spot.last_phase = false, nil, nil, 0, 0
	spot._any_boss = nil
	run.cog_wheels_next, run.cog_wheels_until = nil, nil
	run.cog_owner, run.boss_orbit, shared.cog_until = nil, nil, 0
end

function spot.is_boss_unit(name, npc)
	if name and name ~= "" then
		local ln = name:lower()
		if ln:find("dagger", 1, true) or ln:find("bounce_ball", 1, true) or ln:find("thinker", 1, true)
			or ln:find("box_clown", 1, true) or ln:find("summon_box", 1, true)
			or ln:find("crate", 1, true) or ln:find("vase", 1, true) or ln:find("chest", 1, true)
			or ln:find("crowd", 1, true) or ln:find("minion", 1, true) then
			return false
		end
		if ln == "npc_dota_boss_cogliacci" or ln == "npc_dota_practice_cogliacci"
			or ln:find("cogliacci", 1, true)
			or ln:find("_automaton$")
			or ln:find("^npc_dota_boss_")
			or ln:find("dark_carnival_boss", 1, true)
			or ln:find("puppet_king", 1, true)
			or ln:find("showstopper", 1, true) then
			return true
		end
	end
	if npc and Entity.IsEntity(npc) and not NPC.IsHero(npc) then
		if NPC.IsBoss and NPC.IsBoss(npc) then return true end
	end
	return false
end

function spot.find_any_boss(hero, pos)
	if not hero then return nil, nil, false end
	local t_now = now()
	local inv_s = Enum.ModifierState and Enum.ModifierState.MODIFIER_STATE_INVULNERABLE or 8
	local c = spot._any_boss
	if c then
		local cb = c.npc
		if cb and Entities.Contains(cb) and Entity.IsAlive(cb) and not Entity.IsDormant(cb) then
			local o = Entity.GetAbsOrigin(cb)
			if o and math.abs((o.z or pos.z) - pos.z) <= 520 and (o - pos):Length2D() <= 16000 then
				local inv = NPC.HasState(cb, inv_s) or (NPC.IsVisible and not NPC.IsVisible(cb))
				run.last_boss_pos = Vector(o.x, o.y, o.z)
				run.last_boss_seen = t_now
				return cb, o, inv
			end
		elseif not cb and t_now < c.next_scan then
			return nil, nil, false
		end
	end
	local my_team = Entity.GetTeamNum(hero)
	local want_boss = wants("DefeatBoss") or run.had_boss_obj
	local best, best_pos, best_inv, best_d = nil, nil, false, math.huge
	for _, npc in ipairs(fight.world()) do
		if npc ~= hero and Entities.Contains(npc) and Entity.IsAlive(npc) and not Entity.IsDormant(npc)
			and not NPC.IsHero(npc) and Entity.GetTeamNum(npc) ~= my_team then
			local un = NPC.GetUnitName(npc) or ""
			local is_b = spot.is_boss_unit(un, npc)
			if not is_b and want_boss then
				local mh = Entity.GetMaxHealth(npc) or 0
				if mh >= 18000 and un ~= "npc_dota_thinker" and not un:find("rescue_prison", 1, true) then
					is_b = true
				end
			end
			if is_b then
				local o = Entity.GetAbsOrigin(npc)
				if o and math.abs((o.z or pos.z) - pos.z) <= 520 then
					local d = (o - pos):Length2D()
					if d <= 16000 and d < best_d then
						best, best_pos, best_d = npc, o, d
						best_inv = NPC.HasState(npc, inv_s) or (NPC.IsVisible and not NPC.IsVisible(npc))
					end
				end
			end
		end
	end
	spot._any_boss = {npc = best, next_scan = t_now + (want_boss and 0.25 or 0.50)}
	if best_pos then
		run.last_boss_pos = Vector(best_pos.x, best_pos.y, best_pos.z)
		run.last_boss_seen = t_now
	end
	return best, best_pos, best_inv
end

function spot.on_particle_create(data)
	if not data or not data.fullName then return end
	local fn = data.fullName:lower()
	if fn:find("cogliacci_spotlight_hook", 1, true) then
		spot.particles[data.index] = {kind = "hook", created = now()}
	elseif fn:find("cogliacci_spotlight_lightshaft", 1, true)
		or (fn:find("cogliacci_spotlight", 1, true)
			and not fn:find("hook", 1, true) and not fn:find("damage", 1, true)
			and not fn:find("hit", 1, true) and not fn:find("burn", 1, true)
			and not fn:find("impact", 1, true) and not fn:find("death", 1, true)
			and not fn:find("spark", 1, true) and not fn:find("dust", 1, true)
			and not fn:find("debuff", 1, true) and not fn:find("chain", 1, true)) then
		spot.particles[data.index] = {kind = "light", created = now(), seen = now()}
	end
end

function spot.on_particle_update(data)
	local p = data and spot.particles[data.index]
	if not p or not data.position then return end
	local cp, pos = data.controlPoint, data.position
	if p.kind == "light" then
		if cp == 0 then
			p.pos = Vector(pos.x, pos.y, pos.z)
			p.seen = now()
		elseif cp == 1 and pos.x and pos.x >= 90 and pos.x <= 650 then
			p.radius = pos.x
		end
	elseif p.kind == "hook" then
		if cp == 0 then
			p.from = Vector(pos.x, pos.y, pos.z)
		elseif cp == 1 then
			p.aim = Vector(pos.x, pos.y, pos.z)
		elseif cp == 2 then
			p.speed, p.range, p.radius = pos.x, pos.y, pos.z
		end
		if not p.added and p.from and p.aim and p.speed and p.speed > 0 then
			local dx, dy = p.aim.x - p.from.x, p.aim.y - p.from.y
			local d = math.sqrt(dx * dx + dy * dy)
			local reach = math.min(d, (p.range and p.range > 0) and p.range or d)
			if d > 1 and reach > 1 then
				p.added = true
				local ux, uy = dx / d, dy / d
				local t0 = p.created or now()
				spot.hooks[data.index] = {
					fx = p.from.x, fy = p.from.y,
					ux = ux, uy = uy, reach = reach,
					half = math.max(90, p.radius or 145),
					speed = p.speed, t0 = t0,
					ends = t0 + reach / p.speed + 0.35,
				}
			end
		end
	end
end

function spot.on_particle_destroy(data)
	if not data or data.index == nil then return end
	spot.particles[data.index] = nil
	spot.hooks[data.index] = nil
end

function spot.is_spotlight_thinker(npc)
	if NPC.HasModifier(npc, "modifier_dark_carnival_cogliacci_spotlight_thinker") then return true end
	for _, m in ipairs(NPC.GetModifiers(npc) or {}) do
		local mn = (Modifier.GetName(m) or ""):lower()
		if mn:find("spotlight_thinker", 1, true) or mn:find("safe_zone_thinker", 1, true) or mn:find("safe_circle_thinker", 1, true)
			or (mn:find("cogliacci", 1, true) and mn:find("spotlight", 1, true)
				and not mn:find("hook", 1, true) and not mn:find("damage", 1, true)
				and not mn:find("burn", 1, true) and not mn:find("debuff", 1, true)) then
			return true
		end
	end
	return false
end

local function cog_wheel_signal(hero)
	local pos = Entity.GetAbsOrigin(hero)
	if not pos then return false end
	for _, npc in ipairs(fight.world()) do
		if npc and Entities.Contains(npc) and Entity.IsEntity(npc) and not Entity.IsDormant(npc) then
			local name = NPC.GetUnitName(npc) or ""
			if name == "npc_dota_thinker" and NPC.HasModifier(npc, "modifier_dark_carnival_cogliacci_wheel_of_wonder_thinker") then
				local p = Entity.GetAbsOrigin(npc)
				if p and (p - pos):Length2D() < 700 then return true end
			elseif name:find("cogliacci", 1, true) and spot.is_boss_unit(name, npc) and Entity.IsAlive(npc)
				and Entity.GetTeamNum(npc) ~= Entity.GetTeamNum(hero) then
				local p = Entity.GetAbsOrigin(npc)
				if p and (p - pos):Length2D() <= 3400 then
					if (p - pos):Length2D() <= 900 and NPC.HasModifier(npc, "modifier_dark_carnival_cogliacci_unicycle_move") then return true end
					local wheel = NPC.GetAbility(npc, "dark_carnival_cogliacci_wheel_of_wonder")
					local move = NPC.GetAbility(npc, "dark_carnival_cogliacci_unicycle_move")
					if (wheel and Entities.Contains(wheel) and Ability.IsInAbilityPhase(wheel)) or (move and Entities.Contains(move) and Ability.IsInAbilityPhase(move)) then return true end
				end
			end
		end
	end
	return false
end

function shared.cog_wheels(hero, t)
	if not Engine.IsInGame() or Engine.GetLevelNameShort() ~= "camp" or not hero or not Entities.Contains(hero)
		or not Entity.IsEntity(hero) or Entity.IsDormant(hero) or not Entity.IsAlive(hero) then
		return false
	end
	if ext.custom_live then shared.cog_until = 0 return false end
	if run.cog_owner ~= hero or (run.cog_wheels_next or 0) > t + 0.23 then
		run.cog_owner, run.cog_wheels_next, run.cog_wheels_until, shared.cog_until = hero, nil, nil, 0
	end
	if not run.cog_wheels_next or t >= run.cog_wheels_next then
		run.cog_wheels_next = t + ((run.encounter or ""):find("cogliacci", 1, true) and 0.1 or 0.2)
		if cog_wheel_signal(hero) then run.cog_wheels_until = t + 0.45 end
	end
	if t >= (run.cog_wheels_until or 0) then
		if run.cog_wheels_until then
			run.cog_wheels_until, run.boss_orbit, run.boss_block_until = nil, nil, nil
			run.path, run.progress, run.walk_detour, run.spot_mv = nil, nil, nil, nil
			run.focus, spot._any_boss = nil, nil
		end
		run.cog_since, run.cog_pos = nil, nil
		shared.cog_until = 0
		return false
	end
	ext.probe_umbrella()
	local function disabled(sw)
		if not sw then return false end
		local ok, on = pcall(sw.Get, sw)
		return ok and on == false
	end
	if (disabled(ext.umb_dodge) and not ext.chg_off) or (not ext.umb_dodge and (disabled(ext.umb_main) or ext.running_dodger(t) == false)) then
		shared.cog_until = 0
		return false
	end
	if t < (run.cog_release_until or 0) and run.cog_release_until - t <= 1.6 then
		shared.cog_until = 0
		return false
	end
	local cpos = Entity.GetAbsOrigin(hero)
	local ds_all = type(DODGER_SLEEPS) == "table" and tonumber(DODGER_SLEEPS.ALL) or 0
	if not run.cog_since or not run.cog_pos or t < run.cog_since or (cpos - run.cog_pos):Length2D() > 60 then
		run.cog_since, run.cog_pos = t, cpos
	elseif t - run.cog_since >= 1.5 and ds_all <= t then
		local near = false
		for _, npc in ipairs(fight.world()) do
			if npc and Entities.Contains(npc) and Entity.IsEntity(npc) and not Entity.IsDormant(npc)
				and NPC.GetUnitName(npc) == "npc_dota_thinker" and NPC.HasModifier(npc, "modifier_dark_carnival_cogliacci_wheel_of_wonder_thinker") then
				local p = Entity.GetAbsOrigin(npc)
				if p and (p - cpos):Length2D() < 500 then
					near = true
					break
				end
			end
		end
		if near then
			run.cog_since = t - 1.2
		else
			run.cog_since, run.cog_pos = nil, nil
			run.cog_release_until = t + 1.5
			log("cog wheels: idle 1.5s without dodger activity, resuming for 1.5s")
			shared.cog_until = 0
			return false
		end
	end
	if ds_all <= t and t - (ext.last_trigger or -10) >= 0.3 and t >= (shared.dodge_until or 0) then
		shared.cog_until = 0
		return false
	end
	shared.cog_until = run.cog_wheels_until
	ext.last_cmd, shared.goal = nil, nil
	run.last_move, run.mv, run.spot, run.flee_lock, run.swing = nil, nil, nil, nil, nil
	return true
end

function spot.hook_dist(h, x, y, t)
	local rx, ry = x - h.fx, y - h.fy
	local along = rx * h.ux + ry * h.uy
	local head = (t - h.t0) * h.speed
	if along < head - 180 or along > h.reach + 80 then return math.huge, 0 end
	local side = rx * -h.uy + ry * h.ux
	return math.abs(side), side
end

function spot.in_hook(pos, t, pad)
	local margin = pad or 32
	for _, h in pairs(spot.hooks) do
		if t <= h.ends then
			local ad, side = spot.hook_dist(h, pos.x, pos.y, t)
			if ad <= h.half + margin then return h, side end
		end
	end
	return nil, 0
end

function spot.update_track(key, pos, t)
	local tr = spot.tracks[key]
	if tr and t > tr.t and t - tr.t < 0.8 then
		local dt = t - tr.t
		local vx, vy = (pos.x - tr.x) / dt, (pos.y - tr.y) / dt
		local spd = math.sqrt(vx * vx + vy * vy)
		if spd <= 900 then
			tr.vx = tr.vx * 0.45 + vx * 0.55
			tr.vy = tr.vy * 0.45 + vy * 0.55
		else
			tr.vx, tr.vy = 0, 0
		end
		tr.x, tr.y, tr.z, tr.t = pos.x, pos.y, pos.z, t
	else
		tr = {x = pos.x, y = pos.y, z = pos.z, vx = 0, vy = 0, t = t}
		spot.tracks[key] = tr
	end
	return tr.vx, tr.vy
end

function spot.scan(hero, t)
	for k, h in pairs(spot.hooks) do
		if t > h.ends then spot.hooks[k] = nil end
	end
	for k, p in pairs(spot.particles) do
		if p.kind == "light" and t - (p.seen or p.created or t) > 6.0 then
			spot.particles[k] = nil
		elseif p.kind == "hook" and t - (p.created or t) > 4.0 then
			spot.particles[k] = nil
		end
	end

	local boss = spot.boss
	if not (boss and Entity.IsEntity(boss) and Entity.IsAlive(boss)) then
		spot.boss = nil
		if t >= spot.boss_next then
			spot.boss_next = t + 0.8
			for _, npc in ipairs(fight.world()) do
				if Entity.IsAlive(npc) and not Entity.IsDormant(npc) and not Entity.IsSameTeam(hero, npc)
					and spot.is_boss_unit(NPC.GetUnitName(npc), npc) then
					spot.boss = npc
					local ab = NPC.GetAbility(npc, "dark_carnival_cogliacci_spotlight")
					local rv = ab and Ability.GetLevelSpecialValueFor(ab, "radius") or 0
					if rv and rv >= 100 and rv <= 700 then spot.radius = rv end
					break
				end
			end
		end
	end

	if not (ui.spotlight and ui.spotlight:Get()) then
		spot.lights, spot.active, spot.best, spot.aim = {}, false, nil, nil
		return
	end

	local lights, live_keys = {}, {}
	local want_scan = spot.boss ~= nil or wants("DefeatBoss") or next(spot.particles) ~= nil or spot.active
	if want_scan then
		local hpos_sp = Entity.GetAbsOrigin(hero)
		for _, npc in ipairs(fight.world()) do
			if not Entity.IsDormant(npc) and NPC.GetUnitName(npc) == "npc_dota_thinker" and spot.is_spotlight_thinker(npc) then
				local p = Entity.GetAbsOrigin(npc)
				if p and (p - hpos_sp):Length2D() < 4500 then
					local key = "e:" .. tostring(Entity.GetIndex(npc))
					local vx, vy = spot.update_track(key, p, t)
					live_keys[key] = true
					lights[#lights + 1] = {x = p.x, y = p.y, z = p.z, vx = vx, vy = vy, r = spot.radius}
				end
			end
		end
	end
	if #lights == 0 then
		for idx, p in pairs(spot.particles) do
			if p.kind == "light" and p.pos then
				local key = "p:" .. tostring(idx)
				local vx, vy = spot.update_track(key, p.pos, t)
				live_keys[key] = true
				lights[#lights + 1] = {x = p.pos.x, y = p.pos.y, z = p.pos.z, vx = vx, vy = vy, r = p.radius or spot.radius}
			end
		end
	end
	for k in pairs(spot.tracks) do
		if not live_keys[k] then spot.tracks[k] = nil end
	end

	spot.lights = lights
	if #lights == 0 then
		spot.active, spot.best, spot.aim = false, nil, nil
		return
	end
	if not spot.active then spot.last_phase = t end
	spot.active = true

	local pos = Entity.GetAbsOrigin(hero)
	local best, best_score
	for _, l in ipairs(lights) do
		local d = fight.dist(pos.x, pos.y, l.x, l.y)
		local sc = d
		if spot.in_hook(l, t, 10) then sc = sc + 160 end
		if not best or sc < best_score then best, best_score = l, sc end
	end
	spot.best = best
end

function spot.safe_point_in(l, pref_x, pref_y, z, t)
	local max_r = math.max(25, l.r - 40)
	local dx, dy = pref_x - l.x, pref_y - l.y
	local dl = math.sqrt(dx * dx + dy * dy)
	if dl > max_r and dl > 1 then
		pref_x, pref_y = l.x + dx / dl * max_r, l.y + dy / dl * max_r
	end
	local cand = Vector(pref_x, pref_y, z)
	if GridNav.IsTraversable(cand) and not spot.in_hook(cand, t, 28) then return cand end
	local best_p, best_s
	local rings = {0, max_r * 0.48, max_r * 0.85}
	for _, rr in ipairs(rings) do
		local cnt = rr == 0 and 1 or 8
		for i = 0, cnt - 1 do
			local a = i * (math.pi * 2 / cnt)
			local px, py = l.x + math.cos(a) * rr, l.y + math.sin(a) * rr
			local v = Vector(px, py, z)
			if GridNav.IsTraversable(v) then
				local h = spot.in_hook(v, t, 26)
				local sc = (h and 2000 or 0) + fight.dist(px, py, pref_x, pref_y)
				if not best_p or sc < best_s then best_p, best_s = v, sc end
			end
		end
	end
	return best_p or Vector(l.x, l.y, z)
end

function spot.outside_penalty(x, y)
	if not (spot.active and #spot.lights > 0) then return 0 end
	local best_over = math.huge
	for _, l in ipairs(spot.lights) do
		local safe_r = math.max(35, l.r - 42)
		local over = fight.dist(x, y, l.x, l.y) - safe_r
		if over <= 0 then return 0 end
		if over < best_over then best_over = over end
	end
	return 65 + best_over / 20
end

function spot.point_inside(x, y, pad)
	if not (spot.active and #spot.lights > 0) then return true end
	local p = pad or 42
	for _, l in ipairs(spot.lights) do
		if fight.dist(x, y, l.x, l.y) <= math.max(35, l.r - p) then return true end
	end
	return false
end

function spot.draw(hero)
	if not (spot.active and #spot.lights > 0 and hero and Entity.IsAlive(hero)) then return end
	local col = Color(90, 225, 255, 220)
	local steps = 36
	for _, l in ipairs(spot.lights) do
		local pts = {}
		local z = l.z or Entity.GetAbsOrigin(hero).z or 128
		for i = 0, steps do
			local a = i * (math.pi * 2 / steps)
			local s, vis = Render.WorldToScreen(Vector(l.x + math.cos(a) * l.r, l.y + math.sin(a) * l.r, z))
			if vis and s then
				pts[#pts + 1] = s
			elseif #pts > 1 then
				Render.PolyLine(pts, col, 2.5)
				pts = {}
			end
		end
		if #pts > 1 then Render.PolyLine(pts, col, 2.5) end
	end
	if spot.aim then
		local p = Entity.GetAbsOrigin(hero)
		if (spot.aim - p):Length2D() > 60 then
			local sa, va = Render.WorldToScreen(p)
			local sb, vb = Render.WorldToScreen(spot.aim)
			if va and vb and sa and sb then Render.Line(sa, sb, Color(90, 225, 255, 165), 2) end
		end
	end
end

function spot.is_bad_target(npc, t)
	local bt = run.bad_targets
	return bt ~= nil and bt[npc] ~= nil and t < bt[npc]
end

function spot.mark_bad_target(npc, t, dur)
	run.bad_targets = run.bad_targets or {}
	run.bad_targets[npc] = math.max(run.bad_targets[npc] or 0, t + (dur or 8))
end

spot._dir8, spot._dir12 = {}, {}
for k = 0, 7 do
	local a = k * (math.pi / 4)
	spot._dir8[k + 1] = {math.cos(a), math.sin(a)}
end
for k = 0, 11 do
	local a = k * (math.pi / 6)
	spot._dir12[k + 1] = {math.cos(a), math.sin(a)}
end

function spot.is_reachable(pos, u)
	local uz = u.z or pos.z
	local max_dz = u.big and 290 or 155
	if math.abs(uz - pos.z) > max_dz then return false end
	if plates.grid_ok(u.x, u.y, pos.z) then return true end
	local rr = u.big and math.min(420, (u.hull or 24) + 210) or math.min(220, (u.hull or 24) + 115)
	local dirs = u.big and spot._dir12 or spot._dir8
	for i = 1, #dirs do
		local d = dirs[i]
		if plates.grid_ok(u.x + d[1] * rr, u.y + d[2] * rr, pos.z) then
			return true
		end
	end
	if u.big and rr > 180 then
		local r2 = rr * 0.55
		local dirs8 = spot._dir8
		for i = 1, 8 do
			local d = dirs8[i]
			if plates.grid_ok(u.x + d[1] * r2, u.y + d[2] * r2, pos.z) then
				return true
			end
		end
	end
	return false
end

function spot.filter_reachable(pos, units, t, hero)
	local good, rest, reach = {}, {}, nil
	for _, u in ipairs(units) do
		if u.npc and Entities.Contains(u.npc) then
			local bad = spot.is_bad_target(u.npc, t)
			if bad then
				local hit = false
				if hero and u.visible ~= false and Entities.Contains(hero) then
					reach = reach or (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus(hero) or 0) + (NPC.GetHullRadius(hero) or 24)
					hit = fight.dist(pos.x, pos.y, u.x, u.y) <= reach + (u.hull or 24)
				end
				if hit then
					good[#good + 1] = u
				elseif run.bad_targets[u.npc] - t <= 1.25 then
					rest[#rest + 1] = u
				end
			elseif (u.big and spot.is_boss_unit(u.name, u.npc)) or spot.is_reachable(pos, u) then
				good[#good + 1] = u
			else
				spot.mark_bad_target(u.npc, t, 1.2)
				rest[#rest + 1] = u
			end
		end
	end
	if #good > 0 then return good, true, good end
	return good, false, rest
end

function spot.snap_walkable(pt, max_r)
	if not pt then return nil end
	if GridNav.IsTraversable(pt) then return pt end
	for r = 64, (max_r or 384), 64 do
		for k = 0, 11 do
			local a = k * (math.pi / 6)
			local c = Vector(pt.x + math.cos(a) * r, pt.y + math.sin(a) * r, pt.z)
			if GridNav.IsTraversable(c) then return c end
		end
	end
	return nil
end

function spot.arena_center(hero, pos)
	local start_p = run.stage_start_pos
	if run.last_boss_pos and (now() - (run.last_boss_seen or 0)) < 18
		and (run.last_boss_pos - pos):Length2D() < 5500 then
		local snapped = spot.snap_walkable(run.last_boss_pos, 320)
		if snapped then return snapped end
	end
	local sx, sy, n = 0, 0, 0
	for _, u in ipairs(fight.world()) do
		if u ~= hero and Entity.IsAlive(u) and NPC.IsHero(u) and not NPC.IsIllusion(u) and Entity.IsSameTeam(hero, u) then
			local p = Entity.GetAbsOrigin(u)
			local deep = (not start_p) or (p - start_p):Length2D() > 320
			if deep and (p - pos):Length2D() < 4800 and GridNav.IsTraversable(p) then
				sx, sy, n = sx + p.x, sy + p.y, n + 1
			end
		end
	end
	if n > 0 then
		local v = spot.snap_walkable(Vector(sx / n, sy / n, pos.z), 256)
		if v then return v end
	end
	if run.hints then
		for _, h in pairs(run.hints) do
			if h.pos and (math.abs(h.pos.x) > 1 or math.abs(h.pos.y) > 1) then
				local d_start = start_p and (h.pos - start_p):Length2D() or 999
				if d_start > 280 and (h.pos - pos):Length2D() < 5500 then
					local v = spot.snap_walkable(h.pos, 320)
					if v then return v end
				end
			end
		end
	end
	if run.boss_center_pt and (run.boss_center_pt - pos):Length2D() < 5000 then
		return run.boss_center_pt
	end
	local ex = exit_spot and exit_spot(hero) or nil
	if start_p and ex then
		local span = (ex - start_p):Length2D()
		if span >= 550 and span <= 6500 then
			local mid = Vector((start_p.x + ex.x) * 0.5, (start_p.y + ex.y) * 0.5, pos.z)
			local snapped = spot.snap_walkable(mid, 384)
			if snapped then
				run.boss_center_pt = snapped
				return snapped
			end
		end
	end
	local origin_p = start_p or pos
	local prev_p = run.prev_room_pos
	local best_pt, best_sc = nil, 0
	for k = 0, 15 do
		local a = k * (math.pi / 8)
		local ux, uy = math.cos(a), math.sin(a)
		local clear_d = 0
		for dist_s = 120, 2200, 100 do
			local tp = Vector(origin_p.x + ux * dist_s, origin_p.y + uy * dist_s, pos.z)
			if GridNav.IsTraversable(tp) then
				clear_d = dist_s
			else
				break
			end
		end
		if clear_d >= 420 then
			local sc = clear_d
			if prev_p then
				local px, py = origin_p.x - prev_p.x, origin_p.y - prev_p.y
				local pl = math.sqrt(px * px + py * py)
				if pl > 50 then
					local dot = (ux * px + uy * py) / pl
					sc = sc + dot * 420
				end
			end
			if sc > best_sc then
				best_sc = sc
				local target_d = math.max(420, math.min(1050, clear_d * 0.55))
				best_pt = Vector(origin_p.x + ux * target_d, origin_p.y + uy * target_d, pos.z)
			end
		end
	end
	if best_pt then
		local snapped = spot.snap_walkable(best_pt, 256)
		if snapped then
			run.boss_center_pt = snapped
			return snapped
		end
	end
	if run.safe and (run.safe - pos):Length2D() < 3200 and GridNav.IsTraversable(run.safe) then
		return run.safe
	end
	if start_p and prev_p then
		local ax, ay = start_p.x - prev_p.x, start_p.y - prev_p.y
		local al = math.sqrt(ax * ax + ay * ay)
		if al > 1 then
			return Vector(start_p.x + ax / al * 750, start_p.y + ay / al * 750, start_p.z)
		end
	end
	if start_p then
		return Vector(start_p.x, start_p.y, start_p.z)
	end
	log("arena_center: no reference point available (nav missing & no entry history)")
	return nil
end

local function spot_cost(x, y, units, margin, focus, range, want)
	local c = (shared.danger_at and shared.danger_at(x, y) * 6 or 0) + spot.outside_penalty(x, y)
	local stand = run and run.standoff
	local m = margin or 0
	for i = 1, #units do
		local u = units[i]
		local dx, dy = x - u.x, y - u.y
		local d2 = dx * dx + dy * dy
		local rm = u.reach + m
		local need_d = d2 < 810000 or d2 < rm * rm
		if need_d then
			local d = math.sqrt(d2)
			local depth = rm - d
			if depth > 0 then c = c + u.threat * depth / 100 end
			if d < 900 then c = c + u.threat * 0.08 * (900 - d) / 900 end
			if stand and not u.ranged and d > rm + 140 then
				local extra = (d - rm - 140) / 420
				if extra > 1.6 then extra = 1.6 end
				c = c - u.threat * 0.05 * extra
			end
		elseif stand and not u.ranged then
			local cap_d = rm + 812
			if d2 >= cap_d * cap_d then
				c = c - u.threat * 0.08
			else
				local d = math.sqrt(d2)
				if d > rm + 140 then
					c = c - u.threat * 0.05 * ((d - rm - 140) / 420)
				end
			end
		end
	end
	if focus then
		local gap = fight.dist(x, y, focus.x, focus.y) - range
		if gap > 0 then c = c + want * gap / 150 end
	end
	return c
end

local CELL = 128
local function cell_key(x, y) return math.floor(x / CELL) * 65536 + math.floor(y / CELL) end
local function known_ground(x, y)
	local g = run.ground
	return g ~= nil and g[cell_key(x, y)] == true
end
local function mark_ground(hero)
	local g = run.ground
	if not g then g = {} run.ground = g end
	local p = Entity.GetAbsOrigin(hero)
	g[cell_key(p.x, p.y)] = true
	local nearby = fight.enemies(hero, p, 2000)
	local sample, farthest = {}, nil
	for _, u in ipairs(nearby) do
		if u.npc and Entities.Contains(u.npc) then
			g[cell_key(u.x, u.y)] = true
			local d2 = (u.x - p.x) ^ 2 + (u.y - p.y) ^ 2
			if math.abs((u.z or p.z) - p.z) <= 290 and (#sample < 20 or d2 < sample[farthest].d2) then
				local i = #sample < 20 and #sample + 1 or farthest
				sample[i] = {npc = u.npc, name = u.name, x = u.x, y = u.y, vx = u.vx, vy = u.vy,
					hero = u.hero, big = u.big, hp = u.hp, hull = u.hull, d2 = d2}
				if #sample == 20 then
					farthest = 1
					for j = 2, #sample do
						if sample[j].d2 > sample[farthest].d2 then farthest = j end
					end
				end
			end
		end
	end
	run.route_grid = nil
	if #sample == 0 or run.in_airlock then return end
	size_up(sample, hero)
	local grid = {}
	local function paint(x, y, radius, weight)
		local cx, cy = math.floor(x / CELL), math.floor(y / CELL)
		local n = math.ceil(radius / CELL)
		for i = cx - n, cx + n do
			local dx = (i + 0.5) * CELL - x
			for j = cy - n, cy + n do
				local dy = (j + 0.5) * CELL - y
				local f = 1 - (dx * dx + dy * dy) / (radius * radius)
				if f > 0 then
					local k = i * 65536 + j
					if weight > 0 then
						grid[k] = math.min(1, (grid[k] or 0) + f * weight)
					elseif grid[k] then
						grid[k] = grid[k] * (1 + f * weight)
					end
				end
			end
		end
	end
	for _, u in ipairs(sample) do
		local vx, vy = u.vx or 0, u.vy or 0
		local lead = math.min(0.38, 240 / math.max(1, math.sqrt(vx * vx + vy * vy)))
		local r = math.max(260, math.min(960, u.reach + 135))
		local w = math.min(0.85, 0.19 + 0.14 * u.threat)
		paint(u.x, u.y, r, w * 0.55)
		paint(u.x + vx * lead, u.y + vy * lead, r, w * 0.45)
	end
	if not fight.brawl then
		local team = Entity.GetTeamNum(hero)
		for _, ally in ipairs(fight.heroes()) do
			if ally ~= hero and Entities.Contains(ally) and Entity.IsAlive(ally) and Entity.GetTeamNum(ally) == team
				and not NPC.IsIllusion(ally) then
				local q = Entity.GetAbsOrigin(ally)
				if (q - p):Length2D() < 2100 then paint(q.x, q.y, 580, -0.18) end
			end
		end
	end
	run.route_grid, run.route_until = grid, now() + 0.75
end

function run.route_risk(x, y)
	return run.route_grid and run.route_grid[cell_key(x, y)] or 0
end

local function learned_wall(x, y, now_t)
	local walls = run.walls
	if not walls then return false end
	local t = now_t or now()
	for _, w in ipairs(walls) do
		local dx, dy = w.x - x, w.y - y
		if dx * dx + dy * dy < 4900 and t < w.until_t then return true end
	end
	return false
end

local function blocked(x, y, z, now_t)
	return not plates.grid_ok(x, y, z) or learned_wall(x, y, now_t)
end

local function lane_cost(hx, hy, z, angle, units, pushing, dx_in, dy_in, now_t)
	local dx = dx_in or math.cos(angle)
	local dy = dy_in or math.sin(angle)
	local c = 0
	for d = 64, 900, 64 do
		if blocked(hx + dx * d, hy + dy * d, z, now_t) then
			c = c + (d < 300 and 8 or d < 550 and 4 or 2)
			break
		end
	end
	if not known_ground(hx + dx * 250, hy + dy * 250) then
		c = c + (pushing and 0.25 or 2)
	end
	if not known_ground(hx + dx * 500, hy + dy * 500) then
		c = c + (pushing and 0.15 or 1)
	end
	local ax, ay = hx + dx * 500, hy + dy * 500
	local bx, by = hx + dx * 900, hy + dy * 900
	for i = 1, #units do
		local u = units[i]
		local adx, ady = ax - u.x, ay - u.y
		if adx * adx + ady * ady < 122500 then c = c + u.threat end
		local bdx, bdy = bx - u.x, by - u.y
		if bdx * bdx + bdy * bdy < 160000 then c = c + u.threat * 0.5 end
	end
	return c
end

local OPEN_DIRS = {}
for i = 0, 7 do OPEN_DIRS[#OPEN_DIRS + 1] = {math.cos(i * math.pi / 4), math.sin(i * math.pi / 4)} end
local function closed_cost(x, y, z, pushing, now_t)
	local c = 0
	local u_near = pushing and 0.05 or 0.3
	local u_far = pushing and 0.02 or 0.1
	for _, d in ipairs(OPEN_DIRS) do
		local ax, ay, bx, by = x + d[1] * 350, y + d[2] * 350, x + d[1] * 700, y + d[2] * 700
		if blocked(ax, ay, z, now_t) then c = c + 0.6
		elseif not known_ground(ax, ay) then c = c + u_near
		elseif blocked(bx, by, z, now_t) then c = c + 0.25
		elseif not known_ground(bx, by) then c = c + u_far end
	end
	return c
end

local function hug_cost(x, y, z, now_t)
	local c = 0
	for _, d in ipairs(OPEN_DIRS) do
		if blocked(x + d[1] * 160, y + d[2] * 160, z, now_t) then c = c + 0.55
		elseif blocked(x + d[1] * 300, y + d[2] * 300, z, now_t) then c = c + 0.2 end
	end
	return c
end

local function near_wall(x, y, fx, fy, now_t)
	local walls = run.walls
	if not walls then return false end
	local t = now_t or now()
	local sx, sy = x - fx, y - fy
	local len2 = math.max(1, sx * sx + sy * sy)
	for _, w in ipairs(walls) do
		if t < w.until_t then
			local k = math.max(0, math.min(1, ((w.x - fx) * sx + (w.y - fy) * sy) / len2))
			local ddx, ddy = (fx + sx * k) - w.x, (fy + sy * k) - w.y
			if k > 0 and ddx * ddx + ddy * ddy < 5184 then return true end
		end
	end
	return false
end

local function walkable(x, y, z, fx, fy, now_t)
	local ddx, ddy = x - fx, y - fy
	local d = math.sqrt(ddx * ddx + ddy * ddy)
	local steps = math.max(1, math.ceil(d / 40))
	local inv = 1 / steps
	for i = 1, steps do
		local k = i * inv
		local px, py = fx + ddx * k, fy + ddy * k
		if not plates.traversable_xyz(px, py, z, 62) then return false end
	end
	return not near_wall(x, y, fx, fy, now_t)
end

local AOE_ATTACK_BUFFS = {"flak"}
local function attack_buff_up(hero)
	local t = now()
	if run.buff_check and t < run.buff_check.until_t then return run.buff_check.up end
	local up = false
	for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
		local name = Modifier.GetName(m) or ""
		for _, part in ipairs(AOE_ATTACK_BUFFS) do
			if name:find(part, 1, true) then up = true break end
		end
		if up then break end
	end
	run.buff_check = {up = up, until_t = t + 0.25}
	return up
end

local function attack_interval(hero)
	local v = NPC.GetSecondsPerAttack(hero, false)
	if v > 0.2 then return v end
	local aps = NPC.GetAttacksPerSecond(hero, false)
	if aps > 0 then return 1 / aps end
	return 1.6
end

local function attack_point(hero)
	local v = NPC.GetAttackAnimPoint(hero)
	if v > 0 and v < 1.5 then return v end
	return 0.35
end

local function face_time(hero, target)
	local v = NPC.GetTimeToFace(hero, target)
	if v >= 0 and v < 2 then return v end
	return 0.15
end

local PILOT

function ext.elite_finish(hero, units, pos, range)
	local best, rank, dmg
	local st = Enum.ModifierState
	local t = now()
	for _, u in ipairs(units) do
		local n = u.npc
		if u.prio_destroy and not u.decoy and u.visible ~= false and (u.hp or 0) > 0 then return end
		if n and u.visible ~= false and not (u.decoy or u.attack_only)
			and (pos.x - u.x) ^ 2 + (pos.y - u.y) ^ 2 <= math.max(0, range + (u.hull or 24) - 16) ^ 2
			and Entity.IsEntity(n) and Entity.IsAlive(n) and not Entity.IsDormant(n) and PILOT.unit_stat(n, t).elite then
			dmg = dmg or math.max(1, (NPC.GetMinDamage(hero) or 0) + (NPC.GetBonusDamage(hero) or 0))
			local hp = Entity.GetHealth(n)
			local frac = hp / math.max(1, Entity.GetMaxHealth(n))
			if hp > 0 and (hp <= dmg * 1.6 or (frac <= 0.16 and hp <= dmg * 4))
				and not NPC.HasState(n, st.MODIFIER_STATE_INVULNERABLE)
				and not (st.MODIFIER_STATE_ATTACK_IMMUNE and NPC.HasState(n, st.MODIFIER_STATE_ATTACK_IMMUNE))
				and not NPC.HasState(n, st.MODIFIER_STATE_OUT_OF_GAME)
				and clear_line(pos, Vector(u.x, u.y, u.z or pos.z)) then
				local cost = hp / dmg + frac
				if not rank or cost < rank then best, rank = u, cost end
			end
		end
	end
	return best
end

local function target_in_range(hero, units, hx, hy, range, z, no_box)
	if not PILOT.loaded(hero) then return end
	local t = now()
	local tm = PILOT.team(hero, hx, hy, t)
	local preferred = not fight.brawl and #tm.list > 0 and TEAM.priority_target(units)
	local ranged = NPC.IsRanged(hero)
	local origin = z and Vector(hx, hy, z) or nil
	local boss_on, has_real = wants("DefeatBoss"), false
	for _, u in ipairs(units) do
		if not u.decoy and PILOT.visible(u) then
			has_real = true
			if u.big and spot.is_boss_unit(u.name, u.npc) then boss_on = true break end
		end
	end
	local box_ok, box = false, nil
	if has_real and not fight.brawl and not no_box and not run.survive_boss then
		for _, u in ipairs(units) do
			if u.decoy and (u.name or ""):find("summon_box", 1, true) and (not box or (run.coffin_tgt and u.npc == run.coffin_tgt.npc)) then box = u end
		end
		if box then
			local hpf = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
			local clowns, close = 0, false
			for _, u in ipairs(units) do
				if (u.name or ""):find("box_clown", 1, true) then clowns = clowns + 1 end
				if not u.decoy and not u.ranged and fight.dist(hx, hy, u.x, u.y) < (u.reach or 150) + 95 then close = true end
			end
			box_ok = not close and hpf >= 0.45 and not PILOT.yielding(t)
				and t >= (run.boss_block_until or 0) and not spot.is_bad_target(box.npc, t)
				and PILOT.coffin_ok(hero, hx, hy, box, units, t)
			run.jl("j_box", 2, string.format("hp %.0f d %.0f clowns %d me %.2f ok %s", box.hp or 0, fight.dist(hx, hy, box.x, box.y), clowns, hpf, tostring(box_ok)))
		end
	end
	local best, best_score
	for _, u in ipairs(units) do
		local dx, dy = hx - u.x, hy - u.y
		local lim = range + (u.hull or 24)
		local d2 = dx * dx + dy * dy
		if d2 <= lim * lim and not (has_real and u.decoy and not (box_ok and u == box)) and PILOT.visible(u) then
			local d = math.sqrt(d2)
			local dps, reach, support = PILOT.pressure(tm, u, d, t)
			local score = PILOT.rank(tm, u, d, dps, reach, support, t, boss_on)
			if preferred == u then score = score + 0.18 end
			if box_ok and u == box then score = 1e9 end
			if u.name == "npc_dota_creature_bonus_chicken" and ui.chicken and ui.chicken:Get() and not (fight.brawl or boss_on or run.survive_boss)
				and Entity.GetHealth(hero) >= 0.55 * Entity.GetMaxHealth(hero) then score = 1e8 end
			if not best or score > best_score then
				local los = not origin or d <= 185 or clear_line(origin, Vector(u.x, u.y, u.z or z))
				if not los then score = score * 0.65 end
				if (ranged or los) and (not best or score > best_score) then best, best_score = u, score end
			end
		end
	end
	return best
end

local function stuck_cost(hx, hy, x, y, now_t)
	local dirs = run.stuck_dirs
	if not dirs then return 0 end
	local a, t, c = math.atan(y - hy, x - hx), now_t or now(), 0
	for _, d in ipairs(dirs) do
		if t < d.until_t and math.abs(math.atan(math.sin(a - d.a), math.cos(a - d.a))) < math.rad(45) then c = c + (d.penalty or 4) end
	end
	return c
end

local function best_spot(hx, hy, z, units, margin, goal, pull, ally, recovering)
	local t = now()
	local pushing = goal ~= nil and (pull or 0) >= 0.8
	local unknown_pen = pushing and 0.08 or 0.6
	local has_goal = goal ~= nil
	local gx, gy = has_goal and goal.x or 0, has_goal and goal.y or 0
	local gscale = has_goal and ((pull or 0) / 150) or 0
	local near_u = units
	if #units > 16 then
		near_u = {}
		local lim2 = 1650 * 1650
		for i = 1, #units do
			local u = units[i]
			local ux, uy = u.x - hx, u.y - hy
			if ux * ux + uy * uy <= lim2 then near_u[#near_u + 1] = u end
		end
	end
	local cx, cy, cw = 0, 0, 0
	for i = 1, #near_u do
		local u = near_u[i]
		local th = u.threat or 0
		local ux, uy = u.x - hx, u.y - hy
		if th > 0 and ux * ux + uy * uy < 810000 then
			cx, cy, cw = cx + u.x * th, cy + u.y * th, cw + th
		end
	end
	if cw > 0 then cx, cy = cx / cw, cy / cw end
	local hug_k = cw > 0 and (pushing and 0.7 or 1.2) or 0.3
	local here_ad = ally and fight.dist(hx, hy, ally.x, ally.y) or 0
	local use_ally = ally ~= nil and here_ad > 500
	local here_td = cw > 0 and fight.dist(hx, hy, cx, cy) or 0
	local n_ring = #RING
	local rcos, rsin = RING.cos, RING.sin
	local lanes, lane_sum = {}, 0
	for i = 1, n_ring do
		lanes[i] = lane_cost(hx, hy, z, RING[i], near_u, pushing, rcos[i], rsin[i], t)
		lane_sum = lane_sum + lanes[i]
	end
	local shape = run.party_t == t and not recovering and not pushing and run.party_shape or nil
	if shape and cw > 0 and shape.my_role == "TANK_AURA" then shape = nil end
	local LANE = 0.25
	local here_gc = has_goal and (gscale * fight.dist(hx, hy, gx, gy)) or 0
	local here = spot_cost(hx, hy, near_u, margin, nil, 0, 0) + LANE * lane_sum / n_ring + here_gc + closed_cost(hx, hy, z, pushing, t)
		+ hug_k * hug_cost(hx, hy, z, t) + (shape and TEAM.formation_cost(shape, hx, hy) * 0.6 or 0)
	local best_x, best_y, best_c = hx, hy, here
	local move_x, move_y, move_c
	local mv_prev = run.mv
	local mv_a = (mv_prev and (t - (mv_prev.t or 0)) < 1.6) and mv_prev.a or nil
	local alt_x, alt_y, alt_c
	local radii = {170, 340, 520}
	for i = 1, n_ring do
		local ca, sa = rcos[i], rsin[i]
		local lcost = LANE * lanes[i]
		local ray_a = RING[i]
		local mom_pen = 0
		if mv_a then
			local da = math.abs(math.atan(math.sin(ray_a - mv_a), math.cos(ray_a - mv_a)))
			if da < 1.05 then mom_pen = -0.55 elseif da > 2.15 then mom_pen = 0.70 end
		end
		local px, py = hx, hy
		for ri = 1, 3 do
			local r = radii[ri]
			local x, y = hx + ca * r, hy + sa * r
			if not walkable(x, y, z, px, py, t) then break end
			px, py = x, y
			local gc = has_goal and (gscale * fight.dist(x, y, gx, gy)) or 0
			local stuck = stuck_cost(hx, hy, x, y, t)
			local dir_bias = (not pushing) and (mom_pen * 0.45) or 0
			local c = spot_cost(x, y, near_u, margin, nil, 0, 0) + r / 600 + lcost + gc + stuck
				+ closed_cost(x, y, z, pushing, t) + (known_ground(x, y) and 0 or unknown_pen)
				+ hug_k * hug_cost(x, y, z, t) + (shape and TEAM.formation_cost(shape, x, y) * 0.6 or 0) + dir_bias
			if use_ally then
				local ab = 0.9 * math.min(0, fight.dist(x, y, ally.x, ally.y) - here_ad) / 520
				if ab < 0 and not (cw > 0 and fight.dist(x, y, cx, cy) < here_td - 15) then c = c + ab end
			end
			if c < best_c then best_x, best_y, best_c = x, y, c end
			local mc = c - dir_bias + mom_pen - (ri >= 2 and 0.22 or 0)
			if not move_c or mc < move_c then move_x, move_y, move_c = x, y, mc end
			if recovering and stuck == 0 and (not alt_c or c < alt_c) then alt_x, alt_y, alt_c = x, y, c end
		end
	end
	if alt_c and alt_c <= here + 3 then return alt_x, alt_y, here, alt_c, alt_x, alt_y end
	local spot = run.spot
	if spot and t < spot.until_t and fight.dist(hx, hy, spot.x, spot.y) > 60 and walkable(spot.x, spot.y, z, hx, hy, t) then
		local pulls_back = has_goal and (pull or 0) >= 2.2
			and fight.dist(spot.x, spot.y, gx, gy) > fight.dist(hx, hy, gx, gy) + 40
		if not pulls_back then
			local a = math.atan(spot.y - hy, spot.x - hx)
			local gc = has_goal and (gscale * fight.dist(spot.x, spot.y, gx, gy)) or 0
			local c = spot_cost(spot.x, spot.y, near_u, margin, nil, 0, 0) + LANE * lane_cost(hx, hy, z, a, near_u, pushing, nil, nil, t) + gc
				+ stuck_cost(hx, hy, spot.x, spot.y, t) + closed_cost(spot.x, spot.y, z, pushing, t)
				+ hug_k * hug_cost(spot.x, spot.y, z, t) + (shape and TEAM.formation_cost(shape, spot.x, spot.y) * 0.6 or 0)
			if use_ally then
				local ab = 0.9 * math.min(0, fight.dist(spot.x, spot.y, ally.x, ally.y) - here_ad) / 520
				if ab < 0 and not (cw > 0 and fight.dist(spot.x, spot.y, cx, cy) < here_td - 15) then c = c + ab end
			end
			if c <= best_c + 0.25 then best_x, best_y, best_c = spot.x, spot.y, c end
		end
	end
	return best_x, best_y, here, best_c, move_x, move_y
end

local function boss_dump(hero)
	local t = now()
	local kind = run.encounter or "boss"
	local key = tostring(kind)
	if run.bdump_enc == key and not (ui.debug and ui.debug:Get()) then return end
	if run.bdump_enc == key and t < (run.bdump_next or 0) then return end
	run.bdump_enc = key
	run.bdump_next = t + 5
	local pos = Entity.GetAbsOrigin(hero)
	Log.Write(string.format("[bdump] %s pos=(%.0f,%.0f,%.0f)", tostring(kind), pos.x, pos.y, pos.z or 0))
	local n_ent = 0
	for _, e in ipairs(fight.entities()) do
		if e ~= hero then
			local ok_o, o = pcall(Entity.GetAbsOrigin, e)
			if ok_o and o then
				local d = (o - pos):Length2D()
				if d <= 2600 then
					local cn = "?"
					local ok_cn, cnv = pcall(Entity.GetClassName, e)
					if ok_cn and cnv then cn = cnv end
					local un = ""
					local ok_n, unv = pcall(NPC.GetUnitName, e)
					if ok_n and unv then un = unv end
					local mods = {}
					local ok_ms, ms = pcall(NPC.GetModifiers, e)
					if ok_ms and ms then
						for _, m in ipairs(ms) do
							local ok_mn, mn = pcall(Modifier.GetName, m)
							if ok_mn and mn and mn ~= "" then mods[#mods + 1] = mn end
						end
					end
					Log.Write(string.format("[bdump] %s d=%.0f pos=(%.0f,%.0f) unit=%s mods=%s",
						tostring(cn), d, o.x, o.y, tostring(un), table.concat(mods, ",")))
					n_ent = n_ent + 1
					if n_ent >= 70 then break end
				end
			end
		end
	end
	Log.Write(string.format("[bdump] end of %s survey (%d entities)", tostring(kind), n_ent))
end

local function ally_anchor(hero, hx, hy)
	local t = now()
	local c = run.ally_c
	if c and t >= c.t and t - c.t < 0.25 then return c.p, c.near end
	local sx, sy, n, near = 0, 0, 0, math.huge
	for _, u in ipairs(fight.heroes()) do
		if u ~= hero and Entity.IsAlive(u) and NPC.IsHero(u) and not NPC.IsIllusion(u) and Entity.IsSameTeam(hero, u) then
			local p = Entity.GetAbsOrigin(u)
			local du = fight.dist(hx, hy, p.x, p.y)
			if du < 2500 then sx, sy, n = sx + p.x, sy + p.y, n + 1 end
			if du < near then near = du end
		end
	end
	local p = n > 0 and {x = sx / n, y = sy / n} or nil
	run.ally_c = {t = t, p = p, near = near}
	return p, near
end

PILOT = {
	stat = {}, stat_n = 0, ELITE = "modifier_dark_carnival_elite_",
	BLINK_ITEMS = {item_blink = true, item_arcane_blink = true, item_swift_blink = true, item_overwhelming_blink = true},
	BLINK_SPELLS = {antimage_blink = true, queenofpain_blink = true, faceless_void_time_walk = true, void_spirit_astral_step = true, morphling_waveform = true},
	spell_ok = function() return true end,
}

function PILOT.unit_stat(npc, t)
	local key = Entity.GetIndex(npc)
	local s = PILOT.stat[key]
	if s and s.npc == npc and t >= s.at and t < s.until_t then return s end
	if PILOT.stat_n > 400 then PILOT.stat, PILOT.stat_n = {}, 0 end
	local lo = NPC.GetTrueDamage(npc) or 0
	local hi = NPC.GetTrueMaximumDamage(npc) or lo
	local ok_a, aps = pcall(NPC.GetAttacksPerSecond, npc)
	aps = (ok_a and type(aps) == "number" and aps > 0) and aps or 0.6
	local ok_p, ap = pcall(NPC.GetAttackAnimPoint, npc)
	local elite = false
	for _, m in ipairs(NPC.GetModifiers(npc) or {}) do
		local nm = Modifier.GetName(m) or ""
		if nm:sub(1, #PILOT.ELITE) == PILOT.ELITE then elite = true break end
	end
	if not PILOT.stat[key] then PILOT.stat_n = PILOT.stat_n + 1 end
	s = {
		npc = npc, dmg = (lo + hi) * 0.5, aps = aps, ap = (ok_p and type(ap) == "number") and ap or 0.4,
		rng = (NPC.GetAttackRange(npc) or 150) + (NPC.GetAttackRangeBonus(npc) or 0),
		ms = math.max(150, NPC.GetMoveSpeed(npc) or 300), elite = elite, at = t, until_t = t + 0.75,
	}
	PILOT.stat[key] = s
	return s
end

function PILOT.loaded(hero)
	return Engine.IsInGame() and Engine.GetLevelNameShort() == "camp" and hero and Entities.Contains(hero)
end

function PILOT.visible(u)
	return u.visible ~= false and u.npc and Entities.Contains(u.npc) and Entity.IsAlive(u.npc)
end

function PILOT.attack_target(npc)
	if not NPC.GetAttackTarget then return end
	local ok, target = pcall(NPC.GetAttackTarget, npc)
	if ok and target and Entities.Contains(target) and Entity.IsEntity(target) then return target end
end

function PILOT.team(hero, hx, hy, t)
	if not PILOT.loaded(hero) then return {list = {}, dps = 0} end
	local tm = PILOT.team_c
	if tm and not fight.brawl and tm.hero == hero and t >= tm.at and t < tm.until_t then
		local valid = true
		for _, a in ipairs(tm.list) do
			if not Entities.Contains(a.npc) or not Entity.IsAlive(a.npc) or not NPC.IsAttacking(a.npc)
				or a.target ~= PILOT.attack_target(a.npc) then valid = false break end
		end
		if valid then
			return tm
		end
	end
	local me = PILOT.unit_stat(hero, t)
	tm = {hero = hero, list = {}, dps = 0, at = t, until_t = t + 0.25,
		hull = NPC.GetHullRadius(hero) or 24, arm = NPC.GetArmorDamageMultiplier(hero) or 1,
		hit = math.max(1, me.dmg), aps = me.aps, rng = me.rng, ms = me.ms, cap = (Entity.GetMaxHealth(hero) or 4000) * 0.25}
	if fight.brawl then return tm end
	local ok_r, allies = pcall(Heroes.InRadius, Vector(hx, hy, 0), 1200, Entity.GetTeamNum(hero), Enum.TeamType.TEAM_FRIEND, true, true)
	if ok_r and type(allies) == "table" then
		for _, a in ipairs(allies) do
			if a ~= hero and Entities.Contains(a) and Entity.IsAlive(a) and not Entity.IsDormant(a)
				and not NPC.IsIllusion(a) and NPC.IsAttacking(a) then
				local pos, s = Entity.GetAbsOrigin(a), PILOT.unit_stat(a, t)
				local dps = math.max(0, s.dmg * s.aps)
				tm.list[#tm.list + 1] = {npc = a, target = PILOT.attack_target(a), x = pos.x, y = pos.y,
					hull = NPC.GetHullRadius(a) or 24, rng = s.rng, dps = dps}
				tm.dps = tm.dps + dps
			end
		end
	end
	PILOT.team_c = tm
	return tm
end

function PILOT.share(tm, u, s, my_gap)
	if #tm.list == 0 then return 1, 0 end
	local target = PILOT.attack_target(u.npc)
	local share, support = 1, 0
	local mine = 1 / (1 + math.max(0, my_gap) / 150)
	local sum = mine
	for _, a in ipairs(tm.list) do
		local gap = fight.dist(a.x, a.y, u.x, u.y) - (u.hull or 24) - a.hull
		local helping = gap <= a.rng and (not a.target or a.target == u.npc)
		if helping then support = support + a.dps * (a.target and 0.65 or 0.3) end
		if gap <= s.rng then
			if target == a.npc then
				share = 0.55
			elseif not target then
				sum = sum + 1
			end
		end
	end
	if not target then
		share = math.max(0.3, mine / sum)
	end
	return share, support
end

function PILOT.pressure(tm, u, d, t)
	local s = PILOT.unit_stat(u.npc, t)
	local gap = d - s.rng - (u.hull or 24) - tm.hull
	local reach = math.max(0, gap) / s.ms
	local share, support = PILOT.share(tm, u, s, gap)
	local dps = math.min(s.dmg * s.aps * tm.arm * (s.elite and 1.35 or 1) * share, (tm.cap or 1000))
	if reach + math.min(s.ap, 1) > 1.5 then dps = 0 end
	return dps, reach, support
end

function PILOT.egg_guard(hero, t)
	local g = run.egg_g
	if g and g.t == t then return g.on end
	local on = false
	if hp_frac(hero) < 0.39 then
		local p = Entity.GetAbsOrigin(hero)
		for _, e in ipairs(fight.enemies(hero, p, 770)) do
			if not (e.decoy or e.prio_destroy) and e.visible ~= false and not (e.name or ""):find("broodmother_egg", 1, true)
				and (e.x - p.x) ^ 2 + (e.y - p.y) ^ 2 < (e.big and 770 or 585) ^ 2 then on = true break end
		end
	end
	run.egg_g = {t = t, on = on}
	return on
end

function PILOT.room_prio(tm, u, d, t, priority)
	local nm = u.name or ""
	local hero = tm.hero
	local sw = run.swing
	local cur = (sw and sw.target == u.npc) or run.focus == u.npc
	local inside = d <= (tm.rng or 150) + (u.hull or 24) + (tm.hull or 24) - 8
	if nm == "npc_dota_pugna_nether_ward" or nm:find("warcry_orbit_shield", 1, true) then
		return priority + (inside and 0.4 or 0) + (cur and 0.3 or 0) - math.min(8, u.hp or 0) * 0.02
	end
	if nm:find("ice_spire", 1, true) then
		local mx = math.max(1, Entity.GetMaxHealth(u.npc) or 1)
		return priority + (1 - math.min(mx, u.hp or mx) / mx) * 0.6 + (cur and 0.3 or 0)
	end
	if not hero then return priority end
	if nm:find("broodmother_egg", 1, true) and ui.ported_extra:Get() and PILOT.egg_guard(hero, t) then
		if run.focus == u.npc then run.focus = nil end
		return -1
	end
	if priority < 3.5 and not u.prio_destroy and not u.decoy and NPC.HasModifier(hero, "modifier_item_dark_carnival_relic_mark")
		and NPC.HasModifier(u.npc, "modifier_item_dark_carnival_relic_mark_debuff") and d - (tm.rng or 150) - (u.hull or 24) <= 240 then
		return 3.5
	end
	return priority
end

function PILOT.rank(tm, u, d, dps, reach, support, t, boss_on)
	local mult = math.max(0.1, NPC.GetArmorDamageMultiplier(u.npc) or 1)
	local hp = u.hp or Entity.GetHealth(u.npc) or 0
	local own = tm.hit * tm.aps
	local extra = math.min(support, own * 0.15)
	local ttk = math.max(tm.hit, hp / mult) / (own + extra)
	local value = (1 + dps / (1 + reach)) / (ttk * (1 + d / 3000))
	if dps > 0 and reach == 0 and NPC.IsAttacking(u.npc) then
		local target = PILOT.attack_target(u.npc)
		if not target or target == tm.hero then value = value * (target and 1.4 or 1.25) end
	end
	if u.caster or u.ranged then value = value * 1.12 end
	if u.npc == run.focus then value = value * 1.18 end
	local priority = u.prio_destroy and 4 or u.hero and 3 or u.big and spot.is_boss_unit(u.name, u.npc) and 2 or u.big and boss_on and 1 or (u.name or ""):find("pie_catapult", 1, true) and 2 or (u.name or ""):find("death_prophet", 1, true) and 2 or 0
	priority = PILOT.room_prio(tm, u, d, t, priority)
	return priority + value / (1 + value), ttk
end

function PILOT.coffin_ok(hero, hx, hy, box, units, t)
	if not box or not ui.save_coffins or not ui.save_coffins:Get() then return false end
	if not box.npc or not Entities.Contains(box.npc) or not Entity.IsAlive(box.npc) then return false end
	local d = fight.dist(hx, hy, box.x, box.y)
	if d > 1200 then return false end
	local bn = spot.boss
	for _, u in ipairs(units or {}) do
		if u.big and u.npc and spot.is_boss_unit(u.name, u.npc) then bn = u.npc break end
	end
	local bf = 1
	if bn and Entities.Contains(bn) and Entity.IsAlive(bn) then
		bf = (Entity.GetHealth(bn) or 0) / math.max(1, Entity.GetMaxHealth(bn) or 1)
		if bf <= 0.5 then return false end
	end
	local hp = Entity.GetHealth(box.npc) or box.hp or 0
	local me = PILOT.unit_stat(hero, t)
	local rate = me.dmg * me.aps * math.max(0.1, NPC.GetArmorDamageMultiplier(box.npc) or 1) * 0.85
	local ch = run.coffin_hp
	if not ch or ch.npc ~= box.npc or t - ch.t > 4 or t < ch.t then
		run.coffin_hp = {npc = box.npc, hp = hp, t = t}
	elseif t - ch.t >= 0.5 then
		ch.rate = ch.hp > hp and (ch.hp - hp) / (t - ch.t) or nil
		ch.hp, ch.t = hp, t
	end
	if run.coffin_hp.rate then rate = math.max(rate, run.coffin_hp.rate) end
	local walk = math.max(0, d - 250) / math.max(150, NPC.GetMoveSpeed(hero) or 300)
	local secs = hp / math.max(1, rate) + walk
	local ok = secs <= 8
	run.jl("j_coffin", 2, string.format("hp %.0f d %.0f boss %.2f rate %.0f t %.1f ok %s", hp, d, bf, rate, secs, tostring(ok)))
	return ok
end

function PILOT.yielding(t)
	return t < (shared.dodge_until or 0) or t < (shared.cog_until or 0)
end

function spot.boss_orbit_spot(b, hx, hy, z, units, buffer, range, ranged, t, ready)
	if not Engine.IsInGame() or Engine.GetLevelNameShort() ~= "camp" or not b or not b.npc
		or not Entities.Contains(b.npc) or not Entity.IsEntity(b.npc) or not fight.hittable(b.npc) then return end
	local cog = (b.name or ""):find("cogliacci", 1, true) ~= nil
	local state = run.boss_orbit
	if state and state.npc == b.npc and t >= state.t and t - state.t < (ready and 0.45 or 0.16) then
		return nil, nil, not ready
	end
	local dir = state and state.npc == b.npc and state.dir or 1
	local reach = range + (b.hull or 24)
	local radius = math.min(reach - 12, ranged and range * 0.94 or range + 10)
	if radius < 60 then return end
	local dx, dy = hx - b.x, hy - b.y
	local dist = math.sqrt(dx * dx + dy * dy)
	if not ranged then radius = math.max(radius, math.min(dist, reach)) end
	local fx, fy = 0, 0
	local ok, rot = pcall(Entity.GetRotation, b.npc)
	if ok and rot then
		local valid, v = pcall(rot.GetForward, rot)
		if valid and v then
			local len = math.sqrt(v.x * v.x + v.y * v.y)
			if len > 0.001 then fx, fy = v.x / len, v.y / len end
		end
	end
	local bx, by = b.x, b.y
	if ranged and not b.ranged and fight.motion then
		local _, _, vx, vy = fight.motion(b.npc, nil, t)
		bx, by = bx + (vx or 0) * 0.45, by + (vy or 0) * 0.45
	end
	local close = ranged and (cog or not b.ranged) and math.min(dist, fight.dist(hx, hy, bx, by))
		< (cog and radius * 0.72 or math.min(radius - 35, math.max(330, b.reach or 0)))
	local front = dx * fx + dy * fy > 0.57 * dist
	if ready and not close and (ranged or not front or cog) then return end
	if ready and close and ranged and not cog then
		local me = Heroes.GetLocal()
		local mh = me and Entity.GetMaxHealth(me) or 0
		if mh > 0 and (Entity.GetHealth(me) or 0) / mh >= 0.5 then return end
	end
	local ring = spot.active and spot.best and ui.spotlight and ui.spotlight:Get()
	if ranged and not close and not front and dist <= reach and not (ring and not spot.point_inside(hx, hy, 35))
		and not (cog and spot.in_hook({x = hx, y = hy}, t, 40)) and not (shared.danger_at and (shared.danger_at(hx, hy) or 0) > 0) then
		return nil, nil, not ready
	end
	local function score(x, y)
		local d = fight.dist(x, y, b.x, b.y)
		local dot = ((x - b.x) * fx + (y - b.y) * fy) / math.max(1, d)
		local gap = math.min(d, fight.dist(x, y, bx, by))
		return spot_cost(x, y, units, (buffer or 0) * 0.65, nil, 0, 0)
			+ math.abs(radius - d) / 180 + math.max(0, radius - gap - 35) / 65
			+ (ranged and 1.8 or 3.4) * math.max(0, dot - 0.57) / 0.43
			- (dot < -0.34 and 0.6 or 0)
	end
	local angle = math.atan(dy, dx)
	local best, ox, oy, side = score(hx, hy)
	for _, turn in ipairs({0.55, -0.55, 0.95, -0.95, 0.30, -0.30, 1.35, -1.35, 0}) do
		local a = angle + turn * dir
		local sx, sy = radius * math.cos(a) - dx, radius * math.sin(a) - dy
		local step = math.sqrt(sx * sx + sy * sy)
		if step >= 70 then
			local k = math.min(1, (close and 380 or 280) / step)
			local x, y = hx + sx * k, hy + sy * k
			local safe = not cog or (not spot.in_hook({x = x, y = y}, t, 40)
				and fight.dist(x, y, b.x, b.y) >= math.min(dist, radius) * 0.84)
			if safe and (not ring or spot.point_inside(x, y, 35)) and walkable(x, y, z, hx, hy, t) then
				local cost = score(x, y) + stuck_cost(hx, hy, x, y, t)
				if cog then
					cost = cost + 0.32 + step / 1800
				elseif turn > 0 then cost = cost - 0.2 end
				if cost < best then
					best, ox, oy, side = cost, x, y, turn < 0 and -dir or dir
				end
			end
		end
	end
	if ox then run.boss_orbit = {npc = b.npc, dir = side, t = t} end
	return ox, oy
end

local function combat_step(hero, units, goal, pull, anchor, goal_final, exit_rush, door_left, retreat_hint)
	if not PILOT.loaded(hero) or not Entity.IsAlive(hero) then return true end
	local t = now()
	if PILOT.yielding(t) or t < (run.next_order or 0) then return true end
	local after_dodge = run.task == "dodge_ext" or run.task == "dodge_manual" or run.task == "dodge"
	local valid
	for i, u in ipairs(units) do
		local ok, present = false, false
		if u.npc then ok, present = pcall(Entities.Contains, u.npc) end
		if not ok or not present then
			valid = valid or {table.unpack(units, 1, i - 1)}
		elseif valid then
			valid[#valid + 1] = u
		end
	end
	units = valid or units
	if #units == 0 then return false end
	local pos = Entity.GetAbsOrigin(hero)
	local enc_b = (run.encounter or ""):lower()
	if (ui.debug and ui.debug:Get()) then
		if enc_b:find("boss", 1, true) or enc_b:find("king", 1, true) or enc_b:find("ringmaster", 1, true)
			or enc_b:find("cogliacci", 1, true) or enc_b:find("puppet", 1, true)
			or wants("DefeatBoss") or (spot.boss ~= nil) then
			boss_dump(hero)
		end
	end
	local hx, hy = pos.x, pos.y
	if not exit_rush and spot.active and spot.best and ui.spotlight and ui.spotlight:Get()
		and not spot.point_inside(hx, hy, 40) then
		local sl = spot.best
		local sm = run.spot_mv
		local px, py = hx, hy
		if sm and t < (sm.rot_until or 0) then
			local ra = math.atan(hy - sl.y, hx - sl.x) + sm.rot * math.pi / 2
			px, py = sl.x + math.cos(ra) * sl.r * 0.5, sl.y + math.sin(ra) * sl.r * 0.5
		end
		local dest = spot.safe_point_in(sl, px, py, pos.z, t)
		if sm and t - sm.t > 2 then
			sm.x, sm.y, sm.t = hx, hy, t
		elseif sm and t - sm.t >= 0.8 then
			if fight.dist(hx, hy, sm.x, sm.y) < 60 and t >= (sm.rot_until or 0) then
				sm.rot = (sm.rot or 0) % 3 + 1
				sm.rot_until = t + 2
				log("spotlight stuck, rotating", tostring(sm.rot), string.format("me %.0f,%.0f d %.0f r %.0f", hx, hy, fight.dist(hx, hy, sl.x, sl.y), sl.r or 0))
			end
			sm.x, sm.y, sm.t = hx, hy, t
		elseif not sm then
			run.spot_mv = {x = hx, y = hy, t = t, rot = 0}
		end
		if dest and (dest - pos):Length2D() > 55 then
			run.jl("j_spot", 1.0, string.format("me %.0f,%.0f d %.0f r %.0f", hx, hy, fight.dist(hx, hy, sl.x, sl.y), sl.r or 0))
			set_task("spotlight_in")
			run.swing = nil
			run.spot = nil
			local dv = Vector(dest.x, dest.y, pos.z)
			order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, dv)
			run.last_move = {pos = dv, attack = false, until_t = t + 1}
			return true
		end
	end
	local hp = hp_frac(hero)
	local ranged = NPC.IsRanged(hero)
	local careful = DC_COMBAT.careful() == true
	run.standoff = ranged
	local range = (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus(hero) or 0) + (NPC.GetHullRadius(hero) or 24)
	size_up(units, hero)
	local ally = ally_anchor(hero, hx, hy)
	run.party_shape, run.party_t = nil, t
	if ally and not fight.brawl and not exit_rush and not spot.active and hp > 0.4 then
		run.party_shape = TEAM.formation(hero, units)
	end
	local ally_a = ally and fight.dist(hx, hy, ally.x, ally.y) > 500 and math.atan(ally.y - hy, ally.x - hx) or nil
	local cur_tk = run.task
	if exit_rush then
		set_task("backstage")
	elseif goal then
		if cur_tk ~= "evade" and cur_tk ~= "breakout" and cur_tk ~= "kite" and cur_tk ~= "cornered" then
			set_task("to_exit")
		end
	elseif (cur_tk ~= "boss" and cur_tk ~= "breakout" and cur_tk ~= "evade" and cur_tk ~= "kite" and cur_tk ~= "retreat" and cur_tk ~= "cornered" and cur_tk ~= "approach" and cur_tk ~= "hold" and cur_tk ~= "pickup" and cur_tk ~= "reposition")
		or ((cur_tk == "kite" or cur_tk == "evade" or cur_tk == "retreat" or cur_tk == "breakout") and NPC.IsAttacking(hero)) then
		set_task("fight")
	end
	local steer_goal = goal or (anchor and (pull or 0) >= 0.75 and anchor) or nil
	if steer_goal then shared.goal = {x = steer_goal.x, y = steer_goal.y, until_t = t + 2} end
	if not goal then run.goal_stuck = nil end

	local mv = run.mv
	if after_dodge then run.mv, mv = nil, nil elseif plates.recheck_escape(hero, hx, hy, t) then mv = nil end
	if mv and t - mv.t > 0.65 then
		if fight.dist(hx, hy, mv.x, mv.y) < 45 and (ext.foreign_t or -99) < mv.t and not hero_restricted(hero) and not NPC.HasModifier(hero, "modifier_axe_berserkers_call") and not NPC.HasModifier(hero, "modifier_legion_commander_duel") and not (run.last_cast_t and run.last_cast_t > mv.t and run.last_cast_t <= t) then
			local cx, cy = hx + math.cos(mv.a) * 90, hy + math.sin(mv.a) * 90
			local bodies = false
			for _, u in ipairs(units) do
				if fight.dist(cx, cy, u.x, u.y) < 160 then bodies = true break end
			end
			local dirs = {}
			for _, d in ipairs(run.stuck_dirs or {}) do
				if t < d.until_t then dirs[#dirs + 1] = d end
			end
			dirs[#dirs + 1] = {a = mv.a, until_t = t + (bodies and 2.5 or 6)}
			run.stuck_dirs = dirs
			local walls = {}
			for _, w in ipairs(run.walls or {}) do
				if t < w.until_t and #walls < 80 then walls[#walls + 1] = w end
			end
			local keep = t + (bodies and 10 or 45)
			walls[#walls + 1] = {x = cx, y = cy, until_t = keep}
			if not bodies then
				learn_wall_cell(cx, cy, 35)
				learn_wall_cell(hx + math.cos(mv.a + 0.52) * 85, hy + math.sin(mv.a + 0.52) * 85, 30)
				learn_wall_cell(hx + math.cos(mv.a - 0.52) * 85, hy + math.sin(mv.a - 0.52) * 85, 30)
			else
				run.body_trapped_until = t + 2.0
				run.body_trapped_pos = {x = hx, y = hy}
			end
			run.walls = walls
			run.spot = nil
			log("stuck going", string.format("%.0f%s", math.deg(mv.a), bodies and " (bodies)" or " (wall)"))
		end
		run.mv = nil
	end

	local target = (not (goal or exit_rush or fight.brawl or wants("DefeatBoss") or spot.active) and ui.ported_extra:Get() and ext.elite_finish(hero, units, pos, range))
		or target_in_range(hero, units, hx, hy, range, pos.z, goal or exit_rush)
	local boss_tgt, boss_chase, target_ir = nil, nil, target
	for _, u in ipairs(units) do
		if u.big and PILOT.visible(u) and spot.is_boss_unit(u.name, u.npc) then boss_tgt = u; break end
	end
	local cog_add
	run.coffin_tgt = nil
	for _, u in ipairs(units) do
		if u.decoy and (u.name or ""):find("summon_box", 1, true) and PILOT.visible(u) and t >= (run.boss_block_until or 0) and not spot.is_bad_target(u.npc, t) then
			local touch = false
			for _, m in ipairs(units) do
				if not m.decoy and not m.ranged and fight.dist(hx, hy, m.x, m.y) < (m.reach or 150) + 95 then touch = true break end
			end
			if not goal and not exit_rush and not run.survive_boss and hp >= 0.45 and not touch and not fight.brawl and not PILOT.yielding(t) and PILOT.coffin_ok(hero, hx, hy, u, units, t) then
				run.coffin_tgt = u
				if fight.dist(hx, hy, u.x, u.y) <= range + (u.hull or 24) then target, target_ir = u, u
				else target, boss_chase = nil, u end
				break
			end
		end
	end
	local cog = boss_tgt and (boss_tgt.name or ""):find("cogliacci", 1, true)
	if cog and not goal and not exit_rush and not run.survive_boss and t >= (run.cog_wheels_until or 0)
		and not run.coffin_tgt and not (target and target.prio_destroy) then
		local best = 0
		for _, u in ipairs(units) do
			if u ~= boss_tgt and not u.big and not u.decoy and PILOT.visible(u) and fight.hittable(u.npc) then
				local d = fight.dist(hx, hy, u.x, u.y)
				local hits = u.hits_to_kill or math.huge
				if d <= range + (u.hull or 24) and (hits <= 2 or (d < 300 and d <= (u.reach or 150) + 55))
					and (d <= 185 or clear_line(pos, Vector(u.x, u.y, u.z or pos.z))) then
					local score = (hits <= 2 and 2 or 0) + (u.threat or 0) + 1 / (1 + d)
					if score > best then target, target_ir, best, cog_add = u, u, score, true end
				end
			end
		end
		if best == 0 and hp >= 0.45 and fight.dist(hx, hy, boss_tgt.x, boss_tgt.y) <= range + (boss_tgt.hull or 24)
			and fight.hittable(boss_tgt.npc) and (ranged or clear_line(pos, Vector(boss_tgt.x, boss_tgt.y, boss_tgt.z or pos.z))) then
			target, target_ir = boss_tgt, boss_tgt
		end
	end
	if boss_tgt and target ~= boss_tgt and not run.coffin_tgt then
		local adds_in = 0
		if target and fight.dist(hx, hy, boss_tgt.x, boss_tgt.y) > range + (boss_tgt.hull or 24) + 400 then
			for _, u in ipairs(units) do
				if u ~= boss_tgt and not u.big and not u.decoy and PILOT.visible(u) and fight.dist(hx, hy, u.x, u.y) <= range + (u.hull or 24) then adds_in = adds_in + 1 end
			end
		end
		local why = (target and target.prio_destroy) and "prio" or cog_add and "add" or adds_in >= 3 and "adds" or goal and "goal" or exit_rush and "rush" or run.survive_boss and "survive"
			or hp < 0.45 and "hp" or not spot.is_reachable(pos, boss_tgt) and "unreach"
			or t < (run.boss_block_until or 0) and "block" or not PILOT.visible(boss_tgt) and "vis"
			or spot.is_bad_target(boss_tgt.npc, t) and "bad" or fight.dist(hx, hy, boss_tgt.x, boss_tgt.y) > 2400 and "far" or nil
		if not why then
			boss_chase = boss_tgt
			if target then
				run.jl("j_boss_pri", 2, string.format("%s over %s hp %.2f n %d", (NPC.GetUnitName(boss_tgt.npc) or "?"):gsub("^npc_dota_", ""),
					(NPC.GetUnitName(target.npc) or "?"):gsub("^npc_dota_", ""), hp, #units))
			end
			target = nil
		else
			run.jl("j_boss_gate", 2, why, string.format("hp %.2f n %d", hp, #units))
		end
	end
	local nearest = fight.nearest(hx, hy, units)
	if nearest and nearest.decoy and nearest ~= run.coffin_tgt then
		local real = {}
		for _, u in ipairs(units) do
			if not u.decoy or u == run.coffin_tgt then real[#real + 1] = u end
		end
		nearest = fight.nearest(hx, hy, real) or (fight.dist(hx, hy, nearest.x, nearest.y) <= 1200 and nearest or nil)
	end
	if not boss_chase and not boss_tgt and not ranged and not goal and not exit_rush and hp >= 0.45 and t >= (run.boss_block_until or 0)
		and not (target and (target.hero or (target.name or ""):find("pie_catapult", 1, true))) then
		for _, u in ipairs(units) do
			if (u.name or ""):find("pie_catapult", 1, true) and PILOT.visible(u) and spot.is_reachable(pos, u)
				and not spot.is_bad_target(u.npc, t) and fight.dist(hx, hy, u.x, u.y) <= 1400 then
				boss_chase, target = u, nil
				break
			end
		end
	end
	local focus = target or boss_chase or nearest
	local pf = not goal and not boss_chase and ext.formation_focus(hero, units, pos, hp, t, exit_rush, range)
	if pf then
		focus = pf
		if fight.dist(hx, hy, pf.x, pf.y) <= range + (pf.hull or 24) + 20 then target = pf elseif not target then nearest = pf end
	end
	run.focus = focus and focus.npc
	if focus and focus.npc ~= run.j_focus then
		run.j_focus = focus.npc
		run.j_focus_nm = (NPC.GetUnitName(focus.npc) or "?"):gsub("^npc_dota_", "")
		run.jl("j_target", 0.3, run.j_focus_nm, string.format("hp %.0f d %.0f n %d", Entity.GetHealth(focus.npc) or 0, fight.dist(hx, hy, focus.x, focus.y), #units),
			target and "in_range" or "nearest", exit_rush and "rush" or (goal and "to_exit" or "fight"))
	end
	if focus then run.last_move = run.last_move or {} run.last_move.attack_target = focus.npc end
	if sustain(hero) then return true end
	local close_melee = 0
	for _, u in ipairs(units) do
		if not u.ranged and fight.dist(hx, hy, u.x, u.y) < u.reach + 95 then close_melee = close_melee + u.threat end
	end
	if run.body_trapped_pos and fight.dist(hx, hy, run.body_trapped_pos.x, run.body_trapped_pos.y) > 80 then
		run.body_trapped_until, run.body_trapped_pos = nil, nil
	end
	local stuck_bodies = run.body_trapped_until ~= nil and t < run.body_trapped_until and close_melee >= 1.8
	local is_rooted = NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_ROOTED) == true
	local trapped = false
	local kiting_now = exit_rush or (hp < (careful and 0.72 or 0.64) and close_melee > 0) or close_melee > engage_limit(hero, hp) * (careful and 0.65 or 0.78) or t < (shared.kiting_until or 0)
	if kiting_now and not exit_rush and hp >= 0.35 and fight.aw_hold and fight.aw_hold(hero, units) and not (shared.danger_at and (shared.danger_at(hx, hy) or 0) > 0) then kiting_now = false end
	local cast_max_cp = exit_rush and 0.22 or ((kiting_now and close_melee >= 2.5 and hp < 0.50) and 0.28 or nil)
	local function attack_cast(cap)
		local mv = kiting_now or cap ~= nil
		return fight_step(hero, units, mv, true, {kiting = mv, max_cp = cap and math.min(cap, cast_max_cp or cap) or cast_max_cp, exit_rush = exit_rush, trapped = trapped, no_dash = trapped})
	end

	local spa, point = attack_interval(hero), attack_point(hero)
	local anim, swing = run.anim, run.swing
	local swinging = anim and t < anim.t + anim.point + 0.03
	if not swinging and type(ZHelpers) == "table" and type(ZHelpers.get_attack_phase_left_time) == "function" then
		local ok_zh, left = pcall(ZHelpers.get_attack_phase_left_time, hero)
		if ok_zh and type(left) == "number" and left > 0 and left < 1.5 then
			swinging = true
		end
	end
	local pending = swing and swing.in_range and (not anim or anim.t < swing.t) and t < swing.release
	local pending_attack = (swinging or pending) and hp > 0.2
	local ready = not anim or t >= anim.t + spa - 0.05

	local left = phase_left()
	local limit = engage_limit(hero, hp)
	local hlvl = NPC.GetCurrentLevel(hero) or 1
	local bold = careful and 0.98 or 1.24
	local has_sustain = (NPC.GetItem(hero, "item_bloodstone", true) ~= nil)
		or (NPC.GetItem(hero, "item_satanic", true) ~= nil)
		or (NPC.GetItem(hero, "item_voodoo_mask", true) ~= nil)
		or (NPC.GetItem(hero, "item_morbid_mask", true) ~= nil)
		or (NPC.GetItem(hero, "item_vladmir", true) ~= nil)
		or (NPC.GetItem(hero, "item_eternal_shroud", true) ~= nil)
		or (NPC.GetItem(hero, "item_crimson_guard", true) ~= nil)
	local boss_fight_mode = (wants("DefeatBoss") or spot.boss ~= nil or boss_tgt ~= nil) and not run.survive_boss and not exit_rush
	if boss_fight_mode then run.party_shape = nil end
	if boss_fight_mode and boss_tgt and not steer_goal then
		shared.goal = {x = boss_tgt.x, y = boss_tgt.y, until_t = t + 1.5}
	end
	local corridor_push = (not boss_fight_mode) and (left == nil) and (goal ~= nil) and hp >= (careful and 0.62 or 0)
	local melee_near, htk_sum, htk_n, close_big, creep_n = 0, 0, 0, 0, 0
	for _, u in ipairs(units) do
		local ud = fight.dist(hx, hy, u.x, u.y)
		if ud < 720 then
			if not u.ranged and ud < 640 then
				melee_near = melee_near + u.threat * (ud > 360 and 0.45 or 1.0)
			end
			if (u.big or u.hero) and ud < 460 then close_big = close_big + 1 end
			if not u.big and not u.hero then
				if ud < 560 then creep_n = creep_n + 1 end
				if u.hits_to_kill then
					htk_sum = htk_sum + math.min(u.hits_to_kill, 20)
					htk_n = htk_n + 1
				end
			end
		end
	end
	local avg_htk = htk_n > 0 and (htk_sum / htk_n) or 9
	local round_n = shared.round_num
	local early_stage = (round_n == nil) or (round_n <= 4)
	local pack_over = melee_near > limit * 2.05
		or (creep_n >= 9 and melee_near > limit * 1.35 and hp < 0.85)
	local easy_pack = (not boss_fight_mode) and close_big == 0 and hp >= (careful and 0.64 or 0.56) and not pack_over
		and (avg_htk <= (careful and 3.4 or 4.5) or (hlvl <= 10 and hp >= 0.62) or (corridor_push and hp >= 0.64 and avg_htk <= 6.5)
			or (early_stage and avg_htk <= 6.0 and creep_n >= 2))

	local buffer
	if ranged then
		if easy_pack then
			buffer = 22 + 95 * (1 - hp)
		elseif hp >= 0.72 then
			buffer = 38 + 160 * (1 - hp)
		else
			buffer = 60 + 220 * (1 - hp)
		end
	elseif hp < 0.3 then
		buffer = 140
	end
	if careful and buffer then buffer = buffer + 45 end
	if buffer and not fight.brawl and ui.exp_tactics and ui.exp_tactics:Get() then buffer = buffer * ext.diff_cfg().buffer end
	local adjacent = 0
	for _, u in ipairs(units) do
		if not u.ranged and fight.dist(hx, hy, u.x, u.y) < u.reach + 30 then adjacent = adjacent + u.threat end
	end
	local tank = not ranged and Entity.GetMaxHealth(hero) >= 1400
	local runs = not tank or hp < 0.35
	if not ranged and not tank and hp < 0.52 and not easy_pack and melee_near > limit * 1.8 * bold then
		buffer = math.max(buffer or 0, 85)
	end
	local late_crowd = (not boss_fight_mode) and (not easy_pack) and left ~= nil and left < 16
		and hp < (careful and 0.78 or 0.68) and melee_near > limit * (careful and 2.0 or 2.4) * bold
	local overwhelm = melee_near > limit * ((boss_fight_mode and (careful and 5.2 or 6.8)) or (careful and 3.6 or 4.6)) * bold
		and (hp < (careful and 0.78 or 0.72) or adjacent >= limit * 0.85)
	local evade = (runs and (overwhelm or late_crowd)) or run.survive_boss
	if evade then buffer = math.max(buffer or 0, 180 + 150 * (1 - hp)) end
	local pinched = (adjacent >= (careful and 1.4 or 1.6) and hp < (careful and 0.58 or 0.52)) or (adjacent >= (careful and 2.1 or 2.3) and hp < (careful and 0.78 or 0.72)) or (close_melee > limit * 1.05 and hp < 0.30)
	if pinched then
		buffer = math.max(buffer or 0, 235 + 165 * (1 - hp))
		shared.kiting_until = t + 0.5
	end
	if exit_rush and buffer then
		if hp < 0.30 then
			buffer = buffer * 1.15
		else
			buffer = buffer * (hp > 0.45 and 0.48 or 0.68)
		end
	elseif boss_fight_mode and buffer then
		buffer = buffer * ((hp < 0.45) and (careful and 0.85 or 0.75) or (careful and 0.78 or 0.55))
	elseif corridor_push and buffer and hp >= 0.58 then
		buffer = buffer * 0.65
	end
	local threatened = 0
	if buffer then
		for _, u in ipairs(units) do
			local d = fight.dist(hx, hy, u.x, u.y)
			local big_pad = (u.big and (boss_fight_mode and hp >= 0.40 and 20 or 80) or 0)
			if not u.ranged and d < u.reach + buffer + big_pad then
				threatened = threatened + u.threat
			elseif ranged and (u.caster or u.threat >= 2) and d < u.reach then
				threatened = threatened + u.threat * 0.5
			end
		end
	end
	local pump = (fight.brawl and hp >= 0.55)
		or (boss_fight_mode and hp >= (careful and 0.45 or 0.28)
			and (Entity.GetHealth(hero) or 0) > 1.6 * ((t - (run.burst_t or -99) < 10) and (run.burst_v or 0) or 0))
	local pump_target = target
	if pump_target and pump_target.decoy and boss_tgt and pump_target ~= run.coffin_tgt then pump_target = boss_tgt end
	local boss_near = false
	if ranged then
		for _, u in ipairs(units) do
			if u.big and not u.ranged and fight.dist(hx, hy, u.x, u.y) < u.reach + 20 then boss_near = true break end
		end
	end
	run.dbg = string.format("n %d tgt %s near %.0f threat %.1f %s pack %d htk %.1f %s", #units,
		target and NPC.GetUnitName(target.npc):gsub("^npc_dota_", "") or "-",
		nearest and fight.dist(hx, hy, nearest.x, nearest.y) or 0, threatened, ready and "R" or "-",
		creep_n, avg_htk, pack_over and "OVER" or (early_stage and "early" or "late"))

	local function move(x, y, label)
		set_task(label)
		run.swing = nil
		if NPC.IsStunned(hero) then return true end
		local a = math.atan(y - hy, x - hx)
		local mv = run.mv
		if not (mv and mv.a and math.abs(math.atan(math.sin(a - mv.a), math.cos(a - mv.a))) < math.rad(40)) then
			run.mv = {x = hx, y = hy, t = t, a = a}
		end
		run.mv.escape = (label == "retreat" or label == "evade" or label == "breakout") and hp <= 0.34 and (x - hx) ^ 2 + (y - hy) ^ 2 > 95 ^ 2
		run.spot = {x = x, y = y, until_t = t + 0.6}
		local dest = Vector(x, y, pos.z)
		if not plates.combat_move_active(hero, run.last_move, dest, t) then
			if order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, dest) ~= false then
				run.last_move = {pos = dest, attack = false, stamped = true, task = run.task, room = run.encounter, sent_t = t, until_t = t + 1, attack_target = focus and focus.npc}
			end
		end
		return true
	end

	local allow_mul = easy_pack and (careful and 1.25 or 1.55)
		or (boss_fight_mode and (careful and 2.0 or 3.0))
		or (hp >= (careful and 0.82 or 0.78) and (careful and 1.15 or 1.30))
		or (hp >= 0.45 and (careful and 0.92 or 1.04))
		or (careful and 0.78 or 0.92)
	if has_sustain and hp >= 0.42 then allow_mul = allow_mul + 0.22 end
	local allowance = limit * allow_mul * bold
	if t - (run.revived or -99) < 3 or evade then allowance = 0 end
	local blocked, ring_walls = 0, 0
	local close_u = {}
	for i = 1, #units do
		local u = units[i]
		local ux, uy = u.x - hx, u.y - hy
		local lim = 240 + (u.hull or 24)
		if ux * ux + uy * uy < lim * lim then close_u[#close_u + 1] = u end
	end
	local rcos, rsin = RING.cos, RING.sin
	for i = 1, #RING do
		local px, py = hx + rcos[i] * 150, hy + rsin[i] * 150
		local shut = not plates.grid_ok(px, py, pos.z) or plates.tree_blocked_pt(px, py, 62)
		if shut then
			ring_walls = ring_walls + 1
		else
			for j = 1, #close_u do
				local u = close_u[j]
				local dx, dy = px - u.x, py - u.y
				local lim = 90 + (u.hull or 24)
				if dx * dx + dy * dy < lim * lim then shut = true break end
			end
		end
		if shut then blocked = blocked + 1 end
	end
	local close_n, press = plates.pressure_ring(pos, units)
	local boxed = press >= 2 and (stuck_bodies or (ring_walls >= 3 and blocked >= 6)
		or (press >= 3 and blocked >= 8 and (ranged or hp < 0.75 or press >= 4)))
	trapped = is_rooted or (not exit_rush and not fight.brawl and boxed)
	if trapped then kiting_now, cast_max_cp = false, nil end
	run.dbg = (run.dbg or "") .. string.format(" allow %.1f shut %d%s%s", allowance, blocked, evade and " EVADE" or "", trapped and " TRAP" or "")

	local function shoot()
		set_task(goal and "to_exit" or "fight")
		if order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, target.npc) == false then return true end
		run.swing = {target = target.npc, t = t, in_range = true, release = t + 0.12 + face_time(hero, target.npc) + point + 0.05}
		run.last_shot = t
		run.spot = nil
		run.mv = nil
		ext.satanic_step(hero, t, target)
		return true
	end

	if not (exit_rush or is_rooted or fight.brawl or NPC.IsStunned(hero))
		and (boxed or (run.breakout and run.breakout.dest and t < run.breakout.until_t and press > 0)) then
		local moving, pinned = plates.breakout_step(hero, pos, close_n, t, retreat_hint or goal or anchor or goal_final, press)
		if moving then return true end
		if pinned and plates.make_gap(hero, pos, close_n, t, range, ready, swinging) then return true end
	else
		run.breakout, run.body_jam = nil, nil
	end
	if attack_cast() or pending_attack then return true end
	if boss_fight_mode and boss_tgt and target == boss_tgt and not evade and not pinched
		and hp >= 0.25 and blocked < 9 and allowance > 0 and not goal
		and threatened <= allowance * 1.35 + (boss_tgt.threat or 0) then
		local ox, oy, hold = spot.boss_orbit_spot(boss_tgt, hx, hy, pos.z, units, buffer, range, ranged, t, ready)
		if ox then return move(ox, oy, "boss") end
		if hold then return true end
	end
	if pump and pump_target and not evade and not pinched and not boss_near and (not ui.ported_extra:Get() or ext.boss_attack_safe(hero, pump_target, pos, hp, ranged)) then
		set_task(fight.brawl and "arena" or "boss")
		order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, pump_target.npc)
		run.swing = {target = pump_target.npc, t = t, in_range = true, release = t + 0.12 + face_time(hero, pump_target.npc) + point + 0.05}
		run.last_shot = t
		run.spot, run.mv = nil, nil
		return true
	end

	if hp < 0.35 and goal and (not evade or exit_rush) and blocked < 8
		and (threatened > allowance * 0.62 or blocked >= 5 or adjacent >= 2.3) then
		local bd = fight.dist(hx, hy, goal.x, goal.y)
		if bd > 140 then
			local gvec = Vector(goal.x, goal.y, pos.z)
			local ga = math.atan(goal.y - hy, goal.x - hx)
			if plates.clear_line_wide(pos, gvec, 22) and lane_cost(hx, hy, pos.z, ga, units, exit_rush) < 3.5 then
				run.spot = nil
				set_task(exit_rush and "backstage" or "to_exit")
				move_to(gvec, false)
				shared.kiting_until = t + 0.6
				return true
			end
		end
	end

	local here_haz = (shared.dc_dodger_native_active == true) and 0 or spot.point_hazard(hx, hy, t)
	if trapped then run.flee_lock = nil end
	local lk = run.flee_lock
	if lk then
		local lk_boss_safe = true
		if boss_tgt then
			local d_lk_b = fight.dist(lk.x, lk.y, boss_tgt.x, boss_tgt.y)
			if d_lk_b < 380 and d_lk_b < fight.dist(hx, hy, boss_tgt.x, boss_tgt.y) - 40 then
				lk_boss_safe = false
			end
		end
		if lk_boss_safe and t < lk.t and not exit_rush and hp > lk.hp - 0.08 and fight.dist(hx, hy, lk.x, lk.y) > (lk.stop_d or 140)
			and walkable(lk.x, lk.y, pos.z, hx, hy) then
			if ranged and ready and target and here_haz < 0.8 and (
				(adjacent == 0 and hp >= 0.36)
				or (hp >= 0.52 and (t - (run.last_shot or 0)) >= 0.55)
			) then
				return shoot()
			end
			shared.kiting_until = t + 0.4
			run.dbg = (run.dbg or "") .. " commit"
			return move(lk.x, lk.y, lk.tag)
		end
		run.flee_lock = nil
	end
	if type(door_left) == "number" and anchor and not (exit_rush or goal or run.survive_boss
		or spot.active or shared.dc_spotlight_active or shared.dc_dodger_pending
		or evade or pinched or NPC.IsStunned(hero)) and t >= (shared.dodge_until or 0)
		and hp >= 0.40 and here_haz < 0.8 then
		if ready and target and door_left > point + face_time(hero, target.npc) + 0.25 then return shoot() end
		if not target and not ranged and not trapped and hp >= 0.48 and door_left > 2
			and t >= (shared.kiting_until or 0)
			and plates.door_intercept(hero, pos, anchor, units, door_left, t) then return true end
	end

	if is_rooted and ready and target then return shoot() end
	local angles, pack = {}, 0
	for _, u in ipairs(units) do
		if not u.ranged and fight.dist(hx, hy, u.x, u.y) < 650 then
			angles[#angles + 1] = math.atan(u.y - hy, u.x - hx)
			pack = pack + u.threat
		end
	end
	if not is_rooted and not (trapped and ready and target) and runs and pack > math.max(4, allowance * 2) and #angles >= 3 then
		table.sort(angles)
		local gap, mid = 0, 0
		for i, a in ipairs(angles) do
			local g = (angles[i % #angles + 1] - a) % (2 * math.pi)
			if g > gap then gap, mid = g, a + g / 2 end
		end
		if gap < math.rad(200) then
			local steer = goal or (anchor and (pull or 0) >= 0.45 and anchor) or nil
			local want = steer and math.atan(steer.y - hy, steer.x - hx)
			local dest_ref = goal_final or goal or anchor
			local d_now = dest_ref and fight.dist(hx, hy, dest_ref.x, dest_ref.y) or 0
			if exit_rush and want and dest_ref then
				local best, best_c
				local offs = hp > 0.30 and {0, -0.26, 0.26, -0.54, 0.54, -0.84, 0.84}
					or {0, -0.28, 0.28, -0.58, 0.58, -0.90, 0.90, -1.18, 1.18}
				for _, off in ipairs(offs) do
					local a = want + off
					local x, y = hx + math.cos(a) * 420, hy + math.sin(a) * 420
					local d_new = fight.dist(x, y, dest_ref.x, dest_ref.y)
					if walkable(x, y, pos.z, hx, hy) and (d_new < d_now - 30 or (hp <= 0.30 and d_new <= d_now + 60)) then
						local c = lane_cost(hx, hy, pos.z, a, units, true) + math.abs(off) * 1.9
							+ stuck_cost(hx, hy, x, y) + closed_cost(x, y, pos.z, true)
						if not best_c or c < best_c then best, best_c = {x = x, y = y}, c end
					end
				end
				if best then
					shared.kiting_until = t + 0.35
					run.dbg = run.dbg .. " exit-break"
					return move(best.x, best.y, "backstage")
				end
			else
				local want_w = goal and 1.15 or math.min(2.0, (pull or 0.4) * 0.95)
				local pre_gate_hold = (left ~= nil and left <= 14 and anchor ~= nil and d_now <= 950)
				local best, best_c
				for _, off in ipairs({0, -0.25, 0.25, -0.5, 0.5}) do
					if math.abs(off) < gap / 2 - 0.15 or off == 0 then
						local a = mid + off
						local x, y = hx + math.cos(a) * 450, hy + math.sin(a) * 450
						if walkable(x, y, pos.z, hx, hy) then
							local c = lane_cost(hx, hy, pos.z, a, units) + math.abs(off) + stuck_cost(hx, hy, x, y) + closed_cost(x, y, pos.z)
							if want then c = c + want_w * math.abs(math.atan(math.sin(a - want), math.cos(a - want))) end
							if ally_a then c = c + 0.6 * math.abs(math.atan(math.sin(a - ally_a), math.cos(a - ally_a))) end
							if pre_gate_hold then
								local d_new = fight.dist(x, y, dest_ref.x, dest_ref.y)
								if d_new > 820 then c = c + (d_new - 820) / 140 end
							end
							if not best_c or c < best_c then best, best_c = {x = x, y = y}, c end
						end
					end
				end
				if best then
					shared.kiting_until = t + 0.4
					run.dbg = run.dbg .. string.format(" gap %.0f", math.deg(gap))
					run.flee_lock = {x = best.x, y = best.y, tag = "breakout", t = t + 0.9, hp = hp}
					return move(best.x, best.y, "breakout")
				end
			end
		end
	end

	local hug = boss_near
	if ranged then
		local reach_cap = range - (NPC.GetHullRadius(hero) or 24) - 150
		for _, u in ipairs(units) do
			if not u.ranged and fight.dist(hx, hy, u.x, u.y) < reach_cap then hug = true break end
		end
	end
	local one_hit = target and (target.hp or math.huge) <= (NPC.GetMinDamage(hero) or 0) + (NPC.GetBonusDamage(hero) or 0)
	local orb = ranged and hug and not boss_near
	local hold_fire = t < (run.no_shoot_until or 0) and t > (run.no_shoot_until or 0) - 0.8 and not one_hit
	if not exit_rush and trapped and ready and target then return shoot() end
	if not exit_rush then
		if evade then
			if ready and target and adjacent == 0 and threatened <= math.max(1.5, limit * 0.25) then return shoot() end
		elseif ready and target and blocked < 9 and not hold_fire and (orb and (adjacent == 0 or threatened <= allowance * 0.6 or one_hit) or not orb and (threatened <= allowance or (adjacent <= 2.2 and hp >= 0.4)
			or easy_pack
			or (hp >= 0.56 and adjacent < limit * 0.65)
			or (hp >= 0.4 and attack_buff_up(hero)))) then return shoot() end
	end

	if hug and buffer then buffer = buffer + 80 end
	if #units == 1 and not units[1].big and not units[1].hero then allowance = allowance * 1.5 end
	if threatened > allowance then
		shared.kiting_until = t + 0.4
	end
	local near_d_ret = nearest and fight.dist(hx, hy, nearest.x, nearest.y) or math.huge
	local safe_far_low = (not evade) and (not pinched) and (not exit_rush) and adjacent == 0 and here_haz < 0.8 and hp < 0.35 and near_d_ret > 520
	if not is_rooted and (not safe_far_low) and (threatened > allowance or (ranged and blocked >= 7 and threatened > 0) or (hug and threatened >= 1.2 and not exit_rush) or (not exit_rush and here_haz >= 0.8)) then
		local boss_anchor = (boss_fight_mode and boss_tgt and hp >= 0.35 and not goal and not anchor) and Vector(boss_tgt.x, boss_tgt.y, pos.z) or nil
		local eff_pull = goal and pull or (anchor and pull or (boss_anchor and (hp >= 0.45 and 0.65 or 0.30) or 0.04))
		local x, y, here_c, best_c, mx, my = best_spot(hx, hy, pos.z, units, buffer, goal or anchor or boss_anchor, eff_pull, ally)
		local hug_need = (here_haz >= 0.8 and 0.20) or ((hug and not evade) and 0.18 or nil)
		local base_need = evade and 0.25 or (pinched and 0.24 or (easy_pack and 0.85 or ((hp < 0.35 and adjacent == 0) and 0.70 or 0.45)))
		if here_c - best_c > (hug_need or base_need) then
			local retreat_from_exit = false
			local dest = exit_rush and (goal_final or goal) or (goal or goal_final or anchor)
			local pinned_low = (not exit_rush) and (blocked >= 6 or hp < 0.32)
			local guard_exit = (not pinned_low) and dest ~= nil and (
				(goal ~= nil and (exit_rush or (left ~= nil and left <= 18 and hp >= 0.20) or (corridor_push and easy_pack and hp >= 0.62)))
				or (goal == nil and left ~= nil and left <= 12 and hp >= 0.30)
			)
			if guard_exit then
				local d_now = fight.dist(hx, hy, dest.x, dest.y)
				local d_new = fight.dist(x, y, dest.x, dest.y)
				local pad_d = exit_rush and -25 or 65
				if d_new > d_now + pad_d and (hp > 0.08 or d_now < 2200) then
					retreat_from_exit = true
				end
			end
			if not retreat_from_exit and boss_anchor and hp >= 0.25 then
				local max_boss_r = math.max(range + 420, 860)
				local d_b_now = fight.dist(hx, hy, boss_anchor.x, boss_anchor.y)
				local d_b_new = fight.dist(x, y, boss_anchor.x, boss_anchor.y)
				if d_b_new > max_boss_r and d_b_new > d_b_now + 60 then
					retreat_from_exit = true
				end
			end
			if not retreat_from_exit and not ranged and not evade and not exit_rush and hp >= 0.36 and here_haz < 0.8 and (not pinched or adjacent == 0) then
				local ref_u = target or nearest
				if ref_u then
					local melee_leash = range + (ref_u.hull or 24) + 85
					local d_u_now = fight.dist(hx, hy, ref_u.x, ref_u.y)
					local d_u_new = fight.dist(x, y, ref_u.x, ref_u.y)
					if (d_u_new > melee_leash and d_u_new > d_u_now + 45) or (adjacent == 0 and d_u_new > d_u_now + 40) then
						retreat_from_exit = true
					end
				end
			end
			if not retreat_from_exit then
				if hp < 0.4 then run.no_shoot_until = t + 0.7 end
				if evade and not trapped then run.flee_lock = {x = x, y = y, tag = "evade", t = t + 0.9, hp = hp}
				elseif hp <= 0.22 and not (trapped or exit_rush) then
					run.flee_lock = {x = x, y = y, tag = "retreat", t = t + 0.44, hp = 0, stop_d = 105}
				end
				return move(x, y, evade and "evade" or hp < 0.4 and "retreat" or "kite")
			end
		end
		if (not trapped or not ready or not target) and (evade or (ranged and threatened > allowance)) and mx and not exit_rush
			and (blocked >= 6 or hp < 0.36 or (ranged and not ready) or not (goal and left ~= nil and left <= 18 and hp >= 0.20)) then
			if evade and not trapped then run.flee_lock = {x = mx, y = my, tag = "evade", t = t + 0.55, hp = hp} end
			return move(mx, my, evade and "evade" or "kite")
		end
	end
	if not exit_rush and ready and target and not hold_fire then return shoot() end
	if hold_fire and not goal and not exit_rush then return true end

	local dest_commit = goal_final or goal
	local d_commit = dest_commit and fight.dist(hx, hy, dest_commit.x, dest_commit.y) or math.huge
	if goal and hp >= 0.30 and not evade and (exit_rush or d_commit <= 950) then
		walk_to(goal_final or goal, false)
		return true
	end
	if goal then
		local dest_goal = goal_final or goal
		if not evade and run.walk_detour and t < run.walk_detour.until_t and (dest_goal - pos):Length2D() > 140 then
			set_task("to_exit")
			walk_to(dest_goal, false)
			return true
		end
		local gs = run.goal_stuck
		if not gs or fight.dist(hx, hy, gs.x, gs.y) > 85 or t < (shared.dodge_until or 0) + 0.5 then
			run.goal_stuck = {x = hx, y = hy, t = t, tries = 0}
			gs = run.goal_stuck
		elseif t - gs.t > 2.2 and not NPC.IsStunned(hero) and (dest_goal - pos):Length2D() > 260 then
			gs.x, gs.y, gs.t, gs.tries = hx, hy, t, (gs.tries or 0) + 1
			run.path, run.last_move, run.spot = nil, nil, nil
			local blocker, bd
			for _, u in ipairs(units) do
				local ud = fight.dist(hx, hy, u.x, u.y)
				if ud < 200 and u.visible ~= false and clear_line(pos, Vector(u.x, u.y, pos.z)) and (not bd or ud < bd) then
					blocker, bd = u, ud
				end
			end
			if blocker and ready then
				set_task("to_exit")
				order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, blocker.npc)
				run.swing = {target = blocker.npc, t = t, in_range = true, release = t + 0.12 + face_time(hero, blocker.npc) + point + 0.05}
				return true
			end
			if gs.tries >= 2 then
				local base_a = math.atan(goal.y - hy, goal.x - hx)
				local sign = (gs.tries % 2 == 0) and 1 or -1
				local detour_pt = nil
				for _, off in ipairs({sign * 1.2, -sign * 1.2, sign * 1.8}) do
					local sx, sy = hx + math.cos(base_a + off) * 260, hy + math.sin(base_a + off) * 260
					if walkable(sx, sy, pos.z, hx, hy) then
						detour_pt = plates.nudge_center(Vector(sx, sy, pos.z))
						break
					end
				end
				detour_pt = detour_pt or pick_skirt_detour(pos, dest_goal, sign)
				if detour_pt then
					detour_pt = plates.nudge_center(detour_pt)
					run.walk_detour = {goal = dest_goal, pt = detour_pt, side = sign, until_t = t + 1.9, chk_x = pos.x, chk_y = pos.y, chk_t = t}
					log("corridor unstuck sidestep", gs.tries)
					return move(detour_pt.x, detour_pt.y, "to_exit")
				end
			end
			set_task("to_exit")
			walk_to(dest_goal, true)
			return true
		end
		if not evade and threatened <= allowance * 0.90 and (hp > 0.25 or (pull or 0) >= 1.5) and (dest_goal - pos):Length2D() > 140 then
			set_task("to_exit")
			walk_to(dest_goal, target == nil and #units > 0 and #units < 8 and (pull or 0) < 1.8)
			return true
		end
		local x, y, here_c, best_c, mx, my = best_spot(hx, hy, pos.z, units, buffer or 0, goal, pull)
		local dest_keep = goal or goal_final
		local d_keep_now = fight.dist(hx, hy, dest_keep.x, dest_keep.y)
		local d_keep_new = fight.dist(x, y, dest_keep.x, dest_keep.y)
		if here_c - best_c > 0.30 and d_keep_new <= d_keep_now + 65 then return move(x, y, evade and "evade" or "to_exit") end
		if not evade and (hp > 0.25 or (pull or 0) >= 1.5) and (dest_goal - pos):Length2D() > 140 then
			set_task("to_exit")
			walk_to(dest_goal, target == nil and #units > 0 and #units < 8 and (pull or 0) < 1.8)
			return true
		end
		if evade and mx then return move(mx, my, "evade") end
		return true
	end

	local is_boss_stage = wants("DefeatBoss") or spot.boss ~= nil
	local _, any_good, chase_pool = spot.filter_reachable(pos, units, t, hero)
	local cands = {}
	if target or evade then chase_pool = {} end
	for _, u in ipairs(chase_pool) do
		local ud = fight.dist(hx, hy, u.x, u.y)
		local same_lane = ud <= 160 or clear_line(pos, Vector(u.x, u.y, pos.z))
		local sc = 0
		if run.progress and fight.dist(run.progress.goal.x, run.progress.goal.y, u.x, u.y) < 125 then sc = sc - 100 end
		if u.decoy then sc = sc + (u == run.coffin_tgt and -1800 or 2600) end
		if is_boss_stage and u.big and spot.is_boss_unit(u.name, u.npc) then sc = sc - (same_lane and 1600 or 900)
		elseif is_boss_stage and u.big and same_lane then sc = sc - 550 end
		if u.ranged and ud < 1000 and same_lane then sc = sc - 250 end
		if anchor and not u.ranged then
			sc = sc + 0.8 * math.max(0, fight.dist(anchor.x, anchor.y, u.x, u.y) - 900)
		end
		if not u.decoy or u == run.coffin_tgt then
			cands[#cands + 1] = {u = u, sc = sc, ud = ud, lane = same_lane, rough = sc + ud + (same_lane and 0 or 900)}
		end
	end
	table.sort(cands, function(a, b) return a.rough < b.rough end)
	local keep = run.chase_keep
	if keep and (t >= keep.until_t or t < keep.until_t - 30) then keep, run.chase_keep = nil, nil end
	local probes = 0
	local function eff_score(c)
		if c.eff then return c.eff end
		local d_eff = c.ud
		if not c.lane then
			if any_good and probes < 2 and c.ud < 2200 then
				probes = probes + 1
				local ok_p, plen = plates.path_ok(pos, Vector(c.u.x, c.u.y, pos.z))
				d_eff = ok_p and math.max(c.ud, plen) + 150 or c.ud + 1800
			else
				d_eff = c.ud + 1800
			end
		end
		c.eff = c.sc + d_eff
		return c.eff
	end
	local best_u, best_score, keep_c
	for i = 1, #cands do
		local c = cands[i]
		if keep and c.u.npc == keep.npc then keep_c = c end
		if i <= 6 then
			local s = eff_score(c)
			if not best_u or s < best_score then best_u, best_score = c.u, s end
		end
	end
	if best_u and keep_c and keep_c.u ~= best_u and eff_score(keep_c) <= best_score + math.max(120, math.abs(best_score) * 0.2) then
		best_u, best_score = keep_c.u, keep_c.eff
	end
	if best_u then
		if not keep or keep.npc ~= best_u.npc then run.chase_keep = {npc = best_u.npc, until_t = t + 2.5}
		else keep.until_t = t + 2.5 end
	end
	nearest = best_u or nearest
	if boss_chase then
		local in_pool = false
		for _, u in ipairs(chase_pool) do if u.npc == boss_chase.npc then in_pool = true break end end
		if in_pool then
			nearest = boss_chase
		else
			target, boss_chase = target_ir, nil
			run.boss_block_until = t + 3
		end
	end
	local function step_into_spotlight()
		if spot.best then
			local edge = spot.safe_point_in(spot.best, nearest.x, nearest.y, pos.z, t)
			if edge and (edge - pos):Length2D() > 52 then
				return move(edge.x, edge.y, "spotlight_in")
			end
		end
		set_task("spotlight_in")
		return true
	end
	local min_chase_hp = (threatened == 0 and (ranged or is_boss_stage)) and (ranged and 0.18 or 0.24)
		or (is_boss_stage and not run.survive_boss and 0.32 or 0.42)
	if not target and nearest and hp >= min_chase_hp and not evade then
		if spot.active and not spot.point_inside(nearest.x, nearest.y, 44) then
			return step_into_spotlight()
		end
		local d = fight.dist(hx, hy, nearest.x, nearest.y)
		local margin = (nearest.name or ""):find("cogliacci", 1, true) and (ranged and 45 or 28) or 85
		local stop = math.max(0, range + (nearest.hull or 24) - margin)
		local nvec = Vector(nearest.x, nearest.y, nearest.z or pos.z)
		if d > stop + 30 then
			local f = (d - stop) / d
			local tx, ty = hx + (nearest.x - hx) * f, hy + (nearest.y - hy) * f
			if anchor and (pull or 0) >= 0.9 then
				local cur_ad = fight.dist(hx, hy, anchor.x, anchor.y)
				local dst_ad = fight.dist(tx, ty, anchor.x, anchor.y)
				if door_left or (dst_ad > cur_ad + 45 and ((pull or 0) >= 1.15 or dst_ad > 420)) then
					if cur_ad > 220 then
						set_task("to_exit")
						walk_to(anchor, false)
					else
						set_task("hold")
					end
					return true
				end
			end
			local dest = Vector(tx, ty, nearest.z or pos.z)
			if spot.active and not spot.point_inside(tx, ty, 44) then
				return step_into_spotlight()
			end
			local a = run.combat_approach
			local yielded = math.max(shared.dodge_until or 0, shared.cog_until or 0, ext.wr_released or 0)
			local resumed = after_dodge or yielded > 0 and (not a or a.seen < yielded)
			if resumed or not a or a.npc ~= nearest.npc or t < a.seen or t - a.seen > 1.2 then
				a = {npc = nearest.npc, x = hx, y = hy, since = t}
				run.combat_approach = a
				run.progress, run.last_move = nil, nil
				if resumed then
					run.walk, run.walk_direct, run.walk_detour = nil, nil, nil
					run.path, run.nav_stick, run.mv, run.spot = nil, nil, nil, nil
				end
			end
			a.seen = t
			local ok, restricted = pcall(hero_restricted, hero)
			if not ok or restricted or t < (run.hazard_hold or 0) then
				a.since, run.progress = t, nil
				return true
			end
			if fight.dist(hx, hy, a.x, a.y) >= 40 or (run.last_cast_t or 0) > a.since then
				a.x, a.y, a.since = hx, hy, t
			elseif t - a.since >= 0.85 then
				run.jl("j_approach_retry", 0.8, string.format("stall %.2f distance %.0f", t-a.since, fight.dist(hx, hy, tx, ty)))
				a.since, a.route_until = t, t + 1.6
				run.path, run.nav_stick, run.last_move, run.mv = nil, nil, nil, nil
			end
			if not is_boss_stage and not spot.active and (pull or 0) < 0.9 and d > range + 100 and ui.ported_extra:Get() then
				local lane = plates.approach_lane(hero, pos, nvec, anchor, t)
				if lane then
					set_task("approach", "detour")
					move_to(lane, false)
					return true
				end
			else
				run.lane_watch = nil
			end
			local dir_blocked = false
			if run.stuck_dirs then
				local ga = math.atan(ty - hy, tx - hx)
				for _, sd in ipairs(run.stuck_dirs) do
					if t < sd.until_t and math.abs(math.atan(math.sin(ga - sd.a), math.cos(ga - sd.a))) < 0.72 then
						dir_blocked = true
						break
					end
				end
			end
			if stalled(pos, nvec, 3.0, not is_boss_stage and "fight") then
				if boss_chase and nearest == boss_chase and #units > 1 then
					if nearest == run.coffin_tgt then spot.mark_bad_target(nearest.npc, t, 6) end
					run.boss_block_until = t + 2.5
					run.progress, run.walk_direct = nil, nil
					return true
				end
				if #units > 1 or not (nearest.big and spot.is_boss_unit(nearest.name, nearest.npc)) then
					spot.mark_bad_target(nearest.npc, t, 8)
					run.progress, run.walk_direct = nil, nil
					return true
				end
				if dir_blocked or plates.path_hits_walls({nvec}, t, pos) then
					set_task("approach")
					walk_to(nvec, false)
					return true
				end
				run.walk_direct = {goal = nvec, until_t = t + 4.0, chk_x = pos.x, chk_y = pos.y, chk_t = t}
				run.progress = nil
				set_task("approach")
				move_to(nvec, true)
				return true
			end
			if (run.walk_detour and t < run.walk_detour.until_t) or t < (a.route_until or 0)
				or dir_blocked or run.walk_direct or not plates.clear_line_wide(pos, dest, 22)
				or plates.hot_segment(pos, dest, nvec, plates.route_scale(t)) then
				if anchor and not is_boss_stage and not clear_line(pos, nvec)
					and fight.dist(nearest.x, nearest.y, anchor.x, anchor.y) > fight.dist(hx, hy, anchor.x, anchor.y) + 120 then
					set_task("to_exit")
					walk_to(anchor, false)
					return true
				end
				set_task("approach")
				walk_to(nvec, false)
				return true
			end
			return move(tx, ty, "approach")
		elseif d <= range + (nearest.hull or 24) + 55 and nearest.visible ~= false and ready then
			set_task("fight")
			order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, nearest.npc)
			run.swing = {target = nearest.npc, t = t, in_range = true, release = t + 0.12 + face_time(hero, nearest.npc) + point + 0.05}
			return true
		end
	elseif not target and nearest and threatened == 0 and hp < min_chase_hp and not evade then
		local hdrop, hinfo = nearest_pickup(hero, 2600, {fast = true, safe_only = true, heal_priority = true, heal_only = true, hp_thresh = 0.62, include_physical = true})
		if hdrop and hinfo and ((not spot.active) or spot.point_inside(hinfo.pos.x, hinfo.pos.y, 44)) then
			if plates.approach_pickup(hero, hdrop, hinfo, 3.2) then
				return true
			end
		end
		if is_boss_stage then
			local d = fight.dist(hx, hy, nearest.x, nearest.y)
			local orbit = ranged and math.min(920, range + 220) or 560
			if d > orbit + 140 then
				local f = (d - orbit) / d
				local tx, ty = hx + (nearest.x - hx) * f, hy + (nearest.y - hy) * f
				if ally_a then
					local bx, by = (hx + ally.x) * 0.5 - nearest.x, (hy + ally.y) * 0.5 - nearest.y
					local bl = math.sqrt(bx * bx + by * by)
					if bl > 1 and bx * (hx - nearest.x) + by * (hy - nearest.y) > 0 then
						local sx, sy = nearest.x + bx / bl * orbit, nearest.y + by / bl * orbit
						if walkable(sx, sy, pos.z, hx, hy) then tx, ty = sx, sy end
					end
				end
				if spot.active and not spot.point_inside(tx, ty, 44) then
					return step_into_spotlight()
				end
				if clear_line(pos, Vector(tx, ty, pos.z)) then
					return move(tx, ty, "reposition")
				end
				set_task("reposition")
				walk_to(Vector(tx, ty, nearest.z or pos.z), false)
				return true
			end
		end
	end
	return true
end

local IMMEDIATE, NO_TARGET = 2048, 4
local function has_flag(flags, bit) return math.floor(flags / bit) % 2 == 1 end

spot.boss_blocked_spells = {
	crystal_maiden_freezing_field = true, keeper_of_the_light_illuminate = true,
	keeper_of_the_light_spirit_form_illuminate = true, sniper_assassinate = true,
	windrunner_powershot = true, windranger_powershot = true,
	sniper_take_aim = true, snapfire_mortimer_kisses = true, spirit_breaker_nether_strike = true,
	oracle_fortunes_end = true,
	kunkka_x_marks_the_spot = true, mars_arena_of_blood = true, hoodwink_sharpshooter = true,
}

function spot.block_boss_spell(name)
	return spot.boss_blocked_spells[(name:gsub("_dc$", ""))] == true and not fight.brawl and not run.in_airlock
		and (wants("DefeatBoss") or (spot.boss ~= nil and Entity.IsEntity(spot.boss) and Entity.IsAlive(spot.boss)
			and spot.is_boss_unit(NPC.GetUnitName(spot.boss) or "", nil)))
end

local function spell_user_enabled(ab)
	local name = Ability.GetName(ab)
	if not name then return true end
	if spot.block_boss_spell(name) then return false end
	local sc, tc = PILOT.spell_cfg, os.clock()
	if not sc or tc >= sc[1] then sc = {tc + 1} PILOT.spell_cfg = sc end
	local v = sc[name]
	if v == nil then
		local ok, r = pcall(Config.ReadInt, "dc_combo", "spell:" .. name, 1)
		v = not ok or r ~= 0
		sc[name] = v
	end
	return v
end
PILOT.spell_ok = spell_user_enabled
function PILOT.brain_item_ok(item)
	if not item or not Entities.Contains(item) or not ui.items:Get() then return false end
	local spec, name = fight.item_spec(item)
	return name and allowed_item(name, spec) and (not fight.brain_item_enabled or fight.brain_item_enabled(name))
end

function fight_step(hero, units, on_the_move, no_attack, opts)
	local hx, hy = fight.origin(hero)
	local plan_entry = HERO_PLAN[hero_key(hero)]
	local is_caster = not (plan_entry and plan_entry.attacker)
	opts = opts or {}
	local focus
	for _, u in ipairs(units) do
		if u.hero and (not focus or fight.dist(hx, hy, u.x, u.y) < fight.dist(hx, hy, focus.x, focus.y)) then focus = u end
	end
	if not focus and run.last_move and run.last_move.attack_target then
		for _, u in ipairs(units) do
			if u.npc == run.last_move.attack_target then focus = u end
		end
	end
	focus = focus or fight.nearest(hx, hy, units)
	local ctx = fight.context(hero, units, focus, TAG, ext.enabled())
	ctx.diff = STATS.read_difficulty()
	ctx.caster = is_caster
	ctx.kiting = opts.kiting == true or on_the_move == true
	ctx.wave_left, ctx.exit_goal = phase_left(), run.arrow
	if ctx.wave_left and ctx.wave_left <= 0 then ctx.wave_left = nil end
	ctx.strict_unit_range = true
	ctx.max_cast_point = opts.max_cp
	ctx.trapped = opts.trapped == true
	ctx.no_dash = opts.no_dash == true
	ctx.exit_rush = opts.exit_rush == true
	ctx.allow_spell, ctx.allow_item = spell_user_enabled, PILOT.brain_item_ok
	fight.micro_summons(hero, ctx)
	local largo_state, largo_cp
	if hero_key(hero):lower():find("largo", 1, true) ~= nil and fight.largo_step then
		largo_state, largo_cp = fight.largo_step(hero, ctx)
		if largo_state == "basic" then
			run.next_order = now() + math.max(0.28, (largo_cp or 0.25) + 0.14)
			run.last_move = nil
			log("brain", "largo", fight.last_cast_nm or largo_state, "units", #units)
			return true
		elseif largo_state == "song" then
			log("brain", "largo", fight.last_cast_nm or largo_state, "units", #units)
			run.next_order = now() + 0.06
			return true
		end
	end
	local largo_in_song = (largo_state == "songmode")
	local hkl = hero_key(hero):lower()
	local is_invoker = hkl:find("invoker", 1, true) ~= nil
	local is_bex = hkl:find("bex", 1, true) ~= nil
	if is_invoker and fight.invoker_step then
		local inv_state, inv_cp = fight.invoker_step(hero, ctx)
		if inv_state == "cast" then
			run.next_order = now() + math.max(0.05, (inv_cp or 0.05) + 0.03)
			run.last_move = nil
			return true
		end
	end
	if ui.items:Get() then
		for _, item in ipairs(fight.items_in_order(hero, allowed_item)) do
			local spec, iname = fight.item_spec(item)
			local role = spec and spec.role
			local early = role == "heal" or role == "blink" or role == "toggle" or role == "buff" or role == "self" or role == "disable"
			local move_ok = role == "heal" or role == "buff" or role == "self"
				or iname == "item_shivas_guard" or iname == "item_phase_boots" or iname == "item_blade_mail"
				or iname == "item_crimson_guard" or iname == "item_pipe"
			if role and early and (not on_the_move or move_ok) and fight.use_item(item, ctx) then
				log("item", iname)
				if on_the_move and move_ok then
					break
				end
				run.next_order = now() + 0.08
				return true
			end
		end
	end
	if is_bex and fight.bex_step then
		local bex_state, bex_cp = fight.bex_step(hero, ctx)
		if bex_state == "cast" then
			run.next_order = now() + math.max(0.10, (bex_cp or 0.2) + 0.08)
			run.last_move = nil
			return true
		end
	end
	if not largo_in_song and not is_invoker and not is_bex and now() >= (shared.dodge_until or 0) + 0.3 then
	local hb_fired, hb_cp, hb_inst = fight.hero_brain_step(hero, ctx, spell_user_enabled)
	if hb_fired then
		log("brain", hkl, fight.last_cast_nm or "-", "units", #units, opts.kiting and "(kite)" or "")
		if hb_inst and (on_the_move or opts.kiting) then return false end
		run.next_order = now() + ((on_the_move or opts.kiting) and (hb_cp + 0.25) or (hb_cp + 0.10))
		run.last_move = nil
		run.mv = nil
		run.last_cast_t = now()
		return true
	end
	for _, ab in ipairs(fight.combo_order(hero)) do
		if spell_user_enabled(ab) and not (fight.hb_owned and fight.hb_owned[Ability.GetName(ab) or ""]) and fight.cast_spell(ab, ctx) then
			local cp = fight.cast_delay(ab, 0)
			local flags = Ability.GetBehavior(ab, false) or Ability.GetBehavior(ab, true) or 0
			local instant_nt = cp <= 0.03 and has_flag(flags, NO_TARGET)
			log("cast", Ability.GetName(ab), "units", #units, opts.kiting and "(kite)" or "", "focus", run.j_focus_nm or "-")
			if instant_nt and (on_the_move or opts.kiting) then
				return false
			end
			run.next_order = now() + (on_the_move and math.max(0.05, cp + 0.06) or (cp + 0.12))
			run.last_move = nil
			run.mv = nil
			run.last_cast_t = now()
			return true
		end
	end
	end

	if ui.items:Get() then
		for _, item in ipairs(fight.items_in_order(hero, allowed_item)) do
			local spec, iname = fight.item_spec(item)
			local role = spec and spec.role
			local is_instant_aoe = role == "heal" or role == "buff" or role == "self"
				or iname == "item_shivas_guard" or iname == "item_blade_mail"
				or iname == "item_crimson_guard" or iname == "item_pipe" or iname == "item_guardian_greaves"
				or iname == "item_veil_of_discord" or iname == "item_crellas_crozier"
			if role and (not on_the_move or is_instant_aoe) and fight.use_item(item, ctx) then
				log("item", iname)
				if on_the_move and is_instant_aoe then return false end
				run.next_order = now() + 0.08
				return true
			end
		end
	end
	if not largo_in_song and focus and not on_the_move and not no_attack then
		local last = run.last_move
		local idle = not NPC.IsAttacking(hero) and not NPC.IsRunning(hero)
		if not (last and last.attack_target == focus.npc and last.until_t and (now() < last.until_t or not idle)) then
			order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, focus.npc)
			run.last_move = {attack_target = focus.npc, pos = Entity.GetAbsOrigin(focus.npc), until_t = now() + 3}
		end
		return true
	end
	return false
end

function fight.defensive_pass(hero, ctx)
	if ui.items:Get() then
		for _, item in ipairs(fight.items_in_order(hero, allowed_item)) do
			local spec, iname = fight.item_spec(item)
			local role = spec and spec.role
			local dodge_ok = role == "heal" or role == "buff" or role == "self"
				or iname == "item_shivas_guard" or iname == "item_veil_of_discord" or iname == "item_crellas_crozier"
			if dodge_ok and fight.use_item(item, ctx) then
				log("item", iname, "while dodging")
				return true
			end
		end
	end

	for _, ab in ipairs(fight.hero_spells(hero)) do
		if not spell_user_enabled(ab) then goto continue end
		local flags = Ability.GetBehavior(ab, false) or Ability.GetBehavior(ab, true) or 0
		local info = fight.spell_info(ab)
		local cp = fight.cast_delay(ab, 0)
		local no_turn = has_flag(flags, NO_TARGET) and (has_flag(flags, IMMEDIATE) or cp <= 0.05)
		local self_quick = info and (info.kind == "save" or info.kind == "self") and cp <= 0.22
		if info and ((no_turn and (info.kind == "around" or info.kind == "buff" or info.kind == "toggle")) or self_quick) then
			if fight.cast_spell(ab, ctx) then
				log("cast", Ability.GetName(ab), "while dodging")
				return true
			end
		end
		::continue::
	end
	return false
end

function PILOT.cog_hit(hero, t)
	if not ui.fight:Get() or not (run.encounter or ""):find("cogliacci", 1, true) or t < (run.cog_hit_next or 0) then return false end
	if not Entity.IsAlive(hero) or hero_restricted(hero) or fight.busy(hero) or NPC.IsAttacking(hero) or NPC.IsRunning(hero) then return false end
	if type(DODGER_SLEEPS) == "table" and (tonumber(DODGER_SLEEPS.ALL) or 0) > t then return false end
	local pos = Entity.GetAbsOrigin(hero)
	if not pos or (shared.danger_at and (shared.danger_at(pos.x, pos.y) or 0) > 0) then return false end
	local ar = (NPC.GetAttackRange(hero) or 150) + (NPC.GetHullRadius(hero) or 24)
	local clown, cd, boss = nil, math.huge, nil
	for _, u in ipairs(fight.enemies(hero, pos, 3400)) do
		local nm = u.name or ""
		local d = fight.dist(pos.x, pos.y, u.x, u.y)
		if nm:find("box_clown", 1, true) then
			if u.visible ~= false and d <= ar + (u.hull or 24) and d < cd then clown, cd = u, d end
		elseif not boss and u.big and nm:find("cogliacci", 1, true) and spot.is_boss_unit(nm, u.npc) then
			boss = u
		end
	end
	if boss and Entities.Contains(boss.npc) then
		for i = 0, 15 do
			local ab = NPC.GetAbilityByIndex(boss.npc, i)
			if ab and Entities.Contains(ab) and Ability.IsInAbilityPhase(ab) then
				local an = Ability.GetName(ab) or ""
				if an:find("wheel", 1, true) or an:find("spotlight", 1, true) or an:find("bounce", 1, true)
					or an:find("whip", 1, true) or an:find("unicycle", 1, true) then return false end
			end
		end
	end
	local tgt = clown
	if not tgt and boss and boss.visible ~= false and Entities.Contains(boss.npc) and fight.hittable(boss.npc)
		and not NPC.HasModifier(boss.npc, "modifier_dark_carnival_cogliacci_unicycle_move") and not NPC.IsRunning(boss.npc)
		and fight.dist(pos.x, pos.y, boss.x, boss.y) <= ar + (boss.hull or 24) then
		tgt = boss
	end
	if not tgt or not Entities.Contains(tgt.npc) then return false end
	run.cog_hit_next = t + attack_interval(hero)
	order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, tgt.npc)
	ext.last_cmd, ext.sent_pending = nil, false
	if t >= (run.cog_hit_log or 0) or t < (run.cog_hit_log or 0) - 2 then
		run.cog_hit_log = t + 2
		log("cog hit-in-place", tgt.name or "")
	end
	return true
end

local function dodge_cast(hero)
	if not Entity.IsAlive(hero) then return end
	if NPC.IsChannellingAbility(hero) then
		local pos_c = Entity.GetAbsOrigin(hero)
		if fight.kotl_check_release and fight.kotl_check_release(hero, fight.enemies(hero, pos_c, 500), TAG, ext.enabled(), shared.danger_at) then
			return
		end
		if fight.bex_check_shriek_stop and fight.bex_check_shriek_stop(hero, fight.enemies(hero, pos_c, 1050), TAG, ext.enabled(), shared.danger_at) then
			return
		end
		if ui.fight:Get() and fight.check_channel_stop(hero, TAG, ext.enabled(), shared.danger_at, spell_user_enabled) then return end
	end
	if fight.busy(hero) then return end
	if run.finale_commit_until and now() < run.finale_commit_until then return end
	local _, rpos_dc, rdist_dc = plates.find_roshan(hero)
	if rpos_dc and rdist_dc < 1200 then return end
	local pos = Entity.GetAbsOrigin(hero)
	local units = fight.enemies(hero, pos, 1200)
	if #units == 0 then return end
	size_up(units, hero)
	local t = now()
	local hx, hy = pos.x, pos.y
	local hp = hp_frac(hero)
	local plan_entry = HERO_PLAN[hero_key(hero)]
	local is_caster = not (plan_entry and plan_entry.attacker)
	local ctx = fight.context(hero, units, fight.nearest(hx, hy, units), TAG, ext.enabled())
	ctx.diff = STATS.read_difficulty()
	ctx.caster = is_caster
	ctx.kiting = true
	ctx.strict_unit_range = true
	ctx.dodge_only = true

	if hero_key(hero):lower():find("largo", 1, true) ~= nil and fight.largo_step then
		local ls = fight.largo_step(hero, ctx)
		if ls == "song" then return end
	end
	if hero_key(hero):lower():find("invoker", 1, true) ~= nil and fight.invoker_step then
		local inv_s = fight.invoker_step(hero, ctx)
		if inv_s then return end
	end

	if fight.defensive_pass(hero, ctx) then return end

	if not ext.enabled() and hp > 0.30 and t >= (run.next_fast_dodge_cast or 0) then
		local standing_danger = shared.danger_at and (shared.danger_at(hx, hy) or 0) or 0
		if standing_danger <= 0.1 then
			local adj = 0
			for _, u in ipairs(units) do
				if not u.ranged and fight.dist(hx, hy, u.x, u.y) < u.reach + 45 then adj = adj + u.threat end
			end
			if adj <= (is_caster and 3.0 or 1.8) then
				ctx.max_cast_point = is_caster and 0.30 or 0.20
				for _, ab in ipairs(fight.hero_spells(hero)) do
					if spell_user_enabled(ab) and fight.cast_spell(ab, ctx) then
						run.next_fast_dodge_cast = t + 0.55
						log("cast", Ability.GetName(ab), "on the run")
						return
					end
				end
			end
		end
	end
end

function sustain(hero)
	local hkl = hero_key(hero):lower()
	if hkl:find("largo", 1, true) ~= nil and fight.largo_idle then
		if fight.largo_idle(hero, TAG, ext.enabled()) then
			run.next_order = now() + 0.08
			return true
		end
	elseif hkl:find("invoker", 1, true) ~= nil and fight.invoker_auto_orbs then
		fight.invoker_auto_orbs(hero, TAG, ext.enabled())
	end
	local t_sup = now()
	local sup_next = run.support_next or 0
	if fight.support_idle and (t_sup >= sup_next or sup_next - t_sup > 0.3) and ui.fight:Get() and (ui.ported_extra == nil or ui.ported_extra:Get()) and not ext.safe_no_dodge(t_sup)
		and run.task ~= "to_exit" and run.task ~= "backstage" and not backstage_open() and t_sup >= (shared.dodge_until or 0)
		and not hero_restricted(hero) and not fight.busy(hero) then
		run.support_next = t_sup + 0.22
		local sctx = fight.context(hero, {}, nil, TAG, ext.enabled())
		sctx.diff = STATS.read_difficulty()
		sctx.allow_spell, sctx.allow_item = spell_user_enabled, PILOT.brain_item_ok
		local ok_sup, cp_sup = fight.support_idle(hero, sctx, spell_user_enabled)
		if ok_sup then
			log("brain", "support_idle", fight.last_cast_nm or "")
			run.next_order = t_sup + (cp_sup or 0.2) + 0.1
			return true
		end
	end
	if not ui.items:Get() then return false end
	local ctx = fight.context(hero, {}, nil, TAG, ext.enabled())
	for _, item in ipairs(fight.items_in_order(hero, allowed_item)) do
		local spec, iname = fight.item_spec(item)
		if spec and spec.role == "heal" and fight.use_item(item, ctx) then
			log("sustain", iname)
			run.next_order = now() + 0.15
			return true
		end
	end
	return false
end

local OPT = "npc_dota_dark_carnival_"

local function alive_named(name)
	local out = {}
	for _, npc in ipairs(fight.world()) do
		if Entities.Contains(npc) and Entity.IsAlive(npc) and not Entity.IsDormant(npc) and NPC.GetUnitName(npc) == name then out[#out + 1] = npc end
	end
	return out
end

local function closest(hero, list, skip)
	local pos = Entity.GetAbsOrigin(hero)
	local best, pick = math.huge, nil
	for _, npc in ipairs(list) do
		if not (skip and skip(npc)) then
			local d = (Entity.GetAbsOrigin(npc) - pos):Length2D()
			if d < best then best, pick = d, npc end
		end
	end
	return pick, best
end

local function held(npc, radius, me)
	me = me or Heroes.GetLocal()
	if not me then return false end
	local allies = Heroes.InRadius(Entity.GetAbsOrigin(npc), radius, Entity.GetTeamNum(me), Enum.TeamType.TEAM_FRIEND, true, true) or {}
	for _, a in ipairs(allies) do
		if a ~= me and Entity.IsAlive(a) and not NPC.IsIllusion(a) then
			return true
		end
	end
	return false
end

local function attack(npc)
	local last = run.last_move
	if last and last.attack_target == npc and now() < (last.until_t or 0) then return end
	if order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, npc) == false then return end
	run.last_move = {attack_target = npc, pos = Entity.GetAbsOrigin(npc), until_t = now() + 3}
end

local function objective_walk(hero, obj_pt, close_enough, opts)
	local pos = Entity.GetAbsOrigin(hero)
	local d = (obj_pt - pos):Length2D()
	local hp = hp_frac(hero)
	if opts and opts.circle_hold then
		local hold_r = opts.hold_r or close_enough or 165
		local center_r = opts.center_r or math.min(85, hold_r * 0.55)
		local units = ui.fight:Get() and fight.enemies(hero, pos, 1100) or {}
		if d > hold_r then
			if #units > 0 then
				if hp < 0.34 then
					combat_step(hero, units, waypoint(pos, obj_pt), 2.2, nil, obj_pt)
					return
				end
				if fight_step(hero, units, true, true, {kiting = true, max_cp = 0.22}) then return end
				if stalled(pos, obj_pt, 1.8) and not NPC.IsStunned(hero) then
					local blk = fight.nearest(pos.x, pos.y, units)
					if blk and fight.dist(pos.x, pos.y, blk.x, blk.y) < 240 then
						order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, blk.npc)
						return
					end
				end
			end
			if d <= 165 then move_to(obj_pt, false) else walk_to(obj_pt, false) end
			return
		end
		if #units > 0 and hp < 0.25 then
			combat_step(hero, units, obj_pt, 1.6)
			return
		end
		if d > hold_r - 22 and not opts.exact_pad then
			if #units > 0 and fight_step(hero, units, true, true, {kiting = true, max_cp = 0.20}) then return end
			move_to(obj_pt, false)
			return
		end
		if #units > 0 then
			if fight_step(hero, units, false, true, {kiting = false}) then return end
			local ar = math.max(150, NPC.GetAttackRange(hero) or 150)
			local best_u, best_sc = nil, math.huge
			for _, u in ipairs(units) do
				if u.visible ~= false then
					local ud = fight.dist(pos.x, pos.y, u.x, u.y)
					local cd = fight.dist(obj_pt.x, obj_pt.y, u.x, u.y)
					local reach = ar + (u.hull or 24)
					if ud <= reach + 35 then
						local sc = ud - (cd <= hold_r and 200 or 0)
						if sc < best_sc then best_u, best_sc = u, sc end
					elseif not opts.exact_pad and cd <= hold_r + reach - 20 then
						local sc = ud + 180
						if sc < best_sc then best_u, best_sc = u, sc end
					end
				end
			end
			if best_u then
				local ud = fight.dist(pos.x, pos.y, best_u.x, best_u.y)
				local reach = ar + (best_u.hull or 24)
				if ud <= reach + 35 then
					attack(best_u.npc)
					return
				end
				local rx, ry = best_u.x - obj_pt.x, best_u.y - obj_pt.y
				local rlen = math.max(1, math.sqrt(rx * rx + ry * ry))
				local max_off = math.max(24, hold_r - 28)
				local clamp_d = math.min(max_off, math.max(0, rlen - math.max(90, ar - 35)))
				local dest = Vector(obj_pt.x + rx / rlen * clamp_d, obj_pt.y + ry / rlen * clamp_d, pos.z)
				if GridNav.IsTraversable(dest) and (dest - pos):Length2D() > 35 then
					move_to(dest, false)
					return
				end
			end
		end
		if d > center_r then
			move_to(obj_pt, false)
		end
		return
	end

	if ui.fight:Get() then
		local scan_r = (opts and opts.fight_r) or 900
		local units = fight.enemies(hero, pos, scan_r)
		if #units > 0 then
			local min_sm_hp = (opts and opts.min_smooth_hp) or 0.42
			if opts and opts.smooth_walk and d > close_enough and hp >= min_sm_hp then
				if fight_step(hero, units, true, true, {kiting = true, max_cp = (opts and opts.max_cp) or 0.18}) then return end
				local blk = fight.nearest(pos.x, pos.y, units)
				if blk and fight.dist(pos.x, pos.y, blk.x, blk.y) < 175 and stalled(pos, obj_pt, 1.5) then
					order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, blk.npc)
					return
				end
				walk_to(obj_pt, false)
				return
			end
			if d > close_enough then
				combat_step(hero, units, waypoint(pos, obj_pt), (opts and opts.pull) or 1.6, nil, obj_pt)
			else
				combat_step(hero, units, nil, 1.8, obj_pt)
			end
			return
		end
	end
	if d > close_enough then
		if d <= 145 then move_to(obj_pt, false) else walk_to(obj_pt, false) end
	end
end

local function first_modifier(npc)
	local m = NPC.GetModifierByIndex(npc, 0)
	return m and Modifier.GetName(m) or ""
end

local function outpost_done(npc)
	if run.objectives then
		for k, v in pairs(run.objectives) do
			if v == true and type(k) == "string" and k:lower():find("outpost", 1, true) then
				run.obj_done = run.obj_done or {}
				run.obj_done[npc] = true
				return true
			end
		end
	end
	if NPC.HasModifier(npc, "modifier_dark_carnival_channel_outpost_complete")
		or NPC.HasModifier(npc, "modifier_dark_carnival_teleport_then_delete") then
		run.obj_done = run.obj_done or {}
		run.obj_done[npc] = true
		return true
	end
	if run.obj_done and run.obj_done[npc] then return true end
	local st_e = Enum.ModifierState
	if (st_e and st_e.MODIFIER_STATE_UNSELECTABLE and NPC.HasState(npc, st_e.MODIFIER_STATE_UNSELECTABLE))
		or (st_e and st_e.MODIFIER_STATE_OUT_OF_GAME and NPC.HasState(npc, st_e.MODIFIER_STATE_OUT_OF_GAME)) then
		run.obj_done = run.obj_done or {}
		run.obj_done[npc] = true
		return true
	end
	for _, m in ipairs(NPC.GetModifiers(npc) or {}) do
		local mn = (Modifier.GetName(m) or ""):lower()
		if mn:find("complete", 1, true) or mn:find("captured", 1, true) or mn:find("finished", 1, true)
			or mn:find("claimed", 1, true) or mn:find("disabled", 1, true) then
			run.obj_done = run.obj_done or {}
			run.obj_done[npc] = true
			return true
		end
	end
	return false
end

local function carrying_crystal(hero)
	return hero ~= nil and NPC.HasModifier(hero, "modifier_dark_carnival_retrieval_carrier")
end

local function crystal_vip(hero)
	local vip = closest(hero, alive_named(OPT .. "escort_vip"))
		or closest(hero, alive_named(OPT .. "retrieval_vip"))
		or closest(hero, alive_named(OPT .. "defend_vip"))
	if vip then return vip end
	local hpos = Entity.GetAbsOrigin(hero)
	local best, best_d = nil, math.huge
	for _, npc in ipairs(fight.world()) do
		if Entities.Contains(npc) and Entity.IsAlive(npc) and not Entity.IsDormant(npc) and not NPC.IsHero(npc) then
			local nm = (NPC.GetUnitName(npc) or ""):lower()
			if nm:find("dark_carnival", 1, true) and (nm:find("retrieval_vip", 1, true) or nm:find("escort_vip", 1, true) or nm:find("defend_vip", 1, true)) then
				local d = (Entity.GetAbsOrigin(npc) - hpos):Length2D()
				if d < best_d then best, best_d = npc, d end
			end
		end
	end
	return best
end

function ext.crystal_route(pos, crystal, vip, exit, left, speed, hp, units, limit, reserve)
	local target = crystal or vip
	if not target then return false, "no destination" end
	local distance = (target - pos):Length2D()
	local route = distance
	if crystal and vip then route = route + (vip - crystal):Length2D() end
	if exit then route = route + (exit - (vip or target)):Length2D() end
	local slack = (crystal and (5 + (reserve or 0)) or 2.5) + (hp < 0.5 and 3 or 0)
	if left and left < 1.32 * route / math.max(200, speed or 300) + slack then return false, "clock" end
	if not crystal and distance < 195 and hp >= 0.26 then return true end
	local dx = (target.x - pos.x) / math.max(1, distance)
	local dy = (target.y - pos.y) / math.max(1, distance)
	local path, close = 0, 0
	for _, u in ipairs(units) do
		if u.visible ~= false and not (u.decoy or u.prio_destroy) then
			local x, y = u.x - pos.x, u.y - pos.y
			local weight = math.max(u.big and 2 or 0.62, u.weight or 1)
			if x * x + y * y < 225625 then close = close + weight end
			x, y = x + (u.vx or 0) * 0.45, y + (u.vy or 0) * 0.45
			local fwd = x * dx + y * dy
			if fwd > 0 and fwd < math.min(940, distance + 150) and math.abs(x * dy - y * dx) < 235 then
				path = path + weight
			end
		end
	end
	if close > limit * (hp < 0.62 and 1.18 or 1.68) then return false, "crowd" end
	if path > limit * (hp < 0.62 and 0.93 or 1.37) then return false, "blocked" end
	return true
end

function ext.crystal_budget(hero, t, left, speed)
	local p = run.crystal_budget
	if not p or p.hero ~= hero or p.room ~= run.encounter or (p.t and t < p.t) or (left and p.left and left > p.left + 4) then
		p = {hero = hero, room = run.encounter, oyo = ext.has_relic(hero, "oyo_malt_draught")}
		run.crystal_budget = p
	end
	local s = math.max(200, speed or 300)
	if p.oyo and p.last and p.last ~= s then
		local ratio = math.max(p.last, s) / math.min(p.last, s)
		if ratio >= 1.23 and ratio <= 1.49 and t - p.t <= 4 then
			p.average, p.until_t = (s + p.last) * 0.5, t + 4
		end
	end
	p.t, p.left, p.last = t, left, s
	if p.average and t <= p.until_t and s >= p.average * 0.78 then s = p.average end
	if p.cap then s = math.min(s, p.cap) end
	return s, p.cap and 3.5 or 0
end

function ext.pause_crystal(t, why, speed)
	local w = run.crystal_wait
	if not (w and w.room == run.encounter and t >= w.at and t < w.until_t) then
		run.crystal_wait = {at = t, until_t = t + 2.25, room = run.encounter}
		local b = run.crystal_budget
		if not (b and b.cap and why == "clock") then log("crystal: pause", why) end
		if b and why == "clock" then b.cap = b.cap or speed end
	end
	return false
end

local function ally_crystal_carriers(hero)
	local out = {}
	local team = Entity.GetTeamNum(hero)
	for _, h in ipairs(fight.heroes()) do
		if h and h ~= hero and Entity.IsEntity(h) and Entity.IsAlive(h) and not Entity.IsDormant(h)
			and Entity.GetTeamNum(h) == team and not NPC.IsIllusion(h) then
			local has_c = NPC.HasModifier(h, "modifier_dark_carnival_retrieval_carrier")
			if not has_c then
				for _, m in ipairs(NPC.GetModifiers(h) or {}) do
					local mn = (Modifier.GetName(m) or ""):lower()
					if mn:find("retrieval_carrier", 1, true) or mn:find("crystal_carrier", 1, true) then
						has_c = true
						break
					end
				end
			end
			if has_c then out[#out + 1] = h end
		end
	end
	return out
end

local function optional_safe(hero)
	if not wants("Survive") or wants("DefeatBoss") or backstage_open() or run.survive_boss then return false end
	local left = phase_left()
	if not left or left <= 5 or (run.exit_commit_until and now() < run.exit_commit_until) then return false end
	local exit = exit_spot(hero)
	if not exit then return false end
	local hp = hp_frac(hero)
	local pos = Entity.GetAbsOrigin(hero)
	local travel = plates.travel_time(hero, pos, exit)
	if left <= travel + 5 then return false end
	if carrying_crystal(hero) then
		if hp < 0.36 then return false end
		local near_c = fight.enemies(hero, pos, 650)
		if crowd_weight(hero, near_c, 650) > engage_limit(hero, hp) * 1.35 then return false end
		local vip = crystal_vip(hero)
		if not vip or not Entities.Contains(vip) then return false end
		local vpos = Entity.GetAbsOrigin(vip)
		return left > plates.travel_time(hero, pos, vpos) + plates.travel_time(hero, vpos, exit) + 6
	end
	local near_hold = false
	for _, nm in ipairs({OPT .. "capture_point", OPT .. "defend_vip", OPT .. "channel_outpost"}) do
		local is_outpost = (nm == OPT .. "channel_outpost")
		local c = closest(hero, alive_named(nm), function(u)
			if is_outpost then return outpost_done(u) end
			return NPC.HasModifier(u, "modifier_dark_carnival_teleport_then_delete")
				or NPC.HasModifier(u, "modifier_dark_carnival_capture_point_complete")
			end)
		if c and (Entity.GetAbsOrigin(c) - pos):Length2D() <= 580 then near_hold = true; break end
	end
	if not near_hold then
		for _, npc in ipairs(fight.world()) do
			if Entities.Contains(npc) and Entity.IsAlive(npc) and not Entity.IsDormant(npc) and not NPC.IsHero(npc) then
				local o = Entity.GetAbsOrigin(npc)
				if (o - pos):Length2D() <= 580 then
					local nm = (NPC.GetUnitName(npc) or ""):lower()
					if nm:find("dark_carnival", 1, true) and (nm:find("capture", 1, true) or nm:find("control_point", 1, true) or nm:find("defend", 1, true)) then
						near_hold = true; break
					elseif nm == "npc_dota_thinker" then
						local fm = first_modifier(npc):lower()
						if (fm:find("capture_point", 1, true) or fm:find("defend_vip", 1, true)) and not fm:find("complete", 1, true) then
							near_hold = true; break
						end
					end
				end
			end
		end
	end
	if hp < (near_hold and 0.28 or 0.42) then return false end
	local near = fight.enemies(hero, pos, 520)
	local cw_mul = near_hold and 2.25 or 1.15
	if #near > 0 and crowd_weight(hero, near, 460) > engage_limit(hero, hp) * cw_mul then
		return false
	end
	local near_active = near_hold
	if not near_active then
		local cb = closest(hero, alive_named(OPT .. "press_button"))
		if cb and (Entity.GetAbsOrigin(cb) - pos):Length2D() <= 320 then near_active = true end
	end
	return left > travel + (near_active and 16 or 26)
end

function spot.party_allies(hero, center, radius)
	local out = {}
	local team = Entity.GetTeamNum(hero)
	for _, h in ipairs(fight.heroes()) do
		if h and Entity.IsEntity(h) and Entity.IsAlive(h) and not Entity.IsDormant(h)
			and Entity.GetTeamNum(h) == team and not NPC.IsIllusion(h) then
			local hp_pos = Entity.GetAbsOrigin(h)
			if not center or not radius or (hp_pos - center):Length2D() <= radius then
				local mx = math.max(1, Entity.GetMaxHealth(h) or 1)
				local cur = Entity.GetHealth(h) or 0
				out[#out + 1] = {
					hero = h,
					id = Entity.GetIndex(h),
					pos = hp_pos,
					hp = cur / mx,
					max_hp = mx,
					melee = (NPC.GetAttackRange(h) or 150) <= 260,
					is_me = (h == hero),
				}
			end
		end
	end
	table.sort(out, function(a, b) return a.id < b.id end)
	return out
end

function spot.assign_pads(hero, pads, lock_r, max_team_r)
	if #pads == 0 then return nil, {} end
	local plist = {}
	local cx, cy = 0, 0
	for _, p in ipairs(pads) do
		local po = Entity.GetAbsOrigin(p)
		cx, cy = cx + po.x, cy + po.y
		plist[#plist + 1] = {npc = p, id = Entity.GetIndex(p), pos = po}
	end
	cx, cy = cx / #plist, cy / #plist
	table.sort(plist, function(a, b)
		if math.abs(a.pos.x - b.pos.x) > 8 then return a.pos.x < b.pos.x end
		if math.abs(a.pos.y - b.pos.y) > 8 then return a.pos.y < b.pos.y end
		return a.id < b.id
	end)
	local allies = spot.party_allies(hero, Vector(cx, cy, Entity.GetAbsOrigin(hero).z), max_team_r or 2800)
	local taken_pad, taken_hero = {}, {}
	local assigned = {}
	local lr = lock_r or 120
	for _, pe in ipairs(plist) do
		local best_a, best_d = nil, math.huge
		for _, ae in ipairs(allies) do
			if not taken_hero[ae.id] then
				local d = (ae.pos - pe.pos):Length2D()
				if d <= lr and (d < best_d - 4 or (math.abs(d - best_d) <= 4 and (not best_a or ae.id < best_a.id))) then
					best_a, best_d = ae, d
				end
			end
		end
		if best_a then
			taken_pad[pe.id] = true
			taken_hero[best_a.id] = true
			assigned[pe.npc] = best_a
		end
	end
	local pairs_cand = {}
	for _, pe in ipairs(plist) do
		if not taken_pad[pe.id] then
			for _, ae in ipairs(allies) do
				if not taken_hero[ae.id] then
					local d = (ae.pos - pe.pos):Length2D()
					local sc = d + (ae.hp < 0.35 and 950 or 0)
					pairs_cand[#pairs_cand + 1] = {pe = pe, ae = ae, sc = sc}
				end
			end
		end
	end
	table.sort(pairs_cand, function(a, b)
		if math.abs(a.sc - b.sc) > 8 then return a.sc < b.sc end
		if a.pe.id ~= b.pe.id then return a.pe.id < b.pe.id end
		return a.ae.id < b.ae.id
	end)
	for _, pr in ipairs(pairs_cand) do
		if not taken_pad[pr.pe.id] and not taken_hero[pr.ae.id] then
			taken_pad[pr.pe.id] = true
			taken_hero[pr.ae.id] = true
			assigned[pr.pe.npc] = pr.ae
		end
	end
	local my_id = Entity.GetIndex(hero)
	for npc, ae in pairs(assigned) do
		if ae.id == my_id then return npc, assigned end
	end
	return nil, assigned
end

function spot.ring_role(hero, center, hold_r)
	local pos = Entity.GetAbsOrigin(hero)
	local hp = hp_frac(hero)
	local t = now()
	local close_e = ui.fight:Get() and #fight.enemies(hero, pos, 275) or 0
	local ring_e = ui.fight:Get() and #fight.enemies(hero, pos, 430) or 0
	local overwhelmed = hp < 0.44
		or (close_e >= 4 and hp < 0.72)
		or (ring_e >= 7 and hp < 0.62)
		or (close_e >= 3 and hp < 0.56)
	if overwhelmed then
		run.cap_peel_until = t + 2.2
	end
	local party_on = not ui.party_roles or ui.party_roles:Get()
	if not party_on then
		if t < (run.cap_peel_until or 0) and (hp < 0.58 or close_e >= 4) then
			return "peel"
		end
		return "capture"
	end
	local allies = spot.party_allies(hero, center, 1900)
	if #allies <= 2 then
		if t < (run.cap_peel_until or 0) and (hp < 0.56 or close_e >= 4) then
			return "peel"
		end
		return "capture"
	end
	local my_id = Entity.GetIndex(hero)
	local scored = {}
	local healthy_in_ring = 0
	for _, ae in ipairs(allies) do
		local da = (ae.pos - center):Length2D()
		local ae_close = #fight.enemies(hero, ae.pos, 275)
		local ae_bad = ae.hp < 0.44 or (ae_close >= 4 and ae.hp < 0.70)
		local in_ring = da <= hold_r + 45
		if in_ring and not ae_bad then healthy_in_ring = healthy_in_ring + 1 end
		local sc = (in_ring and 1400 or 0)
			- (ae_bad and 2200 or 0)
			+ (ae.melee and 180 or 0)
			+ math.min(400, ae.max_hp * 0.08)
			+ ae.hp * 320
			- da * 0.55
		scored[#scored + 1] = {ae = ae, sc = sc, bad = ae_bad, in_ring = in_ring}
	end
	table.sort(scored, function(a, b)
		if math.abs(a.sc - b.sc) > 18 then return a.sc > b.sc end
		return a.ae.id < b.ae.id
	end)
	local want_cap = math.min(2, #scored)
	local my_is_cap = false
	for i = 1, want_cap do
		if scored[i].ae.id == my_id then my_is_cap = true; break end
	end
	if t < (run.cap_peel_until or 0) and (hp < 0.58 or close_e >= 3) then
		return "peel"
	end
	if my_is_cap then return "capture" end
	if healthy_in_ring < 2 and hp >= 0.52 and scored[want_cap + 1] and scored[want_cap + 1].ae.id == my_id
		and (scored[1].bad or (scored[2] and scored[2].bad)) then
		return "capture"
	end
	return "guard"
end

function spot.guard_perimeter(hero, center, inner_r, outer_r, detail_tag)
	local pos = Entity.GetAbsOrigin(hero)
	local d_c = (center - pos):Length2D()
	local enemies = ui.fight:Get() and fight.enemies(hero, center, outer_r + 280) or {}
	if #enemies > 0 then
		local best_u, best_d = nil, math.huge
		for _, u in ipairs(enemies) do
			if u.visible ~= false then
				local du = fight.dist(center.x, center.y, u.x, u.y)
				if du < best_d then best_u, best_d = u, du end
			end
		end
		if best_u then
			local local_e = fight.enemies(hero, pos, 950)
			if #local_e > 0 then
				local tgt_v = Vector(best_u.x, best_u.y, pos.z)
				local pull_pt = d_c > outer_r + 180 and center or tgt_v
				combat_step(hero, local_e, pull_pt, d_c > outer_r + 180 and 3.0 or 1.4)
				set_task("optional", detail_tag or "guard")
				return true
			end
			walk_to(Vector(best_u.x, best_u.y, pos.z), false)
			set_task("optional", detail_tag or "guard")
			return true
		end
	end
	local ring_d = (inner_r + outer_r) * 0.5
	local ang = ((Entity.GetIndex(hero) * 1.91) % (math.pi * 2))
	local guard_pt = spot.snap_walkable and spot.snap_walkable(
		Vector(center.x + math.cos(ang) * ring_d, center.y + math.sin(ang) * ring_d, pos.z), 180)
		or Vector(center.x + math.cos(ang) * ring_d, center.y + math.sin(ang) * ring_d, pos.z)
	if (guard_pt - pos):Length2D() > 110 then
		walk_to(guard_pt, false)
	end
	set_task("optional", detail_tag or "guard")
	return true
end

local function outpost_chan_guard(hero)
	local op = run.op_target
	if not op or not __hero_channel_like(hero) then
		run.op_hp = nil
		return false
	end
	if not (Entities.Contains(op) and Entity.IsAlive(op)) or outpost_done(op) then
		run.op_target, run.op_hp = nil, nil
		__reset_pchan(1.0)
		return false
	end
	local pos = Entity.GetAbsOrigin(hero)
	local opos = Entity.GetAbsOrigin(op)
	if (opos - pos):Length2D() > 450 then return false end
	if run.channel_wait and run.channel_wait.npc == op and not optional_safe(hero) then
		run.channel_wait, run.op_hp, run.op_target = nil, nil, nil
		__reset_pchan()
		order(ORDER.DOTA_UNIT_ORDER_STOP)
		return true
	end
	if not ui.fight:Get() then return false end
	local hp, t = hp_frac(hero), now()
	local oh = run.op_hp
	if not oh or t - oh.t > 1.5 then
		oh = {hp = hp, t = t}
		run.op_hp = oh
	end
	local foes = fight.enemies(hero, opos, 650)
	if #foes == 0 then return false end
	local close, big = 0, false
	for _, f in ipairs(foes) do
		local d = fight.dist(pos.x, pos.y, f.x, f.y)
		if d <= 350 then close = close + 1 end
		if f.big and d <= 500 then big = true end
	end
	if hp >= 0.45 and close < 3 and not big and oh.hp - hp < 0.12 then return false end
	log("outpost: channel danger, clearing", string.format("hp=%.2f close=%d big=%s", hp, close, tostring(big)))
	__reset_pchan()
	run.channel_wait, run.op_hp, run.op_clear = nil, nil, nil
	combat_step(hero, foes, nil, 1.2, opos)
	set_task("optional", "outpost_clear")
	return true
end

local function optional_step(hero)
	if not optional_safe(hero) then return false end
	local pos = Entity.GetAbsOrigin(hero)
	if carrying_crystal(hero) then
		run.had_crystal_at = now()
		local vip = crystal_vip(hero)
		if vip and Entities.Contains(vip) then
			local vpos = Entity.GetAbsOrigin(vip)
			local vd = (vpos - pos):Length2D()
			if ui.items:Get() and vd > 260 then
				local mana_now = NPC.GetMana(hero)
				for _, spd_name in ipairs({"item_phase_boots", "item_dc_boots_of_bearing", "item_boots_of_bearing", "item_ancient_janggo", "item_dc_mistwoods_striders"}) do
					local sb = NPC.GetItem(hero, spd_name, true)
					if sb and not (Ability.IsPassive and Ability.IsPassive(sb)) and Ability.IsCastable(sb, mana_now) then
						Ability.CastNoTarget(sb, false, ext.enabled(), true, TAG)
						break
					end
				end
			end
			if vd > 190 then
				objective_walk(hero, vpos, 110, {smooth_walk = true, min_smooth_hp = 0.24, max_cp = 0.06, pull = 3.2})
			else
				move_to(vpos, false)
			end
			set_task("optional", "crystal")
			return true
		end
		return false
	end
	if not TEAM.optional_group_ok(hero, pos) then return false end
	local inv_state = Enum.ModifierState and Enum.ModifierState.MODIFIER_STATE_INVULNERABLE or 8
	local cage = closest(hero, alive_named(OPT .. "rescue_prison"), function(npc)
		return NPC.HasState(npc, inv_state) or NPC.HasModifier(npc, "modifier_dark_carnival_teleport_then_delete")
	end)
	if cage then
		local bnpc, _, binv = spot.find_any_boss(hero, pos)
		if bnpc and not binv and hp_frac(hero) >= 0.35 and hp_frac(bnpc) <= 0.4 then
			cage = nil
		end
	end
	if cage then
		set_task("optional", "rescue")
		local cpos = Entity.GetAbsOrigin(cage)
		local cd = (cpos - pos):Length2D()
		local ar = math.max(150, NPC.GetAttackRange(hero) or 150)
		if cd > ar + 140 then
			objective_walk(hero, cpos, math.max(120, ar - 40))
		else
			if ui.fight:Get() and fight_step then
				local near_m = fight.enemies(hero, pos, 560)
				if #near_m > 0 then
					pcall(fight_step, hero, near_m, true, true, {kiting = false, max_cp = 0.25})
				end
			end
			attack(cage)
		end
		return true
	end
	local outposts = alive_named(OPT .. "channel_outpost")
	if #outposts == 0 then
		for _, npc in ipairs(fight.world()) do
			if Entities.Contains(npc) and Entity.IsAlive(npc) and not Entity.IsDormant(npc) and not NPC.IsHero(npc) then
				local nm = (NPC.GetUnitName(npc) or ""):lower()
				if nm:find("npc_dota_watch_tower", 1, true) or nm:find("watch_tower", 1, true) then
				elseif (nm:find("dark_carnival", 1, true) and nm:find("outpost", 1, true))
					or nm:find("outpost", 1, true) then
					outposts[#outposts + 1] = npc
				end
			end
		end
	end
	if #outposts > 0 and run.outposts_cleared ~= (run.encounter or "") .. "@" .. tostring(run.stage_start_at) then
		local all_ops_done = true
		for _, op in ipairs(outposts) do
			if not outpost_done(op) then all_ops_done = false break end
		end
		if all_ops_done and run.channel_wait then
			run.channel_wait = nil
			__reset_pchan(1.0)
			log("outpost: all done -> drop channel wait")
		end
		if not all_ops_done and __hero_channel_like(hero) then
			local hp_ch_now = hp_frac(hero)
			local foes_now = ui.fight:Get() and fight.enemies(hero, pos, 520) or {}
			if hp_ch_now <= 0.32 or #foes_now >= 10 or (#foes_now >= 6 and hp_ch_now <= 0.62) then
				__reset_pchan()
				run.channel_wait = nil
				run.outpost_abort_at = now()
				local cx, cy = 0, 0
				for _, f in ipairs(foes_now) do cx = cx + f.x; cy = cy + f.y end
				local away = pos
				if #foes_now > 0 then
					cx, cy = cx / #foes_now, cy / #foes_now
					local ang = math.atan(pos.y - cy, pos.x - cx)
					away = Vector(pos.x + math.cos(ang) * 750, pos.y + math.sin(ang) * 750, pos.z)
				end
				log("outpost: abort channel, retreat", string.format("hp=%.2f foes=%d", hp_ch_now, #foes_now))
				set_task("retreat")
				move_to(away, false)
				return true
			end
			if run.channel_wait then
				run.channel_wait.was_chan = true
				run.channel_wait.chan_start = run.channel_wait.chan_start or now()
			end
			set_task("optional", "channel")
			return true
		end
		if run.channel_wait and run.channel_wait.was_chan and run.channel_wait.npc then
			local cw_prev = run.channel_wait
			local chan_dur = now() - (cw_prev.chan_start or now())
			run.channel_wait = nil
			if __reset_pchan then __reset_pchan() end
			local cp_ok = Entities.Contains(cw_prev.npc)
			if cp_ok then
				log("outpost: channel end", string.format("idx=%d dur=%.1f done=%s mod=%s", Entity.GetIndex(cw_prev.npc), chan_dur,
					tostring(outpost_done(cw_prev.npc)), tostring(NPC.HasModifier(cw_prev.npc, "modifier_dark_carnival_channel_outpost_complete"))))
			end
			if chan_dur >= 2.2 and not NPC.IsStunned(hero) then
				run.obj_done = run.obj_done or {}
				run.obj_done[cw_prev.npc] = true
				if cp_ok then log("outpost: done via chan", string.format("idx=%d dur=%.1f", Entity.GetIndex(cw_prev.npc), chan_dur)) end
			end
		end
		local spell = shared.hero_spell(hero, "ability_dark_carnival_channel_outpost")
			or shared.hero_spell(hero, "ability_capture")
		local op_done = outpost_done
		local party_on = not ui.party_roles or ui.party_roles:Get()
		local inc_ops = {}
		for _, op in ipairs(outposts) do
			if not op_done(op) then inc_ops[#inc_ops + 1] = op end
		end
		local free = nil
		for _, op in ipairs(inc_ops) do
			if op == run.op_target then free = op end
		end
		local near_empty = closest(hero, inc_ops, function(npc) return held(npc, 260, hero) end)
		if free then
		elseif near_empty and (Entity.GetAbsOrigin(near_empty) - pos):Length2D() <= 480 then
			free = near_empty
		elseif party_on and #inc_ops > 0 then
			local my_op = spot.assign_pads(hero, inc_ops, 200, 2600)
			if my_op then
				free = my_op
			else
				if near_empty then
					free = near_empty
				else
					local g_op = closest(hero, inc_ops)
					if g_op then
						return spot.guard_perimeter(hero, Entity.GetAbsOrigin(g_op), 210, 460, "guard")
					end
				end
			end
		else
			free = closest(hero, inc_ops, function(npc) return held(npc, 200, hero) end) or closest(hero, inc_ops)
		end
		if free then
			run.op_target = free
			local fpos = Entity.GetAbsOrigin(free)
			local d = (fpos - pos):Length2D()
			local t_now = now()
			local hp_ch = hp_frac(hero)
			local cw = run.channel_wait
			if cw and cw.npc == free and cw.hp0 and not NPC.IsChannellingAbility(hero)
				and Entity.GetHealth(hero) < math.min(cw.hp0 - 0.12 * cw.maxhp, 0.52 * cw.maxhp) then
				run.channel_wait, cw = nil, nil
				local foes_h = ui.fight:Get() and fight.enemies(hero, pos, 900) or {}
				log("outpost: under fire, no channel", #foes_h)
				if #foes_h > 0 then
					combat_step(hero, foes_h, nil, 1.2, fpos)
					set_task("optional", "outpost_clear")
					return true
				end
			end
			if cw and cw.npc == free and t_now < cw.until_t and d <= 480 and hp_ch >= 0.28 then
				set_task("optional", "channel")
				return true
			end
			if d > 380 then
				objective_walk(hero, fpos, 260, {smooth_walk = true})
				set_task("optional", "channel")
				return true
			end
			local near_mobs = ui.fight:Get() and fight.enemies(hero, fpos, 650) or {}
			local oc = run.op_clear
			if #near_mobs == 0 or not oc or oc.npc ~= free then
				oc = {npc = free, t = t_now}
				run.op_clear = oc
			end
			if #near_mobs > 0 and t_now - oc.t < 8 then
				run.channel_wait = nil
				combat_step(hero, near_mobs, nil, 1.2, fpos)
				set_task("optional", "outpost_clear")
				return true
			end
			local can_spell = spell ~= nil and Ability.IsCastable(spell, NPC.GetMana(hero))
			if d > 165 and not (can_spell and d <= 220) and not stalled(pos, fpos, 1.8) then
				move_to(fpos, false)
				run.channel_wait = {npc = free, until_t = t_now + 0.45}
				set_task("optional", "channel")
				return true
			end
			run.op_tries = run.op_tries or {}
			local tries = (run.op_tries[free] or 0) + 1
			run.op_tries[free] = tries
			local op_idx = Entity.GetIndex(free)
			if tries >= 7 then
				run.obj_done = run.obj_done or {}
				run.obj_done[free] = true
				run.channel_wait = nil
				Log.Write(string.format("[SelfPlay] outpost: %d попыток без сигнала завершения — считаем захваченным, идём дальше", tries - 1))
				log("outpost: done via tries", string.format("idx=%d", op_idx))
				set_task("optional", "outpost")
				return true
			end
			run.last_move = nil
			local mode_lbl = "interact43"
			if tries == 1 or tries == 5 then
				if not order_interact(free) then
					order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, free, nil, nil, true)
					mode_lbl = "attack_fb"
				end
			elseif (tries == 2 or tries == 6) and can_spell then
				Ability.CastTarget(spell, free, false, ext.enabled(), true, TAG)
				mode_lbl = Ability.GetName(spell) or "cast_capture"
			elseif tries == 2 or tries == 4 then
				if tries == 4 and d > 105 then move_to(fpos, false) end
				order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, free, nil, nil, true)
				mode_lbl = "attack"
			else
				order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_TARGET, free, nil, nil, true)
				mode_lbl = "move_target"
			end
			log("channel: outpost", mode_lbl, string.format("idx=%d d=%.0f try=%d", op_idx, d, tries))
			run.channel_wait = {npc = free, until_t = t_now + 1.6, hp0 = Entity.GetHealth(hero), maxhp = math.max(1, Entity.GetMaxHealth(hero))}
			set_task("optional", "channel")
			return true
		end
	end
	local all_crystals = {}
	for _, npc in ipairs(alive_named(OPT .. "retrieval_object")) do
		if not NPC.HasModifier(npc, "modifier_dark_carnival_teleport_then_delete") then
			all_crystals[#all_crystals + 1] = npc
		end
	end
	if #all_crystals > 0 then
		local t_cr = now()
		if run.crystal_click_t and run.crystal_click_t > t_cr + 10 then run.crystal_click_t = 0 end
		if run.crystal_yield_until and run.crystal_yield_until > t_cr + 20 then run.crystal_yield_until = nil end
		if run.had_crystal_at and run.had_crystal_at > t_cr + 10 then run.had_crystal_at = nil end
		local carriers = ally_crystal_carriers(hero)
		if run.had_crystal_at and t_cr - run.had_crystal_at < 6.0 and #carriers > 0 then
			run.crystal_yield_until = t_cr + 6.5
		end
		local function crystal_taken_by_ally(npc)
			local cp = Entity.GetAbsOrigin(npc)
			for _, a in ipairs(carriers) do
				if (Entity.GetAbsOrigin(a) - cp):Length2D() <= 280 then return true end
			end
			for _, m in ipairs(NPC.GetModifiers(npc) or {}) do
				local mn = (Modifier.GetName(m) or ""):lower()
				if mn:find("carrier", 1, true) or mn:find("carried", 1, true)
					or mn:find("attached", 1, true) or mn:find("picked_up", 1, true) then
					return true
				end
			end
			return false
		end
		local free_crystals = {}
		if #carriers < #all_crystals then
			for _, npc in ipairs(all_crystals) do
				if not crystal_taken_by_ally(npc) then
					free_crystals[#free_crystals + 1] = npc
				end
			end
		end
		if #free_crystals > 0 and (not run.crystal_yield_until or t_cr >= run.crystal_yield_until or #carriers == 0) then
			local cwt = run.crystal_wait
			local paused_c = (ui.ported_extra == nil or ui.ported_extra:Get()) and cwt and cwt.room == run.encounter and t_cr >= cwt.at and t_cr < cwt.until_t
			local vip_c, exit_c = crystal_vip(hero), exit_spot(hero)
			local dest_c = vip_c and Entity.GetAbsOrigin(vip_c)
			local left_c, hp_c = phase_left(), hp_frac(hero)
			local foes_c = fight.enemies(hero, pos, 1020)
			local lim_c = engage_limit(hero, hp_c)
			local speed_c, reserve_c = ext.crystal_budget(hero, t_cr, left_c, NPC.GetMoveSpeed(hero))
			local why_c
			local function bad_route(npc)
				if not (ui.ported_extra == nil or ui.ported_extra:Get()) then return false end
				local ok, why = ext.crystal_route(pos, Entity.GetAbsOrigin(npc), dest_c, exit_c, left_c, speed_c, hp_c, foes_c, lim_c, reserve_c)
				if not ok and why_c ~= "clock" then why_c = why end
				return not ok
			end
			local crystal = not paused_c and (closest(hero, free_crystals, function(npc)
				if #free_crystals > 1 and held(npc, 145, hero) and (Entity.GetAbsOrigin(npc) - pos):Length2D() > 240 then
					return true
				end
				return bad_route(npc)
			end) or closest(hero, free_crystals, bad_route))
			if not crystal and not paused_c and why_c and (ui.ported_extra == nil or ui.ported_extra:Get()) then ext.pause_crystal(t_cr, why_c, speed_c) end
			if crystal and run.crystal_budget then run.crystal_budget.cap = nil end
			if crystal then
				set_task("optional", "crystal")
				local crp = Entity.GetAbsOrigin(crystal)
				local crd = (crp - pos):Length2D()
				if crd > 210 then
					objective_walk(hero, crp, 155, {smooth_walk = true, min_smooth_hp = 0.30, max_cp = 0.08, pull = 2.4})
				elseif t_cr >= (run.crystal_click_t or 0) then
					run.crystal_click_t = t_cr + 0.75
					talk_to(crystal)
				end
				return true
			end
		end
	end
	local buttons = alive_named(OPT .. "press_button")
	if #buttons > 0 then
		local active_btns = {}
		for _, b in ipairs(buttons) do
			if not NPC.HasModifier(b, "modifier_dark_carnival_teleport_then_delete") then
				active_btns[#active_btns + 1] = b
			end
		end
		if #active_btns > 0 then
			local party_on = not ui.party_roles or ui.party_roles:Get()
			if party_on then
				local my_btn = spot.assign_pads(hero, active_btns, 118, 2800)
				if my_btn and held(my_btn, 92, hero) then
					my_btn = closest(hero, active_btns, function(b) return held(b, 92, hero) end)
				end
				if my_btn then
					objective_walk(hero, Entity.GetAbsOrigin(my_btn), 24, {circle_hold = true, hold_r = 28, center_r = 14, exact_pad = true})
					set_task("optional", "button")
					return true
				end
				local g_btn = closest(hero, active_btns)
				if g_btn then
					return spot.guard_perimeter(hero, Entity.GetAbsOrigin(g_btn), 210, 430, "guard")
				end
			else
				local staying_btn = closest(hero, active_btns, function(npc)
					return (Entity.GetAbsOrigin(npc) - pos):Length2D() > 110 or held(npc, 120, hero)
				end)
				local free_btn = staying_btn or closest(hero, active_btns, function(npc)
					return held(npc, 120, hero)
				end)
				if free_btn then
					objective_walk(hero, Entity.GetAbsOrigin(free_btn), 24, {circle_hold = true, hold_r = 28, center_r = 14, exact_pad = true})
					set_task("optional", "button")
					return true
				end
			end
		end
	end
	local function pt_done(npc)
		if NPC.HasModifier(npc, "modifier_dark_carnival_teleport_then_delete") then return true end
		if NPC.HasModifier(npc, "modifier_dark_carnival_capture_point_complete") then return true end
		for mi = 0, 10 do
			local m = NPC.GetModifierByIndex(npc, mi)
			if not m then break end
			local mn = (Modifier.GetName(m) or ""):lower()
			if mn:find("complete", 1, true) or mn:find("captured", 1, true) then return true end
		end
		return false
	end
	local def_pt = closest(hero, alive_named(OPT .. "defend_vip"), pt_done)
	if def_pt then
		local dp = Entity.GetAbsOrigin(def_pt)
		local role = spot.ring_role(hero, dp, 225)
		if role == "peel" then
			local pe = ui.fight:Get() and fight.enemies(hero, pos, 950) or {}
			if #pe > 0 then
				combat_step(hero, pe, dp, 1.4)
			else
				objective_walk(hero, dp, 210, {circle_hold = true, hold_r = 225, center_r = 95})
			end
			set_task("optional", "peel")
			return true
		elseif role == "guard" then
			return spot.guard_perimeter(hero, dp, 280, 560, "guard")
		end
		local de = ui.fight:Get() and fight.enemies(hero, dp, 900) or {}
		if #de > 0 and hp_frac(hero) >= 0.35 then
			combat_step(hero, de, dp, 1.2)
		else
			objective_walk(hero, dp, 210, {circle_hold = true, hold_r = 225, center_r = 95})
		end
		set_task("optional", "defend")
		return true
	end
	local cap_list = alive_named(OPT .. "capture_point")
	if #cap_list == 0 then
		for _, npc in ipairs(fight.world()) do
			if Entity.IsAlive(npc) and not Entity.IsDormant(npc) and not NPC.IsHero(npc) then
				local nm = (NPC.GetUnitName(npc) or ""):lower()
				if nm:find("dark_carnival", 1, true) and (nm:find("capture", 1, true) or nm:find("control_point", 1, true) or nm:find("defend_point", 1, true)) then
					cap_list[#cap_list + 1] = npc
				elseif nm == "npc_dota_thinker" then
					local fm = (first_modifier(npc) or ""):lower()
					if fm:find("capture_point", 1, true) and not fm:find("complete", 1, true) then
						cap_list[#cap_list + 1] = npc
					end
				end
			end
		end
	end
	local cap_pt = closest(hero, cap_list, pt_done)
	if cap_pt then
		local cp = Entity.GetAbsOrigin(cap_pt)
		local role = spot.ring_role(hero, cp, 155)
		if role == "peel" then
			local pe = ui.fight:Get() and fight.enemies(hero, pos, 950) or {}
			if #pe > 0 then
				combat_step(hero, pe, cp, 1.35)
			else
				objective_walk(hero, cp, 145, {circle_hold = true, hold_r = 155, center_r = 65})
			end
			set_task("optional", "peel")
			return true
		elseif role == "guard" then
			return spot.guard_perimeter(hero, cp, 240, 520, "guard")
		end
		objective_walk(hero, cp, 145, {circle_hold = true, hold_r = 155, center_r = 65})
		set_task("optional", "capture")
		return true
	end
	local vip = closest(hero, alive_named(OPT .. "escort_vip"), function(npc) return NPC.HasModifier(npc, "modifier_dark_carnival_teleport_then_delete") end)
	if vip and not NPC.HasModifier(vip, "modifier_dark_carnival_retrieval_vip") then
		set_task("optional", "escort")
		local t_esc = now()
		local vpos = Entity.GetAbsOrigin(vip)
		local d = (vpos - pos):Length2D()
		run.escort_rocks = run.escort_rocks or {}

		local rock_npc, rock_pos, rock_d = nil, nil, math.huge
		for _, npc in ipairs(fight.world()) do
			if npc ~= vip and Entity.IsAlive(npc) then
				local nm = (NPC.GetUnitName(npc) or ""):lower()
				if not NPC.HasModifier(npc, "modifier_dark_carnival_teleport_then_delete") then
					local is_rock = nm == (OPT .. "escort_crystal")
						or nm == (OPT .. "retrieval_object")
						or (nm:find("dark_carnival", 1, true) and (
							(nm:find("escort", 1, true) and not nm:find("vip", 1, true))
							or nm:find("crystal", 1, true)
							or nm:find("escort_gem", 1, true)
							or nm:find("gem_node", 1, true)
							or nm:find("shard", 1, true)
							or nm:find("mineral", 1, true)
							or nm:find("ore_node", 1, true)
						))
					if is_rock then
						local idx = Entity.GetIndex(npc)
						local ro = Entity.GetAbsOrigin(npc)
						if ro and (math.abs(ro.x) > 1 or math.abs(ro.y) > 1) then
							run.escort_rocks[idx] = {npc = npc, pos = ro, seen = t_esc}
						end
					end
				end
			end
		end
		for idx, rec in pairs(run.escort_rocks) do
			local ent = rec.npc
			local valid = ent and Entity.IsEntity(ent) and Entity.IsAlive(ent)
				and not NPC.HasModifier(ent, "modifier_dark_carnival_teleport_then_delete")
			if not valid then
				run.escort_rocks[idx] = nil
			else
				if not Entity.IsDormant(ent) then
					rec.pos = Entity.GetAbsOrigin(ent)
					rec.seen = t_esc
				elseif (rec.pos - pos):Length2D() < 420 and t_esc - (rec.seen or 0) > 2.5 then
					run.escort_rocks[idx] = nil
					valid = false
				end
				if valid then
					local rd = (rec.pos - vpos):Length2D()
					if rd < rock_d then rock_npc, rock_pos, rock_d = ent, rec.pos, rd end
				end
			end
		end
		if not rock_pos and run.hints then
			local ex = exit_spot(hero)
			local hd_best = math.huge
			for _, h in pairs(run.hints) do
				local hp_pos = h.pos
				if h.entindex and h.entindex > 0 then
					local he = Entity.Get(h.entindex)
					if he and Entity.IsEntity(he) and Entity.IsAlive(he) then hp_pos = Entity.GetAbsOrigin(he) end
				end
				if hp_pos and (math.abs(hp_pos.x) > 1 or math.abs(hp_pos.y) > 1) then
					local dv = (hp_pos - vpos):Length2D()
					local de = ex and (hp_pos - ex):Length2D() or 9999
					if dv > 240 and de > 280 and dv < hd_best then
						rock_pos, rock_d, hd_best = hp_pos, dv, dv
					end
				end
			end
		end

		local vip_has_follow = false
		local vip_moving = NPC.IsRunning(vip)
		local vip_attacking = NPC.IsAttacking(vip)
		for mi = 0, 12 do
			local m = NPC.GetModifierByIndex(vip, mi)
			if not m then break end
			local mn = (Modifier.GetName(m) or ""):lower()
			if mn:find("follow", 1, true) or mn:find("lead", 1, true) or mn:find("tether", 1, true) or mn:find("escort_active", 1, true) then
				vip_has_follow = true
				break
			end
		end
		local ally_leading = false
		for _, u in ipairs(Heroes.InRadius(vpos, 240, Entity.GetTeamNum(hero), Enum.TeamType.TEAM_FRIEND, true, true) or {}) do
			if u ~= hero and Entity.IsAlive(u) and not NPC.IsIllusion(u) and (Entity.GetAbsOrigin(u) - vpos):Length2D() + 60 < d then
				ally_leading = true
				break
			end
		end

		local leading = run.escort_vip == vip and (t_esc - (run.escort_since or 0) < 90)
		if not leading and (vip_has_follow and d <= 360) then
			run.escort_vip, run.escort_since = vip, t_esc
			leading = true
		end
		local ew = run.escort_watch
		if not ew or ew.vip ~= vip then
			ew = {vip = vip, vx = vpos.x, vy = vpos.y, t = t_esc, reclicks = 0}
			run.escort_watch = ew
		elseif math.sqrt((vpos.x - ew.vx) ^ 2 + (vpos.y - ew.vy) ^ 2) > 45 or vip_moving or vip_attacking then
			ew.vx, ew.vy, ew.t, ew.reclicks = vpos.x, vpos.y, t_esc, 0
			if d <= 420 and not ally_leading then
				run.escort_vip, run.escort_since = vip, t_esc
				leading = true
			end
		elseif leading and not ally_leading and d > 195 and (not rock_pos or rock_d > 275) and t_esc - ew.t > 4.2 then
			ew.t = t_esc
			ew.reclicks = (ew.reclicks or 0) + 1
			if ew.reclicks <= 3 then
				run.escort_vip = nil
				run.escort_waiting = nil
				leading = false
				log("escort: VIP stayed idle, re-clicking to lead")
			elseif ew.reclicks >= 6 then
				ew.reclicks = 0
				run.escort_vip = nil
				run.escort_waiting = nil
				leading = false
				log("escort: cooldown elapsed, retrying VIP interact")
			end
		end

		if (not ui.party_roles or ui.party_roles:Get()) and d > 220 then
			local esc_allies = spot.party_allies(hero, vpos, 1150)
			if #esc_allies >= 3 then
				table.sort(esc_allies, function(a, b)
					local da = (a.pos - vpos):Length2D() + (a.hp < 0.40 and 800 or 0)
					local db = (b.pos - vpos):Length2D() + (b.hp < 0.40 and 800 or 0)
					if math.abs(da - db) > 25 then return da < db end
					return a.id < b.id
				end)
				local my_id = Entity.GetIndex(hero)
				if esc_allies[1].id ~= my_id and esc_allies[2].id ~= my_id then
					local anchor = vpos
					if rock_pos and rock_d > 300 then
						local rx, ry = rock_pos.x - vpos.x, rock_pos.y - vpos.y
						local rl = math.max(1, math.sqrt(rx * rx + ry * ry))
						anchor = Vector(vpos.x + rx / rl * math.min(340, rl * 0.5), vpos.y + ry / rl * math.min(340, rl * 0.5), pos.z)
					end
					return spot.guard_perimeter(hero, anchor, 230, 520, "escort guard")
				end
			end
		end

		if not leading then
			if d <= 185 then
				run.escort_vip, run.escort_since, run.escort_waiting = vip, t_esc, nil
				ew.vx, ew.vy, ew.t = vpos.x, vpos.y, t_esc
				talk_to(vip)
				return true
			end
			if d > 280 and ui.fight:Get() and #fight.enemies(hero, pos, 700) > 0 then
				objective_walk(hero, vpos, 165, {smooth_walk = true, pull = 2.0})
			else
				talk_to(vip)
			end
			return true
		end
		if d > 500 then
			run.escort_waiting = true
		elseif d <= 340 then
			run.escort_waiting = nil
		end
		if run.escort_waiting then
			if d > 580 or not vip_moving then
				objective_walk(hero, vpos, 260, {smooth_walk = true, pull = 2.0})
			else
				local units = ui.fight:Get() and fight.enemies(hero, pos, 850) or {}
				if #units > 0 then
					objective_walk(hero, pos, 180, {circle_hold = true, hold_r = 180, center_r = 80})
				end
			end
			return true
		end

		if rock_pos then
			run.escort_roam = nil
			if rock_d > 225 then
				local wp = waypoint(pos, rock_pos)
				local dx, dy = wp.x - pos.x, wp.y - pos.y
				local len = math.sqrt(dx * dx + dy * dy)
				local lead_pt = rock_pos
				if len > 120 and (wp - rock_pos):Length2D() > 140 then
					lead_pt = wp
				elseif len > 720 then
					local cand = Vector(pos.x + dx / len * 680, pos.y + dy / len * 680, pos.z)
					if GridNav.IsTraversable(cand) then lead_pt = cand end
				end
				objective_walk(hero, lead_pt, 120, {smooth_walk = true, pull = 2.1, fight_r = 750})
				return true
			end
			if rock_npc and not Entity.IsSameTeam(hero, rock_npc)
				and not NPC.HasState(rock_npc, Enum.ModifierState.MODIFIER_STATE_INVULNERABLE or 8)
				and ui.fight:Get() and #fight.enemies(hero, pos, 420) == 0 then
				attack(rock_npc)
			else
				objective_walk(hero, vpos, 220, {circle_hold = true, hold_r = 240, center_r = 110})
			end
			return true
		end

		local roam = run.escort_roam
		if roam and (t_esc >= roam.until_t or (roam.pos - pos):Length2D() < 180) then
			roam = nil
			run.escort_roam = nil
		end
		if not roam then
			local ang_idx = ((run.escort_roam_i or 0) % 8)
			run.escort_roam_i = ang_idx + 1
			local best_p = nil
			for step_i = 0, 7 do
				local a = ((ang_idx + step_i) % 8) * 0.78539816
				for _, rr in ipairs({920, 680, 480}) do
					local cand = Vector(vpos.x + math.cos(a) * rr, vpos.y + math.sin(a) * rr, vpos.z)
					if GridNav.IsTraversable(cand) then
						best_p = cand
						break
					end
				end
				if best_p then break end
			end
			if best_p then
				roam = {pos = best_p, until_t = t_esc + 7.5}
				run.escort_roam = roam
			end
		end
		if roam then
			objective_walk(hero, roam.pos, 140, {smooth_walk = true, pull = 2.0, fight_r = 750})
			return true
		end
		objective_walk(hero, vpos, 220, {circle_hold = true, hold_r = 220, center_r = 95})
		return true
	end
	return false
end

local side = {
	next_scan = 0,
	hazards = {},
	rewards = {},
	pads = {},
	projs = {},
	seen_fx = {},
	pick_ents = {},
	prop_ents = {},
	globe = {enc = nil, center = nil, min_x = 0, max_x = 0, min_y = 0, max_y = 0, safe_r = 680, grid_ok = true, mounted_cal = false, prev_pos = nil, prev_t = 0, vel_x = 0, vel_y = 0, wind_x = 0, wind_y = 0, cmd_dx = 0, cmd_dy = 0, cmd_t = 0, logged = false, mount_flip = 0, fx_spots = {}, room_o = nil, explore_pt = nil, explored = {}, mount_try = 0, mount_step_t = 0},
}

function side.reset_fx()
	side.hazards, side.rewards, side.pads, side.projs, side.seen_fx = {}, {}, {}, {}, {}
	side.pick_ents, side.prop_ents, side.next_ent_scan = {}, {}, 0
	side.cannon_ready_since, side.rope_still_since, side.rope_last_pos, side.mbox_ready_since = nil, nil, nil, nil
	side.cannon_open, side.cannon_mounted, side.cannon_done, side.globe_done, side.uni_done, side.rope_done, side.brawl_done = false, false, false, false, false, false, false
	side.cannon_was_ready, side.cannon_ready_pos, side.cannon_ready_last_t, side.cannon_prev_pos = false, nil, nil, nil
	side.cannon_click_t, side.cannon_try, side.cannon_tgt, side.cannon_bad, side.cannon_mount_id, side.cannon_mount_since, side.cannon_diag_logged, side.cannon_ent_refresh = 0, 0, nil, {}, nil, nil, false, nil
	side.uni_open, side.uni_was_ready, side.uni_ready_pos, side.uni_ready_last_t, side.uni_prev_pos = false, false, nil, nil, nil
	side.uni_bad, side.uni_tgt, side.uni_mount_id, side.uni_mount_since, side.uni_mount_flip = {}, nil, nil, nil, 0
	side.post_loot_since, side.uni_exit_open_t, side.uni_exit_pos, side.uni_exit_still_t = nil, nil, nil, nil
	side.live_enc = nil
	side.mbox_tries, side.mbox_bad, side.mbox_pos, side.mbox_last_move, side.mbox_saw_move = nil, nil, nil, nil, nil
	side.mbox_started, side.mbox_saw_boxes, side.mbox_done, side.mbox_wait, side.mbox_mode, side.mbox_saw_spell, side.mbox_spell_has_charges = false, false, false, nil, nil, false, false
	run.rope_fresh = true
	run.had_crystal_at, run.crystal_yield_until, run.crystal_click_t = nil, nil, nil
	run.mbox_picking = false
	side.globe = {enc = nil, center = nil, min_x = 0, max_x = 0, min_y = 0, max_y = 0, safe_r = 680, grid_ok = true, mounted_cal = false, prev_pos = nil, prev_t = 0, vel_x = 0, vel_y = 0, wind_x = 0, wind_y = 0, cmd_dx = 0, cmd_dy = 0, cmd_t = 0, logged = false, mount_flip = 0, open = false, mounted_ever = false, was_ready = false, ready_pos = nil, ready_last_t = nil, prev_scan_pos = nil, bad_mounts = {}, tgt = nil, mount_id = nil, mount_since = nil, fx_spots = {}, room_o = nil, explore_pt = nil, explored = {}, mount_try = 0, mount_step_t = 0}
end
run.side_reset = side.reset_fx
run.mbox_on_notif = function(nt)
	side.mbox_started = true
	if nt == 18 then
		side.mbox_done = false
		side.mbox_wait, side.mbox_tries, side.mbox_bad = nil, nil, nil
	elseif nt == 7 then
		side.mbox_done = false
		side.mbox_wait = nil
	end
end

local function side_resolve_ent(ent, id)
	if ent and Entity.IsEntity and Entities.Contains(ent) and Entity.IsEntity(ent) then
		return ent
	end
	if type(id) == "number" and math.floor(id) == id and id >= 0 and id < 32768 and Entity.Get then
		local ok, e = pcall(Entity.Get, id)
		if ok and e and Entities.Contains(e) and Entity.IsEntity(e) and Entity.GetIndex(e) == id then
			return e
		end
	end
	return nil
end

local function side_ent_pos(entry)
	if not entry then return nil end
	local e = side_resolve_ent(entry.entity, entry.ent_id)
	if e and not Entity.IsDormant(e) then
		entry.entity = e
		local ok, o = pcall(Entity.GetAbsOrigin, e)
		if ok and o and (o.x ~= 0 or o.y ~= 0) and o:Length() < math.huge then
			return o
		end
	end
	if entry.land_pos then return entry.land_pos end
	return entry.pos
end

local function side_is_globe_drop_fx(nm)
	return nm:find("rolling_globe_drop", 1, true) ~= nil
		or nm:find("globe_drop", 1, true) ~= nil
		or nm:find("globe_prize", 1, true) ~= nil
		or nm:find("globe_reward", 1, true) ~= nil
		or nm:find("globe_pickup", 1, true) ~= nil
end

local function side_is_reward_fx(nm)
	if side_is_globe_drop_fx(nm) then return true end
	return nm:find("coin", 1, true) ~= nil or nm:find("tome", 1, true) ~= nil
		or nm:find("life_pickup", 1, true) ~= nil or nm:find("gold_pickup", 1, true) ~= nil
		or nm:find("gold_bag", 1, true) ~= nil or nm:find("bag_of_gold", 1, true) ~= nil
		or nm:find("xp_pickup", 1, true) ~= nil or nm:find("attribute_tome", 1, true) ~= nil
		or nm:find("jackpot", 1, true) ~= nil or nm:find("prize", 1, true) ~= nil
		or nm:find("reward", 1, true) ~= nil or nm:find("treasure", 1, true) ~= nil
		or nm:find("loot_drop", 1, true) ~= nil or nm:find("bonus_drop", 1, true) ~= nil
		or nm:find("star_pickup", 1, true) ~= nil or nm:find("candy", 1, true) ~= nil
		or (nm:find("pickup", 1, true) ~= nil and not nm:find("bomb", 1, true) and not nm:find("hazard", 1, true))
end

local function side_decode_globe_cp2(v)
	if not v then return 50, nil, false end
	local x, y = v.x, v.y
	if math.abs(x - 3) < 0.08 then return 180, "life", false end
	if math.abs(x - 2) < 0.08 then return 135, "tome+3", false end
	if math.abs(x) < 0.08 and y >= 1.2 then return 120, "gold500", false end
	if math.abs(x) < 0.08 and y >= 0.3 then return 72, "gold150", false end
	if math.abs(x - 1) < 0.08 then return 60, "drop_xp", false end
	if x < -0.1 or x > 3.5 then return 0, "unknown_cp2", true end
	return 52, "globe_drop", false
end

function side.on_particle_create(data)
	if not (data and data.index) then return end
	local nm = ((data.fullName or data.name) or ""):lower()
	if nm == "" then return end
	local t = now()
	local enc = run.encounter or ""
	if run.in_airlock or enc:find("^bonus_") then
		if nm:find("pressure_plate", 1, true) or nm:find("start_pad", 1, true) or nm:find("ready_pad", 1, true)
			or nm:find("press_button", 1, true) or (nm:find("dark_carnival", 1, true) and (nm:find("button", 1, true) or nm:find("plate", 1, true) or nm:find("pad", 1, true))) then
			side.pads[data.index] = {pos = data.position or nil, expires = t + 30, name = nm}
			return
		end
	end
	local is_gdrop = side_is_globe_drop_fx(nm)
	if enc == "bonus_player_battle" or enc == "bonus_mystery_box" then return end
	if not enc:find("^bonus_") and not (is_gdrop and not run.in_airlock) then return end
	if ui.debug:Get() and not side.seen_fx[nm] then
		side.seen_fx[nm] = true
		log("bonus fx", enc, nm)
	end
	local ent = side_resolve_ent(data.entity, data.entity_id) or side_resolve_ent(data.entityForModifiers, data.entity_for_modifiers_id)
	local eid = data.entity_id or data.entity_for_modifiers_id
	local init_pos = (data.position and (data.position.x ~= 0 or data.position.y ~= 0)) and Vector(data.position.x, data.position.y, data.position.z) or nil
	if side_is_reward_fx(nm) and not nm:find("bomb", 1, true) and not nm:find("hazard", 1, true) and not nm:find("trap", 1, true) then
		local val = nm:find("life", 1, true) and 170
			or (nm:find("tome", 1, true) and 125
			or ((nm:find("gold_bag", 1, true) or nm:find("bag_of_gold", 1, true) or nm:find("jackpot", 1, true)) and 95
			or (is_gdrop and 65 or (nm:find("gold", 1, true) and 60 or 40))))
		side.rewards[data.index] = {
			pos = init_pos, land_pos = nil, val = val,
			expires = t + (is_gdrop and 35 or 18),
			name = nm, entity = ent, ent_id = eid,
			is_globe_drop = is_gdrop, bad = false,
		}
		side.live_enc = enc
		return
	end
	if nm:find("bomb", 1, true) or nm:find("meteor", 1, true) or nm:find("warning", 1, true)
		or nm:find("telegraph", 1, true) or nm:find("target_ground", 1, true) or nm:find("ground_marker", 1, true)
		or nm:find("marker_red", 1, true) or nm:find("danger", 1, true) or nm:find("explosion", 1, true)
		or nm:find("anvil", 1, true) or nm:find("aoe_indicator", 1, true) or nm:find("hazard", 1, true)
		or nm:find("ring_red", 1, true) or nm:find("fire_patch", 1, true) or nm:find("lava", 1, true)
		or nm:find("spike", 1, true) or nm:find("mine", 1, true) or nm:find("saw", 1, true)
		or nm:find("pie_splat", 1, true) or nm:find("banana", 1, true) or nm:find("whoopee", 1, true) then
		if not nm:find("wind", 1, true) and not nm:find("dust", 1, true) and not nm:find("confetti", 1, true)
			and not nm:find("green", 1, true) and not nm:find("arrow", 1, true) and not nm:find("drop", 1, true) then
			side.hazards[data.index] = {pos = init_pos, r = 190, expires = t + 3.2, name = nm, entity = ent, ent_id = eid}
			return
		end
	end
	if (enc:find("globe", 1, true) or enc:find("ball", 1, true)) and side.globe then
		local is_ball_fx = (nm:find("globe", 1, true) or nm:find("carnival_ball", 1, true) or nm:find("player_ball", 1, true)
			or nm:find("arrow", 1, true) or nm:find("interact", 1, true) or nm:find("mount", 1, true)
			or nm:find("ring_green", 1, true) or nm:find("overhead", 1, true) or nm:find("start_marker", 1, true))
			and not nm:find("drop", 1, true) and not nm:find("wind", 1, true) and not nm:find("dust", 1, true)
			and not nm:find("confetti", 1, true) and not nm:find("trail", 1, true) and not nm:find("dash", 1, true)
			and not nm:find("firework", 1, true) and not nm:find("balloon", 1, true) and not nm:find("pie", 1, true)
		if is_ball_fx then
			side.globe.fx_spots = side.globe.fx_spots or {}
			side.globe.fx_spots[data.index] = {pos = init_pos, expires = t + 45, name = nm, entity = ent, ent_id = eid}
		end
	end
end

function side.on_particle_update(data)
	if not (data and data.index and data.position) then return end
	local cp = data.controlPoint
	if cp ~= nil and cp ~= 0 and cp ~= 1 and cp ~= 2 then return end
	local p = data.position
	local h = side.hazards[data.index]
	if h then
		if p.x == 0 and p.y == 0 and p.z == 0 then return end
		if cp == 1 and p.x > 60 and p.x < 520 and p.y == 0 and p.z == 0 then
			h.r = math.max(125, math.min(340, p.x))
		elseif cp == 0 or not h.pos then
			h.pos = Vector(p.x, p.y, p.z)
		end
		return
	end
	local rw = side.rewards[data.index]
	if rw then
		if cp == 2 and rw.is_globe_drop then
			local val, lbl, bad = side_decode_globe_cp2(p)
			rw.val, rw.bad = val, bad
			if lbl then rw.name = "globe_drop:" .. lbl end
			if ui.debug:Get() and bad then
				log("globe drop unknown cp2", string.format("x=%.2f y=%.2f z=%.2f", p.x, p.y, p.z))
			end
			return
		end
		if p.x == 0 and p.y == 0 and p.z == 0 then return end
		if cp == 0 then
			rw.pos = Vector(p.x, p.y, p.z)
			rw.expires = now() + (rw.is_globe_drop and 35 or 18)
		elseif cp == 1 and rw.is_globe_drop then
			if math.abs(p.x) > 120 or math.abs(p.y) > 120 then
				rw.land_pos = Vector(p.x, p.y, p.z)
			end
		elseif not rw.pos and cp ~= 2 then
			rw.pos = Vector(p.x, p.y, p.z)
		end
		return
	end
	if p.x == 0 and p.y == 0 and p.z == 0 then return end
	local pd = side.pads[data.index]
	if pd and (cp == 0 or not pd.pos) then pd.pos = Vector(p.x, p.y, p.z) end
	local gf = side.globe and side.globe.fx_spots and side.globe.fx_spots[data.index]
	if gf and (cp == 0 or not gf.pos) then
		gf.pos = Vector(p.x, p.y, p.z)
		gf.expires = now() + 45
	end
end

function side.on_particle_update_ent(data)
	if not (data and data.index) then return end
	if data.controlPoint ~= nil and data.controlPoint ~= 0 then return end
	local entry = side.rewards[data.index] or side.hazards[data.index]
		or (side.globe and side.globe.fx_spots and side.globe.fx_spots[data.index])
	if not entry then return end
	local e = side_resolve_ent(data.entity, data.entIdx or data.entity_id)
	if e then
		entry.entity = e
		entry.ent_id = Entity.GetIndex(e)
	elseif data.entIdx or data.entity_id then
		entry.ent_id = data.entIdx or data.entity_id
	end
end

function side.on_entity_destroy(ent)
	if not ent then return end
	for k, v in pairs(side.rewards) do
		if v.entity == ent then side.rewards[k] = nil end
	end
	for k, v in pairs(side.hazards) do
		if v.entity == ent then side.hazards[k] = nil end
	end
	if side.globe and side.globe.fx_spots then
		for k, v in pairs(side.globe.fx_spots) do
			if v.entity == ent then side.globe.fx_spots[k] = nil end
		end
	end
end

function side.on_particle_destroy(data)
	if not (data and data.index) then return end
	side.hazards[data.index] = nil
	side.rewards[data.index] = nil
	side.pads[data.index] = nil
	if side.globe and side.globe.fx_spots then
		side.globe.fx_spots[data.index] = nil
	end
end

function side.prune_fx(t)
	for k, v in pairs(side.hazards) do if t > v.expires then side.hazards[k] = nil end end
	for k, v in pairs(side.rewards) do if t > v.expires then side.rewards[k] = nil end end
	for k, v in pairs(side.pads) do if t > v.expires then side.pads[k] = nil end end
	for k, v in pairs(side.projs) do if t - v.t > v.life then side.projs[k] = nil end end
	if side.globe and side.globe.fx_spots then
		for k, v in pairs(side.globe.fx_spots) do if t > v.expires then side.globe.fx_spots[k] = nil end end
	end
end

function side.has_unicycle_race_mod(npc, include_extra)
	for _, m in ipairs(NPC.GetModifiers(npc) or {}) do
		local mn = (Modifier.GetName(m) or ""):lower()
		if mn ~= ""
			and not mn:find("item_", 1, true)
			and not mn:find("relic", 1, true)
			and not mn:find("souvenir", 1, true)
			and not mn:find("affix", 1, true)
			and not mn:find("cooldown", 1, true)
			and not mn:find("ready", 1, true)
			and not mn:find("ambient", 1, true)
			and not mn:find("watcher", 1, true)
			and not mn:find("reward", 1, true)
			and not mn:find("complete", 1, true)
			and not mn:find("finished", 1, true)
			and not mn:find("cogliacci", 1, true) then
			if mn:find("unicycle_race", 1, true)
				or mn:find("motorcycle", 1, true)
				or mn:find("motorbike", 1, true) then
				return true
			end
			if include_extra and (mn:find("unicycle", 1, true) or mn:find("chopper", 1, true)
				or mn:find("scooter", 1, true) or mn:find("trike", 1, true)
				or mn:find("kart", 1, true) or mn:find("vehicle", 1, true)
				or mn:find("derby", 1, true)) then
				return true
			end
		end
	end
	return false
end

side.mods_cache = side.mods_cache or {n = 0}
function side.all_mods_str(npc)
	local t = now()
	local key = Entity.GetIndex and Entity.GetIndex(npc) or tostring(npc)
	local cache = side.mods_cache
	local hit = cache[key]
	if hit and hit.e == npc and t < hit.until_t then return hit.s end
	local ok, ms = pcall(NPC.GetModifiers, npc)
	local s = ""
	if ok and ms then
		local out = {}
		for _, m in ipairs(ms) do
			local mn = Modifier.GetName(m)
			if mn and mn ~= "" then
				mn = mn:lower()
				if not (mn:find("relic", 1, true) or mn:find("souvenir", 1, true) or mn:find("affix", 1, true)
					or mn:find("modifier_item_", 1, true)) then
					out[#out + 1] = mn
				end
			end
		end
		s = table.concat(out, " ")
	end
	cache[key] = {s = s, e = npc, until_t = t + 0.30}
	cache.n = (cache.n or 0) + 1
	if cache.n > 420 then side.mods_cache = {n = 0} end
	return s
end

function side.is_hazard_str(s)
	if not s or s == "" then return false end
	local m = side._hz_memo
	if not m or side._hz_n > 4096 then m = {}; side._hz_memo = m; side._hz_n = 0 end
	local v = m[s]
	if v == nil then
		v = side._is_hazard_raw(s)
		m[s] = v
		side._hz_n = side._hz_n + 1
	end
	return v
end

function side._is_hazard_raw(s)
	if s:find("rolling_globe_drop", 1, true) or s:find("globe_drop", 1, true)
		or s:find("coin", 1, true) or s:find("tome", 1, true) or s:find("life_pickup", 1, true)
		or s:find("gold_bag", 1, true) or s:find("bag_of_gold", 1, true) or s:find("xp_pickup", 1, true)
		or s:find("reward", 1, true) or s:find("prize", 1, true) or s:find("shield", 1, true)
		or s:find("boost", 1, true) or s:find("speed_pad", 1, true) or s:find("checkpoint", 1, true) then
		return false
	end
	return s:find("banana", 1, true) ~= nil or s:find("peel", 1, true) ~= nil
		or s:find("slip", 1, true) ~= nil or s:find("trip_", 1, true) ~= nil
		or s:find("bomb", 1, true) ~= nil
		or s:find("barrel", 1, true) ~= nil or s:find("cone", 1, true) ~= nil
		or s:find("spike", 1, true) ~= nil or s:find("mine", 1, true) ~= nil
		or s:find("trap", 1, true) ~= nil or s:find("hazard", 1, true) ~= nil
		or s:find("pie_splat", 1, true) ~= nil or s:find("pie_", 1, true) ~= nil
		or s:find("oil", 1, true) ~= nil or s:find("slime", 1, true) ~= nil
		or s:find("puddle", 1, true) ~= nil or s:find("saw", 1, true) ~= nil
		or s:find("wheel", 1, true) ~= nil or s:find("meteor", 1, true) ~= nil
		or s:find("anvil", 1, true) ~= nil or s:find("obstacle", 1, true) ~= nil
		or s:find("danger", 1, true) ~= nil or s:find("warning", 1, true) ~= nil
		or s:find("explod", 1, true) ~= nil or s:find("fire_", 1, true) ~= nil
		or s:find("lava", 1, true) ~= nil or s:find("poison", 1, true) ~= nil
		or s:find("laser", 1, true) ~= nil or s:find("stun", 1, true) ~= nil
		or s:find("boulder", 1, true) ~= nil or s:find("rock_", 1, true) ~= nil
		or s:find("dummy_block", 1, true) ~= nil or s:find("barricade", 1, true) ~= nil
		or s:find("bumper", 1, true) ~= nil or s:find("hay_bale", 1, true) ~= nil
		or s:find("mud", 1, true) ~= nil or s:find("red_ring", 1, true) ~= nil
		or s:find("whoopee", 1, true) ~= nil or s:find("skull", 1, true) ~= nil
		or s:find("curse", 1, true) ~= nil
end

function side.reward_value(s)
	if not s or s == "" then return 0 end
	local m = side._rv_memo
	if not m or side._rv_n > 4096 then m = {}; side._rv_memo = m; side._rv_n = 0 end
	local v = m[s]
	if v == nil then
		v = side._reward_raw(s)
		m[s] = v
		side._rv_n = side._rv_n + 1
	end
	return v
end

function side._reward_raw(s)
	if side.is_hazard_str(s) then return 0 end
	if s:find("life", 1, true) or s:find("aegis", 1, true) or s:find("heart", 1, true) then return 165 end
	if s:find("tome", 1, true) or s:find("attribute", 1, true) or s:find("book", 1, true) then return 125 end
	if s:find("jackpot", 1, true) or s:find("chest", 1, true) or s:find("big_coin", 1, true) or s:find("mega", 1, true) or s:find("treasure", 1, true) or s:find("cheese", 1, true) then return 105 end
	if s:find("gold_bag", 1, true) or s:find("bag_of_gold", 1, true) or s:find("big_gold", 1, true) then return 95 end
	if s:find("rolling_globe_drop", 1, true) or s:find("globe_drop", 1, true) then return 72 end
	if s:find("gold", 1, true) or s:find("star", 1, true) or s:find("gem", 1, true) or s:find("ticket", 1, true) or s:find("crown", 1, true) or s:find("trophy", 1, true) or s:find("cog", 1, true) then return 62 end
	if s:find("xp_pickup", 1, true) or s:find("_xp", 1, true) or s:find("xp_", 1, true) or s:find("wisdom", 1, true) or s:find("rune", 1, true) then return 55 end
	if s:find("boost", 1, true) or s:find("turbo", 1, true) or s:find("speed_pad", 1, true) or s:find("magnet", 1, true) or s:find("shield_pick", 1, true) then return 46 end
	if s:find("coin", 1, true) or s:find("ring", 1, true) or s:find("pickup", 1, true) or s:find("candy", 1, true) or s:find("prize", 1, true) or s:find("reward", 1, true) or s:find("loot", 1, true) or s:find("gift", 1, true) or s:find("present", 1, true) or s:find("bag", 1, true) or s:find("_drop", 1, true) or s:find("checkpoint", 1, true) then return 42 end
	return 0
end

local function side_add_reward(rewards, o, val, tag)
	if not o or val <= 0 then return end
	for _, r in ipairs(rewards) do
		local dx, dy = r.pos.x - o.x, r.pos.y - o.y
		if dx * dx + dy * dy <= 65 * 65 then
			if val > r.val then r.val, r.tag, r.pos = val, tag, o end
			return
		end
	end
	rewards[#rewards + 1] = {pos = o, val = val, tag = tag}
end

function side.scan_pickups_and_hazards(hero, pos, max_r)
	local t = now()
	local sc = side.scan_cache
	if sc and (t - sc.t) < 0.12 and (pos.x - sc.px) ^ 2 + (pos.y - sc.py) ^ 2 < 70 * 70
		and sc.enc == (run.encounter or "") and sc.max_r == max_r then
		local rw2, hz2 = {}, {}
		for i = 1, #sc.rewards do rw2[i] = sc.rewards[i] end
		for i = 1, #sc.hazards do hz2[i] = sc.hazards[i] end
		return rw2, hz2
	end
	side.prune_fx(t)
	local rewards, hazards = {}, {}
	local team = Entity.GetTeamNum(hero)
	local enc = (run.encounter or ""):lower()
	local is_globe_enc = enc:find("globe", 1, true) ~= nil or enc:find("ball", 1, true) ~= nil
	for _, npc in ipairs(fight.world()) do
		if npc ~= hero and Entities.Contains(npc) and not NPC.IsHero(npc) and not Entity.IsDormant(npc) then
			local o = Entity.GetAbsOrigin(npc)
			if o and (o - pos):Length2D() <= max_r and math.abs((o.z or pos.z) - pos.z) <= 450 then
				local un = (NPC.GetUnitName(npc) or ""):lower()
				local ms = side.all_mods_str(npc)
				local mdl = ""
				if Entity.GetModelName then
					local ok_m, m_res = pcall(Entity.GetModelName, npc)
					if ok_m and type(m_res) == "string" then mdl = m_res:lower() end
				end
				local both = un .. " " .. ms .. " " .. mdl
				local skip_npc = un:find("shopkeeper", 1, true) or un:find("event_npc", 1, true)
					or un:find("ringmaster_box", 1, true) or un:find("press_button", 1, true)
					or un:find("airlock", 1, true) or un:find("crowd", 1, true) or un:find("audience", 1, true)
				local is_mount_unit = un:find("unicycle", 1, true) or un:find("cannon", 1, true)
					or un:find("balloon", 1, true)
					or ((un:find("globe", 1, true) or un:find("sphere", 1, true) or un:find("ball", 1, true))
						and not un:find("drop", 1, true) and not un:find("pickup", 1, true) and not un:find("bomb", 1, true))
				local foe = Entity.IsAlive(npc) and Entity.GetTeamNum(npc) ~= team and un ~= "npc_dota_thinker"
					and not un:find("drop", 1, true) and not un:find("pickup", 1, true)
				local rv = (not skip_npc and not is_mount_unit and not (foe and spot.is_boss_unit(un, npc)))
					and side.reward_value(foe and (un .. " " .. mdl) or both) or 0
				if rv > 0 then
					side_add_reward(rewards, o, rv, un ~= "" and un or "npc_rw")
				elseif side.is_hazard_str(both) and not is_mount_unit then
					local vx, vy = 0, 0
					if Entity.IsAlive(npc) then
						local _, _, mvx, mvy = fight.motion(npc)
						vx, vy = mvx or 0, mvy or 0
					end
					hazards[#hazards + 1] = {pos = o, vx = vx, vy = vy, r = both:find("bomb", 1, true) and 205 or 150, tag = un}
				elseif not is_globe_enc and Entity.IsAlive(npc) and Entity.GetTeamNum(npc) ~= team
					and un ~= "npc_dota_thinker" and not skip_npc and not is_mount_unit
					and not un:find("drop", 1, true) and not un:find("pickup", 1, true) then
					local st_inv = Enum.ModifierState and Enum.ModifierState.MODIFIER_STATE_INVULNERABLE
					local st_uns = Enum.ModifierState and Enum.ModifierState.MODIFIER_STATE_UNSELECTABLE
					local invuln = st_inv ~= nil and NPC.HasState(npc, st_inv)
					local unsel = st_uns ~= nil and NPC.HasState(npc, st_uns)
					if not (invuln and unsel) then
						local _, _, mvx, mvy = fight.motion(npc)
						hazards[#hazards + 1] = {pos = o, vx = mvx or 0, vy = mvy or 0, r = 150, tag = un}
					end
				end
			end
		end
	end
	if t >= (side.next_ent_scan or 0) then
		side.next_ent_scan = t + 0.25
		local plist, props, hprops, mcounts, hmcounts = {}, {}, {}, {}, {}
		local ckind = side._cls_kind
		if not ckind then ckind = {}; side._cls_kind = ckind end
		local pkind = side._prop_kind
		if not pkind or side._prop_kind_n > 4096 then pkind = {}; side._prop_kind = pkind; side._prop_kind_n = 0 end
		for _, e in ipairs(fight.entities()) do
			local cn = Entities.Contains(e) and Entity.GetClassName(e) or ""
			local ck = ckind[cn]
			if ck == nil then
				local lcn = cn:lower()
				if cn == "CDOTA_DarkCarnival_Pickup" or cn == "C_DOTA_DarkCarnival_Pickup"
					or cn == "CDOTA_Item_Physical" or cn == "C_DOTA_Item_Physical"
					or cn == "CDOTA_Item_Rune" or cn == "C_DOTA_Item_Rune"
					or lcn:find("pickup", 1, true) or lcn:find("goldbag", 1, true)
					or lcn:find("globedrop", 1, true) or lcn:find("treasure", 1, true)
					or lcn:find("banana", 1, true) or lcn:find("hazard", 1, true) then
					ck = 1
				elseif cn == "CDynamicProp" or cn == "C_DynamicProp" or cn == "CBaseModelEntity" or cn == "C_BaseModelEntity" then
					ck = 2
				else
					ck = 0
				end
				ckind[cn] = ck
			end
			if ck == 1 then
				plist[#plist + 1] = e
			elseif ck == 2 and Entity.GetModelName and not Entity.IsDormant(e) then
				local ok_m, mn = pcall(Entity.GetModelName, e)
				if ok_m and type(mn) == "string" and mn ~= "" then
					local lmn = mn:lower()
					local kind = pkind[lmn]
					if kind == nil then
						local is_bg = lmn:find("tree", 1, true) or lmn:find("wall", 1, true)
							or lmn:find("banner", 1, true) or lmn:find("lamp", 1, true)
							or lmn:find("tent", 1, true) or lmn:find("fence", 1, true)
							or lmn:find("bridge", 1, true) or lmn:find("floor", 1, true)
							or lmn:find("gear", 1, true) or lmn:find("arrow", 1, true)
							or lmn:find("crowd", 1, true) or lmn:find("arch", 1, true)
						if not is_bg and (lmn:find("banana", 1, true) or lmn:find("peel", 1, true)
							or lmn:find("bomb", 1, true) or lmn:find("cone", 1, true)
							or lmn:find("whoopee", 1, true) or lmn:find("oil", 1, true)
							or lmn:find("puddle", 1, true) or lmn:find("spike", 1, true)
							or lmn:find("mine", 1, true) or lmn:find("hay_bale", 1, true)
							or lmn:find("pie_splat", 1, true) or lmn:find("barricade", 1, true)) then
							kind = 1
						elseif not is_bg and not lmn:find("wheel", 1, true) and side.reward_value(lmn) > 0 then
							kind = 2
						else
							kind = 0
						end
						pkind[lmn] = kind
						side._prop_kind_n = side._prop_kind_n + 1
					end
					if kind == 1 then
						hmcounts[lmn] = (hmcounts[lmn] or 0) + 1
						hprops[#hprops + 1] = {e = e, m = lmn}
					elseif kind == 2 then
						mcounts[lmn] = (mcounts[lmn] or 0) + 1
						props[#props + 1] = {e = e, m = lmn}
					end
				end
			end
		end
		local filtered_props, filtered_hprops = {}, {}
		for _, pr in ipairs(props) do
			if (mcounts[pr.m] or 0) <= 14 then filtered_props[#filtered_props + 1] = pr end
		end
		for _, hp in ipairs(hprops) do
			if (hmcounts[hp.m] or 0) <= 60 then filtered_hprops[#filtered_hprops + 1] = hp end
		end
		side.pick_ents = plist
		side.prop_ents = filtered_props
		side.haz_props = filtered_hprops
	end
	for _, pe in ipairs(side.pick_ents or {}) do
		if Entities.Contains(pe) and not Entity.IsDormant(pe) then
			local o = Entity.GetAbsOrigin(pe)
			if o and (o - pos):Length2D() <= max_r and math.abs((o.z or pos.z) - pos.z) <= 420 then
				local val, tag = 58, "dc_pickup"
				local cn_l = (Entity.GetClassName(pe) or ""):lower()
				local ok_in, inm = pcall(function()
					local pn = cn_l:find("item_physical", 1, true) and plates.item_name(pe) or ""
					if pn ~= "" then return pn end
					if Entity.GetModelName then return Entity.GetModelName(pe) or "" end
					return ""
				end)
				local mdl_l = ""
				if Entity.GetModelName then
					local ok_mm, mm = pcall(Entity.GetModelName, pe)
					if ok_mm and type(mm) == "string" then mdl_l = mm:lower() end
				end
				local full_s = cn_l .. " " .. ((ok_in and type(inm) == "string") and inm:lower() or "") .. " " .. mdl_l
				if side.is_hazard_str(full_s) then
					local hr = full_s:find("bomb", 1, true) and 205 or 150
					hazards[#hazards + 1] = {pos = o, vx = 0, vy = 0, r = hr, tag = "haz_pick:" .. full_s:sub(1, 32)}
				else
					if ok_in and type(inm) == "string" and inm ~= "" then
						local rv = side.reward_value(inm:lower())
						if rv > val then val = rv end
						tag = inm:lower()
					end
					side_add_reward(rewards, o, val, tag)
				end
			end
		end
	end
	if PhysicalItems and PhysicalItems.GetAll then
		local ok_pi, pilist = pcall(PhysicalItems.GetAll)
		if ok_pi and type(pilist) == "table" then
			for _, pi in ipairs(pilist) do
				if pi and Entities.Contains(pi) and not Entity.IsDormant(pi) then
					local o = Entity.GetAbsOrigin(pi)
					if o and (o - pos):Length2D() <= max_r and math.abs((o.z or pos.z) - pos.z) <= 420 then
						local rv, tag, is_hz = 65, "phys_item", false
						local nm = plates.item_name(pi)
						local mdl_l = ""
						if Entity.GetModelName then
							local ok_mm, mm = pcall(Entity.GetModelName, pi)
							if ok_mm and type(mm) == "string" then mdl_l = mm:lower() end
						end
						if side.is_hazard_str(nm .. " " .. mdl_l) then
							is_hz = true
						elseif nm ~= "" then
							tag = nm
							local v2 = side.reward_value(nm)
							if v2 > 0 then rv = v2 end
						end
						if is_hz then
							hazards[#hazards + 1] = {pos = o, vx = 0, vy = 0, r = 155, tag = nm ~= "" and nm or "phys_haz"}
						else
							side_add_reward(rewards, o, rv, tag)
						end
					end
				end
			end
		end
	end
	if Runes and Runes.GetAll then
		local ok_rn, rlist = pcall(Runes.GetAll)
		if ok_rn and type(rlist) == "table" then
			for _, rn in ipairs(rlist) do
				if rn and Entities.Contains(rn) and not Entity.IsDormant(rn) then
					local o = Entity.GetAbsOrigin(rn)
					if o and (o - pos):Length2D() <= max_r and math.abs((o.z or pos.z) - pos.z) <= 380 then
						side_add_reward(rewards, o, 68, "rune")
					end
				end
			end
		end
	end
	for _, pr in ipairs(side.prop_ents or {}) do
		if Entities.Contains(pr.e) and not Entity.IsDormant(pr.e) then
			local o = Entity.GetAbsOrigin(pr.e)
			if o and (o - pos):Length2D() <= max_r and math.abs((o.z or pos.z) - pos.z) <= 220 then
				side_add_reward(rewards, o, side.reward_value(pr.m), pr.m)
			end
		end
	end
	for _, hp in ipairs(side.haz_props or {}) do
		if Entities.Contains(hp.e) and not Entity.IsDormant(hp.e) then
			local o = Entity.GetAbsOrigin(hp.e)
			if o and (o - pos):Length2D() <= max_r and math.abs((o.z or pos.z) - pos.z) <= 240 then
				local hr = hp.m:find("bomb", 1, true) and 195 or ((hp.m:find("banana", 1, true) or hp.m:find("peel", 1, true)) and 145 or 130)
				hazards[#hazards + 1] = {pos = o, vx = 0, vy = 0, r = hr, tag = "prop_haz"}
			end
		end
	end
	for _, rw in pairs(side.rewards) do
		if not rw.bad then
			local ro = (rw.is_globe_drop and rw.land_pos) or side_ent_pos(rw)
			local max_dz = rw.is_globe_drop and 3200 or 700
			if ro and (ro - pos):Length2D() <= max_r and math.abs((ro.z or pos.z) - pos.z) <= max_dz then
				side_add_reward(rewards, ro, rw.val or 55, rw.name or "fx_rw")
			end
		end
	end
	for _, hz in pairs(side.hazards) do
		local ho = side_ent_pos(hz)
		if ho and (ho - pos):Length2D() <= max_r then
			hazards[#hazards + 1] = {pos = ho, vx = 0, vy = 0, r = hz.r or 185, tag = hz.name}
		end
	end
	for _, pr in pairs(side.projs) do
		local dt = t - pr.t
		local cx, cy = pr.x + pr.vx * dt, pr.y + pr.vy * dt
		if fight.dist(cx, cy, pos.x, pos.y) <= max_r then
			hazards[#hazards + 1] = {pos = Vector(cx, cy, pos.z), vx = pr.vx, vy = pr.vy, r = 135, tag = "proj"}
		end
	end
	side.scan_cache = {t = t, px = pos.x, py = pos.y, enc = (run.encounter or ""), max_r = max_r, rewards = rewards, hazards = hazards}
	return rewards, hazards
end

function side.find_ability_matching(hero, pats)
	for i = 0, 23 do
		local ab = NPC.GetAbilityByIndex(hero, i)
		if ab and not Ability.IsHidden(ab) and Ability.IsActivated(ab) then
			local an = (Ability.GetName(ab) or ""):lower()
			for _, pat in ipairs(pats) do
				if an:find(pat, 1, true) then return ab, an end
			end
		end
	end
	return nil, nil
end


local function scan_field(hero)
	local t = now()
	if not ui.debug:Get() or t < side.next_scan then return end
	side.next_scan = t + 6
	local pos = Entity.GetAbsOrigin(hero)
	local seen = {}
	for _, npc in ipairs(fight.world()) do
		if npc ~= hero and (Entity.GetAbsOrigin(npc) - pos):Length2D() < 2500 then
			local key = NPC.GetUnitName(npc) .. "/" .. first_modifier(npc)
			seen[key] = (seen[key] or 0) + 1
		end
	end
	local parts = {}
	for key, n in pairs(seen) do parts[#parts + 1] = n .. "x " .. key end
	table.sort(parts)
	log("field", run.encounter, table.concat(parts, ", "))
	local spells = {}
	for i = 0, 23 do
		local ab = NPC.GetAbilityByIndex(hero, i)
		if ab and not Ability.IsHidden(ab) then spells[#spells + 1] = Ability.GetName(ab) end
	end
	log("spells", table.concat(spells, ","))
end




local rope = {logic = nil, surveyed = false, ready_logged = false, start_seen = nil, curtain_open = nil, on_since = nil, was_ready = nil, ready_pos = nil, ready_last_t = nil, enter_since = nil, prev_scan_pos = nil, open_logged = nil, exit_seen = nil, axis = nil, daggers = {}, last_pos = nil, still_since = nil, logged = {}}
local ROPE_WALKING = "modifier_dark_carnival_walking_tight_rope"
local ROPE_READY = "modifier_dark_carnival_tight_rope_ready"


local rope_pad_offset

local sready = {enc = "", started = 0, cur = nil, arrived = nil, clicked = false, tried = {}, still = {}, logged = false}
side.sready = sready

function sready.reset(enc)
	sready.enc = enc or ""
	sready.started = now()
	sready.cur = nil
	sready.arrived = nil
	sready.hold_sent = nil
	sready.clicked = false
	sready.tried = {}
	sready.bad_wall = {}
	sready.cooldown = {}
	sready.still = {}
	sready.logged = false
	sready.ref_pos = nil
	sready.holdout_bad = {}
	sready.holdout_cur = nil
	sready.holdout_overlap_since = nil
	sready.holdout_entered_at = nil
end
run.sready_reset = sready.reset

function sready.plate_fresh(unit, old_r)
	if not NPC.HasModifier(unit, PLATE) then return false end
	local upos = Entity.GetAbsOrigin(unit)
	if not upos then return false end
	if plates.is_old_point(upos, old_r) then return false end
	if run.stage_start_pos and (upos - run.stage_start_pos):Length2D() < 180
		and (now() - (run.stage_start_at or 0)) < 2.0 then
		return false
	end
	return true
end

function sready.has_ready_mod(unit, opts)
	if not (unit and Entity.IsAlive(unit)) then return false end
	if opts and opts.rope then
		if NPC.HasModifier(unit, ROPE_READY) or NPC.HasModifier(unit, ROPE_WALKING) then return true end
		if rope.curtain_open then return false end
		if NPC.HasModifier(unit, PLATE) then
			local upos = Entity.GetAbsOrigin(unit)
			if not upos then return false end
			if plates.is_old_point(upos, 560) then return false end
			if run.stage_start_pos and (upos - run.stage_start_pos):Length2D() < 560 then
				return false
			end
			return true
		end
		return false
	end
	if opts and opts.mystery then
		return sready.plate_fresh(unit, 430)
	end
	if opts and opts.cannon then
		local spell_c = NPC.GetAbility(unit, "dark_carnival_hero_cannonball_fire")
		if spell_c and not Ability.IsHidden(spell_c) and Ability.IsActivated(spell_c) then return true end
		for _, m in ipairs(NPC.GetModifiers(unit) or {}) do
			local mn = (Modifier.GetName(m) or ""):lower()
			if (mn:find("cannonball", 1, true) or mn:find("in_cannon", 1, true))
				and not mn:find("cooldown", 1, true) then
				return true
			end
		end
		if side.cannon_open then return false end
		local upos = Entity.GetAbsOrigin(unit)
		local stale_tp = run.stage_start_pos and upos and (upos - run.stage_start_pos):Length2D() < 260
			and (now() - (run.stage_start_at or 0)) < 2.5
		if stale_tp then return false end
	end
	if opts and opts.globe then
		if NPC.HasModifier(unit, "modifier_dark_carnival_rolling_globe_on_ball") then
			return true
		end
		local dash_ab = NPC.GetAbility(unit, "dark_carnival_rolling_globe_mad_dash")
		if dash_ab and not Ability.IsHidden(dash_ab) and Ability.IsActivated(dash_ab) then
			return true
		end
		local upos_g = Entity.GetAbsOrigin(unit)
		if upos_g then
			for _, ball in ipairs(plates.get_globe_balls()) do
				if Entities.Contains(ball) then
					local bo = Entity.GetAbsOrigin(ball)
					if bo and (upos_g - bo):Length2D() < 120 and ((upos_g.z or 0) - (bo.z or 0)) >= 70 then
						return true
					end
				end
			end
		end
		for _, m in ipairs(NPC.GetModifiers(unit) or {}) do
			local mn = (Modifier.GetName(m) or ""):lower()
			if mn ~= "" and not mn:find("cooldown", 1, true) and not mn:find("ready", 1, true)
				and not mn:find("souvenir", 1, true) and not mn:find("affix", 1, true)
				and not mn:find("relic", 1, true) and not mn:find("ambient", 1, true)
				and not mn:find("watcher", 1, true) and not mn:find("reward", 1, true)
				and not mn:find("complete", 1, true) and not mn:find("finished", 1, true)
				and not mn:find("snowball", 1, true) and not mn:find("gyroshell", 1, true)
				and not mn:find("rolling_thunder", 1, true) then
				if mn:find("globe", 1, true) or mn:find("rolling", 1, true)
					or mn:find("balance", 1, true) or mn:find("mount", 1, true) or mn:find("vehicle", 1, true) then
					return true
				end
			end
		end
		if side.globe and (side.globe.open or side.globe.mounted_ever) then return false end
		return sready.plate_fresh(unit, 240)
	end
	if opts and opts.brawl then
		if run.brawl_done or side.brawl_done or (run.brawl_state and (run.brawl_state.started or run.brawl_state.done)) then
			return false
		end
		return sready.plate_fresh(unit, 240)
	end
	if not run.in_airlock and not backstage_open() and not (opts and opts.rope) then
		local upos = Entity.GetAbsOrigin(unit)
		if upos then
			if plates.is_old_point(upos, 520) then return false end
			if plates.start_is_old() and run.stage_start_pos and (upos - run.stage_start_pos):Length2D() < 560 then
				return false
			end
			if run.stage_teleported and run.stage_start_pos and (upos - run.stage_start_pos):Length2D() < 260
				and (now() - (run.stage_start_at or 0)) < 2.5 then
				return false
			end
		end
	end
	if NPC.HasModifier(unit, PLATE) or NPC.HasModifier(unit, ROPE_READY) then return true end
	for _, m in ipairs(NPC.GetModifiers(unit) or {}) do
		local mn = (Modifier.GetName(m) or ""):lower()
		if mn ~= "" and not mn:find("unready", 1, true) and not mn:find("not_ready", 1, true)
			and not mn:find("already", 1, true) and not mn:find("cooldown", 1, true) then
			if mn:find("pressure_plate", 1, true) or mn:find("tight_rope_ready", 1, true)
				or mn:find("ready_pad", 1, true) or mn:find("start_pad", 1, true)
				or mn:find("on_button", 1, true) or mn:find("on_plate", 1, true)
				or mn:find("button_stand", 1, true) or mn:find("plate_stand", 1, true)
				or (mn:find("dark_carnival", 1, true) and (mn:find("ready", 1, true) or mn:find("stand", 1, true))) then
				return true
			end
		end
	end
	return false
end

function sready.was_tried(pt, radius)
	local r = radius or 95
	local t = now()
	for _, tp in ipairs(sready.tried) do
		if (tp - pt):Length2D() < r then return true end
	end
	local keep, hit = {}, false
	for _, cd in ipairs(sready.cooldown or {}) do
		if t < cd.until_t then
			keep[#keep + 1] = cd
			if (cd.pos - pt):Length2D() < r then hit = true end
		end
	end
	sready.cooldown = keep
	return hit
end

function sready.mark_cooldown(pt, ttl)
	sready.cooldown = sready.cooldown or {}
	sready.cooldown[#sready.cooldown + 1] = {pos = Vector(pt.x, pt.y, pt.z), until_t = now() + (ttl or 6.0)}
end

function sready.occupied(others, pt, radius)
	local r = radius or 118
	for _, o in ipairs(others) do
		if (o.pos - pt):Length2D() < r then return true end
	end
	return false
end

function sready.is_button_unit(name)
	if not name or name == "" then return false end
	if name:find("shopkeeper", 1, true) or name:find("shrine", 1, true) or name:find("thinker", 1, true) then return false end
	return name == "npc_dota_dark_carnival_press_button"
		or name:find("press_button", 1, true) ~= nil
		or name:find("pressure_plate", 1, true) ~= nil
		or name:find("start_pad", 1, true) ~= nil
		or name:find("ready_pad", 1, true) ~= nil
		or name:find("start_button", 1, true) ~= nil
		or name:find("ready_button", 1, true) ~= nil
		or name:find("trigger_pad", 1, true) ~= nil
		or name:find("pedestal", 1, true) ~= nil
		or name:find("lever", 1, true) ~= nil
		or (name:find("dark_carnival", 1, true) ~= nil and (name:find("button", 1, true) ~= nil or name:find("plate", 1, true) ~= nil))
end

function sready.update_peers(hero, t, opts)
	local peers, ready_peers, still_peers = {}, {}, {}
	for _, u in ipairs(fight.world()) do
		if u ~= hero and Entity.IsAlive(u) and NPC.IsHero(u) and not NPC.IsIllusion(u) then
			local idx = Entity.GetIndex(u)
			local p = Entity.GetAbsOrigin(u)
			local is_r = sready.has_ready_mod(u, opts)
			local st = sready.still[idx]
			if not st or (st.pos - p):Length2D() > 35 then
				sready.still[idx] = {pos = p, since = t}
				st = sready.still[idx]
			end
			local info = {unit = u, pos = p, ready = is_r, still_s = t - st.since}
			peers[#peers + 1] = info
			if is_r then ready_peers[#ready_peers + 1] = info end
			if info.still_s >= 2.2 then still_peers[#still_peers + 1] = info end
		end
	end
	return peers, ready_peers, still_peers
end

function sready.is_bad_wall(pt, t)
	if not (sready.bad_wall and pt) then return false end
	local now_t = t or now()
	for _, bw in ipairs(sready.bad_wall) do
		if now_t < bw.until_t and (bw.pos - pt):Length2D() < 115 then return true end
	end
	return false
end

function sready.push_pt(out, pt, prio, npc, click, min_sep, pad_ok)
	if not pt then return end
	if not GridNav.IsTraversable(pt) then
		if pad_ok or sready.rope_mode then
			if not spot.snap_walkable(pt, 150) then return end
		else
			return
		end
	end
	local vis = plates.point_visible(pt) ~= false
	local near_room = sready.brawl_mode or sready.globe_mode
	local old_r = sready.globe_mode and 620
		or (sready.rope_mode and (vis and 560 or 820)
		or (sready.mystery_mode and (vis and 430 or 480)
		or (near_room and (vis and 240 or 750)
		or (sready.exclude_start and (vis and 560 or 900) or (vis and 420 or 820)))))
	if plates.is_old_point(pt, old_r) then return false end
	if sready.exclude_start and run.stage_start_pos then
		local start_ban = (sready.mystery_mode and 200) or (sready.rope_mode and 560) or ((near_room and vis) and 160 or 560)
		if (pt - run.stage_start_pos):Length2D() < start_ban then return false end
	end
	local rpos = sready.ref_pos
	if rpos then
		local max_dz = sready.max_dz or 520
		if math.abs((pt.z or rpos.z) - rpos.z) > max_dz then return false end
		local d = (pt - rpos):Length2D()
		if d > 130 then
			local ok_p, plen = plates.near_path_ok(rpos, pt, 105)
			if not ok_p then return false end
			local max_plen = vis and (d * 4.5 + 1600) or (d * 3.0 + 900)
			if plen > max_plen then return false end
		end
		if not vis then
			local is_mbox_btn = sready.mystery_mode and prio <= 0.90
			if not is_mbox_btn and run.stage_start_pos and (pt - run.stage_start_pos):Length2D() < 680 then return false end
			prio = prio + (is_mbox_btn and 0.3 or 6.5)
		end
	end
	if sready.is_bad_wall(pt) then return false end
	if sready.was_tried(pt, min_sep or 90) then return false end
	for _, c in ipairs(out) do
		if (c.pos - pt):Length2D() < (min_sep or 75) then return false end
	end
	out[#out + 1] = {pos = pt, prio = prio, npc = npc, click = click == true, vis = vis, pad = pad_ok == true or nil}
	return true
end

function sready.prop_model(e)
	return plates.prop_model(e)
end

function sready.is_button_model(m)
	return plates.is_button_model(m)
end

sready.MAP_OFFSETS = {
	cannon = {
		logic = "npc_dota_dark_carnival_hero_cannonball",
		pts = { {128, 128, 512}, {128, -128, 512}, {-128, -128, 512}, {-128, 128, 512} },
	},
	globe = {
		logic = "npc_dota_dark_carnival_rolling_globe",
		pts = { {-448, 384, 0}, {-448, -512, 0}, {448, -512, 0}, {448, 448, 0} },
	},
	unicycle = {
		logic = "npc_dota_dark_carnival_unicycle_race",
		pts = { {-1408, -192, 512}, {-1600, -448, 512}, {-1792, -768, 512}, {-1984, -1024, 512} },
	},
	rope = {
		logic = "npc_dota_dark_carnival_tight_rope",
		pts = { {-3520, -291, 0}, {-3520, -102, 0}, {-3520, 104, 0}, {-3520, 296, 0} },
		exit_pts = { {3372, -291, 0}, {3372, -102, 0}, {3372, 104, 0}, {3372, 296, 0} },
	},
	brawl = {
		logic = "npc_dota_dark_carnival_player_battle_arena",
		pts = { {640, -704, 384}, {-704, -640, 384}, {640, 704, 384}, {-640, 640, 384} },
	},
	holdout = {
		bridges_pts = { {128, 576, 128}, {-128, 576, 128}, {128, 832, 128}, {-128, 832, 128} },
		stadium_pts = { {128, -128, 391}, {-128, -128, 391}, {128, 128, 391}, {-128, 128, 391} },
	},
}

function sready.offset_pt(room_o, off, fallback_z)
	local rz = room_o.z or 0
	local oz = off[3] or 0
	local z
	if oz == 0 then
		z = (math.abs(rz) > 32) and rz or (fallback_z or rz)
	elseif math.abs(rz) <= 64 then
		z = rz + oz
	else
		z = oz
	end
	return Vector(room_o.x + off[1], room_o.y + off[2], z)
end

function sready.rope_dir(hero, pos, al_hint)
	if rope.dir == 1 or rope.dir == -1 then return rope.dir end
	if rope.dir_retry and now() < rope.dir_retry then return 1 end
	pos = pos or Entity.GetAbsOrigin(hero)
	local ve, vw = 0, 0
	local function vote_edge(p)
		if not p or not GridNav.IsTraversable(p) then return end
		local e_void = (not GridNav.IsTraversable(Vector(p.x + 180, p.y, p.z)))
			and (not GridNav.IsTraversable(Vector(p.x + 320, p.y, p.z)))
		local w_void = (not GridNav.IsTraversable(Vector(p.x - 180, p.y, p.z)))
			and (not GridNav.IsTraversable(Vector(p.x - 320, p.y, p.z)))
		if e_void and not w_void and GridNav.IsTraversable(Vector(p.x - 180, p.y, p.z)) then
			ve = ve + 1
		elseif w_void and not e_void and GridNav.IsTraversable(Vector(p.x + 180, p.y, p.z)) then
			vw = vw + 1
		end
	end
	if hero then
		for _, pe in ipairs(plates.ally_info(hero)) do
			if pe.pos and (pe.pos - pos):Length2D() < 2600 then vote_edge(pe.pos) end
		end
	end
	vote_edge(pos)
	local dir, src = nil, nil
	if rope.logic and rope.logic ~= false and math.abs(rope.logic.x - pos.x) > 300 then
		dir, src = (rope.logic.x > pos.x) and 1 or -1, "logic"
	elseif ve > vw then dir, src = 1, "edge"
	elseif vw > ve then dir, src = -1, "edge"
	else
		local ex_r = exit_spot(hero)
		if ex_r and math.abs(ex_r.x - pos.x) > 2000 then
			dir, src = (ex_r.x > pos.x) and 1 or -1, "exit"
		end
	end
	local al = al_hint or rope.entry_airlock
	if not dir and al then
		if math.abs(pos.x - al.x) > 240 then
			dir, src = (pos.x > al.x) and 1 or -1, "airlock"
		else
			for _, e in ipairs(plates.get_scene_lists() or {}) do
				if Entities.Contains(e) then
					local m = plates.prop_model(e)
					if m and m:find("entrance_door", 1, true) then
						local eo = Entity.GetAbsOrigin(e)
						if eo and (eo - al):Length2D() < 650 and math.abs(eo.x - al.x) > 60 then
							dir, src = (eo.x > al.x) and 1 or -1, "door"
							break
						end
					end
				end
			end
			if not dir then
				local e_ok = GridNav.IsTraversable(Vector(al.x + 1100, al.y, pos.z))
					and not GridNav.IsTraversable(Vector(al.x + 1380, al.y, pos.z))
				local w_ok = GridNav.IsTraversable(Vector(al.x - 1100, al.y, pos.z))
					and not GridNav.IsTraversable(Vector(al.x - 1380, al.y, pos.z))
				if e_ok and not w_ok then dir, src = 1, "probe" elseif w_ok and not e_ok then dir, src = -1, "probe" end
			end
		end
	end
	if dir then
		rope.dir = dir
		log("rope: dir", dir, src)
		return dir
	end
	rope.dir_retry = now() + 0.5
	return 1
end

function sready.rope_pt(room_o, off, fallback_z)
	local dir = rope.dir or 1
	return sready.offset_pt(room_o, {off[1] * dir, off[2], off[3]}, fallback_z)
end

function sready.find_room_origin(hero, kind)
	local rc = sready._room_c
	if not rc then rc = {}; sready._room_c = rc end
	local tc = os.clock()
	local c = rc[kind]
	if c and c.hero == hero and c.enc == run.encounter and tc - c.t < 0.1 then return c.v end
	local v = sready._find_room_origin_raw(hero, kind)
	rc[kind] = {t = tc, hero = hero, enc = run.encounter, v = v}
	return v
end

function sready._find_room_origin_raw(hero, kind)
	local cfg = sready.MAP_OFFSETS[kind]
	local pos = Entity.GetAbsOrigin(hero)
	if cfg and cfg.logic then
		local best_o, best_d = nil, 7500
		for _, npc in ipairs(fight.world()) do
			if npc ~= hero and Entity.IsEntity(npc) then
				local un = NPC.GetUnitName(npc)
				if un == cfg.logic then
					local o = Entity.GetAbsOrigin(npc)
					local d = (o - pos):Length2D()
					if d < best_d then best_o, best_d = o, d end
				end
			end
		end
		if best_o then return best_o end
		local ents = fight.entities()
		local fro = sready._fro
		local fro_hit = fro ~= nil and fro.ents == ents and fro.kind == kind and fro.hero == hero
		if fro_hit then best_o = fro.o end
		for _, e in ipairs(fro_hit and {} or ents) do
			if e ~= hero and Entity.IsEntity(e) then
				local matched = false
				if Entity.GetUnitName then
					local ok_u, un = pcall(Entity.GetUnitName, e)
					if ok_u and un == cfg.logic then matched = true end
				end
				if not matched and Entity.GetUnitDesignerName then
					local ok_d, dn = pcall(Entity.GetUnitDesignerName, e)
					if ok_d and dn == cfg.logic then matched = true end
				end
				if not matched and kind == "globe" then
					local ok_c, cn = pcall(Entity.GetClassName, e)
					if ok_c and type(cn) == "string" then
						local lcn = cn:lower()
						if (lcn:find("rolling_globe", 1, true) or lcn:find("rollingglobe", 1, true) or lcn:find("globetrot", 1, true))
							and not lcn:find("ball", 1, true) then
							matched = true
						end
					end
				end
				if matched then
					local ok_o, o = pcall(Entity.GetAbsOrigin, e)
					if ok_o and o then
						local d = (o - pos):Length2D()
						if d < best_d then best_o, best_d = o, d end
					end
				end
			end
		end
		sready._fro = {ents = ents, kind = kind, hero = hero, o = best_o}
		if best_o then
			if kind == "globe" and side.globe then
				side.globe.enc = run.encounter
				side.globe.room_o = best_o
			end
			return best_o
		end
	end
	if kind == "globe" then
		local bsx, bsy, bsz, bcnt = 0, 0, 0, 0
		for _, ball in ipairs(plates.get_globe_balls()) do
			if Entities.Contains(ball) then
				local bo = Entity.GetAbsOrigin(ball)
				if bo and (bo - pos):Length2D() < 5500 and not plates.is_old_point(bo, 240) then
					bsx, bsy, bsz, bcnt = bsx + bo.x, bsy + bo.y, bsz + bo.z, bcnt + 1
				end
			end
		end
		if bcnt >= 2 then
			local ctr = Vector(bsx / bcnt, bsy / bcnt, bsz / bcnt)
			if side.globe then side.globe.enc, side.globe.room_o = run.encounter, ctr end
			return ctr
		end
		if side.globe and side.globe.room_o and side.globe.enc == run.encounter
			and (side.globe.room_o - pos):Length2D() < 6000 then
			return side.globe.room_o
		end
		local all_props = plates.get_scene_lists()
		local sx, sy, sz, cnt = 0, 0, 0, 0
		local by_m = {}
		for _, e in ipairs(all_props) do
			if Entities.Contains(e) then
				local o = Entity.GetAbsOrigin(e)
				if o and (o - pos):Length2D() < 5500 and not plates.is_old_point(o, 240) then
					local tag = plates.entity_tag(e)
					local m = plates.prop_model(e)
					if tag ~= "" and (tag:find("carnival_ball", 1, true) or tag:find("rolling_globe", 1, true)
						or tag:find("player_ball", 1, true) or tag:find("globe", 1, true))
						and not tag:find("target", 1, true) and not tag:find("cannon", 1, true)
						and not tag:find("debris", 1, true) and not tag:find("projectile", 1, true)
						and not tag:find("dummy", 1, true) and not tag:find("button", 1, true) and not tag:find("plate", 1, true) then
						sx, sy, sz, cnt = sx + o.x, sy + o.y, sz + o.z, cnt + 1
					elseif m then
						local g4 = by_m[m]
						if not g4 then g4 = {}; by_m[m] = g4 end
						g4[#g4 + 1] = o
					end
				end
			end
		end
		if cnt >= 2 then
			local ctr = Vector(sx / cnt, sy / cnt, sz / cnt)
			if side.globe then side.globe.enc, side.globe.room_o = run.encounter, ctr end
			return ctr
		end
		for _, g4 in pairs(by_m) do
			if #g4 == 4 then
				local cx = (g4[1].x + g4[2].x + g4[3].x + g4[4].x) * 0.25
				local cy = (g4[1].y + g4[2].y + g4[3].y + g4[4].y) * 0.25
				local cz = (g4[1].z + g4[2].z + g4[3].z + g4[4].z) * 0.25
				local rmin, rmax, zmin, zmax = math.huge, 0, math.huge, -math.huge
				for _, p4 in ipairs(g4) do
					local rd = math.sqrt((p4.x - cx) ^ 2 + (p4.y - cy) ^ 2)
					if rd < rmin then rmin = rd end
					if rd > rmax then rmax = rd end
					if p4.z < zmin then zmin = p4.z end
					if p4.z > zmax then zmax = p4.z end
				end
				if (zmax - zmin) <= 45 and rmin >= 480 and rmax <= 820 and rmax <= rmin * 1.35 then
					local min_edge, max_edge = math.huge, 0
					for a = 1, 4 do
						for b = a + 1, 4 do
							local ed = (g4[a] - g4[b]):Length2D()
							if ed < min_edge then min_edge = ed end
							if ed > max_edge then max_edge = ed end
						end
					end
					if min_edge >= 720 and max_edge <= 1450 then
						local ctr = Vector(cx, cy, cz)
						if side.globe then side.globe.enc, side.globe.room_o = run.encounter, ctr end
						return ctr
					end
				end
			end
		end
		return nil
	end
	if kind == "rope" then
		if rope.logic and rope.logic ~= false and (rope.logic - pos):Length2D() < 7500 then
			return rope.logic
		end
		local all_props, airlocks = plates.get_scene_lists()
		local rx, ry, rz, rcnt = 0, 0, 0, 0
		for _, e in ipairs(all_props) do
			if Entities.Contains(e) then
				local m = plates.prop_model(e)
				if m and m:find("rope_model", 1, true) then
					local o = Entity.GetAbsOrigin(e)
					if o and (o - pos):Length2D() < 6500 then
						rx, ry, rz, rcnt = rx + o.x, ry + o.y, rz + o.z, rcnt + 1
					end
				end
			end
		end
		if rcnt >= 2 then
			local ctr = Vector(rx / rcnt, ry / rcnt, pos.z)
			if not rope.dir and math.abs(ctr.x - pos.x) > 300 then
				rope.dir = (ctr.x > pos.x) and 1 or -1
				log("rope: dir", rope.dir, "rope_model")
			end
			rope.derived_origin = ctr
			return ctr
		end
		if rope.derived_origin and (rope.derived_origin - pos):Length2D() < 7500 then
			return rope.derived_origin
		end
		local ref_sp = run.stage_start_pos or pos
		local best_al, best_ad = nil, 2600
		for _, al in ipairs(airlocks or {}) do
			if Entities.Contains(al) then
				local ao = Entity.GetAbsOrigin(al)
				if ao then
					local d = (ao - ref_sp):Length2D()
					if d < best_ad then best_al, best_ad = ao, d end
				end
			end
		end
		if best_al then
			rope.entry_airlock = best_al
			local dir = sready.rope_dir(hero, pos, best_al)
			local ctr = Vector(best_al.x + dir * 4462, best_al.y, pos.z)
			if rope.dir then rope.derived_origin = ctr end
			return ctr
		end
		local ex_r = exit_spot(hero)
		if ex_r and math.abs(ex_r.x - pos.x) > 2000 then
			local dir = (ex_r.x > pos.x) and 1 or -1
			rope.dir = rope.dir or dir
			local ctr = Vector(ex_r.x - dir * 4713, ex_r.y, pos.z)
			rope.derived_origin = ctr
			return ctr
		end
		return nil
	elseif kind == "cannon" then
		local all_props = plates.get_scene_lists()
		local sx, sy, sz, cnt = 0, 0, 0, 0
		local by_m = {}
		for _, e in ipairs(all_props) do
			if Entities.Contains(e) then
				local o = Entity.GetAbsOrigin(e)
				if o and (o - pos):Length2D() < 5500 then
					local m = plates.prop_model(e)
					if m then
						if (m:find("canival_cannon", 1, true) or m:find("cannon", 1, true) or m:find("launcher", 1, true))
							and not m:find("target", 1, true) and not m:find("duck", 1, true)
							and not m:find("ring", 1, true) and not m:find("balloon", 1, true)
							and not m:find("dummy", 1, true) and not m:find("gold", 1, true)
							and not m:find("button", 1, true) and not m:find("plate", 1, true)
							and not m:find("debris", 1, true) and not m:find("projectile", 1, true) then
							sx, sy, sz, cnt = sx + o.x, sy + o.y, sz + o.z, cnt + 1
						else
							local g = by_m[m]
							if not g then g = {}; by_m[m] = g end
							g[#g + 1] = o
						end
					end
				end
			end
		end
		if cnt >= 2 then return Vector(sx / cnt, sy / cnt, sz / cnt) end
		for _, g in pairs(by_m) do
			if #g == 4 then
				local cx = (g[1].x + g[2].x + g[3].x + g[4].x) * 0.25
				local cy = (g[1].y + g[2].y + g[3].y + g[4].y) * 0.25
				local cz = (g[1].z + g[2].z + g[3].z + g[4].z) * 0.25
				local rmin, rmax, zmin, zmax = math.huge, 0, math.huge, -math.huge
				for _, p4 in ipairs(g) do
					local rd = math.sqrt((p4.x - cx) ^ 2 + (p4.y - cy) ^ 2)
					if rd < rmin then rmin = rd end
					if rd > rmax then rmax = rd end
					if p4.z < zmin then zmin = p4.z end
					if p4.z > zmax then zmax = p4.z end
				end
				if (zmax - zmin) <= 40 and rmin >= 140 and rmax <= 230 and rmax <= rmin * 1.20 then
					local min_edge = math.huge
					for a = 1, 4 do
						for b = a + 1, 4 do
							local ed = (g[a] - g[b]):Length2D()
							if ed < min_edge then min_edge = ed end
						end
					end
					if min_edge >= 200 and min_edge <= 320 then
						return Vector(cx, cy, cz)
					end
				end
			end
		end
		local known_c = Vector(-6400, 2048, 512)
		if (known_c - pos):Length2D() < 4600 then
			for _, off in ipairs(sready.MAP_OFFSETS.cannon.pts) do
				local pt = Vector(known_c.x + off[1], known_c.y + off[2], off[3])
				local wp = GridNav.IsTraversable(pt) and pt or spot.snap_walkable(pt, 210)
				if wp and plates.near_path_ok(pos, wp, 160) then
					return known_c
				end
			end
		end
	end
	return nil
end

function sready.post_round_loot(hero, pos)
	if hp_frac(hero) <= 0.35 then return false end
	if #fight.enemies(hero, pos, 550) > 0 then return false end
	local t = now()
	side.post_loot_since = side.post_loot_since or t
	if t - side.post_loot_since > 5.5 then return false end
	local drop, info = nearest_pickup(hero, 1500, {fast = true, coins_only = true, safe_only = true, include_physical = true, check_path = true})
	if drop and info then
		if plates.approach_pickup(hero, drop, info, 2.8) then
			set_task("sideshow", "loot coins")
			return true
		end
	end
	local rewards = side.scan_pickups_and_hazards(hero, pos, 1400)
	if rewards and #rewards > 0 then
		local best_r = rewards[1]
		if best_r and best_r.pos and (best_r.val or 0) >= 35 and plates.near_path_ok(pos, best_r.pos, 110) then
			set_task("sideshow", "loot coins")
			walk_to(best_r.pos, false)
			return true
		end
	end
	return false
end

function sready.add_rect_extrapolation(out, group, peers, props, prio)
	if #group < 3 then return false end
	local added = false
	for i = 1, #group do
		for j = i + 1, #group do
			for k = j + 1, #group do
				local pts = {group[i].pos, group[j].pos, group[k].pos}
				for ci = 1, 3 do
					local c = pts[ci]
					local a = pts[ci == 1 and 2 or 1]
					local b = pts[ci == 3 and 2 or 3]
					if math.abs(a.z - c.z) <= 65 and math.abs(b.z - c.z) <= 65 then
						local dax, day = a.x - c.x, a.y - c.y
						local dbx, dby = b.x - c.x, b.y - c.y
						local la = math.sqrt(dax * dax + day * day)
						local lb = math.sqrt(dbx * dbx + dby * dby)
						if la >= 95 and la <= 1900 and lb >= 95 and lb <= 1900 then
							local cos_ang = (dax * dbx + day * dby) / (la * lb)
							if math.abs(cos_ang) <= 0.40 then
								local dpt = Vector(a.x + b.x - c.x, a.y + b.y - c.y, (a.z + b.z) * 0.5)
								local best_pd, snap = 280, nil
								for _, pr in ipairs(props) do
									if math.abs(pr.pos.z - dpt.z) <= 65 then
										local pd = (pr.pos - dpt):Length2D()
										if pd < best_pd then best_pd, snap = pd, pr.pos end
									end
								end
								local target = snap or dpt
								if not sready.occupied(peers, target, 95) then
									local score = prio + math.abs(cos_ang) * 0.5 - (snap and 0.15 or 0)
									sready.push_pt(out, target, score, nil, false, 85)
									added = true
								end
							end
						end
					end
				end
			end
		end
	end
	return added
end

function sready.add_line_extrapolation(out, group, peers, prio)
	if #group < 2 then return end
	local best_d, a, b = math.huge, nil, nil
	for i = 1, #group do
		for j = i + 1, #group do
			local d = (group[j].pos - group[i].pos):Length2D()
			if d >= 90 and d <= 480 and d < best_d then
				best_d, a, b = d, group[i].pos, group[j].pos
			end
		end
	end
	if not a then return end
	local dx, dy = b.x - a.x, b.y - a.y
	local z = a.z
	if best_d >= 250 then
		local mid = Vector((a.x + b.x) * 0.5, (a.y + b.y) * 0.5, z)
		if not sready.occupied(peers, mid, 80) then sready.push_pt(out, mid, prio, nil, false, 75) end
	end
	for _, k in ipairs({-1, 2, -2, 3}) do
		local p = Vector(a.x + dx * k, a.y + dy * k, z)
		if not sready.occupied(peers, p, 80) then sready.push_pt(out, p, prio + math.abs(k) * 0.1, nil, false, 75) end
	end
	if best_d >= 95 and best_d <= 440 then
		local px, py = -dy, dx
		for _, pt in ipairs({
			Vector(a.x + px, a.y + py, z),
			Vector(a.x - px, a.y - py, z),
			Vector(b.x + px, b.y + py, z),
			Vector(b.x - px, b.y - py, z),
			Vector((a.x + b.x) * 0.5 + px * 0.5, (a.y + b.y) * 0.5 + py * 0.5, z),
			Vector((a.x + b.x) * 0.5 - px * 0.5, (a.y + b.y) * 0.5 - py * 0.5, z),
		}) do
			if not sready.occupied(peers, pt, 80) then
				sready.push_pt(out, pt, prio + 0.08, nil, false, 75)
			end
		end
	end
end

function sready.gather(hero, pos, anchor, opts)
	local t = now()
	local want_cannon = opts and opts.cannon
	sready.ref_pos = pos
	sready.mystery_mode = (opts and opts.mystery) == true
	sready.brawl_mode = (opts and opts.brawl) == true
	sready.rope_mode = (opts and opts.rope) == true
	sready.globe_mode = (opts and opts.globe) == true
	local rope_from_old = (opts and opts.rope) and run.stage_start_pos ~= nil and plates.is_old_point(run.stage_start_pos, 650)
	sready.exclude_start = (not run.in_airlock) and (not backstage_open()) and (rope_from_old or (not (opts and opts.rope) and plates.start_is_old()))
	sready.max_dz = 520
	local peers, ready_peers, still_peers = sready.update_peers(hero, t, opts)
	local strict = opts and opts.strict
	local out = {}
	local saw_signal = (#ready_peers > 0) or wants("StandOnPressurePlate")

	local individual_pads = false
	for i = 1, #ready_peers do
		for j = i + 1, #ready_peers do
			if (ready_peers[j].pos - ready_peers[i].pos):Length2D() > 120 then
				individual_pads = true
				break
			end
		end
		if individual_pads then break end
	end

	side.prune_fx(t)
	for _, pd in pairs(side.pads) do
		if pd.pos and (pd.pos - pos):Length2D() < 3800 and not sready.occupied(peers, pd.pos, 118) then
			saw_signal = true
			sready.push_pt(out, pd.pos, 1.15, nil, false, 85)
		end
	end

	local mbox_pts = {}
	for _, npc in ipairs(fight.world()) do
		if npc ~= hero and Entity.IsAlive(npc) and not Entity.IsDormant(npc) and not NPC.IsHero(npc) and not plates.is_old_npc(npc) then
			local name = (NPC.GetUnitName(npc) or ""):lower()
			local o = Entity.GetAbsOrigin(npc)
			local d = (o - pos):Length2D()
			if sready.mystery_mode and name == "npc_dota_dark_carnival_ringmaster_box" and d < 5200 then
				mbox_pts[#mbox_pts + 1] = o
			elseif d < 4200 then
				if want_cannon and (name:find("cannon", 1, true) or name:find("launcher", 1, true))
					and name ~= "npc_dota_dark_carnival_hero_cannonball"
					and not name:find("target", 1, true) and not name:find("duck", 1, true)
					and not name:find("ring", 1, true) and not name:find("balloon", 1, true)
					and not name:find("dummy", 1, true) then
					saw_signal = true
					if not sready.occupied(peers, o, 115) then
						sready.push_pt(out, o, 0.75, npc, true, 85)
					end
				elseif sready.is_button_unit(name) then
					saw_signal = true
					if not sready.occupied(peers, o, 118) then
						sready.push_pt(out, o, 1, npc, true, 85)
					end
				elseif name == "npc_dota_thinker" then
					local mod = (first_modifier(npc) or ""):lower()
					if mod:find("plate", 1, true) or mod:find("button", 1, true)
						or mod:find("start_pad", 1, true) or mod:find("ready_pad", 1, true)
						or mod:find("start_zone", 1, true) or (mod:find("ready", 1, true) and mod:find("dark_carnival", 1, true)) then
						saw_signal = true
						if not sready.occupied(peers, o, 118) then
							sready.push_pt(out, o, 1.35, nil, false, 85)
						end
					end
				end
			end
		end
	end

	local props = {}
	local all_props = plates.get_scene_lists()
	for _, e in ipairs(all_props) do
		if Entities.Contains(e) then
			local o = Entity.GetAbsOrigin(e)
			if (o - pos):Length2D() < 4600 then
				local m = sready.prop_model(e)
				props[#props + 1] = {pos = o, model = m}
				local is_cannon_prop = want_cannon and m ~= nil
					and (m:find("canival_cannon", 1, true) or m:find("cannon", 1, true) or m:find("launcher", 1, true))
					and not m:find("target", 1, true) and not m:find("duck", 1, true)
					and not m:find("ring", 1, true) and not m:find("balloon", 1, true)
					and not m:find("debris", 1, true) and not m:find("projectile", 1, true)
				if is_cannon_prop then
					saw_signal = true
					if not sready.occupied(peers, o, 110) then
						local stand_p = GridNav.IsTraversable(o) and o or spot.snap_walkable(o, 180)
						if stand_p then sready.push_pt(out, stand_p, 0.95, nil, false, 80) end
					end
				elseif sready.is_button_model(m) and (not strict or saw_signal or #still_peers >= 2) then
					local btn_old_r = sready.rope_mode and 560 or (sready.mystery_mode and 430 or 320)
					local btn_is_old = plates.is_old_point(o, btn_old_r)
						or (sready.exclude_start and run.stage_start_pos and (o - run.stage_start_pos):Length2D() < (sready.rope_mode and 560 or 200))
					if not btn_is_old then
						local occ = sready.occupied(peers, o, sready.brawl_mode and 105 or 90)
						if occ then
							saw_signal = true
						else
							local pad_ok = nil
							if sready.rope_mode and not GridNav.IsTraversable(o) then pad_ok = true end
							local b_prio = 1.5
							if sready.mystery_mode and #mbox_pts > 0 then
								local min_d2 = math.huge
								for _, bp in ipairs(mbox_pts) do
									local dx, dy = o.x - bp.x, o.y - bp.y
									local d2 = dx * dx + dy * dy
									if d2 < min_d2 then min_d2 = d2 end
								end
								if min_d2 <= 1450 * 1450 then
									b_prio = 0.75 + math.sqrt(min_d2) / 12000
								end
							end
							if b_prio > 0.90 and #ready_peers > 0 then
								for _, rp in ipairs(ready_peers) do
									if math.abs((o.z or rp.pos.z) - rp.pos.z) <= 65 and (o - rp.pos):Length2D() <= 950 then
										b_prio = 0.85
										break
									end
								end
							end
							if sready.push_pt(out, o, b_prio, nil, false, 80, pad_ok) then
								saw_signal = true
							end
						end
					end
				end
			end
		end
	end

	local learned_models = {}
	for _, rp in ipairs(ready_peers) do
		local best_d, best_m, best_z = 110, nil, rp.pos.z
		for _, pr in ipairs(props) do
			if pr.model and math.abs(pr.pos.z - rp.pos.z) <= 55 then
				local d = (pr.pos - rp.pos):Length2D()
				if d < best_d then best_d, best_m, best_z = d, pr.model, pr.pos.z end
			end
		end
		if best_m then learned_models[best_m] = best_z end
	end
	if not next(learned_models) and #still_peers >= 2 then
		local seen_m, seen_z = {}, {}
		for _, sp in ipairs(still_peers) do
			local best_d, best_m, best_z = 95, nil, sp.pos.z
			for _, pr in ipairs(props) do
				if pr.model and math.abs(pr.pos.z - sp.pos.z) <= 55 then
					local d = (pr.pos - sp.pos):Length2D()
					if d < best_d then best_d, best_m, best_z = d, pr.model, sp.pos.z end
				end
			end
			if best_m then
				seen_m[best_m] = (seen_m[best_m] or 0) + 1
				seen_z[best_m] = best_z
			end
		end
		for m, cnt in pairs(seen_m) do
			if cnt >= 2 then learned_models[m] = seen_z[m] end
		end
	end
	if next(learned_models) then
		local model_counts = {}
		for _, pr in ipairs(props) do
			local ref_z = pr.model and learned_models[pr.model]
			if ref_z and math.abs(pr.pos.z - ref_z) <= 60 then
				model_counts[pr.model] = (model_counts[pr.model] or 0) + 1
			end
		end
		for _, pr in ipairs(props) do
			local ref_z = pr.model and learned_models[pr.model]
			local cnt = pr.model and model_counts[pr.model] or 0
			if ref_z and cnt >= 2 and cnt <= 6 and math.abs(pr.pos.z - ref_z) <= 60 and not sready.occupied(peers, pr.pos, 90) then
				saw_signal = true
				sready.push_pt(out, pr.pos, 1.3, nil, false, 80)
			end
		end
	end

	if (opts and (opts.brawl or opts.quad_ok)) or wants("StandOnPressurePlate") then
		local by_m = {}
		local q_max_d = (opts and opts.brawl) and 3200 or 4400
		local q_near = sready.brawl_mode or sready.globe_mode
		local q_old_r = sready.rope_mode and 560 or (sready.mystery_mode and 430 or (q_near and 240 or (sready.exclude_start and 560 or 420)))
		local q_start_ban = sready.rope_mode and 560 or (sready.mystery_mode and 200 or (q_near and 160 or 560))
		for _, pr in ipairs(props) do
			if pr.model and math.abs(pr.pos.z - pos.z) <= 520 and (pr.pos - pos):Length2D() <= q_max_d
				and GridNav.IsTraversable(pr.pos) and not plates.is_old_point(pr.pos, q_old_r)
				and not (sready.exclude_start and run.stage_start_pos and (pr.pos - run.stage_start_pos):Length2D() < q_start_ban) then
				local g = by_m[pr.model]
				if not g then g = {}; by_m[pr.model] = g end
				g[#g + 1] = pr.pos
			end
		end
		local min_r = (opts and opts.brawl) and 240 or 75
		local min_e = (opts and opts.brawl) and 280 or 95
		for _, g in pairs(by_m) do
			if #g == 4 then
				local cx = (g[1].x + g[2].x + g[3].x + g[4].x) * 0.25
				local cy = (g[1].y + g[2].y + g[3].y + g[4].y) * 0.25
				local rmin, rmax = math.huge, 0
				local zmin, zmax = math.huge, -math.huge
				for _, p4 in ipairs(g) do
					local rd = math.sqrt((p4.x - cx) ^ 2 + (p4.y - cy) ^ 2)
					if rd < rmin then rmin = rd end
					if rd > rmax then rmax = rd end
					if p4.z < zmin then zmin = p4.z end
					if p4.z > zmax then zmax = p4.z end
				end
				if (zmax - zmin) <= 65 and rmin >= min_r and rmax <= 1550 and rmax <= rmin * 1.24 then
					local min_edge = math.huge
					for a = 1, 4 do
						for b = a + 1, 4 do
							local ed = (g[a] - g[b]):Length2D()
							if ed < min_edge then min_edge = ed end
						end
					end
					if min_edge >= min_e then
						saw_signal = true
						for _, p4 in ipairs(g) do
							if not sready.occupied(peers, p4, 92) then
								sready.push_pt(out, p4, 1.42, nil, false, 80)
							end
						end
					end
				end
			end
		end
	end

	if strict and not saw_signal then
		if opts and opts.rect_ok and #still_peers >= 3 then
			if sready.add_rect_extrapolation(out, still_peers, peers, props, 2.0) then
				table.sort(out, function(a, b)
					if math.abs(a.prio - b.prio) > 0.05 then return a.prio < b.prio end
					return (a.pos - pos):Length2D() < (b.pos - pos):Length2D()
				end)
				return out, true, peers, ready_peers
			end
		end
		return out, false, peers, ready_peers
	end

	if opts and opts.brawl then
		local brawl_o = sready.find_room_origin(hero, "brawl")
		if brawl_o then
			for _, off in ipairs(sready.MAP_OFFSETS.brawl.pts) do
				local pt = sready.offset_pt(brawl_o, off, pos.z)
				if math.abs((pt.z or pos.z) - pos.z) > 120 then pt = Vector(pt.x, pt.y, pos.z) end
				local best_pd, snap = 180, nil
				for _, pr in ipairs(props) do
					if sready.is_button_model(pr.model) and math.abs(pr.pos.z - pos.z) <= 260 then
						local pd = (pr.pos - pt):Length2D()
						if pd < best_pd then best_pd, snap = pd, pr.pos end
					end
				end
				local target = snap or pt
				local wp = GridNav.IsTraversable(target) and target or spot.snap_walkable(target, 160)
				if wp and not sready.occupied(peers, wp, 105) then
					saw_signal = true
					sready.push_pt(out, wp, snap and 1.38 or 1.75, nil, false, 80)
				end
			end
		end
		if run.last_ping and run.last_ping.pos and (t - (run.last_ping.at or 0)) < 18.0 then
			local lp = run.last_ping.pos
			if (lp - pos):Length2D() < 2800 and not sready.occupied(peers, lp, 95) then
				local best_pd, snap = 220, nil
				for _, pr in ipairs(props) do
					if math.abs(pr.pos.z - pos.z) <= 85 then
						local pd = (pr.pos - lp):Length2D()
						if pd < best_pd then best_pd, snap = pd, pr.pos end
					end
				end
				sready.push_pt(out, snap or Vector(lp.x, lp.y, pos.z), 1.60, nil, false, 80)
			end
		end
	end
	if opts and opts.rope then
		local rope_o = sready.find_room_origin(hero, "rope")
		if rope_o then
			for _, off in ipairs(sready.MAP_OFFSETS.rope.pts) do
				local pt = sready.rope_pt(rope_o, off, pos.z)
				local best_pd, snap = 160, nil
				for _, pr in ipairs(props) do
					if sready.is_button_model(pr.model) and math.abs(pr.pos.z - pt.z) <= 85 then
						local pd = (pr.pos - pt):Length2D()
						if pd < best_pd then best_pd, snap = pd, pr.pos end
					end
				end
				local target = snap or pt
				local wp = GridNav.IsTraversable(target) and target or spot.snap_walkable(target, 150)
				if wp and not sready.occupied(peers, wp, 86) then
					saw_signal = true
					sready.push_pt(out, wp, snap and 1.10 or 1.45, nil, false, 75)
				end
			end
		end
	end
	if not (opts and opts.rope) then
		if #ready_peers >= 3 then
			sready.add_rect_extrapolation(out, ready_peers, peers, props, 1.65)
		end
		if #still_peers >= 3 then
			sready.add_rect_extrapolation(out, still_peers, peers, props, #ready_peers > 0 and 1.9 or 2.8)
		elseif #ready_peers > 0 and #ready_peers + #still_peers >= 3 then
			local combo_peers, seen_u = {}, {}
			for _, rp in ipairs(ready_peers) do combo_peers[#combo_peers + 1] = rp; seen_u[rp.unit] = true end
			for _, sp in ipairs(still_peers) do if not seen_u[sp.unit] then combo_peers[#combo_peers + 1] = sp end end
			if #combo_peers >= 3 then
				sready.add_rect_extrapolation(out, combo_peers, peers, props, 1.85)
			end
		end
	end

	local ref_group = #ready_peers >= 2 and ready_peers or ((not (opts and opts.rope) and #still_peers >= 2) and still_peers or {})
	if #ref_group >= 2 then
		local line_prio = (opts and opts.rope and #ready_peers >= 2) and 0.85 or (#ready_peers >= 2 and 2.2 or 4.2)
		sready.add_line_extrapolation(out, ref_group, peers, line_prio)
	end

	local _, _, team_c = plates.ally_info(hero)
	local cl_avoid = sready.exclude_start and run.stage_start_pos or nil
	local cl_avoid_r = cl_avoid and (sready.mystery_mode and 220 or ((sready.brawl_mode or sready.rope_mode or sready.globe_mode) and 200 or 680)) or nil
	local has_good_btn = false
	for _, c in ipairs(out) do
		if c.prio <= 1.6 and (c.vis ~= false or sready.mystery_mode) then has_good_btn = true break end
	end
	if not has_good_btn then
		local cluster = plates.find_cluster(hero, (ready_peers[1] and ready_peers[1].pos) or anchor or team_c, 4600, cl_avoid, cl_avoid_r)
		if #cluster >= 3 then
			local base_p = (#ready_peers > 0) and 2.3 or (team_c and 3.1 or 3.8)
			for ci, pt in ipairs(cluster) do
				local occ = sready.occupied(peers, pt, 88)
				if not occ then
					sready.push_pt(out, pt, base_p + ci * 0.05, nil, false, 78)
				end
			end
		end
	end

	local hubs = {}
	if not has_good_btn and not (opts and opts.rope) then
		for _, rp in ipairs(ready_peers) do hubs[#hubs + 1] = {pos = rp.pos, p = 2.9} end
		if anchor then hubs[#hubs + 1] = {pos = anchor, p = 3.6} end
		if #hubs == 0 then
			for _, sp in ipairs(still_peers) do hubs[#hubs + 1] = {pos = sp.pos, p = 4.8} end
			if #hubs == 0 and team_c and (team_c - pos):Length2D() > 450 then
				hubs[#hubs + 1] = {pos = team_c, p = 5.2}
			end
		end
	end
	if #hubs > 0 then
		for _, pr in ipairs(props) do
			local pm = pr.model and pr.model:lower() or ""
			local skip_decor = pm:find("door", 1, true) or pm:find("filler", 1, true) or pm:find("pipe", 1, true)
				or pm:find("crumpy", 1, true) or pm:find("wagon", 1, true) or pm:find("closet", 1, true)
				or pm:find("banner", 1, true) or pm:find("fence", 1, true) or pm:find("wall", 1, true)
			if not skip_decor then
				local o = pr.pos
				for _, h in ipairs(hubs) do
					local d = (o - h.pos):Length2D()
					if d >= 80 and d <= 1650 and math.abs(o.z - h.pos.z) <= 65 then
						if not sready.occupied(peers, o, 88) then
							sready.push_pt(out, o, h.p + d / 2600, nil, false, 80)
						end
						break
					end
				end
			end
		end
	end

	if not has_good_btn and not (opts and opts.rope) then
		if not individual_pads and #ready_peers == 1 then
			sready.push_pt(out, ready_peers[1].pos, 8.8, nil, false, 70)
		end
		if anchor and not sready.occupied(peers, anchor, 88) then
			sready.push_pt(out, anchor, 5.6, nil, false, 70)
		end

		local center = (ready_peers[1] and ready_peers[1].pos) or anchor or (still_peers[1] and still_peers[1].pos)
		if center then
			for _, r in ipairs({180, 300, 440}) do
				for k = 0, 7 do
					local ang = k * math.pi / 4
					local pt = Vector(center.x + math.cos(ang) * r, center.y + math.sin(ang) * r, center.z)
					if not sready.occupied(peers, pt, 88) then
						sready.push_pt(out, pt, 7.2 + r / 500, nil, false, 95)
					end
				end
			end
		end
	end

	if opts and opts.rope and #ready_peers > 0 then
		local filtered = {}
		for _, c in ipairs(out) do
			local near_rp = false
			for _, rp in ipairs(ready_peers) do
				if (c.pos - rp.pos):Length2D() <= 900 then near_rp = true break end
			end
			local stale_entry = run.stage_start_pos and (c.pos - run.stage_start_pos):Length2D() < 360
				and (ready_peers[1].pos - run.stage_start_pos):Length2D() > 500
			if near_rp and not stale_entry then filtered[#filtered + 1] = c end
		end
		if #filtered > 0 then out = filtered end
	end

	table.sort(out, function(a, b)
		if (a.vis ~= false) ~= (b.vis ~= false) then return a.vis ~= false end
		if math.abs(a.prio - b.prio) > 0.05 then return a.prio < b.prio end
		return (a.pos - pos):Length2D() < (b.pos - pos):Length2D()
	end)
	return out, saw_signal or (#out > 0), peers, ready_peers
end

function sready.cannon_unit_name(nm)
	if nm ~= "npc_dota_dark_carnival_hero_cannonball"
		and (nm:find("cannon", 1, true) or nm:find("launcher", 1, true))
		and not nm:find("target", 1, true) and not nm:find("duck", 1, true)
		and not nm:find("ring", 1, true) and not nm:find("balloon", 1, true)
		and not nm:find("dummy", 1, true) and not nm:find("gold", 1, true)
		and not nm:find("button", 1, true) and not nm:find("plate", 1, true)
		and not nm:find("debris", 1, true) and not nm:find("projectile", 1, true) then
		return true
	end
	return false
end

function sready.mount_order(a, b)
	if a.contested ~= b.contested then return not a.contested end
	if a.reach ~= b.reach then return a.reach end
	if a.prio ~= b.prio then return a.prio < b.prio end
	return a.d < b.d
end

function sready.sticky_mount(list, tgt, same_r)
	if not tgt then return nil end
	local have_free_uncontested = list[1] and not list[1].contested
	for _, c in ipairs(list) do
		if not c.taken and (not c.contested or not have_free_uncontested) and ((c.npc and tgt.npc and c.npc == tgt.npc)
			or (tgt.id ~= nil and c.id == tgt.id)
			or (not c.npc and tgt.pos and (c.pos - tgt.pos):Length2D() < same_r)) then
			return c
		end
	end
	return nil
end

function sready.mount_nav_clear(t)
	if t - (sready.last_mount_nav_clear or 0) >= 1.2 or t < (sready.last_mount_nav_clear or 0) then
		sready.last_mount_nav_clear = t
		plates.clear_nav_cache()
	end
end

function sready.cannon_hill_fallback(hero, pos)
	local best, best_sc = nil, math.huge
	for _, npc in ipairs(fight.world()) do
		if npc ~= hero and Entity.IsAlive(npc) and not Entity.IsDormant(npc) and not NPC.IsHero(npc) and not plates.is_old_npc(npc) then
			local nm = (NPC.GetUnitName(npc) or ""):lower()
			if sready.cannon_unit_name(nm) then
				local o = Entity.GetAbsOrigin(npc)
				local d = (o - pos):Length2D()
				if d > 110 and d < 3600 and plates.point_visible(o) ~= false and not plates.is_old_point(o, 500) then
					local wp = GridNav.IsTraversable(o) and o or spot.snap_walkable(o, 210)
					if wp then
						local sc = d - math.max(0, (wp.z or pos.z) - pos.z) * 2.5 - 300
						if sc < best_sc then best, best_sc = wp, sc end
					end
				end
			end
		end
	end
	local all_props = plates.get_scene_lists()
	for _, e in ipairs(all_props) do
		if Entities.Contains(e) then
			local m = sready.prop_model(e)
			if m and (m:find("canival_cannon", 1, true) or m:find("cannon", 1, true) or m:find("launcher", 1, true))
				and not m:find("target", 1, true) and not m:find("duck", 1, true)
				and not m:find("ring", 1, true) and not m:find("balloon", 1, true)
				and not m:find("dummy", 1, true) and not m:find("gold", 1, true)
				and not m:find("button", 1, true) and not m:find("plate", 1, true)
				and not m:find("debris", 1, true) and not m:find("projectile", 1, true) then
				local o = Entity.GetAbsOrigin(e)
				local d = (o - pos):Length2D()
				if d > 110 and d < 4600 and not plates.is_old_point(o, 240) then
					local wp = GridNav.IsTraversable(o) and o or spot.snap_walkable(o, 220)
					if wp then
						local sc = d - math.max(0, (wp.z or pos.z) - pos.z) * 2.5
						if sc < best_sc then best, best_sc = wp, sc end
					end
				end
			end
		end
	end
	if not best then
		local room_o = sready.find_room_origin(hero, "cannon")
		if room_o then
			for _, off in ipairs(sready.MAP_OFFSETS.cannon.pts) do
				local o = sready.offset_pt(room_o, off, pos.z)
				local d = (o - pos):Length2D()
				if d > 110 and d < 4800 and not plates.is_old_point(o, 240) then
					local wp = GridNav.IsTraversable(o) and o or spot.snap_walkable(o, 220)
					if wp then
						local sc = d - math.max(0, (wp.z or pos.z) - pos.z) * 2.5
						if sc < best_sc then best, best_sc = wp, sc end
					end
				end
			end
		end
	end
	if not best then
		for _, e in ipairs(all_props) do
			if Entities.Contains(e) then
				local o = Entity.GetAbsOrigin(e)
				if o and (o.z or pos.z) >= pos.z + 96 then
					local d = (o - pos):Length2D()
					if d > 180 and d < 3800 and not plates.is_old_point(o, 240) then
						local wp = GridNav.IsTraversable(o) and o or spot.snap_walkable(o, 220)
						if wp and plates.near_path_ok(pos, wp, 160) then
							local sc = d - math.max(0, (o.z or pos.z) - pos.z) * 3.0
							if sc < best_sc then best, best_sc = wp, sc end
						end
					end
				end
			end
		end
	end
	if not best then
		local t_now = now()
		local peers = sready.update_peers(hero, t_now, {cannon = true})
		for _, pr in ipairs(peers) do
			if pr.pos and (pr.pos.z or pos.z) >= pos.z + 48 and (pr.pos - pos):Length2D() > 140 then
				local wp = spot.snap_walkable(pr.pos, 180)
				if wp then
					local d = (wp - pos):Length2D()
					if d < best_sc then best, best_sc = wp, d end
				end
			end
		end
	end
	if best and (best - pos):Length2D() > 110 then
		set_task("sideshow", "cannonball: to cannons")
		walk_to(best)
		return true
	end
	return false
end

function sready.cannon_mount(hero, only_reachable)
	local pos = Entity.GetAbsOrigin(hero)
	local t = now()
	side.cannon_bad = side.cannon_bad or {}
	local allies = sready.mount_allies(hero, {cannon = true})
	local function is_bad_id(id)
		return id ~= nil and side.cannon_bad[id] ~= nil and t < side.cannon_bad[id]
	end
	local occupied_cannons, live_cannons = {}, {}
	local raw_cannons = plates.get_cannons()
	if #raw_cannons == 0 and t - (side.cannon_ent_refresh or 0) >= 0.65 then
		side.cannon_ent_refresh = t
		raw_cannons = plates.get_cannons(true)
	end
	for _, can in ipairs(raw_cannons) do
		if Entities.Contains(can) and not Entity.IsDormant(can) then
			local co = Entity.GetAbsOrigin(can)
			if co and (co - pos):Length2D() < 5200 and not plates.is_old_point(co, 240) then
				local occ = false
				for _, a in ipairs(allies) do
					if (a.pos - co):Length2D() < 105 and math.abs((a.pos.z or co.z) - co.z) <= 110 then
						occ = true
						break
					end
				end
				if not occ and Entity.GetField then
					for _, rf in ipairs({"m_hRider", "m_hHero", "m_hOwnerEntity"}) do
						local ok_r, rv = pcall(Entity.GetField, can, rf, false)
						if ok_r and rv and rv ~= hero and Entity.IsEntity(rv) and Entity.IsHero(rv) then
							occ = true
							break
						end
					end
				end
				if occ then
					occupied_cannons[#occupied_cannons + 1] = co
				else
					live_cannons[#live_cannons + 1] = {ent = can, pos = co, id = Entity.GetIndex(can)}
				end
			end
		end
	end
	local function scan(npc)
		return sready.cannon_unit_name((NPC.GetUnitName(npc) or ""):lower())
	end
	local function build_list(ignore_bad)
		local out_l = {}
		local function add_cand(id, npc, o, prio, ent)
			if (not ignore_bad and is_bad_id(id)) or not o then return end
			local d = (o - pos):Length2D()
			if d >= 5200 or plates.is_old_point(o, 240) then return end
			for _, oc in ipairs(occupied_cannons) do
				if (oc - o):Length2D() < 115 then return end
			end
			for _, c in ipairs(out_l) do
				if (c.pos - o):Length2D() < 95 then
					if ent and not c.ent then c.ent = ent end
					return
				end
			end
			local tk, ct = sready.spot_status(hero, pos, o, allies, 105, 115, 165)
			if tk then return end
			local wp = GridNav.IsTraversable(o) and o or spot.snap_walkable(o, 140)
			if not wp then return end
			local reach = plates.near_path_ok(pos, wp, 140)
				or (GridNav.IsTraversableFromTo ~= nil and GridNav.IsTraversableFromTo(pos, wp, false) == true)
			out_l[#out_l + 1] = {id = id, npc = npc, ent = ent, pos = o, wp = wp, d = d, reach = reach, taken = tk, contested = ct, prio = prio}
		end
		for _, lc in ipairs(live_cannons) do
			add_cand(lc.id, nil, lc.pos, 0.5, lc.ent)
		end
		local all_props = plates.get_scene_lists()
		local by_m = {}
		for _, e in ipairs(all_props) do
			if Entities.Contains(e) then
				local eid = Entity.GetIndex(e)
				local m = (ignore_bad or not is_bad_id(eid)) and sready.prop_model(e) or nil
				local o = Entity.GetAbsOrigin(e)
				if m and o and (o - pos):Length2D() < 4800 then
					if (m:find("canival_cannon", 1, true) or m:find("cannon", 1, true) or m:find("launcher", 1, true))
						and not m:find("target", 1, true) and not m:find("duck", 1, true)
						and not m:find("ring", 1, true) and not m:find("balloon", 1, true)
						and not m:find("dummy", 1, true) and not m:find("gold", 1, true)
						and not m:find("button", 1, true) and not m:find("plate", 1, true)
						and not m:find("debris", 1, true) and not m:find("projectile", 1, true) then
						add_cand(eid, nil, o, 1.0)
					else
						local g = by_m[m]
						if not g then g = {}; by_m[m] = g end
						g[#g + 1] = {id = eid, pos = o}
					end
				end
			end
		end
		for _, g in pairs(by_m) do
			if #g == 4 then
				local cx = (g[1].pos.x + g[2].pos.x + g[3].pos.x + g[4].pos.x) * 0.25
				local cy = (g[1].pos.y + g[2].pos.y + g[3].pos.y + g[4].pos.y) * 0.25
				local rmin, rmax, zmin, zmax = math.huge, 0, math.huge, -math.huge
				for _, p4 in ipairs(g) do
					local rd = math.sqrt((p4.pos.x - cx) ^ 2 + (p4.pos.y - cy) ^ 2)
					if rd < rmin then rmin = rd end
					if rd > rmax then rmax = rd end
					if p4.pos.z < zmin then zmin = p4.pos.z end
					if p4.pos.z > zmax then zmax = p4.pos.z end
				end
				if (zmax - zmin) <= 40 and rmin >= 140 and rmax <= 230 and rmax <= rmin * 1.20 then
					local min_edge = math.huge
					for a = 1, 4 do
						for b = a + 1, 4 do
							local ed = (g[a].pos - g[b].pos):Length2D()
							if ed < min_edge then min_edge = ed end
						end
					end
					if min_edge >= 200 and min_edge <= 320 then
						for _, p4 in ipairs(g) do
							add_cand("sq_cannon_" .. tostring(p4.id), nil, p4.pos, 1.3)
						end
					end
				end
			end
		end
		local room_o = sready.find_room_origin(hero, "cannon")
		if room_o then
			for i, off in ipairs(sready.MAP_OFFSETS.cannon.pts) do
				local o = sready.offset_pt(room_o, off, pos.z)
				add_cand("map_cannon_" .. i, nil, o, 1.8)
			end
		end
		for _, npc in ipairs(fight.world()) do
			if npc ~= hero and Entity.IsAlive(npc) and not Entity.IsDormant(npc) and not NPC.IsHero(npc) and not plates.is_old_npc(npc) then
				if scan(npc) and not sready.npc_is_occupied(hero, npc, allies, 135) then
					add_cand(Entity.GetIndex(npc), npc, Entity.GetAbsOrigin(npc), 2.5)
				end
			end
		end
		return out_l
	end
	local list = build_list(false)
	if #list == 0 and next(side.cannon_bad) ~= nil then
		side.cannon_bad = {}
		list = build_list(true)
	end
	if #list == 0 then
		side.cannon_tgt = nil
		sready.mount_nav_clear(t)
		if ui.debug:Get() and not side.cannon_diag_logged then
			side.cannon_diag_logged = true
			local hi = {}
			for _, e in ipairs(plates.get_scene_lists()) do
				if Entities.Contains(e) and #hi < 8 then
					local o = Entity.GetAbsOrigin(e)
					local m = sready.prop_model(e)
					if o and m and (o - pos):Length2D() < 4500 and (o.z or 0) >= (pos.z or 0) + 64 then
						hi[#hi + 1] = string.format("%s@%.0f,%.0f,%.0f", m:match("([^/\\]+)$") or m, o.x, o.y, o.z)
					end
				end
			end
			log("cannonball diag: 0 candidates", string.format("me=%.0f,%.0f,%.0f hi=[%s]", pos.x, pos.y, pos.z, table.concat(hi, ",")))
		end
		return false
	end
	table.sort(list, sready.mount_order)
	local best = sready.sticky_mount(list, side.cannon_tgt, 80)
	if not best then
		best = list[1]
		side.cannon_tgt = best and {npc = best.npc, pos = best.pos, id = best.id} or nil
		side.cannon_try = 0
		side.cannon_mount_id, side.cannon_mount_since = nil, nil
	end
	if not best or (only_reachable and not best.reach) then
		if only_reachable then sready.mount_nav_clear(t) end
		return false
	end
	local d_wp = (best.wp - pos):Length2D()
	if d_wp > 140 and stalled(pos, best.wp, 4.5) then
		side.cannon_bad[best.id] = t + 7.0
		side.cannon_tgt, side.cannon_mount_id, side.cannon_mount_since = nil, nil, nil
		return true
	end
	set_task("sideshow", "cannonball: enter cannon")
	if best.npc then
		if best.d <= 220 then
			if side.cannon_mount_id ~= best.id or not side.cannon_mount_since then
				side.cannon_mount_id, side.cannon_mount_since = best.id, t
			elseif t - side.cannon_mount_since > 4.8 then
				side.cannon_bad[best.id] = t + 8.0
				side.cannon_tgt, side.cannon_mount_id, side.cannon_mount_since = nil, nil, nil
				log("cannonball: skipping unresponsive cannon", best.id)
				return true
			end
			if t >= (side.cannon_click_t or 0) then
				side.cannon_click_t = t + 0.65
				side.cannon_try = (side.cannon_try or 0) + 1
				local mode = (side.cannon_try - 1) % 3
				run.last_move = nil
				if mode == 0 then
					order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_TARGET, best.npc, nil, nil, true)
				elseif mode == 1 then
					order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, best.npc, nil, nil, true)
				else
					move_to(best.wp, false)
				end
			end
			return true
		end
		side.cannon_mount_id, side.cannon_mount_since = best.id, nil
		walk_to(best.wp, false)
		return true
	end
	if d_wp > 105 then
		side.cannon_mount_id, side.cannon_mount_since = best.id, nil
		walk_to(best.wp, false)
	else
		if side.cannon_mount_id ~= best.id or not side.cannon_mount_since then
			side.cannon_mount_id, side.cannon_mount_since = best.id, t
		elseif t - side.cannon_mount_since > 3.8 then
			side.cannon_bad[best.id] = t + 8.0
			side.cannon_tgt, side.cannon_mount_id, side.cannon_mount_since = nil, nil, nil
			log("cannonball: skipping unresponsive trigger", best.id)
			return true
		end
		if best.ent and Entities.Contains(best.ent) and t >= (side.cannon_click_t or 0) then
			side.cannon_click_t = t + 0.65
			side.cannon_try = (side.cannon_try or 0) + 1
			local mode = (side.cannon_try - 1) % 3
			run.last_move = nil
			if mode == 0 then
				move_to((d_wp > 30) and best.wp or best.pos, false)
			elseif mode == 1 then
				order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_TARGET, best.ent, nil, nil, true)
			else
				if not order_interact(best.ent) then
					move_to(best.pos, false)
				end
			end
		elseif d_wp > 35 then
			move_to(best.wp, false)
		elseif (best.pos - pos):Length2D() > 30 then
			move_to(best.pos, false)
		end
	end
	return true
end

function sready.unicycle_mount(hero, only_reachable)
	local pos = Entity.GetAbsOrigin(hero)
	local t = now()
	local allies = sready.mount_allies(hero, {unicycle = true})
	side.uni_bad = side.uni_bad or {}
	local function is_bad_id(id)
		return id ~= nil and side.uni_bad[id] ~= nil and t < side.uni_bad[id]
	end
	local list = {}
	local function add_cand(id, npc, o, prio)
		if is_bad_id(id) or not o then return end
		local d = (o - pos):Length2D()
		if d >= 5500 or plates.is_old_point(o, 260) then return end
		for _, c in ipairs(list) do
			if (c.pos - o):Length2D() < 95 then return end
		end
		local tk, ct = sready.spot_status(hero, pos, o, allies, 140, 175, 260)
		if tk then return end
		local wp = GridNav.IsTraversable(o) and o or spot.snap_walkable(o, 180)
		if not wp then return end
		local reach = plates.near_path_ok(pos, wp, 140)
		list[#list + 1] = {id = id, npc = npc, pos = o, wp = wp, d = d, reach = reach, taken = tk, contested = ct, prio = prio}
	end
	local all_props = plates.get_scene_lists()
	for _, e in ipairs(all_props) do
		if Entities.Contains(e) then
			local eid = Entity.GetIndex(e)
			local m = not is_bad_id(eid) and sready.prop_model(e) or nil
			if m and (m:find("unicycle", 1, true) or m:find("motorcycle", 1, true) or m:find("motorbike", 1, true))
				and not m:find("target", 1, true) and not m:find("debris", 1, true)
				and not m:find("projectile", 1, true) and not m:find("dummy", 1, true)
				and not m:find("button", 1, true) and not m:find("plate", 1, true) then
				add_cand(eid, nil, Entity.GetAbsOrigin(e), 1)
			end
		end
	end
	local room_o = sready.find_room_origin(hero, "unicycle")
	if room_o then
		for i, off in ipairs(sready.MAP_OFFSETS.unicycle.pts) do
			local o = sready.offset_pt(room_o, off, pos.z)
			add_cand("map_uni_" .. i, nil, o, 2)
		end
	end
	for _, n in ipairs(fight.world()) do
		if n ~= hero and Entity.IsAlive(n) and not Entity.IsDormant(n) and not NPC.IsHero(n) and not plates.is_old_npc(n) then
			local ln = (NPC.GetUnitName(n) or ""):lower()
			local skip_n = ln == "npc_dota_dark_carnival_unicycle_race"
				or ln:find("thinker", 1, true) or ln:find("target", 1, true)
				or ln:find("banana", 1, true) or ln:find("coin", 1, true)
				or ln:find("pickup", 1, true) or ln:find("drop", 1, true)
				or ln:find("button", 1, true) or ln:find("plate", 1, true)
				or ln:find("dummy", 1, true)
			local is_veh = not skip_n and (ln == "npc_dota_ringmaster_unicycle"
				or ln:find("unicycle", 1, true) ~= nil
				or ln:find("motorcycle", 1, true) ~= nil
				or ln:find("motorbike", 1, true) ~= nil
				or (ln:find("bike", 1, true) ~= nil and not ln:find("spike", 1, true))
				or ln:find("vehicle", 1, true) ~= nil)
			if is_veh and not sready.npc_is_occupied(hero, n, allies, 175) then
				add_cand(Entity.GetIndex(n), n, Entity.GetAbsOrigin(n), 3)
			end
		end
	end
	if #list == 0 then
		side.uni_tgt = nil
		return false
	end
	table.sort(list, sready.mount_order)
	local best = sready.sticky_mount(list, side.uni_tgt, 80)
	if not best then
		best = list[1]
		side.uni_tgt = best and {npc = best.npc, pos = best.pos, id = best.id} or nil
		side.uni_mount_id, side.uni_mount_since = nil, nil
	end
	if not best or (only_reachable and not best.reach) then
		if only_reachable then sready.mount_nav_clear(t) end
		return false
	end
	local d_wp = (best.wp - pos):Length2D()
	if d_wp > 140 and stalled(pos, best.wp, 3.0) then
		side.uni_bad[best.id] = t + 8.0
		side.uni_tgt, side.uni_mount_id, side.uni_mount_since = nil, nil, nil
		return true
	end
	set_task("sideshow", "unicycle: getting on")
	if best.npc then
		if best.d > 190 then
			side.uni_mount_id, side.uni_mount_since = best.id, nil
			walk_to(best.wp, false)
		else
			if side.uni_mount_id ~= best.id or not side.uni_mount_since then
				side.uni_mount_id, side.uni_mount_since = best.id, t
			elseif t - side.uni_mount_since > 4.5 then
				side.uni_bad[best.id] = t + 9.0
				side.uni_tgt, side.uni_mount_id, side.uni_mount_since = nil, nil, nil
				log("unicycle: skipping unresponsive ride", best.id)
				return true
			end
			if t >= (side.uni_mount_flip or 0) then
				side.uni_mount_flip = t + 0.70
				run.last_move = nil
				order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, best.npc, nil, nil, true)
			else
				move_to(best.wp, false)
			end
		end
		return true
	end
	if d_wp > 105 then
		side.uni_mount_id, side.uni_mount_since = best.id, nil
		walk_to(best.wp, false)
	else
		if side.uni_mount_id ~= best.id or not side.uni_mount_since then
			side.uni_mount_id, side.uni_mount_since = best.id, t
		elseif t - side.uni_mount_since > 3.8 then
			side.uni_bad[best.id] = t + 9.0
			side.uni_tgt, side.uni_mount_id, side.uni_mount_since = nil, nil, nil
			log("unicycle: skipping unresponsive trigger", best.id)
			return true
		end
		if d_wp > 35 then
			move_to(best.wp, false)
		elseif (best.pos - pos):Length2D() > 30 then
			move_to(best.pos, false)
		end
	end
	return true
end

function sready.mount_allies(hero, opts)
	local team = Entity.GetTeamNum(hero)
	local seen, out = {}, {}
	local function add_hero(u)
		if not u or u == hero or not Entity.IsAlive(u) or Entity.GetTeamNum(u) ~= team then return end
		if not NPC.IsHero(u) or NPC.IsIllusion(u) then return end
		local idx = Entity.GetIndex(u)
		if seen[idx] then return end
		seen[idx] = true
		local p = Entity.GetAbsOrigin(u)
		if not p then return end
		local mounted = sready.has_ready_mod(u, opts)
		if not mounted and opts and opts.unicycle then
			if side.has_unicycle_race_mod(u, true) then
				mounted = true
			end
		end
		out[#out + 1] = {unit = u, pos = p, idx = idx, mounted = mounted}
	end
	for _, u in ipairs(fight.heroes()) do add_hero(u) end
	for _, u in ipairs(fight.world()) do add_hero(u) end
	return out
end

function sready.spot_status(hero, pos, pt, allies, free_r, mounted_r, contest_r)
	local my_d = (pt - pos):Length2D()
	local my_idx = Entity.GetIndex(hero)
	local contested = false
	for _, a in ipairs(allies) do
		local ad = (a.pos - pt):Length2D()
		if a.mounted and ad < (mounted_r or free_r) then
			return true, true
		end
		if ad < free_r then
			return true, true
		end
		if contest_r and not a.mounted and ad < contest_r then
			if ad + 55 < my_d or (math.abs(ad - my_d) <= 55 and a.idx < my_idx) then
				contested = true
			end
		end
	end
	return false, contested
end

function sready.npc_is_occupied(hero, n, allies, rad)
	if not n then return false end
	if NPC.IsRunning(n) then return true end
	for _, m in ipairs(NPC.GetModifiers(n) or {}) do
		local mn = (Modifier.GetName(m) or ""):lower()
		if mn:find("rider", 1, true) or mn:find("mounted", 1, true)
			or mn:find("occupied", 1, true) or mn:find("in_use", 1, true)
			or mn:find("driver", 1, true) then
			return true
		end
	end
	local o = Entity.GetAbsOrigin(n)
	if o then
		for _, a in ipairs(allies) do
			if (a.pos - o):Length2D() < (rad or 180) then return true end
		end
	end
	return false
end

function sready.globe_mount(hero, only_reachable)
	local pos = Entity.GetAbsOrigin(hero)
	local t = now()
	local g = side.globe
	g.bad_mounts = g.bad_mounts or {}
	side.prune_fx(t)
	local allies = sready.mount_allies(hero, {globe = true})
	local occupied_balls = {}
	local live_balls = {}
	for _, ball in ipairs(plates.get_globe_balls()) do
		if Entities.Contains(ball) and not Entity.IsDormant(ball) then
			local bo = Entity.GetAbsOrigin(ball)
			if bo and (bo - pos):Length2D() < 5200 and not plates.is_old_point(bo, 240) then
				local occ = false
				for _, a in ipairs(allies) do
					local ad = (a.pos - bo):Length2D()
					local az = (a.pos.z or 0) - (bo.z or 0)
					if ad < 145 or (a.mounted and ad < 190) or (az >= 65 and ad < 165) then
						occ = true
						break
					end
				end
				if not occ and Entity.GetField then
					for _, rf in ipairs({"m_hRider", "m_hHero", "m_hOwnerEntity"}) do
						local ok_r, rv = pcall(Entity.GetField, ball, rf, false)
						if ok_r and rv and rv ~= hero and Entity.IsEntity(rv) and Entity.IsHero(rv) then
							occ = true
							break
						end
					end
				end
				if occ then
					occupied_balls[#occupied_balls + 1] = bo
				else
					live_balls[#live_balls + 1] = {ent = ball, pos = bo, id = Entity.GetIndex(ball)}
				end
			end
		end
	end
	local free_ball_npcs = {}
	for _, n in ipairs(fight.world()) do
		if n ~= hero and Entity.IsAlive(n) and not Entity.IsDormant(n) and not NPC.IsHero(n) and not plates.is_old_npc(n) then
			local ln = (NPC.GetUnitName(n) or ""):lower()
			local tag = plates.entity_tag(n)
			local s = tag ~= "" and (ln .. " " .. tag) or ln
			local skip_n = ln == "npc_dota_dark_carnival_rolling_globe"
				or s:find("thinker", 1, true) or s:find("target", 1, true) or s:find("cannon", 1, true)
				or s:find("fireball", 1, true) or s:find("snowball", 1, true) or s:find("bone_ball", 1, true)
				or s:find("bomb", 1, true) or s:find("drop", 1, true) or s:find("pickup", 1, true)
				or s:find("button", 1, true) or s:find("plate", 1, true) or s:find("dummy", 1, true)
				or s:find("shopkeeper", 1, true) or s:find("shrine", 1, true) or s:find("souvenir", 1, true)
			local ok_m = not skip_n and (s:find("rolling_globe", 1, true) ~= nil or s:find("carnival_ball", 1, true) ~= nil
				or s:find("player_ball", 1, true) ~= nil or s:find("globe", 1, true) ~= nil
				or s:find("sphere", 1, true) ~= nil or s:find("ball", 1, true) ~= nil)
			if ok_m then
				local bo = Entity.GetAbsOrigin(n)
				if bo then
					if sready.npc_is_occupied(hero, n, allies, 140) then
						occupied_balls[#occupied_balls + 1] = bo
					else
						free_ball_npcs[#free_ball_npcs + 1] = {npc = n, pos = bo, id = Entity.GetIndex(n)}
					end
				end
			end
		end
	end
	local function is_bad_id(id)
		return id ~= nil and g.bad_mounts[id] ~= nil and t < g.bad_mounts[id]
	end
	local function eval_taken(pt, relaxed_taken)
		for _, bo in ipairs(occupied_balls) do
			if (bo - pt):Length2D() < 165 then return true, true end
		end
		if relaxed_taken then
			for _, a in ipairs(allies) do
				local ad = (a.pos - pt):Length2D()
				if ad < 120 or (a.mounted and ad < 185) then return true, true end
			end
			local _, ct = sready.spot_status(hero, pos, pt, allies, 120, 185, 250)
			return false, ct
		end
		local tk, ct = sready.spot_status(hero, pos, pt, allies, 130, 185, 250)
		if tk then return true, true end
		return false, ct
	end
	local function build_list(ignore_bad, relaxed_taken)
		local out_l = {}
		local function add_cand(id, npc, o, prio, check_dz)
			if (not ignore_bad and is_bad_id(id)) or not o then return end
			local d = (o - pos):Length2D()
			if d >= 5200 or plates.is_old_point(o, 240) then return end
			if check_dz and math.abs((o.z or pos.z) - pos.z) > 360 then return end
			for _, c in ipairs(out_l) do
				if (c.pos - o):Length2D() < 110 then
					if npc and not c.npc then c.npc = npc end
					return
				end
			end
			local wp = GridNav.IsTraversable(o) and o or spot.snap_walkable(o, 256)
			if not wp then return end
			local tk, ct = eval_taken(o, relaxed_taken)
			if tk then return end
			local reach = plates.near_path_ok(pos, wp, 160)
				or (GridNav.IsTraversableFromTo ~= nil and GridNav.IsTraversableFromTo(pos, wp, false) == true)
			if not npc then
				for _, fn in ipairs(free_ball_npcs) do
					if (fn.pos - o):Length2D() < 130 then npc = fn.npc; break end
				end
			end
			out_l[#out_l + 1] = {id = id, npc = npc, pos = o, wp = wp, d = d, reach = reach, taken = tk, contested = ct, prio = prio}
		end
		for _, lb in ipairs(live_balls) do
			add_cand(lb.id, nil, lb.pos, 0.5, true)
		end
		local all_props = plates.get_scene_lists()
		for _, e in ipairs(all_props) do
			if Entities.Contains(e) then
				local eid = Entity.GetIndex(e)
				local tag = (ignore_bad or not is_bad_id(eid)) and plates.entity_tag(e) or ""
				if tag ~= "" and (tag:find("carnival_ball", 1, true) or tag:find("rolling_globe", 1, true)
					or tag:find("player_ball", 1, true) or tag:find("globe", 1, true))
					and not tag:find("target", 1, true) and not tag:find("cannon", 1, true)
					and not tag:find("debris", 1, true) and not tag:find("projectile", 1, true)
					and not tag:find("dummy", 1, true) and not tag:find("button", 1, true) and not tag:find("plate", 1, true) then
					add_cand(eid, nil, Entity.GetAbsOrigin(e), 1.0, true)
				end
			end
		end
		local room_o = sready.find_room_origin(hero, "globe")
		if room_o then
			for i, off in ipairs(sready.MAP_OFFSETS.globe.pts) do
				local o = sready.offset_pt(room_o, off, pos.z)
				add_cand("map_globe_" .. i, nil, o, 1.8, false)
			end
		end
		if g.fx_spots then
			for fidx, fx in pairs(g.fx_spots) do
				local fo = side_ent_pos(fx)
				if fo then
					add_cand("fx_globe_" .. tostring(fidx), nil, fo, 2.2, true)
				end
			end
		end
		for _, fn in ipairs(free_ball_npcs) do
			add_cand(fn.id, fn.npc, fn.pos, 2.5, true)
		end
		return out_l
	end
	local list = build_list(false, false)
	if #list == 0 then
		list = build_list(false, true)
	end
	if #list == 0 and next(g.bad_mounts) ~= nil then
		g.bad_mounts = {}
		list = build_list(true, true)
	end
	if #list == 0 then
		g.tgt = nil
		if t - (g.last_nav_clear or 0) >= 1.2 then
			g.last_nav_clear = t
			plates.clear_nav_cache()
		end
		return false
	end
	table.sort(list, sready.mount_order)
	local best = sready.sticky_mount(list, g.tgt, 90)
	if not best then
		best = list[1]
		g.tgt = best and {npc = best.npc, pos = best.pos, id = best.id} or nil
		g.mount_id, g.mount_since, g.mount_try = nil, nil, 0
	end
	if not best or (only_reachable and not best.reach) then
		if only_reachable then sready.mount_nav_clear(t) end
		return false
	end
	g.explore_pt = nil
	local d_wp = (best.wp - pos):Length2D()
	if d_wp > 140 and stalled(pos, best.wp, 3.2) then
		g.bad_mounts[best.id] = t + 8.0
		g.tgt, g.mount_id, g.mount_since, g.mount_try = nil, nil, nil, 0
		return true
	end
	set_task("sideshow", "globe: mount")
	if best.npc and Entity.IsEntity(best.npc) and Entities.Contains(best.npc) and Entity.IsAlive(best.npc) then
		if best.d > 210 then
			g.mount_id, g.mount_since, g.mount_try = best.id, nil, 0
			walk_to(best.wp, false)
		else
			if g.mount_id ~= best.id or not g.mount_since then
				g.mount_id, g.mount_since, g.mount_try = best.id, t, 0
			elseif t - g.mount_since > 4.5 then
				g.bad_mounts[best.id] = t + 9.0
				g.tgt, g.mount_id, g.mount_since, g.mount_try = nil, nil, nil, 0
				log("globe: skipping unresponsive mount", best.id)
				return true
			end
			if t >= (g.mount_flip or 0) then
				g.mount_flip = t + 0.65
				g.mount_try = (g.mount_try or 0) + 1
				local mode = (g.mount_try - 1) % 3
				run.last_move = nil
				if mode == 0 then
					order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_TARGET, best.npc, nil, nil, true)
				elseif mode == 1 then
					order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, best.npc, nil, nil, true)
				else
					order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, best.pos, nil, true)
				end
			end
		end
		return true
	end
	if d_wp > 120 then
		g.mount_id, g.mount_since, g.mount_try = best.id, nil, 0
		walk_to(best.wp, false)
	else
		if g.mount_id ~= best.id or not g.mount_since then
			g.mount_id, g.mount_since, g.mount_try = best.id, t, 0
		elseif t - g.mount_since > 4.2 then
			g.bad_mounts[best.id] = t + 9.0
			g.tgt, g.mount_id, g.mount_since, g.mount_try = nil, nil, nil, 0
			log("globe: skipping unresponsive trigger", best.id)
			return true
		end
		if t >= (g.mount_step_t or 0) then
			local d_pos = (best.pos - pos):Length2D()
			local step_tgt = (d_wp > 28) and best.wp or best.pos
			if d_pos <= 28 and (t - g.mount_since) > 1.1 then
				g.mount_try = (g.mount_try or 0) + 1
				local ang = (g.mount_try * 1.5707963)
				local wig = Vector(best.pos.x + math.cos(ang) * 26, best.pos.y + math.sin(ang) * 26, best.pos.z)
				step_tgt = GridNav.IsTraversable(wig) and wig or best.pos
			end
			if (step_tgt - pos):Length2D() > 16 then
				g.mount_step_t = t + 0.45
				run.last_move = nil
				order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, step_tgt, nil, true)
			end
		end
	end
	return true
end

function sready.rope_hold(hero, pos)
	local my = Entity.GetIndex(hero)
	for _, pe in ipairs((plates.ally_info(hero))) do
		if NPC.HasModifier(pe.unit, ROPE_READY) and Entity.GetIndex(pe.unit) < my
			and (pe.pos - pos):Length2D() < 90 and math.abs(pe.pos.z - pos.z) <= 65 then return false end
	end
	return true
end

function sready.rope_bypass(hero, pos, allies, t)
	if sready.has_ready_mod(hero, {rope = true}) then
		rope.block, rope.detour = nil, nil
		return false
	end
	if rope.detour then
		if t < rope.detour.expires and (pos - rope.detour.pt):Length2D() > 36 then return true end
		rope.detour, run.path, run.last_move = nil, nil, nil
	end
	local last = run.last_move
	if t < (rope.detour_after or 0) or not last or last.attack or not last.pos
		or t - ((last.until_t or 0) - 1.5) > 1.6 or (last.pos - pos):Length2D() < 48 then
		rope.block = nil
		return false
	end
	local len = (last.pos - pos):Length2D()
	local dx, dy = (last.pos.x - pos.x) / len, (last.pos.y - pos.y) / len
	local blocker
	for _, a in ipairs(allies) do
		local x, y = a.pos.x - pos.x, a.pos.y - pos.y
		local along = x * dx + y * dy
		if math.abs(a.pos.z - pos.z) <= 65 and along >= -12 and along <= math.min(125, len + 24)
			and math.abs(x * dy - y * dx) < 70 then
			blocker = a
			break
		end
	end
	if not blocker then
		rope.block = nil
		return false
	end
	local b = rope.block
	if not b or b.idx ~= blocker.idx or (pos - b.pos):Length2D() > 28 or (b.goal - last.pos):Length2D() > 100 then
		rope.block = {pos = pos, idx = blocker.idx, since = t, goal = last.pos}
		return false
	end
	if t - b.since < 0.45 then return false end
	rope.block = nil
	local sign = Entity.GetIndex(hero) < blocker.idx and 1 or -1
	for _, offset in ipairs({112 * sign, -112 * sign, 80 * sign, -80 * sign}) do
		local pt = Vector(pos.x - dy * offset - dx * 24, pos.y + dx * offset - dy * 24, pos.z)
		if GridNav.IsTraversable(pt) and plates.clear_line_wide(pos, pt, 16)
			and not sready.spot_status(hero, pos, pt, allies, 78, 100) then
			run.path, run.last_move, run.progress = nil, nil, nil
			set_task("sideshow", "balance act: sidestep")
			move_to(pt, false)
			if not run.last_move then return false end
			rope.detour, rope.detour_after = {pt = pt, expires = t + 0.55}, t + 1.1
			log("rope: sidestep around ally", blocker.idx)
			return true
		end
	end
	return false
end

function sready.rope_mount(hero)
	local pos = Entity.GetAbsOrigin(hero)
	local t = now()
	rope.bad_ents = rope.bad_ents or {}
	local allies = sready.mount_allies(hero, {rope = true})
	if (ui.ported_extra == nil or ui.ported_extra:Get()) and sready.rope_bypass(hero, pos, allies, t) then return true end
	local dir = sready.rope_dir(hero, pos)
	local walking_allies, ready_allies = {}, {}
	for _, a in ipairs(allies) do
		if NPC.HasModifier(a.unit, ROPE_WALKING) then
			walking_allies[#walking_allies + 1] = a
		elseif NPC.HasModifier(a.unit, ROPE_READY) then
			ready_allies[#ready_allies + 1] = a
		end
	end
	local function lane_occupied(o)
		for _, wa in ipairs(walking_allies) do
			if math.abs(wa.pos.y - o.y) < 88 and (wa.pos.x - o.x) * dir >= -160 then
				return true
			end
		end
		return false
	end
	local function is_bad_id(id)
		return id ~= nil and rope.bad_ents[id] ~= nil and t < rope.bad_ents[id]
	end
	local all_props = plates.get_scene_lists()
	local btn_props, rope_props = {}, {}
	for _, e in ipairs(all_props) do
		if Entities.Contains(e) then
			local m = plates.prop_model(e)
			if m then
				local o = Entity.GetAbsOrigin(e)
				if o and (o - pos):Length2D() < 2600 then
					if plates.is_button_model(m) then
						btn_props[#btn_props + 1] = o
					elseif m:find("tight_rope", 1, true) then
						rope_props[#rope_props + 1] = o
					end
				end
			end
		end
	end

	local function build_list(ignore_bad)
		local list = {}
		local function add_cand(id, npc, o, prio, check_dz)
			if (not ignore_bad and is_bad_id(id)) or not o then return end
			local d = (o - pos):Length2D()
			if d >= 3200 or plates.is_old_point(o, 560) then return end
			if run.stage_start_pos and (o - run.stage_start_pos):Length2D() < 560 then
				return
			end
			if check_dz and math.abs((o.z or pos.z) - pos.z) > 220 then return end
			for _, c in ipairs(list) do
				if (c.pos - o):Length2D() < 95 then return end
			end
			if lane_occupied(o) then return end
			local tk, ct = sready.spot_status(hero, pos, o, allies, 90, 110, 155)
			if tk then return end
			local wp = GridNav.IsTraversable(o) and o or spot.snap_walkable(o, 180)
			if not wp then return end
			local reach = plates.near_path_ok(pos, wp, 160)
			if not reach then return end
			list[#list + 1] = {id = id, npc = npc, pos = o, wp = wp, d = d, reach = reach, taken = tk, contested = ct, prio = prio}
		end

		local room_o = sready.find_room_origin(hero, "rope")
		if room_o then
			for i, off in ipairs(sready.MAP_OFFSETS.rope.pts) do
				local pt = sready.rope_pt(room_o, off, pos.z)
				if #ready_allies > 0 and math.abs(ready_allies[1].pos.x - pt.x) < 350 then
					pt = Vector(ready_allies[1].pos.x, pt.y, pt.z)
				end
				local best_pd, snap = 160, nil
				for _, bo in ipairs(btn_props) do
					if math.abs((bo.z or pos.z) - pos.z) <= 180 then
						local pd = (bo - pt):Length2D()
						if pd < best_pd then best_pd, snap = pd, bo end
					end
				end
				add_cand("map_rope_" .. i, nil, snap or pt, 1.0, false)
			end
		end

		side.prune_fx(t)
		for idx_p, pd in pairs(side.pads) do
			if pd.pos and plates.point_visible(pd.pos) ~= false
				and (not rope.pre_curtain_pos or (pd.pos - rope.pre_curtain_pos):Length2D() > 420) then
				add_cand("pad_fx_" .. tostring(idx_p), nil, pd.pos, 1.3, true)
			end
		end
		for bi, bo in ipairs(btn_props) do
			if plates.point_visible(bo) ~= false
				and (not rope.pre_curtain_pos or (bo - rope.pre_curtain_pos):Length2D() > 420) then
				add_cand("btn_prop_" .. bi, nil, bo, 1.5, true)
			end
		end

		for _, n in ipairs(fight.world()) do
			if n ~= hero and Entity.IsAlive(n) and not Entity.IsDormant(n) and not NPC.IsHero(n) and not plates.is_old_npc(n) then
				local ln = (NPC.GetUnitName(n) or ""):lower()
				if ln ~= "npc_dota_dark_carnival_tight_rope"
					and not ln:find("dagger", 1, true) and not ln:find("thinker", 1, true)
					and not ln:find("target", 1, true) and not ln:find("dummy", 1, true)
					and (ln:find("tight_rope", 1, true) or ln:find("rope", 1, true))
					and not sready.npc_is_occupied(hero, n, allies, 110) then
					add_cand(Entity.GetIndex(n), n, Entity.GetAbsOrigin(n), 1.8, true)
				end
			end
		end

		local ref_allies = (#ready_allies > 0) and ready_allies or walking_allies
		if #ref_allies > 0 then
			local launch_x = nil
			if #ready_allies > 0 then
				launch_x = ready_allies[1].pos.x
			elseif rope.ready_pos then
				launch_x = rope.ready_pos.x
			else
				local ay0 = ref_allies[1].pos.y
				for dx = 0, 1200, 48 do
					local probe = Vector(pos.x + dir * dx, ay0, pos.z)
					if GridNav.IsTraversable(probe) then
						launch_x = probe.x
					elseif launch_x then
						break
					end
				end
			end
			if launch_x then
				for ai, ra in ipairs(ref_allies) do
					for _, k in ipairs({-3, -2, -1, 1, 2, 3}) do
						local cy = ra.pos.y + k * 195
						local cand = Vector(launch_x, cy, pos.z)
						if GridNav.IsTraversable(cand) and not GridNav.IsTraversable(Vector(cand.x + dir * 180, cy, pos.z)) then
							add_cand("lane_" .. ai .. "_" .. k, nil, cand, 2.1, false)
						end
					end
				end
			end
		end

		for ri, ro in ipairs(rope_props) do
			if (ro - pos):Length2D() < 2200 then
				add_cand("rope_prop_" .. ri, nil, ro, 2.5, true)
			end
		end

		for _, e in ipairs(fight.entities()) do
			if e ~= hero then
				local okc, cn = pcall(Entity.GetClassName, e)
				local rope_hit = false
				if okc and cn then
					local rcm = rope.cls_rope
					if not rcm then rcm = {}; rope.cls_rope = rcm end
					rope_hit = rcm[cn]
					if rope_hit == nil then rope_hit = cn:lower():find("tight_rope", 1, true) ~= nil; rcm[cn] = rope_hit end
				end
				if rope_hit then
					local ok_ow, ow = pcall(Entity.GetOwner, e)
					if ok_ow and ow and Entity.IsEntity(ow) and Entity.IsHero(ow) then rope_hit = false end
				end
				if rope_hit then
					local ok_o, o = pcall(Entity.GetAbsOrigin, e)
					if ok_o and o and (math.abs(o.x) > 1 or math.abs(o.y) > 1) and (o - pos):Length2D() < 2400 then
						add_cand("rope_ab_" .. tostring(Entity.GetIndex(e)), nil, o, 1.45, true)
					end
				end
			end
		end
		return list
	end

	local list = build_list(false)
	if #list == 0 and next(rope.bad_ents) ~= nil then
		rope.bad_ents = {}
		list = build_list(true)
	end
	if #list == 0 then
		rope.tgt = nil
		local enc_key = tostring(run.encounter or "?")
		if rope.mount_diag_enc ~= enc_key then
			rope.mount_diag_enc = enc_key
			log("rope: 0 mount candidates (props/pads/NPC/ab-entities all absent or taken — holding for lane)")
		end
		if t - (rope.last_nav_clear or 0) >= 1.2 then
			rope.last_nav_clear = t
			plates.clear_nav_cache()
		end
		return false
	end
	table.sort(list, function(a, b)
		if a.contested ~= b.contested then return not a.contested end
		if math.abs(a.prio - b.prio) > 0.05 then return a.prio < b.prio end
		return a.d < b.d
	end)
	local best = sready.sticky_mount(list, rope.tgt, 80)
	if not best then
		best = list[1]
		rope.tgt = best and {npc = best.npc, pos = best.pos, id = best.id} or nil
		rope.mount_id, rope.mount_since = nil, nil
	end
	if not best then return false end
	set_task("sideshow", "balance act: onto rope")
	local d_wp = (best.wp - pos):Length2D()
	if d_wp > 140 and stalled(pos, best.wp, 2.5) then
		rope.bad_ents[best.id] = t + 8.0
		rope.tgt, rope.mount_id, rope.mount_since = nil, nil, nil
		return true
	end
	if best.npc then
		if d_wp > 140 then
			rope.mount_id, rope.mount_since = best.id, nil
			walk_to(best.wp, false)
		else
			if rope.mount_id ~= best.id or not rope.mount_since then
				rope.mount_id, rope.mount_since = best.id, t
			elseif t - rope.mount_since > 3.5 then
				rope.bad_ents[best.id] = t + 8.0
				rope.tgt, rope.mount_id, rope.mount_since = nil, nil, nil
				return true
			end
			if t >= (rope.mount_flip or 0) then
				rope.mount_flip = t + 0.65
				run.last_move = nil
				order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_TARGET, best.npc, nil, nil, true)
			else
				move_to(best.wp, false)
			end
		end
		return true
	end
	if d_wp > 105 then
		rope.mount_id, rope.mount_since = best.id, nil
		walk_to(best.wp, false)
	else
		local is_map_pad = type(best.id) == "string" and best.id:sub(1, 9) == "map_rope_"
		if rope.mount_id ~= best.id or not rope.mount_since then
			rope.mount_id, rope.mount_since = best.id, t
		elseif t - rope.mount_since > (is_map_pad and not rope.curtain_open and 9.0 or 3.6) then
			rope.bad_ents[best.id] = t + 8.0
			rope.tgt, rope.mount_id, rope.mount_since = nil, nil, nil
			return true
		end
		if d_wp > 35 then
			move_to(best.wp, false)
		elseif (best.pos - pos):Length2D() > 30 then
			move_to(best.pos, false)
		end
	end
	return true
end

function sready.holdout_plate_step(hero)
	local enc = run.encounter or ""
	if sready.enc ~= enc then sready.reset(enc) end
	local pos = Entity.GetAbsOrigin(hero)
	local t = now()
	local all_props = plates.get_scene_lists()
	local hlogic = run.ent_cache and run.ent_cache.holdout_logic
	if hlogic and not Entities.Contains(hlogic) then hlogic = nil end
	local is_holdout = (hlogic ~= nil) or (enc:lower():find("holdout", 1, true) ~= nil)
	local peers, ready_peers, team_c = plates.ally_info(hero)
	local start_old = plates.start_is_old()

	local strict_btns, any_btns = {}, {}
	for _, e in ipairs(all_props) do
		if Entities.Contains(e) then
			local m = plates.prop_model(e)
			if m and plates.is_button_model(m) then
				local o = Entity.GetAbsOrigin(e)
				if o and (o - pos):Length2D() <= 4600 and math.abs((o.z or pos.z) - pos.z) <= 560
					and not plates.is_old_point(o, 520)
					and not (start_old and run.stage_start_pos and (o - run.stage_start_pos):Length2D() < 560) then
					any_btns[#any_btns + 1] = o
					if m:find("pressure_trigger", 1, true) or m:find("ancient_trigger", 1, true) then
						strict_btns[#strict_btns + 1] = o
					end
				end
			end
		end
	end

	local function check_2x2(g)
		local cx = (g[1].x + g[2].x + g[3].x + g[4].x) * 0.25
		local cy = (g[1].y + g[2].y + g[3].y + g[4].y) * 0.25
		local rmin, rmax = math.huge, 0
		local zmin, zmax = math.huge, -math.huge
		for i = 1, 4 do
			local p = g[i]
			local rd = math.sqrt((p.x - cx) ^ 2 + (p.y - cy) ^ 2)
			if rd < rmin then rmin = rd end
			if rd > rmax then rmax = rd end
			if p.z < zmin then zmin = p.z end
			if p.z > zmax then zmax = p.z end
		end
		if (zmax - zmin) > 45 then return false end
		if rmin < 120 or rmax > 260 or rmax > rmin * 1.35 then return false end
		local min_edge = math.huge
		for a = 1, 4 do
			for b = a + 1, 4 do
				local ed = (g[a] - g[b]):Length2D()
				if ed < min_edge then min_edge = ed end
			end
		end
		if min_edge < 170 then return false end
		return true, Vector(cx, cy, (zmin + zmax) * 0.5)
	end

	local function find_square(pts)
		local n = #pts
		if n < 4 then return nil end
		local visited = {}
		local best_sq, best_sc = nil, math.huge
		local ref = (hlogic and Entity.GetAbsOrigin(hlogic)) or (ready_peers[1] and ready_peers[1].pos) or pos
		for i = 1, n do
			if not visited[i] then
				local comp = {i}
				visited[i] = true
				local head = 1
				while head <= #comp do
					local cp = pts[comp[head]]
					head = head + 1
					for j = 1, n do
						if not visited[j] then
							local jp = pts[j]
							if math.abs(jp.z - cp.z) <= 45 then
								local d = (jp - cp):Length2D()
								if d >= 165 and d <= 385 then
									visited[j] = true
									comp[#comp + 1] = j
								end
							end
						end
					end
				end
				if #comp == 4 then
					local g = {pts[comp[1]], pts[comp[2]], pts[comp[3]], pts[comp[4]]}
					local ok_sq, ctr = check_2x2(g)
					if ok_sq then
						local sc = (ctr - ref):Length2D()
						if sc < best_sc then best_sq, best_sc = g, sc end
					end
				elseif #comp > 4 and #comp <= 8 then
					for a = 1, #comp - 3 do
						for b = a + 1, #comp - 2 do
							for c = b + 1, #comp - 1 do
								for d_i = c + 1, #comp do
									local g = {pts[comp[a]], pts[comp[b]], pts[comp[c]], pts[comp[d_i]]}
									local ok_sq, ctr = check_2x2(g)
									if ok_sq then
										local sc = (ctr - ref):Length2D()
										if sc < best_sc then best_sq, best_sc = g, sc end
									end
								end
							end
						end
					end
				end
			end
		end
		return best_sq
	end

	local square = find_square(strict_btns)
	if not square and #any_btns >= 4 then
		square = find_square(any_btns)
	end
	if not square then
		local ref2 = hlogic and Entity.GetAbsOrigin(hlogic) or pos
		local raw = {}
		for _, e in ipairs(all_props) do
			if Entities.Contains(e) then
				local o = Entity.GetAbsOrigin(e)
				if o and (o - ref2):Length2D() <= 850 and math.abs((o.z or ref2.z) - ref2.z) <= 60 then
					local wp = GridNav.IsTraversable(o) and o or (spot.snap_walkable and spot.snap_walkable(o, 40))
					if wp then raw[#raw + 1] = o end
				end
			end
		end
		if #raw > 14 then
			table.sort(raw, function(a, b) return (a - ref2):Length2D() < (b - ref2):Length2D() end)
			local trimmed = {}
			for i = 1, 14 do trimmed[i] = raw[i] end
			raw = trimmed
		end
		if #raw >= 4 then
			local sq = find_square(raw)
			if sq then
				square = sq
				log("holdout: 2x2 button square found via model-agnostic fallback")
			end
		end
	end

	if not square then
		if not is_holdout then return false end
		sready.holdout_entered_at = sready.holdout_entered_at or t
		local goals = {}
		if hlogic then
			local ho = Entity.GetAbsOrigin(hlogic)
			if ho then
				if (ho - pos):Length2D() > 380 and (t - sready.holdout_entered_at) < 8.5 then
					goals[#goals + 1] = ho
					goals[#goals + 1] = Vector(ho.x, ho.y + 704, pos.z)
				else
					goals[#goals + 1] = Vector(ho.x, ho.y + 704, pos.z)
					goals[#goals + 1] = ho
				end
			end
		end
		local hs = hint_spot(hero)
		if hs then goals[#goals + 1] = hs end
		if ready_peers[1] and ready_peers[1].pos then goals[#goals + 1] = ready_peers[1].pos end
		if team_c then goals[#goals + 1] = team_c end
		local ac = spot.arena_center(hero, pos)
		if ac then goals[#goals + 1] = ac end
		for _, g in ipairs(goals) do
			local wp = GridNav.IsTraversable(g) and g or spot.snap_walkable(g, 240)
			if wp and (wp - pos):Length2D() > 160 and plates.near_path_ok(pos, wp, 160) then
				set_task("plate_go", "holdout")
				walk_to(wp, false)
				return true
			end
		end
		return false
	end

	local keep_bad = {}
	for _, b in ipairs(sready.holdout_bad or {}) do
		if t < b.until_t then keep_bad[#keep_bad + 1] = b end
	end
	sready.holdout_bad = keep_bad
	local function is_bad_pt(pt)
		for _, b in ipairs(sready.holdout_bad) do
			if (b.pos - pt):Length2D() < 75 then return true end
		end
		return false
	end
	local function ban_pt(pt, ttl)
		sready.holdout_bad[#sready.holdout_bad + 1] = {pos = Vector(pt.x, pt.y, pt.z), until_t = t + (ttl or 7.0)}
	end
	local function ally_on_pt(pt, rad)
		for _, pe in ipairs(peers) do
			if math.abs((pe.pos.z or pt.z) - pt.z) <= 55 then
				local pd = (pe.pos - pt):Length2D()
				if pd < rad and (NPC.HasModifier(pe.unit, PLATE) or not NPC.IsRunning(pe.unit) or pd < 62) then
					return pe
				end
			end
		end
		return nil
	end

	local my_pt, my_d = nil, math.huge
	for _, pt in ipairs(square) do
		local d = (pt - pos):Length2D()
		if d < my_d then my_pt, my_d = pt, d end
	end
	if NPC.HasModifier(hero, PLATE) and my_pt and my_d < 95 then
		local sharer = ally_on_pt(pos, 95)
		if sharer then
			sready.holdout_overlap_since = sready.holdout_overlap_since or t
			local ov = t - sready.holdout_overlap_since
			local my_id = Entity.GetIndex(hero)
			local s_id = Entity.GetIndex(sharer.unit)
			if (my_id > s_id and ov >= 0.7) or ov >= 2.0 then
				ban_pt(my_pt, 7.0)
				sready.holdout_cur = nil
				sready.holdout_overlap_since = nil
				log("holdout: yielding shared 2x2 plate to ally")
			else
				set_task("plate", "holdout")
				return true
			end
		else
			sready.holdout_overlap_since = nil
			sready.holdout_cur = my_pt
			if NPC.IsRunning(hero) then order(ORDER.DOTA_UNIT_ORDER_STOP) end
			set_task("plate", "holdout")
			return true
		end
	else
		sready.holdout_overlap_since = nil
	end

	local cands = {}
	for _, pt in ipairs(square) do
		local wp = GridNav.IsTraversable(pt) and pt or spot.snap_walkable(pt, 95)
		if wp then
			local d = (wp - pos):Length2D()
			local reach = (d <= 120) or plates.near_path_ok(pos, wp, 105)
			cands[#cands + 1] = {
				pos = pt,
				wp = wp,
				d = d,
				reach = reach,
				occ = ally_on_pt(pt, 95) ~= nil,
				bad = is_bad_pt(pt),
			}
		end
	end
	if #cands == 0 then return false end
	table.sort(cands, function(a, b)
		if a.occ ~= b.occ then return not a.occ end
		if a.bad ~= b.bad then return not a.bad end
		if a.reach ~= b.reach then return a.reach end
		return a.d < b.d
	end)

	local best = nil
	if sready.holdout_cur then
		for _, c in ipairs(cands) do
			if not c.occ and not c.bad and c.reach and (c.pos - sready.holdout_cur):Length2D() < 65 then
				best = c
				break
			end
		end
	end
	best = best or cands[1]
	if not best or not best.reach then return false end
	sready.holdout_cur = best.pos

	local d_wp = (best.wp - pos):Length2D()
	if d_wp > 120 and stalled(pos, best.wp, 3.0) then
		ban_pt(best.pos, 7.0)
		sready.holdout_cur = nil
		return true
	end
	set_task("plate", "holdout")
	if d_wp > 105 then
		walk_to(best.wp, false)
	elseif d_wp > 32 then
		move_to(best.wp, false)
	end
	return true
end

function sready.log_once(hero, pos, ready_peers)
	if sready.logged then return end
	sready.logged = true
	local mods = {}
	for _, rp in ipairs(ready_peers) do
		for _, m in ipairs(NPC.GetModifiers(rp.unit) or {}) do
			local mn = Modifier.GetName(m) or ""
			if mn:find("dark_carnival", 1, true) then mods[#mods + 1] = mn end
		end
		if #mods >= 4 then break end
	end
	local units = {}
	for _, npc in ipairs(fight.world()) do
		if npc ~= hero and Entity.IsAlive(npc) and not NPC.IsHero(npc) then
			local d = (Entity.GetAbsOrigin(npc) - pos):Length2D()
			if d < 1800 then
				local n = NPC.GetUnitName(npc) or ""
				if n ~= "" and n ~= "npc_dota_thinker" and #units < 6 then
					units[#units + 1] = string.format("%s@%.0f", n:gsub("^npc_dota_dark_carnival_", "dc_"), d)
				end
			end
		end
	end
	Log.Write(string.format("[Self-Play] Поиск стартовой кнопки (%s): ready_peers=%d mods=[%s] near=[%s]",
		tostring(run.encounter), #ready_peers, table.concat(mods, ","), table.concat(units, ",")))
end

function sready.step(hero, label, anchor, opts)
	local enc = run.encounter or ""
	if sready.enc ~= enc then sready.reset(enc) end
	local pos = Entity.GetAbsOrigin(hero)
	local t = now()

	if sready.has_ready_mod(hero, opts) then
		local r_peers, r_ready = sready.update_peers(hero, t, opts)
		local sharer, individual = nil, false
		for _, pe in ipairs(r_peers) do
			if (pe.pos - pos):Length2D() < 116 and math.abs(pe.pos.z - pos.z) <= 65 then
				sharer = pe
				break
			end
		end
		if sharer then
			if opts and (opts.rope or opts.mystery or opts.brawl) then
				individual = true
			else
				for _, rp in ipairs(r_ready) do
					if (rp.pos - pos):Length2D() > 140 then individual = true break end
				end
			end
		end
		local passing_ally_pad = sharer and individual and sready.cur
			and (sready.cur.pos - pos):Length2D() > 110
			and not sready.occupied(r_peers, sready.cur.pos, (opts and opts.brawl) and 105 or 96)
		if passing_ally_pad then
			sready.overlap_since, sready.ready_since = nil, nil
		elseif sharer and individual then
			sready.overlap_since = sready.overlap_since or t
			sready.ready_since = sready.ready_since or t
			local my_id = Entity.GetIndex(hero)
			local s_id = Entity.GetIndex(sharer.unit)
			local ov = t - sready.overlap_since
			if (my_id > s_id and ov >= 0.7) or ov >= 2.0 then
				sready.tried[#sready.tried + 1] = Vector(pos.x, pos.y, pos.z)
				sready.cur, sready.arrived, sready.clicked = nil, nil, false
				sready.overlap_since, sready.ready_since = nil, nil
				log("sready: yielding shared start button to ally", label)
			else
				set_task("sideshow", label .. ": ready")
				return true
			end
		else
			sready.overlap_since = nil
			sready.ready_since = sready.ready_since or t
			if opts and opts.rope and rope.logic and not rope_pad_offset then
				rope_pad_offset = pos - rope.logic
				log("rope pad learned on ready", string.format("%.0f,%.0f", rope_pad_offset.x, rope_pad_offset.y))
			end
			if NPC.IsRunning(hero) then
				if sready.cur and (sready.cur.pos - pos):Length2D() <= 95 then
					if (sready.cur.pos - pos):Length2D() > 24 then
						move_to(sready.cur.pos, false)
					end
				elseif t >= (sready.hold_sent or 0) then
					sready.hold_sent = t + 0.45
					order(ORDER.DOTA_UNIT_ORDER_HOLD_POSITION)
					run.last_move, run.path = nil, nil
					sready.cur, sready.arrived = nil, nil
				end
			else
				sready.cur, sready.arrived = nil, nil
			end
			set_task("sideshow", label .. ": ready")
			return true
		end
	else
		sready.overlap_since, sready.ready_since = nil, nil
	end

	if not (opts and opts.rope) and not (opts and opts.cannon) and not (opts and opts.brawl) and not (opts and opts.globe) and not (opts and opts.mystery) then
		local _, rpeers, team_c = plates.ally_info(hero)
		local airlock = find_airlock(hero)
		if airlock and (not (opts and opts.strict) or wants("StandOnPressurePlate") or #rpeers > 0) then
			local ao = Entity.GetAbsOrigin(airlock)
			local is_old_spawn = (not run.in_airlock) and (
				(run.safe and (ao - run.safe):Length2D() < 1100)
				or (run.stage_start_pos and (ao - run.stage_start_pos):Length2D() < 1100)
			)
			local peer_elsewhere = (rpeers[1] and (rpeers[1].pos - ao):Length2D() > 550)
				or (team_c and (team_c - ao):Length2D() > 750)
			if (ao - pos):Length2D() < 1600 and not is_old_spawn and not peer_elsewhere then
				return stand_on_plate(hero)
			end
		end
	end

	if sready.cur then
		local cur = sready.cur
		local d = (cur.pos - pos):Length2D()
		local cur_peers = sready.update_peers(hero, t, opts)
		local taken = (cur.prio < 8.5) and sready.occupied(cur_peers, cur.pos, (opts and opts.brawl) and 105 or 96)
		if d < 52 then
			sready.arrived = sready.arrived or t
			if cur.click and not sready.clicked and cur.npc and Entity.IsEntity(cur.npc) and Entity.IsAlive(cur.npc) and t - sready.arrived > 0.45 then
				sready.clicked = true
				talk_to(cur.npc)
			end
		end
		local hit_wall = d > 95 and stalled(pos, cur.pos, 3.4)
		local hold_lim = (opts and opts.brawl and cur.prio <= 2.85) and 3.6
			or ((opts and opts.mystery and cur.prio <= 2.5) and 2.4 or 0.95)
		local expired = (taken and (d > 85 or (sready.arrived and t - sready.arrived > 0.55)))
			or (sready.arrived and t - sready.arrived > hold_lim)
			or hit_wall
		if expired then
			if hit_wall then
				sready.bad_wall = sready.bad_wall or {}
				sready.bad_wall[#sready.bad_wall + 1] = {pos = Vector(cur.pos.x, cur.pos.y, cur.pos.z), until_t = t + 28.0}
				log("sready: skipping behind-wall/stalled start button", string.format("%.0f,%.0f", cur.pos.x, cur.pos.y))
			elseif taken then
				sready.mark_cooldown(cur.pos, 6.5)
				log("sready: yielding start pad (teammate claimed it)", string.format("%.0f,%.0f", cur.pos.x, cur.pos.y))
			end
			sready.tried[#sready.tried + 1] = cur.pos
			sready.cur, sready.arrived, sready.clicked = nil, nil, false
		end
	end

	if not sready.cur then
		local cands, found, _, ready_peers = sready.gather(hero, pos, anchor, opts)
		if #cands == 0 then
			if not (opts and opts.strict) and #sready.tried > 0 then
				sready.tried = {}
				cands, found, _, ready_peers = sready.gather(hero, pos, anchor, opts)
			end
			if #cands == 0 then
				if not (opts and opts.strict) and t - sready.started > 4 then
					sready.log_once(hero, pos, ready_peers)
				end
				return false
			end
		end
		if t - sready.started > 4 then sready.log_once(hero, pos, ready_peers) end
		sready.cur = cands[1]
		sready.arrived, sready.clicked = nil, false
	end

	set_task("sideshow", label .. ": start button")
	local cur = sready.cur
	local cur_d = (cur.pos - pos):Length2D()
	if cur.click and cur.npc and Entity.IsEntity(cur.npc) and Entity.IsAlive(cur.npc) and cur_d < 190 then
		talk_to(cur.npc)
	elseif cur_d <= 26 then
		return true
	elseif cur.pad or cur_d <= 135 then
		move_to(cur.pos, false)
	else
		walk_to(cur.pos)
	end
	return true
end

function sready.advance_into_room(hero, label, opts)
	local pos = Entity.GetAbsOrigin(hero)
	local t = now()
	local peers, ready_peers = sready.update_peers(hero, t, opts)
	local rope_from_old = (opts and opts.rope) and run.stage_start_pos ~= nil and plates.is_old_point(run.stage_start_pos, 650)
	local start_p = (not run.in_airlock and not backstage_open() and (rope_from_old or (not (opts and opts.rope) and plates.start_is_old()))) and run.stage_start_pos or nil
	local my_from_start = start_p and (pos - start_p):Length2D() or 0
	local is_mys = opts and opts.mystery
	local is_brawl = opts and opts.brawl
	local is_rope = opts and opts.rope
	local is_globe = opts and opts.globe
	local is_cannon = opts and opts.cannon
	local is_near = is_mys or is_brawl or is_rope or is_globe or is_cannon
	local function is_old(pt)
		if not pt then return true end
		if start_p and (pt - start_p):Length2D() < (is_rope and 560 or (is_near and 180 or 560)) then return true end
		if plates.is_old_point and plates.is_old_point(pt, is_rope and 560 or (is_mys and 430 or (is_near and 240 or (start_p and 520 or 320)))) then return true end
		return false
	end
	local dest = nil
	if #ready_peers > 0 then
		local sx, sy, sz, cnt = 0, 0, 0, 0
		for _, rp in ipairs(ready_peers) do
			if not is_old(rp.pos) then
				sx, sy, sz, cnt = sx + rp.pos.x, sy + rp.pos.y, sz + rp.pos.z, cnt + 1
			end
		end
		if cnt > 0 then
			local c = Vector(sx / cnt, sy / cnt, sz / cnt)
			local min_rp_d = is_globe and 900 or 220
			if (c - pos):Length2D() > min_rp_d then dest = c end
		end
	end
	if not dest and #peers > 0 then
		local best_p, best_score = nil, -1
		for _, pe in ipairs(peers) do
			if not is_old(pe.pos) and not (is_globe and pe.ready) then
				local d_me = (pe.pos - pos):Length2D()
				local d_st = start_p and (pe.pos - start_p):Length2D() or d_me
				local ahead = (not start_p and d_me > 260) or (start_p and d_st > my_from_start + 200 and d_me > 220)
				if ahead and d_me < 4800 and plates.near_path_ok(pos, pe.pos, 160) then
					if d_st > best_score then best_p, best_score = pe.pos, d_st end
				end
			end
		end
		if best_p then dest = best_p end
	end
	if not dest then
		local mys_ctr = nil
		if is_mys then
			local bx, by, bz, bn = 0, 0, 0, 0
			for _, n in ipairs(fight.world()) do
				if n ~= hero and Entity.IsEntity(n) then
					local un = NPC.GetUnitName(n) or ""
					if un == "npc_dota_dark_carnival_mystery_box" then
						local o = Entity.GetAbsOrigin(n)
						if o and (o - pos):Length2D() < 5000 then mys_ctr = o break end
					elseif un == "npc_dota_dark_carnival_ringmaster_box" then
						local o = Entity.GetAbsOrigin(n)
						if o and (o - pos):Length2D() < 5200 then
							bx, by, bz, bn = bx + o.x, by + o.y, bz + o.z, bn + 1
						end
					end
				end
			end
			if not mys_ctr and bn >= 1 then mys_ctr = Vector(bx / bn, by / bn, bz / bn) end
		end
		local brawl_ctr = is_brawl and sready.find_room_origin(hero, "brawl") or nil
		local globe_ctr = is_globe and sready.find_room_origin(hero, "globe") or nil
		local cannon_ctr = is_cannon and sready.find_room_origin(hero, "cannon") or nil
		local cands = {
			opts and opts.fallback_pos,
			mys_ctr,
			brawl_ctr,
			globe_ctr,
			cannon_ctr,
			hint_spot(hero),
			run.arrow,
			spot.arena_center and spot.arena_center(hero, pos),
		}
		for ci = 1, 8 do
			local cand = cands[ci]
			if cand and not is_old(cand) and (cand - pos):Length2D() > 260 and plates.near_path_ok(pos, cand, 160) then
				dest = cand
				break
			end
		end
	end
	if dest then
		set_task("sideshow", label .. ": into room")
		walk_to(dest, false)
		return true
	end
	if not is_rope and ((not start_p) or my_from_start < 650) then
		local best_ray, best_reach = nil, 240
		for k = 0, 11 do
			local ang = k * (math.pi / 6)
			local ca, sa = math.cos(ang), math.sin(ang)
			local reach, last_ok = 0, nil
			for dist_r = 96, 780, 64 do
				local cand = Vector(pos.x + ca * dist_r, pos.y + sa * dist_r, pos.z)
				if not GridNav.IsTraversable(cand) then break end
				if is_old(cand) and dist_r > 260 then break end
				reach, last_ok = dist_r, cand
			end
			if last_ok and not is_old(last_ok) and reach > best_reach then
				best_reach, best_ray = reach, last_ok
			end
		end
		if best_ray then
			set_task("sideshow", label .. ": into room")
			walk_to(best_ray, false)
			return true
		end
	end
	if is_globe and side.globe then
		local g = side.globe
		g.explored = g.explored or {}
		local ep = g.explore_pt
		if ep then
			local cur_d = (ep.pos - pos):Length2D()
			if cur_d <= 160 then
				g.explored[#g.explored + 1] = ep.pos
				g.explore_pt = nil
			elseif t >= ep.until_t or (ep.last_d and cur_d > ep.last_d - 45 and t - (ep.last_t or t) > 2.2) then
				g.explored[#g.explored + 1] = ep.pos
				if cur_d > 160 then
					local ux, uy = (ep.pos.x - pos.x) / math.max(cur_d, 1), (ep.pos.y - pos.y) / math.max(cur_d, 1)
					learn_wall_cell(pos.x + ux * 90, pos.y + uy * 90, 22)
				end
				g.explore_pt = nil
			else
				if not ep.last_d or cur_d < ep.last_d - 45 then ep.last_d, ep.last_t = cur_d, t end
				set_task("sideshow", label .. ": into room")
				walk_to(ep.pos, false)
				return true
			end
		end
		local ref_old = start_p
		if not ref_old and run.old_al_pts and #run.old_al_pts > 0 then
			local od = math.huge
			for _, op in ipairs(run.old_al_pts) do
				local dd = math.sqrt((pos.x - op.x) ^ 2 + (pos.y - op.y) ^ 2)
				if dd < od then od, ref_old = dd, Vector(op.x, op.y, op.z or pos.z) end
			end
		end
		local fx, fy = 0, 0
		if ref_old then
			local dx, dy = pos.x - ref_old.x, pos.y - ref_old.y
			local dl = math.sqrt(dx * dx + dy * dy)
			if dl > 60 then fx, fy = dx / dl, dy / dl end
		end
		local function pick_globe_explore(ignore_visited)
			local step = 128
			local sx, sy = math.floor(pos.x / step), math.floor(pos.y / step)
			local q = {{sx, sy, 0}}
			local vis_m = {[(sx + 1024) * 4096 + (sy + 1024)] = true}
			local cells = run.wall_cells
			local z = pos.z
			local dirs = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}}
			local head = 1
			local best_pt, best_sc = nil, -math.huge
			while head <= #q and head <= 240 do
				local cur = q[head]
				head = head + 1
				local cx, cy, dist = cur[1], cur[2], cur[3]
				if dist >= 4 and dist <= 16 then
					local wx, wy = (cx + 0.5) * step, (cy + 0.5) * step
					local wv = Vector(wx, wy, z)
					local skip = is_old(wv)
					if not skip and not ignore_visited then
						for _, vp in ipairs(g.explored) do
							if (vp - wv):Length2D() < 420 then skip = true; break end
						end
					end
					if not skip then
						local sc = dist * 55
						if ref_old then
							sc = sc + math.min(1800, (wv - ref_old):Length2D() * 0.55)
							if fx ~= 0 or fy ~= 0 then
								local vx, vy = wx - pos.x, wy - pos.y
								local vl = math.sqrt(vx * vx + vy * vy)
								if vl > 1 then sc = sc + ((vx * fx + vy * fy) / vl) * 350 end
							end
						end
						if plates.point_visible(wv) == false then sc = sc + 480 end
						if sc > best_sc then best_sc, best_pt = sc, wv end
					end
				end
				if dist < 16 then
					for _, dv in ipairs(dirs) do
						local nx, ny = cx + dv[1], cy + dv[2]
						local mk = (nx + 1024) * 4096 + (ny + 1024)
						if not vis_m[mk] then
							local wx, wy = (nx + 0.5) * step, (ny + 0.5) * step
							local mx, my = (cx + nx + 1) * 64, (cy + ny + 1) * 64
							local wk = grid_key(cell_of(wx), cell_of(wy))
							if not wall_cell_blocked(cells, wk, t) then
								local nv = Vector(wx, wy, z)
								if GridNav.IsTraversable(nv) and GridNav.IsTraversable(Vector(mx, my, z)) then
									vis_m[mk] = true
									q[#q + 1] = {nx, ny, dist + 1}
								end
							end
						end
					end
				end
			end
			return best_pt
		end
		local next_pt = pick_globe_explore(false)
		if not next_pt and #g.explored > 0 then
			g.explored = {Vector(pos.x, pos.y, pos.z)}
			next_pt = pick_globe_explore(true)
		end
		if next_pt and (next_pt - pos):Length2D() > 220 then
			g.explore_pt = {pos = next_pt, until_t = t + 6.5, last_d = (next_pt - pos):Length2D(), last_t = t}
			set_task("sideshow", label .. ": into room")
			walk_to(next_pt, false)
			return true
		end
	end
	return false
end

local function rope_setup(hero, pos, is_ready)
	if (is_ready or NPC.HasModifier(hero, ROPE_READY)) and (ui.ported_extra ~= nil and not ui.ported_extra:Get() or sready.rope_hold(hero, pos)) then
		if rope.logic and not rope_pad_offset then
			rope_pad_offset = pos - rope.logic
		end
		if not rope.ready_logged then
			rope.ready_logged = true
			log("rope ready at", string.format("%.0f,%.0f", pos.x, pos.y))
		end
		set_task("sideshow", "balance act: ready")
		return true
	end
	if not rope.surveyed and ui.debug:Get() then
		rope.surveyed = true
		local count, near = {}, {}
		for _, e in ipairs(fight.entities()) do
			local class = Entity.GetClassName(e) or "?"
			local o = Entity.GetAbsOrigin(e)
			local d = (o - pos):Length2D()
			if d < 3000 then
				count[class] = (count[class] or 0) + 1
				if not near[class] or d < near[class].d then near[class] = {d = d, p = o} end
			end
		end
		for class, n in pairs(count) do
			log("rope survey", class, n, string.format("nearest %.0f,%.0f", near[class].p.x, near[class].p.y))
		end
	end
	local room_o = sready.find_room_origin(hero, "rope")
	if room_o then sready.rope_dir(hero, pos) end
	local entry_anchor = room_o and sready.rope_pt(room_o, {-3520, 0, 0}, pos.z) or nil
	local anchor = entry_anchor or (rope.logic and rope_pad_offset and (rope.logic + rope_pad_offset)) or nil
	if sready.rope_mount(hero) then return true end
	if sready.step(hero, "balance act", anchor, {rope = true, strict = true, quad_ok = true}) then return true end
	if sready.advance_into_room(hero, "balance act", {rope = true, fallback_pos = anchor}) then return true end
	set_task("sideshow", "balance act")
	return true
end

function selfplay.OnLinearProjectileCreate(data)
	if not run._ui_en or not run._in_mode_v then return end
	local enc = run.encounter or ""
	if not enc:find("^bonus_") or enc == "bonus_player_battle" then return end
	local name = (data and (data.fullName or data.name) or ""):lower()
	if side_is_reward_fx(name) or name:find("wind", 1, true) or name:find("confetti", 1, true)
		or name:find("balloon", 1, true) or name:find("firework", 1, true) or name:find("gold", 1, true)
		or name:find("bag", 1, true) or name:find("xp", 1, true) or name:find("drop", 1, true)
		or name:find("unicycle", 1, true) then
		return
	end
	local o, v = data.origin, data.velocity
	if not o or not v then return end
	local speed = math.sqrt(v.x * v.x + v.y * v.y)
	if speed < 50 then return end
	local distance = (data.distance and data.distance > 0) and data.distance or 3000
	local entry = {x = o.x, y = o.y, vx = v.x, vy = v.y, t = now(), life = distance / speed}
	side.projs[data.handle or (#side.projs + 1)] = entry
end

function selfplay.OnLinearProjectileDestroy(data)
	if data and data.handle then
		side.projs[data.handle] = nil
	end
end

function side.detect_kind(hero)
	local enc = (run.encounter or ""):lower()
	if enc:find("cannon", 1, true) then return "cannon" end
	if enc:find("unicycle", 1, true) or enc:find("motorcycle", 1, true) or enc:find("motorbike", 1, true)
		or enc:find("bike", 1, true) or enc:find("race", 1, true) or enc:find("derby", 1, true) then
		return "unicycle"
	end
	if enc:find("globe", 1, true) or enc:find("balloon", 1, true)
		or (enc:find("ball", 1, true) and not enc:find("cannon", 1, true)) then
		return "globe"
	end
	if enc:find("tight_rope", 1, true) or enc:find("rope", 1, true) then return "rope" end
	if enc:find("mystery", 1, true) or enc:find("shuffle", 1, true) then return "mystery" end
	if enc == "bonus_player_battle" or enc:find("brawl", 1, true) or enc:find("player_battle", 1, true) then
		return "brawl"
	end
	if NPC.GetAbility(hero, "dark_carnival_hero_cannonball_fire")
		or side.find_ability_matching(hero, {"cannonball_fire", "cannon_fire"}) then
		return "cannon"
	end
	if NPC.GetAbility(hero, "dark_carnival_mystery_box_open")
		or NPC.HasModifier(hero, "modifier_dark_carnival_mystery_box_in_box") then
		return "mystery"
	end
	if NPC.GetAbility(hero, "dark_carnival_rolling_globe_mad_dash") then
		return "globe"
	end
	if NPC.GetAbility(hero, "unicycle_race_speed_boost") or NPC.GetAbility(hero, "unicycle_race_slow_down")
		or NPC.GetAbility(hero, "unicycle_race_bananas") or NPC.GetAbility(hero, "unicycle_race_summon_unicycle")
		or side.find_ability_matching(hero, {"unicycle_race", "motorcycle_race", "bike_boost"}) then
		return "unicycle"
	end
	local hmods = side.all_mods_str(hero)
	if hmods:find("tight_rope", 1, true) then return "rope" end
	if hmods:find("rolling_globe", 1, true) or hmods:find("globetrot", 1, true) then return "globe" end
	if side.has_unicycle_race_mod(hero, false) then
		return "unicycle"
	end
	if enc:find("^bonus_") or enc:find("^sideshow_") or enc:find("^minigame_") then
		return "other"
	end
	return nil
end

local function sideshow_dump(hero, kind)
	local t = now()
	if side.dump_force then side.dump_force = false elseif t < (side.dump_next or 0) then return end
	side.dump_next = t + 5.0
	local pos = Entity.GetAbsOrigin(hero)
	local round_txt, phase_txt = "?", "?"
	if run.gamemode and Entities.Contains(run.gamemode) then
		local rn = Entity.GetField(run.gamemode, "m_nCurrentRoundNumber")
		if type(rn) == "number" then round_txt = tostring(rn) end
		local left = Entity.GetField(run.gamemode, "m_nPhaseTimeLeft")
		if type(left) == "number" then phase_txt = tostring(left) end
	end
	Log.Write(string.format("[dump] %s enc=%s round=%s phase=%s pos=(%.0f,%.0f,%.0f)", tostring(kind), tostring(run.encounter), round_txt, phase_txt, pos.x, pos.y, pos.z or 0))
	local hmods = {}
	for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
		local ok_mn, mn = pcall(Modifier.GetName, m)
		mn = ok_mn and mn and tostring(mn) or ""
		if mn ~= "" then hmods[#hmods + 1] = mn end
	end
	Log.Write("[dump] hero mods=" .. (#hmods > 0 and table.concat(hmods, ",") or "(none)"))
	local entries = {}
	for _, e in ipairs(fight.entities()) do
		if e ~= hero then
			local ok_cn, cn = pcall(Entity.GetClassName, e)
			cn = ok_cn and cn and tostring(cn) or "?"
			local skip_cls = cn == "C_DOTAWearableItem" or cn == "C_DOTA_MapTree" or cn == "C_EnvDeferredLightClientOnly"
				or cn:sub(1, 15) == "C_DOTA_Ability_" or cn:sub(1, 14) == "CDOTA_Ability_"
				or cn:sub(1, 12) == "C_DOTA_Item_" or cn:sub(1, 11) == "CDOTA_Item_"
			if not skip_cls then
				local ok_o, o = pcall(Entity.GetAbsOrigin, e)
				if ok_o and o then
					local d = (o - pos):Length2D()
					if d <= 4600 then
						local un = ""
						if Entity.GetUnitName then
							local ok_n, u = pcall(Entity.GetUnitName, e)
							un = (ok_n and type(u) == "string") and u or ""
						elseif Entity.IsNPC and Entity.IsNPC(e) then
							local ok_n, u = pcall(NPC.GetUnitName, e)
							un = (ok_n and type(u) == "string") and u or ""
						end
						local dn = ""
						if Entity.GetUnitDesignerName then
							local ok_d, dd = pcall(Entity.GetUnitDesignerName, e)
							dn = (ok_d and type(dd) == "string") and dd or ""
						end
						local mdl = plates.prop_model(e) or ""
						local mods = ""
						if Entity.IsNPC and Entity.IsNPC(e) then
							local ok_ms, ms = pcall(NPC.GetModifiers, e)
							if ok_ms and ms then
								local mout = {}
								for _, m in ipairs(ms) do
									local ok_mn, mn = pcall(Modifier.GetName, m)
									mn = ok_mn and mn and tostring(mn) or ""
									if mn ~= "" then mout[#mout + 1] = mn end
								end
								mods = table.concat(mout, ",")
							end
						end
						local line = string.format("%s d=%.0f pos=(%.0f,%.0f,%.0f) unit=%s des=%s model=%s mods=%s",
							cn, d, o.x, o.y, o.z or 0, un:sub(1, 64), dn:sub(1, 48), mdl:sub(1, 90), mods:sub(1, 220))
						entries[#entries + 1] = {d = d, s = line}
					end
				end
			end
		end
	end
	table.sort(entries, function(a, b) return a.d < b.d end)
	local maxn = 60
	for i = 1, math.min(#entries, maxn) do
		Log.Write(string.format("[dump] %d. %s", i, entries[i].s))
	end
	if #entries > maxn then Log.Write(string.format("[dump] ... and %d more entities (truncated)", #entries - maxn)) end
	Log.Write(string.format("[dump] end of %s survey", tostring(kind)))
end

function shared.globe_active(hero)
	if not hero or not Entities.Contains(hero) then return false end
	if NPC.HasModifier(hero, "modifier_dark_carnival_rolling_globe_on_ball") then return true end
	if side.globe_done or run.backstage_open then return false end
	local dash = NPC.GetAbility(hero, "dark_carnival_rolling_globe_mad_dash")
	return dash and Entities.Contains(dash) and not Ability.IsHidden(dash) and Ability.IsActivated(dash) or false
end

local function sideshow_step(hero, forced_kind)
	scan_field(hero)
	local t = now()
	local name = run.encounter or ""
	local kind = forced_kind or side.detect_kind(hero)
	if not kind then return false end
	if ui.debug and ui.debug:Get() then sideshow_dump(hero, kind) end

	if kind == "cannon" then
		local pos = Entity.GetAbsOrigin(hero)
		if side.cannon_done then
			if backstage_open() and sready.post_round_loot(hero, pos) then return true end
			return false
		end
		local spell = NPC.GetAbility(hero, "dark_carnival_hero_cannonball_fire")
			or side.find_ability_matching(hero, {"cannonball_fire", "cannon_fire"})
		local spell_active = spell ~= nil and not Ability.IsHidden(spell) and Ability.IsActivated(spell)
		local in_cannon_mod = false
		for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
			local mn = (Modifier.GetName(m) or ""):lower()
			if (mn:find("cannonball", 1, true) or mn:find("in_cannon", 1, true))
				and not mn:find("cooldown", 1, true) then
				in_cannon_mod = true
				break
			end
		end

		if backstage_open() and not spell_active and not in_cannon_mod then
			if sready.post_round_loot(hero, pos) then return true end
			side.cannon_done = true
			side.cannon_ready_since = nil
			return false
		end

		if spell_active or in_cannon_mod then
			if not side.cannon_open then
				side.cannon_open = true
				plates.clear_nav_cache()
			end
			side.cannon_mounted = true
			side.cannon_ready_since = nil
			set_task("sideshow", "cannonball")
			return true
		end
		side.cannon_ready_since = nil

		if sready.cannon_mount(hero) then return true end
		if sready.cannon_hill_fallback(hero, pos) then return true end
		if sready.advance_into_room(hero, "cannonball", {cannon = true, fallback_pos = sready.find_room_origin(hero, "cannon")}) then return true end
		set_task("sideshow", "cannonball: to cannons")
		return true

	elseif kind == "unicycle" then
		local pos = Entity.GetAbsOrigin(hero)
		local function active_uni_ab(ab_name)
			local ab = NPC.GetAbility(hero, ab_name)
			if ab and not Ability.IsHidden(ab) and Ability.IsActivated(ab) then return ab end
			return nil
		end
		local riding = (active_uni_ab("unicycle_race_speed_boost") ~= nil)
			or (active_uni_ab("unicycle_race_slow_down") ~= nil)
			or (active_uni_ab("unicycle_race_bananas") ~= nil)
			or (active_uni_ab("unicycle_race_summon_unicycle") ~= nil)
			or (side.find_ability_matching(hero, {"unicycle_race_speed", "unicycle_race_slow", "unicycle_jump", "motorcycle_boost", "race_boost", "race_jump"}) ~= nil)
		if not riding and side.has_unicycle_race_mod(hero, true) then
			riding = true
		end
		if backstage_open() and not riding then
			if sready.post_round_loot(hero, pos) then return true end
			side.uni_done = true
			return false
		end
		if riding then
			if not side.uni_open then
				side.uni_open = true
				plates.clear_nav_cache()
			end
			if backstage_open() then
				side.uni_exit_open_t = side.uni_exit_open_t or t
				if not side.uni_exit_pos or (pos - side.uni_exit_pos):Length2D() > 45 then
					side.uni_exit_pos = pos
					side.uni_exit_still_t = t
				elseif (t - (side.uni_exit_still_t or t)) > 3.5 then
					side.uni_done = true
					return false
				end
			else
				side.uni_exit_open_t, side.uni_exit_pos, side.uni_exit_still_t = nil, nil, nil
			end
			set_task("sideshow", "unicycle")
			return true
		end
		if sready.unicycle_mount(hero) then return true end
		if sready.advance_into_room(hero, "unicycle", {}) then return true end
		set_task("sideshow", "unicycle")
		return true

	elseif kind == "globe" then
		local pos = Entity.GetAbsOrigin(hero)
		local g = side.globe
		local open_g = backstage_open()
		if side.globe_done then
			if open_g and sready.post_round_loot(hero, pos) then return true end
			return false
		end
		local dash_ab = NPC.GetAbility(hero, "dark_carnival_rolling_globe_mad_dash")
		local dash_live = dash_ab ~= nil and Entities.Contains(dash_ab) and not Ability.IsHidden(dash_ab) and Ability.IsActivated(dash_ab)
		local has_mount_mod = dash_live or NPC.HasModifier(hero, "modifier_dark_carnival_rolling_globe_on_ball")
		if not has_mount_mod then
			for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
				local mn = (Modifier.GetName(m) or ""):lower()
				if mn ~= "" and not mn:find("cooldown", 1, true) and not mn:find("ready", 1, true)
					and not mn:find("souvenir", 1, true) and not mn:find("affix", 1, true)
					and not mn:find("relic", 1, true) and not mn:find("ambient", 1, true)
					and not mn:find("watcher", 1, true) and not mn:find("reward", 1, true)
					and not mn:find("complete", 1, true) and not mn:find("finished", 1, true)
					and not mn:find("snowball", 1, true) and not mn:find("gyroshell", 1, true)
					and not mn:find("rolling_thunder", 1, true) then
					if mn:find("globe", 1, true) or mn:find("rolling", 1, true) or mn:find("balloon", 1, true)
						or mn:find("balance", 1, true) or mn:find("mount", 1, true) or mn:find("vehicle", 1, true) then
						has_mount_mod = true
						break
					end
				end
			end
		end
		local cur_left = phase_left()
		if has_mount_mod and cur_left ~= nil and cur_left > 0 then
			g.min_left = g.min_left and math.min(g.min_left, cur_left) or cur_left
		end
		local dismounted_end = g.mounted_ever and not has_mount_mod
			and (open_g or (cur_left == 0 and g.min_left ~= nil and g.min_left <= 3))
		if (open_g and not has_mount_mod) or dismounted_end then
			if open_g and sready.post_round_loot(hero, pos) then return true end
			side.globe_done = true
			plates.clear_nav_cache()
			return false
		end
		if has_mount_mod then
			if not g.open then
				g.open = true
				plates.clear_nav_cache()
			end
			g.mounted_ever = true
			if open_g then
				if not g.exit_pos or (pos - g.exit_pos):Length2D() > 45 then
					g.exit_pos = pos
					g.exit_still_t = t
				elseif (t - (g.exit_still_t or t)) > (dash_live and 3.5 or 1.8) then
					side.globe_done = true
					plates.clear_nav_cache()
					return false
				end
			else
				g.exit_pos, g.exit_still_t = nil, nil
				shared.goal = nil
			end
			set_task("sideshow", "globe")
			return true
		end
		if not g.open then
			local ally_mounted = false
			for _, pe in ipairs(plates.ally_info(hero)) do
				if sready.has_ready_mod(pe.unit, {globe = true}) then
					ally_mounted = true
					break
				end
			end
			if ally_mounted or #plates.get_globe_balls() > 0 then
				g.open = true
				plates.clear_nav_cache()
				log("globe: arena balls live -> mounting free globe")
			end
		end
		if sready.globe_mount(hero, true) then return true end
		if sready.globe_mount(hero, false) then return true end
		if sready.advance_into_room(hero, "globe", {globe = true, fallback_pos = sready.find_room_origin(hero, "globe")}) then return true end
		set_task("sideshow", "globe")
		return true

	elseif kind == "rope" then
		local pos = Entity.GetAbsOrigin(hero)
		if run.rope_fresh then
			run.rope_fresh = false
			rope.logic, rope.derived_origin, rope.logic_scan_t, rope.surveyed, rope.ready_logged, rope.start_seen = nil, nil, 0, false, false, nil
			rope.curtain_open, rope.was_ready, rope.was_plate_only, rope.ready_pos, rope.pre_curtain_pos, rope.ready_last_t = false, false, false, nil, nil, nil
			rope.prev_scan_pos, rope.finished, rope.bad_ents, rope.tgt = nil, false, {}, nil
			rope.mount_id, rope.mount_since, rope.mount_flip = nil, nil, 0
			rope.dir, rope.dir_retry, rope.entry_airlock = nil, nil, nil
			rope.last_nav_clear, rope.ally_ready_cleared, rope.open_t = 0, false, nil
		end
		local jump_ab = NPC.GetAbility(hero, "dark_carnival_tight_rope_jump")
		local shield_ab = NPC.GetAbility(hero, "dark_carnival_tight_rope_shield")
		local on_rope = NPC.HasModifier(hero, ROPE_WALKING)
			or (jump_ab ~= nil and not Ability.IsHidden(jump_ab))
			or (shield_ab ~= nil and not Ability.IsHidden(shield_ab))
		local is_ready = NPC.HasModifier(hero, ROPE_READY)
		if backstage_open() and not on_rope then
			if sready.post_round_loot(hero, pos) then return true end
			side.rope_done = true
			return false
		end
		if on_rope then
			if not rope.curtain_open then
				rope.curtain_open = true
				plates.clear_nav_cache()
			end
			rope.start_seen = rope.start_seen or pos
			set_task("sideshow", "balance act")
			return true
		end
		if t < (run.rope_skip_until or 0) then
			set_task("sideshow", "balance act: wait after death")
			return true
		end
		if rope.finished or (rope.start_seen and math.abs(pos.x - rope.start_seen.x) > 4500) then
			if not rope.finished then log("rope: crossed", string.format("dx=%.0f", pos.x - rope.start_seen.x)) end
			rope.finished = true
			set_task("sideshow", "balance act: done")
			return true
		end
		if rope.start_seen and math.abs(pos.x - rope.start_seen.x) < 400 then
			rope.start_seen = nil
			rope.bad_ents = {}
			rope.tgt, rope.mount_id, rope.mount_since = nil, nil, nil
			log("rope: back at start -> remount")
		end
		if not rope.logic and t >= (rope.logic_scan_t or 0) then
			rope.logic_scan_t = t + 1.0
			local npc = nearest_npc(hero, function(name) return name == "npc_dota_dark_carnival_tight_rope" end)
			if npc then rope.logic = Entity.GetAbsOrigin(npc) end
		end
		if not rope.curtain_open then
			local ally_walking, ally_ready = false, false
			for _, pe in ipairs(plates.ally_info(hero)) do
				if NPC.HasModifier(pe.unit, ROPE_WALKING) then ally_walking = true break end
				if NPC.HasModifier(pe.unit, ROPE_READY) then ally_ready = true end
			end
			if ally_ready and not rope.ally_ready_cleared then
				rope.ally_ready_cleared = true
				plates.clear_nav_cache()
			end
			local has_pad = is_ready or (NPC.HasModifier(hero, PLATE) and not plates.is_old_point(pos, 560)
				and not (run.stage_start_pos and (pos - run.stage_start_pos):Length2D() < 560))
			if has_pad then
				local stale_tp = run.stage_start_pos and (pos - run.stage_start_pos):Length2D() < 180
					and (t - (run.stage_start_at or 0)) < 2.0
				if not stale_tp then
					rope.was_ready = true
					rope.was_plate_only = (not is_ready) and NPC.HasModifier(hero, PLATE)
					rope.ready_pos = pos
					rope.ready_last_t = t
				end
			end
			local jumped_out = rope.prev_scan_pos and (pos - rope.prev_scan_pos):Length2D() > 160
			rope.prev_scan_pos = pos
			local lost_ready = rope.was_ready and not has_pad and rope.ready_pos
				and (pos - rope.ready_pos):Length2D() <= 110
				and rope.ready_last_t and (t - rope.ready_last_t) <= 2.5
			if ally_walking or jumped_out or lost_ready then
				rope.curtain_open = true
				if rope.was_plate_only and rope.ready_pos then
					rope.pre_curtain_pos = rope.ready_pos
				end
				plates.clear_nav_cache()
				log("rope: curtain open -> stepping onto rope")
			end
		end
		if rope.curtain_open then
			rope.open_t = rope.open_t or t
			local lane_ref = ((not rope.was_plate_only) and rope.ready_pos) or (is_ready and pos) or nil
			local rdir = sready.rope_dir(hero, pos)
			if lane_ref and t - rope.open_t > 2.0 and t - rope.open_t < 14.0
				and math.abs(pos.y - lane_ref.y) < 140 and (pos.x - lane_ref.x) * rdir < 280 then
				if sready.rope_mount(hero) then return true end
				set_task("sideshow", "balance act: onto rope")
				if t >= (rope.fwd_next or 0) then
					rope.fwd_next = t + 0.5
					move_to(Vector(lane_ref.x + rdir * 320, lane_ref.y, pos.z), false)
				end
				return true
			end
			if is_ready then
				local shared_pad = false
				for _, pe in ipairs(plates.ally_info(hero)) do
					if (pe.pos - pos):Length2D() < 90 then shared_pad = true break end
				end
				if not shared_pad then
					set_task("sideshow", "balance act: ready")
					return true
				end
			end
			if sready.rope_mount(hero) then return true end
			if sready.step(hero, "balance act", nil, {rope = true, strict = true}) then return true end
			local ro_c = sready.find_room_origin(hero, "rope")
			local anc_c = ro_c and sready.rope_pt(ro_c, {-3520, 0, 0}, pos.z) or nil
			if anc_c and (anc_c - pos):Length2D() > 260 and plates.near_path_ok(pos, anc_c, 160) then
				set_task("sideshow", "balance act: into room")
				walk_to(anc_c, false)
				return true
			end
			if (rope.idle_reset_t or 0) > t then rope.idle_reset_t = nil end
			if t - math.max(run.last_order_t or 0, rope.idle_reset_t or 0) > 3.0 then
				rope.idle_reset_t = t
				rope.curtain_open, rope.open_t, rope.prev_scan_pos = false, nil, nil
				rope.tgt, rope.mount_id, rope.mount_since, rope.bad_ents = nil, nil, nil, {}
				plates.clear_nav_cache()
				log("rope: idle reset")
				local back = anc_c or rope.logic
				if back and (back - pos):Length2D() > 260 then walk_to(back, false) end
			end
			set_task("sideshow", "balance act")
			return true
		end
		return rope_setup(hero, pos, is_ready)

	elseif kind == "mystery" then
		if backstage_open() then
			local pos = Entity.GetAbsOrigin(hero)
			if sready.post_round_loot(hero, pos) then return true end
			side.mbox_done = true
			return false
		end
		local has_open = NPC.GetAbility(hero, "dark_carnival_mystery_box_open")
			or side.find_ability_matching(hero, {"mystery_box_open", "open_box"})
		local in_box = NPC.HasModifier(hero, "modifier_dark_carnival_mystery_box_in_box")
		local open_ready = has_open and (not Ability.IsHidden or not Ability.IsHidden(has_open))
			and (not Ability.IsActivated or Ability.IsActivated(has_open))
		local round_live = side.mbox_started or in_box or open_ready or run.mbox_picking
		if not round_live then
			if sready.step(hero, "mystery", nil, {mystery = true, rect_ok = true, quad_ok = true}) then return true end
			if sready.advance_into_room(hero, "mystery", {mystery = true}) then return true end
		end
		set_task("sideshow", "mystery")
		return true

	elseif kind == "brawl" then
		local pos = Entity.GetAbsOrigin(hero)
		local open_b = backstage_open()
		if run.brawl_done or side.brawl_done or (run.brawl_state and run.brawl_state.done) or open_b then
			fight.brawl = false
			run.brawl_done = true
			side.brawl_done = true
			if run.brawl_state then run.brawl_state.done = true end
			if open_b and sready.post_round_loot(hero, pos) then return true end
			local hb = run.brawl_state
			if not open_b and hb and hb.hold_until and t < hb.hold_until then
				set_task("sideshow", "brawl: wait exit")
				return true
			end
			return false
		end
		local bs = run.brawl_state
		if not bs or bs.enc ~= name then
			bs = {
				enc = name, entered = t, started = false, started_at = nil, done = false,
				saw_ready = false, max_ready = 0, my_ready_pos = nil, my_ready_t = nil,
				no_ready_since = nil, last_left = phase_left(), min_left = nil,
				logged_wait = false, hp_snap = {}, alive_snap = {}, last_nav_clear = t, brawl_o = nil,
			}
			run.brawl_state = bs
			plates.clear_nav_cache()
		end
		local t_in = t - bs.entered
		local cur_left = phase_left()
		local me_ready = sready.has_ready_mod(hero, {brawl = true})
		local peers, ready_peers = sready.update_peers(hero, t, {brawl = true})
		local any_hurt, any_dead, any_real_enemy = false, false, false
		local dmg_n = 0
		local inv_st = Enum.ModifierState and Enum.ModifierState.MODIFIER_STATE_INVULNERABLE or 8
		local my_idx = Entity.GetIndex(hero)
		local my_hp = hp_frac(hero)
		if bs.hp_snap[my_idx] == nil or my_hp > bs.hp_snap[my_idx] then bs.hp_snap[my_idx] = my_hp end
		if t_in >= 2.5 and (bs.hp_snap[my_idx] - my_hp) >= 0.10 then dmg_n = dmg_n + 1 end
		for _, u in ipairs(fight.world()) do
			if u ~= hero and NPC.IsHero(u) and not NPC.IsIllusion(u) and not Entity.IsDormant(u) then
				local uid = Entity.GetIndex(u)
				if not Entity.IsAlive(u) then
					if t_in >= 2.0 and bs.alive_snap[uid] then any_dead = true end
				else
					bs.alive_snap[uid] = true
					local ud = (Entity.GetAbsOrigin(u) - pos):Length2D()
					if ud <= 3600 then
						local uhp = hp_frac(u)
						if bs.hp_snap[uid] == nil or uhp > bs.hp_snap[uid] then bs.hp_snap[uid] = uhp end
						if t_in >= 2.5 and (bs.hp_snap[uid] - uhp) >= 0.10 then dmg_n = dmg_n + 1 end
						if not Entity.IsSameTeam(hero, u) and not NPC.HasState(u, inv_st) then
							any_real_enemy = true
						end
					end
				end
			end
		end
		local ready_n = (me_ready and 1 or 0) + #ready_peers
		if ready_n > (bs.max_ready or 0) then bs.max_ready = ready_n end
		if me_ready then
			bs.my_ready_pos = pos
			bs.my_ready_t = t
		end
		if ready_n >= 1 then
			bs.saw_ready = true
			bs.no_ready_since = nil
		elseif bs.saw_ready then
			bs.no_ready_since = bs.no_ready_since or t
		end
		local lost_my_ready = bs.my_ready_pos ~= nil and not me_ready and #ready_peers == 0
			and (pos - bs.my_ready_pos):Length2D() <= 115
			and bs.my_ready_t ~= nil and (t - bs.my_ready_t) <= 2.5
		if dmg_n >= 2 or (dmg_n >= 1 and ready_n == 0 and ((bs.max_ready or 0) >= 2 or t_in >= 8.0)) then
			any_hurt = true
		end
		local active_mod = false
		for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
			local mn = (Modifier.GetName(m) or ""):lower()
			if (mn:find("player_battle", 1, true) or mn:find("brawl", 1, true))
				and (mn:find("active", 1, true) or mn:find("fight", 1, true) or mn:find("combat", 1, true) or mn:find("pvp", 1, true))
				and not mn:find("prep", 1, true) and not mn:find("wait", 1, true) and not mn:find("ready", 1, true) then
				active_mod = true
				break
			end
		end
		local timer_jumped = t_in >= 3.0 and cur_left ~= nil and bs.last_left ~= nil and (cur_left > bs.last_left + 8)
		if cur_left ~= nil then bs.last_left = cur_left end

		if not bs.started then
			local reason = nil
			if any_hurt then reason = "hero_damaged"
			elseif any_dead then reason = "hero_dead"
			elseif active_mod then reason = "active_mod"
			elseif timer_jumped then reason = "timer_reset"
			elseif any_real_enemy and #ready_peers == 0 and not me_ready and t_in >= 2.5 then reason = "enemy_team"
			elseif lost_my_ready and (bs.max_ready or 0) >= 2 then reason = "my_pad_cleared"
			elseif (bs.max_ready or 0) >= 3 and bs.no_ready_since and (t - bs.no_ready_since) >= 0.8 and t_in >= 3.5 then reason = "ready_cleared"
			elseif t_in >= 46.5 then reason = "prep_timeout"
			end
			if reason then
				bs.started = true
				bs.started_at = t
				fight.brawl = true
				plates.clear_nav_cache()
				log("brawl: FIGHT started", reason, string.format("t=%.1fs left=%s max_r=%d", t_in, tostring(cur_left), bs.max_ready or 0))
			else
				fight.brawl = false
				bs.brawl_o = bs.brawl_o or sready.find_room_origin(hero, "brawl")
				if not bs.logged_wait then
					bs.logged_wait = true
					log("brawl: pre-start -> stepping onto free corner button")
				end
				if sready.step(hero, "brawl", bs.brawl_o, {rect_ok = true, quad_ok = true, brawl = true}) then return true end
				if not me_ready then
					if t - (bs.last_nav_clear or 0) >= 1.5 then
						bs.last_nav_clear = t
						plates.clear_nav_cache()
					end
					if sready.advance_into_room(hero, "brawl", {brawl = true, fallback_pos = bs.brawl_o}) then return true end
				end
				if me_ready then
					set_task("sideshow", "brawl: ready")
				else
					set_task("sideshow", "brawl: find button")
				end
				return true
			end
		end

		local tally = NPC.HasModifier(hero, "modifier_dark_carnival_player_battle_damage_tally")
		if any_real_enemy then bs.saw_real = true end
		if tally then bs.saw_tally = true end
		if cur_left ~= nil and cur_left > 0 then
			bs.min_left = bs.min_left and math.min(bs.min_left, cur_left) or cur_left
			bs.zero_at, bs.flip_at = nil, nil
		elseif bs.started_at and (t - bs.started_at) >= 12.0 and cur_left == 0 and bs.min_left and bs.min_left <= 4 then
			if not bs.zero_at then
				bs.zero_at = t
				log("brawl: timer 0, waiting for gate", "real=" .. tostring(any_real_enemy), "tally=" .. tostring(tally))
			end
			local flip = not any_real_enemy and not tally and (bs.saw_real or bs.saw_tally)
			bs.flip_at = flip and (bs.flip_at or t) or nil
			local pvp_over = bs.flip_at ~= nil and (t - bs.flip_at) >= 1.5
			if pvp_over or (t - bs.zero_at) >= 25 then
				fight.brawl = false
				run.brawl_done = true
				side.brawl_done = true
				bs.done = true
				plates.clear_nav_cache()
				if pvp_over then
					bs.hold_until = t + 15
					log("brawl: round ended (pvp over) -> hold in arena")
					set_task("sideshow", "brawl: wait exit")
					return true
				end
				log("brawl: round ended (timer 0 fallback)")
				return false
			end
		end

		fight.brawl = true
		local near_foes = fight.enemies(hero, pos, 540)
		local hp_b = hp_frac(hero)
		local function pick_log(tag, drop, info)
			if bs.pick_logged == drop then return end
			bs.pick_logged = drop
			local nd = 9999
			for _, u in ipairs(fight.enemies(hero, pos, 1300)) do
				if u.hero then nd = math.min(nd, math.sqrt((u.x - pos.x) ^ 2 + (u.y - pos.y) ^ 2)) end
			end
			log("brawl pick", tag, tostring(info.kind), string.format("hp=%.2f hero_d=%.0f", hp_b, nd))
		end
		if hp_b < 0.68 and #fight.enemies(hero, pos, 300) == 0 then
			local hdrop, hinfo = nearest_pickup(hero, 1100, {fast = true, safe_only = true, heal_priority = true, heal_only = true, hp_thresh = 0.78, check_path = true})
			if hdrop and hinfo and plates.approach_pickup(hero, hdrop, hinfo, 2.6) then
				pick_log("heal", hdrop, hinfo)
				set_task("sideshow", "brawl heal")
				return true
			end
		end
		if #near_foes == 0 then
			local bdrop, binfo = nearest_pickup(hero, 950, {fast = true, safe_only = true, check_path = true})
			local hero_near = false
			if hp_b < 0.5 then
				for _, u in ipairs(fight.enemies(hero, pos, 1300)) do
					if u.hero then hero_near = true break end
				end
			end
			if bdrop and binfo and not hero_near and (binfo.kind == "life" or binfo.kind == "coin" or binfo.kind == "tome" or binfo.kind == "affix") then
				if plates.approach_pickup(hero, bdrop, binfo, 2.8) then
					pick_log("loot", bdrop, binfo)
					set_task("sideshow", "brawl loot")
					return true
				end
			end
		end
		return false
	end

	local pos = Entity.GetAbsOrigin(hero)
	if backstage_open() then
		if sready.post_round_loot(hero, pos) then return true end
		return false
	end
	local short = (name ~= "" and name or "bonus"):gsub("^bonus_", ""):gsub("_", " ")
	if sready.step(hero, short, nil, {rect_ok = true, quad_ok = true}) then return true end
	if side.unknown_logged ~= name and name ~= "" then
		side.unknown_logged = name
		log("sideshow unknown encounter", name)
	end
	if #fight.enemies(hero, pos, 3000) > 0 then return false end
	local rewards = side.scan_pickups_and_hazards(hero, pos, 2200)
	if #rewards > 0 then
		local best_r = rewards[1]
		if best_r and best_r.pos then
			walk_to(best_r.pos, false)
			set_task("sideshow", short)
			return true
	end
	end
	if sready.advance_into_room(hero, short, {}) then return true end
	local gdrop, ginfo = nearest_pickup(hero, 1800, {fast = true, safe_only = true, check_path = true})
	if gdrop and plates.approach_pickup(hero, gdrop, ginfo, 3.5) then
		set_task("sideshow", (name ~= "" and name or "bonus"):gsub("^bonus_", ""):gsub("_", " "))
		return true
	end
	return false
end

local function airlock_step(hero)
	local function in_this_room(n)
		return n ~= nil and not Entity.IsDormant(n) and not plates.is_old_npc(n) and not plates.is_bad_npc(n)
	end
	local hpos_room = Entity.GetAbsOrigin(hero)
	local function pick_room_npc(pred, max_r)
		local list = {}
		for _, n in ipairs(fight.world()) do
			if n ~= hero and Entity.IsAlive(n) and in_this_room(n) then
				local nm = NPC.GetUnitName(n) or ""
				if pred(nm, n) then
					local o = Entity.GetAbsOrigin(n)
					local d = (o - hpos_room):Length2D()
					if d <= (max_r or 4600) then
						local vis = plates.point_visible(o)
						list[#list + 1] = {n = n, o = o, d = d, vis = vis}
					end
				end
			end
		end
		if #list == 0 then return nil, math.huge end
		local best_it, best_sc = nil, math.huge
		for _, it in ipairs(list) do
			local ok, plen = plates.near_path_ok(hpos_room, it.o, 220)
			if ok then
				local sc = plen
				if it.vis == false then sc = sc + 2800 end
				if it.d > 260 and plen > it.d * 2.8 + 750 then sc = sc + 2200 end
				if sc < best_sc then best_sc, best_it = sc, it end
			end
		end
		if best_it then return best_it.n, best_it.d end
		return nil, math.huge
	end
	if not ui.objectives:Get() then return false end

	local function hero_chest_channeling()
		if NPC.IsChannellingAbility(hero) then return true end
		for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
			local mn = (Modifier.GetName(m) or ""):lower()
			if mn:find("open_chest", 1, true) or mn:find("channel_chest", 1, true)
				or mn:find("channel_outpost", 1, true) or mn:find("elite_chest", 1, true) then
				return true
			end
		end
		return false
	end
	local function find_chest_spell()
		local direct = NPC.GetAbility(hero, "ability_dark_carnival_open_chest")
			or NPC.GetAbility(hero, "ability_dark_carnival_channel_chest")
			or NPC.GetAbility(hero, "ability_dark_carnival_channel_outpost")
			or NPC.GetAbility(hero, "ability_capture")
		if direct then return direct end
		for ai = 0, 15 do
			local ab = NPC.GetAbilityByIndex(hero, ai)
			if ab then
				local an = (Ability.GetName(ab) or ""):lower()
				if an ~= "" and not an:find("^special_bonus") and not an:find("balloon", 1, true) and not an:find("pie", 1, true)
					and (an:find("open_chest", 1, true) or an:find("channel_chest", 1, true) or an:find("capture", 1, true)
						or (an:find("dark_carnival", 1, true) and (an:find("chest", 1, true) or an:find("interact", 1, true)))) then
					return ab
				end
			end
		end
		return nil
	end
	local function is_backstage_chest(name, n, for_quest)
		if not name or name == "" then return false end
		local ln = name:lower()
		if ln:find("ringmaster_box", 1, true) or ln:find("mystery_box", 1, true)
			or ln:find("thinker", 1, true) or ln:find("shopkeeper", 1, true) then
			return false
		end
		local is_elite = (ln == "npc_dota_dark_carnival_elite_chest")
		local is_ch = is_elite
			or ln:find("chest", 1, true) ~= nil
			or ln:find("treasure", 1, true) ~= nil
			or ln:find("coffer", 1, true) ~= nil
			or ln:find("strongbox", 1, true) ~= nil
			or ln == "npc_dota_crate" or ln == "npc_dota_vase"
		if not is_ch then return false end
		local idx = Entity.GetIndex(n)
		if for_quest then
			if not is_elite or NPC.HasModifier(n, "modifier_dark_carnival_teleport_then_delete") then return false end
			local st_q = Enum.ModifierState and Enum.ModifierState.MODIFIER_STATE_OUT_OF_GAME
			if st_q and NPC.HasState(n, st_q) then return false end
			if run.opened_chests and run.opened_chests[idx] then
				run.quest_chest_retry = run.quest_chest_retry or {}
				local rt = run.quest_chest_retry[idx] or (now() + 4)
				run.quest_chest_retry[idx] = rt
				if now() < rt then return false end
				run.opened_chests[idx], run.quest_chest_retry[idx] = nil, nil
			end
			return true
		end
		if run.opened_chests and run.opened_chests[idx] then return false end
		if is_elite and not for_quest and run.objectives and run.objectives.OpenEliteChest == true then
			run.opened_chests = run.opened_chests or {}
			run.opened_chests[idx] = true
			return false
		end
		local st_enum = Enum.ModifierState
		local st_oog = st_enum and st_enum.MODIFIER_STATE_OUT_OF_GAME
		local st_unsel = st_enum and st_enum.MODIFIER_STATE_UNSELECTABLE
		if (st_oog and NPC.HasState(n, st_oog))
			or (not for_quest and st_unsel and NPC.HasState(n, st_unsel)) then
			run.opened_chests = run.opened_chests or {}
			run.opened_chests[idx] = true
			return false
		end
		if NPC.HasModifier(n, "modifier_dark_carnival_teleport_then_delete") then return false end
		for _, m in ipairs(NPC.GetModifiers(n) or {}) do
			local mn = (Modifier.GetName(m) or ""):lower()
			if mn:find("opened", 1, true) or mn:find("looted", 1, true) or mn:find("empty", 1, true)
				or mn:find("chest_open", 1, true) or mn:find("claimed", 1, true)
				or mn:find("complete", 1, true) or mn:find("captured", 1, true)
				or mn:find("unlocked", 1, true) or mn:find("activated", 1, true)
				or mn:find("already_open", 1, true) or mn:find("reward_given", 1, true)
				or mn:find("disabled", 1, true) or mn:find("inactive", 1, true)
				or mn:find("_used", 1, true) or mn:find("chest_used", 1, true) then
				run.opened_chests = run.opened_chests or {}
				run.opened_chests[idx] = true
				return false
			end
		end
		return true
	end
	local function open_chest_npc(chest, is_quest)
		local idx = Entity.GetIndex(chest)
		local ok_cn, cn_tmp = pcall(NPC.GetUnitName, chest)
		local cname = ((ok_cn and cn_tmp) or "chest"):lower()
		local cpos = Entity.GetAbsOrigin(chest)
		local cd = (cpos - hpos_room):Length2D()
		local t = now()
		run.opened_chests = run.opened_chests or {}
		local cw = run.chest_watch
		if not cw or cw.idx ~= idx then
			cw = {idx = idx, started = t, arrived = nil, wait_until = 0, tries = 0, channeling = false, chan_end = nil}
			run.chest_watch = cw
		end
		local is_elite = (cname == "npc_dota_dark_carnival_elite_chest")
		if is_elite and run.objectives and run.objectives.OpenEliteChest == true then
			run.opened_chests[idx] = true
			run.chest_watch = nil
			run.chest_stick = nil
			run.chest_loot_until = t + 2.6
			run.next_pickup_scan = 0
			return false
		end
		if hero_chest_channeling() then
			cw.channeling = true
			cw.chan_end = nil
			cw.arrived = cw.arrived or t
			cw.tries = 0
			set_task("chest")
			run.chest_loot_until = t + 2.6
			if t - cw.started < 11.5 then return true end
		elseif cw.channeling then
			cw.chan_end = cw.chan_end or t
			if t - cw.chan_end >= 0.45 then
				run.opened_chests[idx] = true
				run.chest_watch = nil
				run.chest_stick = nil
				run.chest_loot_until = t + 2.6
				run.next_pickup_scan = 0
				log("chest: channel finished", cname, idx)
				return false
			end
			set_task("chest")
			return true
		end
		if not cw.channeling and (cw.tries or 0) >= 6 and cw.arrived and t - cw.arrived > 3.5 then
			run.opened_chests = run.opened_chests or {}
			run.opened_chests[idx] = true
			run.chest_watch = nil
			run.chest_stick = nil
			log("chest: giving up (no channel after 6 tries)", cname, idx)
			return false
		end
		if cd <= 220 then cw.arrived = cw.arrived or t end
		local ally_ch = false
		if cd <= 420 then
			for _, u in ipairs(fight.heroes()) do
				if u ~= hero and Entity.IsAlive(u) and NPC.IsHero(u) and not NPC.IsIllusion(u) and Entity.IsSameTeam(hero, u) then
					if (Entity.GetAbsOrigin(u) - cpos):Length2D() <= 240 and NPC.IsChannellingAbility(u) then
						ally_ch = true
						break
					end
				end
			end
		end
		local arrive_lim = ally_ch and 6.0 or (is_quest and 3.8 or 2.6)
		if (cw.arrived and t - cw.arrived > arrive_lim) or (t - cw.started > 9.5) then
			run.opened_chests[idx] = true
			run.chest_watch = nil
			run.chest_stick = nil
			run.chest_loot_until = t + 2.0
			local mnames = {}
			for _, m in ipairs(NPC.GetModifiers(chest) or {}) do
				local mn = Modifier.GetName(m) or ""
				if mn ~= "" and #mnames < 4 then mnames[#mnames + 1] = mn end
			end
			log("chest: done/skip", cname, idx, #mnames > 0 and table.concat(mnames, ",") or "nomods")
			return false
		end
		if not plates.watch_approach(hero, chest, cname) then
			run.opened_chests[idx] = true
			run.chest_watch = nil
			run.chest_stick = nil
			return false
		end
		set_task("chest")
		run.chest_loot_until = t + 2.2
		local is_crate = (cname == "npc_dota_crate" or cname == "npc_dota_vase")
		local inv_s = Enum.ModifierState and Enum.ModifierState.MODIFIER_STATE_INVULNERABLE or 8
		local can_hit = (not Entity.IsSameTeam(hero, chest)) and not NPC.HasState(chest, inv_s)
		if is_crate and can_hit then
			if t >= (cw.wait_until or 0) then
				cw.wait_until = t + 0.75
				order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, chest)
			end
			return true
		end
		if t < (cw.wait_until or 0) and cd <= 420 then
			return true
		end
		if cd > 360 then
			if cd < (cw.best_d or math.huge) - 60 then cw.best_d, cw.started = cd, t end
			walk_to(cpos)
			return true
		end
		cw.tries = (cw.tries or 0) + 1
		local cspell = find_chest_spell()
		local can_spell = cspell ~= nil and Ability.IsCastable(cspell, NPC.GetMana(hero))
		local m = cw.tries % 3
		if can_spell and (cw.tries % 2 == 1) then
			Ability.CastTarget(cspell, chest, false, ext.enabled(), true, TAG)
			log("chest: cast interact", Ability.GetName(cspell) or "?", string.format("d=%.0f", cd))
			run.last_move = nil
			cw.wait_until = t + 0.85
		elseif m == 1 then
			run.last_move = nil
			order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_TARGET, chest, nil, nil, true)
			cw.wait_until = t + (cd > 200 and 1.3 or 0.65)
		elseif m == 2 then
			if not order_interact(chest) then
				order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, chest, nil, nil, true)
			end
			cw.wait_until = t + 0.65
		else
			run.last_move = nil
			order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, chest, nil, nil, true)
			cw.wait_until = t + 0.65
		end
		return true
	end

	if wants("OpenEliteChest") then
		local chest = pick_room_npc(function(name, n)
			return is_backstage_chest(name, n, true)
		end, 4200)
		if chest and open_chest_npc(chest, true) then return true end
	end
	if run.in_airlock and (now() - (run.airlock_at or now())) < 70 then
		if run.chest_watch then
			local ok_ce, ce = false, nil
			if Entity.Get then ok_ce, ce = pcall(Entity.Get, run.chest_watch.idx) end
			if not (ok_ce and ce and Entities.Contains(ce) and Entity.IsAlive(ce)) then
				run.opened_chests = run.opened_chests or {}
				run.opened_chests[run.chest_watch.idx] = true
				run.chest_watch = nil
				run.chest_stick = nil
				run.chest_loot_until = now() + 1.6
				run.next_pickup_scan = 0
			end
		end
		local _, r_al = plates.ally_info(hero)
		local bc_range = (#r_al >= 2) and 900 or 2600
		local t_bc = now()
		local bonus_chest = nil
		local stick_c = run.chest_stick
		if stick_c and t_bc < stick_c.until_t then
			local ok_e, e2 = pcall(Entity.Get, stick_c.idx)
			if ok_e and e2 and Entities.Contains(e2) and Entity.IsNPC(e2) and Entity.IsAlive(e2)
				and not (run.opened_chests and run.opened_chests[stick_c.idx])
				and is_backstage_chest(NPC.GetUnitName(e2), e2, false) then
				bonus_chest = e2
			else
				run.chest_stick = nil
			end
		end
		if not bonus_chest then
			bonus_chest = pick_room_npc(function(name, n)
				return is_backstage_chest(name, n, false)
			end, bc_range)
			if bonus_chest then run.chest_stick = {idx = Entity.GetIndex(bonus_chest), until_t = t_bc + 2.0} end
		end
		if bonus_chest and open_chest_npc(bonus_chest, false) then return true end
		local loot_r = (t_bc < (run.chest_loot_until or 0)) and 1600 or 750
		local early_drop, early_info = nearest_pickup(hero, loot_r, {fast = t_bc < (run.chest_loot_until or 0), check_path = true, include_physical = true})
		if early_drop and early_info and plates.approach_pickup(hero, early_drop, early_info, 3.6) then
			return true
		end
	end

	if wants("ClaimDoorPrize") then
		local npc = pick_room_npc(function(name)
			return name:find("door_prize", 1, true) ~= nil
		end, 4600)
		if npc and plates.watch_approach(hero, npc, "door_prize") then
			set_task("talk", "door prize"); talk_to(npc); return true
		end
	end
	local function is_event_npc(name)
		if not name or name == "" or name == SHOPKEEPER or name:find("door_prize", 1, true) then return false end
		if name:find(NPC_PREFIX, 1, true) == 1 then return true end
		if name:find("^npc_dota_dark_carnival_") then
			if name:find("shrine", 1, true) or name:find("chest", 1, true) or name:find("crate", 1, true)
				or name:find("vase", 1, true) or name:find("thinker", 1, true) or name:find("airlock", 1, true)
				or name:find("button", 1, true) or name:find("frog", 1, true) or name:find("broodmother", 1, true)
				or name:find("vip", 1, true) or name:find("prison", 1, true) or name:find("outpost", 1, true)
				or name:find("ringmaster_box", 1, true) or name:find("lamp", 1, true) or name:find("rope", 1, true)
				or name:find("tombstone", 1, true) then
				return false
			end
			for _, kw in ipairs({"event_npc", "scrappy", "crumpy", "souvenir", "scroll_dealer", "life_broker",
				"augment_smith", "augment_tuner", "egg_keeper", "egg", "ditto", "doozy", "tubby", "tonko",
				"zappy", "bashy", "splashy", "rubick", "ogre_magi"}) do
				if name:find(kw, 1, true) then return true end
			end
		end
		return false
	end
	local function approach_event_npc(npc)
		if not plates.watch_approach(hero, npc, NPC.GetUnitName(npc)) then return false end
		local idx = Entity.GetIndex(npc)
		local t = now()
		local w = run.talk_watch
		if not w or w.idx ~= idx then
			run.talk_watch = {idx = idx, since = t}
		elseif t - w.since > 11 then
			log("talk timeout", NPC.GetUnitName(npc), idx)
			run.talked[idx] = "timeout"
			run.talk_watch = nil
			return false
		end
		set_task("talk", NPC.GetUnitName(npc):gsub("^" .. NPC_PREFIX, ""):gsub("^npc_dota_dark_carnival_", ""))
		talk_to(npc)
		return true
	end
	if wants("TalkToEventNPC") then
		local npc = pick_room_npc(function(name, n)
			return is_event_npc(name) and not run.talked[Entity.GetIndex(n)]
		end, 4800)
		if not npc and now() - (run.last_dialog_end or -99) > 3.2 then
			run.talk_retries = run.talk_retries or {}
			local best, best_pri, best_d
			local hpos = Entity.GetAbsOrigin(hero)
			for _, n in ipairs(fight.world()) do
				if n ~= hero and Entity.IsAlive(n) and not Entity.IsDormant(n) and not plates.is_old_npc(n) then
					local name = NPC.GetUnitName(n)
					local idx = Entity.GetIndex(n)
					local tries = run.talk_retries[idx] or 0
					if is_event_npc(name) and tries < 3 then
						local o = Entity.GetAbsOrigin(n)
						local d = (o - hpos):Length2D()
						local banned = plates.is_bad_npc(n)
						local can_unban = banned and d <= 1400 and plates.point_visible(o) ~= false
						if (not banned or can_unban) and d <= 4400 and plates.near_path_ok(hpos, o, 220) then
							local st = run.talked[idx]
							local pri = (st == "walked" and 1) or (st == "dismiss" and 2) or (st == "timeout" and 3) or (banned and 5 or 4)
							if not best or pri < best_pri or (pri == best_pri and d < best_d) then
								best, best_pri, best_d = n, pri, d
							end
						end
					end
				end
			end
			if best then
				local bidx = Entity.GetIndex(best)
				run.talk_retries[bidx] = (run.talk_retries[bidx] or 0) + 1
				run.talked[bidx] = nil
				if run.bad_airlock_npcs then run.bad_airlock_npcs[bidx] = nil end
				log("talk retry", NPC.GetUnitName(best), run.talk_retries[bidx])
				npc = best
			end
		end
		if npc and approach_event_npc(npc) then return true end
	end
	local shop_retry = ext.shop_retry(hero)
	local chest_loot = run.chest_detour ~= nil and run.chest_detour == run.airlock_at and run.pickup_watch ~= nil and now() < (run.chest_loot_until or 0)
	if shop_retry and not chest_loot and now() - (run.shop_closed or -99) <= 4 then set_task("shop", "retry"); return true end
	if not chest_loot and (wants("GoShopping") or shop_retry) and now() - (run.shop_closed or -99) > 4 then
		run.shop_finishes = run.shop_finishes or {}
		local npc = pick_room_npc(function(name, n)
			local idx = Entity.GetIndex(n)
			return name == SHOPKEEPER and (run.shop_finishes[idx] or 0) == 0 and run.talked[idx] ~= "timeout"
		end, 4800)
		if not npc and run.in_airlock then
			local best_s, best_sd = nil, math.huge
			for _, n in ipairs(fight.world()) do
				if n ~= hero and Entity.IsAlive(n) and not Entity.IsDormant(n) then
					local nm = NPC.GetUnitName(n) or ""
					local idx = Entity.GetIndex(n)
					if nm == SHOPKEEPER and (run.shop_finishes[idx] or 0) == 0 and run.talked[idx] ~= "timeout" then
						local o = Entity.GetAbsOrigin(n)
						local d = (o - hpos_room):Length2D()
						local banned = plates.is_bad_npc(n)
						local vis_ok = plates.point_visible(o) ~= false
						if d <= 3600 and vis_ok and (not banned or d <= 1400)
							and plates.near_path_ok(hpos_room, o, 340) then
							if d < best_sd then best_s, best_sd = n, d end
						end
					end
				end
			end
			if best_s then
				local sidx = Entity.GetIndex(best_s)
				if run.old_npcs then run.old_npcs[sidx] = nil end
				if run.old_npc_pts then
					local so = Entity.GetAbsOrigin(best_s)
					for pi = #run.old_npc_pts, 1, -1 do
						local p = run.old_npc_pts[pi]
						if (so.x - p.x) ^ 2 + (so.y - p.y) ^ 2 <= 240 * 240 then
							table.remove(run.old_npc_pts, pi)
						end
					end
				end
				if run.bad_airlock_npcs then run.bad_airlock_npcs[sidx] = nil end
				log("shop: recovered active backstage shopkeeper", sidx, string.format("d=%.0f", best_sd))
				npc = best_s
			end
		end
		if npc and plates.watch_approach(hero, npc, "shopkeeper") then
			local idx = Entity.GetIndex(npc)
			local t = now()
			local w = run.talk_watch
			local hp = Entity.GetAbsOrigin(hero)
			local sd = (Entity.GetAbsOrigin(npc) - hp):Length2D()
			if not w or w.idx ~= idx then
				run.talk_watch = {idx = idx, since = t, best = sd, start = t, seen = t, px = hp.x, py = hp.y}
			else
				local gap = t - (w.seen or t)
				if gap > 0.5 then w.since, w.start = w.since + gap, (w.start or t) + gap end
				w.seen = t
				local moved = t < (run.talk_direct_until or 0) and run.talk_direct_npc == idx and ((hp.x - (w.px or hp.x)) ^ 2 + (hp.y - (w.py or hp.y)) ^ 2) > 22500
				if sd < (w.best or math.huge) - 120 or moved then
					w.best, w.since, w.px, w.py = math.min(sd, w.best or sd), t, hp.x, hp.y
				end
			end
			w = run.talk_watch
			if w.idx == idx and (t - w.since > 14 or t - (w.start or t) > 60) then
				log("shop talk timeout", idx, string.format("d=%.0f", sd))
				run.talked[idx] = "timeout"
				run.talk_watch = nil
				npc = nil
			end
			if npc then run.shop_click_at = now(); set_task("shop"); talk_to(npc); return true end
		elseif run.in_airlock and (now() - (run.airlock_at or now())) < 18 then
			if plates.explore_corridor(hero) then return true end
		end
	end
	if run.in_airlock and (now() - (run.airlock_at or now())) < 70 then
		local extra = pick_room_npc(function(name, n)
			local idx = Entity.GetIndex(n)
			return is_event_npc(name) and not run.talked[idx] and (run.visits[idx] or 0) == 0
		end, 4200)
		if extra and approach_event_npc(extra) then return true end
		if run.objectives.GoShopping == nil and now() - (run.shop_closed or -99) > 4 then
			run.shop_finishes = run.shop_finishes or {}
			local shop_npc = pick_room_npc(function(name, n)
				local idx = Entity.GetIndex(n)
				return name == SHOPKEEPER and not run.talked[idx] and (run.visits[idx] or 0) == 0 and (run.shop_finishes[idx] or 0) == 0
			end, 4200)
			if shop_npc and approach_event_npc(shop_npc) then
				run.shop_click_at = now()
				set_task("shop")
				return true
			end
		end
		local bdrop, binfo
		if not (NPC.HasModifier(hero, PLATE) or (phase_left() or 99) <= 15 or (run.objectives and run.objectives.StandOnPressurePlate == true)) then
			bdrop, binfo = nearest_pickup(hero, 2400, {fast = now() < (run.chest_loot_until or 0), check_path = true, safe_only = true, include_physical = true})
		end
		if bdrop and binfo and plates.approach_pickup(hero, bdrop, binfo, 4.2) then
			return true
		end
	end
	run.chest_watch = nil
	run.talk_watch = nil
	run.approach_watch = nil
	if run.in_airlock and os.clock() < (shared.orb_pump_hold_until or 0) and now() - (run.airlock_at or now()) < 120 then
		if NPC.IsRunning(hero) then order(ORDER.DOTA_UNIT_ORDER_STOP) end
		set_task("hold", "orb pump")
		return true
	end
	if wants("StandOnPressurePlate") or run.in_airlock then
		if stand_on_plate(hero) then return true end
	end
	if run.in_airlock and plates.explore_corridor(hero) then return true end
	return false
end

function plates.exit_window(left, travel, buf)
	if not left then return false end
	local window = math.min(35, math.max(12, travel + buf + 4))
	local h = run.hold
	if h then
		if h.prepare_at and left <= h.prepare_at then return true end
		h.prepare_at = left <= window and left or nil
	end
	return left <= window
end

function plates.exit_pressure(pos, units, dist, left, travel)
	if dist <= 490 or left > math.min(14, math.max(10, travel + 4)) or #units < 4 then return false end
	local n, w = 0, 0
	for _, u in ipairs(units) do
		if u.visible ~= false and not (u.decoy or u.attack_only or u.prio_destroy)
			and (u.hp or 1) > 0 and (u.x - pos.x) ^ 2 + (u.y - pos.y) ^ 2 <= 1050 ^ 2 then
			n, w = n + 1, w + math.max(1, u.weight or 1)
			if n >= 8 or (n >= 4 and w >= 9) then return true end
		end
	end
	return false
end

function plates.exit_deadline(left, travel, dist, hp, weight)
	if dist <= 490 or left > 22 then return false end
	return left <= travel + (hp < 0.44 and 4 or (weight >= 6 and 2.8 or 1.25))
end

function plates.gate_late(hero, pos, hold, left)
	if not hold or not left then return false end
	local d = (hold - pos):Length2D()
	return d > 170 and d <= 360 and left <= 1.3 + 1.25 * d / math.max(100, NPC.GetMoveSpeed(hero) or 300)
end

function plates.step_safe(pos, dest, hull)
	if not GridNav.IsTraversable(dest) or not plates.clear_line_wide(pos, dest, math.max(12, hull - 3)) then return false end
	if spot.active and spot.best and not spot.point_inside(dest.x, dest.y, 42) then return false end
	return not (shared.danger_at and (shared.danger_at(dest.x, dest.y) or 0) > 0)
end

function plates.lane_gap(pos, dest, near, hull)
	local dx, dy = dest.x - pos.x, dest.y - pos.y
	local len2 = dx * dx + dy * dy
	if len2 < 36 ^ 2 then return nil end
	local nearest = 360
	for _, u in ipairs(near) do
		local x, y = u.x - pos.x, u.y - pos.y
		local pad = hull + (u.hull or 24) + 4
		local proj = (dx * x + dy * y) / len2
		local f = math.max(0, math.min(1, proj))
		if proj > 0 and (x - dx * f) ^ 2 + (y - dy * f) ^ 2 < pad * pad then return nil end
		local gap = math.sqrt((x - dx) ^ 2 + (y - dy) ^ 2) - pad
		if gap < 10 then return nil end
		nearest = math.min(nearest, gap)
	end
	return nearest
end

function spot.point_hazard(x, y)
	return shared.danger_at and (shared.danger_at(x, y) or 0) * ((shared.dc_dodger_native_active == true) and 2.5 or 6) or 0
end

function plates.pressure_ring(pos, units)
	local close, press = {}, 0
	for _, u in ipairs(units) do
		local d2 = (u.x - pos.x) ^ 2 + (u.y - pos.y) ^ 2
		if d2 < (350 + (u.hull or 24)) ^ 2 and u.visible ~= false and not u.decoy then
			close[#close + 1] = u
			if not u.prio_destroy and not u.caster_boss and not (u.big and spot.is_boss_unit(u.name, u.npc))
				and d2 < (185 + (u.hull or 24)) ^ 2 and clear_line(pos, Vector(u.x, u.y, pos.z)) then
				press = press + 1
			end
		end
	end
	return close, press
end

function plates.breakout_lane(pos, dest, near, hull, can_phase)
	local dx, dy = dest.x - pos.x, dest.y - pos.y
	local len2 = dx * dx + dy * dy
	if len2 < 36 ^ 2 then return nil end
	local nearest, needs_phase = 360, false
	for _, u in ipairs(near) do
		local x, y = u.x - pos.x, u.y - pos.y
		local pad = hull + (u.hull or 24) + 4
		local proj = (dx * x + dy * y) / len2
		local f = math.max(0, math.min(1, proj))
		if proj > 0 and (x - dx * f) ^ 2 + (y - dy * f) ^ 2 < pad * pad then
			if not can_phase then return nil end
			needs_phase = true
		end
		local gap = math.sqrt((x - dx) ^ 2 + (y - dy) ^ 2) - pad
		if gap < 10 then return nil end
		nearest = math.min(nearest, gap)
	end
	return nearest, needs_phase
end

function plates.breakout_safe(hero, pos, dest, hull, t)
	if not plates.clear_line_wide(pos, dest, math.max(12, hull - 3))
		or not walkable(dest.x, dest.y, pos.z, pos.x, pos.y, t) then return false end
	if spot.active and spot.best and ui.spotlight and ui.spotlight:Get()
		and not spot.point_inside(dest.x, dest.y, 42) then return false end
	if shared.dc_dodger_native_active and run._dodger then
		local dd = run._dodger
		if dd.breakout_clear then return dd.breakout_clear(hero, dest, run._dctx) end
	end
	return spot.point_hazard(dest.x, dest.y) < 0.8
end

function plates.breakout_step(hero, pos, near, t, goal, press)
	local ms = Enum.ModifierState
	local phased = (ms.MODIFIER_STATE_NO_UNIT_COLLISION and NPC.HasState(hero, ms.MODIFIER_STATE_NO_UNIT_COLLISION))
		or NPC.HasModifier(hero, "modifier_item_phase_boots_active") or NPC.HasModifier(hero, "modifier_item_spider_legs_active")
		or (fight.has_relic and fight.has_relic(hero, "spectral_prowlers"))
	local hull = NPC.GetHullRadius(hero) or 24
	local jam = run.body_jam
	if jam and (jam.room ~= run.encounter or t < jam.at or t > jam.expires or phased
		or (pos - jam.pos):Length2D() >= 38 or (press and press < 2)) then
		run.body_jam, jam = nil, nil
	end
	local pinned = jam ~= nil and t - jam.at >= 0.32 and t < jam.at + 0.97
	if jam and t >= jam.at + 0.97 then
		jam.avoid = jam.dir
		jam.at, jam.pos = t, pos
	end
	local old = run.breakout
	if old and (t >= old.until_t or (old.t and t < old.t) or old.room ~= run.encounter) then
		run.breakout, old = nil, nil
	end
	local peel = run.peel
	if not pinned and not old and peel and peel.pos and peel.room == run.encounter and t >= peel.at and t < peel.until_t
		and run.last_move and run.last_move.pos == peel.dest and (peel.dest - pos):Length2D() > 78
		and (t - peel.at < 0.24 or (NPC.IsRunning(hero) and (peel.pos - pos):Length2D() > 24))
		and plates.breakout_lane(pos, peel.dest, near, hull, phased) and plates.breakout_safe(hero, pos, peel.dest, hull, t) then
		set_task("evade")
		shared.kiting_until = t + 0.28
		return true
	end
	if old and old.wait and not phased and t < old.wait then return true end
	local function send(dest)
		set_task("breakout")
		if order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, dest) == false then return false end
		if not phased and press and press >= 2 then
			jam = jam or {pos = pos, at = t, room = run.encounter}
			jam.dir, jam.expires = math.atan(dest.y - pos.y, dest.x - pos.x), t + 1.25
			run.body_jam = jam
		end
		run.breakout = {pos = pos, dest = dest, t = t, until_t = t + 0.65, room = run.encounter}
		run.peel = nil
		run.flee_lock, run.mv, run.spot, run.swing = nil, nil, nil, nil
		if run.anim and t < run.anim.t + run.anim.point then run.anim, run.last_shot = nil, nil end
		run.last_move = {pos = dest, attack = false, sent_t = t, until_t = t + 0.65}
		shared.kiting_until = t + 0.35
		return true
	end
	local avoid = (old and old.avoid) or (jam and jam.avoid)
	if old and old.dest then
		local stuck = t - old.t > 0.26 and fight.dist(pos.x, pos.y, old.pos.x, old.pos.y) < 26
		if not pinned and not stuck and plates.breakout_lane(pos, old.dest, near, hull, phased)
			and plates.breakout_safe(hero, pos, old.dest, hull, t) then
			set_task("breakout")
			if t - old.t < 0.26 or NPC.IsRunning(hero) then return true end
			return send(old.dest)
		end
		if stuck then
			avoid = math.atan(old.dest.y - pos.y, old.dest.x - pos.x)
			old = {avoid = avoid, until_t = t + 0.40, room = run.encounter}
		end
	end
	run.breakout = avoid and old or nil
	local try_phase = not phased and ui.items:Get() and t >= (run.phase_retry_at or 0)
		and not (ms.MODIFIER_STATE_MUTED and NPC.HasState(hero, ms.MODIFIER_STATE_MUTED))
		and (NPC.GetItem(hero, "item_phase_boots", false) or NPC.GetItem(hero, "item_spider_legs", false)) ~= nil
	if pinned and not try_phase then return false, true end
	local candidates = {}
	local goal_d = goal and fight.dist(goal.x, goal.y, pos.x, pos.y) or 0
	local heading = peel and peel.pos and peel.room == run.encounter and t >= peel.at and t < peel.until_t
		and math.atan(peel.dest.y - peel.pos.y, peel.dest.x - peel.pos.x)
	for j = 0, 23 do
		local a = j * math.pi / 12
		local ux, uy = math.cos(a), math.sin(a)
		if not avoid or math.cos(a - avoid) < 0.87 then
			for dist = 275, 155, -120 do
				local dest = Vector(pos.x + ux * dist, pos.y + uy * dist, pos.z)
				local gap, needs_phase = plates.breakout_lane(pos, dest, near, hull, phased or try_phase)
				if gap and plates.grid_ok(dest.x, dest.y, pos.z) then
					local score = gap + dist * 0.16
					if goal_d > 160 then score = score + (goal_d - fight.dist(goal.x, goal.y, dest.x, dest.y)) * 0.68 end
					if heading then score = score + math.cos(a - heading) * 86 end
					if not plates.grid_ok(dest.x + ux * 100, dest.y + uy * 100, pos.z) then score = score - 100 end
					candidates[#candidates + 1] = {dest = dest, score = score, requires_item = needs_phase and not phased}
				end
			end
		end
	end
	table.sort(candidates, function(a, b) return a.score > b.score end)
	for _, c in ipairs(candidates) do
		if not pinned and not c.requires_item and plates.breakout_safe(hero, pos, c.dest, hull, t) then return send(c.dest) end
	end
	if try_phase then
		for _, name in ipairs({"item_phase_boots", "item_spider_legs"}) do
			local item = NPC.GetItem(hero, name, false)
			if item and ext.in_main_slots(hero, item) and Ability.IsCastable(item, NPC.GetMana(hero) or 0)
				and not fight.item_buff_active(hero, item) then
				local opens = false
				for _, c in ipairs(candidates) do
					if c.requires_item and plates.breakout_safe(hero, pos, c.dest, hull, t) then opens = true break end
				end
				if not opens then return false, pinned end
				local accepted = Ability.CastNoTarget(item, false, ext.enabled(), true, TAG)
				run.phase_retry_at = t + 0.65
				if accepted ~= false then
					run.body_jam = nil
					run.breakout = {wait = t + 0.15, until_t = t + 0.2, room = run.encounter}
					run.last_move, run.flee_lock = nil, nil
					set_task("breakout")
					return true
				end
			end
		end
	end
	return false, pinned
end

function plates.make_gap(hero, pos, near, t, range, ready, swinging)
	if shared.dc_dodger_pending or t < (shared.dodge_until or 0) or NPC.IsStunned(hero)
		or spot.point_hazard(pos.x, pos.y) >= 0.8
		or (shared.danger_at and (shared.danger_at(pos.x, pos.y) or 0) >= 0.8) then return false end
	if fight.busy(hero) or swinging then return true end
	if fight_step(hero, near, true, true, {trapped = true, no_dash = true, max_cp = 0.35}) then
		run.breakout = nil
		set_task("fight", "breakout_cast")
		return true
	end
	if not ready or NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_DISARMED) then return false end
	local victim
	local reach = math.min(240, range - 6)
	for _, u in ipairs(near) do
		if u.npc and u.visible ~= false and not u.decoy and not u.prio_destroy and not u.attack_only
			and (u.hp or 0) > 0 and Entity.IsAlive(u.npc) and (u.x - pos.x) ^ 2 + (u.y - pos.y) ^ 2 <= reach ^ 2
			and clear_line(pos, Vector(u.x, u.y, pos.z)) and (not victim or u.hp < victim.hp) then victim = u end
	end
	if not victim or order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, victim.npc) == false then return false end
	run.swing = {target = victim.npc, t = t, in_range = true, release = t + 0.12 + face_time(hero, victim.npc) + attack_point(hero) + 0.05}
	run.last_shot = t
	run.breakout = nil
	set_task("fight", "breakout_hit")
	return true
end

function plates.combat_move_active(hero, last, dest, t)
	if not (last and last.pos and last.attack == false and t < (last.until_t or 0)
		and (last.pos - dest):Length2D() < 60) then return false end
	local same = not last.stamped or (last.task == run.task and last.room == run.encounter
		and (last.sent_t or 0) >= (shared.dodge_until or -1) and (last.sent_t or 0) >= (run.hazard_hold or -1))
	if not same then return false end
	return NPC.IsRunning(hero) or (last.sent_t ~= nil and t >= last.sent_t and t - last.sent_t < 0.24)
end

function plates.exit_unjam(hero, pos, units, goal, t)
	local watch = run.exit_jam
	if not watch or watch.room ~= run.encounter or t < watch.last or t - watch.last > 0.65
		or (watch.pos - pos):Length2D() > 62 then
		run.exit_jam = {room = run.encounter, since = t, last = t, pos = pos}
		return false
	end
	watch.last = t
	if t - watch.since < 0.40 or t < (watch.next_try or 0) or NPC.IsStunned(hero)
		or NPC.IsChannellingAbility(hero) or shared.dc_spotlight_active or shared.dc_dodger_pending then return false end
	local close = {}
	for _, u in ipairs(units) do
		if u.visible ~= false and not (u.decoy or u.attack_only) and (u.hp or 1) > 0
			and (pos.x - u.x) ^ 2 + (pos.y - u.y) ^ 2 <= 290 ^ 2 then close[#close + 1] = u end
	end
	if #close < 2 then return false end
	watch.next_try = t + 0.38
	if plates.breakout_step(hero, pos, close, t, goal, #close) then
		run.last_move, run.walk_direct, run.walk_detour, run.path = nil, nil, nil, nil
		watch.since = t
		return true
	end
	return false
end

function plates.defend_exit(hero, units, hold, left, distance, speed, pull, open)
	if open or #units == 0 or distance > 360 or pull < 1.15 then return false end
	if distance > 170 and left <= 1.3 + 1.25 * distance / speed then return false end
	return combat_step(hero, units, nil, pull, hold, nil, false, left)
end

function plates.exit_lane_step(hero, pos, units, goal, t, hp, slack)
	if not goal or #units < 4 or (hp > 0.85 and #units < 7) or slack < 0.7
		or shared.dc_dodger_pending or spot.active or shared.dc_spotlight_active
		or t < (shared.dodge_until or 0) or t < (shared.cog_until or 0) or hero_restricted(hero) or NPC.IsStunned(hero)
		or NPC.IsChannellingAbility(hero) then return false end
	local dx, dy = goal.x - pos.x, goal.y - pos.y
	local d = math.sqrt(dx * dx + dy * dy)
	if d < 225 then return false end
	local hull = NPC.GetHullRadius(hero) or 24
	local act = run.exit_side
	if act and act.room == run.encounter and t >= act.at and t - act.at < 0.38
		and (act.dest - pos):Length2D() > 75 and (t - act.at < 0.18 or (act.pos - pos):Length2D() >= 20)
		and (act.dest - goal):Length2D() < d + 10 and plates.step_safe(pos, act.dest, hull) then return true end
	local near = {}
	for _, u in ipairs(units) do
		if u.visible ~= false and not (u.decoy or u.attack_only or u.prio_destroy)
			and (u.hp or 1) > 0 and (pos.x - u.x) ^ 2 + (pos.y - u.y) ^ 2 <= 550 ^ 2 then
			near[#near + 1] = u
		end
	end
	if #near < 4 then return false end
	local step = math.min(315, d)
	local dt = math.min(0.52, step / math.max(200, NPC.GetMoveSpeed(hero) or 300))
	local function risk(dest)
		local s = 0
		for _, u in ipairs(near) do
			local gap = math.min(fight.dist(u.x + (u.vx or 0) * dt, u.y + (u.vy or 0) * dt, dest.x, dest.y), fight.dist(u.x, u.y, dest.x, dest.y))
			if gap < 270 then s = s + (270 - gap) * (u.ranged and 0.28 or 1) end
			if gap < hull + (u.hull or 24) + 15 then s = s + 360 end
		end
		return s
	end
	local straight = Vector(pos.x + dx / d * step, pos.y + dy / d * step, pos.z)
	local risk0 = risk(straight)
	local open = plates.lane_gap(pos, straight, near, hull)
	if risk0 < 190 and open and hp >= 0.43 then return false end
	local sign = act and act.room == run.encounter and t >= act.at and t - act.at < 0.7 and act.side or 1
	local best, side, score
	if hp < 0.43 and open and risk0 < 260 and plates.step_safe(pos, straight, hull) then best, side, score = straight, sign, 0 end
	local heading = math.atan(dy, dx)
	local wide = slack > 1.3 and 1.12 or 0.74
	for _, off in ipairs({0.36, 0.70, wide}) do
		for _, dir in ipairs({sign, -sign}) do
			local a = heading + dir * off
			local dest = Vector(pos.x + step * math.cos(a), pos.y + step * math.sin(a), pos.z)
			local progress = d - (dest - goal):Length2D()
			if progress >= 45 and plates.lane_gap(pos, dest, near, hull) then
				local better = risk0 - risk(dest) - (step - progress) * 0.45
				if better > 100 and (not score or better > score) and plates.step_safe(pos, dest, hull) then
					best, side, score = dest, dir, better
				end
			end
		end
	end
	if not best then return false end
	if order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, best) == false then return false end
	run.exit_side = {dest = best, pos = pos, room = run.encounter, side = side, at = t}
	run.last_move = {pos = best, attack = false, until_t = t + 0.38}
	run.spot, run.mv, run.walk_direct, run.walk_detour = nil, nil, nil, nil
	set_task("to_exit", "pack")
	return true
end

function plates.exit_late(hero, pos, hold, units, dist, left, travel, hp, cw, t)
	local h = run.hold
	if not h or not hold then return false end
	local ap = h.crowd_approach
	if ap and (t < ap or t - ap > 1.3 or left > 14 or dist <= 490) then h.crowd_approach = nil end
	if plates.exit_pressure(pos, units, dist, left, travel) then h.crowd_approach = t end
	local late = plates.exit_deadline(left, travel, dist, hp, cw)
	if not late and not (h.crowd_approach and not stalled(pos, hold, 1.1)) then return false end
	set_task("to_exit", late and "deadline" or "pack")
	local via = waypoint(pos, hold) or hold
	shared.goal = {x = via.x, y = via.y, until_t = t + 0.65}
	if late and ui.fight:Get() and cw >= 2 and plates.exit_unjam(hero, pos, units, via, t) then return true end
	walk_to(hold, false)
	return true
end

function plates.crowded_route(pos, units, goal, hp)
	if hp > 0.42 or not goal then return false end
	local gx, gy = goal.x - pos.x, goal.y - pos.y
	local len = math.sqrt(gx * gx + gy * gy)
	if len < 96 then return false end
	local dx, dy = gx / len, gy / len
	local n = 0
	for _, u in ipairs(units) do
		if u.visible ~= false and not (u.decoy or u.prio_destroy) then
			local x, y = u.x - pos.x + (u.vx or 0) * 0.32, u.y - pos.y + (u.vy or 0) * 0.32
			local fwd = x * dx + y * dy
			if fwd > 0 and fwd < math.min(660, len + 165) and math.abs(x * dy - y * dx) < 232 then
				n = n + (u.big and 2 or 1)
				if n >= (hp < 0.24 and 2 or 3) then return true end
			end
		end
	end
	return false
end

function plates.evade_at_gate(hero, pos, units, hold, left, dist, speed, hp, t)
	if not hold or left <= 0.40 or left > 12 or dist > 850 or hp > 0.48 or #units == 0
		or hero_restricted(hero) or spot.active or shared.dc_spotlight_active or shared.dc_dodger_pending
		or t < (shared.dodge_until or 0) or run.backstage_since then return false end
	local hull = NPC.GetHullRadius(hero) or 24
	local prev = run.peel
	if prev and (prev.room ~= run.encounter or t < prev.at or t >= prev.until_t) then run.peel, prev = nil, nil end
	if prev and (prev.dest - pos):Length2D() > 60 and plates.step_safe(pos, prev.dest, hull) then
		set_task("evade")
		move_to(prev.dest, false)
		return true
	end
	local dx, dy = hold.x - pos.x, hold.y - pos.y
	local len = math.max(1, math.sqrt(dx * dx + dy * dy))
	local threats, pressing = {}, plates.crowded_route(pos, units, hold, hp)
	for _, u in ipairs(units) do
		if u.visible ~= false and not (u.decoy or u.prio_destroy or u.attack_only) and (u.hp or 1) > 0
			and u.npc and Entities.Contains(u.npc) and Entity.IsAlive(u.npc) and not NPC.IsRanged(u.npc) and not NPC.IsStunned(u.npc) then
			local reach = math.min(480, math.max(145, NPC.GetAttackRange(u.npc) or 0) + hull + (u.hull or 24))
			local r = reach + (hp < 0.24 and 145 or 97)
			local x, y = u.x - pos.x + (u.vx or 0) * 0.38, u.y - pos.y + (u.vy or 0) * 0.38
			local f = math.max(0, math.min(1, (dx * x + dy * y) / (len * len), 390 / len))
			if (x - dx * f) ^ 2 + (y - dy * f) ^ 2 < r * r or (u.x - pos.x) ^ 2 + (u.y - pos.y) ^ 2 < (reach + 30) ^ 2 then pressing = true end
			threats[#threats + 1] = {x = u.x, y = u.y, r = reach}
		end
	end
	if not pressing or #threats == 0 then return false end
	local function cost(p)
		local c = (p - hold):Length2D() * 0.15
		for _, th in ipairs(threats) do
			local gap = fight.dist(p.x, p.y, th.x, th.y) - th.r
			if gap < 140 then c = c + (140 - gap) * 2 end
		end
		return c
	end
	local ux, uy = dx / len, dy / len
	local stay = cost(pos)
	local best, best_c
	for _, side in ipairs({1, -1}) do
		for _, fwd in ipairs({0.45, 0, -0.35}) do
			local ex, ey = -uy * side + ux * fwd, ux * side + uy * fwd
			local el = math.max(0.01, math.sqrt(ex * ex + ey * ey))
			local p = Vector(pos.x + ex / el * 260, pos.y + ey / el * 260, pos.z)
			if (p - hold):Length2D() / math.max(100, speed) + 0.6 < left and plates.step_safe(pos, p, hull) then
				local c = cost(p)
				if c < stay - 40 and (not best_c or c < best_c) then best, best_c = p, c end
			end
		end
	end
	if not best then return false end
	run.peel = {dest = best, pos = pos, at = t, until_t = t + 0.71, room = run.encounter}
	set_task("evade")
	move_to(best, false)
	return true
end

function plates.door_intercept(hero, pos, anchor, units, left, t)
	if NPC.IsRanged(hero) or left <= 2 or hero_restricted(hero) or NPC.IsStunned(hero) or spot.active
		or shared.dc_spotlight_active or shared.dc_dodger_pending or t < (shared.dodge_until or 0)
		or t < (shared.kiting_until or 0) then return false end
	local speed = math.max(100, NPC.GetMoveSpeed(hero) or 300)
	local reach = NPC.GetAttackRange(hero) or 150
	local hull = NPC.GetHullRadius(hero) or 24
	local best, cost
	for _, u in ipairs(units) do
		if u.npc and u.visible ~= false and not u.decoy and (u.hp or 0) > 0 then
			local dx, dy = u.x - pos.x, u.y - pos.y
			local d = math.max(1, math.sqrt(dx * dx + dy * dy))
			local walk = d - math.max(60, reach + (u.hull or 24) - 16)
			if walk <= 0 then return false end
			if walk <= 300 and Entities.Contains(u.npc) and Entity.IsAlive(u.npc) and not Entity.IsDormant(u.npc) then
				local p = Vector(pos.x + dx * walk / d, pos.y + dy * walk / d, pos.z)
				local back = (p - anchor):Length2D()
				local score = walk + 0.25 * back
				if back <= 320 and (not cost or score < cost) and left > 1.8 + (walk + 1.25 * back) / speed
					and clear_line(p, anchor) and clear_line(pos, Vector(u.x, u.y, pos.z)) and plates.step_safe(pos, p, hull) then
					best, cost = p, score
				end
			end
		end
	end
	if not best then return false end
	set_task("approach", "door")
	move_to(best, false)
	return true
end

function plates.wave_search(hero, pos, exit)
	local start = run.stage_start_pos or run.safe
	local dest
	if start and exit and (exit - start):Length2D() > 900 then
		dest = spot.snap_walkable(Vector((start.x + exit.x) * 0.5, (start.y + exit.y) * 0.5, pos.z), 360)
	end
	if not dest then dest = spot.arena_center(hero, pos) end
	if dest and (not exit or (dest - exit):Length2D() > 450) and (dest - pos):Length2D() > 220 then
		set_task("hunt")
		walk_to(dest, false)
	else
		set_task("hunt", "wave")
	end
	return true
end

function plates.recheck_escape(hero, hx, hy, t)
	local mv = run.mv
	if not (mv and mv.escape and t >= mv.t + 0.27 and t < mv.t + 0.85) or NPC.IsStunned(hero) or hero_restricted(hero) then return false end
	if (hx - mv.x) ^ 2 + (hy - mv.y) ^ 2 >= 23 ^ 2 then return false end
	local dirs = {}
	for _, d in ipairs(run.stuck_dirs or {}) do
		if t < d.until_t and #dirs < 6 then dirs[#dirs + 1] = d end
	end
	dirs[#dirs + 1] = {a = mv.a, until_t = t + 1.05, penalty = 18}
	run.stuck_dirs = dirs
	run.flee_lock, run.mv, run.last_move, run.spot = nil, nil, nil, nil
	return true
end

function spot.cog_first(u)
	return u ~= nil and (u.name == "npc_dota_boss_cogliacci" or u.name == "npc_dota_practice_cogliacci")
end

function spot.cog_locked(w, npc, t)
	if not npc or not Entities.Contains(npc) then return true end
	local inv_s = Enum.ModifierState and Enum.ModifierState.MODIFIER_STATE_INVULNERABLE or 8
	if NPC.HasState(npc, inv_s) or NPC.HasModifier(npc, "modifier_dark_carnival_cogliacci_borrowed_time_fx")
		or NPC.HasModifier(npc, "modifier_dark_carnival_boss_cinematic_actor") then return true end
	return w ~= nil and t >= w.at and t - w.at < 1.5
end

function spot.transition_wait(hero, t, boss)
	local inv_s = Enum.ModifierState and Enum.ModifierState.MODIFIER_STATE_INVULNERABLE or 8
	local w = run.final_transition
	if not w and boss and Entities.Contains(boss) and run.encounter == "combat_15_cogliacci"
		and spot.cog_first({name = NPC.GetUnitName(boss)})
		and (Entity.GetHealth(boss) == 1 or (NPC.HasState(boss, inv_s)
			and NPC.HasModifier(boss, "modifier_dark_carnival_cogliacci_borrowed_time_fx"))) then
		w = {room = run.encounter, at = t, npc = boss, pos = Entity.GetAbsOrigin(boss)}
		run.final_transition = w
	end
	if not w then return false end
	if w.room ~= run.encounter or t < w.at or t - w.at > 36 or run.in_airlock or run.backstage_open then
		run.final_transition = nil
		return false
	end
	if w.npc and Entities.Contains(w.npc) and Entity.IsAlive(w.npc) and not Entity.IsDormant(w.npc)
		and Entity.GetHealth(w.npc) > 1 and not NPC.HasState(w.npc, inv_s) then
		run.final_transition = nil
		return false
	end
	if w.npc and Entities.Contains(w.npc) and Entity.IsAlive(w.npc) and not Entity.IsDormant(w.npc)
		and Entity.GetHealth(w.npc) == 1 and not spot.cog_locked(w, w.npc, t) then
		return false
	end
	return w.pos ~= nil and (Entity.GetAbsOrigin(hero) - w.pos):Length2D() < 1400
end

function spot.phase_targets(units, t)
	if run.encounter ~= "combat_15_cogliacci" then return units end
	local rest
	for i, u in ipairs(units) do
		if spot.cog_first(u) and not u.decoy and u.visible ~= false
			and (u.hp == 1 or (u.npc and Entities.Contains(u.npc) and Entity.GetHealth(u.npc) == 1)) then
			if not run.final_transition or run.final_transition.npc ~= u.npc then
				run.final_transition = {at = t, room = run.encounter, npc = u.npc, pos = Vector(u.x, u.y, u.z or 0)}
			end
			if spot.cog_locked(run.final_transition, u.npc, t) then
				if not rest then
					rest = {}
					for j = 1, i - 1 do rest[j] = units[j] end
				end
			elseif rest then
				rest[#rest + 1] = u
			end
		else
			if spot.cog_first(u) and not u.decoy and u.visible ~= false and (u.hp or 0) > 1 then run.final_transition = nil end
			if rest then rest[#rest + 1] = u end
		end
	end
	return rest or units
end

function spot.follow_cog(hero, boss, inv, units, pos, t)
	if not boss or not Entities.Contains(boss) or not Entity.IsAlive(boss) or Entity.IsDormant(boss)
		or not spot.cog_first({name = NPC.GetUnitName(boss)}) or Entity.GetHealth(boss) <= 1
		or run.in_airlock or run.backstage_open or spot.active or shared.dc_spotlight_active or shared.dc_dodger_pending
		or t < (shared.dodge_until or 0) or t < (shared.cog_until or 0) or hp_frac(hero) < 0.42 or hero_restricted(hero)
		or NPC.HasModifier(boss, "modifier_dark_carnival_boss_intro")
		or NPC.HasModifier(boss, "modifier_dark_carnival_boss_cinematic_actor")
		or NPC.HasModifier(boss, "modifier_dark_carnival_cogliacci_borrowed_time_fx") then
		run.cog_chase = nil
		return false
	end
	local riding = NPC.HasModifier(boss, "modifier_dark_carnival_cogliacci_unicycle_move")
	local p = Entity.GetAbsOrigin(boss)
	local d = p and (p - pos):Length2D() or 0
	local range = NPC.GetAttackRange(hero) or 150
	if not (inv or riding) or not p or d > 3300 or d < math.max(440, range) then
		run.cog_chase = nil
		return false
	end
	local nearby = 0
	for _, u in ipairs(units) do
		if u.npc ~= boss and u.visible ~= false and (u.hp or 0) > 0 then
			local nm = u.name or ""
			local d2 = (u.x - pos.x) ^ 2 + (u.y - pos.y) ^ 2
			if u.prio_destroy or (nm == "npc_dota_cogliacci_box_clown" and NPC.IsRanged(hero) and d2 <= 520 ^ 2)
				or (nm == "npc_dota_cogliacci_summon_box" and d2 <= 1200 ^ 2 and u.npc and Entities.Contains(u.npc)
					and NPC.HasModifier(u.npc, "modifier_dark_carnival_cogliacci_respawn_box")) then
				run.cog_chase = nil
				return false
			end
			if not u.decoy and d2 < 345 ^ 2 then nearby = nearby + 1 end
		end
	end
	if nearby >= 2 or (nearby > 0 and hp_frac(hero) < 0.64) then return false end
	local w = run.cog_chase
	if not w or w.npc ~= boss or w.room ~= run.encounter or t < w.at or t - w.at > 0.62 then
		w = {npc = boss, room = run.encounter, at = t, sx = p.x, sy = p.y, vx = 0, vy = 0}
		run.cog_chase = w
	end
	if t - w.at >= 0.075 then
		local dt = t - w.at
		local vx, vy = (p.x - w.sx) / dt, (p.y - w.sy) / dt
		if vx * vx + vy * vy > 2000 ^ 2 then vx, vy = 0, 0 end
		w.at, w.sx, w.sy, w.vx, w.vy = t, p.x, p.y, vx, vy
	end
	local stop = math.max(370, range - 65)
	local lead = math.min(0.28, math.max(0, d - stop) / 1350)
	local ux, uy = (p.x - pos.x) / d, (p.y - pos.y) / d
	local fwd = math.max(65, d - stop + (ux * w.vx + uy * w.vy) * lead)
	local dest = Vector(pos.x + ux * fwd, pos.y + uy * fwd, pos.z)
	if shared.danger_at then
		for i = 1, 6 do
			if (shared.danger_at(pos.x + (dest.x - pos.x) * i / 6, pos.y + (dest.y - pos.y) * i / 6) or 0) > 0 then
				run.cog_chase = nil
				return false
			end
		end
	end
	set_task("approach", "cogliacci")
	if clear_line(pos, dest) and plates.clear_line_wide(pos, dest, 20) then move_to(dest, false) else walk_to(dest, false) end
	return true
end

function plates.door_boost(hero, pos, goal, dist, t)
	if t < (run.door_boost_at or 0) or t < (run.next_order or 0) or PILOT.yielding(t) then return false end
	if dist < 320 or dist > 1600 or NPC.IsStunned(hero) or NPC.IsChannellingAbility(hero) then return false end
	run.door_boost_at = t + 0.35
	local mana = NPC.GetMana(hero) or 0
	local function used(ab)
		run.door_boost_at = t + 1
		run.next_order = t + 0.1 + fight.cast_delay(ab, 0)
		log("door mobility", Ability.GetName(ab))
		set_task("backstage")
		return true
	end
	if ui.items:Get() and not NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_MUTED) then
		local dest = plates.door_through_pt(hero, goal, 0)
		local d = (dest - pos):Length2D()
		if d < 1150 and d > 300 and #fight.enemies(hero, dest, 360) == 0
			and not (shared.danger_at and (shared.danger_at(dest.x, dest.y) or 0) > 0) then
			for _, nm in ipairs({"item_blink", "item_overwhelming_blink", "item_swift_blink", "item_arcane_blink"}) do
				local ab = NPC.GetItem(hero, nm, true)
				if ab and Entities.Contains(ab) and Ability.IsCastable(ab, mana) and d <= (Ability.GetCastRange(ab) or 0) then
					Ability.CastPosition(ab, dest, false, ext.enabled(), true, TAG)
					fight.note_blink(hero, dest.x, dest.y)
					return used(ab)
				end
			end
		end
		for _, nm in ipairs({"item_phase_boots", "item_dc_boots_of_bearing", "item_boots_of_bearing", "item_ancient_janggo", "item_dc_mistwoods_striders", "item_spider_legs"}) do
			local ab = NPC.GetItem(hero, nm, true)
			if ab and Entities.Contains(ab) and not Ability.IsPassive(ab) and Ability.IsCastable(ab, mana) then
				Ability.CastNoTarget(ab, false, ext.enabled(), true, TAG)
				return used(ab)
			end
		end
	end
	if ui.fight:Get() and dist > 550 and not NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_SILENCED) then
		for _, nm in ipairs({"weaver_shukuchi", "windrunner_windrun", "dark_seer_surge"}) do
			local ab = NPC.GetAbility(hero, nm)
			if ab and Entities.Contains(ab) and not Ability.IsHidden(ab) and spell_user_enabled(ab) and Ability.IsCastable(ab, mana) then
				if nm == "dark_seer_surge" then Ability.CastTarget(ab, hero, false, ext.enabled(), true, TAG)
				else Ability.CastNoTarget(ab, false, ext.enabled(), true, TAG) end
				return used(ab)
			end
		end
	end
	return false
end

function plates.escort_live(hero)
	if carrying_crystal(hero) then return true end
	local v = run.escort_vip
	if not v or not Entities.Contains(v) or not Entity.IsAlive(v) then return false end
	if now() - (run.escort_since or 0) >= 90 then return false end
	return (Entity.GetAbsOrigin(v) - Entity.GetAbsOrigin(hero)):Length2D() <= 900
end

local function stage_step(hero)
	local pos = Entity.GetAbsOrigin(hero)
	if not run.safe then run.safe = pos end
	local ch_foes = ui.fight:Get() and fight.enemies(hero, pos, 520) or {}
	if __hero_channel_like(hero)
		and (not run.channel_wait or optional_safe(hero)) and not spot.active and not backstage_open() and hp_frac(hero) >= 0.24 and #ch_foes < 6 then
		set_task("optional", "channel")
		return true
	end
	if ui.fight:Get() and wants("DefeatBoss") then
		run.survive_boss = boss_out_of_reach(hero)
	else
		run.boss_samples, run.boss_hopeless, run.survive_boss = nil, nil, false
	end
	if ui.sideshows:Get() then
		local skind = side.detect_kind(hero)
		if skind then
			local ok_ss, res_ss = pcall(sideshow_step, hero, skind)
			if not ok_ss then
				log("sideshow error", skind, tostring(res_ss))
			elseif res_ss then
				return true
			end
		end
	end
	local bonus_done_early = run.brawl_done or side.brawl_done or side.mbox_done or side.cannon_done or side.globe_done or side.uni_done or side.rope_done
	local holdout_wait = NPC.HasModifier(hero, "modifier_dark_carnival_holdout_waiting")
	local holdout_wave_live = (run.objectives.StandOnPressurePlate == true)
		and (wants("Survive") or (phase_left() ~= nil) or (#fight.enemies(hero, pos, 2800) > 0))
	local on_stage_plate = (not holdout_wave_live)
		and (wants("StandOnPressurePlate") or (holdout_wait and NPC.HasModifier(hero, PLATE))
			or (run.objectives.StandOnPressurePlate == true and NPC.HasModifier(hero, PLATE) and not wants("Survive") and phase_left() == nil))
	if ui.objectives:Get() and on_stage_plate and not backstage_open() and not bonus_done_early then
		local near_e = ui.fight:Get() and fight.enemies(hero, pos, 600) or {}
		if #near_e == 0 then
			if sready.holdout_plate_step(hero) then return true end
			if wants("StandOnPressurePlate") then
				if stand_on_plate(hero) then return true end
				local _, rp_st, tc_st = plates.ally_info(hero)
				local anc_st = (rp_st[1] and rp_st[1].pos) or tc_st
				if sready.step(hero, "plate", anc_st, {rect_ok = true, quad_ok = true}) then return true end
				local fwd = hint_spot(hero) or run.arrow or exit_spot(hero, true) or spot.arena_center(hero, pos)
				if fwd and (fwd - pos):Length2D() > 260 then
					set_task("plate_go")
					walk_to(fwd, false)
					return true
				end
			elseif NPC.HasModifier(hero, PLATE) then
				if NPC.IsRunning(hero) then order(ORDER.DOTA_UNIT_ORDER_STOP) end
				set_task("plate", "holdout")
				return true
			end
		end
	end
	if wants("DefeatBoss") and not run.backstage_event and not run.arrow and (run.backstage_open or run.boss_killed) then
		run.backstage_open, run.boss_killed, run.backstage_since = false, false, nil
	end
	local open = backstage_open()
	run.stage_start_at = run.stage_start_at or now()
	if not open and run.had_boss_obj and run.objectives.DefeatBoss ~= false
		and (now() - run.stage_start_at) >= 15 then
		local _, rpeers = plates.ally_info(hero)
		local far_ready = false
		for _, rp in ipairs(rpeers) do
			if not run.stage_start_pos or (rp.pos - run.stage_start_pos):Length2D() > 1200 then
				far_ready = true
				break
			end
		end
		if far_ready then
			local boss_alive = false
			for _, u in ipairs(fight.enemies(hero, pos, 4500)) do
				local un = NPC.GetUnitName(u.npc) or ""
				if un:find("_automaton$") or (spot.is_boss_unit and spot.is_boss_unit(un)) then
					boss_alive = true
					break
				end
			end
			if not boss_alive then
				if not run.boss_killed then run.boss_killed_at = now() end
				run.boss_killed = true
				shared.boss_killed = true
				local enc_g = (run.encounter or ""):lower()
				if enc_g:find("cogliacci_transformed", 1, true) or enc_g:find("ringmaster", 1, true) or enc_g:find("final", 1, true) then shared.final_boss_killed = true end
				run.backstage_open = true
				open = true
				log("gate OPEN (ally on ready plate after boss)")
			end
		end
	end
	local _, roshan_pos, roshan_dist = plates.find_roshan(hero)
	local roshan_live = roshan_pos ~= nil
	local want_exit = ui.objectives:Get() and (open or roshan_live)
		and (roshan_live or wants("GetBackstage") or run.backstage_open or run.boss_killed
			or run.objectives.Survive == true or run.objectives.DefeatBoss == true or run.arrow ~= nil)
	local exit_goal = want_exit and (run.arrow or exit_spot(hero, true) or hint_spot(hero)) or nil
	if want_exit and exit_goal then
		local t_now = now()
		local fleft = phase_left()
		if fleft and fleft < 1 and run.arrow then fleft = run.ten_left and math.max(0, 10 - (t_now - run.ten_left)) or nil end
		if fleft and fleft <= 0 and not roshan_live then fleft = nil end
		local finale_phase = (fleft and fleft > 0) and (fleft > 20 and 1 or (fleft > 8 and 2 or 3)) or (roshan_live and 2 or 1)
		if finale_phase == 3 and fight.dist(pos.x, pos.y, exit_goal.x, exit_goal.y) <= 360 then run.finale_commit_until = t_now + 1.3 end
		run.gate_open_at = open and (run.gate_open_at or t_now) or nil
		if open and not roshan_live and finale_phase ~= 3 and t_now - run.gate_open_at < 6 and hp_frac(hero) >= 0.30
			and ui.optional:Get() and plates.escort_live(hero) then
			local g_units = fight.enemies(hero, pos, 650)
			if crowd_weight(hero, g_units, 650) <= engage_limit(hero, hp_frac(hero)) and optional_step(hero) then return true end
		end
		local boss_just_died = (not roshan_live) and (run.boss_killed or run.objectives.DefeatBoss == true)
			and (ui.boss_coins and ui.boss_coins:Get())
		if boss_just_died and not run.boss_killed_at then run.boss_killed_at = t_now end
		local greedy = run.greedy_until ~= 0 and ui.fight:Get() and ui.fight_style and ui.fight_style:Get() == 2
		local exit_time = (greedy or boss_just_died) and plates.travel_time(hero, pos, exit_goal) or math.huge
		local can_delay = (fleft and fleft > exit_time + 6) or (not fleft and t_now - (run.arrow and run.arrow_at or t_now) < 8)
		if can_delay and boss_just_died and finale_phase ~= 3 and (t_now - (run.boss_killed_at or t_now)) < 9.5 and hp_frac(hero) > 0.25 then
			local b_coin, b_info = nearest_pickup(hero, 2200, {fast = true, coins_only = true, safe_only = true, include_physical = true})
			local in_spot_ok = (not spot.active) or (b_info and spot.point_inside(b_info.pos.x, b_info.pos.y, 44))
			if b_coin and b_info and in_spot_ok
				and (not fleft or fleft > plates.travel_time(hero, pos, b_info.pos) + plates.travel_time(hero, b_info.pos, exit_goal) + 5) then
				local near_threat = fight.enemies(hero, pos, 420)
				if #near_threat == 0 or (hp_frac(hero) > 0.50 and crowd_weight(hero, near_threat, 420) <= engage_limit(hero, hp_frac(hero))) then
					if plates.approach_pickup(hero, b_coin, b_info, 3.2) then
						return true
					end
				end
			elseif (t_now - (run.boss_killed_at or t_now)) < 0.85 and run.last_boss_pos
				and (run.last_boss_pos - pos):Length2D() < 850 and #fight.enemies(hero, pos, 500) == 0 then
				run.next_pickup_scan = 0
				set_task("pickup")
				return true
			end
		end
		local enc_side = run.encounter or ""
		if run.greedy_until ~= 0 and (enc_side:find("^bonus_") or enc_side:find("^sideshow_") or enc_side:find("^minigame_")) then
			run.greedy_until = 0
			log("sideshow done -> exit")
		end
		if greedy and run.greedy_until ~= 0
			and (run.had_survive_obj or not (run.had_boss_obj or run.boss_killed or wants("DefeatBoss"))) then
			if not run.greedy_until then run.greedy_until, run.greedy_logged, run.greedy_hp, run.greedy_hold, run.greedy_seen = t_now + 150, nil, nil, nil, t_now end
			local g_hp = hp_frac(hero)
			local g_gh = run.greedy_hp
			local g_ed = (exit_goal - pos):Length2D()
			local g_why = nil
			if t_now >= run.greedy_until then
				g_why = "time cap"
			elseif g_hp < 0.40 then
				g_why = "low hp"
			elseif g_gh and t_now - g_gh.t < 2 and g_gh.hp - g_hp > 0.12 then
				g_why = "taking damage"
			elseif roshan_live and (roshan_dist or math.huge) < 2200 then
				g_why = "roshan near"
			elseif not can_delay or (fleft and fleft <= exit_time + 8) then
				g_why = "phase timer"
			elseif t_now - (run.greedy_seen or t_now) > 30 then
				g_why = "no mobs"
			end
			if not g_gh or t_now - g_gh.t > 1.5 then run.greedy_hp = {t = t_now, hp = g_hp} end
			local g_pack = {}
			if not g_why then
				local g_all = fight.enemies(hero, pos, 2000)
				local g_close = 0
				for _, u in ipairs(g_all) do
					local d = fight.dist(pos.x, pos.y, u.x, u.y)
					if (u.big or u.hero or (u.name or ""):lower():find("roshan", 1, true)) and d <= 700 then
						g_why = "big enemy"
						break
					end
					if d <= 260 then g_close = g_close + 1 end
					if not (u.big or u.hero) and d <= 1400
						and fight.dist(u.x, u.y, exit_goal.x, exit_goal.y) <= math.min(2200, ((fleft or math.huge) - exit_time - 6) * 120) then
						g_pack[#g_pack + 1] = u
					end
				end
				if not g_why and g_close >= (NPC.IsRanged(hero) and 2 or 3) then g_why = "surrounded" end
				local g_team, g_near = ally_anchor(hero, pos.x, pos.y)
				local g_with_team = g_team and fight.dist(pos.x, pos.y, g_team.x, g_team.y) < 1200 and (g_near or math.huge) < 1200 and g_hp > 0.55
				if not g_with_team and crowd_weight(hero, g_all, 700) > engage_limit(hero, g_hp) * 1.25 then g_why = "heavy pack" end
			end
			if not g_why then
				if #g_pack > 0 then
					run.greedy_seen = t_now
					if not run.greedy_logged then
						run.greedy_logged = true
						log("greedy: hunting near exit", #g_pack, string.format("hp %.2f exit_d %.0f fleft %s", g_hp, g_ed, fleft and string.format("%.1f", fleft) or "-"))
					end
					local g_prev = DC_COMBAT.careful
					DC_COMBAT.careful = function() return true end
					local g_pc, g_r = pcall(combat_step, hero, g_pack, nil, 0.5, exit_goal)
					DC_COMBAT.careful = g_prev
					if not g_pc then log("greedy: combat error", tostring(g_r)) end
					if g_pc and g_r then
						run.greedy_hold = nil
						return true
					end
				end
				set_task("hunt", "greedy")
				if g_ed > 600 then
					run.greedy_hold = nil
					walk_to(exit_goal + (pos - exit_goal):Normalized() * 450, false)
				elseif not run.greedy_hold then
					run.greedy_hold = true
					order(ORDER.DOTA_UNIT_ORDER_HOLD_POSITION)
				end
				return true
			end
			run.greedy_until, run.greedy_logged, run.greedy_hp, run.greedy_hold, run.greedy_seen = 0, nil, nil, nil, nil
			log("greedy: done (" .. g_why .. "), entering exit")
		end
		if not run.backstage_since and open then
			run.backstage_since = t_now
			run.barrier_cache, run.barrier_locked, run.barrier_tgt, run.in_vestibule, run.wall_cells, run.channel_wait, run.curtain_hold_t = nil, nil, nil, nil, nil, nil, nil
			run.door_hyst = nil
			run.spot, run.path, run.mv, run.last_move, run.stuck_dirs = nil, nil, nil, nil, nil
			run.walk_detour, run.walk_direct = nil, nil
			run.exit_push, run.skirt = nil, nil
			run.rush_commit_until, run.rush_blk_at = nil, nil
			run.exit_min_dist, run.finale_commit_until = nil, nil
			if plates.clear_nav_cache then plates.clear_nav_cache() end
			shared.kiting_until = 0
			log("gate OPEN -> rushing exit", string.format("%.0f,%.0f (d=%.0f)", exit_goal.x, exit_goal.y, (exit_goal - pos):Length2D()))
		end
		local rush_s = t_now - (run.backstage_since or t_now)
		local dist_exit = (exit_goal - pos):Length2D()
		local eff_exit = path_length(pos, exit_goal)
		run.exit_min_dist = run.exit_min_dist and math.min(run.exit_min_dist, dist_exit) or dist_exit
		local past_arch = not run.stage_start_pos or (pos - run.stage_start_pos):Length2D() > (exit_goal - run.stage_start_pos):Length2D() + 60
		if not run.in_vestibule and past_arch and run.exit_min_dist and run.exit_min_dist <= 450 and dist_exit > run.exit_min_dist + 150 and rush_s > 1.4 then
			run.in_vestibule = true
			log("exit: past the arch, handing over to the backstage room logic")
		end
		local hp = hp_frac(hero)
		local exit_wp = waypoint(pos, exit_goal)
		shared.goal = {x = exit_wp.x, y = exit_wp.y, until_t = t_now + 2.5}
		local roshan_close = roshan_live and roshan_dist < 900
		local door_hyst = (not roshan_close) and run.door_hyst and t_now < run.door_hyst
		local at_door = (run.in_vestibule and dist_exit <= 1250)
			or (not roshan_close and dist_exit <= (door_hyst and 330 or 240) and (door_hyst or eff_exit <= 380 or clear_line(pos, exit_goal)))
			or (roshan_close and (dist_exit <= 145 or (dist_exit <= 380 and roshan_dist > dist_exit and clear_line(pos, exit_goal))))
		if not at_door and roshan_live and roshan_dist < 760 then
			local esc_pt = plates.roshan_escape_pt(pos, exit_wp, roshan_pos)
			if esc_pt then
				set_task("backstage")
				sustain(hero)
				move_to(esc_pt, false)
				return true
			end
		end
		if PILOT.yielding(t_now) then return true end
		if ui.items:Get() and not at_door and dist_exit > 140 and t_now >= (run.door_boost_at or 0) then
			local mana_now = NPC.GetMana(hero) or 0
			for _, spd_name in ipairs({"item_phase_boots", "item_dc_boots_of_bearing", "item_boots_of_bearing", "item_ancient_janggo", "item_dc_mistwoods_striders", "item_spider_legs"}) do
				local sb = NPC.GetItem(hero, spd_name, true)
				if sb and Entities.Contains(sb) and not Ability.IsPassive(sb) and Ability.IsCastable(sb, mana_now) then
					Ability.CastNoTarget(sb, false, ext.enabled(), true, TAG)
					run.door_boost_at = t_now + 1
					break
				end
			end
		end
		local units = not at_door and ui.fight:Get() and fight.enemies(hero, pos, 950) or {}
		if t_now < (run.exit_push_ban or 0) then run.exit_blocked_goal = exit_goal end
		do
			local j_key = finale_phase * 16 + (#units > 0 and 1 or 0)
			if j_key ~= run.j_rush then
				run.j_rush = j_key
				run.jl("j_rush", 0.5, string.format("phase %d fleft %s d %.0f eff %.0f n %d hp %.2f slack %.1f",
					finale_phase, fleft and string.format("%.1f", fleft) or "-", dist_exit, eff_exit, #units, hp,
					(fleft or 60) - eff_exit / math.max(150, NPC.GetMoveSpeed(hero) or 300)))
			end
		end
		if open and not at_door and not roshan_live
			and t_now >= (run.exit_push_ban or 0)
			and plates.door_boost(hero, pos, exit_goal, dist_exit, t_now) then return true end
		local ep = run.exit_push
		if ep and (t_now < (run.exit_push_ban or 0) or t_now >= ep.until_t or (ep.goal - exit_goal):Length2D() > 200) then
			run.exit_push, ep = nil, nil
		end
		local wp_off = false
		if not ep and dist_exit <= 900 and dist_exit > 1 and t_now >= (run.exit_push_ban or 0) then
			local wdx, wdy = exit_wp.x - pos.x, exit_wp.y - pos.y
			local wl = math.sqrt(wdx * wdx + wdy * wdy)
			local cos_w = wl > 25 and ((wdx * (exit_goal.x - pos.x) + wdy * (exit_goal.y - pos.y)) / (wl * dist_exit)) or 1
			wp_off = cos_w < 0.5 or eff_exit > dist_exit * 1.6 + 120
		end
		if not at_door and t_now >= (run.exit_push_ban or 0) and dist_exit <= 1500 and not NPC.IsStunned(hero) and not (roshan_live and roshan_dist < 760)
			and (ep or wp_off
				or (dist_exit <= 1500 and stalled(pos, exit_goal, 1.1) and (dist_exit <= 680 or hp > 0.34))
				or (run.backstage_since and (t_now - run.backstage_since) <= 12 and dist_exit <= 1500)) then
			if plates.try_exit_push(pos, exit_goal, dist_exit, t_now) then return true end
			exit_wp = waypoint(pos, exit_goal)
			shared.goal = {x = exit_wp.x, y = exit_wp.y, until_t = t_now + 2.5}
		end
		if at_door then
			run.door_hyst = t_now + 1.5
			if dist_exit <= 145 or (not roshan_close and run.objectives and run.objectives.GetBackstage == true and dist_exit <= 240) then run.in_vestibule = true end
			if dist_exit > 1250 then run.in_vestibule = nil end
			if run.in_vestibule and not past_arch then
				run.in_vestibule = nil
				set_task("backstage")
				walk_to(dist_exit <= 300 and plates.door_through_pt(hero, exit_goal, 0) or exit_goal, false)
				return true
			end
			if roshan_close and dist_exit > 145 and not run.in_vestibule then
				set_task("backstage")
				walk_to(exit_goal, false)
				return true
			end
			if #fight.enemies(hero, pos, 360) == 0 then
				local _, rpeers, team_c = plates.ally_info(hero)
				local inner_tgt = (rpeers[1] and rpeers[1].pos) or nil
				if not inner_tgt and team_c and (team_c - pos):Length2D() > 360
					and (team_c - exit_goal):Length2D() > 950
					and (not run.safe or (team_c - run.safe):Length2D() > (exit_goal - run.safe):Length2D() + 100)
					and plates.path_ok(pos, team_c) then
					inner_tgt = team_c
				end
				if not inner_tgt then
					local rn = nearest_npc(hero, function(name, n)
						if plates.is_old_npc(n) or plates.is_bad_npc(n) then return false end
						return name:find(NPC_PREFIX, 1, true) == 1 or name == SHOPKEEPER
							or name == "npc_dota_dark_carnival_elite_chest" or name:find("door_prize", 1, true) ~= nil
					end, 1600)
					if rn then
						local ro = Entity.GetAbsOrigin(rn)
						if (ro - pos):Length2D() > 180 and plates.point_visible(ro) ~= false and plates.path_ok(pos, ro) then
							inner_tgt = ro
						end
					end
				end
				if inner_tgt then
					set_task("backstage")
					walk_to(inner_tgt, false)
					return true
				end
			end
			local plate_done = run.objectives and (
				run.objectives.StandOnPressurePlate == true
				or (run.objectives.GetBackstage == true and run.objectives.StandOnPressurePlate == nil)
			)
			local al = find_airlock(hero)
			if not plate_done and al and (Entity.GetAbsOrigin(al) - exit_goal):Length2D() < 650 then
				if stand_on_plate(hero, exit_goal, 550) then return true end
			end
			if not plate_done and run.plate_spot and (run.plate_spot - exit_goal):Length2D() <= 480 and dist_exit <= 520 then
				if stand_on_plate(hero, exit_goal, 480) then return true end
			end
			if dist_exit <= 145 or (not roshan_close and run.objectives and run.objectives.GetBackstage == true and dist_exit <= 240) then run.in_vestibule = true end
			if dist_exit > 1250 then run.in_vestibule = nil end
			if dist_exit > 110 and not run.in_vestibule then
				set_task("backstage")
				if dist_exit <= 1500 and not NPC.IsStunned(hero) and plates.try_exit_push(pos, exit_goal, dist_exit, t_now) then return true end
				walk_to(dist_exit <= 300 and plates.door_through_pt(hero, exit_goal, 0) or exit_goal, false)
				return true
			end
			if not plate_done and stand_on_plate(hero, exit_goal, 480) then return true end
			run.in_vestibule = true
			run.barrier_cache, run.barrier_locked, run.barrier_tgt, run.explore_pt = nil, nil, nil, nil
			if NPC.IsRunning(hero) and t_now >= (run.curtain_hold_t or 0) and #fight.enemies(hero, pos, 380) == 0 then
				run.curtain_hold_t = t_now + 0.60
				run.last_move, run.path = nil, nil
				order(ORDER.DOTA_UNIT_ORDER_HOLD_POSITION)
			end
			set_task("backstage", "wait")
			return true
		end
		local lane_threat = 0
		local wp_dist = (exit_wp - pos):Length2D()
		if wp_dist > 1 and #units > 0 then
			local dx, dy = (exit_wp.x - pos.x) / wp_dist, (exit_wp.y - pos.y) / wp_dist
			local check_len = math.min(wp_dist, 720)
			for _, u in ipairs(units) do
				local ux, uy = u.x - pos.x, u.y - pos.y
				local proj = ux * dx + uy * dy
				if proj > -40 and proj < check_len then
					local perp = math.abs(ux * (-dy) + uy * dx)
					if perp < 195 + (u.hull or 24) then
						lane_threat = lane_threat + (u.threat or u.weight or 1)
					end
				end
			end
		end
		local lane_clear = lane_threat <= 3.5
		local clump_threat = 0
		for _, u in ipairs(units) do
			if fight.dist(pos.x, pos.y, u.x, u.y) < 330 then
				clump_threat = clump_threat + (u.threat or u.weight or 1)
			end
		end
		local door_camped = clump_threat >= 5.0 and hp < 0.55
		local boss_done = run.boss_killed or run.objectives.DefeatBoss == true
		local direct_commit = roshan_live or (not door_camped and (
			(boss_done and hp > 0.34 and (#units == 0 or lane_clear or rush_s > 2.5))
			or (lane_clear and eff_exit <= 4200 and hp > 0.32)
			or (eff_exit <= 860 and hp > 0.28)
			or (eff_exit <= 2200 and hp > 0.36)
			or (rush_s > 2.5 and eff_exit <= 4200 and hp > 0.32)))
		if finale_phase == 3 or (finale_phase == 2 and eff_exit <= 1600 and hp > 0.20) then direct_commit = true end
		if direct_commit then
			run.rush_commit_until = t_now + 1.4
		elseif not door_camped and hp > 0.32 and (t_now < (run.rush_commit_until or 0) or (run.walk_detour and t_now < run.walk_detour.until_t)) then
			direct_commit = true
		end
		do
			local path = (direct_commit and "commit") or ((ui.fight:Get() and #units > 0) and "pull") or "walk"
			if path ~= run.j_exit_path and os.clock() >= (run.jgate.j_exit or 0) then
				run.j_exit_path = path
				run.jl("j_exit", 0.2, string.format("path %s rosh %s camped %s commit %s eff %.0f hp %.2f", path,
					roshan_live and roshan_dist and string.format("%.0f", roshan_dist) or "-", tostring(door_camped), tostring(direct_commit and true or false), eff_exit, hp))
			end
		end
		if direct_commit then
			set_task("backstage")
			sustain(hero)
			local sprint_only = finale_phase >= 3
			if ui.fight:Get() and #units > 0 and not sprint_only then
				local rosh_near = roshan_live and roshan_dist < 1400
				local rush_cp = eff_exit > 480 and 0.22 or 0.05
				if not rosh_near and fight_step(hero, units, true, true, {kiting = true, max_cp = rush_cp, exit_rush = true}) then
					set_task("backstage")
					return true
				end
				if not rosh_near and finale_phase < 3 and #units >= 2
					and plates.exit_unjam(hero, pos, units, exit_wp, t_now) then return true end
				if not rosh_near and finale_phase < 3 and stalled(pos, exit_goal, 1.8) and t_now >= (run.rush_blk_at or 0) and not NPC.IsStunned(hero) then
					local fdx, fdy = exit_wp.x - pos.x, exit_wp.y - pos.y
					local flen = math.sqrt(fdx * fdx + fdy * fdy)
					if flen > 1 then fdx, fdy = fdx / flen, fdy / flen end
					local blk, bd
					for _, u in ipairs(units) do
						local ux, uy = u.x - pos.x, u.y - pos.y
						local ud = math.sqrt(ux * ux + uy * uy)
						if ud < 155 and ud > 1 and (flen <= 1 or (ux * fdx + uy * fdy) / ud > 0.35)
							and clear_line(pos, Vector(u.x, u.y, pos.z)) and (not bd or ud < bd) then
							blk, bd = u, ud
						end
					end
					if blk then
						run.rush_blk_at = t_now + 1.4
						set_task("backstage")
						order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, blk.npc)
						return true
					end
				end
			end
			set_task("backstage")
			if finale_phase >= 2 then move_to(exit_goal, false) else walk_to(exit_goal, false) end
			return true
		end
		if ui.fight:Get() and #units > 0 then
			local rush_pull = math.min(10.0, 5.2 + (eff_exit < 1400 and 2.2 or 0) + math.min(2.6, rush_s * 0.30))
			combat_step(hero, units, exit_wp, rush_pull, nil, exit_goal, true)
			set_task("backstage")
			return true
		end
		set_task("backstage")
		walk_to(exit_goal, false)
		return true
	elseif roshan_live and roshan_dist < 760 then
		local esc_pt = plates.roshan_escape_pt(pos, nil, roshan_pos)
		if esc_pt then
			set_task("backstage")
			sustain(hero)
			move_to(esc_pt, false)
			return true
		end
	else
		run.backstage_since = nil
		run.rush_commit_until, run.rush_blk_at = nil, nil
		run.in_vestibule, run.barrier_locked, run.door_hyst = nil, nil, nil
		run.exit_push = nil
		run.gate_open_at = nil
	end
	local hold, hold_exit, hold_left, hunt_reach, corridor_goal, anchor_pull, free_wave, retreat_hint, greedy_stay
	local exit_priority = want_exit or roshan_live
	run.free_wave = nil
	if ui.objectives:Get() and wants("Survive") and not wants("DefeatBoss") then
		local left = phase_left()
		if left then left = left + 10 end
		local greedy = ui.fight:Get() and ui.fight_style and ui.fight_style:Get() == 2
		local exit = exit_spot(hero)
		if (not left or not exit) and not open and not roshan_live and not (run.encounter or ""):find("^bonus_") then
			run.free_wave = exit or exit_spot(hero, true) or hint_spot(hero) or true
		elseif not left or not exit then
			local candidate = exit or exit_spot(hero, true) or hint_spot(hero)
			hold = candidate and hold_spot(candidate, pos) or nil
			if hold then exit_priority = true end
			anchor_pull = 1.35
		else
			hold_exit, hold_left = exit, left
			hold = hold_spot(exit, pos)
			if run.hold_override and now() >= run.hold_override.until_t then run.hold_override = nil end
			local d = (hold - pos):Length2D()
			local plen = path_length(pos, hold)
			local allies_ahead = 0
			local ok_a, near_a = pcall(Heroes.InRadius, hold, 2400, Entity.GetTeamNum(hero), Enum.TeamType.TEAM_FRIEND, true, true)
			if ok_a and near_a then
				for _, ah in ipairs(near_a) do
					if ah ~= hero and Entity.IsAlive(ah) and not NPC.IsIllusion(ah) and (Entity.GetAbsOrigin(ah) - hold):Length2D() + 850 < d then
						allies_ahead = allies_ahead + 1
					end
				end
			end
			local corridor = (plen > d * 1.22 and plen > 1100) or (d > 2600 and left < 45) or (allies_ahead >= 2 and d > 1500)
			local eff_d = math.max(d, plen)
			local speed = math.max(100, NPC.GetMoveSpeed(hero) or 300)
			local travel = math.max(1.22 * plen, 1.45 * d, 1.35 * (exit - pos):Length2D()) / speed
			local hp_now = fight.combat_health(hero, hp_frac(hero))
			local units = fight.enemies(hero, pos, 1050)
			size_up(units, hero)
			local cw = crowd_weight(hero, units, 650)
			local lim_s = engage_limit(hero, hp_now)
			local overwhelmed = (hp_now < 0.72 and cw > lim_s * 1.45) or cw > lim_s * 2.25
			local in_danger = hp_now < 0.44 or overwhelmed
			local buf = in_danger and 10 or (corridor and 8 or 5)
			greedy_stay = greedy and not in_danger
			local in_win = plates.exit_window(left, travel, buf)
			free_wave = not exit_priority and not in_win
			if free_wave and hp_now < 0.49 and overwhelmed and left <= 42 and eff_d > 460 then
				retreat_hint = (corridor and waypoint(pos, hold)) or hold
			end
			if free_wave then
				run.exit_commit_until, run.to_exit_lock, run.hold_override = nil, nil, nil
			end
			local flood_raw = exit_priority or (not free_wave and not greedy_stay and left < travel + buf)
			local t_fl = now()
			if flood_raw then
				run.exit_commit_until = t_fl + 4.0
			elseif run.exit_commit_until and ((t_fl >= run.exit_commit_until and left > travel + buf + 5) or (eff_d <= 600 and left > (in_danger and 9 or 6))) then
				run.exit_commit_until = nil
			end
			local flood = flood_raw or run.exit_commit_until ~= nil
			if ui.fight:Get() and cw >= 4 and eff_d > 600
				and ((not free_wave and (flood or left <= travel + buf + 4)) or (retreat_hint and hp_now < 0.43))
				and not (run.in_airlock or fight.brawl or run.survive_boss or carrying_crystal(hero) or run.swing)
				and t_fl >= (run.next_order or 0) then
				local via = waypoint(pos, hold) or hold
				if plates.exit_lane_step(hero, pos, units, via, t_fl, hp_now, left - travel) then
					shared.goal = {x = via.x, y = via.y, until_t = t_fl + 0.65}
					set_task("to_exit", "pack")
					return true
				end
			end
			if not free_wave and not carrying_crystal(hero) and plates.exit_late(hero, pos, hold, units, eff_d, left, travel, hp_now, cw, t_fl) then return true end
			if ui.optional:Get() and (carrying_crystal(hero) or plates.escort_live(hero)) and optional_safe(hero) and optional_step(hero) then return true end
			local opt_time_ok = not flood and left > travel + buf + 8
			if opt_time_ok and ui.optional:Get() and optional_safe(hero) and optional_step(hero) then return true end
			exit_priority = flood
			local safe_roam = math.max(240, (left - (in_danger and 8 or 5)) * speed * 0.65)
			local leash = left <= 4.5 and 220 or (flood and math.max(in_danger and 360 or 520, math.min(1400, safe_roam)) or 2600)
			local pull_win = in_danger and 28 or 22
			if greedy_stay and not flood then
				anchor_pull = 0.25
			elseif left <= math.max(7, buf + 2) then
				anchor_pull = 1.25 + (1 - left / math.max(7, buf + 2)) * 1.15
			elseif left <= pull_win then
				anchor_pull = 0.28 + (pull_win - left) / math.max(8, pull_win) * 0.72
			else
				anchor_pull = (in_danger and 0.22) or 0.08
			end
			local hurt = not flood and hp_now < 0.42
			local shrink_t = in_danger and 12 or 6
			local reach = math.max(leash, (left - shrink_t) * speed * 0.72)
			local eff_lim = flood and leash or reach
			if free_wave then
				run.to_exit_lock = nil
			elseif eff_d > eff_lim then
				run.to_exit_lock = true
			elseif eff_d <= math.max(200, eff_lim - 220) then
				run.to_exit_lock = nil
			end
			local far = not free_wave and (eff_d > eff_lim or (run.to_exit_lock == true and flood))
			local fighting = (not flood or (left > 5.5 and eff_d <= eff_lim and not in_danger and not run.to_exit_lock)) and ui.fight:Get() and #units > 0 and eff_d <= reach
			local raw_hunt = (left > 20 and not in_danger) and 5800
				or (left > 10 and math.max(1400, safe_roam) or (left > 5.5 and math.max(600, safe_roam) or 280))
			if greedy_stay then raw_hunt = math.max(raw_hunt, 2600) end
			hunt_reach = (left <= 20) and math.min(raw_hunt, math.max(260, eff_lim - 120)) or raw_hunt
			if fighting then run.progress = nil end
			if flood and not free_wave and fighting and eff_d > math.min(leash, corridor and 1100 or leash) then corridor_goal = hold end
			local stuck, closest, slow = false, nil, 0
			if far and not hurt and not fighting then stuck, closest, slow = stalled(pos, hold, 10) end
			if stuck and closest and #units == 0 and not run.hold_override then
				run.hold_override = {pos = closest, until_t = now() + 12}
				run.progress = nil
				log("exit hold out of reach, waiting at", string.format("%.0f,%.0f", closest.x, closest.y))
				hold, d, eff_d = closest, (closest - pos):Length2D(), (closest - pos):Length2D()
				far = eff_d > eff_lim
			end
			if not free_wave and not open and ui.fight:Get() and plates.evade_at_gate(hero, pos, units, hold, left, eff_d, speed, hp_now, t_fl) then return true end
			if not free_wave and ui.fight:Get() and plates.defend_exit(hero, units, hold, left, eff_d, speed, anchor_pull, open) then return true end
			if far and not hurt and not fighting then
				local urgency = flood and math.min(3.5, math.max(1.5, (travel + buf - left) / 4.2)) or (corridor and 1.35 or 1.15)
				if flood then urgency = math.min(4.0, urgency + math.min(1.6, slow / 5.5)) end
				if left <= (in_danger and 8 or 5) and eff_d <= 600 then
					set_task("to_exit")
					if ui.fight:Get() and #units > 0 then
						fight_step(hero, units, true, true, {kiting = true, max_cp = 0.12})
					end
					walk_to(hold, false)
					return true
				end
				local close_for_exit = false
				if ui.fight:Get() and #units > 0 then
					for _, u in ipairs(units) do
						if fight.dist(pos.x, pos.y, u.x, u.y) <= 520 then close_for_exit = true break end
					end
				end
				if close_for_exit then
					if not combat_step(hero, units, waypoint(pos, hold), urgency, hold, hold, false) then walk_to(hold, false) end
					return true
				end
				set_task("to_exit")
				if ui.fight:Get() then
					local poke = #units > 0 and units or fight.enemies(hero, pos, 1300)
					if #poke > 0 then
						local poke_cp = (left > 5 and hp_now > 0.35) and 0.32 or 0.18
						fight_step(hero, poke, true, true, {kiting = true, max_cp = poke_cp})
					end
				end
				walk_to(hold, false)
				return true
			end
			if not free_wave and not hurt and left <= (in_danger and 8 or 5) then
				if eff_d > 170 then
					local close_for_exit = false
					if ui.fight:Get() and #units > 0 then
						for _, u in ipairs(units) do
							if fight.dist(pos.x, pos.y, u.x, u.y) <= 460 then close_for_exit = true break end
						end
					end
					if close_for_exit then
						if not combat_step(hero, units, waypoint(pos, hold), math.max(anchor_pull or 2.0, 2.2), hold, hold, false) then walk_to(hold, false) end
						return true
					end
					set_task("to_exit")
					if ui.fight:Get() and #units > 0 then
						fight_step(hero, units, true, true, {kiting = true, max_cp = 0.12})
					end
					walk_to(hold, false)
					return true
				elseif ui.fight:Get() and #units > 0 then
					if not combat_step(hero, units, nil, math.max(anchor_pull or 2.0, 2.2), hold) then set_task("hold") end
					return true
				else
					set_task("hold")
					return true
				end
			end
		end
	elseif run.survive_boss then
		local left = phase_left()
		local exit = left and exit_spot(hero)
		exit_priority = true
		if exit then
			hold, hold_exit, hold_left = hold_spot(exit, pos), exit, left
			anchor_pull = left <= math.max(14, math.min(32, plates.travel_time(hero, pos, exit) + 7)) and (left <= 7 and 1.75 or 0.75) or 0.35
		end
	end
	if not hold and not exit_priority and ui.optional:Get() and wants("Survive") and optional_step(hero) then return true end
	local is_brawl = (run.encounter == "bonus_player_battle") and not open
		and not run.brawl_done and not side.brawl_done
		and (run.brawl_state ~= nil and run.brawl_state.started == true and not run.brawl_state.done)
	local push_goal = corridor_goal
	if not is_brawl and not push_goal and ui.objectives:Get() and not wants("Survive") and not wants("DefeatBoss") then
		push_goal = (open and run.arrow) or hint_spot(hero) or (not run.timed_stage and exit_spot(hero)) or nil
	end
	local enc_l = (run.encounter or ""):lower()
	local is_boss_enc = enc_l:find("boss", 1, true) ~= nil or enc_l:find("cogliacci", 1, true) ~= nil
		or enc_l:find("automaton", 1, true) ~= nil or enc_l:find("puppet", 1, true) ~= nil
		or enc_l:find("finale", 1, true) ~= nil or enc_l:find("ringmaster", 1, true) ~= nil
		or enc_l:find("king", 1, true) ~= nil
	local live_boss, live_boss_pos, live_boss_inv = nil, nil, false
	if not open and not run.boss_killed then
		live_boss, live_boss_pos, live_boss_inv = spot.find_any_boss(hero, pos)
	end
	local is_boss_stage = (not open and not run.boss_killed)
		and (wants("DefeatBoss") or run.had_boss_obj or spot.boss ~= nil or live_boss ~= nil or is_boss_enc)
	if is_boss_stage then
		local hp_low = hp_frac(hero)
		if (not exit_priority or run.survive_boss) and hp_low < 0.46 then
			local hdrop, hinfo = nearest_pickup(hero, 2400, {fast = true, safe_only = true, heal_priority = true, heal_only = true, hp_thresh = 0.62, include_physical = true})
			if hdrop and hinfo then
				local in_spot_ok = (not spot.active) or spot.point_inside(hinfo.pos.x, hinfo.pos.y, 44)
				local hugs = fight.enemies(hero, pos, 280)
				if in_spot_ok and #hugs == 0 then
					if ui.fight:Get() then
						local poke_h = fight.enemies(hero, pos, 1100)
						if #poke_h > 0 then fight_step(hero, poke_h, true, true, {kiting = true, max_cp = 0.16}) end
					end
					if plates.approach_pickup(hero, hdrop, hinfo, 3.2) then return true end
				end
			end
		end
	end
	if ui.fight:Get() and not spot.active and not exit_priority and not is_brawl and plates.mana_frac(hero) < 0.25 and #fight.enemies(hero, pos, 600) == 0 then
		local mdrop, minfo = nearest_pickup(hero, 600, {fast = true, safe_only = true, include_physical = true, mp_thresh = 0.9})
		if mdrop and minfo and (minfo.kind == "mana" or (minfo.kind == "other" and not minfo.phys)) and plates.approach_pickup(hero, mdrop, minfo, 3.6) then return true end
		local mcrate = nearest_npc(hero, function(name, n)
			return (name == "npc_dota_crate" or name == "npc_dota_vase") and not (run.loot_crate_skip and run.loot_crate_skip[n])
		end, 450)
		if mcrate then return plates.hit_crate(hero, mcrate) end
	end
	if ui.fight:Get() then
		local radius = (is_boss_stage or is_brawl) and 3400 or 1400
		local raw_units = fight.enemies(hero, pos, radius)
		if is_boss_stage and live_boss and not is_brawl and not run.survive_boss
			and ui.exp_tactics:Get() and spot.follow_cog(hero, live_boss, live_boss_inv, raw_units, pos, now()) then return true end
		local units, has_reach = spot.filter_reachable(pos, raw_units, now(), hero)
		if (ui.ported_extra == nil or ui.ported_extra:Get()) then units = spot.phase_targets(units, now()) end
		if #units > 0 and (has_reach or not is_boss_stage) then
			run.combat_since = run.combat_since or now()
			if not is_boss_stage and not is_brawl and not exit_priority and not spot.active
				and plates.mana_frac(hero) < 0.25 and hp_frac(hero) >= 0.45 and not PILOT.yielding(now())
				and #fight.enemies(hero, pos, 450) == 0 and plates.loot_low(hero, 420, 330) then
				return true
			end
			if push_goal and (push_goal - pos):Length2D() > 280 then
				local p_pull = corridor_goal and 1.15 or 1.45
				if combat_step(hero, units, waypoint(pos, push_goal), p_pull, nil, push_goal, false) then return true end
			else
				local anchor_ok = (not free_wave or greedy_stay == true) and (not is_boss_stage or run.survive_boss)
				local eff_hold = anchor_ok and hold or nil
				local eff_pull = anchor_ok and anchor_pull or nil
				if run.survive_boss and eff_hold and (eff_hold - pos):Length2D() > 515 then
					if combat_step(hero, units, waypoint(pos, eff_hold), eff_pull, eff_hold, eff_hold) then return true end
				elseif combat_step(hero, units, nil, eff_pull, eff_hold, nil, false, nil, retreat_hint) then return true end
			end
		else
			run.combat_since = nil
		end
	end
	if exit_priority and not spot.active and (hold or run.survive_boss) then
		if sustain(hero) then return true end
		local dest = (open and hold_left and hold_left <= 6 and hold_exit) or hold
		if dest and (dest - pos):Length2D() > 160 then
			set_task("to_exit")
			walk_to(dest, false)
		else
			if run.task ~= "hold" and NPC.IsRunning(hero) then order(ORDER.DOTA_UNIT_ORDER_HOLD_POSITION) end
			set_task("hold")
		end
		return true
	end
	if ui.objectives:Get() and wants("OpenEliteChest") then
		local chest = nearest_npc(hero, function(name, n)
			return name == "npc_dota_dark_carnival_elite_chest"
				and not NPC.HasModifier(n, "modifier_dark_carnival_teleport_then_delete")
		end)
		if chest then
			set_task("chest")
			if __hero_channel_like(hero) then return true end
			local cd = (Entity.GetAbsOrigin(chest) - pos):Length2D()
			local cs = NPC.GetAbility(hero, "ability_dark_carnival_open_chest")
				or NPC.GetAbility(hero, "ability_dark_carnival_channel_chest")
				or NPC.GetAbility(hero, "ability_dark_carnival_channel_outpost")
				or NPC.GetAbility(hero, "ability_capture")
			if cd <= 360 and cs and Ability.IsCastable(cs, NPC.GetMana(hero)) then
				if now() >= (run.stage_chest_at or 0) then
					run.stage_chest_at = now() + 0.8
					Ability.CastTarget(cs, chest, false, ext.enabled(), true, TAG)
				end
			else
				talk_to(chest)
			end
			return true
		end
	end
	local quiet_no_enemies = #fight.enemies(hero, pos, 3200) == 0
	local enc_low = (run.encounter or ""):lower()
	local bonus_done = run.brawl_done or side.brawl_done or side.mbox_done or side.cannon_done or side.globe_done or side.uni_done or side.rope_done
	local pads_allowed = wants("StandOnPressurePlate") or not wants("DefeatBoss")
	local may_have_start_pads = pads_allowed and (not bonus_done) and (not is_brawl) and (is_boss_stage or wants("StandOnPressurePlate")
		or enc_low:find("^bonus_") ~= nil or enc_low:find("finale", 1, true) ~= nil
		or enc_low:find("stage_3", 1, true) ~= nil or enc_low:find("act2_3", 1, true) ~= nil)
	if pads_allowed and (not is_boss_stage or open or quiet_no_enemies) and ui.objectives:Get() and (not wants("Survive") or (hold_left and hold_left <= 4)) then
		local _, rpeers, team_c = plates.ally_info(hero)
		if #rpeers > 0 and (open or (not bonus_done and not is_brawl)) then
			if open then
				local rp_d = (rpeers[1].pos - pos):Length2D()
				if rp_d > 520 then
					set_task("backstage")
					walk_to(rpeers[1].pos, false)
					return true
				end
				if stand_on_plate(hero, rpeers[1].pos, 520) then return true end
			else
				if stand_on_plate(hero) then return true end
				if sready.step(hero, "plate", rpeers[1].pos, {rect_ok = true, quad_ok = true}) then return true end
			end
		elseif quiet_no_enemies and not open and not bonus_done and not is_brawl then
			local team_ahead = team_c and (team_c - pos):Length2D() > 500
			if may_have_start_pads or team_ahead then
				local cl_anchor = team_ahead and team_c or (hint_spot(hero) or run.arrow or pos)
				local cl = plates.find_cluster(hero, cl_anchor, 4200, run.stage_start_pos, 680)
				if #cl >= 3 and (may_have_start_pads or (team_c and (cl[1] - team_c):Length2D() <= 750)) then
					if stand_on_plate(hero) then return true end
					if sready.step(hero, "plate", cl[1], {rect_ok = true, quad_ok = true}) then return true end
				end
			end
			if sready.step(hero, "plate", team_c, {strict = true, rect_ok = true, quad_ok = may_have_start_pads}) then return true end
		end
	end
	if ui.fight:Get() and not is_boss_stage and not is_brawl and not hold and not spot.active and quiet_no_enemies
		and (hp_frac(hero) < 0.45 or plates.mana_frac(hero) < 0.25) and plates.loot_low(hero, 950, 900) then
		return true
	end
	if ui.objectives:Get() and open and (wants("GetBackstage") or (run.arrow and not wants("Survive") and not wants("DefeatBoss"))) then
		if run.arrow then
			if (run.arrow - pos):Length2D() > 250 then
				set_task("backstage")
				walk_to(run.arrow)
				return true
			end
			return stand_on_plate(hero)
		end
	end
	if sustain(hero) then return true end
	if ui.fight:Get() then
		local need_res = hp_frac(hero) < 0.72 or plates.mana_frac(hero) < 0.50
		if not spot.active then
			local drop, dinfo = nearest_pickup(hero, need_res and 850 or 460, {safe_only = true, include_physical = true, coins_only = not need_res, exit_pos = hold or hold_exit, exit_left = hold_left})
			if drop and plates.approach_pickup(hero, drop, dinfo, 3.6) then
				return true
			end
			local crate = need_res and nearest_npc(hero, function(name, n) return (name == "npc_dota_crate" or name == "npc_dota_vase") and not (run.loot_crate_skip and run.loot_crate_skip[n]) end, 620)
			if crate then return plates.hit_crate(hero, crate) end
		end
		local t_now = now()
		local fresh_stage = (t_now - (run.stage_start_at or 0)) < 7.0
		local hunt_r = is_boss_stage and 16000 or (fresh_stage and 2400 or 9000)
		local raw_far = fight.enemies(hero, pos, hunt_r)
		local far, far_reach = spot.filter_reachable(pos, raw_far, t_now, hero)
		local hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
		local prev_rm = fresh_stage and run.prev_room_pos or nil
		local cur_exit = fresh_stage and exit_spot(hero) or nil
		local my_exit_d = cur_exit and fight.dist(pos.x, pos.y, cur_exit.x, cur_exit.y) or nil
		local my_prev_d = prev_rm and fight.dist(pos.x, pos.y, prev_rm.x, prev_rm.y) or nil
		local target, target_pack, best = nil, 0, math.huge
		if not spot.active and (far_reach or not is_boss_stage) then
			local b_anchor = is_boss_stage and (live_boss_pos or spot.arena_center(hero, pos)) or nil
			local pack_buckets
			if not is_boss_stage and #far > 16 then
				pack_buckets = {}
				for i = 1, #far do
					local o = far[i]
					local bk = math.floor(o.x / 700) * 65536 + math.floor(o.y / 700)
					local bl = pack_buckets[bk]
					if not bl then bl = {}; pack_buckets[bk] = bl end
					bl[#bl + 1] = o
				end
			end
			for _, u in ipairs(far) do
				local du = fight.dist(pos.x, pos.y, u.x, u.y)
				local behind_prev = false
				if fresh_stage and du > 1050 then
					if cur_exit and my_exit_d and fight.dist(u.x, u.y, cur_exit.x, cur_exit.y) > my_exit_d + 950 then
						behind_prev = true
					elseif prev_rm and my_prev_d and fight.dist(u.x, u.y, prev_rm.x, prev_rm.y) + 600 < my_prev_d then
						behind_prev = true
					end
				end
				if not behind_prev and (not hold or fight.dist(hold.x, hold.y, u.x, u.y) <= (hunt_reach or 1800))
					and (not b_anchor or u.big or du <= 1100 or fight.dist(b_anchor.x, b_anchor.y, u.x, u.y) <= 2800) then
					local pack = 0
					if not is_boss_stage then
						local ux, uy = u.x, u.y
						if pack_buckets then
							local bx0, by0 = math.floor(ux / 700), math.floor(uy / 700)
							for bdx = -1, 1 do
								for bdy = -1, 1 do
									local bl = pack_buckets[(bx0 + bdx) * 65536 + (by0 + bdy)]
									if bl then
										for bi = 1, #bl do
											local o = bl[bi]
											local odx, ody = ux - o.x, uy - o.y
											if odx * odx + ody * ody < 490000 then pack = pack + o.weight end
										end
									end
								end
							end
						else
							for _, o in ipairs(far) do
								local odx, ody = ux - o.x, uy - o.y
								if odx * odx + ody * ody < 490000 then pack = pack + o.weight end
							end
						end
					end
					local score = du + 500 * pack - ((is_boss_stage and u.big) and 550 or 0)
					if score < best then target, target_pack, best = u, pack, score end
				end
			end
		end
		if target then
			local tvec = Vector(target.x, target.y, pos.z)
			if stalled(pos, tvec, 2.8, not is_boss_stage and "hunt") then
				spot.mark_bad_target(target.npc, t_now, 9)
				run.progress, run.walk_direct = nil, nil
				log("unreachable hunt target skipped", target.name or "?")
			else
				local label = (is_boss_stage and target.big) and "approach" or (target_pack > engage_limit(hero, hp) and "pull" or "hunt")
				set_task(label)
				walk_to(tvec)
				return true
			end
		end
		if is_boss_stage and not spot.active then
			if (ui.ported_extra == nil or ui.ported_extra:Get()) and spot.transition_wait(hero, now(), live_boss) and not (live_boss and not live_boss_inv and Entity.GetHealth(live_boss) > 1) then
				set_task("hold", "boss transition")
				return true
			end
			if live_boss_pos then
				local db = (live_boss_pos - pos):Length2D()
				local stand_off = live_boss_inv and 420 or math.max(180, (NPC.GetAttackRange(hero) or 150) - 40)
				if db > stand_off + 70 then
					local dest_b = nil
					if db > 1400 then
						local mid_b = spot.arena_center(hero, pos)
						if mid_b then
							local ok, snapped = pcall(spot.snap_walkable, mid_b, 320)
							local via = ok and snapped or mid_b
							if (via - pos):Length2D() > 180 and (via - live_boss_pos):Length2D() < db then dest_b = via end
						end
					end
					if not dest_b then
						local ok, snapped = pcall(spot.snap_walkable, live_boss_pos, 320)
						dest_b = ok and snapped or live_boss_pos
					end
					local tn, ba = now() or 0, run.boss_appr
					if ba and ba.alt_until and tn >= ba.alt_until then ba, run.boss_appr = nil, nil end
					if ba and tn < (ba.alt_until or 0) then
						if ba.hold then
							if NPC.IsRunning(hero) then order(ORDER.DOTA_UNIT_ORDER_HOLD_POSITION) end
							set_task("hold")
							return true
						end
						dest_b = ba.alt
					elseif not ba or tn < ba.t or (dest_b - ba.dest):Length2D() > 150 then
						run.boss_appr = {x = pos.x, y = pos.y, t = tn, dest = dest_b}
					elseif tn - ba.t >= 1.5 then
						if fight.dist(pos.x, pos.y, ba.x, ba.y) < 40 and not hero_restricted(hero) then
							local alt
							if db > stand_off + 70 then
								local a0 = math.atan(pos.y - live_boss_pos.y, pos.x - live_boss_pos.x)
								for _, off in ipairs({0.6, -0.6, 1.2, -1.2, 1.8, -1.8}) do
									local c = Vector(live_boss_pos.x + math.cos(a0 + off) * (stand_off + 40), live_boss_pos.y + math.sin(a0 + off) * (stand_off + 40), pos.z)
									local ok, snapped = pcall(spot.snap_walkable, c, 192)
									if ok and snapped and (snapped - dest_b):Length2D() > 150 and (snapped - pos):Length2D() > 120 then alt = snapped break end
								end
							end
							log("boss approach stuck", alt and "ring" or "hold", string.format("db %.0f", db))
							ba.alt, ba.hold, ba.alt_until = alt, alt == nil, tn + (alt and 2.5 or 1.5)
							if not alt then
								if NPC.IsRunning(hero) then order(ORDER.DOTA_UNIT_ORDER_HOLD_POSITION) end
								set_task("hold")
								return true
							end
							dest_b = alt
						end
						ba.x, ba.y, ba.t = pos.x, pos.y, tn
					end
					set_task("approach")
					walk_to(dest_b)
					return true
				end
			end
			local mid = spot.arena_center(hero, pos)
			if mid and (mid - pos):Length2D() > 240 and live_boss_inv and live_boss_pos and (live_boss_pos - pos):Length2D() <= 1400 then
				set_task("hold")
				return true
			end
			if mid and (mid - pos):Length2D() > 240 then
				set_task("approach")
				if (now() or 0) >= (run.boss_walk_next or 0) then
					run.boss_walk_next = now() + 1.3
					walk_to(mid)
				end
				return true
			end
			local base_p = run.airlock_entry or run.prev_room_pos or run.stage_start_pos
			local base_a = nil
			if base_p then
				local ax, ay = pos.x - base_p.x, pos.y - base_p.y
				local al = math.sqrt(ax * ax + ay * ay)
				if al > 1 then base_a = math.atan(ay / al, ax / al) end
			end
			local angles = base_a
				and {base_a, base_a + 0.55, base_a - 0.55, base_a + 1.1, base_a - 1.1, base_a + 1.65, base_a - 1.65, base_a + 2.2, base_a - 2.2}
				or {0, 0.7, -0.7, 1.4, -1.4, 2.1, -2.1, 3.0, -3.0}
			for _, a in ipairs(angles) do
				local step_pt = Vector(pos.x + math.cos(a) * 750, pos.y + math.sin(a) * 750, pos.z)
				if (not GridNav.IsTraversable) or GridNav.IsTraversable(step_pt) then
					set_task("approach")
					walk_to(step_pt)
					return true
				end
			end
			log("boss: no walkable entry direction found — pushing straight in")
			local fwd = base_a and Vector(pos.x + math.cos(base_a) * 650, pos.y + math.sin(base_a) * 650, pos.z) or nil
			if fwd then
				set_task("approach")
				walk_to(fwd)
				return true
			end
			set_task("reposition")
			return true
		end
		if spot.active then
			if spot.best and not spot.point_inside(pos.x, pos.y, 40) then
				local dest = spot.safe_point_in(spot.best, spot.best.x, spot.best.y, pos.z, now())
				if dest and (dest - pos):Length2D() > 60 then
					set_task("spotlight_in")
					walk_to(dest)
					return true
				end
			end
			set_task("spotlight_in")
			return true
		end
		if hold then
			local greedy_hold = ui.fight:Get() and ui.fight_style and ui.fight_style:Get() == 2 and hp >= 0.44
			local min_roam_t = greedy_hold and 1 or 10
			if (is_boss_enc or wants("DefeatBoss")) and #fight.enemies(hero, pos, 3400) == 0 then
				local bmid2 = spot.arena_center(hero, pos)
				if bmid2 and (bmid2 - pos):Length2D() > 300 then
					set_task("approach")
					walk_to(bmid2)
					return true
				end
			end
			if hp >= 0.48 and hold_left and hold_left > min_roam_t then
				if not spot.active then
					local need_r2 = hp < 0.72 or plates.mana_frac(hero) < 0.50
					local far_drop, fdinfo = nearest_pickup(hero, need_r2 and 1200 or 720, {safe_only = true, include_physical = true, coins_only = not need_r2, exit_pos = hold, exit_left = hold_left})
					if far_drop and fdinfo and (fdinfo.pos - hold):Length2D() <= (hunt_reach or 2200) then
						if plates.approach_pickup(hero, far_drop, fdinfo, 4.0) then return true end
					end
					if hold_left > min_roam_t + 3 then
						local peers, _, team_c = plates.ally_info(hero)
						local roam = team_c or (peers[1] and peers[1].pos)
						local mspd = math.max(220, NPC.GetMoveSpeed(hero) or 320)
						local max_back = greedy_hold and 3000 or (hold_left - 9) * mspd * 0.62
						if roam and (roam - pos):Length2D() > 520 and (roam - hold):Length2D() <= max_back then
							set_task("hunt")
							walk_to(roam)
							return true
						end
					end
					if hold_left > min_roam_t + 3 and hp >= 0.6 and ui.fight:Get() then
						local t_h = now()
						local hc = run.hold_hunt
						if not hc or t_h >= hc.until_t then
							local prey, prey_d = nil, math.huge
							local reach_h = math.min(hunt_reach or 2200, 2600)
							for _, u in ipairs(fight.enemies(hero, pos, 2600)) do
								local du = fight.dist(pos.x, pos.y, u.x, u.y)
								if du < prey_d and fight.dist(u.x, u.y, hold.x, hold.y) <= reach_h then
									local up = Vector(u.x, u.y, pos.z)
									if (not plates.path_ok) or plates.path_ok(pos, up) then prey, prey_d = up, du end
								end
							end
							hc = {pos = prey, until_t = t_h + 0.6}
							run.hold_hunt = hc
						end
						if hc.pos and (hc.pos - pos):Length2D() > 200 then
							set_task("hunt")
							walk_to(hc.pos)
							return true
						end
					end
					local far_crate = nearest_npc(hero, function(name, n) return (name == "npc_dota_crate" or name == "npc_dota_vase") and not (run.loot_crate_skip and run.loot_crate_skip[n]) end, need_r2 and 900 or 360)
					if far_crate and (Entity.GetAbsOrigin(far_crate) - hold):Length2D() <= (hunt_reach or 2200) then
						return plates.hit_crate(hero, far_crate)
					end
				end
			end
			if not exit_priority and not open and hold_exit and hold_left and hold_left > 12 and hp >= 0.45
				and #fight.enemies(hero, pos, 3200) == 0 and (ui.ported_extra == nil or ui.ported_extra:Get()) then return plates.wave_search(hero, pos, hold_exit) end
			local wait_pt = (open and hold_left and hold_left <= 6 and hold_exit) or hold
			local tol = (hold_left and hold_left <= 8) and 130 or 200
			if (hp >= 0.45 or (hold_left and hold_left <= 12)) and (wait_pt - pos):Length2D() > tol then
				set_task("to_exit")
				walk_to(wait_pt)
			else
				set_task("hold")
			end
			return true
		end
		if run.free_wave and not open and (ui.ported_extra == nil or ui.ported_extra:Get()) then return plates.wave_search(hero, pos, run.free_wave ~= true and run.free_wave or nil) end
		local ally_lead = nil
		if open then
			local _, rpeers_g = plates.ally_info(hero)
			ally_lead = rpeers_g and rpeers_g[1] and rpeers_g[1].pos or nil
		end
		local nav_goal = (open and (run.arrow or exit_spot(hero, true) or ally_lead))
			or ((not is_brawl) and ui.objectives:Get() and (open or not wants("DefeatBoss")) and (exit_spot(hero, true) or hint_spot(hero)))
			or (open and ally_lead)
			or ((not is_brawl) and hint_spot(hero))
			or nil
		if is_brawl and not nav_goal then
			local bmid = sready.find_room_origin(hero, "brawl") or spot.arena_center(hero, pos)
			if bmid and (bmid - pos):Length2D() > 260 then
				set_task("sideshow", "brawl roam")
				walk_to(bmid)
				return true
			end
		end
		if nav_goal and (nav_goal - pos):Length2D() > 260 then
			set_task("to_exit")
			walk_to(nav_goal, true)
			return true
		end
		if ui.sideshows:Get() and not open and not is_brawl and not bonus_done
			and sready.step(hero, "start", nil, {strict = true, rect_ok = true, quad_ok = true}) then
			return true
		end
		if not open and not is_brawl and #fight.enemies(hero, pos, 3200) == 0 and (wants("DefeatBoss") or wants("StandOnPressurePlate") or is_boss_enc) then
			local amid = hint_spot(hero) or spot.arena_center(hero, pos)
			if amid and (amid - pos):Length2D() > 280 then
				set_task("plate_go")
				walk_to(amid, false)
				log("boss: anti-afk -> stepping into the room", string.format("%.0f,%.0f", amid.x, amid.y))
				return true
			end
		end
	end
	if wants("DefeatBoss") and #fight.enemies(hero, pos, 3200) == 0 and not backstage_open() then
		local push = spot.arena_center(hero, pos) or hint_spot(hero)
		if push and (push - pos):Length2D() > 80 then
			set_task("approach")
			walk_to(push, false)
			log("anti-afk failsafe: no branch matched, forcing entry step")
			return true
		end
	end
	set_task("idle")
	return false
end

function ext.in_main_slots(hero, item)
	for slot = 0, 5 do
		if NPC.GetItemByIndex(hero, slot) == item then return true end
	end
	return false
end

ext.DIFF_TABLE = {
	{engage = 1, buffer = 1},
	{engage = 1, buffer = 1},
	{engage = 0.78, buffer = 1.25},
	{engage = 0.62, buffer = 1.45},
	{engage = 0.52, buffer = 1.60},
}

function ext.diff_cfg()
	local d = math.floor(tonumber(STATS.read_difficulty and STATS.read_difficulty()) or 1)
	return ext.DIFF_TABLE[math.min(5, math.max(1, d))]
end

ext.TRUE_TANKS = {axe = true, shredder = true, largo = true, mars = true, legion_commander = true, dawnbreaker = true, kunkka = true, spirit_breaker = true, dark_seer = true}
ext.FRONTLINE = {axe = true, legion_commander = true, mars = true, shredder = true}

function ext.is_melee_brawler(hero)
	if not hero or NPC.IsRanged(hero) then return false end
	local hk = string.lower(hero_key(hero))
	for k in pairs(ext.TRUE_TANKS) do
		if hk == k or hk:find(k, 1, true) then return true end
	end
	return false
end

function ext.attackable(target)
	return target ~= nil and Entity.IsEntity(target) and Entity.IsAlive(target) and not Entity.IsDormant(target)
end

function ext.swing_unsafe(hero, target)
	local p = shared.dc_dodger_pending
	if not p then return false end
	if type(p) ~= "table" then return true end
	return (p.free_window or 0) < face_time(hero, target) + attack_point(hero) + 0.05
end

ext.PURSUIT = {approach = true, hunt = true, pull = true, boss = true}

function ext.can_keep(hero, t, kind, target, pos)
	local prev = run.recent_dispatch
	if not prev or prev.hero ~= hero or prev.kind ~= kind or prev.room ~= run.encounter
		or t < prev.at or t - prev.at >= 0.24 or run.in_airlock or run.backstage_since
		or shared.dc_dodger_pending or shared.dc_spotlight_active or t < (shared.dodge_until or 0)
		or tostring(run.task or ""):find("dodge", 1, true) then return false end
	if kind == ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET then
		return target ~= nil and prev.target == target and t - prev.at < 0.08 and ext.dodger_allows(hero, kind, target, pos)
	end
	if kind ~= ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION or not pos or not prev.pos
		or not ext.PURSUIT[prev.task] or not ext.PURSUIT[run.task]
		or (t - prev.at >= 0.09 and not NPC.IsRunning(hero)) then return false end
	local from = Entity.GetAbsOrigin(hero)
	local ax, ay = prev.pos.x - from.x, prev.pos.y - from.y
	local bx, by = pos.x - from.x, pos.y - from.y
	local aa, bb = ax * ax + ay * ay, bx * bx + by * by
	if aa < 32400 or bb < 32400 or math.abs((prev.pos.z or 0) - (pos.z or 0)) > 96 then return false end
	if ax * bx + ay * by <= 0 or aa > 4 * bb or bb > 4 * aa then return false end
	local cross = ax * by - ay * bx
	if cross * cross > 0.10 * aa * bb then return false end
	return ext.dodger_allows(hero, kind, target, pos)
end

function ext.dodger_allows(hero, kind, target, pos)
	local dd = run._dodger
	if not (dd and dd.filter_order and shared.dc_dodger_native_active and run.encounter ~= "bonus_tight_rope" and ext.custom()) then return true end
	return dd.filter_order(hero, kind, target, pos, run._dctx and run._dctx.diff or 3, run._dctx) == "allow"
end

function ext.port_clock(t)
	local last = ext.port_t
	ext.port_t = t
	if not last or t >= last - 1 then return end
	ext.abyss_until, ext.abyss_probe = nil, nil
	ext.kisses_stop_until, ext.kisses_next, ext.kisses_aim, ext.satanic_t, ext.jam_retry = nil, nil, nil, nil, nil
	ext.arena, ext.arena_check = nil, nil
	shared.ally_cyclone_until = nil
	run.recent_dispatch, run.lane_watch, run.frontline = nil, nil, nil
end

function ext.busy_at_rest(hero, t)
	if run.task == "sideshow" then
		if run.detail == "cannonball" and side.cannon_mounted then return true end
		if run.detail == "globe" then
			if NPC.HasModifier(hero, "modifier_dark_carnival_rolling_globe_on_ball") then return true end
			local dash = NPC.GetAbility(hero, "dark_carnival_rolling_globe_mad_dash")
			return dash ~= nil and not Ability.IsHidden(dash) and Ability.IsActivated(dash) == true
		end
	end
	if run.task ~= "fight" and run.task ~= "boss" and run.task ~= "optional" and run.task ~= "arena"
		and run.task ~= "kite" and run.task ~= "evade" and run.task ~= "breakout" and run.task ~= "retreat" then return false end
	local a, sw = shared.last_attack_t, run.swing
	return NPC.IsAttacking(hero) or (a ~= nil and t >= a and t - a < 0.7)
		or (sw ~= nil and sw.t ~= nil and sw.release ~= nil and t >= sw.t and t <= sw.release)
end

function ext.abyss_step(hero, t, moving)
	if run.in_airlock or run.in_vestibule or run.dialog or not ui.fight:Get() or not ui.items:Get() or not Entity.IsAlive(hero) then return false end
	local prev = ext.abyss_probe
	if prev and t >= prev and t - prev < 0.09 then return false end
	ext.abyss_probe = t
	if t < (ext.abyss_until or 0) or not (moving or NPC.IsRunning(hero) or NPC.IsAttacking(hero)) or NPC.IsStunned(hero) or fight.busy(hero) then return false end
	local it = NPC.GetItem(hero, "item_slippers_of_the_abyss", false) or NPC.GetItem(hero, "item_dc_slippers_of_the_abyss", false)
	if not it or Ability.IsHidden(it) or not ext.in_main_slots(hero, it) or not Ability.IsCastable(it, NPC.GetMana(hero)) then return false end
	if Ability.CastNoTarget(it, false, ext.enabled(), true, TAG) == false then return false end
	ext.abyss_until = t + 0.6
	log("item", "item_slippers_of_the_abyss", moving and "dodge" or (NPC.IsRunning(hero) and "travel" or "attack"))
	return true
end

function ext.boss_attack_safe(hero, u, pos, hp, ranged)
	if not u or not u.big or fight.brawl or not u.npc or not Entity.IsAlive(u.npc) then return true end
	if hp < 0.30 then return false end
	local d = fight.dist(pos.x, pos.y, u.x, u.y)
	local hull = NPC.GetHullRadius(hero) or 24
	if d < (u.hull or 48) + hull + 18 then return false end
	local f = Entity.GetRotation(u.npc):GetForward()
	local facing = d < 5 or (pos.x - u.x) * f.x + (pos.y - u.y) * f.y >= 0.30 * d
	if facing and d < 450 + hull and NPC.IsChannellingAbility(u.npc) then return false end
	if ranged and not u.ranged then
		local reach = (NPC.GetAttackRange(u.npc) or 150) + (u.hull or 48) + hull
		if facing and NPC.IsAttacking(u.npc) and d < reach + 45 then return false end
	end
	return true
end

function ext.kisses_active(hero)
	return NPC.HasModifier(hero, "modifier_snapfire_mortimer_kisses") or NPC.HasModifier(hero, "modifier_snapfire_mortimer_kisses_dc")
end

function ext.kisses_stop(hero, t)
	if not ext.kisses_active(hero) or t < (ext.kisses_stop_until or 0) then return false end
	if not order(ORDER.DOTA_UNIT_ORDER_STOP, nil, nil, nil, true) then return false end
	ext.kisses_stop_until, ext.kisses_aim, ext.kisses_next = t + 0.35, nil, nil
	run.swing, run.anim, run.last_move, run.mv = nil, nil, nil, nil
	run.next_order, run.next_think = t, t
	log("stop Mortimer Kisses")
	return true
end

function ext.kisses_step(hero, t)
	if not ext.kisses_active(hero) then
		ext.kisses_aim = nil
		return false
	end
	local pos = Entity.GetAbsOrigin(hero)
	if shared.dc_dodger_pending or shared.dc_spotlight_active or spot.active or backstage_open() or hp_frac(hero) < 0.40
		or (shared.danger_at and (shared.danger_at(pos.x, pos.y) or 0) >= 1) then
		ext.kisses_stop(hero, t)
		return true
	end
	if t < (ext.kisses_next or 0) then return true end
	ext.kisses_next = t + 0.14
	local ult = NPC.GetAbility(hero, "snapfire_mortimer_kisses") or NPC.GetAbility(hero, "snapfire_mortimer_kisses_dc")
	local reach = ult and Ability.GetCastRange(ult) or 0
	if reach <= 0 then reach = 3000 end
	local x, y = fight.best_circle(pos.x, pos.y, fight.enemies(hero, pos, reach + 400), 275, reach, 1.0)
	if not x then
		ext.kisses_stop(hero, t)
		return true
	end
	local aim = Vector(x, y, pos.z)
	if not ext.kisses_aim or (ext.kisses_aim - aim):Length2D() > 95 then
		if order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, aim, nil, true) then ext.kisses_aim = aim end
	end
	return true
end

function ext.satanic_step(hero, t, target)
	if not ui.items:Get() or shared.dc_dodger_pending or hp_frac(hero) >= 0.62 or t < (ext.satanic_t or -99) + 0.45 then return false end
	local lc = ext.last_cmd
	if not target or not target.npc or not lc or lc.target ~= target.npc or t - (lc.t or -99) > 0.1 then return false end
	if NPC.HasModifier(hero, "modifier_item_satanic_unholy") or NPC.HasModifier(hero, "modifier_item_satanic_active") then return false end
	local ms = Enum.ModifierState
	if NPC.IsStunned(hero) or NPC.HasState(hero, ms.MODIFIER_STATE_MUTED) or NPC.HasState(hero, ms.MODIFIER_STATE_DISARMED) then return false end
	local it = NPC.GetItem(hero, "item_satanic", false)
	if not it or not ext.in_main_slots(hero, it) or not Ability.IsCastable(it, NPC.GetMana(hero)) then return false end
	if Ability.CastNoTarget(it, false, ext.enabled(), true, TAG) == false then return false end
	ext.satanic_t = t
	log("item", "item_satanic", "paired swing")
	return true
end

function ext.jam_breakout(hero, t, units, range, no_hit)
	if not ui.fight:Get() or t < (ext.jam_retry or 0) then return false end
	ext.jam_retry = t + 0.65
	if ui.items:Get() then
		for _, nm in ipairs({"item_phase_boots", "item_spider_legs"}) do
			local it = NPC.GetItem(hero, nm, false)
			if it and ext.in_main_slots(hero, it) and not NPC.HasModifier(hero, "modifier_" .. nm .. "_active")
				and Ability.IsCastable(it, NPC.GetMana(hero)) and Ability.CastNoTarget(it, false, ext.enabled(), true, TAG) ~= false then
				log("jam breakout", nm)
				return false
			end
		end
	end
	if no_hit then return false end
	local p = Entity.GetAbsOrigin(hero)
	local reach = math.min(240, range)
	local best, bhp
	for _, u in ipairs(units) do
		if u.npc and u.visible ~= false and not u.decoy and fight.dist(p.x, p.y, u.x, u.y) <= reach + (u.hull or 24)
			and (not bhp or (u.hp or 0) < bhp) then
			best, bhp = u, u.hp or 0
		end
	end
	if best and order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, best.npc) then
		log("jam breakout", "make gap")
		return true
	end
	return false
end

function ext.lc_arena(hero, t)
	if ext.arena_check and t < ext.arena_check and t >= ext.arena_check - 0.12 then return ext.arena end
	ext.arena_check = t + 0.12
	local team = Entity.GetTeamNum(hero)
	for _, mate in ipairs(fight.heroes()) do
		if Entity.IsAlive(mate) and Entity.GetTeamNum(mate) == team and not NPC.IsIllusion(mate)
			and (NPC.GetUnitName(mate) or ""):find("legion_commander", 1, true)
			and (NPC.HasModifier(mate, "modifier_legion_commander_gladiators_unite") or NPC.HasModifier(mate, "modifier_dark_carnival_gladiators_unite")) then
			if not ext.arena or ext.arena.owner ~= mate then
				local ab = NPC.GetAbility(mate, "legion_commander_gladiators_unite") or NPC.GetAbility(mate, "legion_commander_gladiators_unite_dc")
				local r = ab and Ability.GetLevelSpecialValueFor(ab, "radius", math.max(1, Ability.GetLevel(ab))) or 0
				local c = Entity.GetAbsOrigin(mate)
				ext.arena = {owner = mate, x = c.x, y = c.y, r = r > 150 and r or 700}
			end
			return ext.arena
		end
	end
	ext.arena = nil
	return nil
end

function ext.formation_focus(hero, units, pos, hp, t, rush, range)
	run.frontline = false
	if not (ui.arena_tactics and ui.arena_tactics:Get()) or rush or hp < 0.40 or fight.brawl or spot.active or run.in_airlock
		or backstage_open() or (run.encounter or ""):find("^bonus_") then return nil end
	run.frontline = ext.FRONTLINE[(hero_key(hero):gsub("_dc$", ""))] == true
	local arena = ext.lc_arena(hero, t)
	if arena and fight.dist(pos.x, pos.y, arena.x, arena.y) <= arena.r + 320 then
		local best, cost
		for _, u in ipairs(units) do
			if u.npc and u.visible ~= false and not (u.decoy or u.attack_only or u.prio_destroy) and Entity.IsAlive(u.npc)
				and fight.dist(arena.x, arena.y, u.x, u.y) <= arena.r - 8 then
				local d = fight.dist(pos.x, pos.y, u.x, u.y)
				local walk = math.max(0, d - range - (u.hull or 24))
				local hits = math.min(10, math.max(1, (u.hp or 1) / 160))
				local s = walk * 1.35 + d * 0.18 + hits * 68
				if walk < 1 then s = s - 260 end
				if arena.victim == u.npc then s = s - 132 end
				if hits <= 1.15 then s = s - 178 end
				if not cost or s < cost then best, cost = u, s end
			end
		end
		arena.victim = best and best.npc
		if best then return best end
	end
	if not run.frontline then return nil end
	local best, bd
	for _, u in ipairs(units) do
		local d = fight.dist(pos.x, pos.y, u.x, u.y)
		if d < 1450 and u.big and u.visible ~= false and not u.decoy and (not bd or d < bd) then best, bd = u, d end
	end
	return best
end

function plates.approach_lane(hero, pos, goal, anchor, t)
	if not goal or (goal - pos):Length2D() < 420 or run.backstage_since or run.in_airlock
		or shared.dc_dodger_pending or shared.dc_spotlight_active or t < (shared.dodge_until or 0) + 0.25
		or NPC.IsStunned(hero) or NPC.IsChannellingAbility(hero) then
		run.lane_watch = nil
		return nil
	end
	local a = run.lane_watch
	if not a or a.enc ~= run.encounter or a.hero ~= hero or t < a.last or t - a.last > 0.62 then
		run.lane_watch = {enc = run.encounter, hero = hero, from = pos, since = t, last = t, goal = goal}
		return nil
	end
	a.last = t
	if a.pt then
		if (pos - a.pt):Length2D() > 75 and t < a.expires and ((goal - a.goal):Length2D() < 990 or (a.pt - goal):Length2D() < (pos - goal):Length2D())
			and plates.clear_line_wide(pos, a.pt, 20)
			and (not shared.danger_at or (shared.danger_at(a.pt.x, a.pt.y) or 0) <= 0) then
			return a.pt
		end
		a.pt, a.from, a.since = nil, pos, t
		return nil
	end
	local moved = (pos - a.from):Length2D()
	if moved > 370 or ((a.from - goal):Length2D() - (pos - goal):Length2D() > 250 and moved > 250) then
		a.from, a.since, a.goal = pos, t, goal
		return nil
	end
	if t - a.since < 1.55 then return nil end
	local function usable(p)
		if not p then return nil end
		local d = (p - pos):Length2D()
		if d < 195 or d > 640 or (a.rejected and (p - a.rejected):Length2D() < 105) or not plates.clear_line_wide(pos, p, 20) then return nil end
		if shared.danger_at and (shared.danger_at(p.x, p.y) or 0) > 0 then return nil end
		return p
	end
	local function on_route(dest)
		if not dest or (dest - pos):Length2D() < 360 then return nil end
		local best
		for _, p in ipairs(GridNav.BuildPath(pos, dest, false) or {}) do
			local d = (p - pos):Length2D()
			if d > 640 then
				local s = math.min(1, 420 / d)
				best = best or usable(Vector(pos.x + (p.x - pos.x) * s, pos.y + (p.y - pos.y) * s, pos.z))
				break
			end
			if usable(p) then best = p end
		end
		return best
	end
	a.from, a.since, a.goal = pos, t, goal
	local pt = on_route(goal) or on_route(anchor or run.exit_last)
	if not pt then
		a.side = -(a.side or 1)
		pt = usable(pick_skirt_detour(pos, goal, a.side))
	end
	if not pt then return nil end
	run.walk_direct, run.walk_detour, run.nav_stick, run.walk_osc, run.path = nil, nil, nil, nil, nil
	a.pt, a.rejected = pt, pt
	a.expires = t + math.max(0.9, math.min(1.95, (pt - pos):Length2D() / math.max(160, NPC.GetMoveSpeed(hero) or 300) + 0.30))
	log("approach detour", string.format("%.0f,%.0f via %.0f,%.0f", pos.x, pos.y, pt.x, pt.y))
	return pt
end

local REVIVE_RINGS = {0, 260, 560, 950, 1450, 2100, 2900, 3600}
local function revive_goal(hero)
	if run.arrow and backstage_open() then return run.arrow, true end
	local exit = exit_spot(hero)
	if exit then
		if backstage_open() then return exit, true end
		return hold_spot(exit), false
	end
	if run.hold and run.hold.pos then return run.hold.pos, false end
	local hint = hint_spot(hero)
	if hint then return hint, false end
	if spot.active and spot.best then return spot.best, false end
	return nil, false
end

local function revive_spot(hero, center, rings, goal, goal_w, units)
	units = units or fight.enemies(hero, center, 4500)
	local best, best_c
	local z = center.z or Entity.GetAbsOrigin(hero).z
	for _, r in ipairs(rings) do
		for _, a in ipairs(r == 0 and {0} or RING) do
			local x, y = center.x + math.cos(a) * r, center.y + math.sin(a) * r
			if GridNav.IsTraversable(Vector(x, y, z)) and not shared.blocked_at(x, y) then
				local c = closed_cost(x, y, z)
				if shared.danger_at then c = c + (shared.danger_at(x, y) or 0) * 5 end
				for _, u in ipairs(units) do
					local d = fight.dist(x, y, u.x, u.y)
					if d < 950 then c = c + (u.weight or 1) * (950 - d) / 340 end
				end
				if goal then c = c + fight.dist(x, y, goal.x, goal.y) / (goal_w or 120) end
				if not best_c or c < best_c then best, best_c = Vector(x, y, z), c end
			end
		end
	end
	return best, best_c
end

local function pick_revive(hero)
	local ab = NPC.GetAbility(hero, "dark_carnival_respawn")
	if not ab or Ability.IsHidden(ab) or Ability.GetCooldown(ab) > 0 then return end
	local t = now()
	if run.revive_cast == "done" then
		if t - (run.revive_done_at or run.revive_at or t) < 12 then return end
		run.revive_cast = nil
		run.revive_step = 0
		log("revive: still dead after 12s, retrying toward exit")
	end
	local rt = run.revive_target
	if rt and run.revive_cast and run.revive_cast ~= "done" then
		local cur = Entity.GetAbsOrigin(hero)
		if (cur - rt.from):Length2D() > 300 and (cur - rt.to):Length2D() < 260 then
			run.revive_cast, run.revive_done_at, run.revive_target = "done", t, nil
			log("revive: body moved to the chosen spot, treating as used")
			return
		end
	end
	if run.revive_cast and t - (run.revive_at or t) < 1.75 then return end

	local fell = Entity.GetAbsOrigin(hero)
	local goal, gate_open = revive_goal(hero)
	local enc_r = string.lower(run.encounter or "")
	local enc_boss = false
	for _, kw in ipairs({"boss", "cogliacci", "automaton", "puppet", "finale", "ringmaster", "king"}) do
		if enc_r:find(kw, 1, true) then enc_boss = true break end
	end
	local live_b = spot.boss and Entity.IsEntity(spot.boss) and Entity.IsAlive(spot.boss) and spot.is_boss_unit(NPC.GetUnitName(spot.boss), nil)
	local boss_mode = (wants("DefeatBoss") or enc_boss or live_b) and not gate_open and not (wants("Survive") and not wants("DefeatBoss"))
	local boss_mid = boss_mode and spot.arena_center(hero, fell) or nil
	if boss_mid then
		goal = boss_mid
		log("revive: boss stage -> anchoring to arena center", string.format("%.0f,%.0f", boss_mid.x, boss_mid.y))
	end
	local step = (run.revive_step or 0) + 1
	if step > 6 then step = 1 end
	run.revive_step = step

	local team = Entity.GetTeamNum(hero)
	local fwd_ally, fwd_score = nil, math.huge
	for _, u in ipairs(fight.heroes()) do
		if u ~= hero and Entity.IsAlive(u) and Entity.GetTeamNum(u) == team and NPC.IsHero(u) and not NPC.IsIllusion(u) then
			local up = Entity.GetAbsOrigin(u)
			local sc = goal and (up - goal):Length2D() or -(up - fell):Length2D()
			if sc < fwd_score then fwd_ally, fwd_score = up, sc end
		end
	end

	local best, best_c, tag_name
	local function try_step(s)
		if s == 1 and goal then
			local anchor = goal
			if not gate_open and (goal - fell):Length2D() > 350 then
				local d = (fell - goal):Length2D()
				anchor = Vector(goal.x + (fell.x - goal.x) / d * 240, goal.y + (fell.y - goal.y) / d * 240, goal.z)
			end
			local rings = gate_open and {0, 140, 280, 460, 680, 950} or {160, 340, 560, 820, 1150}
			local b, bc = revive_spot(hero, anchor, rings, goal, gate_open and 65 or 95)
			return b, bc, "exit"
		elseif s == 2 and goal and (goal - fell):Length2D() > 900 then
			local d = (fell - goal):Length2D()
			local inset = math.min(1150, d * 0.35)
			local mid = Vector(goal.x + (fell.x - goal.x) / d * inset, goal.y + (fell.y - goal.y) / d * inset, goal.z)
			local b, bc = revive_spot(hero, mid, {0, 240, 520, 850, 1250}, goal, 95)
			return b, bc, "exit_near"
		elseif s == 3 and fwd_ally then
			local b, bc = revive_spot(hero, fwd_ally, {180, 380, 650, 980}, goal or fwd_ally, 110)
			return b, bc, "ally_fwd"
		elseif s == 4 and goal and (goal - fell):Length2D() > 1200 then
			local half = Vector((fell.x + goal.x) * 0.5, (fell.y + goal.y) * 0.5, fell.z)
			local b, bc = revive_spot(hero, half, {0, 280, 600, 1000, 1450}, goal, 105)
			return b, bc, "half_exit"
		elseif s == 5 then
			local b, bc = revive_spot(hero, fell, REVIVE_RINGS, goal, 100)
			return b, bc, "far_to_exit"
		else
			local b, bc = revive_spot(hero, fell, {0, 220, 460, 760}, goal, 140)
			return b, bc, "near"
		end
	end

	for off = 0, 5 do
		local s = ((step - 1 + off) % 6) + 1
		best, best_c, tag_name = try_step(s)
		if best then
			run.revive_step = s
			break
		end
	end
	if not best then return end
	if order(ORDER.DOTA_UNIT_ORDER_CAST_POSITION, nil, best, ab) == false then return end
	run.revive_cast, run.revive_at = tag_name, t
	run.revive_target = {from = fell, to = best}
	local goal_lbl = boss_mid and "arena" or "exit"
	local dex = goal and string.format(", %.0f from %s", (best - goal):Length2D(), goal_lbl) or ""
	log("revive spot", string.format("[%s] %.0f,%.0f (%.0f from body%s, cost %.1f)",
		tag_name, best.x, best.y, (best - fell):Length2D(), dex, best_c))
end

function ext.marci_follow(hero, t)
	if not ui.fight:Get() or run.in_airlock or run.dialog or spot.active or backstage_open()
		or not NPC.HasModifier(hero, "modifier_marci_grapple_dc_holding") then return false end
	local ab = NPC.GetAbility(hero, "marci_grapple_throw_dc")
	if not ab or Ability.IsHidden(ab) or (Ability.GetLevel(ab) or 0) <= 0 or not Ability.IsCastable(ab, NPC.GetMana(hero)) then return false end
	local pos = Entity.GetAbsOrigin(hero)
	if #fight.enemies(hero, pos, 1350) > 0 then return false end
	if t < (run.marci_throw_at or 0) then return true end
	local fx, fy = 1, 0
	local ok_r, rot = pcall(Entity.GetRotation, hero)
	if ok_r and rot then
		local fw = rot:GetForward()
		if fw and (fw.x ~= 0 or fw.y ~= 0) then fx, fy = fw.x, fw.y end
	end
	local dest = pos
	for _, dd in ipairs({435, 245}) do
		local p = Vector(pos.x + fx * dd, pos.y + fy * dd, pos.z)
		if GridNav.IsTraversable(p) then
			dest = p
			break
		end
	end
	run.marci_throw_at = t + 0.42
	Ability.CastPosition(ab, dest, false, ext.enabled(), true, TAG)
	log("marci: throw without visible units")
	set_task("fight", "marci throw")
	return true
end

function ext.supernova_wait(hero, t)
	local ms = Enum.ModifierState
	local egg = NPC.HasModifier(hero, "modifier_item_dark_carnival_relic_supernova_egg")
	local removed = not egg and ms and ((ms.MODIFIER_STATE_OUT_OF_GAME and NPC.HasState(hero, ms.MODIFIER_STATE_OUT_OF_GAME))
		or (ms.MODIFIER_STATE_INVULNERABLE and NPC.HasState(hero, ms.MODIFIER_STATE_INVULNERABLE)
			and ms.MODIFIER_STATE_COMMAND_RESTRICTED and NPC.HasState(hero, ms.MODIFIER_STATE_COMMAND_RESTRICTED)))
	local enc = run.encounter or ""
	local expected = not (run.in_airlock or run.in_vestibule or (run.dialog and run.dialog.npc == SHOPKEEPER)
		or enc:find("^bonus_") or enc:find("^sideshow_") or enc:find("^minigame_"))
		and (egg or (removed and ext.has_relic(hero, "supernova"))) and Entity.IsAlive(hero)
	local gate = run.supernova_gate
	if not expected then
		run.supernova_gate = nil
	elseif not gate or gate.hero ~= hero or t < gate.at or (egg and not gate.confirmed) then
		gate = {hero = hero, at = t, confirmed = egg}
		run.supernova_gate = gate
	end
	if expected and t - gate.at <= 6.5 then
		if run.supernova ~= hero then
			ext.release_dodge()
			run.supernova, run.last_move, run.path, run.progress = hero, nil, nil, nil
			set_task("hold", egg and "Supernova egg" or "Supernova state")
		end
		return true
	end
	if run.supernova then
		run.supernova, run.next_think, run.last_move, run.progress, run.path = nil, 0, nil, nil, nil
	end
	return false
end

function side.uni_note(data)
	if not (data and data.identifier == "dark_carnival_unicycle" and run.on and run._ui_en and ui.sideshows:Get()
		and data.order == ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION and (not data.npc or data.npc == Heroes.GetLocal())) then return end
	local t = now()
	local w = side.uni_watch
	if not w or t < w.last or t - w.last > 1.4 then
		w = {orders = 0, last = t}
		side.uni_watch = w
	end
	w.last, w.orders = t, w.orders + 1
	local p = data.position
	if p and (p.x ~= 0 or p.y ~= 0) then w.target = Vector(p.x, p.y, p.z or 0) end
end

function side.uni_block(data)
	local w = side.uni_watch
	local t = now()
	return w ~= nil and w.goal ~= nil and w.tick ~= nil and t >= w.tick and t - w.tick < 0.3
		and run.on and ui.sideshows:Get() and (not ui.uni_unstick or ui.uni_unstick:Get()) and data ~= nil
		and data.identifier == "dark_carnival_unicycle" and data.order == ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION
		and t < w.until_t and not combo_held()
		and not Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE1) and not Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE2)
end

function side.uni_unyield(t)
	local y = ext.uni_yield
	if y and shared.dodge_until == y and t < y and t >= (ext.other_yield or 0) then
		shared.dodge_until = t
	end
end

function side.uni_unstick(hero, t)
	local w = side.uni_watch
	if not w then return false end
	if t < w.last or t - w.last > 1.4 or run.in_airlock or side.uni_done
		or not ui.sideshows:Get() or (ui.uni_unstick and not ui.uni_unstick:Get()) or (ui.ported_extra and not ui.ported_extra:Get())
		or not Entity.IsAlive(hero) or hero_restricted(hero)
		or Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE1) or Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE2) then
		side.uni_watch = nil
		return false
	end
	local pos = Entity.GetAbsOrigin(hero)
	if w.goal and t < w.until_t then
		side.uni_unyield(t)
		local drive = (pos - w.goal):Length2D() > 65 and t >= (shared.dodge_until or 0) and t >= (shared.cog_until or 0)
		w.tick = drive and t or nil
		if drive and t >= w.next then
			w.next = t + 0.18
			run.last_move = nil
			move_to(w.goal, false)
		end
		return true
	end
	if w.goal or not w.base or (pos - w.base):Length2D() > 155 then
		w.base, w.since, w.goal, w.orders = pos, t, nil, 0
		return false
	end
	if t - w.since < 3.2 or w.orders < 6 then return false end
	w.since, w.orders = t, 0
	local dest = w.target
	if not dest or (dest - pos):Length2D() < 60 then dest = exit_spot(hero) end
	if not dest then return false end
	local a = math.atan(dest.y - pos.y, dest.x - pos.x)
	w.sign = -(w.sign or -1)
	for _, angle in ipairs({1.35, -1.35, 1.95, -1.95, 2.6, -2.6}) do
		local dir = a + angle * w.sign
		local x, y = pos.x + 320 * math.cos(dir), pos.y + 320 * math.sin(dir)
		if walkable(x, y, pos.z, pos.x, pos.y, t)
			and (not shared.danger_at or (shared.danger_at(x, y) or 0) <= 0) then
			w.goal, w.until_t, w.next, w.tick = Vector(x, y, pos.z), t + 0.9, t + 0.18, t
			run.last_move = nil
			side.uni_unyield(t)
			log("unicycle: wall detour", math.floor(x), math.floor(y))
			move_to(w.goal, false)
			return true
		end
	end
	return false
end

function ext.invoker_upgrade(hero, t)
	if not ui.fight:Get() or not ui.items:Get() or run.dialog
		or spot.active or shared.dc_spotlight_active or shared.dc_dodger_pending or t < (shared.dodge_until or 0)
		or (run.swing and t < (run.swing.release or 0)) or t < (run.next_order or 0) or hero_restricted(hero) then return false end
	local ok, _, delay = pcall(fight.invoker_pick_aghanim, hero, TAG)
	if not ok or not delay then return false end
	run.next_order, run.last_move = t + delay, nil
	return true
end

local function think(hero)
	if not Entity.IsAlive(hero) then
		set_task("dead")
		run.was_dead = true
		if ui.fight:Get() or ui.objectives:Get() then pick_revive(hero) end
		return
	end
	if run.was_dead then
		run.was_dead, run.revived, run.revive_cast, run.revive_step, run.revive_done_at = false, now(), nil, 0, nil
	end
	if ui.level:Get() and level_up(hero) then return end
	if outpost_chan_guard(hero) then return end
	if fight.busy(hero) then return end
	if run._is_invoker and ext.invoker_upgrade(hero, now()) then return end
	if ui.exp_tactics:Get() and ext.marci_follow(hero, now()) then return end
	if ui.fight:Get() and fight.recall_chakram(hero, TAG, ext.enabled()) then
		log("recall chakram")
		return
	end
	if handle_dialog(hero) then return end
	if Entity.IsAlive(hero) and not run.in_airlock and not run.in_vestibule and not backstage_open() and ui.fight:Get() and wants("DefeatBoss") and not run.survive_boss
		and (now() - (run.last_order_t or 0)) > 4.0 and #fight.enemies(hero, Entity.GetAbsOrigin(hero), 3400) == 0 then
		local pos_w = Entity.GetAbsOrigin(hero)
		local step_w = spot.arena_center(hero, pos_w) or hint_spot(hero)
		if step_w and (step_w - pos_w):Length2D() > 120 then
			log("anti-afk watchdog: 4s without orders on a quiet boss room, stepping in")
			set_task("approach")
			walk_to(step_w, false)
		end
	end
	if run.in_airlock then
		run.safe, run.hold = nil, nil
		if hero_key(hero):lower():find("largo", 1, true) ~= nil and fight.largo_idle then
			fight.largo_idle(hero, TAG, ext.enabled())
		end
		if not airlock_step(hero) then set_task("idle") end
	else
		stage_step(hero)
	end
end

function selfplay.OnUpdateEx()
	ext.tick_session()
end

local function selfplay_on_update_body()
	if not ui.enable:Get() then
		ext.release_dodge()
		ext.chg_dodger(false)
		run._ui_en = false
		run.route_grid = nil
		run.on, run.armed = false, false
		shared.sp_on = false
		ext.leave_countdown_at, ext.sess_want_leave = nil, false
		set_task("off")
		return
	end
	run._ui_en = true
	if not run.armed then run.on, run.armed = true, true end
	if ui.key:IsPressed() then
		run.on = not run.on
		if not run.on and (ext.leave_countdown_at or ext.sess_safe or ext.sess_want_leave) then
			ext.leave_countdown_at = nil
			ext.sess_safe = false
			ext.sess_want_leave = false
			Log.Write("[SelfPlay] Авто-выход отменён пользователем (пауза).")
		end
	end
	shared.sp_on = run.on
	if not run.on or not in_mode() then
		ext.release_dodge()
		ext.chg_dodger(false)
		ext.wr_post, run.combat_approach = nil, nil
		run.route_grid = nil
		set_task("off")
		return
	end
	local hero = Heroes.GetLocal()
	if not hero or not Entities.Contains(hero) then return end
	local t = now()
	if run.route_grid and t >= run.route_until then run.route_grid = nil end
	local hidx = Entity.GetIndex(hero)
	if run._hero_idx and (run._hero_idx ~= hidx or t < (run._hero_gt or t) - 5) then
		log("new match or hero detected, resetting run state")
		selfplay.OnGameEnd()
		run._hero_idx, run._hero_gt = hidx, t
		return
	end
	run._hero_idx, run._hero_gt = hidx, t
	if run._is_largo_idx ~= hidx then
		run._is_largo_idx = hidx
		local hkl = hero_key(hero):lower()
		run._is_largo = hkl:find("largo", 1, true) ~= nil
		run._is_invoker = hkl:find("invoker", 1, true) ~= nil
		run._is_bex = hkl:find("bex", 1, true) ~= nil
	end
	local alive = Entity.IsAlive(hero)
	local globe = alive and shared.globe_active(hero)
	local wheels = alive and not globe and shared.cog_wheels(hero, t)
	if (globe and true or false) ~= (run.globe_was == true) then
		local gp = Entity.GetAbsOrigin(hero)
		if globe then
			run.globe_was, run.globe_from, run.globe_at = true, gp, t
			log("globe", "mount", NPC.HasModifier(hero, "modifier_dark_carnival_rolling_globe_on_ball") and "ball" or "dash")
		else
			log("globe", "dismount", string.format("%.1fs moved %.0f", t - (run.globe_at or t), run.globe_from and (gp - run.globe_from):Length2D() or 0))
			run.globe_was, run.globe_from, run.globe_at = nil, nil, nil
			run.path, run.progress, run.walk_detour = nil, nil, nil
		end
	end
	if alive and not globe and not combo_held() and ui.fight:Get() and (wheels or PILOT.yielding(t)) and ext.reason ~= "manual"
		and (type(DODGER_SLEEPS) ~= "table" or (tonumber(DODGER_SLEEPS.ALL) or 0) <= t)
		and (Entity.GetHealth(hero) or 0) < 0.35 * math.max(1, Entity.GetMaxHealth(hero) or 1) then
		local ro = run._rd_opts or {}
		run._rd_opts = ro
		ro.items = ui.items:Get()
		ro.allow_spell = spell_user_enabled
		ro.in_airlock = run.in_airlock
		ro.burst_guard = false
		ro.self_only = true
		local used = fight.reactive_defense_tick(hero, TAG, ext.enabled(), ro)
		ro.self_only = nil
		if used then return end
	end
	ext.custom_live = ext.custom() and alive and not globe and not combo_held() and not run.in_airlock and not ext.charging(hero, t)
		and not (ext.reason == "manual" and t < (shared.dodge_until or 0)) and (t >= (ext.dc_mg_until or 0) or ext.dc_mg_until - t > 1)
	if not ext.custom_live then ext.release_dodge() end
	if alive and not globe and not wheels and not combo_held() then
		local yld = PILOT.yielding(t)
		if not yld and t >= (shared.cog_until or 0) and t >= (shared.dodge_until or 0) and ui.fight:Get()
			and (t >= (run.next_order or 0) or (Entity.GetHealth(hero) or 0) < 0.35 * math.max(1, Entity.GetMaxHealth(hero) or 1)) then
			local ro = run._rd_opts or {}
			run._rd_opts = ro
			ro.items = ui.items:Get()
			ro.allow_spell = spell_user_enabled
			ro.in_airlock = run.in_airlock
			ro.burst_guard = not fight.brawl
			ro.ally_wind = ui.ally_wind:Get()
			if fight.reactive_defense_tick(hero, TAG, ext.enabled(), ro) then
				run.next_order = math.max(run.next_order or 0, t + 0.1)
				return
			end
		end
		if ext.custom_live then
			local dd = run._dodger
			if not dd then dd = __require("assets.dc_dodger") run._dodger = dd end
			local dctx = run._dctx
			if not dctx then dctx = {} run._dctx = dctx end
			local sb = shared.stage_boss
			dctx.is_boss = sb ~= nil and Entity.IsEntity(sb) and Entity.IsAlive(sb)
			dctx.attack_shields = ui.fight:Get() and not run.survive_boss and (wants("DefeatBoss") or (run.encounter or ""):find("sven_automaton", 1, true) ~= nil)
			dctx.items = ui.items:Get()
			dctx.encounter = run.encounter
			dctx.in_airlock = run.in_airlock
			dctx.in_vestibule = run.in_vestibule == true
			dctx.finale_commit = t < (run.finale_commit_until or 0)
			dctx.dialog = run.dialog
			dctx.diff = math.min(5, math.max(1, tonumber(STATS.read_difficulty()) or 1))
			dctx.attack_range = (NPC.GetAttackRange(hero) or 180) + (NPC.GetAttackRangeBonus(hero) or 0)
			dctx.save_until = fight.reactive_cast_until and fight.reactive_cast_until(hero, t) or 0
			dctx.rush_door, dctx.exit_x, dctx.exit_y = false, nil, nil
			if (run.backstage_since or run.backstage_event) and backstage_open() and ui.objectives:Get() then
				local door = run.arrow or run.exit_last
				if door then
					dctx.exit_x, dctx.exit_y = door.x, door.y
					if (door - Entity.GetAbsOrigin(hero)):Length2D() <= 540 and hp_frac(hero) > 0.25 then dctx.rush_door = true end
				end
			end
			local an, sw = run.anim, run.swing
			if an and t < an.t + an.point then
				dctx.swing_rem = an.t + an.point - t
			elseif sw and sw.in_range and t < (sw.release or 0) then
				dctx.swing_rem = sw.release - t
			else
				dctx.swing_rem = 0
			end
			local kiting = run.task == "kite" or t < (shared.kiting_until or 0)
			dctx.kiting, dctx.kite_x, dctx.kite_y = kiting, nil, nil
			if kiting then
				local kp = (run.last_move and run.last_move.pos) or run.spot
				if kp and kp.x and kp.y then dctx.kite_x, dctx.kite_y = kp.x, kp.y end
			end
			local te = spot.boss
			if not (te and Entity.IsEntity(te) and Entity.IsAlive(te)) then
				te = not kiting and sw and sw.target or nil
				if te and not (Entity.IsEntity(te) and Entity.IsAlive(te)) then te = nil end
			end
			dctx.target_x, dctx.target_y = nil, nil
			if te then
				local ok_bp, bp = pcall(Entity.GetAbsOrigin, te)
				if ok_bp and bp then dctx.target_x, dctx.target_y = bp.x, bp.y end
			end
			local took = dd.tick(hero, dctx)
			if dd.last_reason == "minigame" or dd.last_reason == "minigame_mod" then
				ext.dc_mg_until = t + 1
				ext.release_dodge()
			else
				ext.chg_dodger(true)
				if took then
					if dd.issued_step and ext.kisses_stop(hero, t) and dd.step_dest then
						order(dd.step_order or ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, dd.step_dest, nil, true)
					end
					ext.dodge_step(t, dd.issued_step)
					if (dd.issued_step or NPC.IsRunning(hero)) and (ui.ported_extra == nil or ui.ported_extra:Get()) then ext.abyss_step(hero, t, dd.issued_step) end
					if not run._was_dc_dodge then run.next_dodge_cast = math.max(run.next_dodge_cast or 0, t + 0.12) end
					run._was_dc_dodge = true
					set_task("dodge", dd.last_reason)
					if ui.fight:Get() and t >= (run.next_dodge_cast or 0) and NPC.IsRunning(hero) then
						run.next_dodge_cast = t + 0.16
						dodge_cast(hero)
					end
					return
				elseif run._was_dc_dodge then
					ext.resume_after_dodge(t)
				end
			end
		end
		ext.port_clock(t)
		if not yld and ui.fight:Get() and not run.in_airlock and not run.dialog then
			if (ui.ported_extra == nil or ui.ported_extra:Get()) then
				ext.abyss_step(hero, t, false)
				if ext.kisses_step(hero, t) then return end
			end
		end
		if run._is_largo and fight.largo_beat_tick then
			if not yld then fight.largo_beat_tick(hero, TAG, ext.enabled()) end
		elseif run._is_invoker and fight.invoker_fast_tick then
			if not yld then fight.invoker_fast_tick(hero, TAG, ext.enabled()) end
		elseif run._is_bex and fight.bex_check_shriek_stop and NPC.IsChannellingAbility(hero) then
			local pos_b = Entity.GetAbsOrigin(hero)
			fight.bex_check_shriek_stop(hero, fight.enemies(hero, pos_b, 1050), TAG, ext.enabled(), shared.danger_at)
		elseif ui.fight:Get() and NPC.IsChannellingAbility(hero) then
			fight.check_channel_stop(hero, TAG, ext.enabled(), shared.danger_at, spell_user_enabled)
		end
	end
	if alive and not globe and not wheels and not combo_held() and ui.fight:Get() and t >= (run.next_order or 0) and not PILOT.yielding(t)
		and NPC.GetUnitName(hero):find("crystal_maiden", 1, true) and ui.exp_tactics:Get() and plates.cm_cycle(hero, t) then return end
	if fight.aw_clone_tick and not globe and not run.in_airlock and not combo_held() and ui.fight:Get()
		and (not alive or wheels or PILOT.yielding(t)) then
		fight.aw_clone_tick(hero, TAG, ext.enabled(), PILOT.spell_ok, PILOT.brain_item_ok)
	end
	if fight.meteor_wait(hero, t) and not (run.in_airlock or backstage_open()) then shared.boss_active_at = os.clock() return end
	if t < run.next_think then return end
	run.next_think = t + 0.1
	run._ui_debug = ui.debug:Get()
	do
		local bh = Entity.GetHealth(hero) or 0
		if Entity.IsAlive(hero) and run.burst_hp and bh < run.burst_hp then
			local blost = run.burst_hp - bh
			if blost > (run.burst_v or 0) or t - (run.burst_t or -99) > 10 then run.burst_v, run.burst_t = blost, t end
			run.hit_at = t
		end
		run.burst_hp = Entity.IsAlive(hero) and bh or nil
	end
	if run.jr then
		local jr, jp = run.jr, Entity.GetAbsOrigin(hero)
		local jdt = t - (jr.tick_at or t)
		jr.tick_at = t
		if jdt > 0 and jdt < 1 and alive and (run.task == "fight" or run.task == "boss" or run.task == "kite" or run.task == "strafe") then
			jr.combat = (jr.combat or 0) + jdt
			local age = t - (fight.last_cast_at or -99)
			if age >= 0 and age < 0.5 then jr.casting = (jr.casting or 0) + jdt
			elseif not NPC.IsAttacking(hero) and not NPC.IsChannellingAbility(hero) then jr.quiet = (jr.quiet or 0) + jdt end
		end
		if jdt > 0 and jdt < 1 and jr.px and (jp.x - jr.px) ^ 2 + (jp.y - jr.py) ^ 2 < 100 and not NPC.IsAttacking(hero) then
			jr.idle = jr.idle + jdt
			jr.it = jr.it or {}
			local itk = run.task or "?"
			jr.it[itk] = (jr.it[itk] or 0) + jdt
		end
		jr.px, jr.py = jp.x, jp.y
		local jalive = Entity.IsAlive(hero)
		local jhp = Entity.GetHealth(hero) or 0
		if jalive and jr.hp and jhp < jr.hp then
			local lost = jr.hp - jhp
			if not jr.ev then
				jr.dmg = jr.dmg + lost
				local jt = run.task or "?"
				jr.src[jt] = (jr.src[jt] or 0) + lost
			end
		end
		local hp_before = jr.hp
		jr.hp = jalive and jhp or nil
		if jr.alive and not jalive then
			jr.deaths = jr.deaths + 1
			log("j_death", run.encounter or "", "task", run.task, run.detail or "", "focus", run.j_focus_nm or "-",
				string.format("room_dmg %.0f", jr.dmg),
				string.format("hp_before %.2f", (hp_before or 0) / math.max(1, Entity.GetMaxHealth(hero) or 1)),
				run.arrow_hide_at and t - run.arrow_hide_at <= 0.3 and "gate" or "")
			if (run.encounter or ""):lower():find("tight_?rope") then run.rope_skip_until = now() + 20 end
		end
		jr.alive = jalive
	end
	run._ui_side_or_obj = ui.sideshows:Get() or ui.objectives:Get()
	run._ui_spot = (ui.spotlight and ui.spotlight:Get()) == true
	if combo_held() then
		ext.release_dodge()
		ext.chg_dodger(false)
		ext.wr_post = nil
		ext.leave_countdown_at = nil
		set_task("paused")
		return
	end
	ext.check_hopeless_solo(hero, t, spot.boss)
	if ext.check_auto_leave(hero, t) then return end
	read_hud()
	survey_optional(hero)
	if (ui.ported_extra == nil or ui.ported_extra:Get()) and ext.supernova_wait(hero, t) then return end
	if side.uni_unstick(hero, t) then return end
	if Entity.IsAlive(hero) then spot.scan(hero, t) else spot.active, spot.aim, spot.best = false, nil, nil end
	do
		local bn, b = nil, spot.boss
		if not run.in_airlock and b and Entity.IsEntity(b) and Entities.Contains(b) and Entity.IsAlive(b) then
			local ok_bn, nm = pcall(NPC.GetUnitName, b)
			if ok_bn and type(nm) == "string" and nm ~= "" and spot.is_boss_unit(nm, b) then bn = nm end
		end
		shared.boss_active_name, shared.boss_active_at, shared.stage_boss = bn, os.clock(), bn and b or nil
	end
	if ext.enabled() then
		ext.tick(hero, t)
		if globe or not alive then ext.wr_post = nil
		else ext.post_dodge(hero, t, wheels or t < (shared.dodge_until or 0)) end
	end
	if ui.debug:Get() and t >= (run.next_beat or 0) and Entity.IsAlive(hero) then
		run.next_beat = t + 1
		local hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
		local near = fight.enemies(hero, Entity.GetAbsOrigin(hero), 650)
		local exit = exit_spot(hero)
		log("beat", string.format("hp %.0f%% (%d) crowd %.1f limit %.1f lvl %d left %s exit %s", hp * 100, math.floor(Entity.GetHealth(hero) or 0),
			crowd_weight(hero, near, 650), engage_limit(hero, hp), math.floor(NPC.GetCurrentLevel(hero) or 0), tostring(phase_left()),
			exit and string.format("%.0f at %.0f,%.0f me %.0f,%.0f", (exit - Entity.GetAbsOrigin(hero)):Length2D(), exit.x, exit.y,
				Entity.GetAbsOrigin(hero).x, Entity.GetAbsOrigin(hero).y) or "-"))
		log("combat", string.format("think %.1fms swings %d xp %.0f ", run.think_ms or 0, run.attacks or 0, Hero.GetCurrentXP(hero)) .. (run.dbg or ""))
		run.think_ms, run.dbg, run.attacks = 0, nil, 0
		if run.hurt then
			local rows = {}
			for k, v in pairs(run.hurt) do rows[#rows + 1] = {k, v} end
			table.sort(rows, function(a, b) return a[2] > b[2] end)
			local parts = {}
			for i = 1, math.min(4, #rows) do parts[i] = string.format("%s %.0f", rows[i][1], rows[i][2]) end
			log("hurt", table.concat(parts, ", "))
			run.hurt = nil
		end
	end
	if ui.debug:Get() then
		local seen = {}
		for kind, done in pairs(run.objectives) do seen[#seen + 1] = kind .. (done and "+" or "-") end
		table.sort(seen)
		local key = table.concat(seen, " ") .. (run.in_airlock and " [airlock]" or "")
		if key ~= run.last_objectives then
			run.last_objectives = key
			log("objectives", key)
		end
	end
	if globe then
		shared.goal = nil
		run.last_move, run.mv, run.spot, run.flee_lock, run.swing = nil, nil, nil, nil, nil
		run.wd, run.walk_osc = nil, nil
		if side.globe then
			if not side.globe.open then plates.clear_nav_cache() end
			side.globe.open, side.globe.mounted_ever = true, true
			local left = phase_left()
			if left and left > 0 then side.globe.min_left = math.min(side.globe.min_left or left, left) end
		end
		set_task("sideshow", "globe")
		return
	end
	if wheels then
		shared.goal = nil
		run.last_move, run.mv, run.spot, run.flee_lock, run.swing = nil, nil, nil, nil, nil
		if run.task ~= "dodge_ext" then set_task("dodge_ext") end
		PILOT.cog_hit(hero, t)
		return
	end
	if fight.reactive_cast_until then
		local defensive_until = fight.reactive_cast_until(hero, t)
		if defensive_until and defensive_until > t then
			run.next_order = math.max(run.next_order or 0, defensive_until)
		end
	end
	if t < run.next_order then return end
	local xr = Entity.IsAlive(hero) and ext.reason ~= "manual" and t >= (shared.cog_until or 0)
		and t >= (run.greedy_until or 0)
		and (run.backstage_since ~= nil or run.backstage_open or run.arrow ~= nil) and backstage_open()
		and hp_frac(hero) > 0.34
	if xr then
		local enc_l = (run.encounter or ""):lower()
		if enc_l:find("boss", 1, true) or enc_l:find("cogliacci", 1, true) then xr = false end
	end
	if not xr or t - (ext.xr_last or -100) > 1.5 or t < (ext.xr_last or -100) or t < (ext.xr_t or -100) then
		ext.xr_t, ext.xr_d, ext.xr_last = nil, nil, nil
	end
	local ycap = xr and 0.8 or 2.5
	if (shared.dodge_until or 0) > t + ycap then shared.dodge_until = t + ycap end
	if t < (shared.dodge_until or 0) and ext.reason ~= "manual" and ext.safe_no_dodge(t) then
		ext.clear_dodge()
	end
	if t < (shared.dodge_until or 0) and ext.reason ~= "manual" and t < (run.finale_commit_until or 0)
		and Entity.IsAlive(hero) and hp_frac(hero) > 0.34 then
		local door = run.arrow or exit_spot(hero)
		if door and (door - Entity.GetAbsOrigin(hero)):Length2D() <= 440 then ext.clear_dodge() end
	end
	if t < (shared.dodge_until or 0) then
		local broke_stuck = false
		if xr then
			local door = run.arrow or exit_spot(hero)
			if door then
				local dd = (door - Entity.GetAbsOrigin(hero)):Length2D()
				ext.xr_last = t
				if not ext.xr_t or dd <= ext.xr_d - 150 or hero_restricted(hero) then
					ext.xr_t, ext.xr_d = t, dd
				elseif t - ext.xr_t >= (run.arrow and 1.0 or 3.0) then
					log("exit yield breaker", string.format("%.0f -> %.0f in %.1fs", ext.xr_d, dd, t - ext.xr_t))
					ext.xr_t, ext.xr_d = nil, nil
					ext.clear_dodge()
					ext.ignore_until = t + 1.5
					broke_stuck = true
				end
			end
		end
		if not broke_stuck and Entity.IsAlive(hero) and ext.reason ~= "manual" and not hero_restricted(hero) then
			local hpos = Entity.GetAbsOrigin(hero)
			if not ext.stuck_pos or (hpos - ext.stuck_pos):Length2D() > 45 then
				ext.stuck_pos = hpos
				ext.stuck_since = t
			elseif t - (ext.stuck_since or t) >= (((run.encounter or ""):find("cogliacci", 1, true)
				and (not shared.danger_at or (shared.danger_at(hpos.x, hpos.y, true) or 0) <= 0)
				and (type(DODGER_SLEEPS) ~= "table" or (tonumber(DODGER_SLEEPS.ALL) or 0) <= t)) and 1.5 or 4.0) then
				ext.break_n = t - (ext.break_last or -100) <= 30 and (ext.break_n or 0) + 1 or 1
				ext.break_last = t
				local ign = (run.encounter or ""):find("cogliacci", 1, true) and 1.0 or (ext.break_n >= 2 and 6.0 or 2.0)
				Log.Write(string.format("[SelfPlay] Сброс зависшей уступки доджеру Umbrella (герой стоял >4с), пауза %.0fс.", ign))
				ext.clear_dodge()
				ext.ignore_until = t + ign
				broke_stuck = true
			end
		else
			ext.stuck_pos = nil
		end
		if not broke_stuck then
			local dtask = ext.enabled() and (ext.reason == "manual" and "dodge_manual" or "dodge_ext") or "dodge"
			if run.task ~= dtask then log("yield to dodger", dtask) end
			run.last_move = nil
			set_task(dtask)
			if ext.reason ~= "manual" and ui.fight:Get() and not PILOT.cog_hit(hero, t) and t >= (run.next_dodge_cast or 0) then
				run.next_dodge_cast = t + 0.22
				dodge_cast(hero)
			end
			return
		end
	else
		ext.stuck_pos = nil
	end
	local c0 = os.clock()
	if t >= (run.next_ground or 0) then
		run.next_ground = t + 0.3
		mark_ground(hero)
	end
	think(hero)
	if ext.leave_countdown_at then
		set_task("leaving", math.max(1, math.ceil(ext.leave_countdown_at - t)))
	end
	local enc_now = (run.encounter or ""):lower()
	if Entity.IsAlive(hero) and not hero_restricted(hero) and not run.dialog
		and not sready.has_ready_mod(hero)
		and not NPC.HasModifier(hero, "modifier_dark_carnival_mystery_box_in_box")
		and not __hero_channel_like(hero)
		and not (run.task == "sideshow" and tostring(run.detail):sub(1, 7) == "mystery")
		and not enc_now:find("tight_rope", 1, true) and not enc_now:find("rope", 1, true)
		and run.task ~= "hold" and run.task ~= "spotlight_in" and run.task ~= "dodge_manual" and run.task ~= "dodge_ext" then
		local hpos = Entity.GetAbsOrigin(hero)
		local moving = NPC.IsRunning(hero) or fight.busy(hero) or ext.busy_at_rest(hero, t)
			or ((run.task == "fight" or run.task == "optional" or run.task == "kite" or run.task == "evade" or run.task == "breakout" or run.task == "retreat") and ((run.anim and t >= run.anim.t and t - run.anim.t < 1) or NPC.IsAttacking(hero)))
		local wd = run.wd
		if moving or not wd or (hpos - wd.pos):Length2D() > 55 then
			run.wd = {pos = hpos, since = t, nudged = 0}
		elseif t - wd.since > 6.5 and t - (wd.last_reset or 0) > 6.0 then
			wd.last_reset = t
			wd.nudged = (wd.nudged or 0) + 1
			ext.clear_dodge()
			run.last_move, run.path, run.mv, run.progress = nil, nil, nil, nil
			run.plate_spot, run.plate_arrived = nil, nil
			run.plate_direct_until = t + 4.5
			run.walk_direct = nil
			run.explore_pt, run.explore_next, run.explore_steps, run.plate_settled, run.plate_recheck, run.plate_ready_cnt = nil, nil, 0, nil, nil, 0
			sready.cur, sready.arrived = nil, nil
			if side.globe then
				side.globe.tgt, side.globe.explore_pt, side.globe.mount_id, side.globe.mount_since = nil, nil, nil, nil
			end
			run.next_order = 0
			if ui.debug:Get() or wd.nudged == 1 then
				Log.Write(string.format("[SelfPlay] Watchdog: сброс застревания (task=%s, airlock=%s, enc=%s)",
					tostring(run.task), tostring(run.in_airlock), tostring(run.encounter)))
			end
			if run.task == "idle" or ((run.task == "plate" or run.task == "plate_go") and wd.nudged >= 2) then
				local _, rpeers, team_c = plates.ally_info(hero)
				local dest = (rpeers[1] and rpeers[1].pos) or team_c or run.arrow
				if dest and (dest - hpos):Length2D() > 260 then
					move_to(dest, false)
				end
			end
		end
	else
		run.wd = nil
	end
	local spent = (os.clock() - c0) * 1000
	if spent > (run.think_ms or 0) then run.think_ms = spent end
end

function plates.cm_cycle(hero, t)
	local cyc = run.cm_cycle
	local field = NPC.HasModifier(hero, "modifier_crystal_maiden_freezing_field") or NPC.HasModifier(hero, "modifier_crystal_maiden_freezing_field_dc")
	local riding = NPC.HasModifier(hero, "modifier_item_dark_carnival_relic_unicycle_ride")
	local enc = run.encounter or ""
	local mg = enc:find("^bonus_") or enc:find("^sideshow_") or enc:find("^minigame_")
	if not field or mg or run.in_airlock or run.backstage_since then
		run.cm_cycle = nil
		if cyc and cyc.auto and riding and not mg and (cyc.seen or t - cyc.start < 0.7) and t - cyc.start < 13 and not shared.dc_dodger_pending then
			return order(ORDER.DOTA_UNIT_ORDER_STOP) ~= false
		end
		return false
	end
	local scep = NPC.HasModifier(hero, "modifier_item_ultimate_scepter_consumed") or NPC.HasModifier(hero, "modifier_item_ultimate_scepter")
		or (NPC.HasScepter and NPC.HasScepter(hero))
	if not scep or plates.relic_on(hero, "arctic_coat") or run.dialog then return false end
	if not riding and not cyc and not (ui.items:Get() and plates.relic_on(hero, "unicycle")) then return false end
	if not cyc or t < cyc.start or t - cyc.start > 13 then
		cyc = {start = t, auto = false}
		run.cm_cycle = cyc
	end
	if not riding and (cyc.auto or cyc.seen) then
		if cyc.seen or t - (cyc.mount or cyc.start) > 0.7 then cyc.auto, cyc.seen = false, true end
		return false
	end
	if cyc.next and t < cyc.next then return false end
	cyc.next = t + 0.16
	if riding then cyc.seen = true end
	if hp_frac(hero) < 0.40 or shared.dc_dodger_pending or shared.dc_spotlight_active or t < (shared.dodge_until or 0) or backstage_open() then return false end
	local p = Entity.GetAbsOrigin(hero)
	local bodies, best_a, nearest = {}, nil, nil
	for _, u in ipairs(fight.enemies(hero, p, 1550)) do
		if u.npc and u.visible ~= false and not (u.attack_only or u.decoy) and (u.hp or 1) > 0 then
			local dx, dy = u.x - p.x + (u.vx or 0) * 0.32, u.y - p.y + (u.vy or 0) * 0.32
			local d2 = dx * dx + dy * dy
			if d2 < 1550 * 1550 then
				local w = (u.big or u.hero) and 4 or 1
				bodies[#bodies + 1] = {dx = dx, dy = dy, w = w}
				if not nearest or d2 / w < nearest then nearest, best_a = d2 / w, math.atan(dy, dx) end
				if #bodies >= 36 then break end
			end
		end
	end
	if not best_a then return false end
	local len, rad, hp, last = 410, 745, hp_frac(hero), cyc.last
	local frac = math.min(1, 750 * 0.52 / len)
	local cands = {}
	for i = 0, 15 do
		local ang = best_a + math.pi * i / 8
		local ux, uy = math.cos(ang), math.sin(ang)
		local nx, ny = ux * len * frac, uy * len * frac
		local score, hits, body = 0, 0, 0
		for _, b in ipairs(bodies) do
			local d2 = (b.dx - nx) ^ 2 + (b.dy - ny) ^ 2
			if d2 < rad * rad then
				hits = hits + 1
				score = score + b.w * (1.15 - math.abs(d2 - 425 * 425) / (rad * rad) * 0.36)
			end
			local along = b.dx * ux + b.dy * uy
			if along >= 70 and along <= len + 85 and math.abs(b.dx * uy - b.dy * ux) < 100 and b.w < 3 then
				score = score + (hp >= 0.65 and 1.24 or -0.75)
			end
			if (b.dx - ux * len) ^ 2 + (b.dy - uy * len) ^ 2 < 175 * 175 then body = body + b.w end
		end
		if hits > 0 then
			score = score - body * (hp >= 0.65 and 0.30 or 1.05)
			if last and t - last.t < 0.7 then score = score + 0.78 * (last.ux * ux + last.uy * uy) end
			cands[#cands + 1] = {x = p.x + ux * len, y = p.y + uy * len, ux = ux, uy = uy, score = score, hits = hits, t = t}
		end
	end
	table.sort(cands, function(a, b) return a.score > b.score end)
	local pick
	for _, c in ipairs(cands) do
		local dest = Vector(c.x, c.y, p.z)
		local ok = GridNav.IsTraversable(dest) and clear_line(p, dest)
		if ok and shared.danger_at then
			for k = 1, 3 do
				if (shared.danger_at(p.x + (c.x - p.x) * k / 3, p.y + (c.y - p.y) * k / 3) or 0) > 0 then ok = false break end
			end
		end
		if ok then pick = c break end
	end
	if not pick then return false end
	if not riding then
		if not ui.items:Get() or (Enum.ModifierState.MODIFIER_STATE_MUTED and NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_MUTED)) then return false end
		local an = "item_dark_carnival_souvenir_activator"
		local it = NPC.GetItemByIndex(hero, 16)
		if not it or Ability.GetName(it) ~= an then it = NPC.GetItem(hero, an, false) end
		if not it or Ability.GetName(it) ~= an or not Ability.IsCastable(it, NPC.GetMana(hero)) then return false end
		local mod = NPC.GetModifier and NPC.GetModifier(hero, "modifier_item_dark_carnival_relic_unicycle")
		local relic = mod and Modifier.GetAbility and Modifier.GetAbility(mod)
		if relic and Entity.IsAbility(relic) and (Ability.GetCooldown(relic) or 0) > 0 then return false end
		if Ability.CastNoTarget(it, false, ext.enabled(), true, TAG) == false then return false end
		cyc.auto, cyc.next, cyc.mount = true, t + 0.055, t
		run.next_order, run.last_move = t + 0.1, nil
		set_task("fight", "unicycle")
		log("cm_cycle mount")
		return true
	end
	if last and t - last.t < 0.30 and last.ux * pick.ux + last.uy * pick.uy > 0.95 then return false end
	if order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, Vector(pick.x, pick.y, p.z)) then
		cyc.last = pick
		run.last_move = nil
		set_task("fight", "unicycle")
		run.jl("j_cm_cycle", 0.65, "hits", pick.hits)
		return true
	end
	return false
end

function selfplay.OnUpdate()
	local ok, err = pcall(selfplay_on_update_body)
	if ok then
		if run.err_since and os.clock() - (run.err_last or 0) > 1.0 then run.err_since = nil end
		return
	end
	local key = tostring(err)
	if ext.chg_off then pcall(ext.chg_dodger, false) end
	run.err_seen = run.err_seen or {}
	if not run.err_seen[key] then
		run.err_seen[key] = true
		log("OnUpdate error (suppressed after first):", key)
	end
	local rt = os.clock()
	run.err_last = rt
	run.err_since = run.err_since or rt
	if rt - run.err_since >= 3 then
		run.err_since = rt
		Log.Write("[SelfPlay] OnUpdate падает каждый тик, сброс навигации: " .. key)
		pcall(function()
			ext.clear_dodge()
			run.last_move, run.path, run.mv, run.spot, run.progress, run.wd = nil, nil, nil, nil, nil, nil
			run.plate_spot, run.plate_arrived, run.walk_direct = nil, nil, nil
			run.explore_pt, run.explore_next, run.explore_steps = nil, nil, 0
			sready.cur, sready.arrived = nil, nil
			run.next_order = 0
		end)
	end
end

function selfplay.OnPrepareUnitOrders(data)
	if side.uni_block(data) then return false end
	if data and data.order == ORDER.DOTA_UNIT_ORDER_CAST_POSITION and data.position and data.npc and data.ability
		and in_mode()
		and Entity.IsEntity(data.npc) and Entities.Contains(data.npc) and data.npc == Heroes.GetLocal()
		and Entity.IsAlive(data.npc) and Entity.IsEntity(data.ability) and Entities.Contains(data.ability)
		and Entity.IsAbility(data.ability) and Ability.GetOwner(data.ability) == data.npc then
		local name = (Ability.GetName(data.ability) or ""):gsub("_dc$", "")
		if PILOT.BLINK_ITEMS[name] or PILOT.BLINK_SPELLS[name] then
			fight.note_blink(data.npc, data.position.x, data.position.y)
		end
	end
	if data and data.npc and data.npc == Heroes.GetLocal() then
		if data.order == ORDER.DOTA_UNIT_ORDER_CAST_TARGET and data.ability then
			local ok_n, an = pcall(Ability.GetName, data.ability)
			if ok_n and type(an) == "string" and an:find("^spirit_breaker_charge_of_darkness") then ext.chg_t = now() end
		elseif ext.chg_stop[data.order] and type(data.identifier) == "string" and data.identifier ~= ""
			and ext.charging(data.npc, now())
			and not Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE1) and not Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE2) then
			ext.sent_pending = false
			return false
		end
	end
	ext.on_order("prep", data)
	return true
end

function selfplay.OnUnitOrderAdded(data)
	side.uni_note(data)
	ext.on_order("added", data)
end

function selfplay.OnParticleCreate(data)
	if not run._ui_en or not run._in_mode_v then return end
	if run._is_largo and fight.largo_on_particle then fight.largo_on_particle(data) end
	local raw_nm = data and (data.fullName or data.name)
	if not raw_nm or raw_nm == "" then return end
	if run._ui_side_or_obj then
		local enc = run.encounter or ""
		if run.in_airlock or enc:find("^bonus_") or raw_nm:find("globe", 1, true) or raw_nm:find("Globe", 1, true) then
			side.on_particle_create(data)
		end
	end
	if run.on and run._ui_spot then
		local fn = data.fullName
		if fn and (fn:find("cogliacci_spotlight", 1, true) or fn:find("Cogliacci", 1, true)) then
			spot.on_particle_create(data)
		end
	end
end

function selfplay.OnParticleUpdate(data)
	if not run._ui_en or not run._in_mode_v then return end
	if next(side.hazards) or next(side.rewards) or next(side.pads)
		or (side.globe and side.globe.fx_spots and next(side.globe.fx_spots)) then
		side.on_particle_update(data)
	end
	if run._ui_spot and next(spot.particles) then
		spot.on_particle_update(data)
	end
end

selfplay.OnParticleUpdateFallback = selfplay.OnParticleUpdate

function selfplay.OnParticleUpdateEntity(data)
	if not run._ui_en or not run._in_mode_v then return end
	if next(side.rewards) or next(side.hazards)
		or (side.globe and side.globe.fx_spots and next(side.globe.fx_spots)) then
		side.on_particle_update_ent(data)
	end
end

function selfplay.OnEntityCreate(entity)
	if fight.invalidate_world then fight.invalidate_world(entity) end
end

function selfplay.OnEntityDestroy(entity)
	if fight.invalidate_world then fight.invalidate_world(entity) end
	if next(side.rewards) or next(side.hazards)
		or (side.globe and side.globe.fx_spots and next(side.globe.fx_spots)) then
		side.on_entity_destroy(entity)
	end
end

function selfplay.OnParticleDestroy(data)
	if not run._ui_en or not run._in_mode_v then return end
	if next(side.hazards) or next(side.rewards) or next(side.pads)
		or (side.globe and side.globe.fx_spots and next(side.globe.fx_spots)) then
		side.on_particle_destroy(data)
	end
	if run._ui_spot and next(spot.particles) then
		spot.on_particle_destroy(data)
	end
end

local route_colors = {
	safe = Color(80, 224, 150, 230), caution = Color(255, 200, 68, 235),
	danger = Color(255, 84, 88, 245), unknown = Color(184, 198, 208, 190),
	goal = Color(69, 176, 255, 255), kite = Color(202, 127, 255, 255),
	outline = Color(10, 13, 22, 185),
}

local function draw_route(hero)
	local cmd = ext.last_cmd
	if not cmd or cmd.id ~= TAG or cmd.hero ~= hero or not cmd.pos then return end
	if cmd.kind ~= ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION and cmd.kind ~= ORDER.DOTA_UNIT_ORDER_ATTACK_MOVE then return end
	local t = now()
	if t < cmd.t or t - cmd.t > 2 or cmd.t <= (ext.last_trigger or -10) then return end
	if t < math.max(shared.cog_until or 0, shared.dodge_until or 0) then return end
	if shared.globe_active(hero) then return end
	if run.task == "paused" or run.task == "dodge_ext" or run.task == "dodge_manual" then return end
	if not hero or not Entities.Contains(hero) or not Entity.IsAlive(hero) then return end
	local start = Entity.GetAbsOrigin(hero)
	local dest = cmd.pos
	local path = run.path
	local kite = run.task == "kite" or run.task == "evade" or run.task == "retreat" or run.task == "breakout"
	local index = path and path.idx
	local follow = not kite and index and path.points and path.points[index] and t < path.until_t
		and (path.points[index] - dest):Length2D() < 100
	local function marker(point, color)
		local at, visible = Render.WorldToScreen(point)
		if visible and at then
			Render.Circle(at, 7, route_colors.outline, 5)
			Render.Circle(at, 7, color, 2.5)
		end
	end
	local remaining = 22
	local function segment(a, b)
		local distance = (b - a):Length2D()
		if distance < 5 then return end
		local steps = math.max(1, math.ceil(distance / 145))
		local prev, visible = Render.WorldToScreen(a)
		for i = 1, math.min(steps, remaining) do
			local ratio = i / steps
			local x, y = a.x + (b.x - a.x) * ratio, a.y + (b.y - a.y) * ratio
			local point = Vector(x, y, a.z + (b.z - a.z) * ratio)
			local next_pt, shown = Render.WorldToScreen(point)
			if prev and visible and next_pt and shown then
				local risk = run.route_grid and t < (run.route_until or 0) and run.route_risk(x, y)
				local color = not risk and route_colors.unknown or risk >= 0.65 and route_colors.danger
					or risk >= 0.3 and route_colors.caution or route_colors.safe
				Render.Line(prev, next_pt, route_colors.outline, 4.5)
				Render.Line(prev, next_pt, color, 2.3)
			end
			prev, visible = next_pt, shown
			remaining = remaining - 1
		end
	end
	segment(start, dest)
	if follow then
		local previous = dest
		for i = index + 1, math.min(#path.points, index + 12) do
			if remaining <= 0 then break end
			segment(previous, path.points[i])
			previous = path.points[i]
		end
	end
	marker(follow and path.goal or dest, kite and route_colors.kite or route_colors.goal)
end

function selfplay.OnDraw()
	local in_m = in_mode()
	if in_m and run.on and ui.route:Get() then
		draw_route(Heroes.GetLocal())
	end
	local tc = os.clock()
	if tc >= (ext._cam_next or 0) then
		ext._cam_next = tc + 0.10
		ext.update_camera(in_m and Heroes.GetLocal() or nil)
	end
	if run._ui_debug and run._dodger and ext.custom() then run._dodger.draw_preview() end
	if ext.umb_note then ext.draw_umb_note() end
end

function selfplay.OnGameEnd()
	TEAM.reset()
	run.party_shape, run.party_t, run.door_boost_at = nil, nil, nil
	if run.jr_room then pcall(run.jr_room, run.encounter or "", "") end
	if shared.dbg_ring then shared.dbg_ring.flush_at = 0 pcall(log, "trace flush: game end") end
	run._in_mode_t, run._is_largo_idx, run._is_largo, run._is_invoker, run._is_bex, run._draw_c = nil, nil, nil, nil, nil, nil
	fight.last_blink, run.last_hero_pos = nil, nil
	run._hero_idx, run._ui_en, run._ui_debug, run._ui_side_or_obj, run._ui_spot = nil, nil, nil, nil, nil
	run._map_tree_chunks, run.tree_cache, run.gnav_fast, run.pickup_meta = nil, nil, nil, nil
	run._unit_stat_c, run._obj_hud_next = nil, nil
	run.ally_c, run.attacks = nil, 0
	PILOT.stat, PILOT.stat_n = {}, 0
	__reset_pchan()
	run.on, run.armed = false, false
	run.arrow, run.hints, run.dialog, run.talked, run.visits, run.talk_retries, run.talk_watch, run.airlock = nil, {}, nil, {}, {}, {}, nil, nil
	run.shop_finishes, run.shop_closed, run.talk_direct_until, run.walk_direct = {}, nil, nil, nil
	run.airlock_at, run.last_dialog_end, run.backstage_since, run.plate_direct_until = nil, nil, nil, nil
	run.backstage_open, run.timed_stage, run.ten_left, run.stage_start_at, run.stage_start_pos = false, nil, nil, nil, nil
	run.airlock_entry, run.entry_airlocks, run.old_npcs, run.old_airlocks, run.bad_airlocks = nil, {}, {}, {}, {}
	run.old_npc_pts, run.old_al_pts, run.old_plate_pts, run.bad_airlock_npcs, run.cur_airlock_seen = {}, {}, {}, {}, {npcs = {}, als = {}}
	run.nav_cache, run.nav_cache_n, run.path_ok_cache, run.ent_cache, run.walk_detour, run.walk_osc = nil, 0, nil, nil, nil, nil
	run.had_boss_obj, run.had_survive_obj, run.boss_killed, run.backstage_event = false, false, false, false
	run.escort_vip, run.escort_since, run.escort_rocks, run.escort_watch, run.escort_roam = nil, nil, nil, nil, nil
	run.approach_watch, run.explore_pt, run.explore_next, run.last_al_pos, run.next_al_track = nil, nil, nil, nil, nil
	run.barrier_cache, run.barrier_locked, run.barrier_tgt, run.in_vestibule, run.exit_commit_until, run.cap_peel_until = nil, nil, nil, nil, nil, nil
	run.to_exit_lock, run.flee_lock, run.breakout, run.body_jam, run.body_trapped_until, run.body_trapped_pos, run.exit_jam = nil, nil, nil, nil, nil, nil, nil
	run.plate_unmet_since, run.shop_click_at = nil, nil
	run.stage_chest_at, run.pickup_skip, run.spot_mv, run.len_path, run.roshan_steer, run.died_at = nil, nil, nil, nil, nil, nil
	rope_pad_offset = nil
	run.marci_throw_at, rope.block, rope.detour, rope.detour_after = nil, nil, nil, nil
	run.explore_steps, run.plate_settled, run.plate_recheck, run.plate_ready_cnt = 0, nil, nil, 0
	run.revive_cast, run.revive_step, run.revive_at, run.revive_done_at, run.next_fast_dodge_cast = nil, 0, nil, nil, nil
	run.next_think, run.next_order, run.revived, run.outpost_abort_at, run.anim, run.swing, run.last_order_t = 0, 0, nil, nil, nil, nil, nil
	run.spot, run.mv, run.stuck_dirs, run.ground, run.last_move, run.buff_check = nil, nil, nil, nil, nil, nil
	run.next_beat, run.next_ground, run.next_dodge_cast, run.next_pickup_scan, run.boss_walk_next = nil, nil, nil, nil, nil
	run.rush_commit_until, run.rush_blk_at, run.door_hyst, run.last_boss_pos, run.last_boss_seen, run.boss_killed_at = nil, nil, nil, nil, nil, nil
	run.next_gm_scan, run.gamemode, run.roshan_cache, run.hazard_hold, run.hazard_slide, run.chest_stick = nil, nil, nil, nil, nil, nil
	run.last_train, run.train_fails, run.train_blocked, run.walk, run.nav_stick, run.pickup_watch, run.boss_samples, run.boss_hopeless = nil, nil, {}, nil, nil, nil, nil, nil
	run.survive_boss, run.rope_skip_until, run.boss_block_until, run.no_shoot_until = nil, nil, nil, nil
	run.boss_appr, run.coffin_hp, run.coffin_tgt = nil, nil, nil
	run.cog_hit_next, run.cog_hit_log, run.cog_since, run.cog_pos, run.cog_release_until = nil, nil, nil, nil, nil
	run.crystal_click_t, run.crystal_yield_until, run.had_crystal_at = nil, nil, nil
	run.channel_wait, run.nav_far_log, run.skirt, run.exit_min_dist, run.finale_commit_until = nil, nil, nil, nil, nil
	run.route_grid, run.exit_blocked_goal, run.route_deadline = nil, nil, nil
	run.exit_push, run.exit_push_ban, run.combat_since = nil, nil, nil
	run.globe_was, run.globe_from, run.globe_at, run.j_exit_path = nil, nil, nil, nil
	run.final_transition, run.cog_chase, run.supernova, run.supernova_gate, run.crystal_wait, run.crystal_budget = nil, nil, nil, nil, nil, nil
	run.support_next, run.cm_cycle, run.lane_watch, run.exit_side, run.peel, run.revive_target = nil, nil, nil, nil, nil, nil
	run.shop_premature, run.shop_retry_used, run.chest_detour, run.chest_loot_until, side.uni_watch = nil, nil, nil, nil, nil
	ext.abyss_until, ext.abyss_probe, ext.kisses_stop_until, ext.kisses_next, ext.kisses_aim = nil, nil, nil, nil, nil
	shared.dodge_until, shared.kiting_until, shared.goal, shared.cog_until = 0, 0, nil, 0
	Config.WriteString("dc_shared", "shop_done", "")
	run.wall_cells, run.walls, run.path, run.progress, run.hold_override, run.goal_stuck, run.safe, run.hold = nil, nil, nil, nil, nil, nil, nil, nil
	run.exit_cache, run.exit_last, run.wall_reset_at, run.bad_targets, run.wd = nil, nil, nil, nil, nil
	run.plate_avoid, run.plate_entered_at, run.plate_overlap_since, run.plate_peer_t, run.plate_stop_at, run.skill_prize = nil, nil, nil, nil, nil, nil
	ext.last_ds_all, ext.cb_dodger_next, ext.sess_reconn_tries, ext._cam_next = 0, 0, 0, nil
	shared.in_airlock = nil
	if STATS and STATS.check_version then STATS.check_version(false) end
	shared.shop_entindex = nil
	side.reset_fx()
	spot.reset()
	sready.reset("")
	ext.release_dodge()
	ext.reset()
	ext.release_camera()
	fight.forget()
end

function selfplay.OnPreReload()
	pcall(ext.release_dodge)
	pcall(ext.chg_dodger, false)
	if shared.dbg_ring then shared.dbg_ring.flush_at = 0 pcall(log, "trace flush: reload") end
	ext.release_camera()
end

return selfplay
end)()}

