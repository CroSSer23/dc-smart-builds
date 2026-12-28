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
		fight_style = "Combat Style", fight_style_tip = "Careful (old, pre-2.5) attacks less and plays safer: pulls back earlier, keeps more berth, saves ults for bosses. Aggressive (current) dives in the same way it does now. Greedy fights like Aggressive, but once the exit opens it stays and keeps fighting. It heads for the door below 40% HP or when Roshan is within 2200 or would reach the door only a few seconds after the hero. A hero below 80% HP keeps a bigger lead on Roshan. A crowd or a big enemy nearby sends it out below 45% HP or when Roshan is on the way; a sharp HP drop or the timer only below 45% HP. It returns to the fight when HP and distance to Roshan allow, and goes in when there is nobody left to fight. Does not apply in boss and bonus rooms.",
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
		debug = "Console Log", debug_tip = "Prints bot actions to the Umbrella console.",
		state = {
			off = "paused", idle = "waiting", barrier = "waiting at barrier", fight = "fighting", approach = "closing in", hunt = "roaming", talk = "NPC: %s",
			shop = "shopping", plate = "ready", plate_go = "to plate", backstage = "to backstage", explore = "advancing",
			leaving = "leaving in %ds", wait = "waiting (%s)",
			chest = "opening chest", dead = "dead", pickup = "looting", paused = "paused (combo)", optional = "task: %s", sideshow = "minigame: %s", retreat = "retreating", hold = "holding", reposition = "positioning", spotlight = "to spotlight", spotlight_in = "in spotlight", dodge = "dodging", dodge_ext = "dodging", dodge_manual = "manual", to_exit = "to exit", pull = "pulling", cornered = "fighting out", kite = "kiting", breakout = "breaking out", regroup = "regrouping", evade = "evading",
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
		fight_style = "Стиль боя", fight_style_tip = "Старый (до 2.5) — меньше агрессии: отступает раньше, держит дистанцию, бережёт ульту под босса. Нынешний — как сейчас, врывается в толпу. Жадина — дерётся как Нынешний, но когда дверь открылась, остаётся и продолжает бой. Уходит к двери при ХП ниже 40%, когда Рошан ближе 2200 или окажется у двери всего на несколько секунд позже героя. При ХП ниже 80% запас до Рошана больше. Толпа или крупный враг рядом отправляют к двери при ХП ниже 45% или когда Рошан на подходе, резкая потеря ХП и таймер — только при ХП ниже 45%. Возвращается в бой, когда позволяют ХП и расстояние до Рошана, и заходит, когда бить некого. В комнатах с боссом и бонусных не действует.",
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
		debug = "Лог в консоль", debug_tip = "Выводит подробные действия бота в консоль Umbrella.",
		state = {
			off = "пауза", idle = "ждёт", barrier = "ждёт у барьера", fight = "бой", approach = "сближается", hunt = "ищет мобов", talk = "NPC: %s",
			shop = "в лавке", plate = "готов", plate_go = "к плите", backstage = "за кулисы", explore = "проходит вперёд",
			leaving = "выход через %dс", wait = "ждёт (%s)",
			chest = "сундук", dead = "мёртв", pickup = "лутает", paused = "пауза (комбо)", optional = "задание: %s", sideshow = "мини-игра: %s", retreat = "отходит", hold = "держит точку", reposition = "позиция", spotlight = "в прожектор", spotlight_in = "в прожекторе", dodge = "уклонение", dodge_ext = "уклонение", dodge_manual = "вручную", to_exit = "к выходу", pull = "кайт пачки", cornered = "отбивается", kite = "кайтит", breakout = "выходит из толпы", regroup = "к команде", evade = "отбегает",
		},
	},
}

local language_code = PAGES.is_ru and "ru" or "en"
local S = TEXT[language_code]

local main = PAGES.group(PAGES.main, "Self-Play")
main:ForceLocalization(S.group)
local tasks = PAGES.group(PAGES.fight, "What It Does")
tasks:ForceLocalization(S.tasks)

local ui = {}
PAGES.bot_ui = ui
local function tuck(parent, id, default, icon, title, tip)
	PAGES.gears = PAGES.gears or {}
	PAGES.gears[parent] = PAGES.gears[parent] or parent:Gear("More")
	local w = PAGES.moved_switch(tasks, PAGES.gears[parent], id, default, icon)
	w:ForceLocalization(title)
	w:ToolTip(__tipwrap(tip))
	return w
end
local function switch(group, id, default, icon, title, tip)
	local w = group:Find(id) or group:Switch(id, default, icon)
	w:ForceLocalization(title)
	w:ToolTip(__tipwrap(tip))
	return w
end
do
	ui.enable = switch(main, "Enable", false, "\u{f544}", S.enable, S.enable_tip)
	ui.key = main:Find("Pause Key") or main:Bind("Pause Key", Enum.ButtonCode.KEY_F7, "\u{f04c}")
	ui.key:ForceLocalization(S.key)
	ui.key:ToolTip(__tipwrap(S.key_tip))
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
	ui.fight_style:ToolTip(__tipwrap(S.fight_style_tip))
	if #ui.fight_style:List() < #S.fight_style_modes then ui.fight_style:Update(S.fight_style_modes, ui.fight_style:Get()) end
	ui.items = switch(tasks, "Use Items", true, "\u{f290}", S.items, S.items_tip)
	ui.pt_abuse = tuck(ui.items, "Power Treads Abuse", true, "\u{f362}", language_code == "ru" and "Переключать Power Treads" or "Switch Power Treads",
		language_code == "ru" and "Держит основной атрибут героя и на время подготовки заклинания переключает на интеллект. Arc Warden остаётся на ловкости. Выключи для ручного управления ботинками."
			or "Keeps the hero's primary attribute and switches to Intelligence for the cast point of each spell. Arc Warden stays on Agility. Turn off to manage the boots yourself.")
	ui.level = switch(tasks, "Level Spells", true, "\u{f062}", S.level, S.level_tip)
	ui.party_roles = switch(tasks, "Party Roles", true, "\u{f0c0}", S.party_roles, S.party_roles_tip)
	ui.ally_wind = tuck(ui.items, "Wind Waker Ally Lift", false, "\u{f72e}",
		language_code == "ru" and "Wind Waker на союзника" or "Wind Waker: Lift Ally",
		language_code == "ru" and "Бросает Wind Waker на союзника, который не успевает уйти с линии колеса Коляччи. Своего героя не поднимает: от своих угроз уклоняется доджер."
			or "Casts Wind Waker on a teammate who cannot walk clear of a Cogliacci wheel lane. Never lifts your own hero: the dodger handles your own threats.")
	ui.box_eul = tuck(ui.items, "Eul Before Box", true, "\u{f72e}",
		language_code == "ru" and "Еул на себя перед ящиком" or "Self-cyclone before a box",
		language_code == "ru" and "В автоигре с применением предметов используем Еул или Wind Waker на себя до кражи ящиком Коляччи."
			or "During autoplay with items enabled, use Eul's or Wind Waker on yourself before a Cogliacci box steals an item.")
	ui.meteor_auto = tuck(ui.items, "Meteor Hammer auto-use", false, "\u{f0e7}",
		language_code == "ru" and "Сам жмёт Meteor Hammer" or "Meteor Hammer auto-use",
		language_code == "ru" and "Бот сам кастует Meteor Hammer по плотной группе врагов, стоя на месте, и не отдаёт приказы, пока идёт канал. Выключено: бот не использует предмет."
			or "The bot channels Meteor Hammer on a packed enemy group while standing still and holds its orders until the channel ends. Off: the bot never uses the item.")
	ui.chicken = tuck(ui.fight, "Focus Bonus Chicken", false, "\u{f51e}",
		language_code == "ru" and "Фокус золотой курицы" or "Focus bonus chicken",
		language_code == "ru" and "Бить золотую курицу, когда она в радиусе атаки, HP выше 55% и это не бой с боссом."
			or "Hit the gold bonus chicken when it is in attack range, HP is above 55% and no boss fight is on.")
	ui.arena_tactics = tuck(ui.fight, "Arena Tactics", false, utf8.char(0xf3ed), language_code == "ru" and "Тактика арены" or "Arena tactics",
		language_code == "ru" and "В арене союзного Legion Commander добивает самые быстрые цели; Axe, LC, Mars и Timbersaw первыми идут на элиток и дольше держат передовую." or "Inside an ally Legion Commander arena, finish the quickest kills first; Axe, LC, Mars and Timbersaw take elites first and hold the front longer.")
	ui.exp_tactics = tuck(ui.fight, "Ported Tactics", false, "\u{f0c3}", language_code == "ru" and "Пробные приёмы" or "Trial tactics",
		language_code == "ru" and "Осторожнее вступает в бой на высокой сложности, Crystal Maiden катается на моноцикле во время Freezing Field, Marci бросает без видимых врагов, погоня за неуязвимым Коляччи."
			or "Engage less on high difficulty, Crystal Maiden rides the unicycle during Freezing Field, Marci throws with no enemy in sight, chase an untargetable Cogliacci.")
	ui.smart_fight = tuck(ui.fight, "Fight Estimate", false, "\u{f24e}", language_code == "ru" and "Расчёт исхода боя" or "Fight outcome estimate",
		language_code == "ru" and "Пробная функция. Перед боем считает время убийства пачки или босса с учётом готовых способностей, ожидаемый урон, вампиризм и остаток HP. Остаётся добить, если победа близка, и отходит, если погибнет раньше врагов."
			or "Trial feature. Estimates the time to kill the pack or boss with ready abilities, expected damage, lifesteal and HP left. Stays to finish a fight it is about to win and backs off when it would die first.")
	ui.model_casts = tuck(ui.fight, "Hero Model Abilities", true, "\u{f5dc}", language_code == "ru" and "Модель героя: способности" or "Hero model: abilities",
		language_code == "ru" and "Модель, обученная на победах людей, выбирает момент для способностей. Цель, прицел и проверки безопасности остаются за ботом. Веса лежат в carnival_pilot_weights.txt рядом со скриптом."
			or "A model trained on human wins picks the moment for abilities. Target, aim and safety checks stay with the bot. Weights are in carnival_pilot_weights.txt next to the script.")
	ui.model_walks = tuck(ui.fight, "Hero Model Movement", true, "\u{f554}", language_code == "ru" and "Модель героя: движение" or "Hero model: movement",
		language_code == "ru" and "Модель выбирает, куда шагнуть в обычном бою между ударами. Уклонение, выход, боссы, комнаты и низкое здоровье остаются за правилами бота."
			or "The model picks where to step between attacks in a normal fight. Dodging, exits, bosses, rooms and low health stay with the bot rules.")
	ui.ported_extra = {Get = function() return true end}
	local objg = PAGES.group(PAGES.fight, "Objectives")
	objg:ForceLocalization(language_code == "ru" and "Задания и события" or "Objectives & events")
	ui.objectives = switch(objg, "Objectives", true, "\u{f0ae}", S.objectives, S.objectives_tip)
	ui.optional = switch(objg, "Optional Objectives", true, "\u{f005}", S.optional, S.optional_tip)
	ui.sideshows = switch(objg, "Sideshows", true, "\u{f630}", S.sideshows, S.sideshows_tip)
	ui.native_games = switch(ui.sideshows:Gear("Minigame Settings"), "Umbrella Minigames", true, "\u{f11b}",
		language_code == "ru" and "Мини-игры через Umbrella" or "Use Umbrella minigames",
		language_code == "ru" and "Бот занимает старт и выходит за кулисы. С автонастройкой включает помощников Umbrella на время забега. В Big Top Brawl сражается бот."
		or "Autoplay handles entry, exit and Big Top Brawl. Automatic setup enables Umbrella helpers for the run.")
	ui.uni_unstick = switch(objg, "Unicycle Wall Detour", true, "\u{f630}", language_code == "ru" and "Велик: объезд стены" or "Unicycle: wall detour",
		language_code == "ru" and "Если автоигра Umbrella на велике упёрлась в стену, бот на ~1 с сам уводит героя в сторону и придерживает её ордера. Выключи, чтобы велик полностью вела Umbrella"
			or "When Umbrella's unicycle auto-play is stuck on a wall, the bot steers the hero aside for ~1 s and holds Umbrella's orders. Turn off to leave the unicycle entirely to Umbrella")
	ui.spotlight = switch(objg, "Boss Spotlight", true, "\u{f185}", S.spotlight, S.spotlight_tip)
	ui.exit_farm = switch(objg, "Farm Open Gate", true, "\u{f51e}",
		language_code == "ru" and "Фарм у открытого выхода" or "Farm at the open exit",
		language_code == "ru" and "Для стилей «Старый» и «Нынешний»: когда дверь открылась, герой осторожно добивает мелких мобов. Заходит при здоровье ниже 45%, при толпе или крупном враге рядом, когда подходит Рошан, кончается таймер или мобов больше нет. В комнатах с боссом и бонусных не действует. На «Жадину» не влияет, у неё свои правила."
		or "For the Careful and Aggressive styles: once the exit opens, the hero keeps carefully killing small mobs. It goes in below 45% health, with a crowd or a big enemy nearby, when Roshan is coming, when the timer runs out or when no mobs are left. Does not apply in boss and bonus rooms. Greedy has its own rules and ignores this switch.")
	ui.boss_coins = switch(objg, "Loot Boss Coins", true, "\u{f51e}", S.boss_coins, S.boss_coins_tip)
	ui.save_coffins = switch(objg, "Cogliacci: Save Ally Coffins", true, "\u{f21e}",
		language_code == "ru" and "Коляччи: спасать из гроба" or "Cogliacci: Save Ally Coffins",
		language_code == "ru" and "Гроб с умершим союзником: бот выбирает гроб, который команда откроет быстрее всех, с учётом пути и урона союзников, и продолжает бить Коляччи, если босс умрёт раньше. Выключи, чтобы всегда бить босса"
			or "Coffin holding a dead ally: the bot picks the coffin the team frees fastest, counting travel time and allied damage, and keeps hitting Cogliacci when the boss would die sooner. Turn off to always hit the boss")
	DC_COMBAT.careful = function() return ui.fight_style == nil or ui.fight_style:Get() == 0 end

	local leave_g = PAGES.group(PAGES.service, "Auto-Leave")
	leave_g:ForceLocalization(S.leave_grp)
	ui.auto_dc_end = switch(leave_g, "Auto Disconnect End", true, "\u{f011}", S.auto_dc_end, S.auto_dc_end_tip)
	ui.auto_dc_delay = leave_g:Find("End Disconnect Delay") or leave_g:Slider("End Disconnect Delay", 1, 20, 3, "%ds")
	ui.auto_dc_delay:Icon("\u{f252}")
	ui.auto_dc_delay:ForceLocalization(S.auto_dc_delay)
	ui.auto_dc_delay:ToolTip(__tipwrap(S.auto_dc_delay_tip))
	ui.safe_leave = switch(leave_g, "Safe Leave", true, "\u{f2f5}", S.safe_leave, S.safe_leave_tip)
	ui.auto_reconnect = switch(leave_g, "Auto Reconnect", true, "\u{f021}", S.auto_reconnect, S.auto_reconnect_tip)
	ui.auto_leave = leave_g:Find("Auto Leave") or leave_g:Combo("Auto Leave", S.auto_leave_modes, 1)
	ui.auto_leave:Icon("\u{f2f5}")
	ui.auto_leave:ForceLocalization(S.auto_leave)
	ui.auto_leave:ToolTip(__tipwrap(S.auto_leave_tip))
	ui.leave_dc_wait = leave_g:Find("Disconnect Wait") or leave_g:Slider("Disconnect Wait", 60, 600, 240, "%ds")
	ui.leave_dc_wait:Icon("\u{f017}")
	ui.leave_dc_wait:ForceLocalization(S.leave_dc_wait)
	ui.leave_dc_wait:ToolTip(__tipwrap(S.leave_dc_wait_tip))
	ui.leave_abandon = switch(leave_g, "Leave Lobby", true, "\u{f08b}", S.leave_abandon, S.leave_abandon_tip)
	ui.surrender = switch(leave_g, "Surrender Hopeless Solo", false, "\u{f024}",
		language_code == "ru" and "Выйти при затяжном соло-бое" or "Surrender Hopeless Solo",
		language_code == "ru" and "Если ты остался последним живым (тиммейты мертвы 20с+, жизней нет) и босса при текущем ДПС убивать дольше лимита, выходит из матча. Пауза отменяет."
			or "If you are the last one alive (teammates dead for 20s+, no lives left) and the boss would take longer than the limit to kill at your current DPS, leaves the match. Pause cancels.")
	ui.surrender_gear = ui.surrender:Gear("Surrender Settings")
	ui.surrender_time = ui.surrender_gear:Find("Max Kill Time") or ui.surrender_gear:Slider("Max Kill Time", 60, 900, 300, "%ds")
	ui.surrender_time:Icon("\u{f252}")
	ui.surrender_time:ForceLocalization(language_code == "ru" and "Макс. время убийства босса" or "Max Kill Time")
	ui.surrender_time:ToolTip(__tipwrap(language_code == "ru" and "Расчётное время убийства босса при текущем ДПС (сек). Дольше: выход." or "Projected seconds to kill the boss at your current DPS. Above this: leave."))
	ui.leave_status = leave_g:Find("Session Status") or leave_g:Label(S.session_lbl .. S.sess.idle)
	pcall(function() ui.leave_status:ForceLocalization(S.session_lbl .. S.sess.idle) end)

	local compat_g = PAGES.group(PAGES.service, "Compatibility")
	compat_g:ForceLocalization(S.compat_grp)
	ui.yield_manual = switch(compat_g, "Yield to Manual Clicks", true, "\u{f245}", S.yield_manual, S.yield_manual_tip)
	ui.manual_dodge = switch(compat_g, "Dodge Without Autoplay", false, "\u{f3ed}",
		language_code == "ru" and "Уклонение при ручной игре" or "Dodge without autoplay",
		language_code == "ru" and "Ваши команды движения и остановки имеют приоритет на всех этапах. На время работы отключает встроенные доджеры Umbrella. Нужен режим доджера «Свой»."
			or "Your move and stop orders take priority in all rooms. Temporarily disables Umbrella’s built-in dodgers. Needs Dodger Mode: Custom.")
	ui.manual_saves = switch(compat_g, "Manual Dodge Items", false, "\u{f132}",
		language_code == "ru" and "Защитные предметы при ручной игре" or "Defensive items in manual play",
		language_code == "ru" and "Разрешить доджеру использовать защитные предметы при ручной игре." or "Allow the manual dodger to use defensive items.")
	ui.dodge_yield = compat_g:Find("Dodge Yield") or compat_g:Slider("Dodge Yield", 200, 1500, 550, "%dms")
	ui.dodge_yield:Icon("\u{f252}")
	ui.dodge_yield:ForceLocalization(S.dodge_yield)
	ui.dodge_yield:ToolTip(__tipwrap(S.dodge_yield_tip))
	ui.umb_status = compat_g:Find("Umbrella dodger status") or compat_g:Label("Umbrella dodger status")
	ui.umb_back = compat_g:Find("Restore Umbrella dodger") or compat_g:Button("Restore Umbrella dodger", function() end)
	pcall(function()
		pcall(ui.umb_back.Icon, ui.umb_back, "\u{f2ea}")
		ui.umb_back:ForceLocalization(language_code == "ru" and "Вернуть доджер Umbrella" or "Restore Umbrella dodger")
		ui.umb_back:ToolTip(__tipwrap(language_code == "ru" and "Включает обратно доджер Umbrella, если бот выключил его (заряд Бары, свой доджер) и не вернул. Если работает свой доджер, выключает его. Остальное продолжает работать."
			or "Turns Umbrella's dodger back on if the bot switched it off (Spirit Breaker charge, custom dodger) and did not restore it. Turns the custom dodger off if it is running. Everything else keeps running."))
		ui.umb_status:Visible(false)
	end)
	ui.debug = switch(compat_g, "Debug Log", false, "\u{f188}", S.debug, S.debug_tip)

	local ru = language_code == "ru"
	local pilot_g = PAGES.group(PAGES.main, "Pilot")
	pilot_g:ForceLocalization(ru and "Пилот" or "Pilot")
	ui.route = switch(pilot_g, "Show Route", false, "\u{f4d7}", ru and "Показывать маршрут" or "Show route",
		ru and "Риск пути от зелёного до красного. Серый означает отсутствие оценки. Синий круг отмечает цель, фиолетовый показывает манёвр."
		or "Risk runs from green to red. Gray means unknown. Blue marks the goal, purple a combat maneuver.")
	PAGES.reveal(ui.status, {ui.show_round, ui.show_timer})
	PAGES.reveal(ui.native_games, {ui.uni_unstick}, function(w) return w:Get() ~= true end)
	PAGES.reveal(ui.auto_dc_end, {ui.auto_dc_delay})
	PAGES.reveal(ui.auto_leave, {ui.leave_dc_wait}, function(w) return w:Get() ~= 0 end)
	PAGES.brief({
		{ui.lock_camera, true}, {ui.show_round, true}, {ui.show_timer, true}, {ui.level, true}, {ui.party_roles, true},
		{ui.uni_unstick, true}, {ui.spotlight, true}, {ui.boss_coins, true}, {ui.save_coffins, true},
		{ui.auto_dc_delay, 3}, {ui.safe_leave, true}, {ui.auto_reconnect, true}, {ui.leave_dc_wait, 240}, {ui.leave_abandon, true},
		{ui.surrender, false, {ui.surrender_time, 300}},
		{ui.yield_manual, true}, {ui.manual_dodge, false}, {ui.manual_saves, false}, {ui.dodge_yield, 550}, {ui.debug, false},
	})
	PAGES.brief({{ui.route, false}}, pilot_g)
end

local font = Render.LoadFont("Inter", Enum.FontCreate.FONTFLAG_ANTIALIAS, 600)

local TAG = "dc_selfplay"
local ORDER = Enum.UnitOrder
local ISSUER = Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY
local NPC_PREFIX = "npc_dota_dark_carnival_funhouse_event_npc_"
local SHOPKEEPER = NPC_PREFIX .. "funhouse_shopkeeper"
local PLATE = "modifier_dark_carnival_pressure_plate_standing"

