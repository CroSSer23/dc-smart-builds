__modules[#__modules + 1] = {"build", (function()
local build = {}

local protobuf = __require("protobuf")
__require("assets.JSON")
local PAGES = __require("assets.dc_menu")
local STATS = __require("assets.dc_stats")

local TEXT = {
	en = {
		group = "Build Helper", enable = "Enable",
		enable_tip = "Shows winrates, item picks, build guide and skill hints.\nRequired for bot auto-buy.",
		profile = "Perf Log", profile_tip = "Logs shop parsing and render timings every 5s.",
		survivability = "Prefer Tank Items",
		survivability_tip = "Favors HP, armor, magic resist and lifesteal when auto-buying.",
		max_lives = "Buy Lives",
		max_lives_tip = "On: refills lives, giving core items priority when lives are plentiful. Off: never buys or saves for lives.",
		auto_reroll = "Auto-Reroll",
		auto_reroll_tip = "Rerolls the shop when spare gold allows and offers are weak.",
		auto_pin = "Auto-Pin",
		auto_pin_tip = "Pins wanted or half-crafted items so rerolls keep them.",
		pinned_badge = "PINNED",
		save_for = "Save for", life = "Life", advice = "Build Helper", nothing = "Nothing here beats what you have",
		why_copy = "copy: unique effect won't stack", why_cant = "can't afford", why_have_shard = "shard already owned",
		why_life = "lives %d/%d", why_tier = "%s tier", recommended = "pick this", plan_title = "Build",
		worth_price = "worth %s · price %s", socket_short = "into", reroll_chip = "Re-roll the shop · %d",
		buy_n = "BUY %d", best_buy = "Best buy", also_buy = "Worth buying too", worse_than = "worse than your %s",
		not_now = "not worth it now", sock_place = "best socket", sock_swap = "replace this one",
		sock_park = "park it here (inactive)", sock_keep = "keep it in the stash for now",
		sock_inactive = "backpack: augments off", core = "core item", core_share = "CORE · %d%% OF WINNERS", core_part = "PART OF", win_word = "win", of_winners = "% of winners", wr_caption = "win rate", usually_on = "winners put it here", runs = "%d runs", best_pick = "BEST PICK", guide = "BUILD GUIDE", guide_custom = "Custom RU Guide Panel", guide_custom_tip = "Draws our extra localized build panel to the right of the shop frame.\nTurn this off to avoid a second panel overlapping the game's own guide.", core_items = "CORE ITEMS", situational = "SITUATIONAL", augments_title = "AUGMENTS", souvenirs_title = "SOUVENIRS", skills_title = "SKILL BUILD", games_n = "%d games", all_diff = "all difficulties", no_data = "no replay data yet", win_runs = "win · %d runs", picked_word = "picked", aug_great = "top aug", aug_good = "good aug", aug_weak = "weak aug", aug_curse = "curse",
		npc_hint = {
			scroll_dealer = "Random Augment", tubby_melee = "Grow (+25% HP)", tubby_ranged = "Take the gold",
			ogre_magi = "Reach for the Chest (100-1000 gold)", tonko_caster = "Area of Effect augment",
			tonko_other = "Cooldown Reduction augment", bashy = "Take the gold", splashy = "Take the gold",
			zappy_caster = "Spell Amplification augment", zappy_other = "Magic Resistance augment",
			life_broker = "Don't trade lives", augment_smith = "Fill sockets on an item you won't sell",
			augment_tuner = "Tune augments onto your main spell", scrappy = "Only scrap an item you've outgrown",
			ditto = "Duplicate on the item with main-spell augments", doozy = "Augment Amplifier on your best item",
			egg_keeper = "Take the egg, turn it in after the boss", rubick = "Buy the Tome of Aghanim",
			souvenir = "Best souvenir: %s (%s tier)",
		},
	},
	ru = {
		group = "Помощник сборки", enable = "Включить",
		enable_tip = "Показывает винрейты, гайд, сувениры и подсказки в лавке.\nНужен для авто-закупа бота.",
		profile = "Лог таймингов", profile_tip = "Пишет в консоль время разбора лавки и отрисовки каждые 5с.",
		survivability = "Упор в выживаемость",
		survivability_tip = "Приоритет на HP, броню, резист и вампиризм при авто-закупе.",
		max_lives = "Покупать жизни",
		max_lives_tip = "Вкл: восполняет жизни. Если жизней достаточно, сначала покупает ключевые предметы. Выкл: не покупает жизни и не копит на них.",
		auto_reroll = "Авто-реролл",
		auto_reroll_tip = "Обновляет лавку при хорошем запасе золота и слабых слотах.",
		auto_pin = "Авто-закреп",
		auto_pin_tip = "Закрепляет нужные и начатые предметы перед рероллом.",
		pinned_badge = "ЗАКРЕП",
		save_for = "Копить на", life = "Жизнь", advice = "Помощник сборки", nothing = "Ничего лучше ваших предметов",
		why_copy = "копия: эффект не складывается", why_cant = "не хватает", why_have_shard = "шард уже есть",
		why_life = "жизни %d/%d", why_tier = "ранг %s", recommended = "берите это", plan_title = "Сборка",
		worth_price = "ценность %s · цена %s", socket_short = "в", reroll_chip = "Обновить лавку · %d",
		buy_n = "КУПИТЬ %d", best_buy = "Лучшая покупка", also_buy = "Тоже стоит взять", worse_than = "хуже вашего %s",
		not_now = "сейчас не стоит", sock_place = "лучше сюда", sock_swap = "заменить эту",
		sock_park = "в запас (не работает)", sock_keep = "пока оставьте в запасе",
		sock_inactive = "в рюкзаке: примочки выкл.", core = "основной", core_share = "ОСНОВНОЙ · У %d%% ПОБЕДИТЕЛЕЙ", core_part = "ЧАСТЬ", win_word = "побед", of_winners = "% победителей", wr_caption = "% побед", usually_on = "победители ставят сюда", runs = "игр: %d", best_pick = "ЛУЧШИЙ ВЫБОР", guide = "ГАЙД ПО СБОРКЕ", guide_custom = "Свой RU-гайд", guide_custom_tip = "Рисует дополнительную локализованную панель сборки справа от окна магазина.\nВыключи, чтобы не было второй панели поверх гайда игры.", core_items = "ОСНОВНЫЕ ПРЕДМЕТЫ", situational = "ПО СИТУАЦИИ", augments_title = "ПРИМОЧКИ", souvenirs_title = "СУВЕНИРЫ", skills_title = "ПРОКАЧКА", games_n = "игр: %d", all_diff = "все сложности", no_data = "пока нет данных", win_runs = "побед · игр: %d", picked_word = "берут", aug_great = "топ прим.", aug_good = "примочка", aug_weak = "слаб. прим.", aug_curse = "проклятие",
		npc_hint = {
			scroll_dealer = "Случайная примочка", tubby_melee = "Рост (+25% здоровья)", tubby_ranged = "Взять золото",
			ogre_magi = "Открыть шкатулку (100-1000 золота)", tonko_caster = "Примочка на радиус",
			tonko_other = "Примочка на перезарядку", bashy = "Взять золото", splashy = "Взять золото",
			zappy_caster = "Примочка на усиление заклинаний", zappy_other = "Примочка на сопротивление магии",
			life_broker = "Не менять жизни", augment_smith = "Заполнить ячейки предмета, который не продадите",
			augment_tuner = "Перенастроить примочки на главный навык", scrappy = "Разбирать только ненужный предмет",
			ditto = "Копировать на предмете с примочками главного навыка", doozy = "Усилитель на лучший предмет",
			egg_keeper = "Взять яйцо и сдать после босса", rubick = "Купить Tome of Aghanim",
			souvenir = "Лучший сувенир: %s (ранг %s)",
		},
	},
}

local language_setting = Menu.Find("SettingsHidden", "", "", "", "Main", "Language")
local language_name = language_setting and language_setting:List()[language_setting:Get() + 1]
local language_code = language_name and language_name:match("%a+")
local S = TEXT[language_code] or TEXT.en

local BP = __require("assets.dc_bp")
local menu = PAGES.group(PAGES.shop, "Build Helper")
menu:ForceLocalization(language_code == "ru" and "Подсказки" or "Overlay")
local ui = {}
do
	ui.enable = menu:Find("Enable") or menu:Switch("Enable", true, "\u{f0ad}")
	ui.enable:ForceLocalization(language_code == "ru" and "Включить" or "Enable")
	ui.enable:ToolTip(S.enable_tip)
	ui.refresh_stats = menu:Find("Refresh Stats") or menu:Button("Refresh Stats", function() end)
	ui.refresh_stats:SetCallback(function()
		if STATS and STATS.force_refresh then STATS.force_refresh() end
	end)
	ui.refresh_stats:ForceLocalization(language_code == "ru" and "Обновить статистику" or "Refresh Stats")
	ui.refresh_stats:ToolTip(language_code == "ru"
		and "Загрузить свежую статистику сборок и винрейтов."
		or "Re-download latest replay stats and item builds.")

	local ab_menu = PAGES.group(PAGES.shop, "Auto-Buy")
	ab_menu:ForceLocalization(language_code == "ru" and "Авто-закуп" or "Auto-Buy")
	ui.max_lives = ab_menu:Find("Max Lives First") or ab_menu:Switch("Max Lives First", true, "\u{f21e}")
	ui.max_lives:ForceLocalization(S.max_lives)
	ui.max_lives:ToolTip(S.max_lives_tip)
	ui.mobility = ab_menu:Find("Defensive Mobility Items") or ab_menu:Switch("Defensive Mobility Items", false, "\u{f0e7}")
	ui.mobility:ForceLocalization(language_code == "ru" and "Защитная мобильность" or "Defensive mobility items")
	ui.mobility:ToolTip(language_code == "ru"
		and "Сложность 4+, малоподвижный герой: разрешает Blink и Wind Waker, если статистика DC Brain подтверждает пользу. Eul и Wind Waker: только из сборки, Eul также с 10-го раунда (Урса с 6-го), второй Eul не берётся. Применяет их доджер. Выключено: не покупаются никогда"
		or "Diff 4+, immobile hero: allows Blink and Wind Waker when DC Brain stats confirm them. Eul and Wind Waker: only from the build, Eul also from round 10 (Ursa from 6), never a second Eul. The dodger casts them. Off: never bought")
	ui.survivability = ab_menu:Find("Favor Survivability") or ab_menu:Switch("Favor Survivability", false, "\u{f004}")
	ui.survivability:ForceLocalization(S.survivability)
	ui.survivability:ToolTip(S.survivability_tip)
	ui.bp_src = ab_menu:Find("Build Source") or ab_menu:Combo("Build Source", language_code == "ru" and {"Своя", "Battlepass"} or {"Own", "Battlepass"}, 0)
	ui.bp_src:Icon("\u{f0ad}")
	ui.bp_src:ForceLocalization(language_code == "ru" and "Сборка" or "Build source")
	ui.bp_src:ToolTip(language_code == "ru"
		and ("Battlepass: сборки с battlepass.ru (Балаган безумия, снимок " .. tostring(BP and BP.stamp) .. "). Маршрут выбирается по сувенирам, примочкам и вкачанным умениям (только маршруты от 200 игр) и держится за уже купленное. Меняет основные предметы, сапоги, стартовую закупку и приоритет сувениров. Героя нет в данных: своя сборка")
		or ("Battlepass: builds from battlepass.ru (Insanity, snapshot " .. tostring(BP and BP.stamp) .. "). The route is picked from souvenirs, augments and learned skills (routes with 200+ games only) and sticks to items already bought. Changes core items, boots, opening buys and souvenir priority. Hero not in the data: own build"))
	ui.adaptive = ab_menu:Find("Relic-Adaptive Build") or ab_menu:Switch("Relic-Adaptive Build", false, "\u{f0d0}")
	ui.adaptive:ForceLocalization(language_code == "ru" and "Сборка под сувениры" or "Relic-adaptive build")
	ui.adaptive:ToolTip(language_code == "ru"
		and "Подстраивает покупки под сувениры, примочки и вкачанные умения: связанные предметы, упор в атаку или магию, ценность примочек основного умения. Отдельные правила для Hoodwink и сувениров вроде Raging Rotor"
		or "Tunes purchases to held souvenirs, augments and learned skills: linked items, attack or spell focus, value of augments for the main skill. Extra rules for Hoodwink and souvenirs such as Raging Rotor")
	ui.kunkka_sabre = ab_menu:Find("Kunkka Echo Sabre") or ab_menu:Switch("Kunkka Echo Sabre", false, "\u{f0d0}")
	ui.kunkka_sabre:ForceLocalization(language_code == "ru" and "Кунка: сабля с зарядом" or "Kunkka: Echo Sabre charge")
	ui.kunkka_sabre:ToolTip(language_code == "ru"
		and "Кунка держит Echo Sabre под +1 заряд: не покупает Гарпун и Dragon Lance, выбирает маршрут Tidebringer, свиток +1 заряда ценится выше"
		or "Kunkka keeps Echo Sabre for +1 charge: skips Harpoon and Dragon Lance, picks the Tidebringer route and values the +1 charge scroll higher")
	ui.item_rules = ab_menu:Find("Hero And Team Item Rules") or ab_menu:Switch("Hero And Team Item Rules", true, "\u{f0ad}")
	ui.item_rules:ForceLocalization(language_code == "ru" and "Правила для героя и команды" or "Hero and team item rules")
	ui.item_rules:ToolTip(language_code == "ru"
		and "Largo не берёт криты, Venomancer и Snapfire не берут MoM и Slippers, Oracle выше ценит предметы на магию, в команде не дублируются ауры союзников, сувениры оцениваются по роли героя. Выключено: без этих правил"
		or "Largo skips crits, Venomancer and Snapfire skip MoM and Slippers, Oracle values spell items higher, no duplicate ally auras in a team, souvenirs are valued by hero role. Off: none of these rules")
	ui.shop_mode = ab_menu:Find("Purchase Mode") or ab_menu:Combo("Purchase Mode", language_code == "ru" and {"Текущий", "Строго по сборке", "Адаптивный", "Выживание", "Урон", "Коллекция"} or {"Current", "Strict build", "Adaptive", "Survival", "Damage", "Collection"}, 0)
	ui.shop_mode:Icon("\u{f07a}")
	ui.shop_mode:ForceLocalization(language_code == "ru" and "Режим покупок" or "Purchase mode")
	ui.shop_mode:ToolTip(language_code == "ru"
		and "Текущий: как раньше. Строго по сборке: только предметы сборки и их части, сапоги, сердца, свитки и реликвии. Адаптивный: учитывает прошлый бой (урон, дальность, ману, разовые удары), доход между лавками, план из шести целей и копит на следующую. Выживание и Урон: то же с уклоном в защиту или урон. Коллекция: то же плюс приоритет реликвий для достижений"
		or "Current: as before. Strict build: only build items and their parts, boots, hearts, scrolls and relics. Adaptive: reads the last fight (damage, reach, mana, burst hits), income between shops and a six-target plan, and saves for the next target. Survival and Damage: same with a defense or damage tilt. Collection: same plus priority for achievement relics")
	ui.next_boss = ab_menu:Find("Next Boss") or ab_menu:Combo("Next Boss", language_code == "ru" and {"Авто", "Гуль", "Тайдхантер", "Пагна", "Свен", "Морфлинг", "Лич", "Кольяччи", "Аганим"} or {"Auto", "Lifestealer", "Tidehunter", "Pugna", "Sven", "Morphling", "Lich", "Cogliacci", "Aghanim"}, 0)
	ui.next_boss:Icon("\u{f54c}")
	ui.next_boss:ForceLocalization(language_code == "ru" and "Следующий босс" or "Next boss")
	ui.next_boss:ToolTip(language_code == "ru"
		and "Только для адаптивных режимов. В лавке перед боссом предметы против него ценятся выше. Авто: Кольяччи с 13 раунда, иначе общий набор (BKB, Force Staff, Pike, Satanic)"
		or "Adaptive modes only. In the shop before the boss, items that counter it are worth more. Auto: Cogliacci from round 13, otherwise a generic set (BKB, Force Staff, Pike, Satanic)")
	do
		local life_gear = ui.max_lives:Gear("Lives Settings")
		ui.hearts_regular = life_gear:Find("Hearts Regular") or life_gear:Slider("Hearts Regular", 0, 4, 0, "%d")
		ui.hearts_regular:ForceLocalization(language_code == "ru" and "Сердец в обычной лавке" or "Hearts in a regular shop")
		ui.hearts_regular:ToolTip(language_code == "ru" and "Покупать сердце в первую очередь, пока их меньше этого числа. 0: как раньше" or "Buy a heart first while you have fewer than this. 0: as before")
		ui.hearts_boss = life_gear:Find("Hearts Boss") or life_gear:Slider("Hearts Boss", 0, 4, 0, "%d")
		ui.hearts_boss:ForceLocalization(language_code == "ru" and "Сердец перед боссом" or "Hearts before a boss")
		ui.hearts_boss:ToolTip(language_code == "ru" and "То же для лавки перед боссом. 0: как раньше, а в режиме только перед боссом: 4" or "Same for the shop before a boss. 0: as before, or 4 in boss-only mode")
		ui.boss_lives = life_gear:Find("Lives Only Before Boss") or life_gear:Switch("Lives Only Before Boss", false, "\u{f54c}")
		ui.boss_lives:ForceLocalization(language_code == "ru" and "Сердца только перед боссом" or "Hearts only before a boss")
		ui.boss_lives:ToolTip(language_code == "ru" and "Работает, когда основной переключатель сердец выключен: покупать сердца только в лавке перед боссом" or "Works when the main hearts switch is off: buy hearts only in the shop before a boss")
	end
	ui.auto_pin = ab_menu:Find("Auto-Pin Build Items") or ab_menu:Switch("Auto-Pin Build Items", true, "\u{f08d}")
	ui.auto_pin:ForceLocalization(S.auto_pin)
	ui.auto_pin:ToolTip(S.auto_pin_tip)
	ui.auto_reroll = ab_menu:Find("Auto-Reroll Shop") or ab_menu:Switch("Auto-Reroll Shop", true, "\u{f021}")
	ui.auto_reroll:ForceLocalization(S.auto_reroll)
	ui.auto_reroll:ToolTip(S.auto_reroll_tip)
	ui.free_search = ab_menu:Find("Free Rolls Only") or ab_menu:Switch("Free Rolls Only", false, "\u{f002}")
	ui.free_search:ForceLocalization(language_code == "ru" and "Искать только за 0 золота" or "Free rolls only")
	ui.free_search:ToolTip(language_code == "ru"
		and "С авто-рероллом ищет цели сборки только бесплатными обновлениями (до 6 за визит) и не берёт дорогую вещь вне сборки, пока есть бесплатный реролл. Платные рероллы не делает."
		or "With Auto-Reroll on, searches for build targets with free rolls only (up to 6 per visit) and holds an expensive off-build buy while a free roll is left. Never pays for a roll.")
	ui.no_paid_reroll = ab_menu:Find("No Paid Rerolls") or ab_menu:Switch("No Paid Rerolls", false, "\u{f05e}")
	ui.no_paid_reroll:ForceLocalization(language_code == "ru" and "Без платных рероллов" or "No paid rerolls")
	ui.no_paid_reroll:ToolTip(language_code == "ru" and "Запрещает рероллы лавки за золото. Бесплатные обновления остаются." or "Forbids rerolling the shop for gold. Free rolls still happen.")
	ui.build_history = ab_menu:Find("Local Build History") or ab_menu:Switch("Local Build History", false, "\u{f1da}")
	ui.build_history:ForceLocalization(language_code == "ru" and "Своя история сборок" or "Local build history")
	ui.build_history:ToolTip(language_code == "ru"
		and "Запоминает в локальном конфиге, с какими предметами герой побеждал и проигрывал на этой сложности, и слегка (до ±6%) сдвигает оценку предметов по вашим забегам. Ничего не отправляет."
		or "Stores in the local config which items this hero won and lost with at this difficulty and nudges item scores (up to ±6%) by your own runs. Nothing is uploaded.")
	ui.custom_guide = ab_menu:Find("Custom RU Guide Panel") or ab_menu:Switch("Custom RU Guide Panel", false, "\u{f2be}")
	ui.custom_guide:ForceLocalization(S.guide_custom)
	ui.custom_guide:ToolTip(S.guide_custom_tip)

	local dbg_menu = PAGES.group(PAGES.shop, "Shop Debug")
	dbg_menu:ForceLocalization(language_code == "ru" and "Отладка" or "Debug")
	ui.profile = dbg_menu:Find("Profile Shop Performance") or dbg_menu:Switch("Profile Shop Performance", false, "\u{f201}")
	ui.profile:ForceLocalization(S.profile)
	ui.profile:ToolTip(S.profile_tip)
	ui.plan_panel = dbg_menu:Find("Decision Panel") or dbg_menu:Switch("Decision Panel", false, "\u{f0ae}")
	ui.plan_panel:ForceLocalization(language_code == "ru" and "Панель решений лавки" or "Shop decision panel")
	ui.plan_panel:ToolTip(language_code == "ru" and "Рядом с лавкой: золото, лимит предметов, рероллы, цель накопления и план покупок с кодом причины у каждой строки." or "Next to the shop: gold, item cap, rerolls, saving target and the buy plan with a reason code on each row.")
	local ru = language_code == "ru"
	if DC_DEV_BUILD then
		ui.orb_probe = dbg_menu:Find("Invoker Orb Probe") or dbg_menu:Button("Invoker Orb Probe", function() end)
		ui.orb_probe:SetCallback(function() ui.orb_probe_req = true end)
		ui.orb_probe:ForceLocalization(ru and "Проба сфер Инвокера (БЕТА, непротестовано)" or "Invoker orb probe (BETA, untested)")
		ui.orb_probe:ToolTip(ru and "Убирает предмет с примочкой на сферу в рюкзак и возвращает (число циклов и паузу задают ползунки ниже), пишет статы в лог [OrbProbe]" or "Moves the orb-augment item to the backpack and back (cycles and delay from the sliders below), logs stats as [OrbProbe]")
		ui.local_cheats = dbg_menu:Find("Local Test Cheats") or dbg_menu:Switch("Local Test Cheats", false, "\u{f0e7}")
		ui.local_cheats:ForceLocalization(ru and "Читы для локального теста" or "Local test cheats")
		ui.local_cheats:ToolTip(ru and "sv_cheats, god mode, host_timescale 3. Только в своём лобби. Выключение возвращает timescale 1" or "sv_cheats, god mode, host_timescale 3. Own lobby only. Off restores timescale 1")
		ui.orb_auto = dbg_menu:Find("Invoker Orb Autotest") or dbg_menu:Button("Invoker Orb Autotest", function() end)
		ui.orb_auto:SetCallback(function() ui.orb_auto_req = true end)
		ui.orb_auto:ForceLocalization(ru and "Автотест сфер Инвокера (БЕТА, непротестовано)" or "Invoker orb autotest (BETA, untested)")
		ui.orb_auto:ToolTip(ru and "Своё лобби: читы и timescale 3, бот фармит, пока примочка на сферу не встанет в предмет и не будет свободного слота рюкзака, потом timescale 1 и проба N циклов, лог [OrbProbe]" or "Own lobby: cheats and timescale 3, bot farms until an orb augment is socketed and a backpack slot is free, then timescale 1 and an N-cycle probe, log [OrbProbe]")
		ui.orb_cycles = dbg_menu:Find("Orb Probe Cycles") or dbg_menu:Slider("Orb Probe Cycles", 1, 300, 20, "%d")
		ui.orb_cycles:ForceLocalization(ru and "Циклов перекладки" or "Probe cycles")
		ui.orb_cycles:ToolTip(ru and "Сколько раз убрать и вернуть предмет: и для пробы, и для автотеста" or "How many move-out/move-back cycles, for both probe and autotest")
	end
	ui.orb_delay = dbg_menu:Find("Orb Probe Delay") or dbg_menu:Slider("Orb Probe Delay", 1, 500, 80, "%dms")
	ui.orb_delay:ForceLocalization(ru and "Пауза перекладки" or "Move delay")
	ui.orb_delay:ToolTip(ru and "Пауза после каждой команды перемещения. Меньше = быстрее. Если статы начнут отставать или предмет не успевает переехать, подними" or "Pause after each move order. Lower = faster. Raise it if stats lag or moves fail")
	ui.orb_pump = PAGES.moved_switch(ab_menu, PAGES.group(PAGES.tricks, "Item tricks"), "Invoker Orb Abuse", false, "\u{f0e7}")
	pcall(function() PAGES.group(PAGES.tricks, "Item tricks"):ForceLocalization(language_code == "ru" and "Предметы" or "Items") end)
	ui.orb_pump:ForceLocalization(ru and "Абуз сфер Инвокера" or "Invoker orb abuse")
	ui.orb_pump:ToolTip(ru and "Invoker: магазин в приоритете берёт примочки QUAS/WEX/EXORT LEVELS, бережёт предметы с ними и держит слот рюкзака свободным, а в шлюзе между раундами бот сам перекладывает эти предметы в рюкзак и обратно (каждая перекладка даёт статы). Покупает только при включённом Self-Play. Это эксплойт, его могут заметить и наказать. Стоп при враге в 1300, смерти, старте раунда, магазине, диалоге NPC или если статы не растут, предмет возвращается на место" or "Invoker: the shop prioritizes QUAS/WEX/EXORT LEVELS augments, protects the items holding them and keeps a backpack slot free; in the airlock between rounds the bot moves those items to the backpack and back by itself (each move gives stats). Buys only with Self-Play on. This is an exploit and may be detected. Stops on an enemy within 1300, death, round start, shop, NPC dialog or when stats do not grow; items are put back")
end

local font = Render.LoadFont("Inter", Enum.FontCreate.FONTFLAG_ANTIALIAS, 600)

local sizes, sizes_n = {}, 0
local function measure(size, text)
	local by_size = sizes[size]
	local v = by_size and by_size[text]
	if v then return v end
	if sizes_n > 4000 then sizes, sizes_n = {}, 0 end
	by_size = sizes[size]
	if not by_size then by_size = {}; sizes[size] = by_size end
	v = Render.TextSize(font, size, text)
	by_size[text] = v
	sizes_n = sizes_n + 1
	return v
end

local HERO_PLAN = __require("assets.dc_hero_plan")
local SOUVENIR_TIER = {
	adepts_talon = "B", admirals_cutlass = "B", aether_echoes = "A", aggrons_lucky_tibia = "A", arcane_bolt = "A",
	arctic_coat = "S", attunement_core = "B", autocannon = "S", aviators_radio = "A", bandits_net = "A",
	barbed_plate = "A", bear_scouts_sash = "A", behemoths_sinew = "A", berserkers_blood = "B", berserkers_kit = "A",
	blade_dance = "A", bladed_fletchettes = "B", blastfire_wraith = "A", bloody_stew = "B", bombastic_ordnance = "A",
	bone_guard = "B", boomstick = "A", bottomless_gullet = "B", brightest_core = "S", bristleback = "B",
	bronze_legion_emblem = "S", captains_wheel = "S", caustic_finale = "A", celestial_saddle = "A",
	chaotic_sacrifice = "B", chilling_cane = "A", claddish_cutlass = "A", clasureme_cloak = "B", cluster_charge = "S",
	colosseum = "A", commanders_warhorn = "A", conifer_caltrops = "B", counter_helix = "A", curiosity = "C",
	damathryx_belt = "C", dancing_dragon = "C", dark_rift_scythe = "A", deadeye_flintlocks = "A", death_ward = "A",
	deploy_turrets = "A", dezun_charm = "B", dimensional_blade = "A", dirty_claws = "A", double_bubble = "B",
	dragon_shells = "A", drum_magazine = "B", eldwurms_heart = "A", emberfall_gauntlets = "B",
	executioners_whetstone = "B", false_prophets_manuscripts = "C", fatal_bonds = "A", fatespinners_threads = "B",
	fire_remnant = "C", flak_bombs = "S", flux_repulsor = "A", frenzied_whistle = "A", frogling_flippers = "A",
	froglings = "B", frostbite_skull = "A", frostbound_compass = "A", frosty_locket = "A", gatling_core = "B",
	goblins_greed = "A", gorgons_gem = "B", gravediggers_cloak = "B", gummy_vitamin = "B", healing_hammer = "B",
	healing_ward = "D", heavy_dice = "A", hexbloom_orchid = "A", holy_persuasion = "C", hypnotic_salts = "B",
	imperators_regalia = "B", ishkafels_kaleidoscope = "A", jaw_of_the_vile = "S", juxtapose = "B",
	kazurai_katana = "A", kraken_shell = "A", kraws_old_faithful = "B", legion_standard = "B", lifeline_chain = "C",
	lightning_hands = "A", mark = "B", medic_spring = "D", meteoric_lodestone = "S", miasma_fang = "A",
	miniature_igloo = "B", moon_glaive = "S", moonlit_fletching = "B", moonstrider_saddle = "C", napalm_array = "S",
	nesting_urn = "A", nishai_totem = "S", nothl_sigil = "B", old_pebble = "A", overload = "S", oyo_malt_draught = "B",
	planeshifting_gauntlets = "B", pocket_mirror = "A", porters_gauntlets = "A", prayer_beads = "C",
	proximity_mine = "B", purification = "B", pyrebrand = "B", pyromancers_flint = "A", quantum_knuckles = "A",
	rage_band = "B", raging_rotor = "A", rampage_paws = "A", red_mist_war_drum = "S", resonant_uchigatana = "A",
	resounding_gong = "A", restless_round = "B", revenant_charm = "A", reverberating_gloves = "B", rift_aid_kit = "C",
	rocket_rig = "A", royal_escort_sash = "B", runic_infusion = "B", sanctified_shroud = "B", sawed_off_barrel = "A",
	scattering_prism = "S", sea_legs = "A", seed_repeater = "A", serpent_locket = "B", shadow_wave = "B",
	shadowhawks_charm = "B", sharp_shredders = "A", shopkeepers_favor = "A", shukuchi = "C", side_gunner = "A",
	smoldering_soul = "A", solar_mirror = "C", spare_coil = "B", spectral_prowlers = "B", spiteblood_gland = "B",
	splintered_bolt = "A", spread_shooter = "A", springstep_boots = "B", squirrel_scope = "A", starcallers_sight = "S",
	stomping_metronome = "B", stonehall_gauntlet = "A", stormcrafters_armor = "B", strygwyrs_tooth = "A",
	sugarsnaps = "C", sun_beam = "B", sunbreeze_twine = "B", sunburst_quiver = "B", supernova = "C",
	swan_song_score = "A", tag_team = "B", tailwind = "B", tempest_wraps = "A", tether = "B", tiny_boat = "A",
	total_rebuke = "A", training_scope = "B", trample_hooves = "A", trick_hatchets = "A", unicycle = "D",
	veil_of_avernus = "A", veilwalkers_shroud = "B", warped_saw = "A", wheel_of_fortune = "A", whirling_death = "A",
	whirlwind_rig = "S", wild_raptors = "S", wingmans_badge = "S", wisp_spirits = "A", wizards_staff = "B",
}
local OPTION_TITLES = {
	scroll_dealer_cleanse = {"Cleanse", "Cleanse Tool", "Purge Curse", "Очистить", "Очищение", "Снять проклятие", "Инструмент очищения"},
	scroll_dealer_random_affix = {"Random Augment", "Случайное улучшение", "Случайная примочка", "Случайный аффикс", "Случайный свиток"},
	tubby_grow = {"Grow Augment", "Примочка роста", "Увеличение", "Рост", "Усилить улучшение", "Вырастить"},
	tubby_gold = {"Take the Gold", "Золото", "Взять золото", "Забрать золото"},
	ogre_magi_random_gold = {"Reach for the Chest", "Открыть шкатулку", "Потянуться к сундуку", "Открыть сундук"},
	tonko_aoe_bonus = {"Area of Effect Augment", "Keeno's Area of Effect", "Большие радиусы", "Область действия", "Радиус", "Улучшение радиуса"},
	tonko_cooldown_reduction = {"Cooldown Reduction Augment", "Keeno's Cooldown Reduction", "Быстрые перезарядки", "Перезарядка", "Снижение перезарядки", "Уменьшение перезарядки"},
	tonko_gold = {"Take the Gold", "Золото", "Взять золото", "Забрать золото"},
	bashy_gold = {"Take the Gold", "Золото", "Взять золото", "Забрать золото"},
	splashy_gold = {"Take the Gold", "Золото", "Взять золото", "Забрать золото"},
	zappy_spell_amp = {"Spell Amplification Augment", "Усиление заклинаний", "Урон от заклинаний"},
	zappy_magic_resistance = {"Magic Resistance Augment", "Сопротивление магии", "Сопротивление магическому урону"},
	zappy_gold = {"Take the Gold", "Золото", "Взять золото", "Забрать золото"},
	augment_smith_collect = {"Collect", "Claim", "Retrieve", "Забрать", "Получить", "Забрать предмет"},
	augment_smith_fill = {"Fill Augment Slots", "Заполнить слоты примочек", "Заполнить ячейки примочек", "Заполнить гнёзда примочек", "Вставить примочки", "Заполнить ячейки", "Заполнить слоты", "Заполнить гнёзда"},
	augment_tuner_reroll = {"Tune Augments", "Reroll Augments", "Настроить примочки", "Настройка примочек", "Перенастроить примочки", "Перековать примочки", "Сменить примочку", "Изменить примочку", "Улучшить примочку", "Подкрутить примочки", "Настроить улучшения", "Перековать", "Перенастроить"},
	ditto_duplicate = {"Duplicate Augment", "Дублировать примочку", "Скопировать примочку", "Копия примочки", "Дублировать", "Скопировать", "Копия улучшения"},
	doozy_universal_amplifier = {"Augment Amplifier", "Усилитель примочек", "Универсальный усилитель примочек", "Усилитель улучшений", "Универсальный усилитель"},
	doozy_item_extra_charge = {"+1 Item Charge augment", "Item Extra Charge", "Extra Charge", "Примочка +1 заряд", "+1 заряд", "Дополнительный заряд", "Второй заряд"},
	egg_keeper_take_egg = {"Take the Egg", "Accept the Egg", "Carry the Egg", "Hold the Egg", "Взять яйцо", "Забрать яйцо", "Принять яйцо", "Взять"},
	egg_keeper_turn_in_egg = {"TURN IN THE EGG", "Hand in the Egg", "Return the Egg", "Give the Egg", "Hatch the Egg", "СДАТЬ ЯЙЦО", "ВЕРНУТЬ ЯЙЦО", "ОТДАТЬ ЯЙЦО", "ПЕРЕДАТЬ ЯЙЦО", "ВЫСИДЕТЬ ЯЙЦО", "ОТДАТЬ", "СДАТЬ"},
	rubick_buy_item_dark_carnival_tome_of_aghanim = {"Buy a Tome of Aghanim", "Купить Tome of Aghanim", "Книга Аганима", "Купить книгу Аганима", "Фолиант Аганима"},
}
local ITEM_BY_TITLE = {
	["WIZARD HAT"] = "item_wizard_hat",
	["WIZARD'S HAT"] = "item_wizard_hat",
	["ШЛЯПА ВОЛШЕБНИКА"] = "item_wizard_hat",
	["КОЛПАК ВОЛШЕБНИКА"] = "item_wizard_hat",
	["SHAWL"] = "item_shawl",
	["ШАЛЬ"] = "item_shawl",
	["SPLINTMAIL"] = "item_splintmail",
	["ПЛАСТИНЧАТАЯ КОЛЬЧУГА"] = "item_splintmail",
	["ЛАМЕЛЛЯРНЫЙ ДОСПЕХ"] = "item_splintmail",
	["CHASM STONE"] = "item_chasm_stone",
	["КАМЕНЬ БЕЗДНЫ"] = "item_chasm_stone",
	["PELT OF THE OLD WOLF"] = "item_pelt_of_the_old_wolf",
	["VAMPIRE FANGS"] = "item_vampire_fangs",
	["КЛЫКИ ВАМПИРА"] = "item_vampire_fangs",
	["DAGON 5"] = "item_dagon_5",
	["NECRONOMICON 2"] = "item_necronomicon_2",
	["NECRONOMICON 3"] = "item_necronomicon_3",
	["ABYSSAL BLADE"] = "item_abyssal_blade",
	["ABYSSAL BLADE RECIPE"] = "item_recipe_abyssal_blade",
	["ACORN SHOT TOME"] = "item_dc_acorn_shot_tome",
	["ADEPT'S TALON"] = "item_dark_carnival_relic_adepts_talon",
	["ADJACENT AMPLIFIER"] = "item_dark_carnival_affix_support_adjacent",
	["ADMIRAL'S CUTLASS"] = "item_dark_carnival_relic_admirals_cutlass",
	["AEGIS OF THE IMMORTAL"] = "item_aegis",
	["AEON DISK"] = "item_aeon_disk",
	["AEON DISK RECIPE"] = "item_recipe_aeon_disk",
	["AETHER ECHOES"] = "item_dark_carnival_relic_aether_echoes",
	["AETHER LENS"] = "item_aether_lens",
	["AETHER LENS RECIPE"] = "item_recipe_aether_lens",
	["AGGRON'S LUCKY TIBIA"] = "item_dark_carnival_relic_aggrons_lucky_tibia",
	["AGHANIM'S BLESSING"] = "item_ultimate_scepter_2",
	["AGHANIM'S BLESSING - ROSHAN"] = "item_ultimate_scepter_roshan",
	["AGHANIM'S BLESSING RECIPE"] = "item_recipe_ultimate_scepter_2",
	["AGHANIM'S BLESSING — РОШАН"] = "item_ultimate_scepter_roshan",
	["AGHANIM'S SCEPTER"] = "item_ultimate_scepter",
	["AGHANIM'S SHARD"] = "item_aghanims_shard",
	["AGHANIM'S SHARD - CONSUMABLE"] = "item_aghanims_shard_roshan",
	["AGHANIM'S SHARD CONSUMED RECIPE"] = "item_recipe_aghanims_shard_2",
	["AGHANIM'S SHARD RECIPE"] = "item_recipe_aghanims_shard",
	["AGHANIM'S SHARD — РОШАН"] = "item_aghanims_shard_roshan",
	["AGHANIM'S TOME"] = "item_dark_carnival_aghanims_tome",
	["AIUSHTHA'S PENDANT"] = "item_dark_carnival_relic_holy_persuasion",
	["ANCIENT GUARDIAN"] = "item_ancient_guardian",
	["APEX"] = "item_apex",
	["ARCANE BLINK"] = "item_arcane_blink",
	["ARCANE BLINK RECIPE"] = "item_recipe_arcane_blink",
	["ARCANE BOOTS"] = "item_arcane_boots",
	["ARCANE BOOTS RECIPE"] = "item_recipe_arcane_boots",
	["ARCANE RING"] = "item_arcane_ring",
	["ARCANIST'S ARMOR"] = "item_force_field",
	["ARCTIC COAT"] = "item_dark_carnival_relic_arctic_coat",
	["ARMLET OF MORDIGGIAN"] = "item_armlet",
	["ARMLET OF MORDIGGIAN RECIPE"] = "item_recipe_armlet",
	["ASCETIC'S CAP"] = "item_ascetic_cap",
	["ASSAULT CUIRASS"] = "item_assault",
	["ASSAULT CUIRASS RECIPE"] = "item_recipe_assault",
	["ATTUNEMENT CORE"] = "item_dark_carnival_relic_attunement_core",
	["AUGMENT"] = "item_dark_carnival_enchantment_paper",
	["AUGMENT AMPLIFIER"] = "item_dark_carnival_affix_support_all",
	["AUGMENT CLEANSER"] = "item_dark_carnival_socket_tool_cleanse",
	["AUGMENT DUPLICATOR"] = "item_dark_carnival_socket_tool_duplicate",
	["AUGMENT EXTRACTOR"] = "item_dark_carnival_socket_tool_extract",
	["AUGMENT UPGRADER"] = "item_dark_carnival_socket_tool_upgrade",
	["AUTOCANNON"] = "item_dark_carnival_relic_autocannon",
	["AVIANA'S FEATHER"] = "item_avianas_feather",
	["AVIATOR'S RADIO"] = "item_dark_carnival_relic_aviators_radio",
	["AXE"] = "item_dark_carnival_relic_counter_helix",
	["AZIYOG SCYTHE"] = "item_dark_carnival_relic_dark_rift_scythe",
	["AZWRAITH'S SPEAR"] = "item_dark_carnival_relic_juxtapose",
	["BAG OF GOLD"] = "item_furion_gold_bag",
	["BALL OF LIGHT"] = "item_dark_carnival_relic_wisp_spirits",
	["BALLISTA"] = "item_dc_ballista",
	["BALLISTA RECIPE"] = "item_recipe_dc_ballista",
	["BAND OF ELVENSKIN"] = "item_boots_of_elves",
	["BANDIT'S ARBALEST"] = "item_dc_bandits_arbalest",
	["BANDIT'S NET"] = "item_dark_carnival_relic_bandits_net",
	["BARBED PLATE"] = "item_dark_carnival_relic_barbed_plate",
	["BATTLE FURY"] = "item_bfury",
	["BATTLE FURY RECIPE"] = "item_recipe_bfury",
	["BEAR SCOUT'S SASH"] = "item_dark_carnival_relic_bear_scouts_sash",
	["BEHEMOTH'S SINEW"] = "item_dark_carnival_relic_behemoths_sinew",
	["BELOVED MEMORY"] = "item_dc_ofrenda",
	["BELT OF STRENGTH"] = "item_belt_of_strength",
	["BERSERKER'S KIT"] = "item_dark_carnival_relic_berserkers_kit",
	["BLACK GRIMOIRE\\N(WARLOCK)"] = "item_black_grimoire",
	["BLACK KING BAR"] = "item_black_king_bar",
	["BLACK KING BAR RECIPE"] = "item_recipe_black_king_bar",
	["BLADE MAIL"] = "item_blade_mail",
	["BLADE MAIL RECIPE"] = "item_recipe_blade_mail",
	["BLADE OF ALACRITY"] = "item_blade_of_alacrity",
	["BLADED FLETCHETTES"] = "item_dark_carnival_relic_bladed_fletchettes",
	["BLADES OF ATTACK"] = "item_blades_of_attack",
	["BLAST RIG"] = "item_black_powder_bag",
	["BLASTFIRE WRAITH"] = "item_dark_carnival_relic_blastfire_wraith",
	["BLINK DAGGER"] = "item_blink",
	["BLITZ KNUCKLES"] = "item_blitz_knuckles",
	["BLOCK OF CHEESE"] = "item_royale_with_cheese",
	["BLOOD GRENADE"] = "item_blood_grenade",
	["BLOODSLINGER"] = "item_bloodslinger",
	["BLOODSTONE"] = "item_bloodstone",
	["BLOODSTONE RECIPE"] = "item_recipe_bloodstone",
	["BLOODTHORN"] = "item_bloodthorn",
	["BLOODTHORN RECIPE"] = "item_recipe_bloodthorn",
	["BLOODY BANNER"] = "item_dark_carnival_relic_red_mist_war_drum",
	["BLOODY STEW"] = "item_dark_carnival_relic_bloody_stew",
	["BOMBASTIC ORDNANCE"] = "item_dark_carnival_relic_bombastic_ordnance",
	["BOOK OF SHADOWS"] = "item_book_of_shadows",
	["BOOK OF THE DEAD"] = "item_necronomicon_4",
	["BOOMSTICK"] = "item_dark_carnival_relic_boomstick",
	["BOOTS OF BEARING"] = "item_boots_of_bearing",
	["BOOTS OF BEARING RECIPE"] = "item_recipe_boots_of_bearing",
	["BOOTS OF SPEED"] = "item_boots",
	["BOOTS OF TRAVEL"] = "item_travel_boots",
	["BOOTS OF TRAVEL 2"] = "item_travel_boots_2",
	["BOOTS OF TRAVEL RECIPE"] = "item_recipe_travel_boots",
	["BOTTLE"] = "item_bottle",
	["BOTTOMLESS GULLET"] = "item_dark_carnival_relic_bottomless_gullet",
	["BRACER"] = "item_bracer",
	["BRACER RECIPE"] = "item_recipe_bracer",
	["BRIGHT FEATHER"] = "item_dark_carnival_relic_sun_beam",
	["BRIGHTEST CORE"] = "item_dark_carnival_relic_brightest_core",
	["BROADSWORD"] = "item_broadsword",
	["BRONZE LEGION EMBLEM"] = "item_dark_carnival_relic_bronze_legion_emblem",
	["BRONZE LEGION GAUNTLETS"] = "item_dc_bronze_legion_gauntlets",
	["BROOM HANDLE"] = "item_broom_handle",
	["BROOM HANDLE RECIPE"] = "item_recipe_broom_handle",
	["BUCKLER"] = "item_buckler",
	["BUCKLER RECIPE"] = "item_recipe_buckler",
	["BULLWHIP"] = "item_bullwhip",
	["BULUPHONT'S AUREAL HALO"] = "item_dark_carnival_relic_resounding_gong",
	["BUSHWHACK TOME"] = "item_dc_bushwhack_tome",
	["BUTTERFLY"] = "item_butterfly",
	["CADUCEUS"] = "item_caduceus",
	["CADUCEUS RECIPE"] = "item_recipe_caduceus",
	["CALMING MASK"] = "item_dark_carnival_relic_healing_ward",
	["CAPTAIN'S WHEEL"] = "item_dark_carnival_relic_captains_wheel",
	["CELESTIAL SADDLE"] = "item_dark_carnival_relic_celestial_saddle",
	["CHAINMAIL"] = "item_chainmail",
	["CHAOTIC SACRIFICE"] = "item_dark_carnival_relic_chaotic_sacrifice",
	["CHEESE"] = "item_cheese",
	["CHILLING CANE"] = "item_dark_carnival_relic_chilling_cane",
	["CIRCLET"] = "item_circlet",
	["CIRCLET OF THE OMNISCIENCE"] = "item_dark_carnival_relic_purification",
	["CLADDISH CUTLASS"] = "item_dark_carnival_relic_claddish_cutlass",
	["CLARITY"] = "item_clarity",
	["CLASZUREME CLOAK"] = "item_dark_carnival_relic_clasureme_cloak",
	["CLAYMORE"] = "item_claymore",
	["CLOAK"] = "item_cloak",
	["CLOAK OF FLAMES"] = "item_cloak_of_flames",
	["CLUMSY NET"] = "item_clumsy_net",
	["CLUSTER BOMB"] = "item_dc_cluster_bomb",
	["CLUSTER CHARGE"] = "item_dark_carnival_relic_cluster_charge",
	["COLOSSEUM"] = "item_dark_carnival_relic_colosseum",
	["COMMANDER'S WARHORN"] = "item_dark_carnival_relic_commanders_warhorn",
	["CONIFER CALTROPS"] = "item_dark_carnival_relic_conifer_caltrops",
	["CONJURER'S CATALYST"] = "item_dc_conjurers_catalyst",
	["CONSECRATED WRAPS"] = "item_consecrated_wraps",
	["CONSECRATED WRAPS RECIPE"] = "item_recipe_consecrated_wraps",
	["CORNUCOPIA"] = "item_cornucopia",
	["CRAGGY COAT"] = "item_craggy_coat",
	["CRELLA'S CROZIER"] = "item_crellas_crozier",
	["CRELLA'S CROZIER RECIPE"] = "item_recipe_crellas_crozier",
	["CRIMSON GUARD"] = "item_crimson_guard",
	["CRIMSON GUARD RECIPE"] = "item_recipe_crimson_guard",
	["CROWN"] = "item_crown",
	["CRUSADER'S SABATONS"] = "item_dc_crusaders_sabatons",
	["CRYSTALYS"] = "item_lesser_crit",
	["CRYSTALYS RECIPE"] = "item_recipe_lesser_crit",
	["DAEDALUS"] = "item_greater_crit",
	["DAEDALUS RECIPE"] = "item_recipe_greater_crit",
	["DAGON"] = "item_dagon",
	["DAGON RECIPE"] = "item_recipe_dagon",
	["DAMATHRYX' BELT"] = "item_dark_carnival_relic_damathryx_belt",
	["DANDELION AMULET"] = "item_dandelion_amulet",
	["DEADEYE FLINTLOCKS"] = "item_dark_carnival_relic_deadeye_flintlocks",
	["DEMOLITIONIST'S BOOTS"] = "item_dc_demolitionists_boots",
	["DEMOLITIONIST'S BOOTS RECIPE"] = "item_recipe_dc_demolitionists_boots",
	["DEMON EDGE"] = "item_demon_edge",
	["DESOLATOR"] = "item_desolator",
	["DEVIL'S WILL"] = "item_dc_devils_will",
	["DEVIL'S WILL RECIPE"] = "item_recipe_dc_devils_will",
	["DEZUN CHARM"] = "item_dark_carnival_relic_dezun_charm",
	["DIADEM"] = "item_diadem",
	["DIFFUSAL BLADE"] = "item_diffusal_blade",
	["DIFFUSAL BLADE RECIPE"] = "item_recipe_diffusal_blade",
	["DIMENSIONAL BLADE"] = "item_dark_carnival_relic_dimensional_blade",
	["DIRTY CLAWS"] = "item_dark_carnival_relic_dirty_claws",
	["DISGRACED REGALIA"] = "item_dc_divine_regalia_broken",
	["DISPERSER"] = "item_disperser",
	["DISPERSER RECIPE"] = "item_recipe_disperser",
	["DIVINE RAPIER"] = "item_rapier",
	["DIVINE RAPIER RECIPE"] = "item_recipe_rapier",
	["DIVINE REGALIA"] = "item_dc_divine_regalia",
	["DOUBLE BUBBLE"] = "item_dark_carnival_relic_double_bubble",
	["DOUBLOON"] = "item_doubloon",
	["DRAGON LANCE"] = "item_dragon_lance",
	["DRAGON LANCE RECIPE"] = "item_recipe_dragon_lance",
	["DRAGON SCALE"] = "item_dragon_scale",
	["DRAGON SHELLS"] = "item_dark_carnival_relic_dragon_shells",
	["DRAGON WINGS"] = "item_dark_carnival_relic_dancing_dragon",
	["DRUM MAGAZINE"] = "item_dark_carnival_relic_drum_magazine",
	["DRUM OF ENDURANCE"] = "item_ancient_janggo",
	["DRUM OF ENDURANCE RECIPE"] = "item_recipe_ancient_janggo",
	["DUST OF APPEARANCE"] = "item_dust",
	["EAGLESONG"] = "item_eagle",
	["ECHO SABRE"] = "item_echo_sabre",
	["ELDRITCH"] = "item_dark_carnival_affix_eldritch_agility",
	["ELDWURM'S EDDA"] = "item_eldwurms_edda",
	["ELIXIR"] = "item_elixer",
	["ELVEN TUNIC"] = "item_dc_elven_tunic",
	["ELVEN TUNIC RECIPE"] = "item_recipe_dc_elven_tunic",
	["ENCHANTED MANGO"] = "item_enchanted_mango",
	["ENCHANTED QUIVER"] = "item_dc_enchanted_quiver",
	["ENCHANTED QUIVER RECIPE"] = "item_recipe_dc_enchanted_quiver",
	["ENERGY BOOSTER"] = "item_energy_booster",
	["ESSENCE DISTILLER"] = "item_essence_distiller",
	["ESSENCE DISTILLER RECIPE"] = "item_recipe_essence_distiller",
	["ETERNAL SHROUD"] = "item_eternal_shroud",
	["ETERNAL SHROUD RECIPE"] = "item_recipe_eternal_shroud",
	["ETHEREAL BLADE"] = "item_ethereal_blade",
	["ETHEREAL BLADE RECIPE"] = "item_recipe_ethereal_blade",
	["EUL'S SCEPTER OF DIVINITY"] = "item_cyclone",
	["EUL'S SCEPTER RECIPE"] = "item_recipe_cyclone",
	["EX MACHINA"] = "item_ex_machina",
	["EXECUTIONER'S WHETSTONE"] = "item_dark_carnival_relic_executioners_whetstone",
	["EXPLOSIVE BOOTS"] = "item_dark_carnival_relic_proximity_mine",
	["EXPLOSIVE SPRING"] = "item_dc_explosive_spring",
	["EXPLOSIVE SPRING RECIPE"] = "item_recipe_dc_explosive_spring",
	["EYE OF SKADI"] = "item_skadi",
	["EYE OF SKADI RECIPE"] = "item_recipe_skadi",
	["EYE OF THE VIZIER"] = "item_eye_of_the_vizier",
	["FADED BROACH"] = "item_faded_broach",
	["FAE GRENADE"] = "item_paintball",
	["FAERIE FIRE"] = "item_faerie_fire",
	["FAIRY'S TRINKET"] = "item_mysterious_hat",
	["FAIRY'S TRINKET RECIPE"] = "item_recipe_dc_fairy_trinket",
	["FALCON BLADE"] = "item_falcon_blade",
	["FALCON BLADE RECIPE"] = "item_recipe_falcon_blade",
	["FALSE PROPHET'S MANUSCRIPTS"] = "item_dark_carnival_relic_false_prophets_manuscripts",
	["FATESPINNER'S THREADS"] = "item_dark_carnival_relic_fatespinners_threads",
	["FISHING POLE"] = "item_dark_carnival_relic_kraken_shell",
	["FLAK BOMBS"] = "item_dark_carnival_relic_flak_bombs",
	["FLAMEWEAVER'S SPARK"] = "item_dark_carnival_relic_pyromancers_flint",
	["FLICKER"] = "item_flicker",
	["FLIGHTLESS TACHI"] = "item_dark_carnival_relic_kazurai_katana",
	["FLUFFY HAT"] = "item_fluffy_hat",
	["FLUX CAPACITOR"] = "item_dark_carnival_relic_flux_repulsor",
	["FORCE BOOTS"] = "item_dc_force_boots",
	["FORCE BOOTS RECIPE"] = "item_recipe_dc_force_boots",
	["FORCE STAFF"] = "item_force_staff",
	["FORCE STAFF RECIPE"] = "item_recipe_force_staff",
	["FOREBEARER'S FORTUNE"] = "item_ofrenda_pledge",
	["FRAGILE EGG"] = "item_dark_carnival_fragile_egg",
	["FRENZIED WHISTLE"] = "item_dark_carnival_relic_frenzied_whistle",
	["FROGLING BELL"] = "item_dark_carnival_relic_froglings",
	["FROGLING FLIPPERS"] = "item_dark_carnival_relic_frogling_flippers",
	["FROSTBURN SKULL"] = "item_dark_carnival_relic_frostbite_skull",
	["FROSTY LOCKET"] = "item_dark_carnival_relic_frosty_locket",
	["FUNDAMENTAL THREADS"] = "item_dark_carnival_relic_tether",
	["FUSION RUNE"] = "item_fusion_rune",
	["GASTER'S FOCUSING LENS"] = "item_dark_carnival_relic_emberfall_gauntlets",
	["GATLING CORE"] = "item_dark_carnival_relic_gatling_core",
	["GAUNTLETS OF STRENGTH"] = "item_gauntlets",
	["GEM OF TRUE SIGHT"] = "item_gem",
	["GHOST SCEPTER"] = "item_ghost",
	["GIANT'S RING"] = "item_dc_giants_ring",
	["GIANT'S RING RECIPE"] = "item_recipe_dc_giants_ring",
	["GLASS CANNON"] = "item_dark_carnival_affix_event_npc_glass_cannon",
	["GLEIPNIR"] = "item_gungir",
	["GLEIPNIR RECIPE"] = "item_recipe_gungir",
	["GLIMMER CAPE"] = "item_glimmer_cape",
	["GLIMMER CAPE RECIPE"] = "item_recipe_glimmer_cape",
	["GLOVES OF HASTE"] = "item_gloves",
	["GORGON'S GEM"] = "item_dark_carnival_relic_gorgons_gem",
	["GRAND MAGUS STAFF"] = "item_dark_carnival_relic_curiosity",
	["GRAVEDIGGER'S CLOAK"] = "item_dark_carnival_relic_gravediggers_cloak",
	["GREAT HEALING LOTUS"] = "item_great_famango",
	["GREATER FAERIE FIRE"] = "item_greater_faerie_fire",
	["GREATER HEALING LOTUS"] = "item_greater_famango",
	["GREATER HORN OF BATTLE"] = "item_horn_of_battle_greater",
	["GREEVIL TAFFY"] = "item_halloween_candy_corn",
	["GRIS-GRIS"] = "item_grisgris",
	["GROVE BOW"] = "item_dc_grove_bow",
	["GROVE BOW RECIPE"] = "item_recipe_dc_grove_bow",
	["GROW"] = "item_dark_carnival_affix_event_npc_tiny_grow",
	["GUARDIAN GREAVES"] = "item_guardian_greaves",
	["GUARDIAN GREAVES RECIPE"] = "item_recipe_guardian_greaves",
	["GUMMY VITAMIN"] = "item_dark_carnival_relic_gummy_vitamin",
	["HAND OF MIDAS"] = "item_hand_of_midas",
	["HAND OF MIDAS RECIPE"] = "item_recipe_hand_of_midas",
	["HARPOON"] = "item_harpoon",
	["HARPOON RECIPE"] = "item_recipe_harpoon",
	["HAVOC HAMMER"] = "item_dc_havoc_hammer",
	["HAVOC HAMMER RECIPE"] = "item_recipe_dc_havoc_hammer",
	["HEADDRESS"] = "item_headdress",
	["HEADDRESS RECIPE"] = "item_recipe_headdress",
	["HEALING LOTUS"] = "item_famango",
	["HEALING SALVE"] = "item_flask",
	["HEART OF TARRASQUE"] = "item_heart",
	["HEART OF TARRASQUE RECIPE"] = "item_recipe_heart",
	["HEAVEN'S HALBERD"] = "item_heavens_halberd",
	["HEAVEN'S HALBERD RECIPE"] = "item_recipe_heavens_halberd",
	["HEAVY DICE"] = "item_dark_carnival_relic_heavy_dice",
	["HELM OF IRON WILL"] = "item_helm_of_iron_will",
	["HELM OF THE DOMINATOR"] = "item_helm_of_the_dominator",
	["HELM OF THE DOMINATOR RECIPE"] = "item_recipe_helm_of_the_dominator",
	["HELM OF THE OVERLORD"] = "item_helm_of_the_overlord",
	["HELM OF THE OVERLORD RECIPE"] = "item_recipe_helm_of_the_overlord",
	["HEXBLOOM ORCHID"] = "item_dark_carnival_relic_hexbloom_orchid",
	["HEXED BARGIN"] = "item_dark_carnival_affix_event_npc_life_broker_shop_discount",
	["HOLY LOCKET"] = "item_holy_locket",
	["HOLY LOCKET RECIPE"] = "item_recipe_holy_locket",
	["HOOD OF DEFIANCE"] = "item_hood_of_defiance",
	["HORN OF BATTLE"] = "item_horn_of_battle",
	["HURRICANE PIKE"] = "item_hurricane_pike",
	["HURRICANE PIKE RECIPE"] = "item_recipe_hurricane_pike",
	["HYDRA'S BREATH"] = "item_hydras_breath",
	["HYDRA'S BREATH RECIPE"] = "item_recipe_hydras_breath",
	["HYPERSTONE"] = "item_hyperstone",
	["HYPNOTIC SALTS"] = "item_dark_carnival_relic_hypnotic_salts",
	["ILLUSIONIST'S CAPE"] = "item_illusionsts_cape",
	["IMP CLAW"] = "item_dc_imp_claw",
	["IMP CLAW RECIPE"] = "item_recipe_dc_imp_claw",
	["IMPERATOR'S REGALIA"] = "item_dark_carnival_relic_imperators_regalia",
	["INFUSED RAINDROPS"] = "item_infused_raindrop",
	["IRON BRANCH"] = "item_branches",
	["IRON TALON RECIPE"] = "item_recipe_iron_talon",
	["IRONWOOD NUT"] = "item_foragers_stats",
	["IRONWOOD TREE"] = "item_ironwood_tree",
	["ISHKAFEL'S KALEIDOSCOPE"] = "item_dark_carnival_relic_ishkafels_kaleidoscope",
	["ITEM ACTIVE ABILITY"] = "item_dark_carnival_affix_item_active_bonus",
	["ITEM BASE STATS"] = "item_dark_carnival_affix_item_stat_bonus",
	["ITEM EXTRA CHARGE"] = "item_dark_carnival_affix_item_extra_charge",
	["JAVELIN"] = "item_javelin",
	["JAW OF THE VILE"] = "item_dark_carnival_relic_jaw_of_the_vile",
	["KAYA"] = "item_kaya",
	["KAYA AND SANGE"] = "item_kaya_and_sange",
	["KAYA AND SANGE RECIPE"] = "item_recipe_kaya_and_sange",
	["KAYA RECIPE"] = "item_recipe_kaya",
	["KEEN BEACON"] = "item_dark_carnival_relic_deploy_turrets",
	["KEEN OPTIC"] = "item_dc_keen_optic",
	["KEEN OPTIC RECIPE"] = "item_recipe_dc_keen_optic",
	["KHANDA"] = "item_dc_khanda",
	["KHANDA RECIPE"] = "item_recipe_dc_khanda",
	["KING'S PINCER"] = "item_dark_carnival_relic_caustic_finale",
	["KRAW'S OLD FAITHFUL"] = "item_dark_carnival_relic_kraws_old_faithful",
	["LANCE OF PURSUIT"] = "item_lance_of_pursuit",
	["LEGION STANDARD"] = "item_dark_carnival_relic_legion_standard",
	["LEVIATHAN'S FISH"] = "item_tidehunter_fish",
	["LIFELINE CHAIN"] = "item_dark_carnival_relic_lifeline_chain",
	["LIGHT COLLECTOR"] = "item_light_collector",
	["LIGHTNING GENERAL'S HAT"] = "item_dark_carnival_relic_overload",
	["LINKEN'S SPHERE"] = "item_sphere",
	["LINKEN'S SPHERE RECIPE"] = "item_recipe_sphere",
	["LOOMKEEPER'S CHAUSSES"] = "item_dark_carnival_relic_shukuchi",
	["LOTUS ORB"] = "item_lotus_orb",
	["LOTUS ORB RECIPE"] = "item_recipe_lotus_orb",
	["MADSTONE BUNDLE"] = "item_madstone_bundle",
	["MAELSTROM"] = "item_maelstrom",
	["MAELSTROM RECIPE"] = "item_recipe_maelstrom",
	["MAGE SLAYER"] = "item_mage_slayer",
	["MAGE SLAYER RECIPE"] = "item_recipe_mage_slayer",
	["MAGIC STICK"] = "item_magic_stick",
	["MAGIC WAND"] = "item_magic_wand",
	["MAGIC WAND RECIPE"] = "item_recipe_magic_wand",
	["MANGO TREE"] = "item_mango_tree",
	["MANTA STYLE"] = "item_manta",
	["MANTA STYLE RECIPE"] = "item_recipe_manta",
	["MANTLE OF INTELLIGENCE"] = "item_mantle",
	["MARTYR'S PLATE"] = "item_martyrs_plate",
	["MASK OF MADNESS"] = "item_mask_of_madness",
	["MASK OF MADNESS RECIPE"] = "item_recipe_mask_of_madness",
	["MEDIC SPRING"] = "item_dark_carnival_relic_medic_spring",
	["MEKANSM"] = "item_mekansm",
	["MEKANSM RECIPE"] = "item_recipe_mekansm",
	["MERCY & GRACE"] = "item_muertas_gun",
	["METEOR HAMMER"] = "item_meteor_hammer",
	["METEOR HAMMER RECIPE"] = "item_recipe_meteor_hammer",
	["MIASMA FANG"] = "item_dark_carnival_relic_miasma_fang",
	["MINIATURE IGLOO"] = "item_dark_carnival_relic_miniature_igloo",
	["MINOTAUR HORN"] = "item_dc_minotaur_horn",
	["MINOTAUR HORN RECIPE"] = "item_recipe_dc_minotaur_horn",
	["MIRROR SHIELD"] = "item_mirror_shield",
	["MISTWOODS STRIDERS"] = "item_dc_mistwoods_striders",
	["MITHRIL HAMMER"] = "item_mithril_hammer",
	["MJOLLNIR"] = "item_mjollnir",
	["MJOLLNIR RECIPE"] = "item_recipe_mjollnir",
	["MOMENT OF COURAGE TOME"] = "item_dc_moment_of_courage_tome",
	["MONKEY KING BAR"] = "item_monkey_king_bar",
	["MONKEY KING BAR RECIPE"] = "item_recipe_monkey_king_bar",
	["MONKEY'S PAW"] = "item_dark_carnival_relic_monkeys_paw",
	["MOON SHARD"] = "item_moon_shard",
	["MOONLIT FLETCHING"] = "item_dark_carnival_relic_moonlit_fletching",
	["MOONSTRIDER SADDLE"] = "item_dark_carnival_relic_moonstrider_saddle",
	["MORBID MASK"] = "item_lifesteal",
	["MYSTIC STAFF"] = "item_mystic_staff",
	["NAPALM ARRAY"] = "item_dark_carnival_relic_napalm_array",
	["NECRONOMICON"] = "item_necronomicon",
	["NECRONOMICON RECIPE"] = "item_recipe_necronomicon",
	["NESTING URN"] = "item_dark_carnival_relic_nesting_urn",
	["NETHER SHAWL"] = "item_nether_shawl",
	["NIGHTSILVER GLAIVE"] = "item_dark_carnival_relic_moon_glaive",
	["NISHAI TOTEM"] = "item_dark_carnival_relic_nishai_totem",
	["NIVAN DICE"] = "item_dark_carnival_relic_nivan_dice",
	["NOTHL SIGIL"] = "item_dark_carnival_relic_nothl_sigil",
	["NOTHL SPEAR"] = "item_dark_carnival_relic_berserkers_blood",
	["NULL TALISMAN"] = "item_null_talisman",
	["NULL TALISMAN RECIPE"] = "item_recipe_null_talisman",
	["NULLIFIER"] = "item_nullifier",
	["NULLIFIER RECIPE"] = "item_recipe_nullifier",
	["OBLIVION PENDANT"] = "item_dark_carnival_relic_oblivion_pendant",
	["OBLIVION STAFF"] = "item_oblivion_staff",
	["OBSERVER AND SENTRY WARDS"] = "item_ward_dispenser",
	["OBSERVER WARD"] = "item_ward_observer",
	["OCEAN HEART"] = "item_ocean_heart",
	["OCTARINE CORE"] = "item_octarine_core",
	["OCTARINE CORE RECIPE"] = "item_recipe_octarine_core",
	["OCTARINE WAND"] = "item_dark_carnival_relic_octarine_wand",
	["OFRENDA"] = "item_dc_ofrenda",
	["OGRE AXE"] = "item_ogre_axe",
	["OGRE SEAL TOTEM"] = "item_dc_ogre_seal_totem",
	["OLD PEBBLE"] = "item_dark_carnival_relic_old_pebble",
	["OLYMPIAN GAUNTLETS"] = "item_dark_carnival_relic_lightning_hands",
	["ORB OF BLIGHT"] = "item_blight_stone",
	["ORB OF CORROSION"] = "item_orb_of_corrosion",
	["ORB OF CORROSION RECIPE"] = "item_recipe_orb_of_corrosion",
	["ORB OF FROST"] = "item_orb_of_frost",
	["ORB OF VENOM"] = "item_orb_of_venom",
	["ORCHID MALEVOLENCE"] = "item_orchid",
	["ORCHID MALEVOLENCE RECIPE"] = "item_recipe_orchid",
	["OVERPROTECTIVE WISPS"] = "item_dark_carnival_relic_enchantress_wisps",
	["OVERWHELMING BLINK"] = "item_overwhelming_blink",
	["OVERWHELMING BLINK RECIPE"] = "item_recipe_overwhelming_blink",
	["OVERWHELMING ODDS TOME"] = "item_dc_overwhelming_odds_tome",
	["OYO MALT DRAUGHT"] = "item_dark_carnival_relic_oyo_malt_draught",
	["PALADIN SWORD"] = "item_dc_paladin_sword",
	["PALADIN SWORD RECIPE"] = "item_recipe_dc_paladin_sword",
	["PARAGON'S HAMMER"] = "item_dark_carnival_relic_healing_hammer",
	["PARASMA"] = "item_devastator",
	["PARASMA RECIPE"] = "item_recipe_devastator",
	["PAVISE"] = "item_pavise",
	["PAVISE RECIPE"] = "item_recipe_pavise",
	["PELT OF THE OLD WOLF RECIPE"] = "item_recipe_pelt_of_the_old_wolf",
	["PENTA-EDGED SWORD"] = "item_dc_penta_edged_sword",
	["PENTA-EDGED SWORD RECIPE"] = "item_recipe_dc_penta_edged_sword",
	["PERSEVERANCE"] = "item_pers",
	["PHASE BOOTS"] = "item_phase_boots",
	["PHILOSOPHER'S STONE"] = "item_philosophers_stone",
	["PHOENIX ASH"] = "item_phoenix_ash",
	["PHYLACTERY"] = "item_phylactery",
	["PHYLACTERY RECIPE"] = "item_recipe_phylactery",
	["PIPE OF INSIGHT"] = "item_pipe",
	["PIPE OF INSIGHT RECIPE"] = "item_recipe_pipe",
	["PLANESHIFTING GAUNTLETS"] = "item_dark_carnival_relic_planeshifting_gauntlets",
	["PLATEMAIL"] = "item_platemail",
	["PLUNGE"] = "item_dark_carnival_affix_event_npc_splashy_plunge_str_agi",
	["POCKET MIRROR"] = "item_dark_carnival_relic_pocket_mirror",
	["POINT BOOSTER"] = "item_point_booster",
	["PORTER'S GAUNTLETS"] = "item_dark_carnival_relic_porters_gauntlets",
	["POSSESSED MASK"] = "item_possessed_mask",
	["POWER TREADS"] = "item_power_treads",
	["PRAYER BEADS"] = "item_dark_carnival_relic_prayer_beads",
	["PRESS THE ATTACK TOME"] = "item_dc_press_the_attack_tome",
	["PRINCE'S KNIFE"] = "item_dc_princes_knife",
	["PRINCE'S KNIFE RECIPE"] = "item_recipe_dc_princes_knife",
	["PROXIMITY MINE TOME"] = "item_dc_proximity_mine_tome",
	["PUPIL'S GIFT"] = "item_pupils_gift",
	["PYREBRAND"] = "item_dc_pyrebrand",
	["QALDIN'S PINCER"] = "item_dark_carnival_relic_qaldins_pincer",
	["QUANTUM KNUCKLES"] = "item_dark_carnival_relic_quantum_knuckles",
	["QUARTERSTAFF"] = "item_quarterstaff",
	["QUELLING BLADE"] = "item_quelling_blade",
	["QUICKENING CHARM"] = "item_dc_quickening_charm",
	["QUICKENING CHARM RECIPE"] = "item_recipe_dc_quickening_charm",
	["QUICKSILVER AMULET"] = "item_quicksilver_amulet",
	["RADIANCE"] = "item_radiance",
	["RADIANCE RECIPE"] = "item_recipe_radiance",
	["RAGE BAND"] = "item_dark_carnival_relic_rage_band",
	["RAGING ROTOR"] = "item_dark_carnival_relic_raging_rotor",
	["RAMPAGE PAWS"] = "item_dark_carnival_relic_rampage_paws",
	["RAZZIL'S MIDAS TONIC"] = "item_dark_carnival_relic_goblins_greed",
	["REACTIVE TAZER TOME"] = "item_dc_reactive_tazer_tome",
	["REAVER"] = "item_reaver",
	["RECIPE: BOOK OF THE DEAD"] = "item_recipe_necronomicon_4",
	["RECIPE: FALLEN SKY"] = "item_recipe_fallen_sky",
	["RECIPE: SLIPPERS OF THE ABYSS"] = "item_recipe_slippers_of_the_abyss",
	["RECIPE: TREADS OF ERMACOR"] = "item_recipe_treads_of_ermacor",
	["RECIPE: VAMBRACE"] = "item_recipe_dc_vambrace",
	["RECIPE: WAND OF THE BRINE"] = "item_recipe_wand_of_the_brine",
	["RECIPE: WATCHER'S GAZE"] = "item_recipe_watchers_gaze",
	["REFRESHER ORB"] = "item_refresher",
	["REFRESHER ORB RECIPE"] = "item_recipe_refresher",
	["REFRESHER SHARD"] = "item_refresher_shard",
	["REPAIR KIT"] = "item_repair_kit",
	["RESONANT UCHIGATANA"] = "item_dark_carnival_relic_resonant_uchigatana",
	["RESTLESS STAGE"] = "item_dark_carnival_relic_restless_round",
	["BLOATED BILESAC"] = "item_dark_carnival_relic_bloated_bilesac",
	["CURSE WHISTLE"] = "item_dark_carnival_relic_curse_whistle",
	["ENGORGER'S ORB"] = "item_dark_carnival_relic_engorgers_orb",
	["FERTILE WRAPS"] = "item_dark_carnival_relic_fertile_wraps",
	["GLEAMING HAMMER"] = "item_dark_carnival_relic_gleaming_hammer",
	["PULSAR EXPLOSION"] = "item_dark_carnival_relic_pulsar_explosion",
	["RESTLESS ROUND"] = "item_dark_carnival_relic_restless_round",
	["SOLAR BATTERY"] = "item_dark_carnival_relic_solar_battery",
	["SUNWARD ARMOR"] = "item_dark_carnival_relic_sunward_armor",
	["ДУБЛИКАТОР ПРИМОЧЕК"] = "item_dark_carnival_socket_tool_duplicate",
	["ИЗВЛЕКАТЕЛЬ ПРИМОЧЕК"] = "item_dark_carnival_socket_tool_extract",
	["ОЧИСТИТЕЛЬ ПРИМОЧЕК"] = "item_dark_carnival_socket_tool_cleanse",
	["УЛУЧШАТЕЛЬ ПРИМОЧЕК"] = "item_dark_carnival_socket_tool_upgrade",
	["REVENANT CHARM"] = "item_dark_carnival_relic_revenant_charm",
	["REVENANT'S TOME"] = "item_dc_revenants_tome",
	["REVERBERATING GLOVES"] = "item_dark_carnival_relic_reverberating_gloves",
	["RIFT AID KIT"] = "item_dark_carnival_relic_rift_aid_kit",
	["RIFTSHADOW CRYSTAL"] = "item_dark_carnival_relic_riftshadow_crystal",
	["RIGWARL'S BACKPLATE"] = "item_dark_carnival_relic_bristleback",
	["RING OF AQUILA"] = "item_ring_of_aquila",
	["RING OF BASILIUS"] = "item_ring_of_basilius",
	["RING OF BASILIUS RECIPE"] = "item_recipe_ring_of_basilius",
	["RING OF HEALTH"] = "item_ring_of_health",
	["RING OF PROTECTION"] = "item_ring_of_protection",
	["RING OF REGEN"] = "item_ring_of_regen",
	["RING OF TARRASQUE"] = "item_ring_of_tarrasque",
	["RISTUL'S DEVOTION"] = "item_ristuls_devotion",
	["RISTUL'S DEVOTION RECIPE"] = "item_recipe_ristuls_devotion",
	["RIZZRAK'S SAW"] = "item_dark_carnival_relic_whirling_death",
	["ROBE OF THE MAGI"] = "item_robe",
	["ROCKET RIG"] = "item_dark_carnival_relic_rocket_rig",
	["ROD OF ATOS"] = "item_rod_of_atos",
	["ROD OF ATOS RECIPE"] = "item_recipe_rod_of_atos",
	["ROSHAN'S BANNER"] = "item_roshans_banner",
	["ROYAL ESCORT SASH"] = "item_dark_carnival_relic_royal_escort_sash",
	["ROYAL JELLY"] = "item_royal_jelly",
	["RUNE CACHE"] = "item_dark_carnival_relic_runic_infusion",
	["SABATONS OF MORDIGGIAN"] = "item_berserkers_sabatons",
	["SACRED RELIC"] = "item_relic",
	["SADRON'S FOURFOLD SPLINTER"] = "item_dark_carnival_relic_frostbound_compass",
	["SAFETY BUBBLE"] = "item_safety_bubble",
	["SAGE'S MASK"] = "item_sobi_mask",
	["SANCTIFIED SHROUD"] = "item_dark_carnival_relic_sanctified_shroud",
	["SANGE"] = "item_sange",
	["SANGE AND YASHA"] = "item_sange_and_yasha",
	["SANGE RECIPE"] = "item_recipe_sange",
	["SATANIC"] = "item_satanic",
	["SATANIC RECIPE"] = "item_recipe_satanic",
	["SAWED-OFF BARREL"] = "item_dark_carnival_relic_sawed_off_barrel",
	["SCATTERING PRISM"] = "item_dark_carnival_relic_scattering_prism",
	["SCROLL OF AGHANIM"] = "item_dark_carnival_scroll_of_aghanim",
	["SCRYING SHOVEL"] = "item_ofrenda_shovel",
	["SCURRY TOME"] = "item_dc_scurry_tome",
	["SCYTHE OF VYSE"] = "item_sheepstick",
	["SCYTHE OF VYSE RECIPE"] = "item_recipe_sheepstick",
	["SEA LEGS"] = "item_dark_carnival_relic_sea_legs",
	["SEED REPEATER"] = "item_dark_carnival_relic_seed_repeater",
	["SEEDS OF SERENITY"] = "item_seeds_of_serenity",
	["SEER STONE"] = "item_seer_stone",
	["SENTRY WARD"] = "item_ward_sentry",
	["SERPENT LOCKET"] = "item_dark_carnival_relic_serpent_locket",
	["SHADOW AMULET"] = "item_shadow_amulet",
	["SHADOW BLADE"] = "item_invis_sword",
	["SHADOW PRIEST'S CHASUBLE"] = "item_dark_carnival_relic_shadow_wave",
	["SHADOWHAWK'S CHARM"] = "item_dark_carnival_relic_shadowhawks_charm",
	["SHARP SHREDDERS"] = "item_dark_carnival_relic_sharp_shredders",
	["SHARPSHOOTER TOME"] = "item_dc_sharpshooter_tome",
	["SHIVA'S GUARD"] = "item_shivas_guard",
	["SHIVA'S GUARD RECIPE"] = "item_recipe_shivas_guard",
	["SHODO TANTO"] = "item_dark_carnival_relic_mark",
	["SHOPKEEPER VOUCHER"] = "item_dark_carnival_relic_shopkeeper_voucher",
	["SHOPKEEPER'S FAVOR"] = "item_dark_carnival_relic_shopkeepers_favor",
	["SHRINK"] = "item_dark_carnival_affix_event_npc_tiny_shrink",
	["SIDE GUNNER"] = "item_dark_carnival_relic_side_gunner",
	["SILVER EDGE"] = "item_silver_edge",
	["SILVER EDGE RECIPE"] = "item_recipe_silver_edge",
	["SKELETAL GRIMOIRE"] = "item_dark_carnival_relic_bone_guard",
	["SKULL BASHER"] = "item_basher",
	["SKULL BASHER RECIPE"] = "item_recipe_basher",
	["SKYPIERCER"] = "item_skypiercer",
	["SKYPIERCER RECIPE"] = "item_recipe_skypiercer",
	["SLIPPERS OF AGILITY"] = "item_slippers",
	["SLIPPERS OF THE ABYSS"] = "item_slippers_of_the_abyss",
	["SLOM WHISTLE"] = "item_dark_carnival_relic_wild_raptors",
	["SLYRAK'S HEART"] = "item_dark_carnival_relic_eldwurms_heart",
	["SMOKE OF DECEIT"] = "item_smoke_of_deceit",
	["SMOLDERING SOUL"] = "item_dark_carnival_relic_smoldering_soul",
	["SNOWBALL FROM COBALT"] = "item_dark_carnival_relic_tag_team",
	["SOL APEX MIRROR"] = "item_dark_carnival_relic_solar_mirror",
	["SOLAR CREST"] = "item_solar_crest",
	["SOLAR CREST RECIPE"] = "item_recipe_solar_crest",
	["SOUL BOOSTER"] = "item_soul_booster",
	["SOUL RING"] = "item_soul_ring",
	["SOUL RING RECIPE"] = "item_recipe_soul_ring",
	["SOUVENIR BAG"] = "item_dark_carnival_relic_satchel",
	["SOUVENIRS"] = "item_dark_carnival_souvenir_activator",
	["SPARE COIL"] = "item_dark_carnival_relic_spare_coil",
	["SPECIALIST'S ARRAY"] = "item_specialists_array",
	["SPECIALIST'S ARRAY RECIPE"] = "item_recipe_specialists_array",
	["SPECTRAL PROWLERS"] = "item_dark_carnival_relic_spectral_prowlers",
	["SPELL PRISM"] = "item_dc_spell_prism",
	["SPELL PRISM RECIPE"] = "item_recipe_dc_spell_prism",
	["SPELLSLINGER"] = "item_dark_carnival_relic_spellslinger",
	["SPIRIT VESSEL"] = "item_spirit_vessel",
	["SPIRIT VESSEL RECIPE"] = "item_recipe_spirit_vessel",
	["SPITEBLOOD GLAND"] = "item_dark_carnival_relic_spiteblood_gland",
	["SPLASH"] = "item_dark_carnival_affix_event_npc_splashy_splash_str_agi",
	["SPLINTERED BOLT"] = "item_dark_carnival_relic_splintered_bolt",
	["SPREAD SHOOTER"] = "item_dark_carnival_relic_spread_shooter",
	["SPRINGSTEP BOOTS"] = "item_dark_carnival_relic_springstep_boots",
	["SQUIRREL SCOPE"] = "item_dark_carnival_relic_squirrel_scope",
	["STAFF OF THE SCION"] = "item_dark_carnival_relic_arcane_bolt",
	["STAFF OF WIZARDRY"] = "item_staff_of_wizardry",
	["STARCALLER'S SIGHT"] = "item_dark_carnival_relic_starcallers_sight",
	["STARFORGE"] = "item_starforge",
	["STARFORGE RECIPE"] = "item_recipe_starforge",
	["STASIS TRAP"] = "item_dc_tesla_coil",
	["STICKY BOMB TOME"] = "item_dc_sticky_bomb_tome",
	["STOMPING METRONOME"] = "item_dark_carnival_relic_stomping_metronome",
	["STONE OF RECALL"] = "item_stone_of_recall",
	["STONEHALL GAUNTLET"] = "item_dark_carnival_relic_stonehall_gauntlet",
	["STORMCRAFTER"] = "item_stormcrafter",
	["STORMCRAFTER'S ARMOR"] = "item_dark_carnival_relic_stormcrafters_armor",
	["STOUT SHIELD"] = "item_stout_shield",
	["STRYGWYR'S TOOTH"] = "item_dark_carnival_relic_strygwyrs_tooth",
	["STYGIAN DESOLATOR"] = "item_dc_stygian_desolator",
	["SUGARSNAPS"] = "item_dark_carnival_relic_sugarsnaps",
	["SUNBREEZE TWINE"] = "item_dark_carnival_relic_sunbreeze_twine",
	["SUNBURST QUIVER"] = "item_dark_carnival_relic_sunburst_quiver",
	["SWAN SONG SCORE"] = "item_dark_carnival_relic_swan_song_score",
	["SWIFT BLINK"] = "item_swift_blink",
	["SWIFT BLINK RECIPE"] = "item_recipe_swift_blink",
	["TALISMAN OF EVASION"] = "item_talisman_of_evasion",
	["TANGO"] = "item_tango",
	["TANGO (SHARED)"] = "item_tango_single",
	["TANGO (НЕ СВОЙ)"] = "item_tango_single",
	["TARAK'S TRIUNE ORB"] = "item_dark_carnival_relic_meteoric_lodestone",
	["TAURHORN HOOVES"] = "item_dark_carnival_relic_charge_of_darkness",
	["TELESCOPE"] = "item_spy_gadget",
	["TELESCOPE RECIPE"] = "item_recipe_dc_telescope",
	["TEMPEST WRAPS"] = "item_dark_carnival_relic_tempest_wraps",
	["TESLA COIL RECIPE"] = "item_recipe_dc_tesla_coil",
	["THE LEVELLER"] = "item_the_leveller",
	["THIRD EYE"] = "item_third_eye",
	["TIARA OF SELEMENE"] = "item_tiara_of_selemene",
	["TIER 1 TOKEN"] = "item_tier1_token",
	["TIER 2 TOKEN"] = "item_tier2_token",
	["TIER 3 TOKEN"] = "item_tier3_token",
	["TIER 4 TOKEN"] = "item_tier4_token",
	["TIER 5 TOKEN"] = "item_tier5_token",
	["TIMELESS RELIC"] = "item_dc_timeless_relic",
	["TIMELESS RELIC RECIPE"] = "item_recipe_dc_timeless_relic",
	["TINY BOAT"] = "item_dark_carnival_relic_tiny_boat",
	["TITAN SLIVER"] = "item_titan_sliver",
	["TOME OF AGHANIM"] = "item_tome_of_aghanim",
	["TOME OF KNOWLEDGE"] = "item_tome_of_knowledge",
	["TOMO'KAN BALLISTA"] = "item_dc_tomokan_ballista",
	["TOMO'KAN RINGCAP"] = "item_foragers_mana",
	["TONKO'S AREA OF EFFECT"] = "item_dark_carnival_affix_event_npc_tonko_aoe_bonus",
	["TONKO'S COOLDOWN REDUCTION"] = "item_dark_carnival_affix_event_npc_tonko_cooldown_reduction",
	["TOTAL REBUKE"] = "item_dark_carnival_relic_total_rebuke",
	["TOWN PORTAL SCROLL"] = "item_tpscroll",
	["TRAINING SCOPE"] = "item_dark_carnival_relic_training_scope",
	["TRAMPLE CLAWS"] = "item_dark_carnival_relic_trample_hooves",
	["TRANQUIL BOOTS"] = "item_tranquil_boots",
	["TRANQUIL BOOTS RECIPE"] = "item_recipe_tranquil_boots",
	["TREADS OF ERMACOR"] = "item_treads_of_ermacor",
	["TRICK HATCHETS"] = "item_dark_carnival_relic_trick_hatchets",
	["TRICKSTER CLOAK"] = "item_dc_trickster_cloak",
	["TRICKSTER CLOAK RECIPE"] = "item_recipe_dc_trickster_cloak",
	["TRIDENT"] = "item_dc_trident",
	["TRIDENT RECIPE"] = "item_recipe_dc_trident",
	["ULTIMATE ORB"] = "item_ultimate_orb",
	["ULTIMYR HELLCHAINS"] = "item_dark_carnival_relic_fatal_bonds",
	["UNICYCLE"] = "item_dark_carnival_relic_unicycle",
	["UNWAVERING CONDITION"] = "item_unwavering_condition",
	["URN OF SHADOWS"] = "item_urn_of_shadows",
	["URN OF SHADOWS RECIPE"] = "item_recipe_urn_of_shadows",
	["VAMBRACE"] = "item_dc_vambrace",
	["VAMPIRE FANGS RECIPE"] = "item_recipe_vampire_fangs",
	["VANGUARD"] = "item_vanguard",
	["VEIL OF AVERNUS"] = "item_dark_carnival_relic_veil_of_avernus",
	["VEIL OF DISCORD"] = "item_veil_of_discord",
	["VEIL OF DISCORD RECIPE"] = "item_recipe_veil_of_discord",
	["VEILWALKER'S SHROUD"] = "item_dark_carnival_relic_veilwalkers_shroud",
	["VINDICATOR'S AXE"] = "item_vindicators_axe",
	["VITAL TOADSTOOL"] = "item_foragers_health",
	["VITALITY BOOSTER"] = "item_vitality_booster",
	["VLADMIR'S OFFERING"] = "item_vladmir",
	["VLADMIR'S OFFERING RECIPE"] = "item_recipe_vladmir",
	["VOID STONE"] = "item_void_stone",
	["VOODOO MASK"] = "item_voodoo_mask",
	["VOODOO STAFF"] = "item_dark_carnival_relic_death_ward",
	["WAND OF THE BRINE"] = "item_wand_of_the_brine",
	["WARPED SAW"] = "item_dark_carnival_relic_warped_saw",
	["WATCHER'S GAZE"] = "item_watchers_gaze",
	["WHEEL OF FORTUNE"] = "item_dark_carnival_relic_wheel_of_fortune",
	["WHIRLWIND RIG"] = "item_dark_carnival_relic_whirlwind_rig",
	["WIND LACE"] = "item_wind_lace",
	["WIND WAKER"] = "item_wind_waker",
	["WIND WAKER RECIPE"] = "item_recipe_wind_waker",
	["WINGMAN'S BADGE"] = "item_dark_carnival_relic_wingmans_badge",
	["WITCH BLADE"] = "item_witch_blade",
	["WITCH BLADE RECIPE"] = "item_recipe_witch_blade",
	["WITCHBANE"] = "item_heavy_blade",
	["WITLESS SHAKO"] = "item_witless_shako",
	["WIZARD'S STAFF"] = "item_dark_carnival_relic_wizards_staff",
	["WOODLAND STRIDERS"] = "item_woodland_striders",
	["WRAITH BAND"] = "item_wraith_band",
	["WRAITH BAND RECIPE"] = "item_recipe_wraith_band",
	["WRAITH PACT"] = "item_wraith_pact",
	["WRAITH PACT RECIPE"] = "item_recipe_wraith_pact",
	["XIN'S FLAME"] = "item_dark_carnival_relic_fire_remnant",
	["YASHA"] = "item_yasha",
	["YASHA AND KAYA"] = "item_yasha_and_kaya",
	["YASHA AND KAYA RECIPE"] = "item_recipe_yasha_and_kaya",
	["YASHA RECIPE"] = "item_recipe_yasha",
	["YURNERO'S KATANA"] = "item_dark_carnival_relic_blade_dance",
	["ZAPPY'S MAGIC RESISTANCE"] = "item_dark_carnival_affix_event_npc_zappy_magic_resistance",
	["ZAPPY'S SPELL AMPLIFICATION"] = "item_dark_carnival_affix_event_npc_zappy_spell_amp",
	["ZARU'KINA CAPE"] = "item_dark_carnival_relic_tailwind",
	["ВАРДЫ"] = "item_ward_dispenser",
	["ВСПЛЕСК"] = "item_dark_carnival_affix_event_npc_splashy_splash_str_agi",
	["ГРУДА БЕЗУМРУДОВ"] = "item_madstone_bundle",
	["ГРЯВОЛЬСКАЯ ТЯНУЧКА"] = "item_halloween_candy_corn",
	["ЖЕТОН 1 РАЗРЯДА"] = "item_tier1_token",
	["ЖЕТОН 2 РАЗРЯДА"] = "item_tier2_token",
	["ЖЕТОН 3 РАЗРЯДА"] = "item_tier3_token",
	["ЖЕТОН 4 РАЗРЯДА"] = "item_tier4_token",
	["ЖЕТОН 5 РАЗРЯДА"] = "item_tier5_token",
	["МЕШОЧЕК С ЗОЛОТОМ"] = "item_furion_gold_bag",
	["ПОГРУЖЕНИЕ"] = "item_dark_carnival_affix_event_npc_splashy_plunge_str_agi",
	["РЕЦЕПТ: ABYSSAL BLADE"] = "item_recipe_abyssal_blade",
	["РЕЦЕПТ: AEON DISK"] = "item_recipe_aeon_disk",
	["РЕЦЕПТ: AETHER LENS"] = "item_recipe_aether_lens",
	["РЕЦЕПТ: AGHANIM'S BLESSING"] = "item_recipe_ultimate_scepter_2",
	["РЕЦЕПТ: AGHANIM'S SHARD"] = "item_recipe_aghanims_shard",
	["РЕЦЕПТ: AGHANIM'S SHARD (ПОГЛОЩЁННЫЙ)"] = "item_recipe_aghanims_shard_2",
	["РЕЦЕПТ: ARCANE BLINK"] = "item_recipe_arcane_blink",
	["РЕЦЕПТ: ARCANE BOOTS"] = "item_recipe_arcane_boots",
	["РЕЦЕПТ: ARMLET OF MORDIGGIAN"] = "item_recipe_armlet",
	["РЕЦЕПТ: ASSAULT CUIRASS"] = "item_recipe_assault",
	["РЕЦЕПТ: BATTLE FURY"] = "item_recipe_bfury",
	["РЕЦЕПТ: BLACK KING BAR"] = "item_recipe_black_king_bar",
	["РЕЦЕПТ: BLADE MAIL"] = "item_recipe_blade_mail",
	["РЕЦЕПТ: BLOODSTONE"] = "item_recipe_bloodstone",
	["РЕЦЕПТ: BLOODTHORN"] = "item_recipe_bloodthorn",
	["РЕЦЕПТ: BOOTS OF BEARING"] = "item_recipe_boots_of_bearing",
	["РЕЦЕПТ: BOOTS OF TRAVEL"] = "item_recipe_travel_boots",
	["РЕЦЕПТ: BRACER"] = "item_recipe_bracer",
	["РЕЦЕПТ: BUCKLER"] = "item_recipe_buckler",
	["РЕЦЕПТ: CADUCEUS"] = "item_recipe_caduceus",
	["РЕЦЕПТ: CONSECRATED WRAPS"] = "item_recipe_consecrated_wraps",
	["РЕЦЕПТ: CRELLA'S CROZIER"] = "item_recipe_crellas_crozier",
	["РЕЦЕПТ: CRIMSON GUARD"] = "item_recipe_crimson_guard",
	["РЕЦЕПТ: CRYSTALYS"] = "item_recipe_lesser_crit",
	["РЕЦЕПТ: DAEDALUS"] = "item_recipe_greater_crit",
	["РЕЦЕПТ: DAGON"] = "item_recipe_dagon",
	["РЕЦЕПТ: DIFFUSAL BLADE"] = "item_recipe_diffusal_blade",
	["РЕЦЕПТ: DISPERSER"] = "item_recipe_disperser",
	["РЕЦЕПТ: DIVINE RAPIER"] = "item_recipe_rapier",
	["РЕЦЕПТ: DRAGON LANCE"] = "item_recipe_dragon_lance",
	["РЕЦЕПТ: DRUM OF ENDURANCE"] = "item_recipe_ancient_janggo",
	["РЕЦЕПТ: ESSENCE DISTILLER"] = "item_recipe_essence_distiller",
	["РЕЦЕПТ: ETERNAL SHROUD"] = "item_recipe_eternal_shroud",
	["РЕЦЕПТ: ETHEREAL BLADE"] = "item_recipe_ethereal_blade",
	["РЕЦЕПТ: EUL'S SCEPTER OF DIVINITY"] = "item_recipe_cyclone",
	["РЕЦЕПТ: EYE OF SKADI"] = "item_recipe_skadi",
	["РЕЦЕПТ: FALCON BLADE"] = "item_recipe_falcon_blade",
	["РЕЦЕПТ: FALLEN SKY"] = "item_recipe_fallen_sky",
	["РЕЦЕПТ: FORCE STAFF"] = "item_recipe_force_staff",
	["РЕЦЕПТ: GLEIPNIR"] = "item_recipe_gungir",
	["РЕЦЕПТ: GLIMMER CAPE"] = "item_recipe_glimmer_cape",
	["РЕЦЕПТ: GUARDIAN GREAVES"] = "item_recipe_guardian_greaves",
	["РЕЦЕПТ: HAND OF MIDAS"] = "item_recipe_hand_of_midas",
	["РЕЦЕПТ: HARPOON"] = "item_recipe_harpoon",
	["РЕЦЕПТ: HEADDRESS"] = "item_recipe_headdress",
	["РЕЦЕПТ: HEART OF TARRASQUE"] = "item_recipe_heart",
	["РЕЦЕПТ: HEAVEN'S HALBERD"] = "item_recipe_heavens_halberd",
	["РЕЦЕПТ: HELM OF THE DOMINATOR"] = "item_recipe_helm_of_the_dominator",
	["РЕЦЕПТ: HELM OF THE OVERLORD"] = "item_recipe_helm_of_the_overlord",
	["РЕЦЕПТ: HOLY LOCKET"] = "item_recipe_holy_locket",
	["РЕЦЕПТ: HURRICANE PIKE"] = "item_recipe_hurricane_pike",
	["РЕЦЕПТ: HYDRA'S BREATH"] = "item_recipe_hydras_breath",
	["РЕЦЕПТ: IRON TALON"] = "item_recipe_iron_talon",
	["РЕЦЕПТ: KAYA"] = "item_recipe_kaya",
	["РЕЦЕПТ: KAYA AND SANGE"] = "item_recipe_kaya_and_sange",
	["РЕЦЕПТ: KHANDA"] = "item_recipe_dc_khanda",
	["РЕЦЕПТ: LINKEN'S SPHERE"] = "item_recipe_sphere",
	["РЕЦЕПТ: LOTUS ORB"] = "item_recipe_lotus_orb",
	["РЕЦЕПТ: MAELSTROM"] = "item_recipe_maelstrom",
	["РЕЦЕПТ: MAGE SLAYER"] = "item_recipe_mage_slayer",
	["РЕЦЕПТ: MAGIC WAND"] = "item_recipe_magic_wand",
	["РЕЦЕПТ: MANTA STYLE"] = "item_recipe_manta",
	["РЕЦЕПТ: MASK OF MADNESS"] = "item_recipe_mask_of_madness",
	["РЕЦЕПТ: MEKANSM"] = "item_recipe_mekansm",
	["РЕЦЕПТ: METEOR HAMMER"] = "item_recipe_meteor_hammer",
	["РЕЦЕПТ: MJOLLNIR"] = "item_recipe_mjollnir",
	["РЕЦЕПТ: MONKEY KING BAR"] = "item_recipe_monkey_king_bar",
	["РЕЦЕПТ: NECRONOMICON"] = "item_recipe_necronomicon",
	["РЕЦЕПТ: NULL TALISMAN"] = "item_recipe_null_talisman",
	["РЕЦЕПТ: NULLIFIER"] = "item_recipe_nullifier",
	["РЕЦЕПТ: OCTARINE CORE"] = "item_recipe_octarine_core",
	["РЕЦЕПТ: ORB OF CORROSION"] = "item_recipe_orb_of_corrosion",
	["РЕЦЕПТ: ORCHID MALEVOLENCE"] = "item_recipe_orchid",
	["РЕЦЕПТ: OVERWHELMING BLINK"] = "item_recipe_overwhelming_blink",
	["РЕЦЕПТ: PARASMA"] = "item_recipe_devastator",
	["РЕЦЕПТ: PAVISE"] = "item_recipe_pavise",
	["РЕЦЕПТ: PHYLACTERY"] = "item_recipe_phylactery",
	["РЕЦЕПТ: PIPE OF INSIGHT"] = "item_recipe_pipe",
	["РЕЦЕПТ: RADIANCE"] = "item_recipe_radiance",
	["РЕЦЕПТ: REFRESHER ORB"] = "item_recipe_refresher",
	["РЕЦЕПТ: RING OF BASILIUS"] = "item_recipe_ring_of_basilius",
	["РЕЦЕПТ: RISTUL'S DEVOTION"] = "item_recipe_ristuls_devotion",
	["РЕЦЕПТ: ROD OF ATOS"] = "item_recipe_rod_of_atos",
	["РЕЦЕПТ: SANGE"] = "item_recipe_sange",
	["РЕЦЕПТ: SATANIC"] = "item_recipe_satanic",
	["РЕЦЕПТ: SCYTHE OF VYSE"] = "item_recipe_sheepstick",
	["РЕЦЕПТ: SHIVA'S GUARD"] = "item_recipe_shivas_guard",
	["РЕЦЕПТ: SILVER EDGE"] = "item_recipe_silver_edge",
	["РЕЦЕПТ: SKULL BASHER"] = "item_recipe_basher",
	["РЕЦЕПТ: SKYPIERCER"] = "item_recipe_skypiercer",
	["РЕЦЕПТ: SOLAR CREST"] = "item_recipe_solar_crest",
	["РЕЦЕПТ: SOUL RING"] = "item_recipe_soul_ring",
	["РЕЦЕПТ: SPECIALIST'S ARRAY"] = "item_recipe_specialists_array",
	["РЕЦЕПТ: SPIRIT VESSEL"] = "item_recipe_spirit_vessel",
	["РЕЦЕПТ: STARFORGE"] = "item_recipe_starforge",
	["РЕЦЕПТ: SWIFT BLINK"] = "item_recipe_swift_blink",
	["РЕЦЕПТ: TRANQUIL BOOTS"] = "item_recipe_tranquil_boots",
	["РЕЦЕПТ: TRIDENT"] = "item_recipe_dc_trident",
	["РЕЦЕПТ: URN OF SHADOWS"] = "item_recipe_urn_of_shadows",
	["РЕЦЕПТ: VEIL OF DISCORD"] = "item_recipe_veil_of_discord",
	["РЕЦЕПТ: VLADMIR'S OFFERING"] = "item_recipe_vladmir",
	["РЕЦЕПТ: WIND WAKER"] = "item_recipe_wind_waker",
	["РЕЦЕПТ: WITCH BLADE"] = "item_recipe_witch_blade",
	["РЕЦЕПТ: WRAITH BAND"] = "item_recipe_wraith_band",
	["РЕЦЕПТ: WRAITH PACT"] = "item_recipe_wraith_pact",
	["РЕЦЕПТ: YASHA"] = "item_recipe_yasha",
	["РЕЦЕПТ: YASHA AND KAYA"] = "item_recipe_yasha_and_kaya",
	["РОСТ"] = "item_dark_carnival_affix_event_npc_tiny_grow",
	["РЫБА ЛЕВИАФАНА"] = "item_tidehunter_fish",
	["СОПРОТИВЛЕНИЕ МАГИИ ОТ ЭЛЕКТРИКА"] = "item_dark_carnival_affix_event_npc_zappy_magic_resistance",
	["СТЕКЛЯННАЯ ПУШКА"] = "item_dark_carnival_affix_event_npc_glass_cannon",
	["СУШКА"] = "item_dark_carnival_affix_event_npc_tiny_shrink",
	["УСИЛЕНИЕ ЗАКЛИНАНИЙ ОТ ЭЛЕКТРИКА"] = "item_dark_carnival_affix_event_npc_zappy_spell_amp",
	["ХРУПКОЕ ЯЙЦО"] = "item_dark_carnival_fragile_egg",
}
local GOLD_PER = {agi = 75, all = 112.5, armor = 125, attack_range = 8, attack_speed = 22.5, cast_range = 5, cdr = 120, damage = 50, evasion = 86.67, hp = 4, hp_regen = 140, int = 75, lifesteal = 50, magic_res = 50, mana = 3.2, mana_regen = 250, ms = 15, spell_amp = 70, spell_lifesteal = 45, status_res = 50, str = 75}
local ITEM_DATA = {
	item_abyssal_blade = {c = 6150, s = {agi = 15, damage = 35, str = 30}, e = "a", act = true, parts = {"item_basher", "item_dragon_lance", "item_recipe_abyssal_blade"}},
	item_aeon_disk = {c = 3000, s = {hp = 250, mana = 300, status_res = 75}, parts = {"item_vitality_booster", "item_energy_booster", "item_recipe_aeon_disk"}},
	item_aether_lens = {c = 2100, s = {cast_range = 200, mana = 300, mana_regen = 2.5}, parts = {"item_energy_booster", "item_void_stone", "item_recipe_aether_lens"}},
	item_aghanims_shard = {c = 1400},
	item_aghanims_shard_roshan = {c = 1400, act = true},
	item_ambient_sorcery = {c = 1500, s = {int = 10}},
	item_ancient_janggo = {c = 1625, s = {int = 0, str = 8}, e = "a", act = true, parts = {"item_headdress", "item_belt_of_strength", "item_wind_lace", "item_recipe_ancient_janggo"}},
	item_angels_demise = {c = 5600, s = {all = 8, hp = 450, hp_regen = 7, mana = 450, mana_regen = 3}, e = "a", parts = {"item_phylactery", "item_soul_booster"}},
	item_arcane_blink = {c = 6800, s = {int = 25}, act = true, mob = true, parts = {"item_blink", "item_mystic_staff", "item_recipe_arcane_blink"}},
	item_arcane_boots = {c = 1500, s = {mana = 150, mana_regen = 0.25, ms = 50}, act = true, boots = true, parts = {"item_boots", "item_ring_of_basilius", "item_wizard_hat", "item_recipe_arcane_boots"}},
	item_armlet = {c = 2500, s = {armor = 6, attack_speed = 25, damage = 15, hp_regen = 5}, act = true, parts = {"item_helm_of_iron_will", "item_gloves", "item_blades_of_attack", "item_recipe_armlet"}},
	item_assault = {c = 5125, s = {armor = 10, attack_speed = 30}, e = "a", parts = {"item_buckler", "item_hyperstone", "item_platemail", "item_recipe_assault"}},
	item_basher = {c = 2875, s = {damage = 30, str = 10}, e = "a", parts = {"item_mithril_hammer", "item_belt_of_strength", "item_recipe_basher"}},
	item_bear_cloak = {c = 750, s = {magic_res = 15}},
	item_belt_of_strength = {c = 450, s = {str = 6}},
	item_berserkers_sabatons = {c = 5950, s = {armor = 10, attack_speed = 30, damage = 40, hp_regen = 5}, act = true, boots = true, parts = {"item_phase_boots", "item_armlet", "item_recipe_berserkers_sabatons"}},
	item_bfury = {c = 3900, s = {damage = 50, hp_regen = 7.5, mana_regen = 2.75}, e = "a", act = true, parts = {"item_pers", "item_broadsword", "item_broadsword", "item_quelling_blade", "item_recipe_bfury"}},
	item_black_king_bar = {c = 4050, s = {damage = 24, str = 10}, act = true, parts = {"item_mithril_hammer", "item_ogre_axe", "item_recipe_black_king_bar"}},
	item_blade_mail = {c = 2350, s = {armor = 7, damage = 15, int = 0}, act = true, parts = {"item_broadsword", "item_splintmail", "item_recipe_blade_mail"}},
	item_blade_of_alacrity = {c = 1000, s = {agi = 10}},
	item_blades_of_attack = {c = 450, s = {damage = 9}},
	item_blight_stone = {c = 300, e = "a"},
	item_blink = {c = 2250, act = true, mob = true},
	item_blitz_knuckles = {c = 1000, s = {attack_speed = 35}},
	item_blood_grenade = {c = 50, s = {hp = 50}, act = true},
	item_bloodslinger = {c = 925, s = {hp = 100, int = 8, mana_regen = 1.25}, act = true, parts = {"item_sobi_mask", "item_mantle", "item_mantle", "item_blood_grenade", "item_recipe_bloodslinger"}},
	item_bloodstone = {c = 4700, s = {hp = 625, hp_regen = 0, int = 15, mana = 450, spell_lifesteal = 20}, e = "s", act = true, parts = {"item_veil_of_discord", "item_soul_booster"}},
	item_bloodthorn = {c = 6250, s = {attack_speed = 70, damage = 20, int = 25, mana_regen = 4}, e = "a", act = true, parts = {"item_orchid", "item_oblivion_staff", "item_recipe_bloodthorn"}},
	item_bogduggs_baldric = {c = 1250, s = {armor = 10}},
	item_bogduggs_cudgel = {c = 3000, s = {damage = 20, str = 20}, e = "a"},
	item_bogduggs_lucky_femur = {c = 3250},
	item_boots = {c = 500, s = {ms = 45}, boots = true},
	item_boots_of_bearing = {c = 4225, s = {hp_regen = 18, int = 0, ms = 65, str = 8}, e = "a", act = true, boots = true, parts = {"item_tranquil_boots", "item_ancient_janggo", "item_ring_of_tarrasque"}},
	item_boots_of_elves = {c = 450, s = {agi = 6}},
	item_bottle = {c = 675, act = true},
	item_bracer = {c = 505, s = {agi = 2, damage = 0, hp = 50, hp_regen = 0.75, int = 2, str = 5}, parts = {"item_circlet", "item_gauntlets", "item_recipe_bracer"}},
	item_branches = {c = 55, s = {all = 1}, act = true},
	item_broadsword = {c = 1000, s = {damage = 15}},
	item_broom_handle = {c = 600, s = {armor = 4, damage = 10}, e = "a", parts = {"item_ring_of_protection", "item_quelling_blade", "item_recipe_broom_handle"}},
	item_buckler = {c = 425},
	item_butterfly = {c = 5000, s = {agi = 30, attack_speed = 30, damage = 30, evasion = 30}, parts = {"item_eagle", "item_talisman_of_evasion", "item_quarterstaff"}},
	item_caduceus = {c = 5400, s = {agi = 8, hp = 175, hp_regen = 6, int = 20, mana_regen = 3, str = 8}, e = "a", act = true, mob = true, parts = {"item_force_staff", "item_phylactery", "item_recipe_caduceus"}},
	item_carapace_of_qaldin = {c = 6000, s = {mana = 500}},
	item_caster_rapier = {c = 5600, s = {spell_amp = 50}, e = "s"},
	item_chainmail = {c = 500, s = {armor = 4}},
	item_chasm_stone = {c = 900, s = {hp = 0}},
	item_cheese = {c = 1000, act = true},
	item_circlet = {c = 155, s = {all = 2}},
	item_clarity = {c = 60, s = {mana_regen = 6}, act = true},
	item_claymore = {c = 1350, s = {damage = 20}},
	item_cloak = {c = 900, s = {magic_res = 18}},
	item_consecrated_wraps = {c = 2600, s = {all = 5, hp = 250, magic_res = 12}, parts = {"item_vitality_booster", "item_shawl", "item_crown", "item_recipe_consecrated_wraps"}},
	item_cornucopia = {c = 1200, s = {damage = 7, hp_regen = 5, mana_regen = 2}},
	item_courier = {c = 50, act = true},
	item_creed_of_omniscience = {c = 750},
	item_crellas_crozier = {c = 4800, s = {all = 6, hp = 450, mana = 450}, act = true, parts = {"item_ghost", "item_soul_booster", "item_recipe_crellas_crozier"}},
	item_crimson_guard = {c = 3725, s = {armor = 5, hp = 250, hp_regen = 9}, act = true, parts = {"item_vanguard", "item_buckler", "item_helm_of_iron_will", "item_recipe_crimson_guard"}},
	item_crown = {c = 450, s = {all = 4}},
	item_cyclone = {c = 2600, s = {int = 10, mana_regen = 2.5, ms = 20}, act = true, parts = {"item_staff_of_wizardry", "item_void_stone", "item_wind_lace", "item_recipe_cyclone"}},
	item_dagon = {c = 3000, s = {all = 6, cast_range = 60, hp = 200, mana = 350}, e = "s", act = true, parts = {"item_point_booster", "item_crown", "item_wizard_hat", "item_recipe_dagon"}},
	item_dagon_2 = {c = 4100, s = {all = 6, cast_range = 60, hp = 200, mana = 350}, e = "s", act = true},
	item_dagon_3 = {c = 5200, s = {all = 6, cast_range = 60, hp = 200, mana = 350}, e = "s", act = true},
	item_dagon_4 = {c = 6300, s = {all = 6, cast_range = 60, hp = 200, mana = 350}, e = "s", act = true},
	item_dagon_5 = {c = 7400, s = {all = 6, cast_range = 60, hp = 200, mana = 350}, e = "s", act = true},
	item_dark_carnival_fragile_egg = {c = 0},
	item_dark_carnival_goblins_greed_bag_of_gold = {c = 99999, act = true},
	item_dark_carnival_health_potion = {c = 0, act = true, tex = "dark_carnival_game_mode/dark_carnival_health_potion"},
	item_dark_carnival_huge_stuffed_animal = {c = 500, s = {ms = -20}, tex = "dark_carnival_game_mode/dark_carnival_huge_stuffed_animal"},
	item_dark_carnival_mana_potion = {c = 0, act = true, tex = "dark_carnival_game_mode/dark_carnival_mana_potion"},
	item_dark_carnival_socket_tool_duplicate = {c = 3125, tex = "dark_carnival_game_mode/dark_carnival_socket_tool_duplicate"},
	item_dark_carnival_socket_tool_extract = {c = 500, tex = "dark_carnival_game_mode/dark_carnival_socket_tool_extract"},
	item_dark_carnival_socket_tool_upgrade = {c = 1500, tex = "dark_carnival_game_mode/dark_carnival_socket_tool_upgrade"},
	item_dc_acorn_shot_tome = {c = 1000},
	item_dc_ballista = {c = 6500, s = {agi = 15, damage = 80, int = 10, str = 10}, e = "a", parts = {"item_dc_enchanted_quiver", "item_dragon_lance", "item_recipe_dc_ballista"}},
	item_dc_boots_of_bearing = {c = 4225, s = {hp_regen = 18, int = 0, ms = 65, str = 8}, e = "a", act = true, tex = "boots_of_bearing", boots = true, parts = {"item_dc_tranquil_boots", "item_ancient_janggo", "item_ring_of_tarrasque"}},
	item_dc_bushwhack_tome = {c = 800, act = true},
	item_dc_conjurers_catalyst = {c = 3100, s = {int = 16, spell_amp = 10}, tex = "dark_carnival_game_mode/dc_conjurers_catalyst", parts = {"item_kaya", "item_chasm_stone", "item_recipe_dc_conjurers_catalyst"}},
	item_dc_devils_will = {c = 8500, s = {all = 11, cast_range = 210, hp = 250, mana = 475}, e = "s", act = true, tex = "dark_carnival_game_mode/devils_will", parts = {"item_dagon_5", "item_recipe_dc_devils_will"}},
	item_dc_divine_regalia = {c = 5000, s = {all = 10, damage = 60}, tex = "dark_carnival_game_mode/dc_divine_regalia", parts = {"item_relic", "item_diadem", "item_recipe_dc_divine_regalia"}},
	item_dc_elven_tunic = {c = 5500, s = {armor = 6, attack_speed = 60, evasion = 30}, tex = "dark_carnival_game_mode/dc_elven_tunic", parts = {"item_pelt_of_the_old_wolf", "item_hyperstone", "item_talisman_of_evasion", "item_recipe_dc_elven_tunic"}},
	item_dc_enchanted_quiver = {c = 2700, s = {attack_range = 85, damage = 291, int = 12}, e = "a", tex = "dark_carnival_game_mode/dc_enchanted_quiver", parts = {"item_broadsword", "item_staff_of_wizardry", "item_recipe_dc_enchanted_quiver"}},
	item_dc_fairy_trinket = {c = 850, s = {hp = 175, int = 5, spell_amp = 5}, e = "s", tex = "dark_carnival_game_mode/dc_fairy_trinket", parts = {"item_fluffy_hat", "item_mantle", "item_recipe_dc_fairy_trinket"}},
	item_dc_force_boots = {c = 4800, s = {cast_range = 200, hp = 175, int = 10, mana = 300, mana_regen = 2.5, ms = 115}, act = true, mob = true, boots = true, parts = {"item_boots", "item_force_staff", "item_aether_lens"}},
	item_dc_giants_ring = {c = 5700, s = {hp_regen = 5, str = 40}, tex = "dark_carnival_game_mode/dc_giants_ring", parts = {"item_ring_of_health", "item_reaver", "item_ogre_axe", "item_recipe_dc_giants_ring"}},
	item_dc_grove_bow = {c = 2000, s = {agi = 6, mana_regen = 0.7}, e = "a", parts = {"item_blitz_knuckles", "item_boots_of_elves", "item_sobi_mask", "item_recipe_dc_grove_bow"}},
	item_dc_havoc_hammer = {c = 5300, s = {damage = 35, str = 35}, e = "a", act = true, parts = {"item_reaver", "item_chasm_stone", "item_mithril_hammer"}},
	item_dc_imp_claw = {c = 2300, s = {damage = 45}, e = "a", parts = {"item_claymore", "item_blades_of_attack", "item_recipe_dc_imp_claw"}},
	item_dc_keen_optic = {c = 600, s = {cast_range = 85, int = 5, mana_regen = 1.4}, parts = {"item_sobi_mask", "item_mantle", "item_recipe_dc_keen_optic"}},
	item_dc_khanda = {c = 4600, s = {all = 6, damage = 32, hp_regen = 5.5, mana_regen = 2.25}, e = "a", parts = {"item_phylactery", "item_lesser_crit"}},
	item_dc_minotaur_horn = {c = 3925, s = {hp = 350, hp_regen = 6, ms = 925, str = 20}, e = "a", act = true, parts = {"item_sange", "item_vanguard", "item_wind_lace"}},
	item_dc_moment_of_courage_tome = {c = 800},
	item_dc_ofrenda = {c = 6800, s = {hp = 625, hp_regen = 0, int = 15, mana = 450, spell_lifesteal = 20}, e = "s", act = true, tex = "dark_carnival_game_mode/dc_ofrenda", parts = {"item_bloodstone", "item_chasm_stone", "item_dc_revenants_tome", "item_recipe_dc_ofrenda"}},
	item_dc_ogre_seal_totem = {c = 1250, s = {str = 8}, act = true},
	item_dc_overwhelming_odds_tome = {c = 800},
	item_dc_paladin_sword = {c = 4950, s = {damage = 45, spell_lifesteal = 10, str = 20}, e = "a", tex = "dark_carnival_game_mode/dc_paladin_sword", parts = {"item_sange", "item_vampire_fangs", "item_recipe_dc_paladin_sword"}},
	item_dc_penta_edged_sword = {c = 6500, s = {armor = 7}, e = "a", parts = {"item_broom_handle", "item_broadsword", "item_relic", "item_recipe_dc_penta_edged_sword"}},
	item_dc_press_the_attack_tome = {c = 1000},
	item_dc_princes_knife = {c = 4700, s = {damage = 26, hp = 200, hp_regen = 5.5, magic_res = 18, mana_regen = 4.3}, parts = {"item_falcon_blade", "item_mage_slayer", "item_recipe_dc_princes_knife"}},
	item_dc_proximity_mine_tome = {c = 850},
	item_dc_quickening_charm = {c = 2000, s = {cdr = 12, hp_regen = 7.5, mana_regen = 2.75}, tex = "dark_carnival_game_mode/dc_quickening_charm", parts = {"item_pers", "item_recipe_dc_quickening_charm"}},
	item_dc_reactive_tazer_tome = {c = 700, e = "a", act = true},
	item_dc_revenants_tome = {c = 1000},
	item_dc_scurry_tome = {c = 400},
	item_dc_sharpshooter_tome = {c = 400},
	item_dc_spell_prism = {c = 5400, s = {all = 15, cdr = 20, hp_regen = 8, mana_regen = 4}, tex = "dark_carnival_game_mode/dc_spell_prism", parts = {"item_dc_quickening_charm", "item_ultimate_orb", "item_recipe_dc_spell_prism"}},
	item_dc_sticky_bomb_tome = {c = 750},
	item_dc_stygian_desolator = {c = 5700, s = {damage = 100}, e = "a", tex = "dark_carnival_game_mode/dc_stygian_desolator", parts = {"item_desolator", "item_demon_edge"}},
	item_dc_telescope = {c = 5675, s = {agi = 15, int = 20, mana = 325, mana_regen = 4, str = 15}, e = "s", parts = {"item_dc_keen_optic", "item_aether_lens", "item_ultimate_orb"}},
	item_dc_timeless_relic = {c = 4650, s = {hp = 225, int = 35, spell_amp = 15}, e = "s", tex = "dark_carnival_game_mode/dc_timeless_relic", parts = {"item_dc_fairy_trinket", "item_mystic_staff", "item_recipe_dc_timeless_relic"}},
	item_dc_tranquil_boots = {c = 900, s = {hp_regen = 6, ms = 65}, act = true, tex = "tranquil_boots", boots = true, parts = {"item_boots", "item_wind_lace", "item_ring_of_regen"}},
	item_dc_trickster_cloak = {c = 5925, s = {armor = 10, hp = 225, magic_res = 25, mana = 225}, e = "a", act = true, parts = {"item_solar_crest", "item_glimmer_cape", "item_recipe_dc_trickster_cloak"}},
	item_dc_trident = {c = 7000, s = {agi = 30, attack_speed = 30, damage = 30, int = 30, spell_amp = 15, status_res = 30, str = 30}, e = "s", tex = "dark_carnival_game_mode/dc_trident", parts = {"item_kaya", "item_sange", "item_yasha", "item_recipe_dc_trident"}},
	item_dc_vambrace = {c = 2000, s = {armor = 6, attack_speed = 20, hp = 175, hp_regen = 3, mana_regen = 3}, act = true, parts = {"item_bracer", "item_bracer", "item_recipe_dc_vambrace"}},
	item_demon_edge = {c = 2200, s = {damage = 40}},
	item_desolator = {c = 3500, s = {damage = 55}, e = "a", parts = {"item_mithril_hammer", "item_mithril_hammer", "item_blight_stone"}},
	item_devastator = {c = 5975, s = {armor = 7, attack_speed = 40, int = 40, mana_regen = 1.5}, e = "a", parts = {"item_witch_blade", "item_mystic_staff", "item_recipe_devastator"}},
	item_diadem = {c = 1000, s = {all = 6}},
	item_diffusal_blade = {c = 2500, s = {agi = 15, int = 10}, e = "a", act = true, parts = {"item_blade_of_alacrity", "item_robe", "item_recipe_diffusal_blade"}},
	item_disperser = {c = 6100, s = {agi = 40, int = 10}, act = true, parts = {"item_diffusal_blade", "item_eagle", "item_recipe_disperser"}},
	item_dragon_lance = {c = 2000, s = {agi = 15, attack_range = 130, str = 10}, e = "a", parts = {"item_blade_of_alacrity", "item_belt_of_strength", "item_recipe_dragon_lance"}},
	item_dust = {c = 80, act = true},
	item_eagle = {c = 2800, s = {agi = 25}},
	item_echo_sabre = {c = 2700, s = {damage = 20, mana_regen = 1.75, str = 15}, e = "a", parts = {"item_ogre_axe", "item_broadsword", "item_void_stone"}},
	item_enchanted_mango = {c = 65, act = true},
	item_energy_booster = {c = 800, s = {mana = 250}},
	item_essence_distiller = {c = 1775, s = {all = 3, armor = 6, mana = 150, mana_regen = 1.5}, act = true, parts = {"item_urn_of_shadows", "item_chainmail", "item_wizard_hat", "item_recipe_essence_distiller"}},
	item_eternal_shroud = {c = 3900, s = {hp = 250, magic_res = 20, str = 10}, parts = {"item_cloak", "item_ogre_axe", "item_vitality_booster", "item_recipe_eternal_shroud"}},
	item_ethereal_blade = {c = 5200, s = {agi = 25, int = 25, str = 25}, act = true, parts = {"item_ultimate_orb", "item_ghost", "item_recipe_ethereal_blade"}},
	item_faerie_fire = {c = 65, s = {damage = 2}, act = true},
	item_falcon_blade = {c = 1125, s = {damage = 14, hp = 200, mana_regen = 1.8}, parts = {"item_blades_of_attack", "item_fluffy_hat", "item_sobi_mask", "item_recipe_falcon_blade"}},
	item_flask = {c = 100, s = {hp_regen = 30}, act = true},
	item_fluffy_hat = {c = 250, s = {hp = 125}},
	item_flying_courier = {c = 100, act = true},
	item_force_staff = {c = 2200, s = {hp = 175, int = 10}, e = "s", act = true, mob = true, parts = {"item_staff_of_wizardry", "item_fluffy_hat", "item_recipe_force_staff"}},
	item_gauntlets = {c = 140, s = {str = 3}},
	item_gem = {c = 900, act = true},
	item_ghost = {c = 1500, s = {all = 5}, act = true},
	item_glimmer_cape = {c = 2150, s = {magic_res = 20}, act = true, parts = {"item_shadow_amulet", "item_shawl", "item_recipe_glimmer_cape"}},
	item_glimmerdark_shield = {c = 5500, s = {agi = 15, armor = 20, hp_regen = 40, int = 15, str = 15}, act = true},
	item_gloves = {c = 450, s = {attack_speed = 20}},
	item_gravel_foot = {c = 3000, s = {all = 8, hp_regen = 8, ms = 50}},
	item_greater_crit = {c = 5200, s = {damage = 88}, e = "a", parts = {"item_lesser_crit", "item_demon_edge", "item_recipe_greater_crit"}},
	item_guardian_greaves = {c = 4350, s = {armor = 5, mana = 150, mana_regen = 1, ms = 55}, act = true, boots = true, parts = {"item_arcane_boots", "item_mekansm", "item_recipe_guardian_greaves"}},
	item_guardian_shell = {c = 4250, s = {armor = 10, magic_res = 25}},
	item_gungir = {c = 4650, s = {int = 20, mana = 200}, act = true, parts = {"item_rod_of_atos", "item_point_booster", "item_chasm_stone", "item_recipe_gungir"}},
	item_hand_of_midas = {c = 2200, s = {attack_speed = 40}, act = true, parts = {"item_gloves", "item_recipe_hand_of_midas"}},
	item_harpoon = {c = 4700, s = {agi = 15, damage = 25, mana_regen = 2.5, str = 30}, e = "a", act = true, mob = true, parts = {"item_echo_sabre", "item_dragon_lance"}},
	item_headdress = {c = 425, s = {hp_regen = 0.5}},
	item_heart = {c = 5300, s = {str = 40}, parts = {"item_reaver", "item_ring_of_tarrasque", "item_recipe_heart"}},
	item_heavens_halberd = {c = 2400, s = {armor = 4.5, hp_regen = 4.5, str = 12}, act = true, parts = {"item_ogre_axe", "item_helm_of_iron_will", "item_recipe_heavens_halberd"}},
	item_helm_of_iron_will = {c = 975, s = {armor = 4, hp_regen = 4}},
	item_helm_of_the_dominator = {c = 2550, s = {all = 6, armor = 6, hp_regen = 6}, act = true, parts = {"item_helm_of_iron_will", "item_crown", "item_recipe_helm_of_the_dominator"}},
	item_helm_of_the_overlord = {c = 5650, s = {all = 21, armor = 7, hp_regen = 7}, act = true, parts = {"item_helm_of_the_dominator", "item_ultimate_orb", "item_recipe_helm_of_the_overlord"}},
	item_holy_locket = {c = 2250, s = {all = 7, hp = 0, mana = 0}, act = true, parts = {"item_magic_wand", "item_crown", "item_recipe_holy_locket"}},
	item_hurricane_pike = {c = 4550, s = {agi = 20, attack_range = 130, attack_speed = 100, hp = 200, int = 15, str = 15}, act = true, mob = true, parts = {"item_force_staff", "item_dragon_lance", "item_recipe_hurricane_pike"}},
	item_hydras_breath = {c = 5900, s = {attack_range = 150}, e = "a", parts = {"item_specialists_array", "item_dragon_lance", "item_orb_of_venom", "item_recipe_hydras_breath"}},
	item_hyperstone = {c = 2000, s = {attack_speed = 60}},
	item_ice_dragon_maw = {c = 1500, s = {attack_range = 100, damage = 12}},
	item_infused_raindrop = {c = 225, s = {mana_regen = 0.6}},
	item_invis_sword = {c = 3250, s = {attack_speed = 35, damage = 25}, act = true, parts = {"item_claymore", "item_blitz_knuckles", "item_shadow_amulet"}},
	item_javelin = {c = 900, e = "a"},
	item_kaya = {c = 2000, s = {int = 16, spell_amp = 6}, parts = {"item_staff_of_wizardry", "item_robe", "item_recipe_kaya"}},
	item_kaya_and_sange = {c = 4000, s = {int = 16, spell_amp = 10, str = 16}, e = "s", parts = {"item_kaya", "item_sange"}},
	item_lesser_crit = {c = 2000, s = {damage = 32}, e = "a", parts = {"item_claymore", "item_blades_of_attack", "item_recipe_lesser_crit"}},
	item_lifesteal = {c = 900, s = {lifesteal = 18}},
	item_longclaws_amulet = {c = 750, e = "s"},
	item_lotus_orb = {c = 3850, s = {armor = 10, hp_regen = 6.5, mana = 250, mana_regen = 4}, act = true, parts = {"item_pers", "item_platemail", "item_energy_booster", "item_recipe_lotus_orb"}},
	item_maelstrom = {c = 2950, s = {attack_speed = 25, damage = 25}, e = "a", parts = {"item_mithril_hammer", "item_gloves", "item_recipe_maelstrom"}},
	item_mage_slayer = {c = 3100, s = {damage = 12, hp_regen = 5.5, magic_res = 18, mana_regen = 2.5}, e = "s", parts = {"item_pers", "item_cloak", "item_blades_of_attack", "item_orb_of_venom"}},
	item_magic_stick = {c = 200, act = true},
	item_magic_wand = {c = 460, s = {all = 3}, act = true, parts = {"item_magic_stick", "item_branches", "item_branches", "item_recipe_magic_wand"}},
	item_manta = {c = 4550, s = {agi = 26, attack_speed = 15, int = 10, ms = 6, str = 10}, act = true, parts = {"item_yasha", "item_diadem", "item_recipe_manta"}},
	item_mantle = {c = 140, s = {int = 3}},
	item_mask_of_madness = {c = 1800, s = {attack_speed = 10, damage = 15, lifesteal = 22}, e = "a", act = true, parts = {"item_lifesteal", "item_quarterstaff"}},
	item_mekansm = {c = 1775, s = {armor = 5}, act = true, parts = {"item_headdress", "item_chainmail", "item_recipe_mekansm"}},
	item_meteor_hammer = {c = 2750, s = {agi = 6, int = 22, spell_amp = 6, str = 6}, act = true, parts = {"item_kaya", "item_crown", "item_recipe_meteor_hammer"}},
	item_mithril_hammer = {c = 1600, s = {damage = 24}},
	item_mjollnir = {c = 5500, s = {attack_speed = 90, damage = 25}, e = "a", act = true, parts = {"item_maelstrom", "item_hyperstone", "item_recipe_mjollnir"}},
	item_monkey_king_bar = {c = 5000, s = {attack_speed = 50, damage = 55}, e = "a", parts = {"item_demon_edge", "item_blitz_knuckles", "item_quarterstaff", "item_recipe_monkey_king_bar"}},
	item_moon_shard = {c = 4000, s = {attack_speed = 140}, act = true, parts = {"item_hyperstone", "item_hyperstone"}},
	item_mystic_staff = {c = 2800, s = {int = 25}},
	item_necronomicon = {c = 2700, s = {int = 15, str = 6}, act = true, parts = {"item_staff_of_wizardry", "item_belt_of_strength", "item_recipe_necronomicon"}},
	item_necronomicon_2 = {c = 3950, s = {int = 15, str = 6}, act = true, parts = {"item_necronomicon", "item_recipe_necronomicon"}},
	item_necronomicon_3 = {c = 5200, s = {int = 15, str = 6}, act = true, parts = {"item_necronomicon_2", "item_recipe_necronomicon"}},
	item_necronomicon_4 = {c = 6450, s = {int = 45, str = 35}, act = true, parts = {"item_necronomicon_3", "item_recipe_necronomicon_4"}},
	item_null_talisman = {c = 505, s = {agi = 2, int = 5, mana = 60, mana_regen = 1, str = 2}, parts = {"item_circlet", "item_mantle", "item_recipe_null_talisman"}},
	item_nullifier = {c = 4350, s = {armor = 10, damage = 75, hp_regen = 0}, act = true, parts = {"item_relic", "item_splintmail"}},
	item_oblivion_staff = {c = 1625, s = {attack_speed = 35, int = 10, mana_regen = 1.25}, parts = {"item_blitz_knuckles", "item_robe", "item_sobi_mask"}},
	item_oblivions_locket = {c = 600, s = {all = 5}, act = true},
	item_octarine_core = {c = 5100, s = {cdr = 20, hp = 450, mana = 450, mana_regen = 6}, parts = {"item_soul_booster", "item_tiara_of_selemene", "item_recipe_octarine_core"}},
	item_ogre_axe = {c = 1000, s = {str = 10}},
	item_orb_of_corrosion = {c = 880, s = {agi = 7}, e = "a", parts = {"item_orb_of_frost", "item_blight_stone", "item_slippers", "item_slippers"}},
	item_orb_of_frost = {c = 300},
	item_orb_of_venom = {c = 350},
	item_orchid = {c = 3275, s = {attack_speed = 35, damage = 20, int = 12, mana_regen = 2.5}, act = true, parts = {"item_oblivion_staff", "item_claymore", "item_recipe_orchid"}},
	item_overwhelming_blink = {c = 6800, s = {str = 25}, e = "a", act = true, mob = true, parts = {"item_blink", "item_reaver", "item_recipe_overwhelming_blink"}},
	item_pavise = {c = 1250, s = {armor = 3, hp = 175, mana = 175}, act = true, parts = {"item_wizard_hat", "item_fluffy_hat", "item_ring_of_protection", "item_recipe_pavise"}},
	item_paw_of_lucius = {c = 1250, s = {attack_speed = 15, str = 8}},
	item_pelt_of_the_old_wolf = {c = 1700, s = {armor = 4, evasion = 16}, parts = {"item_wind_lace", "item_ring_of_protection", "item_talisman_of_evasion"}},
	item_pers = {c = 1400, s = {hp_regen = 5.5, mana_regen = 2.25}, parts = {"item_ring_of_health", "item_void_stone"}},
	item_phase_boots = {c = 1450, s = {armor = 4, attack_speed = 0, damage = 15}, act = true, boots = true, parts = {"item_boots", "item_chainmail", "item_blades_of_attack"}},
	item_phylactery = {c = 2600, s = {all = 6, hp_regen = 5.5, mana_regen = 2.25}, e = "a", parts = {"item_pers", "item_diadem", "item_recipe_phylactery"}},
	item_pipe = {c = 3725, s = {all = 0, hp_regen = 14, magic_res = 20}, act = true, parts = {"item_ring_of_tarrasque", "item_cloak", "item_shawl", "item_recipe_pipe"}},
	item_platemail = {c = 1400, s = {armor = 10}},
	item_pocket_roshan = {c = 1000, act = true},
	item_point_booster = {c = 1200, s = {hp = 175, mana = 175}},
	item_power_treads = {c = 1400, s = {attack_speed = 25, damage = 0}, act = true, boots = true, parts = {"item_boots", "item_gloves", "item_belt_of_strength"}},
	item_precious_egg = {c = 600, s = {all = 6}},
	item_preserved_skull = {c = 3000, s = {int = 15}, e = "s"},
	item_quarterstaff = {c = 900, s = {damage = 10}},
	item_quelling_blade = {c = 100, act = true},
	item_radiance = {c = 4700, s = {damage = 55}, act = true, parts = {"item_relic", "item_talisman_of_evasion"}},
	item_rapier = {c = 5600, s = {damage = 250, spell_amp = 25}, act = true, parts = {"item_relic", "item_demon_edge"}},
	item_reaver = {c = 2800, s = {str = 25}},
	item_recipe_abyssal_blade = {c = 1275},
	item_recipe_aeon_disk = {c = 1200},
	item_recipe_aether_lens = {c = 600},
	item_recipe_ancient_janggo = {c = 525},
	item_recipe_arcane_blink = {c = 1750},
	item_recipe_arcane_boots = {c = 325},
	item_recipe_armlet = {c = 625},
	item_recipe_assault = {c = 1300},
	item_recipe_basher = {c = 825},
	item_recipe_berserkers_sabatons = {c = 2000},
	item_recipe_bfury = {c = 400},
	item_recipe_black_king_bar = {c = 1450},
	item_recipe_blade_mail = {c = 400},
	item_recipe_bloodslinger = {c = 420},
	item_recipe_bloodthorn = {c = 1350},
	item_recipe_bracer = {c = 210},
	item_recipe_broom_handle = {c = 325},
	item_recipe_caduceus = {c = 600},
	item_recipe_consecrated_wraps = {c = 700},
	item_recipe_crellas_crozier = {c = 300},
	item_recipe_crimson_guard = {c = 625},
	item_recipe_cyclone = {c = 675},
	item_recipe_dagon = {c = 1100},
	item_recipe_dc_ballista = {c = 1800},
	item_recipe_dc_conjurers_catalyst = {c = 200},
	item_recipe_dc_devils_will = {c = 1100},
	item_recipe_dc_divine_regalia = {c = 600},
	item_recipe_dc_elven_tunic = {c = 500},
	item_recipe_dc_enchanted_quiver = {c = 700},
	item_recipe_dc_fairy_trinket = {c = 460},
	item_recipe_dc_giants_ring = {c = 1200},
	item_recipe_dc_grove_bow = {c = 375},
	item_recipe_dc_imp_claw = {c = 500},
	item_recipe_dc_keen_optic = {c = 200},
	item_recipe_dc_ofrenda = {c = 200},
	item_recipe_dc_paladin_sword = {c = 1000},
	item_recipe_dc_penta_edged_sword = {c = 1500},
	item_recipe_dc_princes_knife = {c = 750},
	item_recipe_dc_quickening_charm = {c = 600},
	item_recipe_dc_spell_prism = {c = 600},
	item_recipe_dc_timeless_relic = {c = 1000},
	item_recipe_dc_trickster_cloak = {c = 1200},
	item_recipe_dc_trident = {c = 1000},
	item_recipe_dc_vambrace = {c = 990},
	item_recipe_devastator = {c = 400},
	item_recipe_diffusal_blade = {c = 1050},
	item_recipe_disperser = {c = 800},
	item_recipe_dragon_lance = {c = 550},
	item_recipe_essence_distiller = {c = 150},
	item_recipe_eternal_shroud = {c = 900},
	item_recipe_ethereal_blade = {c = 900},
	item_recipe_falcon_blade = {c = 250},
	item_recipe_force_staff = {c = 950},
	item_recipe_glimmer_cape = {c = 800},
	item_recipe_greater_crit = {c = 1000},
	item_recipe_guardian_greaves = {c = 1075},
	item_recipe_gungir = {c = 300},
	item_recipe_hand_of_midas = {c = 1750},
	item_recipe_heart = {c = 800},
	item_recipe_heavens_halberd = {c = 425},
	item_recipe_helm_of_the_dominator = {c = 1125},
	item_recipe_helm_of_the_overlord = {c = 300},
	item_recipe_holy_locket = {c = 1340},
	item_recipe_hurricane_pike = {c = 350},
	item_recipe_hydras_breath = {c = 1000},
	item_recipe_kaya = {c = 550},
	item_recipe_lesser_crit = {c = 200},
	item_recipe_lotus_orb = {c = 250},
	item_recipe_maelstrom = {c = 900},
	item_recipe_magic_wand = {c = 150},
	item_recipe_manta = {c = 1550},
	item_recipe_mekansm = {c = 850},
	item_recipe_meteor_hammer = {c = 300},
	item_recipe_mjollnir = {c = 550},
	item_recipe_monkey_king_bar = {c = 900},
	item_recipe_necronomicon = {c = 1250},
	item_recipe_necronomicon_4 = {c = 1250},
	item_recipe_null_talisman = {c = 210},
	item_recipe_octarine_core = {c = 400},
	item_recipe_orchid = {c = 300},
	item_recipe_overwhelming_blink = {c = 1750},
	item_recipe_pavise = {c = 575},
	item_recipe_phylactery = {c = 200},
	item_recipe_pipe = {c = 675},
	item_recipe_refresher = {c = 1600},
	item_recipe_rod_of_atos = {c = 250},
	item_recipe_sange = {c = 550},
	item_recipe_sheepstick = {c = 700},
	item_recipe_shivas_guard = {c = 1250},
	item_recipe_silver_edge = {c = 250},
	item_recipe_skypiercer = {c = 300},
	item_recipe_slippers_of_the_abyss = {c = 1150},
	item_recipe_solar_crest = {c = 600},
	item_recipe_soul_ring = {c = 350},
	item_recipe_specialists_array = {c = 550},
	item_recipe_sphere = {c = 600},
	item_recipe_spirit_vessel = {c = 850},
	item_recipe_starforge = {c = 450},
	item_recipe_swift_blink = {c = 1750},
	item_recipe_travel_boots = {c = 2000},
	item_recipe_treads_of_ermacor = {c = 2000},
	item_recipe_trident = {c = 1},
	item_recipe_ultimate_scepter_2 = {c = 1600},
	item_recipe_urn_of_shadows = {c = 370},
	item_recipe_vampire_fangs = {c = 300},
	item_recipe_veil_of_discord = {c = 350},
	item_recipe_wand_of_the_brine = {c = 600},
	item_recipe_watchers_gaze = {c = 1500},
	item_recipe_wind_waker = {c = 1400},
	item_recipe_witch_blade = {c = 650},
	item_recipe_wraith_band = {c = 210},
	item_recipe_wraith_pact = {c = 400},
	item_recipe_yasha = {c = 550},
	item_refresher = {c = 5000, s = {damage = 0, hp_regen = 14, mana_regen = 7}, act = true, parts = {"item_ring_of_tarrasque", "item_tiara_of_selemene", "item_recipe_refresher"}},
	item_refresher_shard = {c = 1000, s = {damage = 0, hp_regen = 0, mana_regen = 0}, act = true},
	item_relic = {c = 3400, s = {damage = 55}},
	item_ring_of_basilius = {c = 425, s = {mana_regen = 0.25}},
	item_ring_of_health = {c = 700, s = {hp_regen = 4.5}},
	item_ring_of_protection = {c = 175, s = {armor = 2}},
	item_ring_of_regen = {c = 175, s = {hp_regen = 1.25}},
	item_ring_of_tarrasque = {c = 1700, s = {hp_regen = 12}},
	item_ristuls_devotion = {c = 3800, s = {mana_regen = 1}, e = "s", parts = {"item_vladmir", "item_splintmail", "item_voodoo_mask"}},
	item_robe = {c = 450, s = {int = 6}},
	item_rod_of_atos = {c = 2250, s = {int = 15}, act = true, parts = {"item_staff_of_wizardry", "item_vitality_booster", "item_recipe_rod_of_atos"}},
	item_royale_with_cheese = {c = 2, act = true},
	item_sange = {c = 2000, s = {str = 16}, parts = {"item_ogre_axe", "item_belt_of_strength", "item_recipe_sange"}},
	item_sange_and_yasha = {c = 4000, s = {agi = 16, attack_speed = 20, status_res = 16, str = 16}, parts = {"item_sange", "item_yasha"}},
	item_satanic = {c = 5050, s = {damage = 25, lifesteal = 25, str = 25}, act = true, parts = {"item_reaver", "item_claymore", "item_lifesteal"}},
	item_shadow_amulet = {c = 900, act = true},
	item_shawl = {c = 450, s = {magic_res = 10}},
	item_sheepstick = {c = 5200, s = {int = 30, mana_regen = 8.5}, act = true, parts = {"item_mystic_staff", "item_tiara_of_selemene", "item_recipe_sheepstick"}},
	item_shivas_guard = {c = 4500, s = {armor = 17, hp_regen = 0}, e = "a", act = true, parts = {"item_platemail", "item_splintmail", "item_chasm_stone", "item_recipe_shivas_guard"}},
	item_sign_of_the_arachnid = {c = 2500, s = {agi = 15, attack_speed = 20}},
	item_silver_edge = {c = 5700, s = {attack_speed = 35, damage = 70, int = 0, mana_regen = 0, str = 0}, act = true, parts = {"item_invis_sword", "item_demon_edge", "item_recipe_silver_edge"}},
	item_skadi = {c = 5900, s = {all = 32, hp = 0, mana = 0}, e = "a", parts = {"item_ultimate_orb", "item_ultimate_orb", "item_orb_of_frost"}},
	item_skypiercer = {c = 6000, s = {armor = 5, evasion = 25, hp_regen = 5, str = 35}, act = true, parts = {"item_heavens_halberd", "item_sange", "item_talisman_of_evasion", "item_recipe_skypiercer"}},
	item_slippers = {c = 140, s = {agi = 3}},
	item_slippers_of_the_abyss = {c = 5800, s = {armor = 6, evasion = 20, lifesteal = 25, ms = 65}, e = "a", act = true, boots = true, parts = {"item_phase_boots", "item_mask_of_madness", "item_talisman_of_evasion", "item_recipe_slippers_of_the_abyss"}},
	item_smoke_of_deceit = {c = 50, s = {ms = 25}, act = true},
	item_sobi_mask = {c = 175, s = {mana_regen = 0.7}},
	item_solar_crest = {c = 2575, s = {all = 0, armor = 7, hp = 200, mana = 200}, e = "a", act = true, parts = {"item_pavise", "item_chainmail", "item_wind_lace", "item_recipe_solar_crest"}},
	item_soul_booster = {c = 3000, s = {hp = 425, mana = 425}, parts = {"item_point_booster", "item_vitality_booster", "item_energy_booster"}},
	item_soul_ring = {c = 805, s = {armor = 2, str = 6}, act = true, parts = {"item_ring_of_protection", "item_gauntlets", "item_gauntlets", "item_recipe_soul_ring"}},
	item_specialists_array = {c = 2550, e = "a", parts = {"item_blade_of_alacrity", "item_broadsword", "item_recipe_specialists_array"}},
	item_sphere = {c = 4800, s = {all = 17, hp_regen = 6.5, mana_regen = 4.25}, act = true, parts = {"item_pers", "item_ultimate_orb", "item_recipe_sphere"}},
	item_spirit_vessel = {c = 2725, s = {all = 10, armor = 2, hp = 0, mana_regen = 1.75}, act = true, parts = {"item_urn_of_shadows", "item_diadem", "item_recipe_spirit_vessel"}},
	item_splintmail = {c = 950, s = {armor = 7}},
	item_staff_of_wizardry = {c = 1000, s = {int = 10}},
	item_starforge = {c = 6000, s = {agi = 24, int = 40, spell_amp = 6, str = 24}, act = true, parts = {"item_meteor_hammer", "item_ultimate_orb", "item_recipe_starforge"}},
	item_stonework_pendant = {c = 3750, s = {spell_lifesteal = 10}},
	item_stony_coat = {c = 3250, s = {armor = 8, str = 16}},
	item_stout_shield = {c = 100},
	item_swift_blink = {c = 6800, s = {agi = 25, ms = 40}, act = true, mob = true, parts = {"item_blink", "item_eagle", "item_recipe_swift_blink"}},
	item_talisman_of_evasion = {c = 1300, s = {evasion = 15}},
	item_tango = {c = 90, s = {hp_regen = 7}, act = true},
	item_tango_single = {c = 30, s = {hp_regen = 3.5}, act = true},
	item_tiara_of_selemene = {c = 1700, s = {mana_regen = 5}},
	item_tome_of_knowledge = {c = 75, act = true},
	item_tpscroll = {c = 100, act = true},
	item_tranquil_boots = {c = 900, s = {armor = 0, hp_regen = 14, ms = 65}, boots = true, parts = {"item_boots", "item_wind_lace", "item_ring_of_regen"}},
	item_travel_boots = {c = 2500, s = {ms = 90}, boots = true, parts = {"item_boots", "item_recipe_travel_boots"}},
	item_travel_boots_2 = {c = 4500, s = {ms = 110}, boots = true, parts = {"item_travel_boots", "item_recipe_travel_boots"}},
	item_treads_of_ermacor = {c = 5400, s = {all = 12, attack_speed = 30, ms = 70}, e = "a", act = true, boots = true, parts = {"item_power_treads", "item_dc_vambrace", "item_recipe_treads_of_ermacor"}},
	item_trident = {c = 6001, s = {agi = 30, attack_speed = 30, int = 30, spell_amp = 30, status_res = 30, str = 30}, e = "a", parts = {"item_kaya", "item_sange", "item_yasha", "item_recipe_trident"}},
	item_ultimate_orb = {c = 2800, s = {all = 15}},
	item_ultimate_scepter = {c = 4200, s = {all = 10, hp = 175, mana = 175}, parts = {"item_point_booster", "item_staff_of_wizardry", "item_ogre_axe", "item_blade_of_alacrity"}},
	item_ultimate_scepter_2 = {c = 5800, parts = {"item_ultimate_scepter", "item_recipe_ultimate_scepter_2"}},
	item_ultimate_scepter_roshan = {c = 5800, act = true},
	item_urn_of_shadows = {c = 875, s = {all = 2, armor = 2, mana_regen = 1}, act = true, parts = {"item_sobi_mask", "item_ring_of_protection", "item_circlet", "item_recipe_urn_of_shadows"}},
	item_vampire_fangs = {c = 1850, s = {lifesteal = 16, spell_lifesteal = 12}, e = "a", parts = {"item_lifesteal", "item_voodoo_mask", "item_recipe_vampire_fangs"}},
	item_vanguard = {c = 1700, s = {hp = 250, hp_regen = 4.5}, parts = {"item_vitality_booster", "item_ring_of_health"}},
	item_veil_of_discord = {c = 1700, s = {hp = 175, int = 10, spell_amp = 8, spell_lifesteal = 18}, act = true, parts = {"item_voodoo_mask", "item_robe", "item_fluffy_hat", "item_recipe_veil_of_discord"}},
	item_vitality_booster = {c = 1000, s = {hp = 250}},
	item_vladmir = {c = 2200, s = {mana_regen = 0.75}, parts = {"item_buckler", "item_ring_of_basilius", "item_lifesteal", "item_blades_of_attack"}},
	item_void_stone = {c = 700, s = {mana_regen = 1.75}},
	item_voodoo_mask = {c = 650, s = {spell_lifesteal = 15}},
	item_wand_of_the_brine = {c = 5500, s = {int = 50, spell_amp = 10}, act = true, parts = {"item_mystic_staff", "item_kaya", "item_recipe_wand_of_the_brine"}},
	item_ward_dispenser = {c = 50, s = {hp = 75}, e = "s", act = true, parts = {"item_ward_sentry", "item_ward_observer"}},
	item_ward_observer = {c = 0, act = true},
	item_ward_sentry = {c = 50, act = true},
	item_watchers_gaze = {c = 5975, s = {armor = 8, damage = 80, hp_regen = 8}, e = "a", act = true, parts = {"item_desolator", "item_helm_of_iron_will", "item_recipe_watchers_gaze"}},
	item_wind_lace = {c = 225, s = {ms = 15}},
	item_wind_waker = {c = 6800, s = {int = 35, mana_regen = 3, ms = 25}, act = true, parts = {"item_cyclone", "item_mystic_staff", "item_recipe_wind_waker"}},
	item_winter_embrace = {c = 750, s = {armor = 3, int = 9}, e = "a"},
	item_witch_blade = {c = 2775, s = {armor = 5, attack_speed = 40, int = 12, mana_regen = 1.5}, e = "a", parts = {"item_oblivion_staff", "item_chainmail", "item_recipe_witch_blade"}},
	item_wizard_hat = {c = 250, s = {mana = 125}},
	item_wraith_band = {c = 505, s = {agi = 5, armor = 1.75, attack_speed = 10, int = 2, str = 2}, parts = {"item_circlet", "item_slippers", "item_recipe_wraith_band"}},
	item_wraith_pact = {c = 3800, s = {hp = 250, mana = 250}, act = true, parts = {"item_vladmir", "item_point_booster", "item_recipe_wraith_pact"}},
	item_yasha = {c = 2000, s = {agi = 16, attack_speed = 15}, parts = {"item_blade_of_alacrity", "item_boots_of_elves", "item_recipe_yasha"}},
	item_yasha_and_kaya = {c = 4000, s = {agi = 16, attack_speed = 20, int = 16, spell_amp = 10}, parts = {"item_yasha", "item_kaya"}},
}
local SHARD_OF = {
	arc_warden = {"tempest_double"},
	axe = {"culling_blade"},
	dark_seer = {"surge"},
	dazzle = {"nothl_projection"},
	gyrocopter = {"homing_missile"},
	invoker = {"emp", "sun_strike"},
	keeper_of_the_light = {"radiant_bind"},
	legion_commander = {"overwhelming_odds"},
	mars = {"spear"},
	void_spirit = {"aether_remnant"},
}

local RARITY = {
	COMMON = 1, UNCOMMON = 2, RARE = 3, EPIC = 4, MYTHICAL = 4, LEGENDARY = 5, ANCIENT = 6, DIVINE = 7, IMMORTAL = 8,
	ELDRITCH = -3, CURSED = -3, CURSE = -3,
	["ОБЫЧНАЯ"] = 1, ["ОБЫЧНЫЙ"] = 1, ["ОБЫЧНОЕ"] = 1,
	["НЕОБЫЧНАЯ"] = 2, ["НЕОБЫЧНЫЙ"] = 2, ["НЕОБЫЧНОЕ"] = 2,
	["РЕДКАЯ"] = 3, ["РЕДКИЙ"] = 3, ["РЕДКОЕ"] = 3,
	["ЭПИЧЕСКАЯ"] = 4, ["ЭПИЧЕСКИЙ"] = 4, ["ЭПИЧЕСКОЕ"] = 4,
	["МИФИЧЕСКАЯ"] = 4, ["МИФИЧЕСКИЙ"] = 4, ["МИФИЧЕСКОЕ"] = 4,
	["ЛЕГЕНДАРНАЯ"] = 5, ["ЛЕГЕНДАРНЫЙ"] = 5, ["ЛЕГЕНДАРНОЕ"] = 5,
	["ДРЕВНЯЯ"] = 6, ["ДРЕВНИЙ"] = 6, ["ДРЕВНЕЕ"] = 6,
	["БОЖЕСТВЕННАЯ"] = 7, ["БОЖЕСТВЕННЫЙ"] = 7, ["БОЖЕСТВЕННОЕ"] = 7,
	["БЕССМЕРТНАЯ"] = 8, ["БЕССМЕРТНЫЙ"] = 8, ["БЕССМЕРТНОЕ"] = 8,
	["ЖУТКАЯ"] = -3, ["ЖУТКИЙ"] = -3, ["ЖУТКОЕ"] = -3,
	["ПОТУСТОРОННЯЯ"] = -3, ["ПОТУСТОРОННИЙ"] = -3, ["ПОТУСТОРОННЕЕ"] = -3,
	["ПРОКЛЯТАЯ"] = -3, ["ПРОКЛЯТЫЙ"] = -3, ["ПРОКЛЯТОЕ"] = -3,
	["НЕВЕДОМАЯ"] = -3, ["НЕВЕДОМЫЙ"] = -3, ["НЕВЕДОМОЕ"] = -3,
	["КОШМАРНАЯ"] = -3, ["КОШМАРНЫЙ"] = -3, ["КОШМАРНОЕ"] = -3,
	["Обычная"] = 1, ["Обычный"] = 1, ["Обычное"] = 1,
	["Необычная"] = 2, ["Необычный"] = 2, ["Необычное"] = 2,
	["Редкая"] = 3, ["Редкий"] = 3, ["Редкое"] = 3,
	["Эпическая"] = 4, ["Эпический"] = 4, ["Эпическое"] = 4,
	["Мифическая"] = 4, ["Мифический"] = 4, ["Мифическое"] = 4,
	["Легендарная"] = 5, ["Легендарный"] = 5, ["Легендарное"] = 5,
	["Древняя"] = 6, ["Древний"] = 6, ["Древнее"] = 6,
	["Божественная"] = 7, ["Божественный"] = 7, ["Божественное"] = 7,
	["Бессмертная"] = 8, ["Бессмертный"] = 8, ["Бессмертное"] = 8,
	["Жуткая"] = -3, ["Жуткий"] = -3, ["Жуткое"] = -3,
	["Потусторонняя"] = -3, ["Потусторонний"] = -3, ["Потустороннее"] = -3,
	["Проклятая"] = -3, ["Проклятый"] = -3, ["Проклятое"] = -3,
}
local TIER_POINTS = {S = 5, A = 4, B = 3, C = 2, D = 1}
local SHOPKEEPER = "npc_dota_dark_carnival_funhouse_event_npc_funhouse_shopkeeper"

local B64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"
local b64_index = {}
for i = 1, #B64 do b64_index[B64:sub(i, i)] = i - 1 end

local function from_base64(text)
	local out, bits, count = {}, 0, 0
	for ch in text:gmatch("[%w%+/]") do
		bits = bits * 64 + b64_index[ch]
		count = count + 6
		if count >= 8 then
			count = count - 8
			local byte = math.floor(bits / 2 ^ count) % 256
			out[#out + 1] = string.char(byte)
			bits = bits % 2 ^ count
		end
	end
	return table.concat(out)
end

local function read_kv(blob)
	if blob:sub(1, 4) ~= "VBKV" then return nil end
	local pos = 9
	local function cstring()
		local stop = blob:find("\0", pos, true)
		if not stop then return nil end
		local s = blob:sub(pos, stop - 1)
		pos = stop + 1
		return s
	end
	if blob:byte(pos) ~= 0 then return nil end
	pos = pos + 1
	cstring()
	local out = {}
	while pos <= #blob do
		local kind = blob:byte(pos)
		pos = pos + 1
		if kind == 8 or kind == 11 then break end
		local key = cstring()
		if not key then break end
		if kind == 1 then
			out[key] = cstring()
		elseif kind == 2 or kind == 3 then
			local fmt = kind == 2 and "<i4" or "<f"
			out[key] = string.unpack(fmt, blob, pos)
			pos = pos + 4
		else
			break
		end
	end
	return out
end

local B = {}
local dialog = nil

local function foreign_event(data)
	local hero = Heroes.GetLocal()
	local lp = Players and Players.GetLocal and Players.GetLocal() or nil
	local my_pid = lp and Player and Player.GetPlayerID and Player.GetPlayerID(lp) or nil
	if my_pid ~= nil and data.player_id ~= nil and data.player_id ~= my_pid then return true end
	if hero and data.entindex_hero ~= nil and data.entindex_hero ~= Entity.GetIndex(hero) then return true end
	return false
end

local function on_custom_event(name, data)
	if foreign_event(data) then return end
	local function shop_dialog_live()
		return dialog and dialog.npc == SHOPKEEPER and B and B.shop_panel_visible and B.shop_panel_visible()
	end
	if name == "interact_event_npc" then
		local npc_nm = data.event_npc_name or ""
		if npc_nm == SHOPKEEPER and shop_dialog_live() then return end
		dialog = {npc = npc_nm, entindex = data.entindex_event_npc, opened = os.clock()}
	elseif name == "interact_event_npc_response" then
		local dismissed = (data.dismiss or 0) == 1 or (data.event_npc_response or 0) == 0
		local non_shop_pick = dialog and dialog.npc ~= SHOPKEEPER and (data.event_npc_response or 0) > 0
		if dismissed or non_shop_pick then
			if shop_dialog_live() then return end
			dialog = nil
			Config.WriteString("dc_shared", "npc_pick", "")
		end
	end
end

function build.OnPostReceivedNetMessage(msg)
	if msg.message_id ~= 148 then return end
	local js = protobuf.decodeToJSONfromObject(msg.msg_object)
	local name = js:match('"event_name":%s*"([^"]*)"')
	if name == "on_affix_socket_changed" then
		local data64 = js:match('"data":%s*"([^"]*)"')
		local kv = data64 and read_kv(from_base64(data64))
		if kv and foreign_event(kv) then return end
		if B then
			B.tool_revision = (B.tool_revision or 0) + 1
			B.sockets_full_sig = nil
		end
		return
	end
	if name ~= "interact_event_npc" and name ~= "interact_event_npc_response" then return end
	local data64 = js:match('"data":%s*"([^"]*)"')
	local kv = data64 and read_kv(from_base64(data64)) or {}
	on_custom_event(name, kv)
end

local function title_case(text)
	return (text:lower():gsub("(%a)([%w']*)", function(a, b) return a:upper() .. b end))
end

local function hero_key()
	local hero = Heroes.GetLocal()
	return hero and NPC.GetUnitName(hero):gsub("^npc_dota_hero_", "") or ""
end

local function plan()
	return B.bp_plan() or HERO_PLAN[hero_key()] or {items = {}, abilities = {}}
end

local function is_caster()
	return not plan().attacker
end

local ATTRIBUTE = {[0] = "str", [1] = "agi", [2] = "int"}

local function hero_profile(v)
	local hero = Heroes.GetLocal()
	local is_att = plan().attacker
	if v and v.path then
		local att_c, spl_c = 0, 0
		for name in pairs(v.path) do
			local d = ITEM_DATA[name]
			if d and d.e == "a" then att_c = att_c + 1
			elseif d and d.e == "s" then spl_c = spl_c + 1 end
		end
		if att_c >= 3 and att_c > spl_c then is_att = true
		elseif spl_c >= 3 and spl_c > att_c then is_att = false end
	end
	local attack = is_att and 0.78 or 0.25
	local spell = 1 - attack
	local ranged = hero and NPC.IsRanged(hero)
	local surv = ui.survivability ~= nil and ui.survivability:Get() == true
	local w = {
		damage = 0.35 + 1.15 * attack, attack_speed = 0.35 + 1.15 * attack,
		lifesteal = (surv and 0.45 or 0.30) + attack * 0.95,
		attack_range = ranged and 0.35 + 1.1 * attack or 0,
		spell_amp = 0.35 + 1.18 * spell, cdr = 0.45 + 1.05 * spell, cast_range = 0.28 + 0.78 * spell,
		spell_lifesteal = (surv and 0.45 or 0.30) + spell * 0.95,
		mana = 0.40 + 0.50 * spell, mana_regen = 0.40 + 0.50 * spell,
		hp = surv and 1.08 or 0.80, armor = surv and 0.98 or 0.80, magic_res = surv and 0.98 or 0.78,
		hp_regen = surv and 0.85 or 0.60, evasion = 0.85, status_res = 0.82, ms = 0.65,
		str = surv and 0.88 or 0.72, agi = 0.78, int = 0.76,
	}
	local primary = hero and ATTRIBUTE[Hero.GetPrimaryAttribute(hero)]
	if primary then w[primary] = math.max(w[primary], 1.2) else w.str, w.agi, w.int = 1, 1, 1 end
	w.all = (w.str + w.agi + w.int) / 3
	return {w = w, effect = {a = 0.4 + attack, s = 0.4 + spell, n = 1}, surv = surv, attacker = is_att}
end

local function strip_dc(name)
	return (name:gsub("_dc$", ""))
end

local function ability_factor(ability)
	local hero = Heroes.GetLocal()
	if not hero then return nil end
	local key = hero_key()
	local short = strip_dc(ability)
	if short:sub(1, #key + 1) ~= key .. "_" then return nil end
	for i, stem in ipairs(plan().abilities) do
		if short:find(stem, 1, true) then return i == 1 and 1.6 or 1.2, i == 1 end
	end
	for i = 0, 23 do
		local a = NPC.GetAbilityByIndex(hero, i)
		if a and strip_dc(Ability.GetName(a)) == short then
			if Ability.IsUltimate(a) then return 1.1, false end
			if Ability.IsInnate(a) then return 0.5, false end
			return Ability.GetLevel(a) > 0 and 0.9 or 0.6, false
		end
	end
	return 0.6, false
end

local cached = {}
local function find(id, prefer_custom)
	local panel = cached[id]
	local t_now = os.clock()
	B._find_next = B._find_next or {}
	if panel then
		local ok_v, valid = pcall(B._pvalid, panel)
		if ok_v and valid then
			if not prefer_custom then return panel end
			local ok_vis, vis = pcall(B._pvis, panel)
			if (ok_vis and vis) or t_now < (B._find_next[id] or 0) then return panel end
		else
			cached[id] = nil
			panel = nil
		end
	elseif t_now < (B._find_next[id] or 0) then
		return nil
	end
	B._find_next[id] = t_now + 0.25
	local hud = Panorama.GetPanelByName("DotaHud", false)
	if not hud then return nil end
	local found
	if prefer_custom then
		local ok_cr, croot = pcall(B._pfind, hud, "CustomUIRoot")
		if ok_cr and croot then
			local ok_cf, cf = pcall(B._pfind, croot, id)
			if ok_cf and cf then found = cf end
		end
	end
	if not found then
		local ok_f, hf = pcall(B._pfind, hud, id)
		if ok_f and hf then found = hf end
	end
	cached[id] = found or panel
	return cached[id]
end

local function each_child(panel, fn, depth)
	if not panel then return end
	depth = depth or 0
	if depth > 14 then return end
	local ok_v, valid = pcall(B._pvalid, panel)
	if not (ok_v and valid) then return end
	local ok_n, count = pcall(B._pchild_cnt, panel)
	if not (ok_n and type(count) == "number") then return end
	for i = 0, count - 1 do
		local ok_c, child = pcall(B._pchild_at, panel, i)
		if ok_c and child then
			local ok_cv, cvalid = pcall(B._pvalid, child)
			if ok_cv and cvalid then
				local ok_f, res = pcall(fn, child)
				if ok_f and res ~= false then each_child(child, fn, depth + 1) end
			end
		end
	end
end

local function text_of(panel)
	if not panel then return nil end
	local ok_t, txt = pcall(B._ptext, panel)
	return ok_t and txt or nil
end

local function bounds(panel)
	if not panel then return nil end
	local ok_b, b = pcall(B._pbounds, panel)
	if not (ok_b and b) then return nil end
	return b
end

local function item_from_src(src)
	if not src then return nil end
	local name = src:match("items/dark_carnival_game_mode/([%w_]+)%.png") or src:match("items/([%w_]+)%.png")
	return name and ("item_" .. name) or nil
end

local function image_src(panel)
	if not panel then return nil end
	local ok_t, pt = pcall(panel.GetPanelType, panel)
	if ok_t and pt == "Image" then
		local ok_s, src = pcall(panel.GetImageSrc, panel)
		return ok_s and src or nil
	end
	if ok_t and pt == "DOTAItemImage" then
		local ok_s, src = pcall(panel.GetImageSrc, panel)
		if ok_s and type(src) == "string" and item_from_src(src) then return src end
		local ok_n, nm = pcall(function() return panel:GetAttributeString("itemname", "") end)
		if ok_n and type(nm) == "string" and nm ~= "" then return "items/" .. (nm:gsub("^item_", "")) .. ".png" end
	end
end

local function upper(text)
	text = text:gsub("[a-z]", string.upper)
	text = text:gsub("\xD0([\xB0-\xBF])", function(c) return "\xD0" .. string.char(c:byte() - 0x20) end)
	text = text:gsub("\xD1([\x80-\x8F])", function(c) return "\xD0" .. string.char(c:byte() + 0x20) end)
	return (text:gsub("\xD1\x91", "\xD0\x81"))
end

local ITEM_IDS = __require("assets.dc_item_ids")

local function item_by_title(text)
	if not text or text == "" then return nil end
	return ITEM_BY_TITLE[text] or ITEM_BY_TITLE[upper(text)]
end

local function number_of(text)
	if not text then return nil end
	local digits = text:gsub("[^%d]", "")
	return tonumber(digits)
end

local function is_number(text)
	if not text then return false end
	local clean = text:gsub("\194\160", " "):gsub("\226\128\175", " "):gsub("\226\128[\128-\139]", " ")
	return clean:find("%d") ~= nil and clean:match("^%s*[%d%., ]+%s*$") ~= nil
end

local function gold()
	local gp = B._gold_panel
	if gp then
		local ok_v, valid = pcall(B._pvalid, gp)
		local ok_vis, vis = false, false
		if ok_v and valid then ok_vis, vis = pcall(B._pvis, gp) end
		if ok_vis and vis then
			local gn = number_of(text_of(gp))
			if gn and gn > 0 then
				B.last_gold_src = "cached_gold"
				return gn
			end
		else
			B._gold_panel = nil
		end
	end
	if os.clock() < (B._gold_zero_until or 0) then
		B.last_gold_src = "zero_vis"
		return 0
	end
	local best_pos, best_panel, saw_zero, src_tag = nil, nil, false, "none"
	local function scan_panel(panel, tag)
		if not panel then return end
		local ok_vis, pvis = pcall(B._pvis, panel)
		local is_vis = ok_vis and pvis and true or false
		local own_t = text_of(panel)
		if own_t and own_t:match("%d") then
			local n = number_of(own_t)
			if n then
				if n > 0 and (is_vis or best_pos == nil) and (best_pos == nil or n > best_pos) then
					best_pos, best_panel, src_tag = n, (is_vis and panel or best_panel), tag
				elseif n == 0 and is_vis then
					saw_zero = true
				end
			end
		end
		each_child(panel, function(p)
			local t = text_of(p)
			if t and t:match("%d") then
				local n = number_of(t)
				if n then
					local ok_cv, cvis = pcall(B._pvis, p)
					local vis = is_vis and (not ok_cv or cvis)
					if n > 0 and (vis or best_pos == nil) and (best_pos == nil or n > best_pos) then
						best_pos, best_panel, src_tag = n, (vis and p or best_panel), tag
					elseif n == 0 and vis then
						saw_zero = true
					end
				end
			end
		end)
	end
	local ids = {"Currency", "ShopCurrency", "GoldLabel", "CurrencyLabel", "PlayerGold"}
	local frame = find("ShopFrame", true)
	if frame then
		for _, pid in ipairs(ids) do
			local ok_f, sp = pcall(B._pfind, frame, pid)
			if ok_f and sp then scan_panel(sp, "shop:" .. pid) end
		end
	end
	if not best_pos then
		for _, pid in ipairs(ids) do
			local cp = find(pid, true)
			if cp then scan_panel(cp, "ui:" .. pid) end
			if best_pos then break end
		end
	end
	if not best_pos and frame then
		local skip_sub = {
			BasicItemsContainer = true, EnchantmentScrollsContainer = true,
			LimitedTimeOffersContainer = true, LifeItem = true, RerollItem = true,
		}
		each_child(frame, function(p)
			local ok_id, pid = pcall(B._pid, p)
			if ok_id and pid then
				if skip_sub[pid] then return false end
				local lp = pid:lower()
				if lp:find("currency", 1, true) or lp == "gold" or lp:find("goldlabel", 1, true)
					or lp:find("goldamount", 1, true) or lp:find("playergold", 1, true) then
					local t = text_of(p)
					if t and t:match("%d") and is_number(t) then
						local n = number_of(t)
						if n and n > 0 and (best_pos == nil or n > best_pos) then
							best_pos, best_panel, src_tag = n, p, "hdr:" .. pid
						end
					end
				end
			end
		end)
	end
	if not best_pos and not saw_zero and Players and Players.GetLocal and Player and Player.GetTotalGold then
		local ok_g, pg = pcall(function()
			local lp = Players.GetLocal()
			return lp and Player.GetTotalGold(lp) or nil
		end)
		if ok_g and type(pg) == "number" and pg > 0 then
			best_pos, src_tag = math.floor(pg), "player_api"
		end
	end
	if best_panel then B._gold_panel = best_panel end
	if not best_pos then
		cached["Currency"] = nil
		B.last_gold_src = saw_zero and "zero_vis" or src_tag
		if saw_zero then B._gold_zero_until = os.clock() + 0.5 end
		return 0
	end
	B.last_gold_src = src_tag
	return best_pos
end

local function read_augment(details)
	local aug = {lines = {}}
	local ok_cl, det_eld = pcall(function()
		return details:HasClass("Eldritch") or details:HasClass("IsEldritch") or details:HasClass("Cursed") or details:HasClass("IsCurse") or details:HasClass("Negative")
	end)
	if ok_cl and det_eld then aug.rarity = -3 end
	each_child(details, function(q)
		if not q:IsVisible() then return false end
		local id = q:GetID() or ""
		if id == "AugmentDetailsEldritch" or ((id:lower():find("eldritch", 1, true) or id:lower():find("curse", 1, true)) and not B.false_curse(id)) then
			aug.rarity = -3
			each_child(q, function(r)
				local t = text_of(r)
				if t and t ~= "" then aug.lines[#aug.lines + 1] = t end
			end)
			return false
		end
		if q:HasClass("Eldritch") or q:HasClass("IsEldritch") or q:HasClass("Cursed") or q:HasClass("AffixEldritch") then
			aug.rarity = -3
		end
		local parent = q:GetParent()
		if parent and parent:GetID() == "AugmentDetailsSocket" and id ~= "" then aug.ability = id end
		if id == "AugmentAbilityImage" and not aug.icon then aug.icon = image_src(q) end
		if id == "AugmentDetailsRarityLabel" then
			local word = q:GetText() or ""
			local trimmed = word:match("^%s*(.-)%s*$") or word
			local rval = RARITY[trimmed] or RARITY[upper(trimmed)]
			if not rval then
				local uw = upper(trimmed)
				if uw:find("ELDRITCH", 1, true) or uw:find("CURS", 1, true)
					or trimmed:find("Жутк", 1, true) or trimmed:find("ЖУТК", 1, true)
					or trimmed:find("Проклят", 1, true) or trimmed:find("ПРОКЛЯТ", 1, true)
					or trimmed:find("Потусторон", 1, true) or trimmed:find("ПОТУСТОРОН", 1, true) then
					rval = -3
				elseif uw:find("IMMORTAL", 1, true) or trimmed:find("Бессмерт", 1, true) or trimmed:find("БЕССМЕРТ", 1, true) then
					rval = 8
				elseif uw:find("DIVINE", 1, true) or trimmed:find("Божеств", 1, true) or trimmed:find("БОЖЕСТВ", 1, true) then
					rval = 7
				elseif uw:find("ANCIENT", 1, true) or trimmed:find("Древн", 1, true) or trimmed:find("ДРЕВН", 1, true) then
					rval = 6
				elseif uw:find("LEGEND", 1, true) or trimmed:find("Легенд", 1, true) or trimmed:find("ЛЕГЕНД", 1, true) then
					rval = 5
				elseif uw:find("EPIC", 1, true) or uw:find("MYTH", 1, true)
					or trimmed:find("Эпичес", 1, true) or trimmed:find("ЭПИЧЕС", 1, true)
					or trimmed:find("Мифичес", 1, true) or trimmed:find("МИФИЧЕС", 1, true) then
					rval = 4
				elseif uw:find("RARE", 1, true) or trimmed:find("Редк", 1, true) or trimmed:find("РЕДК", 1, true) then
					rval = 3
				elseif uw:find("UNCOMMON", 1, true) or trimmed:find("Необыч", 1, true) or trimmed:find("НЕОБЫЧ", 1, true) then
					rval = 2
				end
			end
			if rval and rval < 0 then
				aug.rarity = rval
			else
				aug.rarity = aug.rarity or rval or 1
			end
		elseif q:HasClass("AffixName") then
			aug.title = q:GetText()
		elseif q:HasClass("AffixBodyLine") then
			aug.lines[#aug.lines + 1] = q:GetText() or ""
		end
	end)
	if (aug.rarity or 1) > 0 and #aug.lines > 0 then
		local neg_lines, pos_lines = 0, 0
		for _, ln in ipairs(aug.lines) do
			local ul = upper(ln)
			local is_cd = ul:find("COOLDOWN", 1, true) or ul:find("ПЕРЕЗАР", 1, true)
				or ul:find("MANA COST", 1, true) or ul:find("РАСХОД МАН", 1, true)
				or ul:find("INTERVAL", 1, true) or ul:find("ИНТЕРВАЛ", 1, true)
				or ul:find("DELAY", 1, true) or ul:find("ЗАДЕРЖ", 1, true)
			local is_dmg_taken = ul:find("DAMAGE TAKEN", 1, true) or ul:find("INCOMING DAMAGE", 1, true)
				or ul:find("ПОЛУЧАЕМ", 1, true) or ul:find("SHOP COST", 1, true) or ul:find("GOLD COST", 1, true)
				or ul:find("СТОИМОСТ", 1, true)
			if ln:find("^%s*%-") or ln:find("%s%-%d") then
				if is_cd or is_dmg_taken then pos_lines = pos_lines + 1 else neg_lines = neg_lines + 1 end
			elseif ln:find("^%s*%+") or ln:find("%s%+%d") then
				if is_dmg_taken or ul:find("COOLDOWN", 1, true) or ul:find("ПЕРЕЗАР", 1, true) then
					neg_lines = neg_lines + 1
				else
					pos_lines = pos_lines + 1
				end
			end
		end
		if neg_lines > 0 and pos_lines == 0 then
			aug.rarity = -3
		end
	end
	if not aug.ability and aug.icon then
		local stem = aug.icon:match("([^/\\]+)_png")
		if stem and stem ~= "" then aug.ability = stem end
	end
	if not aug.ability and aug.title and aug.title ~= "" then
		local up_t = upper(aug.title)
		if up_t:find("BASE STATS", 1, true) or up_t:find("БАЗОВЫЕ ХАРАКТЕР", 1, true) or up_t:find("ХАРАКТЕРИСТИКИ ПРЕДМЕТА", 1, true)
			or up_t:find("БАЗОВЫЕ БОНУСЫ ПРЕДМЕТА", 1, true) then
			aug.ability = "item_stat_bonus"
		elseif up_t:find("EXTRA CHARGE", 1, true) or up_t:find("ДОП. ЗАРЯД", 1, true) or up_t:find("ЗАРЯД", 1, true) then
			aug.ability = "item_extra_charge"
		elseif up_t:find("ACTIVE", 1, true) or up_t:find("АКТИВН", 1, true) then
			aug.ability = "item_active_bonus"
		else
			local key = hero_key()
			local norm = up_t:gsub("[^%w%s]", " "):gsub("%s+", "_")
			for _, ab in ipairs(plan().abilities or {}) do
				if norm:find(ab:upper(), 1, true) then
					aug.ability = key .. "_" .. ab
					break
				end
			end
			if not aug.ability then
				local hero = Heroes.GetLocal()
				if hero then
					for i = 0, 15 do
						local a = NPC.GetAbilityByIndex(hero, i)
						if a then
							local an = strip_dc(Ability.GetName(a) or "")
							if an:sub(1, #key + 1) == key .. "_" then
								local suffix = an:sub(#key + 2):upper()
								if #suffix >= 4 and norm:find(suffix, 1, true) then
									aug.ability = an
									break
								end
							end
						end
					end
				end
			end
		end
	end
	if aug.ability or (aug.rarity or 1) < 0 or (aug.title and aug.title ~= "") or #aug.lines > 0 then
		return aug
	end
end

local function read_offer(card)
	local offer = {augments = {}, parts = {}, discount = 0, pinned = false, rect = bounds(card)}
	local after_total = false
	local rows
	local card_ok, card_pin = pcall(function()
		return card:HasClass("Pinned") or card:HasClass("IsPinned") or card:HasClass("Locked") or card:HasClass("IsLocked") or card:HasClass("is_locked")
			or card:HasClass("ItemLocked") or card:HasClass("CardLocked") or card:HasClass("ShopItemLocked")
			or card:HasClass("ShopItemPinned") or card:HasClass("PinActive") or card:HasClass("Frozen")
	end)
	if card_ok and card_pin then offer.pinned = true end

	local fallback_hdr_btn
	local card_r = offer.rect
	local function check_pin_active(p)
		if p:HasClass("Pinned") or p:HasClass("IsPinned") or p:HasClass("Locked") or p:HasClass("IsLocked")
			or p:HasClass("is_locked") or p:HasClass("ItemLocked") or p:HasClass("CardLocked") or p:HasClass("ShopItemLocked")
			or p:HasClass("Selected") or p:HasClass("Active") or p:HasClass("Checked") or p:HasClass("Toggled")
			or p:HasClass("ShopItemPinned") or p:HasClass("PinActive") or p:HasClass("Frozen") then
			return true
		end
		if p.IsSelected then
			local ok_sel, sel = pcall(p.IsSelected, p)
			if ok_sel and sel == true then return true end
		end
		if (p:GetPanelType() or "") == "Image" then
			local isrc = image_src(p)
			if isrc then
				local lsrc = isrc:lower()
				if (lsrc:find("locked", 1, true) and not lsrc:find("unlocked", 1, true))
					or (lsrc:find("pinned", 1, true) and not lsrc:find("unpinned", 1, true)) then
					return true
				end
			end
		end
		return false
	end
	each_child(card, function(p)
		if not p:IsVisible() then return false end
		local pid = p:GetID() or ""
		if pid == "ItemComponentContainer" then rows = p return false end
		local lpid = pid:lower()
		local pt = p:GetPanelType() or ""
		local is_pin_img = false
		if pt == "Image" then
			local src_i = image_src(p)
			if src_i and (src_i:lower():find("pin", 1, true) or src_i:lower():find("lock", 1, true)) then
				is_pin_img = true
			end
		end
		if lpid:find("pin", 1, true) or lpid:find("lock", 1, true)
			or lpid:find("freeze", 1, true) or lpid:find("keep", 1, true)
			or p:HasClass("PinButton") or p:HasClass("LockButton") or p:HasClass("PinIcon")
			or p:HasClass("PinToggle") or p:HasClass("FreezeButton") or is_pin_img then
			local tgt = p
			if is_pin_img or pt == "Image" then
				local par = p:GetParent()
				if par and par ~= card then
					local ppt = par:GetPanelType() or ""
					local plid = (par:GetID() or ""):lower()
					if ppt == "Button" or ppt == "ToggleButton" or plid:find("pin", 1, true) or plid:find("lock", 1, true) then
						tgt = par
					end
				end
			end
			offer.pin_panel = tgt
			if check_pin_active(tgt) or check_pin_active(p) then
				offer.pinned = true
			end
		elseif not offer.pin_panel and pt ~= "DOTAItemImage" and pt ~= "Label" then
			local pr = bounds(p)
			local near_top = (not card_r) or (pr and pr.y <= card_r.y + 165)
			local is_btn = (pt == "Button" or pt == "ToggleButton" or pt == "TextButton")
			local is_centered_round = card_r and pr and pr.w >= 18 and pr.w <= 48 and pr.h >= 18 and pr.h <= 48
				and math.abs(pr.w - pr.h) <= 10
				and math.abs((pr.x + pr.w * 0.5) - (card_r.x + card_r.w * 0.5)) <= card_r.w * 0.25
				and pr.y >= card_r.y + 18 and pr.y <= card_r.y + 115
			if pr and near_top and ((is_btn and pr.w >= 14 and pr.w <= 68 and pr.h >= 14 and pr.h <= 68) or is_centered_round) then
				local lbl = text_of(p)
				if not lbl or lbl == "" then
					if is_btn or not fallback_hdr_btn then
						fallback_hdr_btn = p
					end
					if check_pin_active(p) then offer.pinned = true end
				end
			end
		end
		if not offer.icon_item and pt == "DOTAItemImage" then offer.icon_item = item_from_src(image_src(p)) end
		if not offer.item and (p:GetPanelType() or "") == "Image" then
			local itn = item_from_src(image_src(p))
			if itn and not itn:find("pin", 1, true) and not itn:find("lock", 1, true) then
				offer.item = itn
			end
		end
		local t = text_of(p)
		if t and t ~= "" then
			if not offer.item and item_by_title(t) then
				offer.item = item_by_title(t)
			elseif t:find(":") then
				local tail = t:match(":%s*(.+)$")
				if tail and not offer.price and is_number(tail) then
					offer.price = number_of(tail)
				elseif not t:find("%d") then
					after_total = true
				end
			elseif after_total and not offer.price and is_number(t) then
				offer.price = number_of(t)
			end
		end
	end)
	if not offer.pin_panel and fallback_hdr_btn then
		offer.pin_panel = fallback_hdr_btn
	end
	offer.item = offer.item or offer.icon_item
	if not offer.item and rows and not B.offer_id_diag then
		B.offer_id_diag = true
		local seen = {}
		each_child(card, function(p)
			if #seen < 24 then seen[#seen + 1] = string.format("%s#%s=%s", p:GetPanelType() or "?", p:GetID() or "", tostring(text_of(p) or image_src(p) or "")) end
		end)
		Log.Write("[Build] Card item not identified: " .. table.concat(seen, " | "))
	end

	local vis_i = 0
	for i = 0, rows and rows:GetChildCount() - 1 or -1 do
		local row = rows:GetChild(i)
		if row and row:IsVisible() then
			local recipe = row:HasClass("IsRecipe")
			local disabled = row:HasClass("Disabled") or row:HasClass("RecipeLocked") or row:HasClass("Locked")
			local part = {owned = row:HasClass("OwnedItem") and not recipe, recipe = recipe, disabled = disabled, augments = {}, index = i, vis_index = vis_i, panel = row, rect = bounds(row)}
			vis_i = vis_i + 1
			local numbers, saw_recipe_lbl = {}, false
			each_child(row, function(p)
				if not p:IsVisible() then return false end
				local pt = p:GetPanelType()
				if pt == "DOTADarkCarnivalAugmentDetails" then
					local aug = read_augment(p)
					if aug then part.augments[#part.augments + 1] = aug end
					return false
				end
				if not part.item and pt == "Image" then
					local itn = item_from_src(image_src(p))
					if itn then part.item = itn end
				end
				local t = pt == "Label" and p:GetText() or nil
				if not t or t == "" then return end
				if t:find("%%") and t:find("-") then
					offer.discount = math.max(offer.discount, number_of(t) or 0)
				elseif is_number(t) then
					numbers[#numbers + 1] = number_of(t)
				else
					local up_t = upper(t)
					if up_t:find("RECIPE", 1, true) or up_t:find("РЕЦЕПТ", 1, true) then
						saw_recipe_lbl = true
					elseif not part.recipe and (up_t == "OWNED" or up_t == "ЕСТЬ"
						or up_t:find("ЕСТЬ У ВАС", 1, true) or up_t:find("ИМЕЕТСЯ", 1, true)
						or up_t:find("В НАЛИЧИИ", 1, true) or up_t:find("КУПЛЕНО", 1, true)
						or up_t:find("ПРИОБРЕТЕНО", 1, true)) then
						part.owned = true
					end
					if not part.item then
						part.item = item_by_title(t)
					end
				end
			end)
			part.price = numbers[#numbers]
			part.old = numbers[1]
			if not part.recipe and not part.item and part.price and rows and i == rows:GetChildCount() - 1 then
				local od = offer.item and ITEM_DATA[offer.item]
				local expects_recipe = not (od and od.parts)
				if od and od.parts then
					for _, cp in ipairs(od.parts) do
						if cp:find("^item_recipe_") then expects_recipe = true break end
					end
				end
				if expects_recipe then saw_recipe_lbl = true end
			end
			if saw_recipe_lbl and not part.recipe then
				part.recipe = true
				part.owned = false
			end
			if part.recipe and not part.item and offer.item then
				local base = offer.item:gsub("^item_", "")
				local rname = "item_recipe_" .. base
				if not ITEM_IDS[rname] then
					local dcr = "item_recipe_dc_" .. base:gsub("^dc_", "")
					if ITEM_IDS[dcr] then rname = dcr end
				end
				part.item = rname
			end
			if not part.owned then
				local row_disc = (part.price and part.old and part.price < part.old) or (offer.discount or 0) > 0
				for _, aug in ipairs(part.augments) do
					if #part.augments == 1 and part.price and part.old and part.price > part.old then
						aug.premium = part.price - part.old
					end
					if row_disc then aug.discounted = true end
					offer.augments[#offer.augments + 1] = aug
				end
			end
			offer.parts[#offer.parts + 1] = part
		end
	end

	local odata = offer.item and ITEM_DATA[offer.item]
	if odata and odata.parts then
		local unresolved = {}
		for _, p in ipairs(offer.parts) do
			if not p.item and not p.recipe then unresolved[#unresolved + 1] = p end
		end
		if #unresolved > 0 then
			local rem = {}
			for _, cname in ipairs(odata.parts) do
				if not cname:find("^item_recipe_") then rem[#rem + 1] = cname end
			end
			for _, p in ipairs(offer.parts) do
				if p.item and not p.recipe then
					local pbase = B.norm_item(p.item)
					for ri, cname in ipairs(rem) do
						if cname == p.item or B.norm_item(cname) == pbase then
							table.remove(rem, ri)
							break
						end
					end
				end
			end
			local left = {}
			for _, p in ipairs(unresolved) do
				local ref = p.old or p.price
				local hit_i
				if ref and ref > 0 then
					for ri, cname in ipairs(rem) do
						local cd = ITEM_DATA[cname]
						if cd and cd.c == ref then
							if hit_i then hit_i = nil break end
							hit_i = ri
						end
					end
				end
				if hit_i then
					p.item = table.remove(rem, hit_i)
				else
					left[#left + 1] = p
				end
			end
			if #left > 0 and #left == #rem then
				for i, p in ipairs(left) do p.item = rem[i] end
			end
		end
	end

	offer.rect = bounds(card)
	offer.panel = card
	return offer
end

local function visible_labels(panel)
	local out = {}
	each_child(panel, function(p)
		if not p:IsVisible() then return false end
		local t = text_of(p)
		if t and t ~= "" then out[#out + 1] = t end
	end)
	return out
end


local function match_craftable_from_inv(price, counts, used_names)
	if not (counts and price and price >= 0) then return nil, {} end
	local match_name, match_parts, weak_name, weak_parts, weak_dup
	for cname, d in pairs(ITEM_DATA) do
		if d and d.parts and #d.parts >= 1
			and B.same_count(counts, cname) == 0 and not (used_names and used_names[cname]) then
			local need = {}
			local non_rec = 0
			local parts_cost = 0
			local has_recipe = false
			for _, p in ipairs(d.parts) do
				if p:find("^item_recipe_") then
					has_recipe = true
				else
					non_rec = non_rec + 1
					need[p] = (need[p] or 0) + 1
					parts_cost = parts_cost + B.item_cost(p, 0)
				end
			end
			if non_rec >= 1 and (has_recipe or non_rec >= 2) then
				local ok_all = true
				local consumed = {}
				for pn, q in pairs(need) do
					if B.same_count(counts, pn) < q then ok_all = false break end
					for _ = 1, q do consumed[#consumed + 1] = pn end
				end
				if ok_all then
					local full_c = B.item_cost(cname, 0)
					local rec_c = math.max(0, full_c - parts_cost)
					local eligible = price == 0 and not has_recipe and non_rec >= 2
					if price > 0 then
						local err = math.min(
							math.abs(rec_c - price),
							math.abs(rec_c * 0.80 - price),
							math.abs(rec_c * 1.15 - price)
						)
						eligible = (rec_c > 0 and err <= math.max(450, price * 0.45))
							or (rec_c == 0 and non_rec >= 2 and price <= 2500)
					end
					if eligible and price > 0 and rec_c == 0 then
						weak_dup = weak_name ~= nil
						weak_name, weak_parts = cname, consumed
					elseif eligible then
						if match_name then return nil, {} end
						match_name, match_parts = cname, consumed
					end
				end
			end
		end
	end
	if not match_name and weak_name then
		if weak_dup then return nil, {} end
		match_name, match_parts = weak_name, weak_parts
	end
	return match_name, match_parts or {}
end

local function read_craftable_specials(specials, counts)
	specials.crafts = {}
	local basic = find("BasicItemsContainer")
	if not basic then return end
	local shop_root = basic
	for _ = 1, 5 do
		local par = shop_root:GetParent()
		if not par then break end
		local pid = (par:GetID() or ""):lower()
		shop_root = par
		if pid:find("shop", 1, true) and not pid:find("container", 1, true) then break end
	end

	local skip_ids = {
		BasicItemsContainer = true,
		EnchantmentScrollsContainer = true,
		LimitedTimeOffersContainer = true,
		LifeItem = true,
		RerollItem = true,
	}
	local function is_non_craft_str(s)
		if not s or s == "" then return false end
		local us = upper(s)
		return us:find("LIFE", 1, true) ~= nil or us:find("REROLL", 1, true) ~= nil
			or us:find("REFRESH", 1, true) ~= nil or us:find("TOME", 1, true) ~= nil
			or us:find("SOCKET", 1, true) ~= nil or us:find("SCROLL", 1, true) ~= nil
			or us:find("ENCHANT", 1, true) ~= nil or us:find("LOCK", 1, true) ~= nil
			or us:find("PIN", 1, true) ~= nil or us:find("TOOL", 1, true) ~= nil
			or us:find("ЖИЗН", 1, true) ~= nil or us:find("ОБНОВ", 1, true) ~= nil
			or us:find("СВИТОК", 1, true) ~= nil or us:find("СВИТК", 1, true) ~= nil
			or us:find("СОКЕТ", 1, true) ~= nil or us:find("ЯЧЕЙК", 1, true) ~= nil
			or us:find("РЕРОЛЛ", 1, true) ~= nil or us:find("КНИГ", 1, true) ~= nil
			or us:find("ФОЛИАНТ", 1, true) ~= nil or us:find("ПРИМОЧК", 1, true) ~= nil
			or us:find("ЗАКРЕП", 1, true) ~= nil or us:find("ЗАМЕНИТ", 1, true) ~= nil
			or us:find("ПЕРЕБРОС", 1, true) ~= nil or us:find("СМЕНИТ", 1, true) ~= nil
			or us:find("REPLACE", 1, true) ~= nil
	end
	local cand_btns, seen_p = {}, {}
	local function extract_craft_btn(btn)
		if not btn or seen_p[btn] or not btn:IsVisible() then return end
		if btn == specials.reroll_panel or (specials.life and btn == specials.life.panel) then return end
		local bid = btn:GetID() or ""
		if skip_ids[bid] or is_non_craft_str(bid) then return end
		if btn:HasClass("Purchased") or btn:HasClass("Hidden") or btn:HasClass("Empty") then return end
		local has_icon, price, title_item, rejected = false, nil, nil, false
		local icon_item = nil
		each_child(btn, function(p)
			if rejected or not p:IsVisible() then return false end
			if p == specials.reroll_panel or (specials.life and p == specials.life.panel) then rejected = true return false end
			local pid = p:GetID() or ""
			if skip_ids[pid] or is_non_craft_str(pid) then rejected = true return false end
			local pt = p:GetPanelType() or ""
			if pt == "DOTAItemImage" then
				has_icon = true
			elseif pt == "Image" then
				local src = image_src(p)
				local itn = item_from_src(src)
				if itn then has_icon = true; icon_item = icon_item or itn end
			elseif pt == "Label" then
				local txt = p:GetText()
				if txt and txt ~= "" then
					if is_non_craft_str(txt) then rejected = true return false end
					if is_number(txt) then
						local n = number_of(txt)
						if n and ((n == 0 and txt:match("^%s*0%s*$")) or (n >= 50 and n <= 15000)) then
							if price ~= nil then rejected = true return false end
							price = n
						end
					elseif not title_item then
						title_item = item_by_title(txt)
					end
				end
			end
		end)
		if not rejected and has_icon and price then
			seen_p[btn] = true
			cand_btns[#cand_btns + 1] = {
				panel = btn,
				rect = bounds(btn),
				price = price,
				hint_item = title_item or icon_item,
			}
		end
	end

	local CRAFT_BOX_IDS = {
		CraftableItemsContainer = true, CraftableFromInventory = true, CraftableContainer = true,
		InventoryCraftContainer = true, CraftableRecipesContainer = true, CraftableItems = true,
		RecipeUpgradesContainer = true, UpgradeItemsContainer = true, InventoryUpgradesContainer = true,
		AvailableUpgradesContainer = true, AvailableRecipesContainer = true, CombineItemsContainer = true,
		QuickCraftContainer = true, QuickUpgradeContainer = true, OwnedRecipesContainer = true,
		ShopCraftableContainer = true, BottomCraftContainer = true, CraftableRow = true, CraftableRecipes = true,
		RecipeBar = true, CraftableBar = true,
	}
	local craft_box, craft_lbl = nil, nil
	local cb_c = B._craft_box_c
	if cb_c then
		local ok_cv, cval = pcall(B._pvalid, cb_c)
		local ok_cs, cvis = false, false
		if ok_cv and cval then ok_cs, cvis = pcall(B._pvis, cb_c) end
		if ok_cs and cvis then craft_box = cb_c else B._craft_box_c = nil end
	end
	local t_cb = os.clock()
	if not craft_box and t_cb >= (B._craft_scan_next or 0) then
		B._craft_scan_next = t_cb + 0.85
		each_child(shop_root, function(p)
			if craft_box or not p:IsVisible() then return false end
			local pid = p:GetID() or ""
			if skip_ids[pid] then return false end
			if CRAFT_BOX_IDS[pid] then
				craft_box = p
				return false
			end
			if not craft_lbl and (p:GetPanelType() or "") == "Label" then
				local u = upper(p:GetText() or "")
				if u:find("CRAFTABLE", 1, true) or u:find("FROM INVENTORY", 1, true)
					or u:find("READY TO CRAFT", 1, true) or u:find("CAN BE CRAFTED", 1, true)
					or u:find("AVAILABLE RECIPE", 1, true) or u:find("AVAILABLE UPGRADE", 1, true)
					or u:find("МОЖНО СОБРАТ", 1, true) or u:find("МОЖНО СКРАФТ", 1, true)
					or u:find("МОЖНО СОЗДАТ", 1, true) or u:find("МОЖНО УЛУЧШ", 1, true)
					or u:find("ИЗ ИНВЕНТАР", 1, true) or u:find("ИЗ ПРЕДМЕТОВ", 1, true)
					or u:find("ДОСТУПНЫЕ РЕЦЕПТ", 1, true) or u:find("ДОСТУПНЫЕ УЛУЧШ", 1, true)
					or u:find("ДОСТУПНО ДЛЯ СБОРК", 1, true) or u:find("ГОТОВО К СБОРК", 1, true)
					or u:find("СОБРАТЬ ИЗ", 1, true) or u:find("СБОРКА ИЗ", 1, true)
					or u:find("КРАФТ ИЗ", 1, true) or u:find("РЕЦЕПТЫ ИЗ", 1, true) then
					craft_lbl = p
					return false
				end
			end
		end)
		if not craft_box and craft_lbl then craft_box = craft_lbl:GetParent() end
		if not craft_box then
			local fc = find("CraftableItemsContainer")
			local ok_fv, fvis = false, false
			if fc then ok_fv, fvis = pcall(B._pvis, fc) end
			if ok_fv and fvis then craft_box = fc end
		end
		if craft_box then B._craft_box_c = craft_box end
	end

	if craft_box then
		local sr = bounds(shop_root)
		local max_w = (sr and sr.w and sr.w > 400) and math.max(460, sr.w * 0.44) or 760
		local max_h = (sr and sr.h and sr.h > 300) and math.max(150, sr.h * 0.24) or 260
		local function scan_box(box, depth)
			if not box or depth > 4 or not box:IsVisible() then return end
			local bxid = box:GetID() or ""
			if skip_ids[bxid] then return end
			for i = 0, box:GetChildCount() - 1 do
				local ch = box:GetChild(i)
				if ch and ch:IsVisible() then
					local cid = ch:GetID() or ""
					if not skip_ids[cid] then
						local before = #cand_btns
						local pt = ch:GetPanelType() or ""
						local cr = bounds(ch)
						if cr and cr.w >= 55 and cr.w <= max_w and cr.h >= 22 and cr.h <= max_h then
							if pt == "Button" or pt == "TextButton" or pt == "ToggleButton" or ch:GetChildCount() >= 2 then
								extract_craft_btn(ch)
							end
						end
						if #cand_btns == before then
							scan_box(ch, depth + 1)
						end
					end
				end
			end
		end
		scan_box(craft_box, 0)
		if #cand_btns == 0 and craft_lbl and craft_box ~= shop_root then
			local gp = craft_box:GetParent()
			if gp and gp ~= shop_root and not skip_ids[gp:GetID() or ""] then
				local gpr = bounds(gp)
				local ok_gp = not (sr and gpr and sr.h > 300 and gpr.h > sr.h * 0.55)
				if ok_gp then scan_box(gp, 0) end
			end
		end
	end


	table.sort(cand_btns, function(a, b)
		local ax = a.rect and a.rect.x or 0
		local bx = b.rect and b.rect.x or 0
		return ax < bx
	end)
	local used_names, price_counts, named_counts = {}, {}, {}
	for _, cb in ipairs(cand_btns) do
		price_counts[cb.price] = (price_counts[cb.price] or 0) + 1
		if cb.hint_item then
			used_names[cb.hint_item] = true
			local key = cb.hint_item .. ":" .. cb.price
			named_counts[key] = (named_counts[key] or 0) + 1
		end
	end
	for idx, cb in ipairs(cand_btns) do
		local item_name, consumed = cb.hint_item, {}
		local unique_price = price_counts[cb.price] == 1
		if not unique_price and (not item_name or named_counts[item_name .. ":" .. cb.price] ~= 1) then goto next_craft end
		if item_name and ITEM_DATA[item_name] and ITEM_DATA[item_name].parts then
			for _, pp in ipairs(ITEM_DATA[item_name].parts) do
				if not pp:find("^item_recipe_") and B.same_count(counts or {}, pp) > 0 then
					consumed[#consumed + 1] = pp
				end
			end
		elseif not item_name then
			item_name, consumed = match_craftable_from_inv(cb.price, counts, used_names)
		end
		local unknown_craft = false
		if item_name then
			used_names[item_name] = true
		else
			item_name = "item_dc_craft_" .. tostring(idx - 1)
			unknown_craft = true
		end
		specials.crafts[#specials.crafts + 1] = {
			kind = "craft",
			index = idx - 1,
			item = item_name,
			consumed = consumed,
			unknown_craft = unknown_craft,
			unique_price = unique_price,
			price = cb.price,
			cost = cb.price,
			panel = cb.panel,
			rect = cb.rect,
		}
		::next_craft::
	end
	if counts and next(counts) and type(ITEM_DATA) == "table" and type(ITEM_IDS) == "table" then
		local have_craft = {}
		for _, cr in ipairs(specials.crafts) do
			if cr.item then have_craft[cr.item] = true end
		end
		local boot_br = B.owned_boot_branch and B.owned_boot_branch(counts) or nil
		local sv = B.stats_view()
		for cname, d in pairs(ITEM_DATA) do
			if d and d.parts and #d.parts >= 2 and not have_craft[cname]
				and not (B.NEVER_BUY and B.NEVER_BUY[cname])
				and not (B.EARLY_JUNK and B.EARLY_JUNK[cname])
				and not (B.DUAL_SWORDS[cname] and B.dual_blocks_trident(cname, sv))
				and not (B.DISASM_FOR.item_satanic[cname] and B.dual_blocks_trident(cname, sv))
				and not (cname == "item_trident" and ITEM_DATA.item_dc_trident)
				and not B.eats_reserved(cname, sv)
				and not (B.same_count and B.same_count(counts, cname) > 0)
				and not (boot_br and B.is_wrong_boot_sibling and B.is_wrong_boot_sibling(cname, boot_br, counts)) then
				local rec_p, need_ok, non_rec_n, parts_sum = nil, true, 0, 0
				local rem = {}
				for ok, oc in pairs(counts) do rem[ok] = oc end
				for _, p in ipairs(d.parts) do
					if p:find("^item_recipe_") then
						if rec_p then need_ok = false; break end
						rec_p = p
					else
						non_rec_n = non_rec_n + 1
						local fk = nil
						for ok, oc in pairs(rem) do
							if oc > 0 and (ok == p or (B.same_item and B.same_item(ok, p))) then
								fk = ok; break
							end
						end
						if fk then
							rem[fk] = rem[fk] - 1
							parts_sum = parts_sum + ((ITEM_DATA[p] and ITEM_DATA[p].c) or 0)
						else
							need_ok = false; break
						end
					end
				end
				if need_ok and non_rec_n >= 2 then
					local rid, rprice, no_rec = nil, nil, false
					if rec_p then
						rid = ITEM_IDS[rec_p]
						if not rid then
							local sh = cname:gsub("^item_", "")
							rid = ITEM_IDS["item_recipe_" .. sh]
								or (sh:find("^dc_") and ITEM_IDS["item_recipe_" .. sh:gsub("^dc_", "")])
								or ITEM_IDS["item_recipe_dc_" .. sh]
						end
						rprice = math.max(50, (d.c or 0) - parts_sum)
					else
						rid = ITEM_IDS[cname]
						rprice = 0
						no_rec = true
					end
					if rid then
						local cons = {}
						for _, p in ipairs(d.parts) do
							if not p:find("^item_recipe_") then cons[#cons + 1] = p end
						end
						have_craft[cname] = true
						specials.crafts[#specials.crafts + 1] = {
							kind = "craft",
							index = #specials.crafts,
							item = cname,
							consumed = cons,
							unknown_craft = false,
							synthetic = true,
							no_recipe = no_rec,
							price = rprice,
							cost = rprice,
						}
					end
				end
			end
		end
	end
	for _, uc in ipairs(specials.crafts) do
		if uc.unknown_craft then
			local hit, n_hit = nil, 0
			for _, sc in ipairs(specials.crafts) do
				if sc.synthetic and not sc.dup_of_button and not sc.no_recipe and math.abs((sc.price or 0) - (uc.price or -1000)) <= 25 then
					hit, n_hit = sc, n_hit + 1
				end
			end
			if n_hit == 1 then
				uc.item, uc.consumed, uc.unknown_craft = hit.item, hit.consumed, false
				hit.dup_of_button = true
			end
		end
	end
	local kept_cr = {}
	for _, cr in ipairs(specials.crafts) do
		if not cr.dup_of_button and not (cr.item and B.craft_fail and (B.craft_fail[cr.item] or 0) >= (cr.unknown_craft and 1 or 2)) then kept_cr[#kept_cr + 1] = cr end
	end
	specials.crafts = kept_cr
end

local function read_specials(counts)
	local specials = {scrolls = {}, offers = {}, crafts = {}}
	local scrolls = find("EnchantmentScrollsContainer")
	if scrolls then
		local sp_parent = scrolls:GetParent()
		if sp_parent then
			each_child(sp_parent, function(p)
				if p == scrolls or not p:IsVisible() then return false end
				local lpid = (p:GetID() or ""):lower()
				local pt = p:GetPanelType() or ""
				if lpid:find("pin", 1, true) or lpid:find("lock", 1, true) or p:HasClass("PinButton") or p:HasClass("LockButton")
					or ((pt == "Button" or pt == "ToggleButton") and not specials.aug_pin_panel and (function()
						local pr = bounds(p)
						local lt = text_of(p)
						return pr and pr.w >= 14 and pr.w <= 60 and pr.h >= 14 and pr.h <= 60 and (not lt or lt == "")
					end)()) then
					specials.aug_pin_panel = p
					specials.aug_pinned = p:HasClass("Pinned") or p:HasClass("IsPinned") or p:HasClass("Locked")
						or p:HasClass("Selected") or p:HasClass("Active") or p:HasClass("Checked")
						or sp_parent:HasClass("Pinned") or sp_parent:HasClass("IsPinned") or sp_parent:HasClass("Locked")
				end
			end)
		end
	end
	for i = 0, scrolls and scrolls:GetChildCount() - 1 or -1 do
		local card = scrolls:GetChild(i)
		if card and card:IsVisible() then
			local entry = {rect = bounds(card), panel = card, kind = "scroll", index = i}
			each_child(card, function(p)
				if not p:IsVisible() then return false end
				local kind = p:GetPanelType()
				if kind == "DOTADarkCarnivalAugmentDetails" then entry.aug = read_augment(p) return false end
				local t = kind == "Label" and p:GetText()
				if t and is_number(t) then entry.price = number_of(t) end
			end)
			if entry.aug and entry.price then
				entry.aug.scroll_price = entry.price
				specials.scrolls[#specials.scrolls + 1] = entry
			end
		end
	end

	local offers = find("LimitedTimeOffersContainer")
	for i = 0, offers and offers:GetChildCount() - 1 or -1 do
		local card = offers:GetChild(i)
		if card and card:IsVisible() then
			local entry = {rect = bounds(card), panel = card, kind = "offer", index = i, augments = {}, discount = 0}
			local numbers = {}
			each_child(card, function(p)
				if not p:IsVisible() then return false end
				local kind = p:GetPanelType()
				if kind == "DOTADarkCarnivalAugmentDetails" then
					local aug = read_augment(p)
					if aug then
						aug.discounted = true
						entry.augments[#entry.augments + 1] = aug
					end
					return false
				end
				if kind == "Label" then
					local t = p:GetText()
					if t and t ~= "" then
						if t:find("%%") and t:find("-") then
							entry.discount = math.max(entry.discount, number_of(t) or 0)
						elseif is_number(t) then
							numbers[#numbers + 1] = number_of(t)
						elseif not entry.item then
							entry.item = item_by_title(t)
						end
					end
				end
			end)
			entry.price, entry.old = numbers[#numbers], numbers[1]
			if entry.item and entry.price then specials.offers[#specials.offers + 1] = entry end
		end
	end

	local life = find("LifeItem")
	if life and life:IsVisible() and not life:HasClass("AtMaxLives") and not life:HasClass("MaxLives") and not life:HasClass("Purchased") then
		local filled, total = 0, 0
		each_child(life, function(p)
			if p:HasClass("ShopLifeHeart") then
				total = total + 1
				local full
				for j = 0, p:GetChildCount() - 1 do
					local c = p:GetChild(j)
					if c and c:HasClass("ShopLifeHeartFilled") then full = c end
				end
				if full and full:IsVisible() then filled = filled + 1 end
				return false
			end
		end)
		local price, fallback_price, saw_max_lbl = nil, nil, false
		for _, t in ipairs(visible_labels(life)) do
			local up_l = upper(t)
			if up_l == "MAX" or up_l:find("MAX ", 1, true) or up_l:find("FULL", 1, true)
				or up_l:find("МАКС", 1, true) or up_l:find("ПОЛН", 1, true) then
				saw_max_lbl = true
			elseif is_number(t) then
				local n = number_of(t)
				if n and n >= 50 then price = n elseif n and n > 0 then fallback_price = n end
			end
		end
		price = price or fallback_price
		local at_max = saw_max_lbl or life:HasClass("FullLives")
		local raw_filled = filled
		local life_unknown = false
		if total > 0 and filled >= total then
			local dis_only = life:HasClass("Disabled") and not life:HasClass("CannotAfford")
			if at_max or dis_only then
				at_max = true
			else
				life_unknown = true
			end
		end
		if price and not at_max then specials.life = {price = price, filled = filled, total = total, unknown = life_unknown, rect = bounds(life), panel = life, kind = "life"} end
		local diag_k = string.format("%s|%d/%d|%d|%s", tostring(dialog and dialog.opened or 0), filled, total, raw_filled, tostring(at_max))
		if B.life_diag_key ~= diag_k then
			B.life_diag_key = diag_k
			Log.Write(string.format("[Build] Life read: filled %d/%d (raw %d, hearts counted by ShopLifeHeart/ShopLifeHeartFilled), at_max %s, max_lbl %s, FullLives %s, Disabled %s, CannotAfford %s, price %s",
				filled, total, raw_filled, tostring(at_max), tostring(saw_max_lbl), tostring(life:HasClass("FullLives")),
				tostring(life:HasClass("Disabled")), tostring(life:HasClass("CannotAfford")), tostring(price)))
		end
	end

	local reroll = find("RerollItem")
	if reroll and reroll:IsVisible() then
		local blocked = reroll:HasClass("Disabled") or reroll:HasClass("OutOfRerolls")
			or reroll:HasClass("NoRerolls") or reroll:HasClass("MaxRerolls")
			or reroll:HasClass("Locked") or reroll:HasClass("CannotAfford")
			or reroll:HasClass("Purchased")
		local ok_en, is_en = pcall(function() return reroll.IsEnabled and reroll:IsEnabled() end)
		if ok_en and is_en == false then blocked = true end
		local is_free, cost_num = false, nil
		for _, t in ipairs(visible_labels(reroll)) do
			local up_t = upper(t)
			if up_t:find("FREE", 1, true) or up_t:find("БЕСПЛАТ", 1, true) then
				is_free = true
			elseif is_number(t) then
				local n = number_of(t)
				if n and n >= 0 then cost_num = n end
			end
		end
		if is_free then
			specials.reroll = 0
		elseif cost_num ~= nil then
			specials.reroll = cost_num
		end
		specials.reroll_panel = reroll
		specials.reroll_ready = (not blocked) and (specials.reroll ~= nil)
	end
	read_craftable_specials(specials, counts)
	return specials
end

local LEVEL_GOLD = {[1] = 260, [2] = 500, [3] = 820, [4] = 1180, [5] = 1600, [6] = 2100, [7] = 2650, [8] = 3300}
local TIER_GOLD = {S = 3000, A = 2200, B = 1500, C = 900, D = 400}
local TOOL_GOLD = {
	item_dark_carnival_socket_tool_upgrade = 700, item_dark_carnival_socket_tool_duplicate = 900,
	item_dark_carnival_socket_tool_extract = 150,
}

local LINE_KINDS = {
	{0.45, {"PROJECTILE SPEED", "MISSILE SPEED", "СКОРОСТЬ СНАРЯД", "СКОРОСТИ СНАРЯД"}},
	{0.45, {"MOVESPEED", "MOVE SPEED", "MOVEMENT SPEED", "СКОРОСТЬ ПЕРЕДВ", "СКОРОСТИ ПЕРЕДВ"}},
	{1.5, {"LEVEL", "УРОВ"}},
	{1.35, {"WARD DAMAGE", "TOTEM DAMAGE", "УРОН ТОТЕМ", "УРОН ВАРД", "DPS", "DAMAGE PER SECOND", "УРОН В СЕК", "ПЕРИОДИЧЕСК"}},
	{1.3, {"DAMAGE", "УРОН", "CRIT", "КРИТ", "SPELL AMP", "УСИЛЕН"}},
	{1.25, {"COOLDOWN", "ПЕРЕЗАР", "TICK", "ИНТЕРВАЛ"}},
	{1.15, {"LIFESTEAL", "ВАМП", "HEAL", "ЛЕЧЕН", "HEALTH", "ЗДОРОВ", "ARMOR", "БРОН", "SHIELD", "БАРЬЕР", "ЩИТ"}},
	{1.1, {"ATTACK SPEED", "СКОРОСТЬ АТАК"}},
	{0.85, {"SLOW", "STUN", "ROOT", "ЗАМЕДЛ", "ОГЛУШ", "ОЦЕПЕН"}},
	{1.35, {"TARGETS", "STRIKES", "ROCKETS", "MISSILES", "PROJECTILES", "CHARGES", "COUNT", "ADDITIONAL", "EXTRA", "BOUNCES", "SPLITS",
		"ЦЕЛЕЙ", "УДАРОВ", "РАКЕТ", "СНАРЯДОВ", "ЗАРЯДОВ", "ДОПОЛНИТ", "ОТСКОК"}},
	{1.05, {"RADIUS", "AREA", "AOE", "РАДИУС", "ОБЛАСТ"}},
	{0.92, {"DURATION", "ДЛИТ"}},
	{0.65, {"CAST RANGE", "RANGE", "ДАЛЬН"}},
	{0.45, {"MANA", "МАН"}},
}

local LINE_STATS = {
	{"attack_speed", {"ATTACK SPEED", "СКОРОСТЬ АТАК"}},
	{"damage", {"DAMAGE", "УРОН"}},
	{"ms", {"MOVE", "ПЕРЕДВИЖ"}},
	{"hp", {"HEALTH", "ЗДОРОВ"}},
	{"mana", {"MANA", "МАН"}},
	{"spell_amp", {"SPELL AMP", "УСИЛЕН"}},
	{"str", {"STRENGTH", "СИЛ"}},
	{"agi", {"AGILITY", "ЛОВК"}},
	{"int", {"INTELL", "ИНТЕЛЛ"}},
	{"all", {"ALL", "ВСЕ"}},
	{"gold_cost", {"COST", "СТОИМ", "ЦЕН"}},
}

local function round(x)
	return math.floor(x + 0.5)
end

local function line_factor(line)
	local up = upper(line)
	local s = (up:match("(%-?)%d") == "-" and not (up:find("COOLDOWN", 1, true) or up:find("ПЕРЕЗАР", 1, true) or up:find("TICK", 1, true) or up:find("INTERVAL", 1, true) or up:find("ИНТЕРВАЛ", 1, true)
		or up:find("DAMAGE TAKEN", 1, true) or up:find("ПОЛУЧАЕМ", 1, true) or up:find("MANA COST", 1, true) or up:find("ЗАТРАТ", 1, true) or up:find("РАСХОД", 1, true)
		or up:find("СТОИМ", 1, true) or up:find("SLOW", 1, true) or up:find("ЗАМЕДЛ", 1, true))) and -1 or 1
	for _, entry in ipairs(LINE_KINDS) do
		for _, word in ipairs(entry[2]) do
			if up:find(word, 1, true) then return entry[1] * s end
		end
	end
	return 0.9 * s
end

local function line_gold(line, prof)
	local up = upper(line)
	local n = tonumber(up:match("(%d+%.?%d*)")) or 0
	for _, entry in ipairs(LINE_STATS) do
		for _, word in ipairs(entry[2]) do
			if up:find(word, 1, true) then
				if entry[1] == "gold_cost" then return n * 60 end
				return n * (GOLD_PER[entry[1]] or 50) * (prof.w[entry[1]] or 0.8)
			end
		end
	end
	return n * 20
end

B = {
	_pvalid = function(p) return p ~= nil and (p:IsValid() and true or false) end,
	_pbounds = function(p)
		if not p or not p:IsValid() then return nil end
		return p:GetBounds()
	end,
	_pfind = function(root, id) return root:FindChildTraverse(id) end,
	_ptext = function(p)
		if p:GetPanelType() == "Label" then return p:GetText() end
		return nil
	end,
	_pchild_cnt = function(p) return p:GetChildCount() end,
	_pchild_at = function(p, i) return p:GetChild(i) end,
	_pvis = function(p) return p:IsVisible() end,
	_pclass = function(p, cls) return p:HasClass(cls) end,
	_pid = function(p) return p:GetID() end,
	_pparent = function(p) return p:GetParent() end,
	NEVER_BUY = {
		item_flask = true, item_clarity = true, item_tango = true, item_tango_single = true,
		item_enchanted_mango = true, item_faerie_fire = true, item_blood_grenade = true,
		item_smoke_of_deceit = true, item_dust = true, item_ward_observer = true,
		item_ward_sentry = true, item_ward_dispenser = true, item_branches = true,
		item_tpscroll = true, item_famango = true, item_great_famango = true,
		item_greater_famango = true, item_bottle = true,
		item_rapier = true, item_caster_rapier = true,
	},
	EARLY_JUNK = {
		item_null_talisman = true, item_wraith_band = true, item_bracer = true, item_soul_ring = true,
		item_orb_of_corrosion = true, item_magic_wand = true, item_magic_stick = true,
		item_urn_of_shadows = true, item_falcon_blade = true, item_blight_stone = true,
		item_buckler = true, item_headdress = true, item_ring_of_basilius = true,
		item_dc_fairy_trinket = true, item_dc_keen_optic = true, item_quelling_blade = true,
		item_wind_lace = true, item_infused_raindrop = true, item_fluffy_hat = true,
		item_crown = true, item_diadem = true, item_cloak = true, item_ring_of_protection = true,
		item_gauntlets = true, item_slippers = true, item_mantle = true, item_circlet = true,
		item_sobi_mask = true, item_ring_of_regen = true, item_orb_of_venom = true,
		item_orb_of_frost = true, item_pers = true,
	},
	STANDALONE_NO_PARTS = {
		item_blink = true, item_ghost = true, item_glimmerdark_shield = true,
		item_guardian_shell = true, item_stonework_pendant = true, item_stony_coat = true,
		item_gravel_foot = true, item_carapace_of_qaldin = true, item_preserved_skull = true,
		item_sign_of_the_arachnid = true, item_ice_dragon_maw = true, item_ambient_sorcery = true,
		item_bogduggs_cudgel = true, item_bogduggs_lucky_femur = true,
		item_dagon_2 = true, item_dagon_3 = true, item_dagon_4 = true, item_dagon_5 = true,
	},
	SURVIVAL = {
		item_satanic = true, item_heart = true, item_skadi = true, item_black_king_bar = true,
		item_shivas_guard = true, item_octarine_core = true, item_bloodstone = true,
		item_assault = true, item_sange_and_yasha = true, item_kaya_and_sange = true,
		item_ristuls_devotion = true, item_consecrated_wraps = true, item_dc_giants_ring = true,
		item_eternal_shroud = true, item_berserkers_sabatons = true,
		item_slippers_of_the_abyss = true, item_treads_of_ermacor = true,
		item_dc_boots_of_bearing = true, item_dc_paladin_sword = true,
		item_vampire_fangs = true, item_lifesteal = true,
		item_sange = true, item_soul_booster = true,
	},
	SUPPORT_AURA = {
		item_mekansm = true, item_pavise = true, item_solar_crest = true, item_vladmir = true,
		item_glimmer_cape = true, item_pipe = true, item_crimson_guard = true,
		item_holy_locket = true, item_urn_of_shadows = true, item_spirit_vessel = true,
		item_medallion_of_courage = true, item_headdress = true, item_buckler = true,
		item_ring_of_basilius = true, item_force_staff = true, item_aeon_disk = true,
		item_lotus_orb = true, item_sphere = true, item_blade_mail = true,
		item_rod_of_atos = true, item_vanguard = true, item_dc_trickster_cloak = true,
		item_guardian_greaves = true, item_ancient_janggo = true, item_shadow_amulet = true,
	},
	swap_tried = {},
	swap_disabled = false,
	swap_next = 0,
	sockets_full_sig = nil,
}

function B.veno_d5()
	local ok, active = pcall(function()
		if not (Engine.IsInGame() and Engine.GetLevelNameShort() == "camp") then return false end
		local hero = Heroes.GetLocal()
		return hero and Entities.Contains(hero) and strip_dc(NPC.GetUnitName(hero)) == "npc_dota_hero_venomancer"
			and B.match_difficulty() == 5
	end)
	return ok and active == true
end

function B.clamp(x, lo, hi)
	if x < lo then return lo end
	if x > hi then return hi end
	return x
end

function B.stats_view()
	local hero = Heroes.GetLocal()
	return hero and STATS.view(NPC.GetUnitName(hero)) or nil
end

B.SKILL_AXES_SRC = {
	summon = "arc_warden_summon gyrocopter_side hoodwink_decoy invoker_forge",
	tank = "axe_one dark_seer_aggrandize dark_seer_normal invoker_quas kunkka_admirals mars_dauntless shredder_exposure",
	hit = "kez_kazurai marci_special mirana_celestial muerta_spectral snapfire_boomstick sniper_keen ursa_maul void_spirit_intrinsic",
	speed = "lina_fiery largo_double muerta_supernatural troll_warlord_switch legion_commander_outfight",
	magic = "bex_madness bex_tendril hoodwink_hunters invoker_emp invoker_exort kunkka_tidal legion_commander_overwhelming lina_flame shredder_flamethrower shredder_twisted shredder_whirling snapfire_scatterblast techies_mutually venomancer_poison void_spirit_aether",
	run = "gyrocopter_afterburner hoodwink_mistwoods invoker_ghost invoker_wex kez_grappling sniper_concussive spirit_breaker_bull windrunner_tailwind",
	heal = "crystal_maiden_glacial dawnbreaker_break dazzle_innate largo_healing oracle_diviners oracle_rain",
	cooldown = "hoodwink_bushwack hoodwink_bushwhack invoker_ice invoker_tornado keeper_of_the_light_bright keeper_of_the_light_will kez_falcon kez_talon largo_encore largo_fight",
}
B.SKILL_AXES_DEFAULT = {
	lina_fiery = "speed", lina_light = "magic", lina_slow = "magic", legion_commander_overwhelming = "magic",
	shredder_timber = "tank", snapfire_mortimer = "magic", void_spirit_astral = "magic",
	dark_seer_vacuum = "magic", invoker_alacrity = "speed", dazzle_nothl = "heal",
	venomancer_snakekiss = "heal", bex_eldritch = "magic", axe_counter = "tank",
}
B.RELIC_ALSO = {
	autocannon = "snapfire_scatterblast", dragon_shells = "snapfire_mortimer",
	whirlwind_rig = "shredder_timber", smoldering_soul = "lina_slow",
	kraws_old_faithful = "kez_grappling", aether_echoes = "void_spirit_dissimilate",
	dancing_dragon = "lina_light", sunburst_quiver = "mirana_celestial",
	warped_saw = "shredder_twisted", pulsar_explosion = "dawnbreaker_celestial",
	frosty_locket = "crystal_maiden_glacial", aviators_radio = "gyrocopter_call",
	conifer_caltrops = "hoodwink_acorn", bandits_net = "hoodwink_acorn",
}
B.ROUTE_FITS = {
	hit = "greater_crit hydras_breath desolator monkey_king_bar satanic lesser_crit",
	speed = "power_treads treads_of_ermacor mjollnir maelstrom butterfly assault moon_shard",
	run = "yasha hurricane_pike force_staff dragon_lance sange_and_yasha dc_force_boots mjollnir",
	magic = "kaya kaya_and_sange ethereal_blade shivas_guard dc_trident veil_of_discord bloodstone",
	heal = "holy_locket guardian_greaves dc_boots_of_bearing mekansm pipe octarine_core",
	mana = "arcane_boots bloodstone kaya soul_booster octarine_core kaya_and_sange",
	tank = "vanguard blade_mail shivas_guard crimson_guard heart eternal_shroud black_king_bar",
	cooldown = "octarine_core dc_spell_prism aether_lens refresher ultimate_scepter",
	summon = "vladmir assault guardian_greaves necronomicon_4 dc_boots_of_bearing octarine_core",
}
B.ROUTE_ATTACK_ONLY = "yasha sange_and_yasha yasha_and_kaya maelstrom mjollnir lesser_crit greater_crit desolator monkey_king_bar butterfly echo_sabre harpoon basher bfury hydras_breath dc_ballista satanic armlet mask_of_madness dc_mask_of_madness"
B.ROUTE_SPELL_ONLY = "kaya kaya_and_sange yasha_and_kaya soul_booster tiara_of_selemene bloodstone octarine_core ethereal_blade veil_of_discord"
B.ORACLE_ATTACK = "yasha sange_and_yasha yasha_and_kaya maelstrom mjollnir lesser_crit greater_crit desolator monkey_king_bar butterfly echo_sabre harpoon"
B.ORACLE_CORE = "kaya_and_sange ultimate_scepter octarine_core bloodstone shivas_guard dc_spell_prism dc_timeless_relic"
B.HW_PROC = "maelstrom mjollnir desolator lesser_crit greater_crit monkey_king_bar hydras_breath daedalus javelin demon_edge mithril_hammer broadsword"
B.RECIPE_VARIANTS = {
	item_power_treads = {item_robe = {"item_boots", "item_gloves", "item_robe"}, item_boots_of_elves = {"item_boots", "item_gloves", "item_boots_of_elves"}},
	item_dc_vambrace = {item_null_talisman = {"item_null_talisman", "item_null_talisman", "item_recipe_dc_vambrace"}, item_wraith_band = {"item_wraith_band", "item_wraith_band", "item_recipe_dc_vambrace"}},
}
B.REPEAT_CRAFT = {item_bracer = true, item_null_talisman = true, item_wraith_band = true}
B.RELIC_BUILDS = {
	flux_repulsor = {"magic", "arc_warden_flux"},
	double_bubble = {"speed", "arc_warden_magnetic", "item_greater_crit", "item_hydras_breath", "item_mjollnir"},
	blastfire_wraith = {"speed", "arc_warden_spark", "item_greater_crit", "item_hydras_breath", "item_mjollnir"},
	attunement_core = {"hit", "arc_warden_tempest"},
	raging_rotor = {"mana", "axe_counter", "item_octarine_core", "item_ultimate_scepter"},
	red_mist_war_drum = {"tank", "axe_berserkers"},
	executioners_whetstone = {"cooldown", "axe_culling", "item_ristuls_devotion", "item_ultimate_scepter"},
	bloody_stew = {"heal", "axe_battle"},
	bloated_bilesac = {"summon", "bex_cosmic", "item_octarine_core", "item_ultimate_scepter", "item_wind_waker"},
	fertile_wraps = {"summon", "bex_eldritch"},
	curse_whistle = {"heal", "bex_shriek", "item_octarine_core", "item_ultimate_scepter", "item_wind_waker"},
	engorgers_orb = {"tank", "bex_howling"},
	frosty_locket = {"magic", "crystal_maiden_crystal", "item_octarine_core", "item_ultimate_scepter", "item_wind_waker"},
	miniature_igloo = {"cooldown", "crystal_maiden_frostbite", "item_octarine_core", "item_ultimate_scepter", "item_wind_waker"},
	chilling_cane = {"mana", "crystal_maiden_brilliance"},
	arctic_coat = {"cooldown", "crystal_maiden_freezing", "item_dc_spell_prism", "item_octarine_core", "item_ultimate_scepter"},
	damathryx_belt = {"heal", "dark_seer_surge"},
	quantum_knuckles = {"hit", "dark_seer_vacuum"},
	ishkafels_kaleidoscope = {"magic", "dark_seer_ion", "item_octarine_core", "item_ristuls_devotion", "item_ultimate_scepter"},
	pocket_mirror = {"summon", "dark_seer_wall", "item_octarine_core", "item_ristuls_devotion", "item_ultimate_scepter", "item_wind_waker"},
	gleaming_hammer = {"magic", "dawnbreaker_celestial"},
	sunward_armor = {"tank", "dawnbreaker_fire", "item_greater_crit", "item_ristuls_devotion", "item_watchers_gaze"},
	pulsar_explosion = {"cooldown", "dawnbreaker_solar", "item_greater_crit", "item_ristuls_devotion", "item_ultimate_scepter"},
	solar_battery = {"hit", "dawnbreaker_luminosity", "item_echo_sabre", "item_greater_crit", "item_satanic"},
	dezun_charm = {"heal", "dazzle_shadow", "item_dc_spell_prism", "item_octarine_core", "item_ultimate_scepter"},
	gravediggers_cloak = {"cooldown", "dazzle_shallow"},
	hexbloom_orchid = {"speed", "dazzle_poison", "item_dc_spell_prism", "item_octarine_core", "item_ultimate_scepter"},
	nothl_sigil = {"speed", "dazzle_nothl", "item_ultimate_scepter"},
	rocket_rig = {"magic", "gyrocopter_rocket", "item_ultimate_scepter", "item_dc_spell_prism", "item_octarine_core"},
	aviators_radio = {"cooldown", "gyrocopter_homing", "item_greater_crit", "item_hydras_breath", "item_ultimate_scepter"},
	napalm_array = {"hit", "gyrocopter_flak", "item_greater_crit", "item_hydras_breath", "item_ultimate_scepter"},
	wingmans_badge = {"summon", "gyrocopter_call", "item_dc_spell_prism", "item_greater_crit", "item_octarine_core"},
	seed_repeater = {"speed", "hoodwink_acorn", "item_greater_crit", "item_hydras_breath", "item_mjollnir"},
	bandits_net = {"cooldown", "hoodwink_bush", "item_greater_crit", "item_hydras_breath", "item_mjollnir"},
	conifer_caltrops = {"run", "hoodwink_scurry", "item_greater_crit", "item_hydras_breath", "item_mjollnir"},
	squirrel_scope = {"magic", "hoodwink_sharpshooter", "item_greater_crit", "item_hydras_breath", "item_mjollnir"},
	frostbound_compass = {"magic", "invoker_cold"},
	resounding_gong = {"cooldown", "invoker_deafening"},
	emberfall_gauntlets = {"hit", "invoker_alacrity"},
	meteoric_lodestone = {"magic", "invoker_chaos"},
	solar_mirror = {"magic", "invoker_sun"},
	celestial_saddle = {"magic", "keeper_of_the_light_illuminate"},
	sanctified_shroud = {"heal", "keeper_of_the_light_blinding"},
	prayer_beads = {"cooldown", "keeper_of_the_light_chakra"},
	wizards_staff = {"mana", "keeper_of_the_light_spirit", "item_dc_spell_prism", "item_octarine_core", "item_ultimate_scepter", "item_wind_waker"},
	adepts_talon = {"tank", "kez_shodo"},
	kraws_old_faithful = {"hit", "kez_raptor"},
	resonant_uchigatana = {"hit", "kez_echo", "item_greater_crit", "item_satanic", "item_dc_trident"},
	shadowhawks_charm = {"speed", "kez_ravens"},
	sea_legs = {"run", "kunkka_x"},
	captains_wheel = {"cooldown", "kunkka_ghostship", "item_dc_spell_prism", "item_octarine_core", "item_ristuls_devotion", "item_ultimate_scepter"},
	claddish_cutlass = {"hit", "kunkka_tidebringer", "item_greater_crit", "item_ristuls_devotion", "item_ultimate_scepter"},
	tiny_boat = {"magic", "kunkka_torrent"},
	bottomless_gullet = {"tank", "largo_catchy", "item_octarine_core"},
	frogling_flippers = {"tank", "largo_frogstomp", "item_heart", "item_kaya_and_sange"},
	swan_song_score = {"magic", "largo_croak"},
	stomping_metronome = {"mana", "largo_amphibian"},
	pyrebrand = {"tank", "legion_commander_press", "item_heart", "item_ristuls_devotion", "item_ultimate_scepter"},
	bronze_legion_emblem = {"cooldown", "legion_commander_overwhelming", "item_greater_crit", "item_ristuls_devotion", "item_satanic"},
	stonehall_gauntlet = {"speed", "legion_commander_moment", "item_greater_crit", "item_ristuls_devotion", "item_satanic"},
	commanders_warhorn = {"hit", "legion_commander_gladiators", "item_greater_crit", "item_ristuls_devotion", "item_satanic"},
	dancing_dragon = {"magic", "lina_dragon"},
	brightest_core = {"hit", "lina_light", "item_hydras_breath", "item_greater_crit"},
	smoldering_soul = {"hit", "lina_fiery", "item_greater_crit", "item_hydras_breath", "item_satanic"},
	splintered_bolt = {"magic", "lina_laguna", "item_octarine_core", "item_ultimate_scepter", "item_yasha_and_kaya"},
	porters_gauntlets = {"tank", "marci_grapple"},
	springstep_boots = {"hit", "marci_companion"},
	royal_escort_sash = {"heal", "marci_bodyguard", "item_greater_crit", "item_satanic", "item_ultimate_scepter"},
	tempest_wraps = {"speed", "marci_unleash", "item_greater_crit", "item_satanic", "item_ultimate_scepter"},
	boomstick = {"magic", "mars_spear", "item_dc_spell_prism", "item_ristuls_devotion", "item_ultimate_scepter"},
	total_rebuke = {"hit", "mars_gods", "item_dc_spell_prism", "item_ristuls_devotion", "item_ultimate_scepter"},
	legion_standard = {"tank", "mars_bulwark", "item_dc_spell_prism", "item_ristuls_devotion", "item_ultimate_scepter"},
	colosseum = {"cooldown", "mars_arena", "item_dc_spell_prism", "item_ristuls_devotion", "item_ultimate_scepter"},
	starcallers_sight = {"magic", "mirana_starfall", "item_octarine_core", "item_black_king_bar"},
	moonlit_fletching = {"cooldown", "mirana_arrow"},
	moonstrider_saddle = {"run", "mirana_leap"},
	sunburst_quiver = {"speed", "mirana_solar", "item_greater_crit", "item_hydras_breath", "item_mjollnir"},
	revenant_charm = {"magic", "muerta_the", "item_greater_crit", "item_hydras_breath", "item_mjollnir"},
	deadeye_flintlocks = {"hit", "muerta_gunslinger", "item_greater_crit", "item_hydras_breath", "item_mjollnir"},
	restless_round = {"cooldown", "muerta_dead"},
	veilwalkers_shroud = {"speed", "muerta_pierce", "item_greater_crit", "item_hydras_breath", "item_mjollnir"},
	wheel_of_fortune = {"magic", "oracle_fortunes"},
	fatespinners_threads = {"heal", "oracle_fates"},
	pyromancers_flint = {"cooldown", "oracle_purifying"},
	false_prophets_manuscripts = {"heal", "oracle_false", "item_dc_spell_prism", "item_octarine_core", "item_wind_waker"},
	warped_saw = {"mana", "shredder_chakram", "item_kaya_and_sange", "item_octarine_core", "item_ultimate_scepter", "item_wind_waker"},
	barbed_plate = {"tank", "shredder_reactive", "item_kaya_and_sange", "item_ultimate_scepter"},
	whirlwind_rig = {"magic", "shredder_whirling"},
	lifeline_chain = {"tank", "shredder_timber", "item_kaya_and_sange", "item_octarine_core", "item_ultimate_scepter"},
	spread_shooter = {"hit", "snapfire_lil", "item_dc_ballista", "item_greater_crit", "item_satanic"},
	sugarsnaps = {"heal", "snapfire_firesnap"},
	autocannon = {"magic", "snapfire_mortimer", "item_octarine_core", "item_dc_spell_prism"},
	dragon_shells = {"magic", "snapfire_scatterblast", "item_octarine_core", "item_kaya_and_sange"},
	drum_magazine = {"speed", "sniper_take", "item_greater_crit", "item_hydras_breath", "item_satanic"},
	sawed_off_barrel = {"hit", "sniper_headshot"},
	training_scope = {"cooldown", "sniper_assassinate", "item_greater_crit", "item_hydras_breath", "item_satanic"},
	flak_bombs = {"magic", "sniper_shrapnel", "item_mjollnir", "item_greater_crit"},
	frenzied_whistle = {"run", "spirit_breaker_charge", "item_octarine_core", "item_dc_trident", "item_ultimate_scepter"},
	imperators_regalia = {"run", "spirit_breaker_bulldoze", "item_octarine_core", "item_dc_trident", "item_ultimate_scepter"},
	heavy_dice = {"speed", "spirit_breaker_greater", "item_octarine_core", "item_dc_trident", "item_ultimate_scepter"},
	planeshifting_gauntlets = {"cooldown", "spirit_breaker_nether"},
	medic_spring = {"heal", "techies_suicide"},
	spare_coil = {"tank", "techies_reactive"},
	cluster_charge = {"magic", "techies_sticky"},
	bombastic_ordnance = {"mana", "techies_land", "item_dc_spell_prism", "item_octarine_core", "item_ultimate_scepter"},
	trick_hatchets = {"hit", "troll_warlord_berserkers"},
	berserkers_kit = {"cooldown", "troll_warlord_whirling", "item_dc_spell_prism", "item_ristuls_devotion", "item_ultimate_scepter"},
	rage_band = {"speed", "troll_warlord_fervor", "item_greater_crit", "item_satanic", "item_watchers_gaze"},
	hypnotic_salts = {"hit", "troll_warlord_battle", "item_greater_crit", "item_satanic", "item_watchers_gaze"},
	rampage_paws = {"tank", "ursa_enrage", "item_greater_crit", "item_satanic", "item_ultimate_scepter"},
	bear_scouts_sash = {"speed", "ursa_fury", "item_bfury", "item_greater_crit", "item_satanic", "item_ultimate_scepter"},
	dirty_claws = {"hit", "ursa_earthshock"},
	sharp_shredders = {"hit", "ursa_overpower"},
	miasma_fang = {"magic", "venomancer_venomous", "item_octarine_core", "item_ultimate_scepter", "item_wind_waker"},
	serpent_locket = {"speed", "venomancer_snakekiss", "item_octarine_core", "item_ultimate_scepter", "item_wind_waker"},
	nesting_urn = {"summon", "venomancer_plague", "item_octarine_core", "item_ultimate_scepter", "item_wind_waker"},
	spiteblood_gland = {"cooldown", "venomancer_noxious", "item_dc_spell_prism", "item_octarine_core", "item_ultimate_scepter"},
	dimensional_blade = {"hit", "void_spirit_astral", "item_greater_crit", "item_octarine_core", "item_dc_trident", "item_ultimate_scepter"},
	rift_aid_kit = {"heal", "void_spirit_dissimilate"},
	reverberating_gloves = {"speed", "void_spirit_resonant", "item_greater_crit", "item_dc_trident", "item_ultimate_scepter"},
	aether_echoes = {"magic", "void_spirit_astral", "item_dc_spell_prism", "item_octarine_core", "item_ultimate_scepter"},
	sunbreeze_twine = {"cooldown", "windrunner_shackleshot"},
	behemoths_sinew = {"magic", "windrunner_powershot", "item_greater_crit", "item_hydras_breath", "item_satanic"},
	bladed_fletchettes = {"run", "windrunner_windrun", "item_greater_crit", "item_hydras_breath", "item_satanic"},
	scattering_prism = {"hit", "windrunner_focusfire", "item_greater_crit", "item_hydras_breath", "item_satanic"},
	admirals_cutlass = {"hit"},
	aggrons_lucky_tibia = {"cooldown"},
	arcane_bolt = {"magic"},
	berserkers_blood = {"speed"},
	blade_dance = {"hit"},
	bone_guard = {"summon"},
	bristleback = {"tank"},
	caustic_finale = {"magic"},
	chaotic_sacrifice = {"summon"},
	clasureme_cloak = {"tank"},
	counter_helix = {"tank"},
	curiosity = {"mana"},
	dark_rift_scythe = {"cooldown"},
	death_ward = {"cooldown"},
	deploy_turrets = {"cooldown"},
	eldwurms_heart = {"tank"},
	fatal_bonds = {"magic"},
	fire_remnant = {"run"},
	froglings = {"cooldown"},
	frostbite_skull = {"magic"},
	gatling_core = {"speed"},
	goblins_greed = {"neutral"},
	gorgons_gem = {"mana"},
	gummy_vitamin = {"neutral"},
	healing_hammer = {"speed"},
	healing_ward = {"heal"},
	holy_persuasion = {"summon"},
	jaw_of_the_vile = {"hit"},
	juxtapose = {"speed"},
	kazurai_katana = {"hit"},
	kraken_shell = {"tank"},
	lightning_hands = {"speed"},
	mark = {"hit"},
	monkeys_paw = {"neutral"},
	moon_glaive = {"hit"},
	nishai_totem = {"cooldown"},
	old_pebble = {"tank"},
	overload = {"speed"},
	oyo_malt_draught = {"neutral"},
	proximity_mine = {"run"},
	purification = {"heal"},
	riftshadow_crystal = {"neutral"},
	runic_infusion = {"neutral"},
	shadow_wave = {"heal"},
	shopkeepers_favor = {"neutral"},
	shukuchi = {"run"},
	side_gunner = {"hit"},
	spectral_prowlers = {"hit"},
	stormcrafters_armor = {"tank"},
	strygwyrs_tooth = {"speed"},
	sun_beam = {"cooldown"},
	supernova = {"tank"},
	tag_team = {"speed"},
	tailwind = {"speed"},
	tether = {"heal"},
	trample_hooves = {"run"},
	unicycle = {"neutral"},
	veil_of_avernus = {"tank"},
	whirling_death = {"magic"},
	wild_raptors = {"summon"},
	wisp_spirits = {"magic"},
}
B.HERO_ROUTES_SRC = {
	arc_warden = {72, "greater_crit mjollnir", "hydras_breath butterfly", "octarine_core ultimate_scepter", "hurricane_pike"},
	axe = {32, "ultimate_scepter shivas_guard", "assault blade_mail", "octarine_core kaya_and_sange", "heart"},
	bex = {14, "ultimate_scepter octarine_core", "ristuls_devotion guardian_greaves", "bloodstone dc_spell_prism", "shivas_guard"},
	crystal_maiden = {13, "ultimate_scepter octarine_core", "guardian_greaves kaya_and_sange", "dc_spell_prism bloodstone", "black_king_bar"},
	dark_seer = {22, "ultimate_scepter shivas_guard", "assault mjollnir", "octarine_core bloodstone", "kaya_and_sange"},
	dawnbreaker = {60, "ultimate_scepter assault", "greater_crit echo_sabre", "octarine_core shivas_guard", "heart"},
	dazzle = {19, "guardian_greaves octarine_core", "mjollnir hurricane_pike", "ultimate_scepter dc_spell_prism", "shivas_guard"},
	gyrocopter = {71, "ultimate_scepter greater_crit", "hydras_breath mjollnir", "octarine_core dc_spell_prism", "satanic"},
	hoodwink = {71, "greater_crit mjollnir", "hydras_breath butterfly", "octarine_core ultimate_scepter", "hurricane_pike"},
	invoker = {23, "ultimate_scepter octarine_core", "mjollnir greater_crit", "dc_spell_prism kaya_and_sange", "shivas_guard"},
	keeper_of_the_light = {12, "octarine_core ultimate_scepter", "guardian_greaves dc_boots_of_bearing", "dc_spell_prism kaya_and_sange", "shivas_guard"},
	kez = {82, "greater_crit ultimate_scepter", "satanic butterfly", "assault sange_and_yasha", "black_king_bar"},
	kunkka = {57, "ultimate_scepter greater_crit", "assault echo_sabre", "octarine_core dc_spell_prism", "shivas_guard"},
	largo = {10, "guardian_greaves kaya_and_sange", "heart shivas_guard", "octarine_core ultimate_scepter", "heart"},
	legion_commander = {77, "assault greater_crit", "satanic echo_sabre", "ultimate_scepter ristuls_devotion", "black_king_bar"},
	lina = {57, "ultimate_scepter yasha_and_kaya", "greater_crit hydras_breath", "octarine_core dc_spell_prism", "black_king_bar"},
	marci = {78, "ultimate_scepter greater_crit", "satanic basher", "assault echo_sabre", "black_king_bar"},
	mars = {55, "ultimate_scepter assault", "greater_crit echo_sabre", "octarine_core dc_spell_prism", "shivas_guard"},
	mirana = {64, "ultimate_scepter mjollnir", "greater_crit hydras_breath", "octarine_core dc_spell_prism", "hurricane_pike"},
	muerta = {68, "greater_crit mjollnir", "hydras_breath butterfly", "octarine_core yasha_and_kaya", "black_king_bar"},
	oracle = {10, "ultimate_scepter octarine_core", "guardian_greaves kaya_and_sange", "dc_spell_prism bloodstone", "shivas_guard"},
	shredder = {12, "kaya_and_sange ultimate_scepter", "shivas_guard guardian_greaves", "bloodstone octarine_core", "eternal_shroud"},
	snapfire = {59, "greater_crit ultimate_scepter", "hydras_breath mjollnir", "octarine_core dc_spell_prism", "hurricane_pike"},
	sniper = {85, "greater_crit hydras_breath", "mjollnir butterfly", "dc_ballista ultimate_scepter", "hurricane_pike"},
	spirit_breaker = {49, "ultimate_scepter sange_and_yasha", "assault berserkers_sabatons", "octarine_core dc_spell_prism", "shivas_guard"},
	techies = {12, "ultimate_scepter octarine_core", "kaya_and_sange shivas_guard", "dc_spell_prism bloodstone", "black_king_bar"},
	troll_warlord = {84, "greater_crit satanic", "mjollnir butterfly", "ultimate_scepter sange_and_yasha", "black_king_bar"},
	ursa = {84, "greater_crit satanic", "assault basher", "ultimate_scepter sange_and_yasha", "black_king_bar"},
	venomancer = {19, "octarine_core ultimate_scepter", "ristuls_devotion dc_boots_of_bearing", "bloodstone dc_spell_prism", "shivas_guard"},
	void_spirit = {43, "ultimate_scepter octarine_core", "greater_crit echo_sabre", "kaya_and_sange dc_spell_prism", "shivas_guard"},
	windrunner = {72, "mjollnir greater_crit", "hydras_breath monkey_king_bar", "ultimate_scepter octarine_core", "hurricane_pike"},
}

function B.word_set(text)
	B._word_sets = B._word_sets or {}
	local set = B._word_sets[text]
	if not set then
		set = {}
		for w in text:gmatch("%S+") do set["item_" .. w] = true end
		B._word_sets[text] = set
	end
	return set
end

function B.skill_axes()
	if B._skill_axes then return B._skill_axes end
	local t = {}
	for kind, list in pairs(B.SKILL_AXES_SRC) do
		for prefix in list:gmatch("%S+") do t[prefix] = kind end
	end
	for _, rule in pairs(B.RELIC_BUILDS) do
		local prefix = rule[2]
		if prefix then
			local prior = t[prefix]
			t[prefix] = prior and prior ~= rule[1] and "cooldown" or rule[1]
		end
	end
	for id, kind in pairs(B.SKILL_AXES_DEFAULT) do t[id] = kind end
	B._skill_axes = t
	return t
end

function B.hero_route(hk)
	B._hero_routes = B._hero_routes or {}
	local r = B._hero_routes[hk]
	if r == nil then
		local s = B.HERO_ROUTES_SRC[hk]
		local function gear(text)
			local out = {}
			for w in text:gmatch("%S+") do out[#out + 1] = "item_" .. w end
			return out
		end
		r = s and {weight = s[1] / 100, core = gear(s[2]), attack = gear(s[3]), spell = gear(s[4]), defense = "item_" .. s[5]} or false
		B._hero_routes[hk] = r
	end
	return r or nil
end

function B.affix_axis(id)
	if id:find("attack_speed") or id:find("chance") then return "speed" end
	if id:find("attack") or id:find("crit") or id:find("agi") then return "hit" end
	if id:find("health") or id:find("armor") or id:find("resist") or id:find("strength") then return "tank" end
	if id:find("heal") or id:find("barrier") then return "heal" end
	if id:find("cooldown") or id:find("charge") or id:find("duration") then return "cooldown" end
	if id:find("mana") or id:find("intellect") then return "mana" end
	if id:find("move") or id:find("speed") then return "run" end
	if id:find("spell") or id:find("radius") or id:find("magic") then return "magic" end
end

function B.adaptive_on()
	return ui.adaptive ~= nil and ui.adaptive:Get() == true
end

function B.item_rules_on()
	return ui.item_rules == nil or ui.item_rules:Get() == true
end

function B.kunkka_sabre()
	return ui.kunkka_sabre ~= nil and ui.kunkka_sabre:Get() == true and strip_dc(hero_key()) == "kunkka"
end

function B.prefix_match(id, prefix)
	return id == prefix or id:sub(1, #prefix + 1) == prefix .. "_"
end

function B.owned_affixes(hero)
	local now = os.clock()
	local c = B._aff_c
	if c and c.hero == hero and now < c.expires then return c.list end
	local list = {}
	local ok, all = pcall(Abilities.GetAll)
	for _, ab in ipairs(ok and type(all) == "table" and all or {}) do
		local short = (Entities.Contains(ab) and Ability.GetName(ab) or ""):lower():match("^item_dark_carnival_affix_(.+)$")
		local ow = short and Entity.GetOwner(ab)
		if ow and (ow == hero or (Entities.Contains(ow) and Entity.GetOwner(ow) == hero)) then list[#list + 1] = short end
	end
	B._aff_c = {hero = hero, expires = now + 3, list = list}
	return list
end

function B.learned_spells(hero)
	local out = {}
	for i = 0, 11 do
		local ab = NPC.GetAbilityByIndex(hero, i)
		local lvl = ab and Entities.Contains(ab) and Ability.GetLevel(ab) or 0
		if lvl > 0 and not Ability.IsHidden(ab) then
			out[#out + 1] = {name = strip_dc(Ability.GetName(ab) or ""), level = lvl}
		end
	end
	return out
end

function B.pick_meta(routes, hk, hero, prev)
	local pool = {}
	for _, r in ipairs(routes) do
		if (r.n or 0) >= 200 then pool[#pool + 1] = r end
	end
	if not pool[1] then pool = routes end
	if hk == "kunkka" and B.kunkka_sabre() then
		for _, r in ipairs(pool) do
			if r.skill == "kunkka_tidebringer" then return r end
		end
	end
	local held, shorts, learned = B.held_relics(), B.owned_affixes(hero), B.learned_spells(hero)
	local invested = 0
	if prev and prev.route then
		local want = {["item_" .. tostring(prev.route.boots)] = true}
		for _, n in ipairs(prev.route.core or {}) do want["item_" .. n] = true end
		for slot = 0, 8 do
			local it = NPC.GetItemByIndex(hero, slot)
			local nm = it and Ability.GetName(it)
			if nm and want[nm] then invested = invested + B.item_cost(nm, 0) end
		end
	end
	local best, score
	for _, r in ipairs(pool) do
		local n = r.n or 0
		local value = (r == routes[1] and 1.25 or 0) + B.clamp(r.d or 0, -5, 5) * 0.12 * n / (n + 400)
		for j, id in ipairs(r.souv or {}) do
			if held[id] then value = value + (j == 1 and 3.5 or 0.9 / j) end
		end
		local aff = 0
		for _, sh in ipairs(shorts) do
			if B.prefix_match(sh, r.skill) then aff = aff + 1 end
		end
		value = value + math.min(aff, 4) * 1.12
		for _, ab in ipairs(learned) do
			if B.prefix_match(ab.name, r.skill) then value = value + math.min(ab.level or 0, 4) * 0.07 end
		end
		if prev and prev.route == r and invested > 0 then value = value + math.min(1.05, invested / 5000) end
		if not score or value > score then best, score = r, value end
	end
	return best
end

function B.build_bias()
	if not B.adaptive_on() then return nil end
	local hero = Heroes.GetLocal()
	if not (hero and Entities.Contains(hero)) then return nil end
	local now = os.clock()
	local c = B._bias_c
	if c and c.ent == hero and now < c.expires then return c.bias end
	local hk = strip_dc(hero_key())
	local axes = B.skill_axes()
	local out = {weights = {}, linked = {}, effects = {}, ties = {}, hero = hk, held = B.held_relics()}
	local lean = 0
	local function signal(kind, w, personal)
		if not kind or kind == "neutral" then return end
		out.weights[kind] = (out.weights[kind] or 0) + w
		local amt = personal and w or w * 0.25
		if kind == "hit" or kind == "speed" then
			lean = lean + amt
		elseif kind == "magic" or kind == "mana" or kind == "heal" or kind == "cooldown" or kind == "summon" then
			lean = lean - amt
		end
	end
	local function link(prefix, kind)
		if not prefix then return end
		out.linked[prefix] = true
		out.effects[prefix] = out.effects[prefix] or {}
		out.effects[prefix][kind] = true
	end
	local function family(id)
		local tok = id:match("^" .. hk .. "_(%w+)")
		return tok and (hk .. "_" .. tok)
	end
	local sources = {}
	for key in pairs(out.held) do
		if B.RELIC_BUILDS[key] then sources[#sources + 1] = key end
	end
	table.sort(sources)
	for _, key in ipairs(sources) do
		local r = B.RELIC_BUILDS[key]
		signal(r[1], 1, r[2])
		link(r[2], r[1])
		link(B.RELIC_ALSO[key], r[1])
		for i = 3, #r do out.ties[r[i]] = (out.ties[r[i]] or 0) + 1 end
	end
	for _, id in ipairs(B.owned_affixes(hero)) do
		local linked
		for key in pairs(out.held) do
			if id:find("relic_" .. key .. "_", 1, true) == 1 then linked = key break end
		end
		if linked then
			local r = B.RELIC_BUILDS[linked]
			if r then signal(r[1], 0.65, r[2]) end
		else
			local prefix = family(id)
			local effect = prefix and out.effects[prefix]
			if hk == "hoodwink" and prefix and prefix:find("^hoodwink_bush") then effect = out.effects.hoodwink_bush end
			if effect then
				local n = 0
				for _ in pairs(effect) do n = n + 1 end
				for kind in pairs(effect) do signal(kind, 0.55 / n, true) end
			elseif prefix then
				signal(axes[prefix] or B.affix_axis(id), 0.32, true)
			elseif id == "support_ability_hoodwink_acorn_shot" and hk == "hoodwink" then
				signal("hit", 0.32, true)
			elseif id:find("^event_npc_tonko_") or id == "event_npc_zappy_spell_amp" then
				signal(id:find("cooldown") and "cooldown" or "magic", 0.32, false)
			end
			if id:find("^mirana_leap_") then signal("speed", 0.45, true) end
		end
	end
	for _, spell in ipairs(B.learned_spells(hero)) do
		local prefix = family(spell.name)
		local kind = prefix and axes[prefix]
		if kind then signal(kind, 0.055 * math.min(4, spell.level), true) end
	end
	if out.held.conifer_caltrops then signal("hit", 1.3, true) end
	local rule = B.hero_route(hk)
	if rule then
		local base, h = rule.weight, out.held
		local hybrid = (base >= 0.40 and base <= 0.75) or h.quantum_knuckles or h.emberfall_gauntlets or h.hexbloom_orchid or h.nothl_sigil
		local low = base >= 0.76 and 0.66 or hybrid and 0.22 or 0.08
		local high = hybrid and 0.88 or base >= 0.76 and 0.92 or 0.39
		local weight = (hybrid and base < 0.40) and 0.44 or base
		out.attack = B.clamp(weight + B.clamp(lean, -2, 2) * 0.18, low, high)
		out.caster = base < 0.30 and not hybrid
		out.focus = out.attack >= 0.54 and "attack" or "spell"
	end
	B._bias_c = {ent = hero, expires = now + 2, bias = out}
	return out
end

function B.hw_mult(name, mult, a)
	if a.hero ~= "hoodwink" or mult < 0.75 then return mult end
	local proc = B.word_set(B.HW_PROC)[name]
	if a.held.conifer_caltrops then
		if proc then return mult * 1.38 end
		if name == "item_yasha" or name == "item_butterfly" or name == "item_treads_of_ermacor" then return mult * 1.18 end
		if name == "item_aether_lens" or name == "item_kaya" or name == "item_octarine_core" then return mult * 0.72 end
	elseif a.held.seed_repeater and (proc or name == "item_butterfly" or name == "item_hyperstone") then
		return mult * 1.24
	end
	return mult
end

function B.hw_affix(key, a)
	if a.hero ~= "hoodwink" then return 1 end
	local h = a.held
	if key:find("scurry", 1, true) or key:find("conifer_caltrops", 1, true) then return h.conifer_caltrops and 1.55 or 1 end
	if key:find("acorn_shot", 1, true) or key:find("seed_repeater", 1, true) then return (h.conifer_caltrops or h.seed_repeater) and 1.4 or 1 end
	if key:find("bushw", 1, true) or key:find("bandits_net", 1, true) then return h.bandits_net and 1.45 or 1 end
	if key:find("sharpshooter", 1, true) or key:find("squirrel_scope", 1, true) then return h.squirrel_scope and 1.45 or 1 end
	return 1
end

function B.route_mult(name, mult, tag, prof, counts)
	if not name or mult <= 0 then return mult, tag end
	local hk = strip_dc(hero_key())
	if hk == "oracle" then
		if B.adaptive_on() and B.word_set(B.ORACLE_ATTACK)[name] and not B.plan_index(name) then return 0, "oracle_attack" end
		if B.item_rules_on() and B.word_set(B.ORACLE_CORE)[name] and mult >= 0.75 and not tag:find("^trap") then mult = math.max(mult, 1.10) end
	elseif hk == "kunkka" and B.kunkka_sabre() then
		if name == "item_harpoon" or name == "item_dragon_lance" then return 0, "keep_sabre" end
		if name == "item_echo_sabre" then mult, tag = math.max(mult, 1.30), "sabre" end
	end
	if mult < 0.75 or not B.adaptive_on() then return mult, tag end
	local a = B.build_bias()
	if not a then return mult, tag end
	local edge, listed, focus = 0, false, nil
	local rule = B.hero_route(a.hero)
	local attack_only = B.word_set(B.ROUTE_ATTACK_ONLY)
	if rule and a.attack then
		local attack = a.attack
		local meta = B.bp_plan() and B.bp_cache and B.bp_cache.route
		if meta and a.hero == "kunkka" then
			if meta.skill == "kunkka_tidebringer" then
				attack = math.max(attack, 0.60)
			elseif attack <= 0.65 then
				attack = math.min(attack, 0.48)
			end
		end
		focus = attack >= 0.54 and "attack" or "spell"
		local function prefer(id, value)
			if id == name then edge, listed = edge + value, true end
		end
		for i, id in ipairs(rule.core) do
			if not (attack < 0.5 and attack_only[id] and rule.weight >= 0.40) then prefer(id, 0.24 - 0.03 * i) end
		end
		for i, id in ipairs(rule[focus]) do prefer(id, 0.25 - 0.04 * i) end
		local held, w = a.held, a.weights
		if a.caster and (w.heal or 0) > 0 then prefer("item_guardian_greaves", 0.18) end
		if (w.summon or 0) > 0 and a.hero == "bex" then prefer("item_ristuls_devotion", 0.19) end
		if held.frogling_flippers or held.pyrebrand then prefer("item_heart", 0.24) end
		if held.raging_rotor then prefer("item_octarine_core", 0.23) end
		if held.frosty_locket then prefer("item_dc_spell_prism", 0.20) end
		if held.frenzied_whistle or held.imperators_regalia then prefer("item_berserkers_sabatons", 0.23) end
		if held.conifer_caltrops then prefer("item_treads_of_ermacor", 0.20) end
		if held.flak_bombs then prefer("item_mjollnir", 0.22) end
		if held.moonstrider_saddle then prefer("item_mjollnir", 0.18) end
	end
	for kind, n in pairs(a.weights) do
		local fit = B.ROUTE_FITS[kind]
		if fit and B.word_set(fit)[name] then edge = edge + 0.11 * math.min(2, n) end
	end
	edge = edge + 0.055 * math.min(2, a.ties[name] or 0)
	if focus and not listed and not B.plan_index(name)
		and ((focus == "spell" and attack_only[name]) or (focus == "attack" and B.word_set(B.ROUTE_SPELL_ONLY)[name])) then
		edge = math.min(0, edge) - 0.09
	end
	mult = mult * (1 + B.clamp(edge, -0.09, 0.30))
	if edge >= 0.05 then
		tag = tag .. "+route"
	elseif edge < 0 then
		tag = tag .. "-route"
	end
	return B.hw_mult(name, mult, a), tag
end

function B.affix_fit(aug)
	local key = ((B.affix_name(aug) or aug.ability or ""):lower():gsub("^item_dark_carnival_affix_", ""))
	local gain, mul = 0, 1
	local a = B.build_bias()
	if a then
		local tok = key:match("^" .. a.hero .. "_(%w+)")
		local kind = tok and B.skill_axes()[a.hero .. "_" .. tok]
		if kind then
			local attack = kind == "hit" or kind == "speed"
			if (attack and a.focus == "attack") or (not attack and a.focus == "spell") then gain = 0.08 end
		end
		for prefix in pairs(a.linked) do
			if key:sub(1, #prefix) == prefix then gain = 0.28 break end
		end
		if a.hero == "mirana" then
			if key:find("^mirana_leap_") then gain = gain + 0.12 end
			if key:find("^mirana_celestial_") and a.held.sunburst_quiver then gain = 0.28 end
		end
		for relic in pairs(a.held) do
			if key:find("relic_" .. relic .. "_", 1, true) == 1 then gain = 0.33 break end
		end
		mul = B.hw_affix(key, a)
	end
	local route = B.bp_plan() and B.bp_cache and B.bp_cache.route
	if route and B.prefix_match(key, route.skill) then
		local n = route.n or 0
		local conf = route.d and 0.65 + 0.35 * n / (n + 500) or 0.55
		gain = math.max(gain, 0.22 * conf) + 0.06 * conf
	end
	return (1 + gain) * mul
end

function B.repeat_part(name, counts)
	if not B.REPEAT_CRAFT[name] or B.same_count(counts, name) ~= 1 or B.same_count(counts, "item_dc_vambrace") > 0 then return false end
	return B.plan_index("item_dc_vambrace") ~= nil or B.target_relic_part(name, counts) == "item_dc_vambrace"
end

function B.bp_plan()
	if not (ui.bp_src and ui.bp_src:Get() == 1) then return nil end
	local hero = Heroes.GetLocal()
	if not hero then return nil end
	local c = B.bp_cache
	local now = os.clock()
	if c and c.hero == hero and (c.locked or now < c.retry) then return c.plan end
	local hk = hero_key()
	local routes = BP and BP.heroes and BP.heroes[hk]
	if not (routes and routes[1]) then
		B.bp_cache = {hero = hero, locked = true}
		return nil
	end
	local pick = B.pick_meta(routes, hk, hero, c and c.hero == hero and c or nil)
	local tries = (c and c.hero == hero and c.tries or 0) + 1
	local locked = false
	for _, sh in ipairs(B.owned_affixes(hero)) do
		if B.prefix_match(sh, pick.skill) then locked = true break end
	end
	if not locked then
		local want, spent = {}, 0
		for _, n in ipairs(pick.core or {}) do want["item_" .. n] = true end
		for slot = 0, 8 do
			local it = NPC.GetItemByIndex(hero, slot)
			local nm = it and Ability.GetName(it)
			if nm and want[nm] then spent = spent + B.item_cost(nm, 0) end
		end
		locked = spent >= 2500
	end
	if c and c.hero == hero and c.route == pick then
		c.tries, c.retry, c.locked = tries, now + 3, locked
	else
		local base = HERO_PLAN[hk] or {}
		local items, seen, souv = {}, {}, {}
		local function add(n)
			local id = type(n) == "string" and ("item_" .. n) or nil
			if id and ITEM_DATA[id] and not seen[id] then
				seen[id] = true
				items[#items + 1] = id
			end
		end
		add(pick.boots)
		for _, n in ipairs(pick.open or {}) do
			if not B.is_raw_component("item_" .. n) then add(n) end
		end
		for _, n in ipairs(pick.core or {}) do add(n) end
		for i, n in ipairs(pick.souv or {}) do souv[n] = souv[n] or i end
		c = {hero = hero, route = pick, tries = tries, retry = now + 3, locked = locked, souv = souv,
			plan = #items > 0 and {items = items, abilities = base.abilities or {}, attacker = base.attacker} or nil}
		B.bp_cache = c
	end
	if not c.logged then
		c.logged = true
		Log.Write(string.format("[Build] Battlepass route %s n=%d", tostring(pick.skill), pick.n or 0))
	end
	return c.plan
end

function B.bp_souv(relic)
	return relic and B.bp_plan() and B.bp_cache.souv[relic] or nil
end

function B.item_cost(name, fallback)
	local d = name and ITEM_DATA[name]
	if not d then return fallback or 0 end
	if d.c and d.c > 0 then return d.c end
	local sum = 0
	for _, p in ipairs(d.parts or {}) do
		local pd = ITEM_DATA[p]
		if pd and pd.c and pd.c > 0 then sum = sum + pd.c end
	end
	return sum > 0 and sum or (fallback or 0)
end

B.SEMI_COMPONENTS = {
	item_soul_booster = true, item_pers = true, item_oblivion_staff = true,
	item_cornucopia = true, item_headdress = true, item_buckler = true,
	item_ring_of_basilius = true, item_voodoo_mask = true, item_pavise = true,
}

B.KEY_RAW_COMPONENTS = {
	item_point_booster = true, item_vitality_booster = true, item_energy_booster = true,
	item_tiara_of_selemene = true, item_relic = true, item_mystic_staff = true,
	item_reaver = true, item_eagle = true, item_hyperstone = true,
	item_platemail = true, item_talisman_of_evasion = true, item_demon_edge = true,
	item_mithril_hammer = true, item_ultimate_orb = true, item_lifesteal = true,
	item_ogre_axe = true, item_blade_of_alacrity = true, item_staff_of_wizardry = true,
	item_diadem = true, item_claymore = true, item_broadsword = true,
	item_javelin = true, item_blitz_knuckles = true, item_helm_of_iron_will = true,
}

function B.is_raw_component(name)
	local d = name and ITEM_DATA[name]
	if not d then return false end
	return (not d.parts or #d.parts == 0) and not B.STANDALONE_NO_PARTS[name] and not d.boots
end

function B.is_semi_component(name)
	return B.is_raw_component(name) or (name ~= nil and B.SEMI_COMPONENTS[name] == true)
end

B.SAME_NORM = {}
function B.norm_item(n)
	local r = B.SAME_NORM[n]
	if not r then
		r = n:gsub("^item_dc_", "item_")
		B.SAME_NORM[n] = r
	end
	return r
end

function B.same_item(a, b)
	if not a or not b then return false end
	if a == b then return true end
	return B.norm_item(a) == B.norm_item(b)
end

function B.same_count(counts, name)
	if not (counts and name) then return 0 end
	local n = counts[name] or 0
	if n > 0 or type(name) ~= "string" then return n end
	local base = B.norm_item(name)
	n = counts[base] or 0
	if n > 0 then return n end
	n = counts[(base:gsub("^item_", "item_dc_", 1))] or 0
	return n > 0 and n or 0
end

function B.is_part_of(part, parent, depth)
	depth = depth or 1
	if depth > 4 or not (part and parent) then return false, nil end
	local d = ITEM_DATA[parent]
	if not (d and d.parts) then return false, nil end
	for _, p in ipairs(d.parts) do
		if B.same_item(p, part) then return true, depth end
	end
	for key, row in pairs(B.RECIPE_VARIANTS[parent] or {}) do
		if B.count_owned(key) > 0 then
			for _, p in ipairs(row) do
				if B.same_item(p, part) then return true, depth end
			end
		end
	end
	if depth < 4 then
		for _, p in ipairs(d.parts) do
			if not p:find("^item_recipe_") then
				local ok, found_d = B.is_part_of(part, p, depth + 1)
				if ok then return true, found_d end
			end
		end
	end
	return false, nil
end

B.DUAL_SWORDS = {item_yasha_and_kaya = true, item_kaya_and_sange = true, item_sange_and_yasha = true}
B.DISASM_FOR = {item_dc_trident = B.DUAL_SWORDS, item_satanic = {item_mask_of_madness = "item_lifesteal"}}

function B.part_wanted(name)
	for _, id in ipairs(plan().items or {}) do
		if B.same_item(id, name) then return true end
		for _, p in ipairs(id and ITEM_DATA[id] and ITEM_DATA[id].parts or {}) do
			if p == name then return true end
		end
	end
	return false
end

function B.plan_index(name)
	local list = plan().items or {}
	for i, it in ipairs(list) do
		if B.same_item(it, name) then return i end
	end
	return nil
end

function B.alias_lookup(rows, name)
	if not (rows and name) then return nil end
	local hit = rows[name]
	if hit ~= nil or type(name) ~= "string" then return hit end
	local base = B.norm_item(name)
	hit = rows[base]
	if hit ~= nil then return hit end
	return rows[(base:gsub("^item_", "item_dc_", 1))]
end

function B.path_step(v, name)
	return B.alias_lookup(v and v.path, name)
end

function B.smart_step(v, name)
	return B.alias_lookup(v and v.smart_core, name)
end

function B.item_stat(v, name)
	return B.alias_lookup(v and v.items, name)
end

function B.best_t3_boot_wr(v)
	if not (v and v.items) then return nil, nil end
	local games = (v.data and v.data.games) or 0
	local bwr = (v.data and v.data.wr) or 0.5
	local min_n = math.max(25, math.floor(games * 0.05))
	local best_sc, best_wr, best_nm = nil, nil, nil
	for nm, it in pairs(v.items) do
		local id = ITEM_DATA[nm]
		local n = it.n or 0
		local rate = it.rate or 0
		if id and id.boots and B.item_cost(nm, 0) >= 2400 and n >= min_n and rate >= 0.08 and it.wr then
			local post_wr = (it.wr * n + bwr * 80.0) / (n + 80.0)
			local pr = math.min(rate, 0.60) / 0.60
			local wr_norm = math.max(-1, math.min(1, (post_wr - 0.5) / 0.20))
			local sc = wr_norm * 0.60 + pr * 0.40
			if (not best_sc) or sc > best_sc then
				best_sc, best_wr, best_nm = sc, post_wr, nm
			end
		end
	end
	return best_wr, best_nm
end

function B.core_part_of(name, v, counts)
	local best_parent, best_share, best_depth, best_boot = nil, 0, 99, false
	local owned_boot_name, owned_boot_c = nil, 0
	for on, cnt in pairs(counts or {}) do
		if cnt > 0 then
			local od = ITEM_DATA[on]
			if od and od.boots then
				local oc = B.item_cost(on, 0)
				if oc > owned_boot_c then owned_boot_name, owned_boot_c = on, oc end
			end
		end
	end
	local function consider(cname, sh)
		if B.same_count(counts, cname) > 0 or B.dazzle_crit(cname) then return end
		if B.DUAL_SWORDS[cname] and B.eats_reserved(cname, v) then return end
		local ok, depth = B.is_part_of(name, cname, 1)
		if not ok then return end
		local cd = ITEM_DATA[cname]
		local is_boot = cd and cd.boots == true or false
		if is_boot and owned_boot_c >= 900 and owned_boot_name and not B.is_part_of(owned_boot_name, cname, 1) then
			return
		end
		local eff = sh * (depth == 1 and 1.0 or (depth == 2 and 0.62 or 0.40)) + (is_boot and 0.08 or 0)
		local cur_eff = best_share * (best_depth == 1 and 1.0 or (best_depth == 2 and 0.62 or 0.40)) + (best_boot and 0.08 or 0)
		if not best_parent or eff > cur_eff then
			best_parent, best_share, best_depth, best_boot = cname, sh, depth, is_boot
		end
	end
	local has_brain = v and v.data and (v.data.games or 0) >= 20
	local bwr = (v and v.data and v.data.wr) or 0.5
	if v and v.path then
		for cname, step in pairs(v.path) do
			consider(cname, step.share or 0.35)
		end
	end
	if v and v.smart_core then
		for cname, sc in pairs(v.smart_core) do
			if (sc.rank or 99) <= 9 and (sc.rate or 0) >= 0.08 and B.item_cost(cname, 0) >= 2200 then
				local supp_skip = B.SUPPORT_AURA[cname]
					and not (v.path and B.path_step(v, cname))
					and not ((sc.rank or 99) <= 3 and (sc.rate or 0) >= 0.16 and (sc.delta or 0) >= 0.07)
				if not supp_skip then
					local eff_sh = math.max(0.20, (sc.rate or 0) * 1.10 + B.clamp((sc.safe_delta or sc.delta or 0) * 1.10, 0.02, 0.22) - ((sc.rank or 1) - 1) * 0.018)
					consider(cname, eff_sh)
				end
			end
		end
	end
	if v and v.items then
		local games_v = (v.data and v.data.games) or 0
		local min_inum = math.max(22, math.floor(games_v * 0.05))
		for cname, it in pairs(v.items) do
			local irate = it.rate or 0
			local inum = it.n or 0
			local iwr = it.wr
			local delta = iwr and ((iwr - bwr) * (inum / (inum + 80.0))) or 0
			local supp_skip = B.SUPPORT_AURA[cname] and not (v.path and B.path_step(v, cname))
			if not supp_skip and B.item_cost(cname, 0) >= 2200 and inum >= min_inum
				and irate >= 0.10 and delta >= 0.015 then
				local eff_sh = irate + B.clamp(delta * 0.95, 0, 0.22)
				consider(cname, eff_sh)
			end
		end
	end
	for i, cname in ipairs(plan().items or {}) do
		local supp_skip = has_brain and B.SUPPORT_AURA[cname] and not (v and v.path and B.path_step(v, cname))
		if not supp_skip then
			local sh = has_brain
				and math.max(0.14, 0.28 - (i - 1) * 0.025)
				or math.max(0.28, 0.52 - (i - 1) * 0.04)
			consider(cname, sh)
		end
	end
	return best_parent, best_share, best_depth, best_boot
end

B.REMOVED_742 = {
	item_javelin = true,
	item_helm_of_the_overlord = true,
}

B.BOOT_SIBLING_BRANCH = {
	item_ancient_janggo = "tranquil",
	item_mekansm = "arcane",
	item_dc_vambrace = "treads",
}
function B.owned_boot_branch(counts)
	if not counts then return nil, false end
	for on, cnt in pairs(counts) do
		if cnt > 0 then
			if on == "item_guardian_greaves" or on == "item_boots_of_bearing" or on == "item_dc_boots_of_bearing"
				or on == "item_berserkers_sabatons" or on == "item_slippers_of_the_abyss"
				or on == "item_treads_of_ermacor" or on == "item_dc_force_boots" or on == "item_travel_boots_2" then
				return "t3_done", true
			end
		end
	end
	for on, cnt in pairs(counts) do
		if cnt > 0 then
			if on == "item_arcane_boots" then return "arcane", false end
			if on == "item_tranquil_boots" or on == "item_dc_tranquil_boots" then return "tranquil", false end
			if on == "item_phase_boots" then return "phase", false end
			if on == "item_power_treads" then return "treads", false end
			if on == "item_travel_boots" then return "travel", false end
		end
	end
	return nil, false
end
B.NON_STACK_BASE = {
	item_dragon_lance = {"item_hydras_breath", "item_hurricane_pike", "item_dc_ballista", "item_abyssal_blade"},
	item_specialists_array = {"item_hydras_breath"},
	item_lesser_crit = {"item_greater_crit", "item_bloodthorn"},
	item_maelstrom = {"item_mjollnir", "item_gungir"},
	item_basher = {"item_abyssal_blade"},
	item_echo_sabre = {"item_harpoon"},
	item_sange = {"item_sange_and_yasha", "item_kaya_and_sange", "item_dc_trident"},
	item_yasha = {"item_sange_and_yasha", "item_yasha_and_kaya", "item_dc_trident"},
	item_kaya = {"item_kaya_and_sange", "item_yasha_and_kaya", "item_dc_trident"},
}
function B.has_finished_parent_of(name, counts)
	local list = name and counts and B.NON_STACK_BASE[name]
	if not list then return nil end
	for _, p in ipairs(list) do
		if B.same_count(counts, p) > 0 and not (B.DUAL_SWORDS[p] and B.trident_target(nil)) then return p end
	end
	return nil
end
function B.phase_sub_branch(counts)
	if not counts or B.owned_boot_branch(counts) == "t3_done" then return nil end
	local has_mom = B.same_count(counts, "item_mask_of_madness") > 0
	local has_arm = B.same_count(counts, "item_armlet") > 0
	if has_mom and not has_arm then return "slippers" end
	if has_arm and not has_mom then return "sabatons" end
	return nil
end
function B.is_wrong_boot_sibling(name, branch, counts)
	if not branch or not name then return false end
	local req = B.BOOT_SIBLING_BRANCH[name]
	if req then return branch == "t3_done" or branch ~= req end
	local sub = counts and B.phase_sub_branch(counts)
	if name == "item_mask_of_madness" or name == "item_armlet" then
		if sub == (name == "item_armlet" and "slippers" or "sabatons") then return true end
		if B.plan_index(name) then return false end
		return branch == "t3_done" or branch == "arcane" or branch == "tranquil" or branch == "treads"
	end
	if name == "item_berserkers_sabatons" then return sub == "slippers" end
	if name == "item_slippers_of_the_abyss" then return sub == "sabatons" end
	return false
end

function B.pair_upgrade_info(name, counts, v)
	if not (name and counts) then return nil, false, nil, 0 end
	local is_raw = B.is_raw_component(name)
	local self_c = B.item_cost(name, 0)
	if is_raw and not (B.KEY_RAW_COMPONENTS and B.KEY_RAW_COMPONENTS[name]) and self_c < 650 then
		return nil, false, nil, 0
	end
	local owned_boot, owned_boot_c = nil, 0
	for on, cnt in pairs(counts) do
		if cnt > 0 then
			local od = ITEM_DATA[on]
			if od and od.boots then
				local oc = B.item_cost(on, 0)
				if oc > owned_boot_c then owned_boot, owned_boot_c = on, oc end
			end
		end
	end
	local function eval_parent(cname)
		if not cname or B.NEVER_BUY[cname] or B.EARLY_JUNK[cname] or B.REMOVED_742[cname] then return false end
		if cname == "item_trident" and ITEM_DATA.item_dc_trident then return false end
		if B.eats_reserved(cname, v) then return false end
		if B.same_count(counts, cname) > 0 then return false end
		if B.DISASM_FOR[cname] then
			for dn in pairs(B.DISASM_FOR[cname]) do
				if B.same_count(counts, dn) > 0 then
					for _, dp in ipairs((ITEM_DATA[dn] or {}).parts or {}) do
						if B.same_item(dp, name) then return false end
					end
				end
			end
		end
		local d = ITEM_DATA[cname]
		if not (d and d.parts and #d.parts >= 2) then return false end
		if d.boots and owned_boot_c >= 900 and owned_boot and not B.is_part_of(owned_boot, cname, 1) then
			return false
		end
		local rem = {}
		for k, cnt in pairs(counts) do if cnt > 0 then rem[k] = cnt end end
		local matched_self = false
		local has_real_sib, best_sib, best_sib_c = false, nil, 0
		local missing_other, has_recipe = 0, false
		for _, p in ipairs(d.parts) do
			if p:find("^item_recipe_") then
				has_recipe = true
			elseif not matched_self and B.same_item(p, name) then
				matched_self = true
			else
				local found_k = nil
				for ok, ocnt in pairs(rem) do
					if ocnt > 0 and B.same_item(ok, p) then found_k = ok; break end
				end
				if found_k then
					rem[found_k] = rem[found_k] - 1
					local pc = B.item_cost(p, 0)
					if not B.is_raw_component(p) and pc >= 900 then
						has_real_sib = true
						if pc > best_sib_c then best_sib, best_sib_c = p, pc end
					end
				else
					missing_other = missing_other + 1
				end
			end
		end
		if not (matched_self and has_real_sib) then return false end
		if is_raw and missing_other > 0 then return false end
		local auto_comb = (missing_other == 0) and (not has_recipe)
		return true, auto_comb, best_sib, missing_other, (d.c or B.item_cost(cname, 0)), best_sib_c
	end
	local has_brain = v and v.data and (v.data.games or 0) >= 20
	local bwr = (v and v.data and v.data.wr) or 0.5
	local best_p, best_auto, best_sib, best_miss, best_rank = nil, false, nil, 99, -1
	local function consider(cname, tier_score)
		local ok, auto_comb, sib, miss, pc = eval_parent(cname)
		if not ok then return end
		local rk = tier_score + (auto_comb and 4000 or 0) - miss * 600 + (pc or 0) * 0.05
		if rk > best_rank then
			best_p, best_auto, best_sib, best_miss, best_rank = cname, auto_comb, sib, miss, rk
		end
	end
	if v and v.path then
		for cname in pairs(v.path) do consider(cname, 3000) end
	end
	if v and v.smart_core then
		for cname, sc in pairs(v.smart_core) do
			local supp_skip = B.SUPPORT_AURA[cname] and not (v.path and B.path_step(v, cname))
			if not supp_skip and (sc.rank or 99) <= 10 then
				consider(cname, 2600 - (sc.rank or 1) * 40)
			end
		end
	end
	if v and v.items then
		for cname, it in pairs(v.items) do
			local supp_skip = B.SUPPORT_AURA[cname] and not (v.path and B.path_step(v, cname))
			local delta = it.wr and (it.wr - bwr) * ((it.n or 0) / ((it.n or 0) + 30)) or 0
			if not supp_skip and (it.n or 0) >= 8 and (it.rate or 0) >= 0.05 and delta >= -0.04 then
				consider(cname, 2000 + (it.rate or 0) * 400)
			end
		end
	end
	for _, cname in ipairs(plan().items or {}) do
		local supp_skip = has_brain and B.SUPPORT_AURA[cname] and not (v and v.path and B.path_step(v, cname))
		if not supp_skip then consider(cname, 1800) end
	end
	if not best_p then
		for cname, pd in pairs(ITEM_DATA) do
			local pc = (pd and pd.c) or 0
			if pd and pd.parts and pc >= 3400 and not (B.SUPPORT_AURA[cname] and cname ~= "item_guardian_greaves" and not (v and v.path and B.path_step(v, cname))) then
				local ok, auto_comb, sib, miss, _, sib_c = eval_parent(cname)
				if ok and (auto_comb or (miss == 0 and (sib_c or 0) >= 1200 and pc >= (sib_c or 0) + 1200)) then
					consider(cname, 1000)
				end
			end
		end
	end
	return best_p, best_auto, best_sib, best_miss
end

function B.owned_pair_upgrade(name, counts, v)
	local p, auto_comb, sib, miss = B.pair_upgrade_info(name, counts, v)
	return p, auto_comb, sib, miss
end

B.SWORDS = {item_yasha = true, item_sange = true, item_kaya = true}

function B.sword_redundant(name, counts)
	if not (name and counts) then return false end
	local mine = B.SWORDS[name] and {name} or B.DUAL_SWORDS[name] and (ITEM_DATA[name] or {}).parts
	if not mine then return false end
	if B.same_count(counts, "item_dc_trident") > 0 or B.same_count(counts, "item_trident") > 0 then return true end
	local have = {}
	for k, cnt in pairs(counts) do
		if cnt > 0 then
			if B.SWORDS[k] and not B.DUAL_SWORDS[name] then have[k] = true
			elseif B.DUAL_SWORDS[k] then
				for _, p in ipairs((ITEM_DATA[k] or {}).parts or {}) do have[p] = true end
			end
		 end
	end
	for _, p in ipairs(mine) do
		if have[p] then return true end
	end
	return false
end

function B.dazzle_crit(id)
	return (id=="item_greater_crit" or id=="item_lesser_crit" or id=="item_recipe_greater_crit"
		or id=="item_recipe_lesser_crit") and hero_key()=="dazzle"
end

function B.build_mult(name, v, counts, free_slots, surv_owned, prof, fallback_cost, is_upgrade, consumed_max_c, base_worth)
	if not name or B.NEVER_BUY[name] or B.dazzle_crit(name) then return 0, "banned", false end
	if prof and not prof.attacker and (name == "item_mask_of_madness" or name == "item_morbid_mask") then
		return 0, "banned_caster", false end
	if B.same_count(counts, name) > 0 and not B.repeat_part(name, counts) then return 0.25, "copy", false end
	if B.sword_redundant(name, counts) then return 0, "dup_sword", false end
	local d = ITEM_DATA[name]
	local c = B.item_cost(name, fallback_cost)
	local raw_comp = B.is_raw_component(name)
	local parent, pshare, pdepth, is_boot_parent = B.core_part_of(name, v, counts)
	local pair_parent, pair_auto_bm, pair_sib = B.owned_pair_upgrade(name, counts, v)
	local dup_fin = B.has_finished_parent_of(name, counts)
	if dup_fin and not is_upgrade and not (pair_parent and pair_sib and not B.same_item(pair_parent, dup_fin)) then
		return 0.30, "dup_base", false
	end
	if pair_parent and not parent then
		parent, pshare, pdepth = pair_parent, pair_auto_bm and 0.55 or 0.45, 1
		is_boot_parent = ITEM_DATA[pair_parent] and ITEM_DATA[pair_parent].boots == true or false
	end
	if pair_auto_bm then is_upgrade = true end
	local pidx = B.plan_index(name)
	local is_core = false
	local best_boot_c = 0

	if counts then
		for owned_name, cnt in pairs(counts) do
			if cnt > 0 then
				local od = ITEM_DATA[owned_name]
				if od and od.boots then
					best_boot_c = math.max(best_boot_c, B.item_cost(owned_name, 0))
				end
			end
		end
	end
	if d and d.boots and best_boot_c >= 900 and not is_upgrade then
		return 0.25, "dup_boots", false
	end
	if d and d.boots and best_boot_c >= 1300 and c <= best_boot_c + 800 then
		local builds_t3_boot = is_boot_parent and pdepth == 1 and parent and B.item_cost(parent, 0) >= best_boot_c + 1200
		if not builds_t3_boot then
			return 0.30, "sidegrade_boots", false
		end
	end
	local boot_branch = B.owned_boot_branch(counts)
	local phase_sub = B.phase_sub_branch(counts)
	if B.is_wrong_boot_sibling(name, boot_branch, counts) then
		return 0.34, "wrong_boot_part", false
	end
	if d and d.boots and best_boot_c <= 550 and c >= 900 and counts then
		local has_drums = B.same_count(counts, "item_ancient_janggo") > 0
		local has_mek = B.same_count(counts, "item_mekansm") > 0
		local has_vam = B.same_count(counts, "item_dc_vambrace") > 0
		if has_drums and name ~= "item_tranquil_boots" and name ~= "item_dc_tranquil_boots"
			and name ~= "item_boots_of_bearing" and name ~= "item_dc_boots_of_bearing" then
			return 0.45, "boot_vs_drums", false
		elseif has_mek and name ~= "item_arcane_boots" and name ~= "item_guardian_greaves" then
			return 0.48, "boot_vs_mek", false
		elseif has_vam and name ~= "item_power_treads" and name ~= "item_treads_of_ermacor" then
			return 0.48, "boot_vs_vam", false
		elseif phase_sub == "slippers" and name ~= "item_phase_boots" and name ~= "item_slippers_of_the_abyss" and not B.plan_index(name) then
			return 0.46, "boot_vs_mom", false
		elseif phase_sub == "sabatons" and name ~= "item_phase_boots" and name ~= "item_berserkers_sabatons" and not B.plan_index(name) then
			return 0.46, "boot_vs_armlet", false
		end
	end
	local no_boots_yet = d and d.boots == true and best_boot_c == 0
	local upgrades_brown_boots = d and d.boots == true and best_boot_c > 0 and best_boot_c <= 550 and c >= 900
	local no_new_slot = is_upgrade == true or upgrades_brown_boots

	local mult, tag = 0.85, "neutral"
	local games = v and v.data and v.data.games or 0
	if v and games >= 12 then
		local bwr = v.data.wr or 0.5
		local pstep = B.path_step(v, name)
		local sstep = B.smart_step(v, name)
		local sstep_ok = sstep ~= nil and c >= 2200 and (sstep.rank or 99) <= 12
			and (not B.SUPPORT_AURA[name] or ((sstep.rank or 99) <= 3 and (sstep.delta or 0) >= 0.08))
		if pstep then
			local sh = pstep.share or 0.3
			local confidence = B.clamp(games * sh / 20, 0, 1)
			local prior = pidx and 1.40 or 1.12
			mult = prior + confidence * (1.44 + 0.32 * math.min(sh, 0.85) - prior)
			tag = string.format("core %d%%", math.floor(sh * 100 + 0.5))
			is_core = true
		elseif sstep_ok then
			local wd = sstep.safe_delta or sstep.delta or 0
			local sr = sstep.rate or 0
			local rk = sstep.rank or 10
			local proven = (sstep.proven_core == true or (rk <= 7 and sr >= 0.14)) and (sstep.n or 0) >= 18
			mult = B.clamp((proven and 1.32 or 1.22) + math.min(sr, 0.60) * 0.34 + math.max(0, wd) * 1.15 - (rk - 1) * 0.016, 1.18, 1.62)
			tag = string.format("%s#%d %d%%p", proven and "core" or "meta", math.floor(rk), math.floor(sr * 100 + 0.5))
			is_core = proven
		elseif parent then
			if not raw_comp then
				local semi = B.SEMI_COMPONENTS[name] == true
				local attacker_sb = (name == "item_soul_booster") and prof and prof.attacker
					and not B.plan_index("item_octarine_core") and not B.plan_index("item_bloodstone")
					and not (v and v.path and (B.path_step(v, "item_octarine_core") or B.path_step(v, "item_bloodstone")))
				if attacker_sb then
					mult = (free_slots or 0) >= 3 and 0.90 or 0.72
					tag = "part_sb"
				elseif (is_boot_parent or pair_parent) and pdepth == 1 and (no_new_slot or (free_slots or 0) >= 1) then
					mult = 1.34 + 0.18 * math.min(pshare, 0.85)
					tag = (is_boot_parent and "boot_part->" or "pair->") .. parent:gsub("^item_", "")
					is_core = true
				elseif (not no_new_slot) and (free_slots or 0) <= 1 and c < 2800 then
					mult = semi and 0.86 or 0.96
					tag = "late_part->" .. parent:gsub("^item_", "")
				elseif (not no_new_slot) and (free_slots or 0) == 2 and pdepth and pdepth >= 3 and c < 2200 then
					mult = 0.90
					tag = "deep_part->" .. parent:gsub("^item_", "")
				else
					local depth_scale = (pdepth == 1) and 1.0 or (pdepth == 2 and 0.95 or 0.88)
					local early_trident_sword = (parent == "item_dc_trident")
						and (name == "item_yasha" or name == "item_sange")
						and not (prof and prof.attacker)
						and B.count_owned("item_kaya") == 0
						and B.count_owned("item_kaya_and_sange") == 0
						and B.count_owned("item_yasha_and_kaya") == 0
						and (free_slots or 0) >= 4
					if early_trident_sword then
						mult = 0.92
						tag = "late_part->dc_trident"
						is_core = false
					else
						mult = ((semi and 1.16 or 1.24) + 0.22 * math.min(pshare, 0.85)) * depth_scale
						tag = "part->" .. parent:gsub("^item_", "")
						is_core = pdepth == 1 and (pshare >= 0.22 or c >= 2200)
					end
				end
			elseif (name == "item_lifesteal" and prof and prof.attacker and (free_slots or 0) >= 2)
				or (d and d.boots and no_boots_yet)
				or (B.KEY_RAW_COMPONENTS[name] and (pdepth or 99) <= 2 and (free_slots or 0) >= 2 and (c >= 800 or pshare >= 0.25))
				or (c >= 1600 and (free_slots or 0) >= 2) then
				if d and d.boots and no_boots_yet then
					mult, tag = 1.26, "first_boots"
				else
					mult = (c >= 1600 and 1.14 or 1.06) + 0.08 * math.min(pshare, 0.6)
					tag = "raw->" .. parent:gsub("^item_", "")
				end
			else
				mult = (free_slots or 0) >= 4 and (pdepth == 1) and 0.88 or 0.56
				tag = "small_raw"
			end
		else
			local s = v.shop and v.shop[name]
			local it = B.item_stat(v, name)
			local has_data = false
			if s and (s.offered or 0) >= 40 and (s.bought or 0) >= 15 then
				has_data = true
				local tr = s.take_rate or 0
				if tr >= 0.28 then
					mult = 1.14 + math.min(0.16, (tr - 0.28) * 0.60)
				elseif tr >= 0.15 then
					mult = 0.95 + (tr - 0.15) * 1.40
				elseif tr >= 0.08 then
					mult = 0.78 + (tr - 0.08) * 2.4
				else
					mult = 0.52
				end
				if s.wr then
					local delta = (s.wr - bwr) * (s.bought / (s.bought + 80.0))
					mult = mult + B.clamp(delta * 1.9, -0.22, 0.20)
				end
				tag = string.format("shop %d%%", math.floor(tr * 100 + 0.5))
			end
			local min_end_n = math.max(18, math.floor(games * 0.03))
			if it and (it.n or 0) >= min_end_n and c >= 2200 then
				local irate = it.rate or 0
				local delta = it.wr and ((it.wr - bwr) * (it.n / (it.n + 80.0))) or 0
				if delta < 0.008 and (it.n or 0) >= 25 then
					mult = math.min(mult, B.clamp(0.70 + delta * 1.8, 0.44, 0.70))
					tag = string.format("trap %+d%%", math.floor(delta * 100 + 0.5))
					is_core = false
				elseif irate >= 0.06 then
					local end_m = 0.94 + math.min(0.32, irate * 0.85) + B.clamp(delta * 1.85, -0.24, 0.28)
					if not has_data or end_m > mult or delta < 0.020 then
						mult = end_m
						tag = string.format("end %d%%", math.floor(irate * 100 + 0.5))
						if delta >= 0.035 and irate >= 0.16 then
							is_core = true
						end
					end
				end
				has_data = true
			elseif (not it) and c >= 2400 and games >= 50 and not pidx and not (d and d.boots) then
				mult = math.min(mult, 0.56)
				tag = "offmeta_end"
				is_core = false
				has_data = true
			end
			if pidx and not tag:find("^trap") then
				local samples = math.max(it and it.n or 0, s and s.bought or 0)
				local confidence = B.clamp(math.min(games / 60, samples / 30), 0, 1)
				local prior = math.max(1.34, 1.56 - (pidx - 1) * 0.04)
				if not has_data then
					mult, tag = 1.12, "plan_nodata"
					confidence = B.clamp(games / 80, 0, 1)
				end
				mult = mult + (prior - mult) * (1 - confidence)
				if confidence < 0.5 then is_core = true end
			elseif not has_data and games >= 40 then
				mult, tag = 0.42, "offmeta"
			end
			if not pidx and not (d and d.boots and no_boots_yet) and c < 1500 and (B.EARLY_JUNK[name] or raw_comp) then
				mult = math.min(mult, 0.40)
				tag = "offbuild_junk"
			end
		end
	else
		if pidx then
			mult = math.max(1.34, 1.56 - (pidx - 1) * 0.04)
			tag = "plan#" .. tostring(pidx)
			is_core = true
		elseif parent then
			if not raw_comp then
				if (is_boot_parent or pair_parent) and pdepth == 1 and (no_new_slot or (free_slots or 0) >= 1) then
					mult, tag, is_core = 1.36, "boot_part->" .. parent:gsub("^item_", ""), true
				elseif (not no_new_slot) and (free_slots or 0) <= 1 and c < 2800 then
					mult, tag = B.SEMI_COMPONENTS[name] and 0.86 or 0.96, "plan_part_late"
				else
					mult, tag, is_core = (B.SEMI_COMPONENTS[name] and 1.18 or 1.28), "plan_part->" .. parent:gsub("^item_", ""), (pdepth == 1)
				end
			elseif (name == "item_lifesteal" and prof and prof.attacker and (free_slots or 0) >= 2)
				or (d and d.boots and no_boots_yet)
				or (B.KEY_RAW_COMPONENTS[name] and (pdepth or 99) <= 2 and (free_slots or 0) >= 2 and c >= 800) then
				mult = (d and d.boots and no_boots_yet) and 1.26 or (c >= 1600 and 1.14 or 1.06)
				tag = (d and d.boots and no_boots_yet) and "first_boots" or ("plan_raw->" .. parent:gsub("^item_", ""))
			else
				mult, tag = 0.56, "plan_raw"
			end
		elseif d and d.boots and (no_boots_yet or c >= 900) then
			mult, tag, is_core = c >= 900 and 1.32 or 1.24, no_boots_yet and "first_boots" or "boots", c >= 900
		elseif c < 1500 then
			mult, tag = 0.40, "offbuild_junk"
		elseif c < 2200 then
			mult, tag = 0.54, "cheap"
		end
	end

	local arc_greaves = (name == "item_mekansm" or name == "item_guardian_greaves") and counts ~= nil and B.same_count(counts, "item_arcane_boots") > 0
	local greaves_planned = arc_greaves or (v and v.path and B.path_step(v, "item_guardian_greaves") ~= nil) or B.plan_index("item_guardian_greaves") ~= nil
	if no_boots_yet then
		local is_atk = prof and prof.attacker == true
		local fav = parent ~= nil
			or name == "item_travel_boots"
			or ((not is_atk) and (name == "item_dc_boots_of_bearing" or name == "item_boots_of_bearing"
				or name == "item_dc_tranquil_boots" or name == "item_tranquil_boots"
				or name == "item_dc_force_boots" or name == "item_arcane_boots"
				or (greaves_planned and name == "item_guardian_greaves")))
			or (is_atk and (name == "item_power_treads" or name == "item_phase_boots" or name == "item_berserkers_sabatons" or name == "item_treads_of_ermacor" or name == "item_slippers_of_the_abyss"))
		local floor_m = c >= 900 and (fav and 1.34 or 1.14) or 1.22
		if mult < floor_m then
			mult = floor_m
			tag = "first_boots"
		end
		if c >= 900 and fav then is_core = true end
	elseif upgrades_brown_boots then
		local is_atk = prof and prof.attacker == true
		local fav_caster = name == "item_dc_boots_of_bearing" or name == "item_boots_of_bearing"
			or name == "item_dc_tranquil_boots" or name == "item_tranquil_boots"
			or name == "item_dc_force_boots" or name == "item_arcane_boots"
			or (greaves_planned and name == "item_guardian_greaves")
		local fav_atk = name == "item_power_treads" or name == "item_phase_boots" or name == "item_berserkers_sabatons" or name == "item_treads_of_ermacor" or name == "item_slippers_of_the_abyss"
		if parent ~= nil or name == "item_travel_boots" or (is_atk and fav_atk) or ((not is_atk) and fav_caster) then
			if mult < 1.36 then
				mult = 1.36
				if tag == "neutral" or tag == "offmeta" or tag == "cheap" or tag:find("^shop") then tag = "boot_upg" end
			end
			is_core = true
		elseif not (B.SUPPORT_AURA[name] and not greaves_planned) then
			local has_t3_boot_plan = (v and games >= 40 and B.best_t3_boot_wr(v) ~= nil)
				or B.plan_index("item_dc_boots_of_bearing") ~= nil
				or B.plan_index("item_treads_of_ermacor") ~= nil
				or B.plan_index("item_dc_force_boots") ~= nil
				or B.plan_index("item_berserkers_sabatons") ~= nil
				or B.plan_index("item_slippers_of_the_abyss") ~= nil
			if parent == nil and has_t3_boot_plan then
				mult = math.min(mult, 0.62)
				tag = "wrong_boot"
				is_core = false
			elseif mult < 1.12 then
				mult = 1.12
				if tag == "offmeta" or tag == "cheap" or tag == "neutral" then tag = "boot_upg" end
			end
		end
	elseif d and d.boots and (is_upgrade or (is_boot_parent and pdepth == 1)) and best_boot_c >= 900 and c >= best_boot_c + 1000 then
		local ok_t3 = not (name == "item_guardian_greaves" and ((prof and prof.attacker) or not greaves_planned))
		local phase_match = (phase_sub == "slippers" and name == "item_slippers_of_the_abyss")
			or (phase_sub == "sabatons" and name == "item_berserkers_sabatons")
		local t3_floor = phase_match and 1.48 or 1.32
		if ok_t3 and mult < t3_floor then
			mult = t3_floor
			tag = phase_match and "boot_finish" or "boot_t3"
			is_core = true
		end
	elseif phase_sub == "slippers" and name == "item_talisman_of_evasion" and boot_branch == "phase" then
		mult = math.max(mult, 1.36)
		tag = "boot_part->slippers"
		is_core = true
	elseif pair_parent and not raw_comp and (free_slots or 0) >= 1 and mult < 1.26 then
		mult = 1.26
		tag = "pair->" .. pair_parent:gsub("^item_", "")
		is_core = true
	end

	if d and d.boots and c >= 2400 and v and games >= 40 then
		local top_bwr, top_bnm = B.best_t3_boot_wr(v)
		local my_bit = B.item_stat(v, name)
		if top_bwr and top_bnm and not B.same_item(name, top_bnm) and my_bit and (my_bit.n or 0) >= 20 and my_bit.wr then
			local gap = top_bwr - my_bit.wr
			if gap >= 0.05 then
				mult = mult * (gap >= 0.10 and 0.72 or 0.80)
				tag = tag .. "+weak_boot"
				is_core = false
			end
		end
	end

	if is_upgrade and (consumed_max_c or 0) >= 1000 and not raw_comp and not B.EARLY_JUNK[name] and c >= 2200
		and not tag:find("^trap") and tag ~= "offmeta_end" then
		local fit = (not base_worth) or c <= 0 or (base_worth >= c * 0.68)
		if fit then
			local floor_m = (c >= 4000 and (consumed_max_c or 0) >= 2000) and 1.10 or 1.00
			if mult < floor_m then
				mult = floor_m
				if tag == "offmeta" or tag == "neutral" or tag:find("^shop") then
					tag = floor_m >= 1.10 and "upg_finish" or "upg_part"
				end
			end
		end
	end

	if B.EARLY_JUNK[name] and not parent and not (v and v.path and v.path[name]) then
		mult = math.min(mult, 0.45)
		tag = tag .. "+junk"
		is_core = false
	end
	if raw_comp and not parent then
		mult = math.min(mult, 0.45)
		tag = tag .. "+raw"
		is_core = false
	end
	if name == "item_black_king_bar" and pidx then
		mult = math.max(mult, 1.05)
	end
	if B.SUPPORT_AURA[name] then
		local in_replay_core = v and v.path and B.path_step(v, name) ~= nil
		local is_part_of_core = parent ~= nil and pdepth == 1 and (
			(v and v.path and B.path_step(v, parent) ~= nil)
			or (not B.SUPPORT_AURA[parent] and not (prof and prof.attacker))
		)
		local greaves_upg_ok = (name == "item_guardian_greaves") and is_upgrade and greaves_planned and not (prof and prof.attacker)
		if not in_replay_core and not is_part_of_core and not greaves_upg_ok and not arc_greaves
			and not B.team_aura_wanted(name, prof, counts) then
			local pen = (prof and prof.attacker) and 0.45 or 0.62
			mult = mult * pen
			is_core = false
			tag = tag .. "+supp"
		end
	end
	mult, tag, is_core = B.team_aura_adjust(name, mult, tag, is_core, parent, prof, counts)
	mult, tag = B.ehp_survival_boost(name, mult, tag, surv_owned)
	mult = B.run_synergy_mult(name, mult)
	mult, tag = B.route_mult(name, mult, tag, prof, counts)
	local favor_surv = ui.survivability ~= nil and ui.survivability:Get() == true
	if favor_surv and B.SURVIVAL[name] and mult >= 0.90 then
		local owned_n = 0
		for _, cnt in pairs(counts or {}) do owned_n = owned_n + cnt end
		if (surv_owned or 0) == 0 and owned_n >= 1 then
			mult = mult * 1.09
		elseif (surv_owned or 0) == 1 then
			mult = mult * 1.04
		end
	end
	mult = B.history_mult(name, mult)
	return mult, tag, is_core
end

local function item_worth(item, prof, copies, fallback_cost)
	if not item or B.NEVER_BUY[item] then return 0, 0, 0 end
	local data = ITEM_DATA[item]
	if not data then return nil end
	local c = B.item_cost(item, fallback_cost)
	if c <= 0 then return 0, 0, 0 end
	local stats, raw = 0, 0
	for kind, n in pairs(data.s or {}) do
		local g = (GOLD_PER[kind] or 0) * n
		raw = raw + g
		stats = stats + g * (prof.w[kind] or 0.8)
	end
	local max_raw = c * 1.20
	if raw > max_raw and raw > 0 then
		stats = stats * (max_raw / raw)
		raw = max_raw
	end
	local effect = math.max(0, c - raw) * (prof.effect[data.e or "n"] or 1)
	if data.mob then effect = effect * 1.15 end
	if copies and copies > 0 then effect = effect * 0.15 end
	local total = B.clamp(stats + effect, c * 0.50, c * 1.15)
	return total, stats, effect
end

B.TOGGLE_ONLY_ACT = {
	item_berserkers_sabatons = true,
	item_power_treads = true,
	item_treads_of_ermacor = true,
	item_armlet = true,
	item_radiance = true,
}
function B.keep_score(name, prof, v, aug)
	if not name or B.NEVER_BUY[name] then return 0 end
	local c = B.item_cost(name, 1500)
	local bw, st, ef = item_worth(name, prof, 0, c)
	local score = bw or c
	local parent = B.core_part_of(name, v, nil)
	if name == "item_echo_sabre" and B.kunkka_sabre() then score = score * 2.5 + 2000 end
	if v and v.path and v.path[name] then
		score = score * (1.45 + 0.3 * math.min(v.path[name].share or 0.3, 0.85))
	elseif B.EARLY_JUNK[name] or B.is_raw_component(name) then
		score = score * 0.35
	elseif B.SEMI_COMPONENTS[name] then
		score = score * 0.55
	elseif parent then
		score = score * 1.15
	elseif name == "item_boots" then
		score = score * 1.08
	elseif B.plan_index(name) then
		score = score * 1.38
	end
	if aug then
		local id = B.affix_name(aug) or aug.ability or ""
		if id:find("stat_bonus", 1, true) then
			score = score + (st or 0) * 0.8
		elseif id:find("active_bonus", 1, true) or id:find("extra_charge", 1, true) then
			local d = ITEM_DATA[name]
			if (d and d.act and not B.TOGGLE_ONLY_ACT[name]) or (name == "item_echo_sabre" and B.kunkka_sabre()) then score = score + (ef or 0) * 0.7 + 1200 else score = score * 0.25 end
		elseif v and v.augments then
			local matched = STATS.match_augment(v, B.affix_name(aug) or aug.ability, aug.lines or {})
			local arow = matched and v.augments[matched]
			if arow and arow.hosts then
				for hi, hname in ipairs(arow.hosts) do
					if hname == name then score = score + (4 - math.min(hi, 3)) * 900 break end
				end
			end
		end
	end
	local wr_row = v and v.shop and v.shop[name]
	if wr_row and type(wr_row.wr) == "number" and (wr_row.bought or 0) >= 50 then
		local wr = wr_row.wr
		score = score * math.max(0.78, math.min(1.45, 1 + (wr - 0.5) * 1.6))
	end
	if wr_row and type(wr_row.take_rate) == "number" and (wr_row.offered or 0) >= 40 then
		local tr = math.max(0.0, math.min(0.95, wr_row.take_rate))
		score = score * (0.80 + math.min(tr / 0.35, 1.6) * 0.30)
	end
	return score
end

function B.is_other_hero_ability(id)
	if not id or id == "" then return false end
	local short = strip_dc(id)
	if short:find("^item_") or short:find("^relic_") or short:find("^support") or short:find("^dark_carnival_") or short:find("^special_") then
		return false
	end
	local key = hero_key()
	if key and key ~= "" and short:sub(1, #key + 1) == key .. "_" then return false end
	for hk in pairs(HERO_PLAN) do
		if short:sub(1, #hk + 1) == hk .. "_" then return true end
	end
	return false
end

function B.curse_id(id)
	if type(id) ~= "string" or id == "" then return false end
	local key = id:lower():gsub("^item_dark_carnival_affix_", "")
	return key == "eldritch" or key == "curse" or key == "cursed"
		or (key:find("^eldritch_") ~= nil and not key:find("^eldritch_grasp"))
		or (key:find("^cursed?_") ~= nil and not key:find("^curse_whistle"))
end

function B.false_curse(id)
	local n = tostring(id or ""):lower()
	return n:find("eldritch_grasp", 1, true) ~= nil or n:find("curse_whistle", 1, true) ~= nil
end

function B.block_auto_affix(name)
	local n = tostring(name or ""):lower()
	return B.curse_id(n)
		or (n:find("eldritch", 1, true) ~= nil and not B.false_curse(n))
		or n:find("glass_cannon", 1, true) ~= nil or n:find("tiny_shrink", 1, true) ~= nil
		or n:match("splashy_plunge_%a+_str$") ~= nil or n:match("splashy_splash_%a+_str$") ~= nil
end

function B.orb_affix(aug)
	if not aug then return nil end
	local o = B.ORB_AFFIX[B.affix_name(aug) or ""]
	if o then return o end
	local k = (aug.ability or ""):lower():match("invoker_(%a+)")
	return (k == "quas" or k == "wex" or k == "exort") and k or nil
end

function B.orb_on()
	return ui.orb_pump ~= nil and ui.orb_pump:Get() == true and hero_key() == "invoker"
end

local function augment_worth(aug, host, prof, v, state)
	aug.orb = ((B.autotest or B.orb_on()) and (aug.rarity or 1) >= 0 and B.orb_affix(aug) ~= nil) or nil
	if aug.orb then aug.fit = "great" return 60000, false, true end
	local rarity = aug.rarity or 1
	if rarity < 0 then
		local loss = 0
		for _, line in ipairs(aug.lines) do loss = loss + line_gold(line, prof) end
		aug.fit = "curse"
		return -math.max(loss, 240), false, false
	end
	if not aug.assume_active and B.inactive_affix(B.affix_name(aug) or aug.ability, host) then aug.fit = "bad"; return 0, false, false end
	local is_scroll = (host == nil and aug.scroll_price ~= nil and aug.scroll_price > 0)
	local tier_g = LEVEL_GOLD[rarity] or (rarity >= 8 and 2500 or 280)
	local base = is_scroll and math.max(aug.scroll_price * 0.72, tier_g) or tier_g
	local id = aug.ability or ""
	local pct = 0
	for _, line in ipairs(aug.lines) do
		local n = tonumber(line:match("(%d+)%%")) or 0
		pct = math.max(pct, line_factor(line) < 0 and -n or n)
	end

	local stat_mult, has_stat, top_scroll = 1.0, false, false
	if v and (v.scrolls or v.augments) and (aug.title or aug.ability or #(aug.lines or {}) > 0) then
		local matched = STATS.match_augment(v, B.affix_name(aug) or aug.ability, aug.lines or {})
		local row = matched and v.scrolls and v.scrolls[matched]
		if row and (row.offered or 0) >= 12 and (row.bought or 0) >= 3 then
			has_stat = true
			local tr = row.take_rate or 0
			stat_mult = 0.62 + B.clamp(tr * 2.25, 0, 0.92)
			if row.wr and v.data and v.data.wr then
				local delta = (row.wr - v.data.wr) * (row.bought / (row.bought + 25))
				stat_mult = stat_mult + B.clamp(delta * 1.8, -0.18, 0.25)
			end
			if tr >= 0.30 and (not row.wr or row.wr >= (v.data.wr or 0.5) - 0.01) then top_scroll = true end
		elseif matched and v.augments and v.augments[matched] then
			local arow = v.augments[matched]
			if (arow.n or 0) >= 10 and arow.wr and v.data and v.data.wr then
				has_stat = true
				local delta = (arow.wr - v.data.wr) * (arow.n / (arow.n + 30))
				local rate = arow.rate or 0.15
				stat_mult = B.clamp(0.82 + rate * 1.15 + delta * 2.4, 0.58, 1.55)
				if rate >= 0.22 and arow.wr >= v.data.wr then top_scroll = true end
			end
		end
	end

	if id:find("stat_bonus", 1, true) then
		local best_st = 0
		if host then
			local _, stats = item_worth(host, prof)
			best_st = stats or 0
		elseif state and state.equipped then
			for _, e in ipairs(state.equipped) do
				local _, st = item_worth(e.name, prof, 0, e.cost)
				if (st or 0) > best_st then best_st = st end
			end
			best_st = math.max(best_st, 1200)
		end
		local w = best_st * math.max(pct, 10) / 100
		if has_stat then
			w = is_scroll and math.max(w, base * stat_mult * 0.95) or (w * B.clamp(0.75 + 0.25 * stat_mult, 0.65, 1.30))
		end
		aug.fit = (pct >= 20 and best_st >= 1800) and "great" or (w >= 260 and "good" or "weak")
		return w, false, top_scroll and best_st >= 2400
	elseif id:find("active_bonus", 1, true) or id:find("extra_charge", 1, true) then
		local host_data = host and ITEM_DATA[host]
		local best_ef, has_act = 0, false
		if host then
			if not (host_data and host_data.act and not B.TOGGLE_ONLY_ACT[host]) then aug.fit = "bad"; return 0, false, false end
			local _, _, effect = item_worth(host, prof)
			best_ef, has_act = effect or 0, true
		elseif state and state.equipped then
			for _, e in ipairs(state.equipped) do
				local ed = ITEM_DATA[e.name]
				if ed and ed.act and not B.TOGGLE_ONLY_ACT[e.name] and e.cost >= 1800 then
					local _, _, ef = item_worth(e.name, prof, 0, e.cost)
					if (ef or 0) > best_ef then best_ef, has_act = ef, true end
				end
			end
		end
		if not has_act then aug.fit = "bad"; return is_scroll and base * 0.30 or 0, false, false end
		local share = id:find("extra_charge", 1, true) and 0.4 or (math.max(pct, 10) / 100)
		local w = best_ef * share
		if has_stat then
			w = is_scroll and math.max(w, base * stat_mult * 0.90) or (w * B.clamp(0.75 + 0.25 * stat_mult, 0.65, 1.30))
		end
		aug.fit = w >= 420 and "great" or (w >= 220 and "good" or "weak")
		return w, false, false
	elseif id:find("support", 1, true) then
		aug.fit = (has_stat and stat_mult >= 1.1) and "good" or "weak"
		return base * (has_stat and stat_mult * 0.78 or 0.48), false, false
	end

	if B.is_other_hero_ability(id) then
		aug.fit = "bad"
		return 0, false, false
	end

	local factor, main = ability_factor(id)
	local kinds = 0
	for _, line in ipairs(aug.lines) do
		local lf = line_factor(line)
		local up = upper(line)
		if prof and prof.attacker then
			if up:find("SPELL AMP", 1, true) or up:find("УСИЛЕН", 1, true) then lf = lf * 0.78 end
		elseif prof then
			if up:find("ATTACK SPEED", 1, true) or up:find("СКОРОСТЬ АТАК", 1, true) or up:find("CRIT", 1, true) or up:find("КРИТ", 1, true) then
				lf = lf * 0.72
			end
		end
		kinds = kinds + lf
	end
	kinds = #aug.lines > 0 and kinds / #aug.lines or 1

	local f = factor or (id:find("relic_", 1, true) and 1.05 or 0.78)
	local is_great = top_scroll or (main and kinds >= 1.12) or (has_stat and stat_mult >= 1.24 and kinds >= 0.90)
		or (factor ~= nil and factor >= 1.2 and kinds >= 1.25) or (rarity >= 4 and f >= 1.0 and kinds >= 1.05)
	if is_great then
		aug.fit = "great"
	elseif f >= 0.85 and kinds >= 0.82 and (not has_stat or stat_mult >= 0.85) then
		aug.fit = "good"
	else
		aug.fit = "weak"
	end

	if has_stat and is_scroll then
		local heur = B.clamp((factor or 0.95) * kinds, 0.72, 1.38)
		return base * stat_mult * (0.76 + 0.24 * heur), main, top_scroll
	end
	if is_scroll then
		local sc_base = math.max(aug.scroll_price * 0.64, tier_g)
		return sc_base * f * kinds, main, (main and kinds >= 1.25)
	end
	local fit_val = base * f * kinds
	if has_stat then
		local heur = B.clamp(f * kinds, 0.65, 1.45)
		fit_val = base * stat_mult * (0.68 + 0.32 * heur)
	end
	if (not aug.premium or aug.discounted) and is_great then
		fit_val = fit_val * 1.12
	end
	return fit_val, main, is_great
end

B.augment_worth_raw = augment_worth
augment_worth = function(aug, host, prof, v, state)
	local w, main, great = B.augment_worth_raw(aug, host, prof, v, state)
	if aug.orb or (aug.rarity or 1) < 0 then return w, main, great end
	local id = aug.ability or ""
	if id:find("extra_charge", 1, true) and B.kunkka_sabre()
		and (host == "item_echo_sabre" or (host == nil and B.count_owned("item_echo_sabre") > 0)) then
		aug.fit = "great"
		return math.max(w, 3200), main, true
	end
	if w <= 0 or id:find("stat_bonus", 1, true) or id:find("active_bonus", 1, true) or id:find("extra_charge", 1, true) or id:find("support", 1, true) then
		return w, main, great
	end
	return w * B.affix_fit(aug), main, great
end

local function shard_worth()
	local hero = Heroes.GetLocal()
	if hero and (NPC.GetItem(hero, "item_aghanims_shard", true) or NPC.GetItem(hero, "item_aghanims_shard_roshan", true)
		or (NPC.HasShard and NPC.HasShard(hero)) or NPC.HasModifier(hero, "modifier_item_aghanims_shard")
		or NPC.HasModifier(hero, "modifier_item_aghanims_shard_consumed")) then return 0, S.why_have_shard end
	local targets = SHARD_OF[hero_key()]
	if not targets then return 1400, nil end
	local factor, best = 0.8, targets[1]
	for _, ability in ipairs(targets) do
		local f = ability_factor(hero_key() .. "_" .. ability)
		if f and f > factor then factor, best = f, ability end
	end
	return 1400 * factor, title_case((best:gsub("_", " "))), hero_key() .. "_" .. best
end

B.CAP_EXEMPT = {
	item_dark_carnival_health_potion = true,
	item_dark_carnival_mana_potion = true,
	item_dark_carnival_goblins_greed_bag_of_gold = true,
	item_dark_carnival_fragile_egg = true,
	item_dark_carnival_socket_tool_upgrade = true,
	item_dark_carnival_socket_tool_duplicate = true,
	item_dark_carnival_socket_tool_extract = true,
	item_dark_carnival_aghanims_tome = true,
	item_dark_carnival_tome_of_aghanim = true,
	item_aghanims_shard = true,
	item_tango = true,
	item_tango_single = true,
	item_flask = true,
	item_clarity = true,
	item_enchanted_mango = true,
	item_faerie_fire = true,
	item_greater_faerie_fire = true,
	item_cheese = true,
	item_block_of_cheese = true,
	item_royale_with_cheese = true,
	item_aegis = true,
	item_refresher_shard = true,
	item_tpscroll = true,
	item_bottle = true,
	item_blood_grenade = true,
	item_dust = true,
	item_smoke_of_deceit = true,
	item_ward_observer = true,
	item_ward_sentry = true,
	item_ward_dispenser = true,
	item_famango = true,
	item_great_famango = true,
	item_greater_famango = true,
	item_madstone_bundle = true,
	item_furion_gold_bag = true,
	item_halloween_candy_corn = true,
}

function B.current_round()
	if not Engine.IsInGame() or Engine.GetLevelNameShort() ~= "camp" then return 0 end
	local sh = __require("assets.dc_shared")
	local t = os.clock()
	if not (B._gm and Entities.Contains(B._gm)) and t >= (B._gm_scan or 0) then
		B._gm_scan = t + 4
		B._gm, B._plan_pref_hk, B._plan_prefs = nil, nil, nil
		for _, e in pairs(__require("assets.dc_fight").entities()) do
			if Entities.Contains(e) and Entity.GetClassName(e) == "CDOTA_DarkCarnival_GameMode" then B._gm = e break end
		end
	end
	local r = (B._gm and Entities.Contains(B._gm)) and Entity.GetField(B._gm, "m_nCurrentRoundNumber") or nil
	if type(r) == "number" and r > 0 then
		if sh then sh.round_num = r end
		return r
	end
	return sh and type(sh.round_num) == "number" and sh.round_num or 0
end

function B.is_final_shop()
	return B.current_round() >= 13
end

function B.is_late_shop()
	return B.current_round() >= 10
end

function B.max_items_cap()
	return 6
end

function B.is_cap_item(name, item_ent)
	if not name or name == "" then return false end
	if B.CAP_EXEMPT[name] then return false end
	if name:find("^item_dark_carnival_relic_")
		or name:find("^item_dark_carnival_affix_")
		or name:find("^item_dark_carnival_souvenir_")
		or name:find("^item_dark_carnival_enchantment")
		or name:find("^item_dark_carnival_.*scroll")
		or name:find("^item_dc_.*scroll")
		or name:find("^item_dark_carnival_.*potion")
		or name:find("^item_dark_carnival_.*socket_tool")
		or name:find("^item_dark_carnival_.*tome")
		or name:find("^item_dc_.*tome")
		or name:find("^item_tome_")
		or name:find("^item_tier%d+_token")
		or name:find("^item_recipe_") then
		return false
	end
	if item_ent then
		local ok_r, is_rec = pcall(Item.IsRecipe, item_ent)
		if ok_r and is_rec then return false end
	end
	return true
end

function B.owned_cap_count(state)
	if state and state.cap_items ~= nil then return state.cap_items end
	local hero = Heroes.GetLocal()
	if not hero then return 0 end
	local n = 0
	for slot = 0, 5 do
		local it = NPC.GetItemByIndex(hero, slot)
		if it and B.is_cap_item(Ability.GetName(it), it) then
			n = n + 1
		end
	end
	return n
end

function B.has_pending_upgrades(state, v)
	local counts = state and state.counts
	if not counts then return false, 0 end
	local bwr = (v and v.data and v.data.wr) or 0.5
	local upg_cnt = 0
	local boot_br = B.owned_boot_branch(counts)
	for owned, cnt in pairs(counts) do
		if cnt > 0 and B.is_cap_item(owned) then
			local oc = B.item_cost(owned, 0)
			local od = ITEM_DATA[owned]
			local is_boot = od and od.boots == true
			local is_raw_or_semi = B.is_raw_component(owned) or (B.SEMI_COMPONENTS and B.SEMI_COMPONENTS[owned] == true)
			local found_upg = false
			for parent, pd in pairs(ITEM_DATA) do
				if parent ~= owned and pd and pd.parts and #pd.parts > 0
					and not B.NEVER_BUY[parent] and not B.EARLY_JUNK[parent]
					and not (B.REMOVED_742 and B.REMOVED_742[parent])
					and not (parent == "item_trident" and ITEM_DATA.item_dc_trident) then
					local pc = B.item_cost(parent, 0)
					if pc > oc + 250 then
						local boot_conflict = pd.boots == true and boot_br ~= nil
							and (B.is_wrong_boot_sibling(owned, boot_br, counts) or B.is_wrong_boot_sibling(parent, boot_br, counts))
						local uses_owned = false
						if not boot_conflict then
							for _, part in ipairs(pd.parts) do
								if B.same_item(part, owned) then uses_owned = true; break end
							end
						end
						if uses_owned then
							local in_path = v and v.path and B.path_step(v, parent) ~= nil
							local in_smart = v and v.smart_core and B.smart_step(v, parent) ~= nil
							local in_plan = B.plan_index(parent) ~= nil
							local it = v and B.item_stat(v, parent)
							local solid_stat = it and (it.n or 0) >= 20 and (it.rate or 0) >= 0.08
								and (it.wr or 0) >= bwr - 0.025
							local boot_upg = (is_boot or owned == "item_mask_of_madness" or owned == "item_armlet") and pd.boots == true and pc >= 2400
							if in_path or in_smart or in_plan or solid_stat or boot_upg or (is_raw_or_semi and pc >= 2000) or (oc < 2400 and pc >= 3400) then
								found_upg = true
								break
							end
						end
					end
				end
			end
			if found_upg then upg_cnt = upg_cnt + 1 end
		end
	end
	return upg_cnt > 0, upg_cnt
end

function B.build_phase(state, v)
	if state and state._ph then return state._ph, state._ph_n end
	local ph, n = "affixes", 0
	if B.owned_cap_count(state) < B.max_items_cap() then
		ph = "build"
	else
		local has_upg, upg_cnt = B.has_pending_upgrades(state, v)
		if has_upg then ph, n = "upgrade", upg_cnt end
	end
	if state then state._ph, state._ph_n = ph, n end
	return ph, n
end

function B.effective_owned_parts(offer, counts)
	local row_n = 0
	local inv_n = 0
	local rem = {}
	if counts then
		for k, v in pairs(counts) do if v > 0 then rem[k] = v end end
	end
	for _, pt in ipairs((offer and offer.parts) or {}) do
		if pt.owned then row_n = row_n + 1 end
		if pt.item and not pt.recipe and counts then
			for oname, cnt in pairs(rem) do
				if cnt > 0 and B.same_item(oname, pt.item) then
					rem[oname] = cnt - 1
					inv_n = inv_n + 1
					break
				end
			end
		end
	end
	return math.max(row_n, inv_n)
end

local ACH = __require("assets.dc_ach")

function B.relic_part_map()
	local n = 0
	for _ in pairs(ACH.RELIC_ITEMS) do n = n + 1 end
	if B._relic_part_map and B._relic_part_map_n == n then return B._relic_part_map end
	local map = {}
	for relic in pairs(ACH.RELIC_ITEMS) do
		local rd = ITEM_DATA[relic]
		if rd and type(rd.parts) == "table" then
			local seen_p = {}
			for _, p in ipairs(rd.parts) do
				if not p:find("^item_recipe_") and not seen_p[p] then
					seen_p[p] = true
					local lst = map[p]
					if not lst then lst = {}; map[p] = lst end
					lst[#lst + 1] = relic
				end
			end
		end
	end
	B._relic_part_map, B._relic_part_map_n = map, n
	return map
end

function B.target_relic_part(item, counts)
	if not (ACH.relic_mode() and item) then return nil, 0, 0 end
	if item:find("^item_recipe_") or B.NEVER_BUY[item] then return nil, 0, 0 end
	local rmap = B.relic_part_map()
	local rel_list = rmap[item]
	if not rel_list then
		local alt = item:find("^item_dc_") and ("item_" .. item:sub(9)) or nil
		rel_list = alt and rmap[alt] or nil
		if not rel_list then return nil, 0, 0 end
	end
	local best_relic, best_sib, best_tot = nil, -1, 99
	for _, relic in ipairs(rel_list) do
		local owned_rel = counts and (B.same_count(counts, relic) > 0) or (B.count_owned(relic) > 0)
		local rd = ITEM_DATA[relic]
		if ACH.is_target_relic(relic) and not owned_rel and rd and type(rd.parts) == "table" then
			local need_this, sib_owned, non_rec = 0, 0, 0
			for _, p in ipairs(rd.parts) do
				if not p:find("^item_recipe_") then
					non_rec = non_rec + 1
					if B.same_item(p, item) then
						need_this = need_this + 1
					elseif counts and B.same_count(counts, p) > 0 then
						sib_owned = sib_owned + 1
					end
				end
			end
			local have_this = counts and B.same_count(counts, item) or B.count_owned(item)
			if need_this > 0 and have_this < need_this
				and (B.item_cost(item, 0) >= 600 or item:find("^item_dc_") or sib_owned > 0)
				and (sib_owned > best_sib or (sib_owned == best_sib and non_rec < best_tot)) then
				best_relic, best_sib, best_tot = relic, sib_owned, non_rec
			end
		end
	end
	return best_relic, math.max(0, best_sib), best_tot
end

function B.cap_allows(item, consumed_n, state, is_core, cost, has_pair, is_pinned, view, is_orb)
	if not B.is_cap_item(item) then return true end
	local bp_free0 = (state and state.bp_free) or 0
	if is_orb and B.orb_on() and bp_free0 >= 1 and not B.is_raw_component(item) and not B.EARLY_JUNK[item] then return true end
	if ACH.is_target_relic(item) and B.count_owned(item) == 0
		and ((state and (state.free or 0) > 0) or bp_free0 >= 1 or B.is_final_shop()) then
		return true
	end
	local cap = B.max_items_cap()
	local cur = B.owned_cap_count(state)
	local cn = consumed_n or 0
	if cn >= 1 then return true end
	local rp_relic, rp_sib = B.target_relic_part(item, state and state.counts)
	if rp_relic and (cur < cap or (bp_free0 >= 1 and (rp_sib > 0 or item:find("^item_dc_") ~= nil))) then
		return true
	end
	if cur >= cap then
		local pair_p, auto_comb, _, miss_other = B.pair_upgrade_info(item, state and state.counts, view)
		if auto_comb then return true end
		local bp_free = (state and state.bp_free) or 0
		if cur <= cap and bp_free >= 1 and ((pair_p ~= nil and (miss_other or 0) <= 1) or has_pair) then
			return true
		end
		return false
	end
	if cur == cap - 1 then
		local d = ITEM_DATA[item]
		local full_c = B.item_cost(item, cost)
		if is_core or has_pair or is_pinned or (full_c or 0) >= 1800 or (cost or 0) >= 1800 or (d and d.boots) then
			return true
		end
		return false
	end
	return true
end

function B.count_equipped(state, name, c, item)
	if B.is_cap_item(name, item) then state.cap_items = state.cap_items + 1 end
	if B.SURVIVAL[name] and c >= 1400 then state.surv_owned = state.surv_owned + 1 end
	if c >= 1200 and not B.EARLY_JUNK[name] and not B.is_raw_component(name) then
		state.real_items = state.real_items + 1
	end
end

local function inventory_state(prof, v)
	local hero = Heroes.GetLocal()
	local state = {equipped = {}, backpack = {}, counts = {}, free = 6, bp_free = 3, surv_owned = 0, real_items = 0, cap_items = 0, empty_sockets = 0}
	if not hero then return state end
	local raw_slots = {}
	for slot = 0, 8 do
		local item = NPC.GetItemByIndex(hero, slot)
		if item then
			local name = Ability.GetName(item)
			local ok_c, ic = pcall(Item.GetCost, item)
			local c = B.item_cost(name, (ok_c and tonumber(ic)) or 1500)
			raw_slots[#raw_slots + 1] = {slot = slot, name = name, cost = c, item = item}
			state.counts[name] = (state.counts[name] or 0) + 1
			if slot <= 5 then B.count_equipped(state, name, c, item) end
		end
	end
	local gkey = B.inv_signature() .. "#" .. tostring(B.tool_revision or 0)
	local gc = B._inv_grid_c
	local gview
	if gc and gc.key == gkey and os.clock() < gc.until_t then
		gview = gc.view
	else
		gview = B.read_grid and B.read_grid(true) or nil
		if gview then B._inv_grid_c = {key = gkey, until_t = os.clock() + 0.5, view = gview} end
	end
	if gview and gview.cells then
		for _, cell in ipairs(gview.cells) do
			if (cell.slot or 9) <= 5 then
				for _, sock in ipairs(cell.sockets or {}) do
					if sock.empty then state.empty_sockets = state.empty_sockets + 1
					elseif B.orb_on() and B.orb_affix(sock) then
						state.orb_slots = state.orb_slots or {}
						state.orb_slots[cell.slot] = true
					end
				end
			end
		end
	end
	local seen = {}
	for _, r in ipairs(raw_slots) do
		local name = r.name
		local copies = seen[name] or 0
		seen[name] = copies + 1
		local bw = item_worth(name, prof, copies, r.cost) or math.max(r.cost, 1500)
		local tmp_cnt = state.counts[name]
		state.counts[name] = copies
		local mult = B.build_mult(name, v, state.counts, 6, state.surv_owned, prof, r.cost)
		state.counts[name] = tmp_cnt
		local d = ITEM_DATA[name]
		local entry = {
			slot = r.slot,
			name = name,
			cost = r.cost,
			base = bw,
			mult = mult,
			value = bw * math.max(mult, 0.35) + ((state.orb_slots and state.orb_slots[r.slot]) and 60000 or 0),
			boots = d and d.boots == true or false,
			survival = B.SURVIVAL[name] == true,
			raw = B.is_semi_component(name),
		}
		if r.slot <= 5 then
			state.equipped[#state.equipped + 1] = entry
		else
			state.backpack[#state.backpack + 1] = entry
		end
	end
	state.free = 6 - #state.equipped
	state.bp_free = math.max(0, 3 - #state.backpack - (B.orb_on() and 1 or 0))
	return state
end

local function slot_tax(free_after)
	if free_after >= 4 then return 120 end
	if free_after == 3 then return 260 end
	if free_after == 2 then return 440 end
	return 620
end

function B.match_consumed(consumed, state)
	local used_eq, used_bp, lost, main_freed, bp_freed, used_n = {}, {}, 0, 0, 0, 0
	local consumed_max_c, consumed_boot_c = 0, 0
	local function consumed_loss(e)
		local cur_val = math.min(e.value, e.base or e.value)
		if e.boots and e.cost <= 550 then return cur_val * 0.85 end
		if e.raw then return cur_val * 0.78 end
		return cur_val * 0.90
	end
	local function note_cost(e)
		if e.cost > consumed_max_c then consumed_max_c = e.cost end
		if e.boots and e.cost > consumed_boot_c then consumed_boot_c = e.cost end
	end
	for _, part in ipairs(consumed or {}) do
		local matched = false
		for i, e in ipairs(state.equipped) do
			if not used_eq[i] and B.same_item(e.name, part) then
				used_eq[i], lost, main_freed, used_n, matched = true, lost + consumed_loss(e), main_freed + 1, used_n + 1, true
				note_cost(e)
				break
			end
		end
		if not matched then
			for i, e in ipairs(state.backpack) do
				if not used_bp[i] and B.same_item(e.name, part) then
					used_bp[i], lost, bp_freed, used_n = true, lost + consumed_loss(e), bp_freed + 1, used_n + 1
					note_cost(e)
					break
				end
			end
		end
	end
	return used_eq, used_bp, lost, main_freed, bp_freed, used_n, consumed_max_c, consumed_boot_c
end

local function slot_change(item, consumed, state, prof, v, fallback_cost, is_pinned)
	local c = B.item_cost(item, fallback_cost)
	local bw = item_worth(item, prof, state.counts[item], c)
	if not bw then
		if v and ((v.path and v.path[item]) or (v.items and v.items[item])) and c > 0 then
			bw = c * 0.95
		else
			return -9999, 0, nil, {}, {}, nil, 0, "unknown", false
		end
	end
	local used_eq, used_bp, lost, main_freed, bp_freed, used_n, consumed_max_c, consumed_boot_c = B.match_consumed(consumed, state)
	local eff_free = state.free + main_freed
	local mult, tag, is_core = B.build_mult(item, v, state.counts, eff_free, state.surv_owned, prof, c, main_freed > 0 or bp_freed > 0, consumed_max_c, bw)

	local c_parent, _, c_depth, c_boot_parent = B.core_part_of(item, v, state.counts)
	local c_pair, pair_auto, pair_sib, pair_miss = B.pair_upgrade_info(item, state.counts, v)
	local is_instant_combine = (used_n == 0 and pair_auto == true and c_pair ~= nil)
	local is_stage_sibling = (used_n == 0 and not is_instant_combine and c_pair ~= nil and (pair_miss or 0) <= 1)
	local guided_tight = (c_parent ~= nil and c_depth == 1) or (c_pair ~= nil and (pair_miss or 99) <= 1)
	local is_ach_r = ACH.is_target_relic(item) and B.count_owned(item) == 0
	local ach_rp, ach_rp_sib = B.target_relic_part(item, state.counts)
	if not is_ach_r and not B.cap_allows(item, used_n, state, is_core, c, c_pair ~= nil, is_pinned, v, B.cap_orb == item) then
		return -9999, bw * mult, nil, used_eq, used_bp, nil, mult, tag .. "+cap", is_core, used_n
	end

	local min_mult = ((used_n > 0 or is_instant_combine) and not B.EARLY_JUNK[item] and not B.NEVER_BUY[item]) and 0.68
		or (is_stage_sibling and not B.EARLY_JUNK[item] and not B.NEVER_BUY[item] and 0.74 or 0.78)
	if is_ach_r then
		min_mult = 0.0
		if mult < 0.85 then mult = 0.85 end
	elseif ach_rp then
		min_mult = 0.35
		if mult < 0.76 then mult = 0.76 end
	end
	if mult < min_mult and (used_n or 0) >= 2 and consumed_max_c >= 1200 and not B.EARLY_JUNK[item] and not B.NEVER_BUY[item] then
		mult = min_mult
	end
	if mult < min_mult then
		return -c - 500, bw * mult, nil, used_eq, used_bp, nil, mult, tag, false, used_n
	end
	local is_guided_step = (not B.is_raw_component(item)) and ((c_parent ~= nil and c_depth == 1) or c_pair ~= nil)
	local eff_bw = is_guided_step and math.max(bw, c * 0.92) or bw
	if is_instant_combine then
		local pc = B.item_cost(c_pair, 0)
		local pw = item_worth(c_pair, prof, 0, pc) or pc
		local sc_sib = pair_sib and B.item_cost(pair_sib, 0) or 0
		eff_bw = math.max(eff_bw, pw - sc_sib * 0.88, c * 0.96)
	elseif is_stage_sibling then
		eff_bw = math.max(eff_bw, c * 0.90)
	end
	local worth = eff_bw * mult

	local data = ITEM_DATA[item]
	local is_boots = data and data.boots == true
	local boots_left = 0
	for i, e in ipairs(state.equipped) do
		if not used_eq[i] and e.boots then boots_left = boots_left + 1 end
	end

	local out
	if is_boots then
		for i, e in ipairs(state.equipped) do
			if not used_eq[i] and e.boots and (not out or e.value < state.equipped[out].value) then out = i end
		end
	end
	local bypass_full = is_instant_combine
		or (is_stage_sibling and (state.bp_free + bp_freed) >= 1 and (state.cap_items or 0) <= B.max_items_cap())
		or (guided_tight and (state.bp_free + bp_freed) >= 1)
		or ((is_ach_r or (ach_rp ~= nil and (ach_rp_sib or 0) > 0)) and (state.bp_free + bp_freed) >= 1)
	if not out and state.free + main_freed <= 0 and not bypass_full then
		for i, e in ipairs(state.equipped) do
			if not used_eq[i] and not (e.boots and boots_left <= 1) then
				if not out or e.value < state.equipped[out].value then out = i end
			end
		end
		local rep = out and state.equipped[out]
		if not rep then
			return -9999, worth, nil, used_eq, used_bp, nil, mult, tag .. "+full", is_core
		end
		local cur_money = state.money or gold() or 0
		local rich = cur_money >= 6000
		local rep_is_endgame = (not rep.raw) and rep.cost >= 4200 and (rep.mult or 1) >= 0.90
		local rep_too_high = rep_is_endgame
			or (not rich and (not rep.raw) and rep.cost >= 3200 and (rep.mult or 1) >= 0.78)
		local min_diff = rich and (((not rep.raw) and rep.cost >= 3200) and 1500 or 900) or 1350
		local strong_new = is_boots or is_core or guided_tight or (rich and mult >= 0.92 and c >= 2800) or (mult >= 0.95 and c >= 3200)
		local mid_core_ok = (not ((not rep.raw) and rep.cost >= 3200)) or is_core or is_boots or guided_tight
		local rep_junk = not B.is_cap_item(rep.name)
		if not rep_junk and ((state.bp_free + bp_freed <= 0) or (rep_too_high and not is_boots)
			or not strong_new or not mid_core_ok or (worth - rep.value < min_diff)) then
			return -9999, worth, rep, used_eq, used_bp, out, mult, tag .. "+full", is_core
		end
	end

	local replaced = out and state.equipped[out]
	local upg_bonus = 0
	local late_maxing = (state.cap_items or 0) >= 5 or (state.real_items or 0) >= 4
	if used_n > 0 then
		if is_boots then
			upg_bonus = consumed_boot_c >= 900 and 1200 or 900
		else
			if main_freed > 0 then
				upg_bonus = upg_bonus + (mult >= 0.95 and (late_maxing and 1250 or 950) or 700) * main_freed
			end
			if bp_freed > 0 then
				upg_bonus = upg_bonus + (mult >= 0.90 and (late_maxing and 900 or 550) or 350) * bp_freed
			end
			if consumed_max_c >= 1800 and c >= 3500 then
				upg_bonus = upg_bonus + (late_maxing and 600 or 400)
			end
			if used_n >= 2 then
				upg_bonus = upg_bonus + 750 * (used_n - 1)
			end
		end
	end
	if c_pair and used_n == 0 then
		if is_instant_combine then
			upg_bonus = upg_bonus + (late_maxing and 1300 or 920)
		elseif is_stage_sibling then
			upg_bonus = upg_bonus + (late_maxing and 680 or 460)
		else
			upg_bonus = upg_bonus + (late_maxing and 460 or 340)
		end
	end
	local tax = (main_freed == 0 and not replaced and not bypass_full) and slot_tax(state.free) or 0
	if tax > 0 then
		if is_boots and boots_left == 0 then
			tax = tax * 0.20
		elseif is_guided_step then
			tax = tax * ((c_boot_parent or c_pair) and 0.12 or 0.35)
		end
	end
	local rep_loss = 0
	if replaced then
		local keep_part = not is_boots and B.core_part_of(replaced.name, v, state.counts) ~= nil
		rep_loss = keep_part and (replaced.value * 0.78) or replaced.value
	end
	local core_bonus = is_core and 430 or 0
	local gain = worth - lost - rep_loss + upg_bonus - tax + core_bonus
	if gain > 0 and mult >= 1 and not is_pinned and not is_ach_r and not ach_rp
		and (item == "item_bloodstone" or item == "item_octarine_core" or item == "item_dc_trident")
		and not B.NEVER_BUY[item] and B.same_count(state.counts, item) == 0 then
		if B.veno_d5 and B.veno_d5() then
			if item ~= "item_dc_trident" then gain = gain * 1.06 end
			gain = gain * 1.04
		end
	end
	return gain, worth, replaced, used_eq, used_bp, out, mult, tag, is_core, used_n, is_instant_combine and c_pair
end

local function place_purchase(item, state, fallback_cost, worth, mult, used_eq, used_bp, out)
	local kept_eq, kept_bp, occupied = {}, {}, {}
	local moved
	for i, e in ipairs(state.equipped) do
		if used_eq[i] then
			state.counts[e.name] = math.max(0, (state.counts[e.name] or 1) - 1)
		elseif out == i then
			moved = e
		else
			kept_eq[#kept_eq + 1] = e
			occupied[e.slot] = true
		end
	end
	for i, e in ipairs(state.backpack) do
		if used_bp[i] then
			state.counts[e.name] = math.max(0, (state.counts[e.name] or 1) - 1)
		else
			kept_bp[#kept_bp + 1] = e
			occupied[e.slot] = true
		end
	end
	local function vacant(first, last)
		for slot = first, last do if not occupied[slot] then return slot end end
	end
	local bp_slot = vacant(6, 8)
	if moved and bp_slot then
		moved.slot = bp_slot
		kept_bp[#kept_bp + 1] = moved
	elseif moved then
		occupied[moved.slot] = true
		kept_eq[#kept_eq + 1] = moved
	end
	local slot = vacant(0, 5) or bp_slot
	if not slot then return false end
	local c = B.item_cost(item, fallback_cost)
	local d = ITEM_DATA[item]
	local entry = {
		slot = slot,
		name = item,
		cost = c,
		base = worth / math.max(mult or 1, 0.35),
		mult = mult or 1,
		value = worth,
		boots = d and d.boots == true or false,
		survival = B.SURVIVAL[item] == true,
		raw = B.is_semi_component(item),
	}
	local target = slot <= 5 and kept_eq or kept_bp
	target[#target + 1] = entry
	state.counts[item] = (state.counts[item] or 0) + 1
	state.equipped, state.backpack = kept_eq, kept_bp
	state.free, state.bp_free = 6 - #kept_eq, math.max(0, 3 - #kept_bp - (B.orb_on() and 1 or 0))
	state.cap_items, state.real_items, state.surv_owned = 0, 0, 0
	for _, e in ipairs(kept_eq) do B.count_equipped(state, e.name, e.cost) end
	return true
end

local function apply_purchase(item, consumed, state, prof, v, fallback_cost)
	local _, worth, _, used_eq, used_bp, out, mult, _, _, _, parent = slot_change(item, consumed, state, prof, v, fallback_cost)
	if parent then
		local parts, matched = {}, false
		for _, name in ipairs(ITEM_DATA[parent].parts) do
			if not matched and B.same_item(name, item) then matched = true
			else parts[#parts + 1] = name end
		end
		used_eq, used_bp = B.match_consumed(parts, state)
		item = parent
		worth = item_worth(item, prof, 0, B.item_cost(item, fallback_cost)) or worth
		mult = 1
	end
	return place_purchase(item, state, fallback_cost, worth, mult, used_eq, used_bp, out)
end

local TITLE_OF_ITEM = {}
for title, item in pairs(ITEM_BY_TITLE) do
	if not title:find("[\128-\255]") then TITLE_OF_ITEM[item] = title_case(title) end
end

local function item_title(item)
	if not item then return "?" end
	if TITLE_OF_ITEM[item] then return TITLE_OF_ITEM[item] end
	local text = item:gsub("^item_", ""):gsub("^dc_", ""):gsub("^dark_carnival_relic_", ""):gsub("_", " ")
	return title_case(text)
end


local shop = {offers = {}, specials = {scrolls = {}, offers = {}}, counts = {}, next = 0, money = 0, lines = {}, profile_enabled = false,
	profile = {report_at = 0, read_total = 0, read_peak = 0, read_count = 0, draw_total = 0, draw_peak = 0, draw_count = 0}}

do
	local function profile_start()
		if not shop.profile_enabled then return nil end
		if shop.profile.report_at == 0 then shop.profile.report_at = os.clock() + 5 end
		return os.clock()
	end

	local function profile_finish(kind, started)
		if not started then return end
		local profile = shop.profile
		local elapsed = os.clock() - started
		local total_key, peak_key, count_key = kind .. "_total", kind .. "_peak", kind .. "_count"
		profile[total_key] = profile[total_key] + elapsed
		profile[peak_key] = math.max(profile[peak_key], elapsed)
		profile[count_key] = profile[count_key] + 1
		local now = os.clock()
		if now >= profile.report_at then
			local reads, draws = math.max(profile.read_count, 1), math.max(profile.draw_count, 1)
			print(string.format("[Build Helper Perf] read avg %.2f max %.2f ms (%d), draw avg %.2f max %.2f ms (%d)",
				profile.read_total / reads * 1000, profile.read_peak * 1000, profile.read_count,
				profile.draw_total / draws * 1000, profile.draw_peak * 1000, profile.draw_count))
			profile.report_at = now + 5
			profile.read_total, profile.read_peak, profile.read_count = 0, 0, 0
			profile.draw_total, profile.draw_peak, profile.draw_count = 0, 0, 0
		end
	end

	shop.profile_start, shop.profile_finish = profile_start, profile_finish
end

function B.shop_panel_visible(force)
	local tc = os.clock()
	if not force and B._shop_vis_t and tc < B._shop_vis_t then return B._shop_vis_v end
	local root = find("CustomUIRoot")
	local vis = false
	if root then
		local ok_sh, shop_is_open = pcall(B._pclass, root, "ShopIsOpen")
		if ok_sh and shop_is_open then
			vis = true
			local frame = find("ShopFrame", true)
			if frame then
				local ok_v, fv = pcall(B._pvis, frame)
				if ok_v and not fv then vis = false end
			end
		end
	end
	B._shop_vis_v = vis
	B._shop_vis_t = tc + ((vis or dialog ~= nil) and 0.06 or 0.14)
	return vis
end

function B.npc_panel_visible(panel, force)
	local tc = os.clock()
	if not force and B._npc_vis_t and tc < B._npc_vis_t and (panel == nil or panel == B._npc_vis_p) then
		return B._npc_vis_v
	end
	panel = panel or find("EventNPCDialog")
	local vis = false
	if type(panel) == "userdata" or type(panel) == "table" then
		local ok_val, val = pcall(B._pvalid, panel)
		if ok_val and val then
			local ok_v, pvis = pcall(B._pvis, panel)
			local ok_a, act = pcall(B._pclass, panel, "EventDialogActive")
			if ok_v and pvis and ok_a and act then
				local pr = bounds(panel)
				if not pr or (pr.w > 4 and pr.h > 4) then vis = true end
			end
		end
	end
	B._npc_vis_p = panel
	B._npc_vis_v = vis
	B._npc_vis_t = tc + ((vis or dialog ~= nil) and 0.06 or 0.14)
	return vis
end

local function recover_dialog()
	local t_now = os.clock()
	if t_now < (B._recover_next or 0) then return end
	B._recover_next = t_now + (dialog and 0.10 or 0.14)
	local shop_vis = B.shop_panel_visible()
	if dialog and dialog.npc == SHOPKEEPER then
		if not shop_vis and t_now - (dialog.opened or 0) > 0.35 then
			dialog = nil
			shop.offers, shop.specials, shop.picked = {}, {scrolls = {}, offers = {}}, {}
		end
		return
	end
	local panel = find("EventNPCDialog")
	local npc_vis = B.npc_panel_visible(panel)
	if dialog then
		if not npc_vis and t_now - (dialog.opened or 0) > 0.35 then
			dialog = nil
			Config.WriteString("dc_shared", "npc_pick", "")
		end
		return
	end
	if shop_vis then
		if B.shop_done_at and t_now - B.shop_done_at < 3.8 then return end
		local sh = __require("assets.dc_shared")
		dialog = {npc = SHOPKEEPER, entindex = sh and sh.shop_entindex or nil, opened = t_now}
		return
	end
	if not npc_vis or not panel then return end
	local ok_c, classes = pcall(panel.GetClassList, panel)
	for _, class in ipairs(ok_c and classes or {}) do
		if class:find("^npc_dota_dark_carnival_") then dialog = {npc = class, opened = t_now} end
	end
end

local function shop_open()
	recover_dialog()
	return dialog ~= nil and dialog.npc == SHOPKEEPER and B.shop_panel_visible()
end

local function card_option(offer, prof, v, init_state)
	local consumed, parts_sum, unowned_all_priced = {}, 0, true
	local rem_inv = {}
	if init_state and init_state.counts then
		for k, cnt in pairs(init_state.counts) do if cnt > 0 then rem_inv[k] = cnt end end
	end
	for _, part in ipairs(offer.parts) do
		if part.owned and part.item then
			consumed[#consumed + 1] = part.item
			for ok, ocnt in pairs(rem_inv) do
				if ocnt > 0 and B.same_item(ok, part.item) then rem_inv[ok] = ocnt - 1; break end
			end
		end
	end
	local dual_n, dual_used, dual_parts = nil, false, {}
	local dual_set = B.DISASM_FOR[offer.item]
	if dual_set then
		for k, cnt in pairs(rem_inv) do
			if cnt > 0 and not dual_n and dual_set[k] and B.dual_blocks_trident(k, v) and B.free_total_slots() >= 1 and ITEM_DATA[k] and ITEM_DATA[k].parts then
				dual_n = k
				for _, p in ipairs(ITEM_DATA[k].parts) do dual_parts[p] = true end
			end
		end
	end
	for _, part in ipairs(offer.parts) do
		if not part.owned then
			local inv_match = nil
			if part.item and not part.recipe then
				for ok, ocnt in pairs(rem_inv) do
					if ocnt > 0 and B.same_item(ok, part.item) then inv_match = ok; break end
				end
			end
			if inv_match then
				rem_inv[inv_match] = rem_inv[inv_match] - 1
				consumed[#consumed + 1] = part.item
				part.owned = true
			elseif dual_n and part.item and not part.recipe and dual_parts[part.item] then
				dual_parts[part.item] = nil
				part.owned = true
				if not dual_used then
					dual_used = true
					rem_inv[dual_n] = rem_inv[dual_n] - 1
					consumed[#consumed + 1] = dual_n
				end
			elseif part.price and part.price > 0 then
				parts_sum = parts_sum + part.price
			else
				unowned_all_priced = false
			end
		end
	end
	local cost = parts_sum
	if offer.price and offer.price > 0 then
		cost = offer.price
		if unowned_all_priced and parts_sum > cost then cost = parts_sum end
	end
	offer.parts_sum = unowned_all_priced and parts_sum or cost

	local aug_pos, aug_neg, has_great_aug, best_fit = 0, 0, false, nil
	local fit_rank = {curse = 4, great = 3, good = 2, weak = 1, bad = 0}
	offer.orb = nil
	for _, aug in ipairs(offer.augments) do
		local aw, _, is_great = augment_worth(aug, offer.item, prof, v, init_state)
		if aug.orb then offer.orb = true end
		aug.worth = aw
		if aw >= 0 then
			aug_pos = aug_pos + aw
			if is_great or aug.fit == "great" then has_great_aug = true end
		else
			aug_neg = aug_neg + aw
		end
		if aug.fit and (not best_fit or (fit_rank[aug.fit] or 0) > (fit_rank[best_fit] or 0)) then
			best_fit = aug.fit
		end
	end
	offer.cost, offer.aug_total, offer.aug_fit = cost, aug_pos + aug_neg, best_fit
	offer.worth = function(state)
		if (B.dual_blocks_trident(offer.item, v) or B.eats_reserved(offer.item, v)) and not (offer.aug_fit == "great" or (cost > 0 and offer.aug_total >= cost * 0.5)) then return -9999 end
		B.cap_orb = offer.orb and offer.item or nil
		local gain, _, replaced, _, _, _, mult, tag, is_core, used_n = slot_change(offer.item, consumed, state, prof, v, cost, offer.pinned)
		B.cap_orb = nil
		local pair_p_co, pair_auto_co = B.pair_upgrade_info(offer.item, state and state.counts, v)
		offer.tag, offer.mult, offer.is_core = tag, mult, is_core
		offer.pair_target = pair_p_co
		offer.is_upgrade = (used_n or 0) > 0 or pair_auto_co == true
		offer.is_boots_upgrade = offer.is_upgrade and ((ITEM_DATA[offer.item] and ITEM_DATA[offer.item].boots == true) or (pair_p_co ~= nil and ITEM_DATA[pair_p_co] and ITEM_DATA[pair_p_co].boots == true) or false)
		local min_m = offer.is_upgrade and 0.68 or (has_great_aug and 0.74 or 0.78)
		local ach_relic = ACH.is_target_relic(offer.item) and offer.aug_fit ~= "curse" and B.count_owned(offer.item) == 0
		local ach_rp, ach_rp_sib = nil, 0
		if not ach_relic and offer.aug_fit ~= "curse" then
			ach_rp, ach_rp_sib = B.target_relic_part(offer.item, state and state.counts)
		end
		offer.is_ach_relic = ach_relic
		offer.is_ach_relic_part = ach_rp ~= nil
		if ach_relic then
			min_m = 0.0
			offer.tag = "ach_relic"
		elseif ach_rp then
			min_m = 0.35
			offer.tag = "ach_part->" .. tostring(ach_rp):gsub("^item_dc_", ""):gsub("^item_", "")
		end
		if offer.orb then min_m = 0.0 end
		if mult < min_m then return gain + aug_neg * 1.65, replaced end
		if aug_neg < 0 and not is_core and mult < 1.15 then
			return gain + aug_pos * 0.45 + aug_neg * 1.95 - 450, replaced
		end
		local commit_bonus = 0
		if gain > -5000 and (mult or 0) >= 0.82 then
			local _, owned_real_c = B.card_part_counts(offer)
			local is_started = (owned_real_c or 0) > 0 or (B.crafted_items and B.crafted_items[offer.item] == true)
			if is_started then commit_bonus = commit_bonus + 420 end
			if offer.pinned then
				commit_bonus = commit_bonus + 360
				if state and (state.free or 0) == 1 then commit_bonus = commit_bonus + 280 end
			end
		end
		if ach_relic then
			local rnd = B.current_round() or 0
			local real_n = state and (state.real_items or 0) or 0
			if B.is_final_shop() then
				commit_bonus = commit_bonus + 4200
			elseif not replaced then
				commit_bonus = commit_bonus + ((rnd >= 3 or real_n >= 1 or offer.is_upgrade or offer.pinned) and 3200 or 1650)
			elseif rnd >= 5 then
				commit_bonus = commit_bonus + 2400
			end
		elseif ach_rp then
			commit_bonus = commit_bonus + (ach_rp_sib > 0 and 2100 or 1250)
		end
		local aug_scale
		if mult >= 1.05 then
			aug_scale = has_great_aug and 1.20 or 1.02
		elseif mult >= 0.85 then
			aug_scale = has_great_aug and 0.88 or 0.78
		elseif has_great_aug or offer.is_upgrade then
			aug_scale = 0.55
		else
			aug_scale = 0.15
		end
		return gain + commit_bonus + aug_pos * aug_scale + aug_neg * 1.45, replaced
	end
	offer.apply = function(state) return apply_purchase(offer.item, consumed, state, prof, v, cost) end
	return offer
end

B.COLLECTION_SOUV = {
	arc_warden = {"flux_repulsor", "double_bubble", "blastfire_wraith", "attunement_core"},
	axe = {"raging_rotor", "red_mist_war_drum", "executioners_whetstone", "bloody_stew"},
	bex = {"bloated_bilesac", "fertile_wraps", "curse_whistle", "engorgers_orb"},
	crystal_maiden = {"frosty_locket", "miniature_igloo", "chilling_cane", "arctic_coat"},
	dark_seer = {"damathryx_belt", "quantum_knuckles", "ishkafels_kaleidoscope", "pocket_mirror"},
	dawnbreaker = {"gleaming_hammer", "sunward_armor", "pulsar_explosion", "solar_battery"},
	dazzle = {"dezun_charm", "gravediggers_cloak", "hexbloom_orchid", "nothl_sigil"},
	gyrocopter = {"rocket_rig", "aviators_radio", "napalm_array", "wingmans_badge"},
	hoodwink = {"seed_repeater", "bandits_net", "conifer_caltrops", "squirrel_scope"},
	invoker = {"frostbound_compass", "resounding_gong", "emberfall_gauntlets", "meteoric_lodestone", "solar_mirror"},
	keeper_of_the_light = {"celestial_saddle", "sanctified_shroud", "prayer_beads", "wizards_staff"},
	kez = {"adepts_talon", "kraws_old_faithful", "resonant_uchigatana", "shadowhawks_charm"},
	kunkka = {"sea_legs", "captains_wheel", "claddish_cutlass", "tiny_boat"},
	largo = {"bottomless_gullet", "frogling_flippers", "swan_song_score", "stomping_metronome"},
	legion_commander = {"pyrebrand", "bronze_legion_emblem", "stonehall_gauntlet", "commanders_warhorn"},
	lina = {"dancing_dragon", "brightest_core", "smoldering_soul", "splintered_bolt"},
	marci = {"porters_gauntlets", "springstep_boots", "royal_escort_sash", "tempest_wraps"},
	mars = {"boomstick", "total_rebuke", "legion_standard", "colosseum"},
	mirana = {"starcallers_sight", "moonlit_fletching", "moonstrider_saddle", "sunburst_quiver"},
	muerta = {"revenant_charm", "deadeye_flintlocks", "restless_round", "veilwalkers_shroud"},
	oracle = {"wheel_of_fortune", "fatespinners_threads", "pyromancers_flint", "false_prophets_manuscripts"},
	shredder = {"warped_saw", "barbed_plate", "whirlwind_rig", "lifeline_chain"},
	snapfire = {"spread_shooter", "sugarsnaps", "autocannon", "dragon_shells"},
	sniper = {"drum_magazine", "sawed_off_barrel", "training_scope", "flak_bombs"},
	spirit_breaker = {"frenzied_whistle", "imperators_regalia", "heavy_dice", "planeshifting_gauntlets"},
	techies = {"medic_spring", "spare_coil", "cluster_charge", "bombastic_ordnance"},
	troll_warlord = {"trick_hatchets", "berserkers_kit", "rage_band", "hypnotic_salts"},
	ursa = {"rampage_paws", "bear_scouts_sash", "dirty_claws", "sharp_shredders"},
	venomancer = {"miasma_fang", "serpent_locket", "nesting_urn", "spiteblood_gland"},
	void_spirit = {"dimensional_blade", "rift_aid_kit", "reverberating_gloves", "aether_echoes"},
	windrunner = {"sunbreeze_twine", "behemoths_sinew", "bladed_fletchettes", "scattering_prism"},
}
B.SOUV_RANGED = {side_gunner = true, admirals_cutlass = false, nishai_totem = false, dark_rift_scythe = false}
B.SOUV_CONFLICT = {berserkers_blood = "gorgons_gem", gorgons_gem = "berserkers_blood"}
B.SOUV_DISABLED = {unicycle = true, monkeys_paw = true, riftshadow_crystal = true}
B.RELIC_ROLE = {
	side_gunner = "phys", admirals_cutlass = "phys", dark_rift_scythe = "phys", berserkers_blood = "phys",
	gorgons_gem = "spell", aviators_radio = "spell", wingmans_badge = "spell", nishai_totem = "spell",
	supernova = "tank", veil_of_avernus = "tank", holy_persuasion = "summon", death_ward = "summon",
	chaotic_sacrifice = "summon", juxtapose = "summon", deploy_turrets = "summon",
	moon_glaive = "phys", blade_dance = "phys", tag_team = "phys", healing_hammer = "phys",
	napalm_array = "phys", gatling_core = "phys", lightning_hands = "phys", seed_repeater = "phys",
	kazurai_katana = "phys", tailwind = "phys", mark = "phys",
	chilling_cane = "spell", rocket_rig = "spell", arctic_coat = "spell", arcane_bolt = "spell", flak_bombs = "spell",
	aether_echoes = "spell", autocannon = "spell", wheel_of_fortune = "spell", ishkafels_kaleidoscope = "spell",
	aggrons_lucky_tibia = "spell", frostbite_skull = "spell", sun_beam = "spell", caustic_finale = "spell",
	barbed_plate = "tank", counter_helix = "tank", kraken_shell = "tank", bristleback = "tank",
	strygwyrs_tooth = "tank", jaw_of_the_vile = "tank", wild_raptors = "summon", froglings = "summon", bone_guard = "summon",
}
B.MOBILITY_ITEMS = {
	item_blink = "item_blink", item_arcane_blink = "item_arcane_blink", item_swift_blink = "item_swift_blink",
	item_overwhelming_blink = "item_overwhelming_blink", item_recipe_arcane_blink = "item_arcane_blink",
	item_recipe_swift_blink = "item_swift_blink", item_recipe_overwhelming_blink = "item_overwhelming_blink",
	item_wind_waker = "item_wind_waker", item_recipe_wind_waker = "item_wind_waker",
	item_cyclone = "item_cyclone", item_recipe_cyclone = "item_cyclone",
}
B.IMMOBILE_HEROES = {
	sniper = true, crystal_maiden = true, venomancer = true, dazzle = true, oracle = true, lina = true, muerta = true,
	keeper_of_the_light = true, gyrocopter = true, invoker = true, bex = true, axe = true, legion_commander = true,
	largo = true, dark_seer = true, kunkka = true, snapfire = true,
}
B.LARGO_CRITS = {"item_lesser_crit", "item_greater_crit", "item_dc_imp_claw", "item_imp_claw", "item_dc_khanda", "item_khanda"}
B.MOM_ITEMS = {"item_mask_of_madness", "item_dc_mask_of_madness", "item_slippers_of_the_abyss", "item_dc_slippers_of_the_abyss"}
B.AURA_FAMILY = {
	item_vladmir = "vladmir", item_ristuls_devotion = "vladmir", item_wraith_pact = "vladmir",
	item_mekansm = "greaves", item_guardian_greaves = "greaves",
	item_ancient_janggo = "bearing", item_boots_of_bearing = "bearing", item_dc_boots_of_bearing = "bearing",
	item_pipe = "pipe", item_crimson_guard = "crimson", item_assault = "assault", item_shivas_guard = "shiva",
}
B.UTILITY_KIND = {
	item_pipe = "magic", item_crimson_guard = "physical", item_mekansm = "heal", item_guardian_greaves = "heal",
	item_cyclone = "escape", item_wind_waker = "escape", item_force_staff = "escape", item_hurricane_pike = "escape",
	item_meteor_hammer = "area", item_starforge = "area", item_shivas_guard = "area", item_maelstrom = "area", item_mjollnir = "area",
}

function B.souv_owner()
	if B._souv_owner then return B._souv_owner end
	local owner = {}
	for hk, names in pairs(B.COLLECTION_SOUV) do
		for _, name in ipairs(names) do
			if name ~= "seed_repeater" then owner[name] = hk end
		end
	end
	B._souv_owner = owner
	return owner
end

function B.augment_relic(id)
	if type(id) ~= "string" then return nil end
	if id:find("shredder_twisted_chakram", 1, true) then return "warped_saw" end
	if not id:find("relic_", 1, true) then return nil end
	local name = id:gsub("^item_dark_carnival_affix_", ""):gsub("^item_dark_carnival_relic_", "relic_"):gsub("^dark_carnival_relic_", "relic_"):match("^relic_(.+)$")
	while name do
		if SOUVENIR_TIER[name] or ITEM_IDS["item_dark_carnival_relic_" .. name] then return name end
		name = name:match("^(.+)_[^_]+$")
	end
	return nil
end

function B.held_relics()
	local hero, now = Heroes.GetLocal(), os.clock()
	local c = B._held_rel_c
	if c and c.hero == hero and now < c.expires then return c.set end
	local set = {}
	B._held_rel_c = {hero = hero, expires = now + 1, set = set}
	if not (hero and Entities.Contains(hero)) then return set end
	for i, m in ipairs(NPC.GetModifiers(hero) or {}) do
		if i > 96 then break end
		local name = (Modifier.GetName(m) or ""):gsub("^modifier_", ""):gsub("^item_", "")
		local key = name:find("^dark_carnival_relic_") and B.augment_relic(name)
		if key then set[key] = true end
	end
	for _, slot in ipairs({0, 1, 2, 3, 4, 5, 6, 7, 8, 15, 16}) do
		local item = NPC.GetItemByIndex(hero, slot)
		local key = item and Entities.Contains(item) and (Ability.GetName(item) or ""):match("^item_dark_carnival_relic_(.+)$")
		if key then set[key] = true end
	end
	return set
end

function B.skip_souvenir(name)
	if type(name) ~= "string" then return false end
	local key = name:gsub("^item_dark_carnival_relic_", "")
	if B.SOUV_DISABLED[key] then return true end
	local hero = Heroes.GetLocal()
	if not hero then return false end
	local owner = B.souv_owner()[key]
	if owner then return strip_dc(hero_key()) ~= owner end
	local other = B.SOUV_CONFLICT[key]
	if other then return B.held_relics()[other] == true end
	local need = B.SOUV_RANGED[key]
	if need == nil then return false end
	return NPC.IsRanged(hero) ~= need
end

function B.souvenir_conflict(key, selected)
	return selected ~= nil and (selected[key] == true or selected[B.SOUV_CONFLICT[key] or ""] == true)
end

function B.inactive_affix(id, host)
	local key = B.augment_relic(id)
	if not key then return false end
	if B.skip_souvenir(key) then return true end
	if host == "item_dark_carnival_relic_" .. key then return false end
	return not Heroes.GetLocal() or not B.held_relics()[key]
end

function B.souvenir_fit(key, prof)
	if B.skip_souvenir(key) or B.held_relics()[key] then return 0 end
	if not prof or not B.item_rules_on() then return 1 end
	local hero = Heroes.GetLocal()
	local primary = hero and ATTRIBUTE[Hero.GetPrimaryAttribute(hero)]
	if key == "berserkers_blood" then
		if not prof.attacker then return 0 end
		return (primary == "str" and prof.surv) and 0.97 or 0.58
	elseif key == "gorgons_gem" then
		if primary == "str" then return 0 end
		return prof.attacker and 0.65 or 1.12
	elseif key == "old_pebble" then
		if prof.attacker and primary ~= "str" then return (B.current_round() or 0) < 8 and 0.58 or 0.86 end
		return prof.surv and 1.08 or 0.90
	end
	local group = B.RELIC_ROLE[key]
	if not group then return 1 end
	local fit = 1
	if group == "phys" then fit = prof.attacker and 1.16 or 0.76
	elseif group == "spell" then fit = prof.attacker and 0.83 or 1.12
	elseif group == "tank" then fit = prof.surv and 1.18 or 0.94 end
	return fit + math.min(0.15, (B.run_vector()[group] or 0) * 0.05)
end

function B.mobility_ok(target, v, key)
	if not (ui.mobility and ui.mobility:Get()) then return false end
	if target == "item_cyclone" or target == "item_wind_waker" then
		if B.count_owned("item_wind_waker") > 0 then return false end
		if B.plan_index(target) or B.plan_index("item_wind_waker") or B.path_step(v, target) or B.path_step(v, "item_wind_waker") then
			return true
		end
		local rnd = B.current_round() or 0
		return target == "item_cyclone" and #(plan().items or {}) > 0 and (rnd >= 10 or (key == "ursa" and rnd >= 6))
	end
	if B.match_difficulty() < 4 or not B.IMMOBILE_HEROES[key] then return false end
	if not (v and v.data and (v.data.games or 0) >= 20) then return false end
	if B.path_step(v, target) then return true end
	local ss = B.smart_step(v, target)
	if ss and (ss.rank or 99) <= 8 and (ss.delta or 0) >= 0.02 then return true end
	local it = B.item_stat(v, target)
	return it ~= nil and (it.n or 0) >= 20 and (it.rate or 0) >= 0.12 and it.wr ~= nil and it.wr >= (v.data.wr or 0.5) + 0.025
end

function B.safe_slippers()
	if not ACH.is_target_relic("item_slippers_of_the_abyss") then return false end
	if B.count_owned("item_phase_boots") == 0 or B.count_owned("item_armlet") > 0
		or B.count_owned("item_berserkers_sabatons") > 0 or B.count_owned("item_slippers_of_the_abyss") > 0 then return false end
	local hero = Heroes.GetLocal()
	if not hero then return false end
	local cores = 0
	for slot = 0, 5 do
		local item = NPC.GetItemByIndex(hero, slot)
		local id = item and Ability.GetName(item)
		local d = id and ITEM_DATA[id]
		if d and not d.boots and id ~= "item_mask_of_madness" and id ~= "item_dc_mask_of_madness"
			and B.is_cap_item(id, item) and not B.is_raw_component(id) and B.item_cost(id, 0) >= 1500 then
			cores = cores + 1
			if cores >= 2 then return true end
		end
	end
	return false
end

function B.can_drain_now()
	local prof = shop.prof
	local att
	if prof then att = prof.attacker == true else att = not is_caster() end
	if not att or B.held_relics().gorgons_gem then return false end
	local hero = Heroes.GetLocal()
	local aps = hero and NPC.GetAttacksPerSecond and NPC.GetAttacksPerSecond(hero, false) or 0
	return aps == 0 or aps >= 0.65
end

function B.drain_block(name)
	if name ~= "item_satanic" and name ~= "item_lifesteal" then return false end
	if B.plan_index(name) then return false end
	if not B.can_drain_now() then return true end
	return name == "item_lifesteal" and (B.count_owned("item_satanic") > 0 or B.held_relics().jaw_of_the_vile == true)
end

function B.dyn_bans()
	local hero, now = Heroes.GetLocal(), os.clock()
	local c = B._dyn_ban_c
	if c and c.hero == hero and now < c.expires then return c.set end
	local set = {}
	B._dyn_ban_c = {hero = hero, expires = now + 1, set = set}
	local key = hero and strip_dc(hero_key()) or ""
	local v = hero and B.stats_view() or nil
	local mob_on = ui.mobility ~= nil and ui.mobility:Get() == true
	for name, target in pairs(B.MOBILITY_ITEMS) do
		if not (hero and B.mobility_ok(target, v, key)) and not (hero and mob_on and B.count_owned(name) > 0) then
			set[name] = true
		end
	end
	if not hero or not B.item_rules_on() then return set end
	local function started(name)
		local direct = 0
		for _, part in ipairs((ITEM_DATA[name] or {}).parts or {}) do
			if not part:find("^item_recipe_") and B.count_owned(part) > 0 then direct = direct + 1 end
		end
		if direct >= 2 then return true end
		for _, part in ipairs(B.all_parts(name)) do
			local d = ITEM_DATA[part]
			if d and d.parts and #d.parts > 0 and not d.boots and not B.SEMI_COMPONENTS[part] and B.count_owned(part) > 0 then return true end
		end
		return false
	end
	local function ban(name)
		if B.count_owned(name) == 0 and not B.plan_index(name) and not B.path_step(v, name) and not started(name) then
			set[name] = true
			set[name:gsub("^item_", "item_recipe_")] = true
		end
	end
	if key == "largo" then
		for _, name in ipairs(B.LARGO_CRITS) do ban(name) end
	end
	if (key == "venomancer" or key == "snapfire") and not B.safe_slippers() then
		for _, name in ipairs(B.MOM_ITEMS) do ban(name) end
	end
	local has, size = B.scan_ally_auras()
	if size >= 2 then
		local groups = {}
		for name in pairs(has) do
			local g = B.AURA_FAMILY[name]
			if g then groups[g] = true end
		end
		if next(groups) then
			local mine = {}
			for name, g in pairs(B.AURA_FAMILY) do
				if B.count_owned(name) > 0 then mine[g] = true end
			end
			for name, g in pairs(B.AURA_FAMILY) do
				if groups[g] and not mine[g] and not ACH.is_target_relic(name) then ban(name) end
			end
		end
	end
	return set
end

setmetatable(B.NEVER_BUY, {__index = function(_, k) return B.dyn_bans()[k] end})

function B.allow_partial_aura(o, money)
	if not o or B.AURA_FAMILY[o.item or ""] ~= "vladmir" or not B.item_rules_on() then return true end
	local _, n = B.scan_ally_auras()
	if n < 2 then return true end
	local total = math.max(o.cost or 0, o.parts_sum or 0)
	return total > 0 and (money or 0) >= total
end

function B.utility_loss(ctx, o, state, replaced)
	local kind = replaced and B.UTILITY_KIND[replaced.name]
	if not kind or kind == B.UTILITY_KIND[o.item or ""] then return 0 end
	if ctx.team and select(4, B.shop_roles(ctx, replaced.name)) then return 0 end
	local n = 0
	for _, e in ipairs(state.equipped or {}) do
		if B.UTILITY_KIND[e.name] == kind then n = n + 1 end
	end
	if n > 1 then return 0 end
	local need = (kind == "magic" and ctx.magic) or (kind == "physical" and ctx.team and not ctx.magic)
		or (kind == "heal" and ctx.team) or (kind == "escape" and (ctx.boss or ctx.hurt))
		or (kind == "area" and (ctx.wave or ctx.crowd) and not ctx.boss)
	return need and -0.08 or 0
end

function B.scroll_s_tier(aug, v, top, main)
	local wr_d = 0
	if v and v.scrolls and v.data and v.data.wr then
		local m = STATS.match_augment(v, B.affix_name(aug) or aug.ability, aug.lines or {})
		local row = m and v.scrolls[m]
		if row and row.wr then wr_d = row.wr - v.data.wr end
	end
	return (top and wr_d >= 0.03) or (main and (aug.rarity or 1) >= 3 and wr_d >= -0.005) or false
end

function B.charge_room(state)
	local n = 0
	for _, e in ipairs(state.equipped or {}) do
		local d = ITEM_DATA[e.name]
		if ((d and d.act and not B.TOGGLE_ONLY_ACT[e.name]) or (e.name == "item_echo_sabre" and B.kunkka_sabre())) and (e.cost or 0) >= 1800 then n = n + 1 end
	end
	return n - (state.charge_used or 0)
end

local function scroll_option(entry, prof, v, init_state)
	entry.cost = entry.price
	local is_curse = entry.aug and (entry.aug.rarity or 1) < 0
	local w, main_s, top_scroll = augment_worth(entry.aug, nil, prof, v, init_state)
	local aid = B.affix_name(entry.aug) or entry.aug.ability or ""
	local inactive = B.inactive_affix(aid)
	entry.needs_active = aid:find("active_bonus", 1, true) ~= nil or aid:find("extra_charge", 1, true) ~= nil
	local s_tier = not is_curse and not inactive and B.scroll_s_tier(entry.aug, v, top_scroll, main_s)
	if is_curse then w = math.min(w or -1500, -1500); top_scroll = false end
	entry.aug.worth = w
	entry.top_scroll = top_scroll
	entry.is_curse, entry.orb = is_curse, entry.aug.orb == true and not is_curse
	entry.tag = inactive and "inactive" or is_curse and "curse_scroll" or (top_scroll and "top_scroll" or "scroll")
	local rkey = inactive and B.augment_relic(aid)
	entry.relic_need = rkey or nil
	local w_on = w
	if rkey and not is_curse then
		local fit = entry.aug.fit
		entry.aug.assume_active = true
		w_on = augment_worth(entry.aug, nil, prof, v, init_state)
		entry.aug.assume_active, entry.aug.fit = nil, fit
	end
	entry.worth = function(state)
		local off = inactive and not (rkey and state and state.relics and state.relics[rkey] and not B.skip_souvenir(rkey))
		if is_curse or off or (entry.needs_active and state and B.charge_room(state) <= 0) then return -9999 end
		local w = inactive and w_on or w
		if state and #state.equipped == 0 then return 0 end
		local emp = state and (state.empty_sockets or 0) or 0
		local phase = B.build_phase(state, v)
		local rem_gold = (state and state.money) or 0
		local final_s = B.is_final_shop()
		if phase == "affixes" then
			local mult_s = emp >= 6 and 1.72 or (emp >= 2 and 1.58 or 1.42)
			return w * mult_s
		end
		local rerolls_done = B.shop_rerolls_done or 0
		if final_s and emp > 0 then
			if phase == "upgrade" and rem_gold >= 2600 and rerolls_done < 4 then
				if rem_gold >= 8500 then return w * (top_scroll and 1.24 or 0.92) end
				return w * (top_scroll and 0.88 or 0.48)
			end
			return w * (top_scroll and 1.48 or 1.26)
		end
		if emp > 0 then
			local miss_s = math.max(0, B.max_items_cap() - B.owned_cap_count(state))
			if miss_s <= 1 and rem_gold - (entry.cost or 0) >= 2500 then
				return w * 1.2
			end
		end
		if phase == "upgrade" then
			if rem_gold >= 10000 then return w * 1.20 end
			if s_tier and emp >= 2 and (state and #state.equipped or 0) >= 2 and rem_gold >= (entry.cost or 0) + 500 then return w * 1.12 end
			if rem_gold >= 6000 then return w * (top_scroll and 1.08 or 0.86) end
			if top_scroll and rem_gold >= 4200 then return w * 0.88 end
			return w * 0.46
		end
		local cap_n1 = B.owned_cap_count(state)
		if cap_n1 < B.max_items_cap() then
			if s_tier and emp >= 2 and (state and #state.equipped or 0) >= 2 and rem_gold - (entry.cost or 0) >= 2600 then return w * 0.96 end
			local missing = B.max_items_cap() - cap_n1
			if missing >= 2 then return w * (top_scroll and 0.58 or 0.38) end
			return w * (top_scroll and 0.72 or 0.52)
		end
		return w * (top_scroll and 0.85 or 0.62)
	end
	entry.apply = function(state)
		if state and (state.empty_sockets or 0) > 0 then
			if entry.needs_active then state.charge_used = (state.charge_used or 0) + 1 end
			state.empty_sockets = state.empty_sockets - 1
		end
		local best, best_k
		for _, e in ipairs(state.equipped) do
			local k = B.keep_score(e.name, prof, v, entry.aug)
			if entry.needs_active then
				local d = ITEM_DATA[e.name]
				if not (((d and d.act and not B.TOGGLE_ONLY_ACT[e.name]) or (e.name == "item_echo_sabre" and B.kunkka_sabre())) and (e.cost or 0) >= 1800) then k = k - 1e6 end
			end
			if not best or k > best_k then best, best_k = e, k end
		end
		entry.host = best and best.name
	end
	return entry
end

local function lto_option(entry, prof, v, is_bot)
	entry.cost = entry.price
	local item = entry.item
	if item == "item_aghanims_shard" then
		local worth, note, ability = shard_worth()
		if B.plan_index(item) then worth = math.max(worth, 1750) end
		entry.note, entry.shard_ability, entry.tag = note, ability, "shard"
		entry.worth = function() return worth end
		entry.apply = function() end
	elseif item:find("^item_dark_carnival_relic_") then
		local relic = item:gsub("^item_dark_carnival_relic_", "")
		local tier = SOUVENIR_TIER[relic] or "C"
		local val = TIER_GOLD[tier] or 900
		if v and v.souvenirs and v.souvenirs[relic] and (v.souvenirs[relic].n or 0) >= 8 and v.souvenirs[relic].wr then
			local sv = v.souvenirs[relic]
			local delta = (sv.wr - (v.data.wr or 0.5)) * (sv.n / (sv.n + 25))
			val = val * B.clamp(1 + delta * 3.0, 0.55, 1.55)
		end
		local bp_rank = B.bp_souv(relic)
		if bp_rank then val = val * (1.35 - bp_rank * 0.05) end
		entry.note, entry.tag = string.format(S.why_tier, tier), "relic_" .. tier
		local ach_sv = ACH.souvenir_mode() and not ACH.has_souvenir(relic) and not B.held_relics()[relic]
		local fit, extra = ach_sv and 1 or B.souvenir_fit(relic, prof), 0
		for _, aug in ipairs(entry.augments or {}) do
			if fit <= 0 then break end
			aug.lines = aug.lines or {}
			local aw = augment_worth(aug, item, prof, v, nil)
			aug.worth = aw
			if aw >= 0 then extra = extra + aw elseif not ach_sv then fit = 0 end
		end
		val = val * fit + math.min(val * 0.25, extra)
		if fit <= 0 then entry.tag = "skip_souvenir" end
		if fit > 0 and ACH.souvenir_mode() and not ACH.has_souvenir(relic) then
			val = val + ((B.current_round() or 0) >= 4 and 4600 or 2800)
			entry.tag = "ach_souvenir"
		end
		entry.worth = function(st)
			if fit <= 0 or B.souvenir_conflict(relic, st and st.relics) then return -9999 end
			return val
		end
		entry.apply = function(st)
			if not st then return end
			st.relics = st.relics or {}
			st.relics[relic] = true
		end
	elseif TOOL_GOLD[item] then
		entry.tag = "tool"
		entry.worth = function(state)
			local value, target = B.socket_value(item, prof, v, state)
			entry.tool_target = target
			if target then return value end
			return is_bot and 0 or TOOL_GOLD[item]
		end
		entry.apply = function() end
	else
		local aug_pos, aug_neg, has_great_aug = 0, 0, false
		entry.orb = nil
		for _, aug in ipairs(entry.augments or {}) do
			local aw, _, is_great = augment_worth(aug, item, prof, v, nil)
			if aug.orb then entry.orb = true end
			if aug.fit == "curse" then entry.aug_fit = "curse" end
			aug.worth = aw
			if aw >= 0 then
				aug_pos = aug_pos + aw
				if is_great or aug.fit == "great" then has_great_aug = true end
			else
				aug_neg = aug_neg + aw
			end
		end
		entry.worth = function(state)
			B.cap_orb = entry.orb and item or nil
			local gain, _, replaced, _, _, _, mult, tag, is_core = slot_change(item, {}, state, prof, v, entry.price)
			B.cap_orb = nil
			local lto_ach_r = ACH.is_target_relic(item) and B.count_owned(item) == 0 and aug_neg >= 0
			local lto_ach_p, lto_ach_sib = nil, 0
			if not lto_ach_r and aug_neg >= 0 then
				lto_ach_p, lto_ach_sib = B.target_relic_part(item, state and state.counts)
			end
			entry.is_ach_relic = lto_ach_r
			entry.is_ach_relic_part = lto_ach_p ~= nil
			entry.tag, entry.mult, entry.is_core = lto_ach_r and "lto:ach_relic" or ("lto:" .. (tag or "")), mult, is_core
			if mult < ((lto_ach_r or entry.orb) and 0.0 or (lto_ach_p and 0.35 or 0.76)) then return gain + aug_neg * 1.65, replaced end
			if aug_neg < 0 and not is_core and mult < 1.15 then
				return gain + aug_pos * 0.45 + aug_neg * 1.95 - 450, replaced
			end
			local ach_b = lto_ach_r and 3400 or (lto_ach_p and (lto_ach_sib > 0 and 1900 or 1150) or 0)
			local aug_scale = mult >= 1.05 and (has_great_aug and 1.18 or 1.00) or (mult >= 0.85 and 0.74 or 0.35)
			return gain + ach_b + aug_pos * aug_scale + aug_neg * 1.45, replaced
		end
		entry.apply = function(state) return apply_purchase(item, {}, state, prof, v, entry.price) end
	end
	return entry
end

function B.item_set(list)
	local out = {}
	for name in list:gmatch("%S+") do out["item_" .. name] = true end
	return out
end

B.STRAT = {
	modes = {"current", "strict", "adaptive", "survival", "damage", "collection"},
	physical = B.item_set("greater_crit lesser_crit satanic desolator butterfly mjollnir maelstrom bfury armlet monkey_king_bar echo_sabre harpoon sange_and_yasha mask_of_madness basher abyssal_blade hydras_breath dc_ballista"),
	spell = B.item_set("kaya kaya_and_sange octarine_core aether_lens veil_of_discord bloodstone dc_timeless_relic wand_of_the_brine"),
	clear = B.item_set("maelstrom mjollnir bfury radiance shivas_guard veil_of_discord"),
	late = B.item_set("greater_crit butterfly satanic skadi octarine_core heart mjollnir hydras_breath assault bloodthorn"),
	defense = B.item_set("black_king_bar shivas_guard heart eternal_shroud pipe vanguard blade_mail crimson_guard sange kaya_and_sange"),
	mana_branch = B.item_set("soul_booster octarine_core bloodstone tiara_of_selemene kaya"),
	mana_parents = {
		item_soul_booster = {"item_octarine_core", "item_bloodstone"},
		item_tiara_of_selemene = {"item_octarine_core"},
		item_kaya = {"item_yasha_and_kaya", "item_kaya_and_sange", "item_dc_trident"},
	},
	ranged_only = B.item_set("dragon_lance hydras_breath dc_ballista"),
	melee_only = B.item_set("echo_sabre basher bfury harpoon abyssal_blade"),
	alt_ranged = "maelstrom lesser_crit yasha dragon_lance desolator",
	alt_melee = "echo_sabre armlet lesser_crit basher yasha sange",
	alt_magic = "kaya aether_lens veil_of_discord",
	tank = B.item_set("vanguard blade_mail sange"),
	crits = {item_greater_crit = 1.375, item_lesser_crit = 1.18},
	boss_keys = {"life_stealer", "tidehunter", "pugna", "sven", "morphling", "lich", "cogliacci", "aghanim"},
	bosses = {
		life_stealer = B.item_set("hurricane_pike force_staff skadi butterfly halberd heavens_halberd"),
		tidehunter = B.item_set("black_king_bar satanic heart sange_and_yasha"),
		pugna = B.item_set("pipe glimmer_cape black_king_bar eternal_shroud"),
		sven = B.item_set("shivas_guard assault ghost hurricane_pike butterfly"),
		morphling = B.item_set("black_king_bar sphere hurricane_pike force_staff"),
		lich = B.item_set("pipe glimmer_cape black_king_bar eternal_shroud"),
		cogliacci = B.item_set("force_staff hurricane_pike cyclone wind_waker dc_force_boots satanic"),
		aghanim = B.item_set("black_king_bar pipe hurricane_pike force_staff"),
	},
	boss_any = B.item_set("black_king_bar force_staff hurricane_pike satanic"),
	flex = {
		arc_warden = {"hurricane_pike", "mjollnir", "octarine_core", "hurricane_pike"},
		axe = {"heart", "assault", "octarine_core", "wind_waker"},
		bex = {"shivas_guard", "ristuls_devotion", "dc_spell_prism", "wind_waker"},
		crystal_maiden = {"black_king_bar", "ultimate_scepter", "dc_spell_prism", "force_staff"},
		dark_seer = {"shivas_guard", "assault", "octarine_core", "wind_waker"},
		dawnbreaker = {"satanic", "echo_sabre", "ultimate_scepter", "black_king_bar"},
		dazzle = {"guardian_greaves", "ultimate_scepter", "octarine_core", "wind_waker"},
		gyrocopter = {"satanic", "greater_crit", "ultimate_scepter", "hurricane_pike"},
		hoodwink = {"hurricane_pike", "mjollnir", "ultimate_scepter", "hurricane_pike"},
		invoker = {"shivas_guard", "bloodthorn", "octarine_core", "wind_waker"},
		keeper_of_the_light = {"guardian_greaves", "ultimate_scepter", "dc_spell_prism", "wind_waker"},
		kez = {"satanic", "greater_crit", "ultimate_scepter", "black_king_bar"},
		kunkka = {"heart", "echo_sabre", "octarine_core", "wind_waker"},
		largo = {"guardian_greaves", "ristuls_devotion", "ultimate_scepter", "wind_waker"},
		legion_commander = {"satanic", "assault", "ultimate_scepter", "black_king_bar"},
		lina = {"satanic", "greater_crit", "ultimate_scepter", "hurricane_pike"},
		marci = {"satanic", "greater_crit", "ultimate_scepter", "black_king_bar"},
		mars = {"shivas_guard", "assault", "ultimate_scepter", "wind_waker"},
		mirana = {"hurricane_pike", "mjollnir", "ultimate_scepter", "hurricane_pike"},
		muerta = {"hurricane_pike", "greater_crit", "ultimate_scepter", "hurricane_pike"},
		oracle = {"shivas_guard", "ultimate_scepter", "octarine_core", "wind_waker"},
		shredder = {"bloodstone", "shivas_guard", "octarine_core", "wind_waker"},
		snapfire = {"satanic", "greater_crit", "ultimate_scepter", "hurricane_pike"},
		sniper = {"satanic", "greater_crit", "mjollnir", "hurricane_pike"},
		spirit_breaker = {"shivas_guard", "assault", "octarine_core", "wind_waker"},
		techies = {"black_king_bar", "ultimate_scepter", "octarine_core", "wind_waker"},
		troll_warlord = {"satanic", "greater_crit", "ultimate_scepter", "black_king_bar"},
		ursa = {"black_king_bar", "greater_crit", "ultimate_scepter", "cyclone"},
		venomancer = {"guardian_greaves", "ristuls_devotion", "octarine_core", "wind_waker"},
		void_spirit = {"shivas_guard", "greater_crit", "octarine_core", "wind_waker"},
		windrunner = {"satanic", "greater_crit", "ultimate_scepter", "hurricane_pike"},
	},
}

function B.shop_mode()
	local i = ui.shop_mode and ui.shop_mode:Get() or 0
	return B.STRAT.modes[math.floor(i) + 1] or "current"
end

function B.is_pre_boss_shop()
	local rnd = B.current_round()
	local stg = tostring(__require("assets.dc_shared").run_stage or ""):lower()
	local sn = tonumber(stg:match("^combat_(%d+)"))
	if sn == 1 or rnd == 1 then return false end
	if rnd >= 13 then return true end
	if sn then return sn == 3 or sn == 8 or sn >= 13 end
	return rnd == 3 or rnd == 8
end

function B.boss_lives_only()
	return not ui.max_lives:Get() and ui.boss_lives ~= nil and ui.boss_lives:Get() == true and B.is_pre_boss_shop()
end

function B.life_target(life)
	local keep = ui.max_lives:Get() == true
	local n = 0
	if B.is_pre_boss_shop() and (keep or (ui.boss_lives and ui.boss_lives:Get() == true)) then
		n = ui.hearts_boss and math.floor(ui.hearts_boss:Get()) or 0
		if n == 0 and not keep then n = 4 end
	elseif keep then
		n = ui.hearts_regular and math.floor(ui.hearts_regular:Get()) or 0
	end
	return math.min(n, life and life.total or 4)
end

function B.record_departure(left)
	local r = B.current_round()
	if type(left) == "number" and left >= 0 and r > 0 then
		B.departure = {hero = Heroes.GetLocal(), round = r, left = left}
	end
end

function B.shop_budget(round, cash)
	local prev = B.departure
	if prev and (prev.hero ~= Heroes.GetLocal() or round < prev.round) then
		B.departure, B.income = nil, nil
	elseif prev and round > prev.round and cash > prev.left then
		local sample = (cash - prev.left) / (round - prev.round)
		B.income = B.clamp(B.income and (0.6 * B.income + 0.4 * sample) or sample, 800, 4000)
		B.departure = nil
	end
	return B.income or 1800
end

function B.save_ok(o, c, cash)
	if not (c and c.income) or (c.round or 0) <= 0 or o.kind == "craft" or o.is_ach_relic or o.is_ach_relic_part or o.pinned or B.wanted(o.item) then return true end
	local visits = math.ceil(math.max(0, (o.cost or 0) - cash) / c.income)
	if visits > math.min(3, 13 - c.round) then return false end
	if visits > 1 and not o.is_upgrade and (c.pre_boss or c.hurt or c.round <= 3) then
		return c.six ~= nil and c.six.by[o.item] ~= nil
	end
	return true
end

function B.late_fill(id, c, prof, st, cost)
	local S = B.STRAT
	local visits = math.max(0, 13 - c.round)
	if c.round < 11 or (st.free or 0) <= visits or B.is_semi_component(id) then return false end
	local reserve = visits > 0 and math.max(0, 4500 - visits * (c.income or 1800)) or 0
	if cost > math.max(0, (st.money or 0) - reserve) then return false end
	if not c.attack then return S.spell[id] == true end
	if S.ranged_only[id] then return c.ranged == true end
	return S.physical[id] == true and not (S.melee_only[id] and c.ranged) and id ~= "item_armlet" and id ~= "item_mask_of_madness"
end

function B.user_rules()
	local hk = strip_dc(hero_key())
	local R = B.rules or {by = {}}
	B.rules = R
	if hk == "" then return nil end
	if R.cur and R.cur.hero == hk then return R.cur end
	if R.cur then
		R.cur.want:Visible(false)
		R.cur.ban:Visible(false)
	end
	R.cur = nil
	if not R.choices then
		local keys, choices, ids = {}, {}, {}
		for id, d in pairs(ITEM_DATA) do
			if d.c and d.c > 0 and not id:find("^item_recipe_") and not id:find("^item_dark_carnival_") then keys[#keys + 1] = id end
		end
		table.sort(keys)
		for _, id in ipairs(keys) do
			local text = item_title(id)
			if ids[text] then text = text .. " (DC)" end
			ids[text] = id
			choices[#choices + 1] = {text, "panorama/images/items/" .. id:sub(6) .. "_png.vtex_c", false}
		end
		R.choices, R.ids = choices, ids
	end
	local row = R.by[hk]
	if not row then
		local ru = language_code == "ru"
		local g = PAGES.group(PAGES.shop, "Auto-Buy")
		local hero_name = title_case((hk:gsub("_", " ")))
		local function selector(key, label)
			local k = key .. " " .. hk
			local w = g:Find(k) or g:MultiSelect(k, R.choices, false)
			w:ForceLocalization(label .. " · " .. hero_name)
			w:ToolTip(ru and "Только для этого героя. Запрет сильнее обязательных. Обязательные получают +45% к ценности (не меньше +700) и в адаптивных режимах встают первыми в план из шести целей"
				or "This hero only. Never-buy beats Required. Required items get +45% value (at least +700) and lead the six-target plan in adaptive modes")
			return w
		end
		row = {hero = hk, want = selector("Build targets", ru and "Обязательные" or "Required"), ban = selector("Build exclusions", ru and "Не покупать" or "Never buy")}
		R.by[hk] = row
	end
	row.want:Visible(true)
	row.ban:Visible(true)
	row.at = nil
	R.cur = row
	return row
end

function B.rule_sets()
	local ok, row = pcall(B.user_rules)
	if not ok or not row then return nil end
	local t = os.clock()
	if row.at and t < row.at then return row end
	row.at = t + 1
	row.wset, row.bset, row.wlist = {}, {}, {}
	for _, key in ipairs({"want", "ban"}) do
		local w = row[key]
		local got, list = pcall(w.ListEnabled, w)
		for _, text in ipairs(got and type(list) == "table" and list or {}) do
			local id = B.rules.ids[text]
			if id and key == "ban" then
				row.bset[id] = true
			elseif id then
				row.wset[id] = true
				row.wlist[#row.wlist + 1] = id
			end
		end
	end
	return row
end

function B.rule_has(set, id)
	if not (set and id) then return false end
	if set[id] then return true end
	for k in pairs(set) do
		if B.same_item(k, id) then return true end
	end
	return false
end

function B.excluded(id)
	local row = id and B.rule_sets()
	return row ~= nil and B.rule_has(row.bset, id)
end

function B.wanted(id)
	local row = id and B.rule_sets()
	return row ~= nil and B.rule_has(row.wset, id) and not B.rule_has(row.bset, id)
end

function B.wanted_list()
	local row = B.rule_sets()
	local out = {}
	for _, id in ipairs(row and row.wlist or {}) do
		if not B.rule_has(row.bset, id) then out[#out + 1] = id end
	end
	return out
end

function B.strat_can_drain(c)
	if not c.attack or c.spike or (c.share and c.share < 0.24) or (c.uptime and c.uptime < 0.20) then return false end
	return not c.aps or c.aps == 0 or c.aps >= 0.65
end

function B.strat_unsupported(id, c)
	local S = B.STRAT
	if not c.attack or not S.mana_branch[id] or c.plan[id] then return false end
	local path = B.path_step(c.view, id)
	for _, parent in ipairs(S.mana_parents[id] or {}) do
		if c.plan[parent] then return false end
		path = path or B.path_step(c.view, parent)
	end
	local vec = B.run_vector and B.run_vector() or {spell = 0, phys = 0}
	return not (path and c.view and c.view.data and (c.view.data.games or 0) >= 40 and vec.spell >= 2 and vec.spell > vec.phys)
end

function B.boss_hint(c)
	if not c.pre_boss then return nil end
	local i = ui.next_boss and math.floor(ui.next_boss:Get()) or 0
	local key = B.STRAT.boss_keys[i]
	if key then return key end
	if c.round >= 13 then return "cogliacci" end
	return nil
end

function B.paid_toward(id, counts)
	local pool = {}
	for k, n in pairs(counts or {}) do pool[k] = n end
	local function walk(x, depth)
		local d = ITEM_DATA[x]
		if depth > 5 or not (d and d.parts) then return 0 end
		local sum = 0
		for _, part in ipairs(d.parts) do
			if not part:find("^item_recipe_") then
				local key
				for k, n in pairs(pool) do
					if n > 0 and B.same_item(k, part) then
						key = k
						break
					end
				end
				if key then
					pool[key] = pool[key] - 1
					sum = sum + B.item_cost(part, 0)
				else
					sum = sum + walk(part, depth + 1)
				end
			end
		end
		return sum
	end
	return math.min(walk(id, 1), B.item_cost(id, 0))
end

function B.all_parts(id, out, depth)
	out = out or {}
	depth = depth or 1
	local d = ITEM_DATA[id]
	if depth > 4 or not (d and d.parts) then return out end
	for _, part in ipairs(d.parts) do
		if not part:find("^item_recipe_") then
			out[#out + 1] = part
			B.all_parts(part, out, depth + 1)
		end
	end
	return out
end

function B.strat_output(m, c, s, proc, crit)
	local agi = (s.agi or 0) + (s.all or 0)
	local str = (s.str or 0) + (s.all or 0)
	local main = c.primary
	local damage = m.atk + (s.damage or 0) + (main and ((s[main] or 0) + (s.all or 0)) or (str + agi + (s.int or 0) + (s.all or 0)) * 0.45)
	local aps = math.max(0, m.aps + ((s.attack_speed or 0) + agi) / 170)
	local casts = 1 / (1 - B.clamp((s.cdr or 0) / 100, -0.55, 0.55))
	local phys = damage * aps * crit
	local spell = m.magic * (1 + (s.spell_amp or 0) / 100) * casts
	local seconds = 0
	if m.reach and m.samples >= 8 and s.attack_range then
		local bins = math.floor(s.attack_range / 10)
		for bin, n in pairs(m.reach) do
			if bin > 0 and bin <= bins then
				seconds = seconds + n
			elseif bin <= 0 and bin > bins then
				seconds = seconds - n
			end
		end
		seconds = seconds * 10 / m.samples
	end
	local function mitigation(a) return 1 - 0.06 * a / (1 + 0.06 * math.abs(a)) end
	local armor = m.armor + (s.armor or 0) + agi / 6
	local hp = math.max(1, m.hp + str * 22 + (s.hp or 0))
	local mix = c.magic and 0.7 or 0.35
	local reduction = mix * (1 - m.resist) * (1 - math.min(0.8, (s.magic_res or 0) / 100))
		+ (1 - mix) * mitigation(armor) * (1 - math.min(0.7, (s.evasion or 0) / 100))
	local ehp = hp / math.max(0.05, reduction)
	local heal = m.regen + (s.hp_regen or 0) + phys * (s.lifesteal or 0) / 100 + spell * (s.spell_lifesteal or 0) / 100
	local base = mix * (1 - m.resist) + (1 - mix) * mitigation(m.armor)
	local loss = m.incoming * reduction / math.max(0.05, base) - heal
	local function target(n) return phys + spell + proc * aps * math.min(8, n) end
	return {phys = phys, spell = spell, ehp = ehp, heal = heal, ttd = loss > 0 and hp / loss or nil, boss = target(1),
		wave5 = target(5), wave10 = target(10), wave20 = target(20), reach_seconds = seconds,
		mana = m.mana + (s.mana or 0) + 12 * ((s.int or 0) + (s.all or 0)) - m.cycle}
end

function B.strat_estimate(c, id, removed)
	local m = c.metrics
	local function stats(x)
		local d = x and ITEM_DATA[x]
		return d and d.s or {}
	end
	local function proc(x)
		return x == "item_mjollnir" and 45 or x == "item_maelstrom" and 25 or 0
	end
	local delta = {}
	for k, v in pairs(stats(id)) do delta[k] = v end
	local chain = (m.chain or 0) + proc(id)
	local crit = id and B.STRAT.crits[id] or 1
	local lost = {}
	for _, old in ipairs(removed or {}) do
		for k, v in pairs(stats(old)) do delta[k] = (delta[k] or 0) - v end
		chain = chain - proc(old)
		lost[old] = true
	end
	for key, k in pairs(m.crits) do
		if not lost[key] then crit = math.max(crit, k) end
	end
	return B.strat_output(m, c, delta, math.max(0, chain), crit)
end

function B.strat_metrics(hero, c, state)
	local r = c.room
	local hp = math.max(1, Entity.GetMaxHealth(hero) or 1)
	local ok_a, armor, ok_r, resist = false, 0, false, 0.25
	if NPC.GetPhysicalArmorValue then ok_a, armor = pcall(NPC.GetPhysicalArmorValue, hero, false) end
	if not ok_a or type(armor) ~= "number" then armor = 0 end
	if NPC.GetMagicalArmorValue then ok_r, resist = pcall(NPC.GetMagicalArmorValue, hero) end
	if not ok_r or type(resist) ~= "number" then resist = 0.25 end
	if resist > 1 then resist = resist / 100 end
	local seconds = math.max(1, r and r.n * 0.5 or 0)
	local pack = r and (r.foes or 0) / math.max(1, r.n) or 0
	local m = {reach = r and r.reach, samples = r and r.n or 0, hp = hp, armor = armor, resist = B.clamp(resist, -0.5, 0.9),
		atk = c.dmg or 0, aps = c.aps or 0, magic = (r and r.cast_dmg or 0) / seconds, incoming = (r and r.incoming or 0) / seconds,
		regen = NPC.GetHealthRegen and NPC.GetHealthRegen(hero) or 0, mana = NPC.GetMaxMana(hero) or 0, cycle = r and r.mana_cycle or 0,
		group = pack >= 15 and "wave20" or pack >= 8 and "wave10" or "wave5", crits = {}, chain = 0}
	for _, e in ipairs(state.equipped or {}) do
		if B.STRAT.crits[e.name] then m.crits[e.name] = B.STRAT.crits[e.name] end
		m.chain = math.max(m.chain, e.name == "item_mjollnir" and 45 or e.name == "item_maelstrom" and 25 or 0)
	end
	return m
end

function B.adaptive_gain(o, g, rep, c, state)
	local id = o.item
	if not c.metrics or not id or not ITEM_DATA[id] or g <= 0 or (o.kind and o.kind ~= "offer" and o.kind ~= "craft") or o.is_ach_relic then return g end
	local removed, used = {}, {}
	for _, part in ipairs(ITEM_DATA[id].parts or {}) do
		if B.same_count(state.counts, part) > (used[part] or 0) then
			used[part] = (used[part] or 0) + 1
			removed[#removed + 1] = part
		end
	end
	if type(rep) == "table" and rep.name and not used[rep.name] then removed[#removed + 1] = rep.name end
	local before, after = c.baseline, B.strat_estimate(c, id, removed)
	local group = c.crowd and not c.pre_boss and c.metrics.group or "boss"
	local dps = (after[group] - before[group]) / math.max(50, before[group])
	local ehp = (after.ehp - before.ehp) / math.max(500, before.ehp)
	local bonus = B.clamp(dps * 0.17 + ehp * (c.hurt and 0.33 or 0.14) + (after.heal - before.heal) / 900, -0.09, 0.14)
	if c.dry and after.mana > before.mana then bonus = bonus + 0.04 end
	bonus = bonus + B.clamp((after.reach_seconds or 0) * 0.024, -0.09, 0.12)
	local edge = c.edges[id] or 0
	if c.hurt and ehp <= 0 then edge = edge * 0.55 end
	o.projection = after
	o.per1000 = (after[group] - before[group]) * 1000 / math.max(1, o.cost or 0)
	return g * (1 + B.clamp(edge + bonus, -0.09, 0.55))
end

function B.plan_six(c, state, options, money)
	local hk = strip_dc(hero_key())
	local flex = B.STRAT.flex[hk]
	local income = math.max(1, c.income or 1800)
	local p = {slots = {}, by = {}, path = {}, visits = math.max(0, 13 - c.round), reserve = 0}
	p.budget = money + income * p.visits
	local prices = {}
	for _, o in ipairs(options) do
		if o.item and o.cost and o.cost > 0 and o.aug_fit ~= "curse" and (o.kind == nil or o.kind == "offer" or o.kind == "craft") then
			prices[o.item] = math.min(prices[o.item] or math.huge, o.cost)
		end
	end
	local pool, by = {}, {}
	local function add(id, w, why)
		local d = id and ITEM_DATA[id]
		if not d or not d.c or d.c <= 0 or id:find("^item_recipe_") or B.excluded(id) then return end
		if by[id] then
			if by[id].base < w then by[id].base, by[id].reason = w, why end
			return
		end
		local done = B.same_count(state.counts, id) > 0
		if not done then
			if B.NEVER_BUY[id] then return end
			for key, n in pairs(state.counts) do
				if n > 0 and key ~= id and B.is_part_of(id, key) then return end
			end
		end
		local row = {id = id, base = w, reason = why, done = done}
		pool[#pool + 1] = row
		by[id] = row
	end
	for i, id in ipairs(B.wanted_list()) do add(id, 180 - i, "priority") end
	for i, id in ipairs(plan().items or {}) do add(id, 135 - 9 * i, "plan") end
	for _, e in ipairs(state.equipped or {}) do
		local d = ITEM_DATA[e.name]
		if d and d.boots then
			add(e.name, 42, "owned")
		elseif d and (d.c or 0) >= 3000 and not B.is_raw_component(e.name) then
			add(e.name, 85, "owned")
		end
	end
	if flex then
		if c.hurt or c.spike or c.mode_req == "survival" then add("item_" .. flex[1], c.spike and 195 or 132, "health") end
		if c.round >= 10 or c.pre_boss or c.mode_req == "survival" then
			add("item_" .. flex[4], (c.round >= 12 or c.mode_req == "survival") and 121 or 101, "dodge")
		end
		add("item_" .. flex[c.attack and 2 or 3], c.mode_req == "damage" and 143 or 89, c.attack and "damage" or "spells")
	end
	for _, r in ipairs(pool) do
		local full = ITEM_DATA[r.id].c
		r.paid = r.done and full or B.paid_toward(r.id, state.counts)
		r.cost = r.done and 0 or (prices[r.id] or math.max(0, full - r.paid))
		local adjust = math.min(19, (c.edges[r.id] or 0) * 20) + math.min(21, r.paid / math.max(1, full) * 24)
		if not r.done and r.cost > p.budget then adjust = adjust - 32 end
		r.weight = r.base + (r.base < 175 and adjust or 0)
	end
	table.sort(pool, function(a, b)
		if a.weight == b.weight then return a.id < b.id end
		return a.weight > b.weight
	end)
	for _, r in ipairs(pool) do
		local clash = false
		for _, s in ipairs(p.slots) do
			if B.same_item(s.id, r.id) or (ITEM_DATA[s.id].boots and ITEM_DATA[r.id].boots) or B.is_part_of(s.id, r.id) or B.is_part_of(r.id, s.id) then
				clash = true
				break
			end
		end
		if not clash and #p.slots < 6 then
			p.slots[#p.slots + 1] = r
			r.index = #p.slots
			p.by[r.id] = r
		end
	end
	local top, forecast = -math.huge, 0
	for _, r in ipairs(p.slots) do
		if not r.done then
			forecast = forecast + r.cost
			r.visits = math.ceil(math.max(0, forecast - money) / income)
			for _, part in ipairs(B.all_parts(r.id)) do
				if not p.path[part] then p.path[part] = r end
			end
			local score = r.weight + (r.paid > 0 and 24 or 0) + (prices[r.id] and 10 or 0)
			if r.cost > p.budget then score = score - 120 end
			if score > top then top, p.next = score, r end
		end
	end
	local nx = p.next
	if nx and p.visits > 0 and not c.spike and not c.hurt and nx.cost <= p.budget then
		p.reserve = B.clamp(nx.cost - income, 0, money)
	end
	return p
end

function B.plan_gain(o, g, rep, c, state)
	local p = c.six
	if not p or g <= 0 or not o.item or o.is_ach_relic or o.is_ach_relic_part or o.aug_fit == "curse" then return g end
	local id = o.parent_item or o.item
	if not ITEM_DATA[id] or id:find("^item_dark_carnival_") or TOOL_GOLD[id] or id == "item_aghanims_shard"
		or o.kind == "life" or o.kind == "scroll" or o.kind == "affix" then return g end
	local row = p.by[id] or p.path[id]
	if type(rep) == "table" and rep.name and p.by[rep.name] and not row and not c.spike and not B.wanted(id) then
		o.defer = "protect"
		return -9999
	end
	local mult = 1
	if row and not row.done then
		local main = p.by[id] ~= nil and o.kind ~= "part"
		mult = 1 + (main and 0.32 or 0.17) * (1 - 0.07 * row.index)
		if row == p.next then mult = mult + 0.14 end
		if row.paid > 0 and main then mult = mult + 0.06 end
		if c.spike and row.reason ~= "health" and row.reason ~= "dodge" then mult = 1 + (mult - 1) * 0.20 end
		o.plan_reason = row.reason
	elseif not o.is_upgrade and not o.pinned and not B.wanted(id) and not c.spike and not c.hurt and not c.dry
		and p.visits > 0 and B.is_cap_item(id) and not c.plan[id] then
		mult = 0.86
		o.plan_reason = "alternative"
		if p.reserve > 0 and p.next and (state.money or 0) - (o.cost or 0) < p.reserve
			and (o.cost or 0) > math.max(900, (state.money or 0) * 0.35) then
			mult = mult * 0.6
			o.plan_reason = "reserve"
		end
	end
	local after, base = o.projection, c.baseline
	if after and base then
		local group = c.crowd and not c.pre_boss and c.metrics.group or "boss"
		if c.mode_req == "damage" then
			mult = mult + B.clamp((after[group] - base[group]) / math.max(50, base[group]), -0.12, 0.44)
		elseif c.mode_req == "survival" then
			mult = mult + B.clamp((after.ehp - base.ehp) / math.max(500, base.ehp) + (after.heal - base.heal) / 300, -0.12, 0.45)
		end
	end
	return g * mult
end

function B.strict_allows(o, c)
	local id = o.parent_item or o.item
	if not id or o.kind == "life" or o.kind == "scroll" or o.kind == "affix" or o.kind == "craft" or TOOL_GOLD[id]
		or id == "item_aghanims_shard" or o.is_ach_relic or o.is_ach_relic_part or o.pinned or id:find("^item_dark_carnival_") then return true end
	if B.wanted(id) or B.path_step(c.view, id) then return true end
	local d = ITEM_DATA[id]
	if d and d.boots and not c.eq.boots then return true end
	for pid in pairs(c.plan) do
		if B.same_item(pid, id) or B.is_part_of(id, pid) then return true end
	end
	return false
end

function B.strategy_veto(o, c, state)
	local id = o.item
	if not id or o.is_ach_relic or o.is_ach_relic_part or o.kind == "craft" or (o.kind and o.kind ~= "offer") then return nil end
	local d = ITEM_DATA[id]
	if not d or not B.is_cap_item(id) or TOOL_GOLD[id] then return nil end
	local S, eq = B.STRAT, c.eq
	local price = o.cost or 0
	local cost = B.item_cost(id, price)
	if B.strat_unsupported(id, c) and not o.is_upgrade and not o.pinned then return "branch" end
	local upgrade = o.is_upgrade and price <= cost * 0.60
	local standout = o.aug_fit == "great" or (price <= cost * 0.65 and not o.is_upgrade)
	local fit = c.plan[id] or c.need[id] or (c.six and c.six.by[id])
	local emergency = c.hurt and (S.defense[id] or (d.s and (d.s.armor or 0) >= 5) or id == "item_bloodstone")
	local early = c.round <= 3 and eq.cores < 2
	local fresh = eq.cores == 0 and c.round < 7
	local step = B.path_step(c.view, id)
	local typical = type(step) == "table" and tonumber(step.round) or nil
	local before = c.round < 10 and typical and typical - c.round >= 3
	local catch_up = fresh and not early and not eq.damage and c.attack and S.physical[id] and not B.is_semi_component(id) and price <= (state.money or 0)
	if (id == "item_satanic" or id == "item_lifesteal") and not upgrade then
		if not B.strat_can_drain(c) then return "sustain" end
		if eq.drain and not c.hurt and not o.is_upgrade then return "covered" end
	end
	if c.phase ~= "final" and not upgrade then
		if id == "item_satanic" then
			local hits = c.uptime == nil or c.uptime >= 0.20
			local ready = c.attack and hits and (eq.damage or c.dmg >= 145) and (eq.speed or c.aps >= 1.35)
			local exceptional = ready and (c.hurt or standout) and (eq.cores > 0 or c.dmg * c.aps >= 240)
			if not exceptional and (not c.attack or not hits or early or eq.cores == 0 or (c.round < 7 and not ready)) then return "sustain" end
		elseif (early or fresh) and (S.late[id] or (before and cost >= 4000)) and not fit and not emergency and not standout
			and not d.boots and not o.is_upgrade and not catch_up then
			return "timing"
		end
	end
	return nil
end

function B.strategy_bonus(o, g, rep, c, state, prof)
	local id = o.item
	local d = id and ITEM_DATA[id]
	if not d or o.kind == "craft" or o.kind == "part" or (o.kind and o.kind ~= "offer") or not B.is_cap_item(id) or TOOL_GOLD[id] then return g end
	local S, eq = B.STRAT, c.eq
	local s = d.s or {}
	local price = o.cost or 0
	local cost = B.item_cost(id, price)
	local upgrade = o.is_upgrade and price <= cost * 0.60
	local emergency = c.hurt and (S.defense[id] or (s.armor or 0) >= 5 or id == "item_bloodstone")
	local step = B.path_step(c.view, id)
	local typical = type(step) == "table" and tonumber(step.round) or nil
	local bonus = 0
	if c.finish and B.same_item(c.finish, id) and o.is_upgrade then bonus = bonus + 450 end
	if c.need[id] then bonus = bonus + 300 end
	if c.goal == "damage" and not d.boots and (s.damage or 0) >= 15 then bonus = bonus + 400 end
	if c.goal == "speed" and (s.attack_speed or 0) >= 20 then bonus = bonus + 350 end
	if c.dry and (S.mana_branch[id] or (s.mana_regen or 0) >= 1 or (s.mana or 0) >= 175) then bonus = bonus + 750 end
	if emergency then bonus = bonus + 630 end
	if c.spike then bonus = bonus + B.clamp(((s.hp or 0) + 22 * ((s.str or 0) + (s.all or 0))) / 500, 0, 1) * 950 end
	if d.boots and not eq.boots and cost <= 2000 then bonus = bonus + 520 end
	if c.crowd and not eq.aoe and S.clear[id] and (c.attack or not S.physical[id]) then bonus = bonus + 410 end
	if c.attack and not eq.drain and (s.lifesteal or 0) > 0 and B.strat_can_drain(c) then bonus = bonus + (c.hurt and 850 or 450) end
	local gain = g
	if not upgrade and not d.boots and not emergency and typical and c.round < 10 and typical - c.round >= 3 then
		gain = gain * (1 - math.min(0.34, (typical - c.round) * 0.041))
	end
	if rep == nil and (state.free or 0) > 0 and B.late_fill(id, c, prof, state, price) then
		gain = math.max(gain, price)
		o.strategy = "late_fill"
	end
	return gain + bonus
end

function B.strategy_score(o, g, rep, c, state, prof)
	if o.kind == "life" or g <= -9999 then return g end
	o.defer, o.strategy, o.plan_reason = nil, nil, nil
	local id = o.parent_item or o.item
	if id and (B.excluded(id) or (o.part_item and B.excluded(o.part_item))) then
		o.defer = "user_ban"
		return -9999
	end
	if c.mode == "strict" and not B.strict_allows(o, c) then
		o.defer = "strict"
		return -9999
	end
	if c.strat then
		local veto = B.strategy_veto(o, c, state)
		if veto then
			o.defer = veto
			return -9999
		end
		if g > 0 then
			g = B.strategy_bonus(o, g, rep, c, state, prof)
			g = B.adaptive_gain(o, g, rep, c, state)
			g = B.plan_gain(o, g, rep, c, state)
			if c.mode_req == "collection" and (o.is_ach_relic or o.is_ach_relic_part or o.tag == "ach_souvenir") then g = g * 1.35 end
		end
	end
	if g > 0 and id and not c.spike and (B.wanted(id) or (o.part_item and B.wanted(o.part_item))) then
		g = g + math.max(g * 0.45, 700)
		o.strategy = "priority"
	end
	return g
end

function B.strategy_prepare(ctx, state, options, money, prof)
	local mode = B.shop_mode()
	if mode == "current" then return end
	local S = B.STRAT
	local c = ctx
	local hero = Heroes.GetLocal()
	c.view = shop.view
	c.attack = prof.attacker == true
	c.ranged = hero ~= nil and NPC.IsRanged(hero) == true
	c.plan = {}
	for _, id in ipairs(plan().items or {}) do c.plan[id] = true end
	local eq = {cores = 0}
	for _, e in ipairs(state.equipped or {}) do
		local d = ITEM_DATA[e.name] or {}
		local s = d.s or {}
		if d.boots then
			eq.boots = true
		elseif (e.cost or 0) >= 1500 and not B.is_raw_component(e.name) then
			eq.cores = eq.cores + 1
			if S.physical[e.name] or (s.damage or 0) >= 20 or (s.agi or 0) >= 15 then eq.damage = true end
			if S.clear[e.name] then eq.aoe = true end
		end
		if (s.attack_speed or 0) >= 15 or (s.agi or 0) >= 15 then eq.speed = true end
		if (s.lifesteal or 0) > 0 then eq.drain = true end
		if S.spell[e.name] then eq.spell = true end
	end
	c.eq = eq
	if mode == "strict" then
		c.mode = mode
		return
	end
	c.mode_req = mode
	c.phase = c.round >= 13 and "final" or c.round >= 10 and "late" or c.round >= 7 and "boss" or c.round >= 4 and "mid" or "start"
	c.pre_boss = B.is_pre_boss_shop()
	c.aps = hero and NPC.GetAttacksPerSecond and NPC.GetAttacksPerSecond(hero, false) or 0
	c.dmg = hero and ((NPC.GetMinDamage and NPC.GetMinDamage(hero) or 0) + (NPC.GetBonusDamage and NPC.GetBonusDamage(hero) or 0)) or 0
	c.primary = hero and ATTRIBUTE[Hero.GetPrimaryAttribute(hero)] or nil
	c.income = B.shop_budget(c.round, money)
	c.edges = {}
	local need = {}
	if c.round <= 6 and (state.real_items or 0) < 2 and (state.free or 0) >= 2 and ((c.attack and not eq.damage) or (not c.attack and not eq.spell)) then
		for id in pairs(B.item_set(c.attack and (c.ranged and S.alt_ranged or S.alt_melee) or S.alt_magic)) do need[id] = true end
	end
	if c.attack and c.crowd and not eq.aoe then need.item_maelstrom = true end
	if c.attack and c.ranged and (c.uptime or 1) < 0.35 then need.item_dragon_lance = true end
	if c.dry and not c.attack then need.item_aether_lens = true end
	if c.hurt and not c.ranged and (state.surv_owned or 0) == 0 then
		for id in pairs(S.tank) do need[id] = true end
	end
	local hk = (hero_key():gsub("_dc$", ""))
	if hk == "ursa" and c.crowd and not eq.aoe then need.item_bfury = true end
	if c.round >= 7 then
		if hk == "mars" and (c.hurt or not eq.speed) then need.item_sange_and_yasha = true end
		if hk == "sniper" and (c.hurt or c.dry) then need.item_skadi = true end
		if hk == "muerta" and c.hurt and (c.share or 1) < 0.50 then need.item_dc_paladin_sword = true end
	end
	if hk == "oracle" then
		need.item_ultimate_scepter, need.item_kaya_and_sange = true, true
		if c.dry or (state.counts.item_tiara_of_selemene or 0) > 0 then need.item_octarine_core = true end
		if c.hurt then need.item_bloodstone, need.item_shivas_guard = true, true end
	end
	if c.spike then
		c.goal = "health"
		if c.attack then need.item_sange = true end
	elseif c.dry and not c.attack then
		c.goal = "mana"
	elseif not eq.boots and (eq.cores > 0 or (c.uptime or 1) < 0.20) then
		c.goal = "mobility"
	elseif c.attack and not eq.damage then
		c.goal = "damage"
	elseif not c.attack and not eq.spell then
		c.goal = "spells"
	elseif c.attack and not eq.speed then
		c.goal = "speed"
		need.item_yasha = true
	else
		c.goal = "upgrade"
	end
	for id in pairs(need) do
		if not ITEM_DATA[id] or B.excluded(id) then need[id] = nil end
	end
	c.need = need
	if not (c.spike or c.dry or (eq.cores == 0 and not eq.boots)) then
		local route, best = B.route, 0
		local function allowed(id)
			return id and B.same_count(state.counts, id) == 0 and not B.excluded(id) and not B.NEVER_BUY[id] and not B.strat_unsupported(id, c)
		end
		for _, e in ipairs(state.equipped or {}) do
			if not B.is_raw_component(e.name) then
				if route and route.hero == hero and route.part == e.name and c.round >= route.round and c.round - route.round <= 2 and allowed(route.item) then
					c.finish, c.route = route.item, nil
					break
				end
				local w = (e.boots and 0.4 or 1) * (e.cost or 0)
				if w > best then
					local target, _, depth = B.core_part_of(e.name, c.view, state.counts)
					if depth == 1 and allowed(target) then
						best, c.finish = w, target
						c.route = {hero = hero, part = e.name, item = target, round = c.round}
					end
				end
			end
		end
		if c.route then B.route = c.route end
	end
	c.boss_key = B.boss_hint(c)
	for id in pairs(c.boss_key and S.bosses[c.boss_key] or (c.pre_boss and S.boss_any) or {}) do
		c.edges[id] = (c.edges[id] or 0) + (c.boss_key and 0.16 or 0.07)
	end
	if hero and Entities.Contains(hero) then
		c.metrics = B.strat_metrics(hero, c, state)
		c.baseline = B.strat_estimate(c, nil)
	end
	c.six = B.plan_six(c, state, options, money)
	c.mode, c.strat = mode, true
end

function B.best_pair(options, best, best_net, money, state, lam_fn, copy_fn, rescore, invalid)
	local cards = {}
	for _, o in ipairs(options) do
		if o.kind == nil and o.item and o.slot ~= nil and not invalid[o] and not o.order and (o.net or -1) > 0 and (o.cost or 0) > 0 and o.cost <= money then
			cards[#cards + 1] = o
		end
	end
	if #cards < 2 then return best end
	table.sort(cards, function(a, b) return a.net > b.net end)
	for i = #cards, 7, -1 do cards[i] = nil end
	local top, pick, touched = best_net, best, {}
	for _, first in ipairs(cards) do
		local left = money - first.cost
		local sim, dead
		for _, second in ipairs(cards) do
			if not dead and first ~= second and left >= second.cost and not B.same_item(first.item, second.item)
				and not B.is_part_of(first.item, second.item) and not B.is_part_of(second.item, first.item) then
				if not sim then
					sim = copy_fn(state)
					sim.money = left
					dead = first.apply(sim) == false
					sim._ph = nil
				end
				if not dead and (sim.free or 0) + (sim.bp_free or 0) > 0 then
					touched[second] = true
					local keep2 = second.net
					rescore(second, sim)
					local g2, rep2 = second.gain, second.replaced
					second.net = keep2
					local net = (g2 or 0) - lam_fn(left, sim) * second.cost
					if not rep2 and net > 0 and first.net + net > top then top, pick = first.net + net, first end
				end
			end
		end
	end
	for o in pairs(touched) do
		local keep = o.net
		rescore(o)
		o.net = keep
	end
	if pick ~= best then
		local key = tostring(pick.item) .. ">" .. tostring(best.item)
		if B._pair_log ~= key then
			B._pair_log = key
			Log.Write("[Build] Пара карточек: сначала " .. tostring(pick.item):gsub("^item_", "") .. " вместо " .. tostring(best.item):gsub("^item_", ""))
		end
	end
	return pick
end

function B.life_urgent(life)
	if life.unknown or (life.total or 0) == 0 then return false end
	local left = life.filled or 0
	if left < B.life_target(life) then return true end
	return left <= 1 or (left == 2 and B.is_late_shop())
end

local function life_option(life)
	local urgent = B.life_urgent(life)
	life.cost = life.price
	life.note = string.format(S.why_life, life.filled, life.total)
	life.tag = string.format("life %d/%d", life.filled or 0, life.total or 0)
	life.worth = function()
		if urgent then return math.max(50000, life.price * 10) end
		return life.price + ((life.filled == 2 and not life.unknown) and 300 or 100)
	end
	life.apply = function() end
	return life
end

function B.craft_option(entry, prof, v, init_state)
	entry.cost = entry.price
	entry.is_craft = true
	entry.is_upgrade = true
	local item = entry.item
	local consumed = entry.consumed or {}
	if entry.unknown_craft then
		entry.tag = "craft_recipe"
		entry.mult = 1.15
		entry.is_core = true
		entry.worth = function(state)
			local cap_n = B.owned_cap_count(state)
			return cap_n >= 6 and 2200 or 1400
		end
		entry.apply = function() end
		return entry
	end
	local sc = B.smart_step(v, item)
	local is_banned = B.NEVER_BUY[item] == true or B.EARLY_JUNK[item] == true or B.dual_blocks_trident(item, v) or B.eats_reserved(item, v)
		or (B.SUPPORT_AURA[item] and #consumed < 2 and not B.path_step(v, item) and not B.plan_index(item) and not ACH.is_target_relic(item)
		and not B.core_part_of(item, v)
		and not (sc and (sc.rank or 99) <= 3 and (sc.rate or 0) >= 0.16 and (sc.delta or 0) >= 0.07))
	entry.worth = function(state)
		if is_banned then return -9999 end
		local gain, _, replaced, _, _, _, mult, tag, is_core, used_n = slot_change(item, consumed, state, prof, v, 1500)
		entry.tag = "craft:" .. (tag or "upg")
		entry.mult = mult or 1.0
		local un = math.max(used_n or 0, #consumed)
		local cap_n = B.owned_cap_count(state)
		local slot_relief = (un >= 2 and (cap_n >= 6 and 2400 or 1650) or (cap_n >= 6 and 1100 or 750))
		entry.is_core = is_core or ((mult or 0) >= 0.80) or (un >= 2 and (mult or 0) >= 0.68)
		local floor_val = ((mult or 0) >= 0.72) and slot_relief or (gain + slot_relief)
		local ach_c = (ACH.is_target_relic(item) and B.count_owned(item) == 0) and 2400 or 0
		return math.max(gain + slot_relief, floor_val) + ach_c, replaced
	end
	entry.apply = function(state) return apply_purchase(item, consumed, state, prof, v, 1500) end
	return entry
end

function B.observe_combat(t)
	if t < (B.cs_at or 0) then return end
	B.cs_at = t + 0.5
	local sh = __require("assets.dc_shared") or {}
	local stage = sh.run_stage or ""
	local r = B.room
	if sh.in_airlock or stage:sub(1, 7) ~= "combat_" then
		if r and sh.in_airlock then r.closed = true end
		return
	end
	local hero = Heroes.GetLocal()
	if not hero or not Entities.Contains(hero) then return end
	local idx = Entity.GetIndex(hero)
	if not r or r.closed or r.stage ~= stage or r.idx ~= idx then
		r = {idx = idx, stage = stage, round = B.current_round(), n = 0, low = 0, dry = 0, crowd = 0, deaths = 0, incoming = 0, spells = 0,
			foes = 0, attacks = 0, reach = {}, hit_dmg = 0, cast_dmg = 0, events = 0, peak = 0, max_hp = Entity.GetMaxHealth(hero)}
		B.room = r
	end
	if not Entity.IsAlive(hero) then
		if not r.dead then r.deaths = r.deaths + 1 end
		r.dead = true
		return
	end
	r.dead = false
	local pos = Entity.GetAbsOrigin(hero)
	local foes = __require("assets.dc_fight").enemies(hero, pos, 1000)
	local ne = #foes
	if ne == 0 then return end
	r.n = r.n + 1
	if r.reach then
		local near
		for _, e in ipairs(foes) do
			local d = math.sqrt((e.x - pos.x) ^ 2 + (e.y - pos.y) ^ 2) - (e.hull or 24)
			if not near or d < near then near = d end
		end
		local range = (NPC.GetAttackRange(hero) or 0) + (NPC.GetAttackRangeBonus(hero) or 0) + (NPC.GetHullRadius(hero) or 24)
		local bin = math.floor(B.clamp(math.ceil((near - range) / 10), -60, 60))
		r.reach[bin] = (r.reach[bin] or 0) + 1
		r.foes = r.foes + ne
		r.max_hp = Entity.GetMaxHealth(hero)
		if NPC.IsAttacking and NPC.IsAttacking(hero) then r.attacks = r.attacks + 1 end
	end
	if ne >= 5 then r.crowd = r.crowd + 1 end
	if Entity.GetHealth(hero) < Entity.GetMaxHealth(hero) * 0.32 then r.low = r.low + 1 end
	local mp = NPC.GetMaxMana(hero) or 0
	if mp > 0 and NPC.GetMana(hero) < mp * 0.18 then r.dry = r.dry + 1 end
end

function build.OnEntityHurt(data)
	local r = B.room
	if not r or r.closed or not data or not data.target or not Entities.Contains(data.target) then return end
	local amount = tonumber(data.damage) or 0
	if not (amount > 0 and amount < math.huge) then return end
	local src = data.source
	local mine = src and Entities.Contains(src) and Entity.GetIndex(src) == r.idx
	if Entity.GetIndex(data.target) ~= r.idx then
		if mine and r.hit_dmg and Entities.Contains(data.target) and not Entity.IsSameTeam(src, data.target) then
			if data.ability then
				r.cast_dmg = r.cast_dmg + amount
			elseif data.isAttack == true then
				r.hit_dmg = r.hit_dmg + amount
			else
				return
			end
			r.events = r.events + 1
		end
		return
	end
	if mine then return end
	if (r.max_hp or 0) > 0 then r.peak = math.max(r.peak or 0, amount / r.max_hp) end
	r.incoming = r.incoming + amount
	if data.ability then r.spells = r.spells + amount end
end

function B.shop_context(round_num)
	local run = __require("assets.dc_shared").run or {}
	local goals = run.objectives or {}
	local ctx = {round = round_num, relics = {}, specs = __require("assets.dc_fight").ITEMS}
	ctx.boss = round_num >= 13 or (not run.boss_killed and not run.in_airlock and goals.DefeatBoss == false)
	ctx.wave = not ctx.boss and (goals.Survive == false or (round_num > 0 and round_num <= 4))
	if not Engine.IsInGame() or Engine.GetLevelNameShort() ~= "camp" then return ctx end
	local hero = Heroes.GetLocal()
	if not hero or not Entities.Contains(hero) then return ctx end
	local mana = NPC.GetMaxMana(hero) or 0
	ctx.dry = mana > 0 and NPC.GetMana(hero) < mana * 0.35
	ctx.hurt = Entity.GetHealth(hero) < Entity.GetMaxHealth(hero) * 0.6
	local room = B.room
	if room and room.idx == Entity.GetIndex(hero) and (round_num <= 0 or (room.round or 0) <= 0 or round_num - room.round <= 2) then
		local n = room.n
		if room.deaths > 0 or (n >= 8 and room.low / n >= 0.15) then ctx.hurt, ctx.fragile = true, true end
		if n >= 8 and room.dry / n >= 0.25 then ctx.dry = true end
		if n >= 8 and room.crowd / n >= 0.35 then ctx.crowd = true end
		if room.incoming >= 600 and room.spells / room.incoming >= 0.5 then ctx.magic = true end
		ctx.room = room
		ctx.uptime = n >= 8 and (room.attacks or 0) / n or nil
		if n >= 8 and (room.events or 0) >= 8 and room.hit_dmg then ctx.share = room.hit_dmg / math.max(1, room.hit_dmg + (room.cast_dmg or 0)) end
		ctx.spike = (room.peak or 0) >= (room.deaths > 0 and 0.75 or 1)
	end
	local team = Entity.GetTeamNum(hero)
	for i, h in ipairs(Heroes.GetAll() or {}) do
		if i > 12 then break end
		if h ~= hero and Entities.Contains(h) and Entity.GetTeamNum(h) == team and Entity.IsAlive(h) and not NPC.IsIllusion(h) then
			ctx.team = true
			if Entity.GetHealth(h) < Entity.GetMaxHealth(h) * 0.68 then ctx.team_hurt = true end
		end
	end
	for i, m in ipairs(NPC.GetModifiers(hero) or {}) do
		if i > 96 then break end
		local name = (Modifier.GetName(m) or ""):gsub("^modifier_", ""):gsub("^item_", "")
		local key = name:match("^dark_carnival_relic_(.+)$")
		if key and SOUVENIR_TIER[key] then ctx.relics[key] = true end
	end
	for _, slot in ipairs({15, 16}) do
		local item = NPC.GetItemByIndex(hero, slot)
		local key = item and Entities.Contains(item) and (Ability.GetName(item) or ""):match("^item_dark_carnival_relic_(.+)$")
		if key then ctx.relics[key] = true end
	end
	for i, idx in ipairs(B.loose_queue or {}) do
		if i > 12 then break end
		local ent = B.seen_affixes and B.live_affix(idx, B.seen_affixes[idx])
		if ent and Entity.GetOwner(ent) == hero then
			local id = Ability.GetName(ent)
			if id == "item_dark_carnival_affix_item_active_bonus" or id == "item_dark_carnival_affix_item_extra_charge" then
				ctx.active_affix = true
			elseif id == "item_dark_carnival_affix_item_stat_bonus" then
				ctx.stat_affix = true
			end
		end
	end
	return ctx
end

function B.shop_roles(ctx, name)
	local d = ITEM_DATA[name] or {}
	local s, spec = d.s or {}, ctx.specs[name] or {}
	local team = d.act and (spec.when == "team_hurt" or name == "item_pipe" or name == "item_crimson_guard")
	return d.boots or d.mob or (s.ms or 0) > 0, (s.mana or 0) > 0 or (s.mana_regen or 0) > 0,
		spec.role == "aoe" or spec.role == "ground", team
end

function B.shop_coverage(ctx, state)
	local have = {}
	for _, e in ipairs(state.equipped or {}) do
		local move, mana, area, team = B.shop_roles(ctx, e.name)
		have.move, have.mana = have.move or move, have.mana or mana
		have.area, have.team = have.area or area, have.team or team
		have.survival = have.survival or (B.SURVIVAL[e.name] and (e.cost or 0) >= 1400)
		have.active = have.active or (ITEM_DATA[e.name] and ITEM_DATA[e.name].act)
	end
	return have
end

function B.shop_adjust(ctx, have, o, state, prof, view, replaced)
	if o.kind == "part" then
		local gap = math.max(0, o.parent_cost - state.money) / o.parent_cost
		return 1 - B.clamp(gap * (ctx.round >= 10 and 0.32 or 0.20), 0, 0.16)
	end
	if o.aug_fit == "curse" or o.is_curse or o.unknown_craft or B.NEVER_BUY[o.item] then return 1 end
	local function matches(aug)
		if not next(ctx.relics) or not aug or (aug.rarity or 1) < 0 or aug.fit == "bad" then return false end
		local id = (B.affix_name(aug) or aug.ability or ""):gsub("^item_dark_carnival_affix_", "")
		for key in pairs(ctx.relics) do
			if id:find("relic_" .. key .. "_", 1, true) == 1 then return true end
		end
		return false
	end
	local bonus = matches(o.aug) and 0.08 or 0
	for _, aug in ipairs(o.augments or {}) do
		if matches(aug) then bonus = 0.06; break end
	end
	local name = o.item
	local d = ITEM_DATA[name]
	if not d or B.is_raw_component(name) then return 1 + bonus end
	local move, mana, area, team = B.shop_roles(ctx, name)
	local s, spec = d.s or {}, ctx.specs[name] or {}
	if move and not have.move then bonus = bonus + 0.06 end
	if mana and not have.mana and (ctx.dry or not prof.attacker) then bonus = bonus + (ctx.dry and 0.06 or 0.03) end
	if B.SURVIVAL[name] and not have.survival then
		bonus = bonus + ((ctx.hurt or prof.surv) and 0.07 or (ctx.round >= 10 and 0.04 or 0.02))
	end
	if ctx.team then
		if team and not have.team then bonus = bonus + (ctx.team_hurt and 0.09 or 0.04) end
		if replaced and not team and select(4, B.shop_roles(ctx, replaced.name)) then bonus = bonus - 0.08 end
	end
	if ctx.boss then
		local offense = prof.attacker and ((s.damage or 0) > 0 or (s.attack_speed or 0) > 0)
			or (not prof.attacker and ((s.spell_amp or 0) > 0 or (s.cdr or 0) > 0))
		if spec.role == "nuke" or offense then bonus = bonus + 0.05 end
	elseif area and not have.area then
		bonus = bonus + (ctx.wave and 0.07 or 0.03)
	end
	if ctx.fragile and B.SURVIVAL[name] then bonus = bonus + 0.03 end
	if ctx.magic and (s.magic_res or 0) > 0 then bonus = bonus + 0.05 end
	if ctx.crowd and area and not ctx.boss then bonus = bonus + 0.03 end
	if ctx.active_affix and d.act and not have.active then bonus = bonus + 0.04 end
	if ctx.stat_affix and d.s then
		local _, stats = item_worth(name, prof)
		if (stats or 0) >= 1800 then bonus = bonus + 0.03 end
	end
	local step = B.path_step(view, name)
	if step and type(step.round) == "number" and ctx.round > 0 then
		bonus = bonus + B.clamp((ctx.round + 1 - step.round) * 0.015, -0.04, 0.04)
	end
	if o.is_upgrade and o.cost and o.cost <= state.money then bonus = bonus + 0.04 end
	return 1 + B.clamp(bonus + B.utility_loss(ctx, o, state, replaced), -0.12, 0.12)
end

function B.before_life(p)
	return p.is_core and p.kind ~= "part" and not p.unknown_craft and p.aug_fit ~= "curse" and not p.is_curse
end

local function plan_shop(options, money, inventory, prof)
	local function copy_state(t)
		local copy = {}
		for k, value in pairs(t) do
			copy[k] = type(value) == "table" and copy_state(value) or value
		end
		return copy
	end
	local state = copy_state(inventory)
	local ctx = B.shop_context(B.current_round())
	local final_s, late_s = ctx.round >= 13, ctx.round >= 10
	pcall(B.strategy_prepare, ctx, state, options, money, prof or {})
	local have = B.shop_coverage(ctx, state)
	for name, count in pairs(state.counts or {}) do
		local key = name:match("^item_dark_carnival_relic_(.+)$")
		if key and count > 0 then ctx.relics[key] = true end
	end
	local function eff_lambda(rem, st)
		if final_s then
			if (st.empty_sockets or 0) > 0 then return 0.25 end
			return rem >= 2200 and 0.44 or 0.56
		end
		local ph = B.build_phase(st, shop.view)
		if ph == "affixes" then
			if rem >= 3000 then return 0.52 end
			return (st.empty_sockets or 0) > 0 and 0.68 or 0.78
		end
		if (st.free or 0) == 0 then
			if rem <= 3000 then return late_s and 0.78 or 0.88 end
			return math.max(0.46, 0.88 - (rem - 3000) / 10000)
		end
		if (st.free or 0) == 1 and rem >= 2600 then
			local base_l = late_s and 0.78 or 0.86
			return math.max(0.56, base_l - (rem - 2600) / 12500)
		end
		if (st.real_items or 0) <= 1 and rem >= 1500 then
			return 0.86
		elseif rem >= 3600 then
			return math.max(late_s and 0.60 or 0.68, 0.92 - (rem - 3600) / 14500)
		end
		return late_s and 0.84 or 0.92
	end

	local CASTER_CORE = {
		item_octarine_core = true, item_ultimate_scepter = true, item_kaya_and_sange = true,
		item_yasha_and_kaya = true, item_bloodstone = true, item_shivas_guard = true,
		item_refresher = true, item_dc_spell_prism = true, item_dc_timeless_relic = true,
		item_aghanims_shard = true, item_veil_of_discord = true, item_dc_boots_of_bearing = true,
		item_guardian_greaves = true,
	}
	local PHYS_ONLY = {
		item_sange_and_yasha = true, item_greater_crit = true, item_lesser_crit = true,
		item_desolator = true, item_bfury = true, item_monkey_king_bar = true,
		item_butterfly = true, item_mjollnir = true, item_maelstrom = true,
		item_echo_sabre = true, item_harpoon = true, item_mask_of_madness = true,
		item_armlet = true, item_basher = true, item_abyssal_blade = true,
		item_dc_ballista = true, item_hydras_breath = true,
	}
	local CASTER_ONLY = {
		item_octarine_core = true, item_kaya_and_sange = true, item_veil_of_discord = true,
		item_aether_lens = true, item_dc_timeless_relic = true, item_wand_of_the_brine = true,
	}
	local hplan = plan()
	local is_attacker = (hplan and hplan.attacker == true) or (prof and prof.attacker == true)
	local plan_set = {}
	if hplan and hplan.items then
		for _, itn in ipairs(hplan.items) do plan_set[itn] = true end
	end

	state.money = money
	local function quality_ok(o)
		return o.orb or not o.replaced or o.kind == "craft" or o.is_core or (o.mult or 0) >= 0.92 or ACH.is_target_relic(o.item)
	end
	local function score(o, st)
		st = st or state
		local g, rep = o.worth(st)
		if g and (o.kind == nil or o.kind == "offer") and not o.is_upgrade and B.drain_block(o.item) then g = -9999 end
		if g and g > 0 and o.kind ~= "life" then
			g = g * B.shop_adjust(ctx, have, o, st, prof, shop.view, rep)
		end
		if g and g > 0 and o.item and o.kind ~= "affix" and o.kind ~= "life" then
			local iname = o.item
			if plan_set[iname] then
				g = g * 1.18
			elseif not is_attacker then
				if CASTER_CORE[iname] then g = g * 1.22
				elseif PHYS_ONLY[iname] then g = g * 0.55 end
			else
				if CASTER_ONLY[iname] then g = g * 0.62 end
			end
		end
		local ok_s, g_s = pcall(B.strategy_score, o, g or 0, rep, ctx, st, prof or {})
		if ok_s then g = g_s end
		o.gain, o.replaced, o.net = g or 0, rep, nil
	end
	for _, o in ipairs(options) do
		o.order, o.replaced_then = nil, nil
		score(o)
	end
	local synth = {}
	local part_slots_free = ((state and state.free) or 0) + ((state and state.bp_free) or 0)
	for _, o in ipairs(options) do
		if o.kind == nil and o.parts and o.slot ~= nil and (o.cost or 0) > money and part_slots_free > 0 then
			local want = o.pinned or o.is_core
				or (o.is_upgrade and (o.mult or 0) >= 0.85)
				or (o.mult or 0) >= 0.90
				or (final_s and (o.mult or 0) >= 0.78 and (o.gain or 0) > 0)
			if want and o.gain > 0 and o.aug_fit ~= "curse" and not B.NEVER_BUY[o.item] and B.allow_partial_aura(o, money) then
				local part = B.next_unowned_part and B.next_unowned_part(o, nil, money) or nil
				if part and not part.recipe and not B.NEVER_BUY[part.item] and (part.price or 0) > 0 and part.price <= money then
					local unowned_non_recipe = 0
					for _, p in ipairs(o.parts) do
						if not p.owned and not p.recipe then unowned_non_recipe = unowned_non_recipe + 1 end
					end
					local base_w = item_worth(part.item, prof or {}, 0, part.price or 0)
					if not base_w then base_w = (part.price or 0) * 0.94 end
					local pw = base_w * 0.92 + (o.pinned and 140 or 0)
					local pin = part.item or ("row:" .. tostring(part.index))
					local ptag = string.format("шаг->%s:%s",
						tostring(o.item):gsub("^item_", ""), tostring(pin):gsub("^item_", ""))
					local popt = { kind = "part", item = o.item, slot = o.slot, parts = o.parts,
						cost = part.price, tag = ptag, mult = o.mult, is_core = o.is_core,
						is_upgrade = true, is_save_step = true, pinned = o.pinned,
						parent_cost = o.cost, parent_item = o.item, part_item = part.item }
					popt.worth = function(st)
						if (st.free or 0) + (st.bp_free or 0) <= 0 then return -9999 end
						local progress = B.clamp(st.money / o.cost, 0, 1)
						return pw + ((not final_s and unowned_non_recipe <= 1) and 650 * progress or 0)
					end
					popt.apply = function(st)
						return place_purchase(pin, st, part.price, base_w, 1, {}, {})
					end
					synth[#synth + 1] = popt
				end
			end
		end
	end
	for _, p in ipairs(synth) do
		score(p)
		options[#options + 1] = p
	end
	local lambda = eff_lambda(money, state)

	local save_target, save_net
	if not final_s then
		local best_craft_save, best_craft_cost
		for _, o in ipairs(options) do
			if o.kind == "craft" and o.cost and o.cost > money and (o.gain or 0) > lambda * o.cost then
				if not best_craft_save or o.cost < best_craft_cost then
					best_craft_save, best_craft_cost = o, o.cost
				end
			end
		end
		if best_craft_save then
			save_target, save_net = best_craft_save, 1e9
		end
	end

	if not save_target then
		local cur_cap_sv = B.owned_cap_count(state)
		local cap_sv = B.max_items_cap()
		for _, o in ipairs(options) do
			local ach_r_sv = ACH.is_target_relic(o.item) and o.aug_fit ~= "curse" and B.count_owned(o.item) == 0
			local high_prio = o.is_core or (o.is_upgrade and (o.mult or 0) >= 0.95) or ((o.mult or 0) >= 1.15 and o.parts) or ach_r_sv
			if final_s then high_prio = (o.pinned == true) end
			local allowed_sv = ((cur_cap_sv < cap_sv) or o.is_upgrade or (not B.is_cap_item(o.item))) or (final_s and o.pinned) or ach_r_sv
			if allowed_sv and high_prio and not TOOL_GOLD[o.item] and o.kind ~= "craft" and o.item and o.cost and o.cost > money and o.gain and o.gain > lambda * o.cost and o.aug_fit ~= "curse" then
				local min_frac = o.parts and 0.30 or 0.58
				if money >= o.cost * min_frac or (o.cost - money) <= 2000 or o.pinned then
					local sn = (o.gain - lambda * o.cost) + (o.pinned and 300 or 0) + (o.is_core and 430 or 0) + (o.is_upgrade and 350 or 0)
					if not save_target or sn > save_net then save_target, save_net = o, sn end
				end
			end
		end
	end
	if save_target and ctx.strat and not B.save_ok(save_target, ctx, money) then save_target = nil end
	shop.save_target = save_target

	local picked, invalid, life = {}, {}, nil
	for _, option in ipairs(options) do
		if option.kind == "life" and (option.cost or 0) > 0 then life = option break end
	end
	local function commit(o)
		local applied = o.apply(state)
		state._ph = nil
		if applied == false then
			invalid[o] = true
			o.gain, o.net = -9999, -9999
			return false
		end
		o.order, o.replaced_then = #picked + 1, o.replaced
		picked[#picked + 1] = o
		money = money - o.cost
		state.money = money
		local relic = o.item and o.item:match("^item_dark_carnival_relic_(.+)$")
		if relic and o.kind ~= "part" then ctx.relics[relic] = true end
		have = B.shop_coverage(ctx, state)
		return true
	end
	for _ = 1, #options do
		if #picked >= 10 then break end
		local priority = life and not life.order and money >= life.cost
		local urgent = priority and B.life_urgent(life)
		state.money = money
		local lam = eff_lambda(money, state)
		local best, best_net
		for _, o in ipairs(options) do
			if o.kind ~= "life" and not invalid[o] and not o.order and o.cost and (o.cost > 0 or (o.kind == "craft" and o.cost == 0)) and o.cost <= money then
				if #picked > 0 then score(o) end
				local blocked_by_save = save_target and TOOL_GOLD[o.item] ~= nil
				local same_save_step = o.is_save_step and save_target and o.parent_item == save_target.item
				if save_target and o.kind ~= "life" and o.kind ~= "craft" and not same_save_step then
					if save_target.kind == "craft" then
						local keep_need = save_target.cost * 0.85
						if (money - o.cost) < keep_need and not (o.item == "item_aghanims_shard" and money >= o.cost + save_target.cost * 0.5) then
							blocked_by_save = true
						end
					elseif o.kind == "part" and not final_s then
						if not (o.part_item and B.is_part_of(o.part_item, save_target.item))
							and (money - o.cost) < save_target.cost * 0.65 then
							blocked_by_save = true
						end
					elseif not o.is_core
						and not o.is_ach_relic
						and not o.is_ach_relic_part
						and not o.is_boots_upgrade
						and not o.orb
						and not (o.is_upgrade and (o.mult or 0) >= 0.96)
						and not (o.item and B.is_part_of(o.item, save_target.item)) then
						if (money - o.cost) < save_target.cost * 0.62 then
							blocked_by_save = true
						end
					end
				end
				if not blocked_by_save then
					local net = quality_ok(o) and (o.gain - lam * o.cost) or -9999
					if net > 0 and not urgent and (not best or net > best_net) then
						best, best_net = o, net
					end
					o.net = net
				end
			end
		end
		if best and best.kind == nil and #picked == 0 and ctx.strat then best = B.best_pair(options, best, best_net, money, state, eff_lambda, copy_state, score, invalid) end
		if not best and priority then best = life end
		if not best then break end
		commit(best)
	end
	if final_s and #picked == 0 then
		local best_left, best_gain
		for _, o in ipairs(options) do
			if o.kind ~= "life" and o.cost and o.cost > 0 and o.cost <= money and quality_ok(o) then
				local g = o.gain
				if g > 0 and not (save_target and TOOL_GOLD[o.item]) and (not best_gain or g > best_gain) then best_left, best_gain = o, g end
			end
		end
		if best_left and commit(best_left) then
			Log.Write(string.format("[Build] Финальная лавка: тратим остаток золота на %s (+%d)",
				tostring(best_left.item or best_left.tag or "?"):gsub("^item_", ""), math.floor(best_gain or 0)))
		end
	end
	return picked, money, lambda
end

local function read_shop(skip_life, light)
	if not Engine.IsInGame() or Engine.GetLevelNameShort() ~= "camp" then return end
	local container = find("BasicItemsContainer", true)
	if not container then return end
	local v = B.stats_view()
	local sparse = v and v.data and (v.data.games or 0) < 40 and HERO_PLAN[hero_key()]
	local prof = hero_profile(not sparse and v or nil)
	shop.prof, shop.view = prof, v
	shop.money = gold()
	local state = inventory_state(prof, v)
	state.money = shop.money
	shop.state = state
	shop.counts = {}
	for name, n in pairs(state.counts) do shop.counts[name] = n end

	local autoplay = PAGES.find(PAGES.main, "Self-Play", "Enable")
	local is_bot = autoplay ~= nil and autoplay:Get()

	local options = {}
	local offers = {}
	for i = 0, container:GetChildCount() - 1 do
		local card = container:GetChild(i)
		if card and card:IsVisible() then
			local offer = read_offer(card)
			offer.slot = i
			B.locked_slots = B.locked_slots or {}
			B.lock_pending = B.lock_pending or {}
			local tracked = B.locked_slots[i]
			local pend = B.lock_pending[i]
			if pend and os.clock() >= (pend.until_t or 0) then
				B.lock_pending[i] = nil
				pend = nil
			end
			if B.bot_pins and type(tracked) == "string" and tracked ~= offer.item then B.bot_pins[tracked] = nil end
			if offer.item then
				if pend and pend.item == offer.item then
					offer.pinned = pend.want
					if pend.want then B.locked_slots[i] = offer.item else B.locked_slots[i] = nil end
				elseif offer.pinned then
					B.locked_slots[i] = offer.item
				elseif tracked == offer.item then
					offer.pinned = true
				elseif tracked ~= nil and tracked ~= offer.item then
					B.locked_slots[i] = nil
				end
				offers[#offers + 1] = card_option(offer, prof, v, state)
				options[#options + 1] = offer
			elseif tracked ~= nil then
				B.locked_slots[i] = nil
			end
		end
	end
	if light then
		shop.offers = offers
		return
	end
	local specials = read_specials(state.counts)
	for _, entry in ipairs(specials.crafts or {}) do options[#options + 1] = B.craft_option(entry, prof, v, state) end
	for _, entry in ipairs(specials.scrolls) do options[#options + 1] = scroll_option(entry, prof, v, state) end
	for _, entry in ipairs(specials.offers) do options[#options + 1] = lto_option(entry, prof, v, is_bot) end
	if specials.life and is_bot and not skip_life and (ui.max_lives:Get() or B.boss_lives_only()) then options[#options + 1] = life_option(specials.life) end

	local picked, left, lam = plan_shop(options, shop.money, state, prof)
	shop.offers, shop.specials, shop.picked, shop.left, shop.lambda = offers, specials, picked, left, lam
end

local GOOD, BAD, GOLD = Color(110, 210, 110, 255), Color(230, 85, 80, 255), Color(255, 200, 90, 255)
local images = {}

local function image(path)
	local handle = images[path]
	if handle == nil then
		local bud = B.img_budget or 4
		if bud <= 0 then return nil end
		B.img_budget = bud - 1
		local ok_i, h = pcall(Render.LoadImage, path)
		handle = ok_i and h and h ~= 0 and h or false
		images[path] = handle
	end
	return handle
end

local function load_item_icon(item)
	if item:find("^item_recipe_") then return image("panorama/images/items/recipe_png.vtex_c") end
	local relic = item:match("^item_dark_carnival_relic_(.+)$")
	if relic then
		return image("panorama/images/items/dark_carnival_game_mode/dark_carnival_relic_" .. relic .. "_png.vtex_c")
			or image("panorama/images/dota_plus/relic_icon_png.vtex_c")
	end
	local data = ITEM_DATA[item]
	local tex = data and data.tex or item:sub(6):gsub("^dc_", "")
	return image("panorama/images/items/" .. tex .. "_png.vtex_c")
end

local item_icons = {}
local function item_icon(item)
	if not item then return nil end
	local handle = item_icons[item]
	if handle == nil then
		handle = load_item_icon(item)
		if handle == nil or (B.img_budget or 1) <= 0 then return handle or nil end
		item_icons[item] = handle
	end
	return handle or nil
end

local function draw_image(handle, x, y, w, h, alpha, gray)
	if not handle then return end
	Render.Image(handle, Vec2(x, y), Vec2(w, h), Color(255, 255, 255, alpha or (gray and 215) or 255), 4,
		Enum.DrawFlags.RoundCornersAll, Vec2(0, 0), Vec2(1, 1), false)
end

local function fmt(n)
	local s = tostring(round(n))
	local sign, digits = s:match("^(-?)(%d+)$")
	if not digits then return s end
	return sign .. digits:reverse():gsub("(%d%d%d)", "%1 "):reverse():gsub("^ ", "")
end

local function fill(x, y, w, h, color, r)
	Render.FilledRect(Vec2(x, y), Vec2(x + w, y + h), color, r or 6, Enum.DrawFlags.RoundCornersAll)
end

local function glow(x, y, w, h, color, radius)
	for i = 1, 3 do
		local d = i * 2
		Render.Rect(Vec2(x - d, y - d), Vec2(x + w + d, y + h + d), Color(color.r, color.g, color.b, 70 - i * 20), radius + d,
			Enum.DrawFlags.RoundCornersAll, 2)
	end
end

local function frame_rect(x, y, w, h, color, r, thick)
	Render.Rect(Vec2(x, y), Vec2(x + w, y + h), color, r or 6, Enum.DrawFlags.RoundCornersAll, thick or 1)
end

local TAG_H = 20

local function tag_tail(tag)
	if tag[2] and tag.note then
		local tail = tag.tail
		if not tail then tail = tag[2] .. " · " .. tag.note; tag.tail = tail end
		return tail
	end
	return tag[2] or tag.note
end

local function tag_width(tag)
	if tag.w then return tag.w end
	local w = 16 + measure(12, tag[1]).x
	local tail = tag_tail(tag)
	if tail then w = w + 5 + measure(11, tail).x end
	tag.w = w
	return w
end

local function tag_row(x, y, tags, bg, right, max_w)
	local lines, line, used = {}, {}, 0
	for _, tag in ipairs(tags) do
		local w = tag_width(tag)
		if #line > 0 and max_w and used + w > max_w then
			lines[#lines + 1], line, used = line, {}, 0
		end
		line[#line + 1] = tag
		used = used + w + 4
	end
	if #line > 0 then lines[#lines + 1] = line end
	for i, row in ipairs(lines) do
		local ly = y - (#lines - i) * (TAG_H + 4)
		local total = 0
		for _, tag in ipairs(row) do total = total + tag_width(tag) + 4 end
		local lx = right and (x - total + 4) or x
		for _, tag in ipairs(row) do
			local w = tag_width(tag)
			local color = tag[3] or GOLD
			fill(lx, ly, w, TAG_H, Color(bg.r, bg.g, bg.b, 235), 5)
			frame_rect(lx, ly, w, TAG_H, Color(color.r, color.g, color.b, 60), 5, 1)
			local vs = measure(12, tag[1])
			Render.Text(font, 12, tag[1], Vec2(lx + 8, ly + TAG_H / 2 - vs.y / 2), color)
			local tail = tag_tail(tag)
			if tail then
				local ts = measure(11, tail)
				Render.Text(font, 11, tail, Vec2(lx + 13 + vs.x, ly + TAG_H / 2 - ts.y / 2), Color(165, 165, 175, 255))
			end
			lx = lx + w + 4
		end
	end
end

local function ribbon(r, label)
	local s = measure(12, label)
	local w, h = s.x + 20, s.y + 8
	local x, y = r.x + r.w / 2 - w / 2, r.y - h + 3
	fill(x, y, w, h, GOLD, h / 2)
	Render.Text(font, 12, label, Vec2(x + 10, y + 4), Color(30, 22, 10, 255))
end

local function stats_view()
	local hero = Heroes.GetLocal()
	return hero and STATS.view(NPC.GetUnitName(hero)) or nil
end

local SCALE = {
	Color(95, 215, 105, 255), Color(170, 225, 120, 255), Color(235, 235, 240, 255), Color(240, 170, 90, 255), Color(235, 95, 90, 255),
}

local function wr_color(wr, base)
	local d = (wr - (base or 0.5)) * 100
	if d >= 5 then return SCALE[1] end
	if d >= 2 then return SCALE[2] end
	if d > -2 then return SCALE[3] end
	if d > -5 then return SCALE[4] end
	return SCALE[5]
end

local function pick_color(rate)
	if rate >= 0.4 then return SCALE[1] end
	if rate >= 0.2 then return SCALE[2] end
	if rate >= 0.1 then return SCALE[3] end
	if rate >= 0.05 then return SCALE[4] end
	return SCALE[5]
end

local function offer_tags(v, row, tags)
	if row and row.wr and row.bought >= 2 then
		tags[#tags + 1] = {STATS.pct(row.wr), S.win_word, wr_color(row.wr, v.data.wr), note = string.format(S.runs, row.bought)}
	end
	if row and row.take_rate and row.offered >= 5 then
		tags[#tags + 1] = {STATS.pct(row.take_rate), S.picked_word, pick_color(row.take_rate)}
	end
	return tags
end

local function core_of(v, item)
	if not item then return nil end
	local direct = B.path_step(v, item)
	if direct then return direct, false end
	local parent, pshare, pdepth = B.core_part_of(item, v, shop.counts)
	if parent and (pdepth or 99) <= 2 then
		local step = B.path_step(v, parent) or {item = parent, share = pshare or 0.35}
		return step, true
	end
	return nil
end

local function item_tags(v, item, row)
	local tags = {}
	if not (v and item) then return tags end
	offer_tags(v, row or v.shop[item], tags)
	return tags
end

local function special_row(v, e)
	if not v then return nil end
	if e.aug then
		local name = STATS.match_augment(v, B.affix_name(e.aug) or e.aug.ability, e.aug.lines or {})
		return name and v.scrolls[name]
	end
	return v.lto[e.item] or v.shop[e.item]
end

local function draw_card(offer, c, v)
	local r = offer.rect
	if not (r and r.w > 0) then return end
	local visual = offer.visual
	if not visual or visual.view ~= v or visual.aug_fit ~= offer.aug_fit then
		local core, part = core_of(v, offer.item)
		local label = core and (part and S.core_part .. " " .. upper(item_title(core.item))
			or string.format(S.core_share, math.floor(core.share * 100 + 0.5)))
		local tags = item_tags(v, offer.item)
		if offer.aug_fit == "great" then
			tags[#tags + 1] = {"+", S.aug_great, Color(120, 225, 120, 255)}
		elseif offer.aug_fit == "good" then
			tags[#tags + 1] = {"+", S.aug_good, GOLD}
		elseif offer.aug_fit == "curse" then
			tags[#tags + 1] = {"!", S.aug_curse, Color(235, 105, 100, 255)}
		elseif offer.aug_fit == "weak" and (offer.augments and #offer.augments > 0) then
			tags[#tags + 1] = {"·", S.aug_weak, Color(165, 165, 178, 255)}
		end
		visual = {view = v, aug_fit = offer.aug_fit, core = core, part = part, label = label, tags = tags}
		offer.visual = visual
	end
	local core, part = visual.core, visual.part
	if core then
		if visual.counts_ref ~= shop.counts then
			visual.counts_ref = shop.counts
			visual.owned_zero = (B.same_count(shop.counts, offer.item) == 0)
		end
		if visual.owned_zero then
			if part then
				frame_rect(r.x + 1, r.y + 1, r.w - 2, r.h - 2, Color(GOLD.r, GOLD.g, GOLD.b, 130), 8, 1.5)
				ribbon(r, visual.label)
			else
				glow(r.x, r.y, r.w, r.h, GOLD, 8)
				frame_rect(r.x + 1, r.y + 1, r.w - 2, r.h - 2, GOLD, 8, 2.5)
				ribbon(r, visual.label)
			end
		end
	end
	local tags = visual.tags
	if #tags > 0 then tag_row(r.x + 12, r.y + r.h - 32, tags, c.bg, false, r.w - 24) end
	if offer.pinned and S.pinned_badge then
		local ps = measure(10, S.pinned_badge)
		local pw, ph = ps.x + 12, ps.y + 4
		local px, py = r.x + r.w - pw - 8, r.y + 8
		local pin_col = Color(115, 210, 255, 255)
		fill(px, py, pw, ph, Color(c.bg.r, c.bg.g, c.bg.b, 230), 4)
		frame_rect(px, py, pw, ph, pin_col, 4, 1)
		Render.Text(font, 10, S.pinned_badge, Vec2(px + 6, py + 2), pin_col)
	end
end

local function corner_cell(x, y, big, small, color, right)
	local bs = measure(12, big)
	local ss = measure(10, small)
	local w = math.max(bs.x, ss.x) + 12
	local cx = right and (x - w) or x
	fill(cx, y, w, 30, Color(14, 12, 18, 215), 5)
	Render.Text(font, 12, big, Vec2(cx + 6, y + 2), color)
	Render.Text(font, 10, small, Vec2(cx + 6, y + 16), Color(160, 160, 170, 255))
end

local function draw_special(e, v)
	local r = e.rect
	if not (r and r.w > 0) then return end
	local visual = e.visual
	if not visual or visual.view ~= v then
		local row = special_row(v, e)
		visual = {view = v, row = row}
		if row then
			if row.wr and row.bought >= 2 then
				visual.wr_pct = STATS.pct(row.wr)
				visual.wr_sub = S.win_word .. " · " .. string.format(S.runs, row.bought)
				visual.wr_col = wr_color(row.wr, v.data.wr)
			end
			if row.take_rate and row.offered >= 5 then
				visual.pk_pct = STATS.pct(row.take_rate)
				visual.pk_col = pick_color(row.take_rate)
			end
		end
		e.visual = visual
	end
	if not visual.row then return end
	local y = r.y + r.h - 36
	if visual.wr_pct then
		corner_cell(r.x + 8, y, visual.wr_pct, visual.wr_sub, visual.wr_col)
	end
	if visual.pk_pct then
		corner_cell(r.x + r.w - 8, y, visual.pk_pct, S.picked_word, visual.pk_col, true)
	end
end

local GUIDE_W, GUIDE_PAD = 300, 12

local spell_icons = {}
local function spell_icon(ability)
	local handle = spell_icons[ability]
	if handle == nil then
		handle = image("panorama/images/spellicons/" .. ability:gsub("_dc$", "") .. "_png.vtex_c")
		if handle == nil then return nil end
		spell_icons[ability] = handle
	end
	return handle or nil
end

local function guide_title(x, y, w, text, caption)
	local s = measure(12, text)
	local cs = caption and measure(11, " · " .. caption) or Vec2(0, 0)
	local total = s.x + cs.x
	local left = x + w / 2 - total / 2
	Render.Text(font, 12, text, Vec2(left, y), Color(205, 205, 215, 255))
	if caption then Render.Text(font, 11, " · " .. caption, Vec2(left + s.x, y + 1), Color(140, 140, 150, 255)) end
	local ly = y + s.y / 2
	Render.Line(Vec2(x, ly), Vec2(left - 8, ly), Color(255, 255, 255, 30), 1)
	Render.Line(Vec2(left + total + 8, ly), Vec2(x + w, ly), Color(255, 255, 255, 30), 1)
	return 22
end

local function guide_items(x, y, w, list, draw, clip_bottom)
	local iw, ih, gap, row_h = 44, 32, 5, 50
	local per = math.max(1, math.floor((w + gap) / (iw + gap)))
	for i, e in ipairs(list) do
		local col, row = (i - 1) % per, math.floor((i - 1) / per)
		local ix, iy = x + col * (iw + gap), y + row * row_h
		if draw and (not clip_bottom or iy < clip_bottom) then
			local owned = (shop.counts[e.item] or 0) > 0
			local dx, dw = e.square and (iw - ih) / 2 or 0, e.square and ih or iw
			draw_image(item_icon(e.item), ix + dx, iy, dw, ih, owned and 110 or 255)
			if owned then frame_rect(ix, iy, iw, ih, GOOD, 4, 1.5) end
			if e.note then
				local ns = measure(11, e.note)
				Render.Text(font, 11, e.note, Vec2(ix + iw / 2 - ns.x / 2, iy + ih + 2), e.color or Color(175, 175, 185, 255))
			end
		end
	end
	return math.ceil(#list / per) * row_h
end

local function guide_lists(v)
	local d = v.data
	local core = {}
	for _, step in pairs(v.path) do core[#core + 1] = step end
	table.sort(core, function(a, b) return a.round < b.round end)
	local core_items = {}
	for i = 1, math.min(#core, 12) do
		core_items[i] = {item = core[i].item, note = string.format("%d%%", math.floor(core[i].share * 100 + 0.5)), color = GOLD}
	end
	local extra = {}
	for _, it in ipairs(d.items or {}) do
		if not v.path[it.item] and it.n >= 2 and not it.item:find("^item_dark_carnival_") then extra[#extra + 1] = it end
	end
	table.sort(extra, function(a, b) return a.wr > b.wr end)
	local situational = {}
	for i = 1, math.min(#extra, 6) do
		local it = extra[i]
		situational[i] = {item = it.item, note = STATS.pct(it.wr), color = STATS.tone(it.wr, d.wr)}
	end
	local souvenirs = {}
	for _, sv in ipairs(d.souvenirs or {}) do
		if #souvenirs < 6 and sv.n >= 2 then
			souvenirs[#souvenirs + 1] = {item = "item_dark_carnival_relic_" .. sv.souvenir, note = STATS.pct(sv.wr), color = STATS.tone(sv.wr, d.wr),
				square = true}
		end
	end
	local augments = {}
	for _, a in ipairs(d.augments or {}) do
		if #augments < 4 and a.ability and a.n >= 2 then augments[#augments + 1] = a end
	end
	return core_items, situational, souvenirs, augments
end

local function guide_skills(hero, v)
	local steps, seen, spent = {}, {}, 0
	for _, name in ipairs(v.data.skill_order or {}) do
		local base = name:gsub("_dc$", "")
		local ability = STATS.bar[base] and NPC.GetAbility(hero, name)
		if ability and #steps < 20 then
			steps[#steps + 1] = name
			if not seen[name] then
				seen[name] = true
				spent = spent + Ability.GetLevel(ability)
			end
		end
	end
	return steps, spent
end

local guide_cache = {at = 0}

local function draw_guide(fr, v)
	local hero = Heroes.GetLocal()
	if not (v and hero) then return end
	local screen = Render.ScreenSize()
	local x = fr.x + fr.w + 14
	local w = math.min(GUIDE_W, screen.x - x - 10)
	if w < 220 then return end
	local inner = w - GUIDE_PAD * 2
	local now = os.clock()
	local g = guide_cache
	if now >= g.at or g.v ~= v or g.x ~= x or g.inner ~= inner then
		g = {at = now + 0.5, v = v, x = x, inner = inner}
		g.core, g.situational, g.souvenirs, g.augments = guide_lists(v)
		g.steps, g.spent = guide_skills(hero, v)
		local diff = v.key == "all" and S.all_diff or STATS.difficulty_name(v.key, S == TEXT.ru)
		g.sub = string.format("%s · %s %s · " .. S.games_n, diff, STATS.pct(v.data.wr), S.win_word, v.data.games)
		g.aug_rows = {}
		for _, a in ipairs(g.augments) do
			local host = a.hosts and a.hosts[1]
			local text_w = inner - 34 - (host and 40 or 0)
			local label = a.label or a.augment
			while #label > 1 and measure(12, label).x > text_w do label = label:sub(1, (utf8.offset(label, -1) or #label + 1) - 1) end
			g.aug_rows[#g.aug_rows + 1] = {
				ability = a.ability, host = host, label = label,
				wr_text = STATS.pct(a.wr) .. " " .. S.win_word,
				wr_col = STATS.tone(a.wr, v.data.wr),
			}
		end
		guide_cache = g
	end
	local core, situational, souvenirs, aug_rows, steps, spent = g.core, g.situational, g.souvenirs, g.aug_rows or {}, g.steps, g.spent

	local function layout(draw, clip_bottom)
		local y = fr.y + GUIDE_PAD
		local ix = x + GUIDE_PAD
		if draw and y < clip_bottom then
			Render.Text(font, 15, S.guide, Vec2(ix, y), GOLD)
			Render.Text(font, 11, g.sub, Vec2(ix, y + 20), Color(165, 165, 175, 255))
		end
		y = y + 42
		if #core > 0 then
			if draw and y < clip_bottom then guide_title(ix, y, inner, S.core_items, S.of_winners) end
			y = y + 22
			y = y + guide_items(ix, y, inner, core, draw, clip_bottom) + 4
		end
		if #situational > 0 then
			if draw and y < clip_bottom then guide_title(ix, y, inner, S.situational, S.wr_caption) end
			y = y + 22
			y = y + guide_items(ix, y, inner, situational, draw, clip_bottom) + 4
		end
		if #aug_rows > 0 then
			if draw and y < clip_bottom then guide_title(ix, y, inner, S.augments_title) end
			y = y + 22
			for _, a in ipairs(aug_rows) do
				if draw and y < clip_bottom then
					draw_image(spell_icon(a.ability), ix, y, 26, 26)
					Render.Text(font, 12, a.label, Vec2(ix + 34, y + 1), Color(225, 225, 230, 255))
					Render.Text(font, 11, a.wr_text, Vec2(ix + 34, y + 15), a.wr_col)
					if a.host then draw_image(item_icon(a.host), ix + inner - 36, y + 1, 36, 26) end
				end
				y = y + 32
			end
			y = y + 4
		end
		if #souvenirs > 0 then
			if draw and y < clip_bottom then guide_title(ix, y, inner, S.souvenirs_title, S.wr_caption) end
			y = y + 22
			y = y + guide_items(ix, y, inner, souvenirs, draw, clip_bottom) + 4
		end
		if #steps > 0 then
			if draw and y < clip_bottom then guide_title(ix, y, inner, S.skills_title) end
			y = y + 22
			local size, gap = 24, 3
			local per = math.min(10, math.floor((inner + gap) / (size + gap)))
			for i, name in ipairs(steps) do
				local col, row = (i - 1) % per, math.floor((i - 1) / per)
				local sx, sy = ix + col * (size + gap), y + row * (size + 16)
				if draw and sy < clip_bottom then
					local done = i <= spent
					draw_image(spell_icon(name), sx, sy, size, size, done and 90 or 255)
					if i == spent + 1 then frame_rect(sx - 1, sy - 1, size + 2, size + 2, GOLD, 4, 2) end
					local n = tostring(i)
					local ns = measure(10, n)
					Render.Text(font, 10, n, Vec2(sx + size / 2 - ns.x / 2, sy + size + 1), Color(150, 150, 160, 255))
				end
			end
			y = y + math.ceil(#steps / per) * (size + 16)
		end
		return y + GUIDE_PAD - fr.y
	end

	if not g.h then g.h = math.min(layout(false), fr.h - 70) end
	local h = g.h
	if h <= 0 then return end
	fill(x, fr.y, w, h, Color(18, 16, 24, 242), 10)
	frame_rect(x, fr.y, w, h, Color(255, 255, 255, 22), 10, 1)
	Render.PushClip(Vec2(x, fr.y), Vec2(x + w, fr.y + h), true)
	layout(true, fr.y + h)
	Render.PopClip()
end

local GEAR_RARITY = {Common = 1, Uncommon = 2, Rare = 3, Epic = 4, Mythical = 4, Legendary = 5, Ancient = 6, Divine = 7, Immortal = 8, Eldritch = -3}
local sockets = {next = 0, view = nil}

local function grid_open()
	local grid = find("InventoryAugmentGrid")
	if not grid then return false end
	local ok_val, val = pcall(grid.IsValid, grid)
	if not (ok_val and val) then return false end
	local ok_v, vis = pcall(grid.IsVisible, grid)
	local ok_s, shown = pcall(grid.HasClass, grid, "ShowGrid")
	return ok_v and vis and ok_s and shown
end

local function read_grid(force)
	local grid = find("InventoryAugmentGrid")
	if not grid or not (force or grid_open()) then return nil end
	local rows = grid:FindChildTraverse("InventoryGrid")
	if not rows or rows:GetChildCount() == 0 then return nil end
	local cells, slot = {}, 0
	local fs_hero = B.filled_socks and Heroes.GetLocal()
	local fs_now = os.clock()
	for r = 0, rows:GetChildCount() - 1 do
		local row = rows:GetChild(r)
		for c = 0, row and row:GetChildCount() - 1 or -1 do
			local cell = row:GetChild(c)
			if cell then
				local entry = {slot = slot, rect = bounds(cell), sockets = {}}
				local fs_item = fs_hero and slot <= 8 and NPC.GetItemByIndex(fs_hero, slot)
				local fs_key = fs_item and Entities.Contains(fs_item) and (Entity.GetIndex(fs_item) .. ":") or nil
				local holder = cell:FindChildTraverse("CellSockets")
				for s = 0, holder and holder:GetChildCount() - 1 or -1 do
					local gear = holder:GetChild(s)
					if gear and gear:IsVisible() then
						local sock = {index = s, rect = bounds(gear), empty = gear:HasClass("EmptySocket"), panel = gear}
						each_child(gear, function(p)
							if p:GetID() == "AugmentGear" then
								for name, level in pairs(GEAR_RARITY) do
									if p:HasClass(name) then sock.rarity = level end
								end
							elseif p:IsVisible() and p:HasClass("AffixName") then
								sock.title = text_of(p)
							elseif p:IsVisible() and p:HasClass("AffixBodyLine") then
								sock.lines = sock.lines or {}
								sock.lines[#sock.lines + 1] = text_of(p) or ""
							elseif p:GetID() == "AugmentAbilityImage" and not sock.ability then
								local src = image_src(p)
								sock.ability = src and src:match("spellicons/([%w_]+)%.png")
							end
						end)
						if sock.empty and fs_key and fs_now < (B.filled_socks[fs_key .. s] or 0) then sock.empty = false end
						entry.sockets[#entry.sockets + 1] = sock
					end
				end
				cells[#cells + 1] = entry
				slot = slot + 1
			end
		end
	end
	local title = grid:FindChildTraverse("TitleAugmentDetails")
	local placing = title and title:IsVisible() and read_augment(title) or nil
	return {cells = cells, placing = placing, rect = bounds(grid)}
end
B.read_grid = read_grid

local function socket_advice(view, prof)
	local hero = Heroes.GetLocal()
	local v = B.stats_view()
	local new = view.placing and augment_worth(view.placing, nil, prof, v, inventory_state(prof, v)) or nil
	local place, place_keep, park, park_keep, swap
	for _, cell in ipairs(view.cells) do
		local item = hero and NPC.GetItemByIndex(hero, cell.slot)
		local name = item and Ability.GetName(item)
		local keep = name and B.keep_score(name, prof, v, view.placing) or 0
		local equipped = cell.slot <= 5
		cell.inactive = false
		for _, sock in ipairs(cell.sockets) do
			if sock.empty then
				if equipped and (not place or keep > place_keep) then place, place_keep = {cell = cell, sock = sock}, keep end
				if not equipped and (not park or keep > park_keep) then park, park_keep = {cell = cell, sock = sock}, keep end
			else
				if not equipped then cell.inactive = true end
				if equipped and new then
					sock.worth = augment_worth({ability = sock.ability or "", title = sock.title, rarity = sock.rarity or 1, lines = sock.lines or {}}, name, prof, v)
					if sock.worth < new and (not swap or sock.worth < swap.sock.worth) then swap = {cell = cell, sock = sock} end
				end
			end
		end
	end
	if not new then return nil end
	if place then return {kind = "place", target = place} end
	if swap then return {kind = "swap", target = swap} end
	if park then return {kind = "park", target = park} end
	return {kind = "keep"}
end

local function update_sockets()
	local now = os.clock()
	if now < sockets.next then return end
	sockets.next = now + 0.25
	local view = read_grid()
	if view then view.advice = socket_advice(view, hero_profile(B.stats_view())) end
	sockets.view = view
end

local function pill(x, y, text, color, bg)
	local s = measure(12, text)
	local w, h = s.x + 14, s.y + 6
	fill(x - w / 2, y, w, h, Color(bg.r, bg.g, bg.b, 245), h / 2)
	frame_rect(x - w / 2, y, w, h, color, h / 2, 1.5)
	Render.Text(font, 12, text, Vec2(x - s.x / 2, y + 3), color)
end

local function draw_sockets()
	local view = sockets.view
	if not view then return end
	if not grid_open() then sockets.view = nil; return end
	local c = view._c
	if not c then
		c = {accent = Menu.Style("primary"), bg = Menu.Style("additional_background")}
		view._c = c
	end
	for _, cell in ipairs(view.cells) do
		local r = cell.rect
		if cell.inactive and r then pill(r.x + r.w / 2, r.y + r.h - 22, S.sock_inactive, BAD, c.bg) end
	end
	local usual = view._usual
	if usual == nil then
		local stats = view.placing and stats_view()
		local key = stats and STATS.match_augment(stats, B.affix_name(view.placing) or view.placing.ability, view.placing.lines)
		usual = key and stats.augments[key] or false
		view._usual = usual
	end
	local host = usual and usual.hosts and usual.hosts[1]
	local hero = host and Heroes.GetLocal()
	for _, cell in ipairs(hero and view.cells or {}) do
		local item = cell.slot <= 5 and NPC.GetItemByIndex(hero, cell.slot)
		local r = cell.rect
		if r and item and Ability.GetName(item) == host then
			glow(r.x, r.y, r.w, r.h, GOLD, 8)
			Render.Rect(Vec2(r.x - 3, r.y - 3), Vec2(r.x + r.w + 3, r.y + r.h + 3), GOLD, 8, Enum.DrawFlags.RoundCornersAll, 2)
			for _, sock in ipairs(cell.sockets) do
				local sr = sock.empty and sock.rect
				if sr then
					Render.Circle(Vec2(sr.x + sr.w / 2, sr.y + sr.h / 2), sr.w / 2 + 3, GOOD, 2.5)
					break
				end
			end
			pill(r.x + r.w / 2, r.y - 26, S.usually_on .. " · W " .. STATS.pct(usual.wr), GOLD, c.bg)
			return
		end
	end
	local advice = view.advice
	if not advice then return end
	if advice.kind == "keep" then
		local r = view.rect
		if r then pill(r.x + r.w / 2, r.y + r.h + 8, S.sock_keep, GOLD, c.bg) end
		return
	end
	local sock = advice.target.sock
	local r = sock.rect
	if not r then return end
	local color = advice.kind == "place" and GOOD or advice.kind == "swap" and GOLD or c.accent
	local cx, cy = r.x + r.w / 2, r.y + r.h / 2
	Render.Shadow(Vec2(r.x, r.y), Vec2(r.x + r.w, r.y + r.h), Color(color.r, color.g, color.b, 220), 18, r.w / 2,
		Enum.DrawFlags.ShadowCutOutShapeBackground)
	Render.Circle(Vec2(cx, cy), r.w / 2 + 3, color, 2.5)
	local label = advice.kind == "place" and S.sock_place or advice.kind == "swap" and S.sock_swap or S.sock_park
	pill(cx, r.y - 26, label, color, c.bg)
end

local function draw_shop()
	if not B.shop_panel_visible() then return end
	local profile_started = shop.profile_start()
	local tc = os.clock()
	local dc = shop._draw_c
	if not dc or tc >= dc.at then
		local frame = find("ShopFrame", true)
		dc = {
			at = tc + 0.20,
			c = {accent = Menu.Style("primary"), bg = Menu.Style("additional_background"), shadow = Menu.Style("shadow")},
			v = stats_view(),
			fr = frame and bounds(frame) or nil,
			show_guide = (ui.custom_guide and ui.custom_guide:Get()) == true,
		}
		shop._draw_c = dc
	end
	local c, v = dc.c, dc.v
	for _, offer in ipairs(shop.offers) do draw_card(offer, c, v) end
	for _, e in ipairs(shop.specials.scrolls or {}) do draw_special(e, v) end
	for _, e in ipairs(shop.specials.offers or {}) do draw_special(e, v) end
	if dc.fr and dc.show_guide then draw_guide(dc.fr, v) end
	if dc.fr and ui.plan_panel and ui.plan_panel:Get() and B.draw_plan_panel then B.draw_plan_panel(dc.fr) end
	shop.profile_finish("draw", profile_started)
end

local function npc_choice(npc)
	local short = npc:gsub("^npc_dota_dark_carnival_funhouse_event_npc_", "")
	local hero = Heroes.GetLocal()
	local ranged = hero and NPC.IsRanged(hero)
	local hints = S.npc_hint
	if short == "tubby" then return ranged and hints.tubby_ranged or hints.tubby_melee, ranged and "tubby_gold" or "tubby_grow" end
	if short == "tonko" then
		return is_caster() and hints.tonko_caster or hints.tonko_other, is_caster() and "tonko_aoe_bonus" or "tonko_cooldown_reduction"
	end
	if short == "zappy" then
		return is_caster() and hints.zappy_caster or hints.zappy_other, is_caster() and "zappy_spell_amp" or "zappy_magic_resistance"
	end
	local keys = {
		scroll_dealer = "scroll_dealer_random_affix", ogre_magi = "ogre_magi_random_gold", bashy = "bashy_gold",
		splashy = "splashy_gold", augment_smith = "augment_smith_fill", augment_tuner = "augment_tuner_reroll",
		ditto = "ditto_duplicate", doozy = "doozy_universal_amplifier", egg_keeper = "egg_keeper_take_egg",
		rubick = "rubick_buy_item_dark_carnival_tome_of_aghanim",
	}
	return hints[short], keys[short]
end

local SOUVENIR_BY_TITLE = {
	["BLOCK OF CHEESE"] = "block_of_cheese",
	["БЛОК СЫРА"] = "block_of_cheese",
	["СЫРНЫЙ БЛОК"] = "block_of_cheese",
	["FLIGHTLESS TACHI"] = "kazurai_katana",
	["PHOENIX ASH"] = "supernova",
	["ПЕПЕЛ ФЕНИКСА"] = "supernova",
	["PYREBRAND"] = "pyrebrand",
}

local function card_souvenir(card)
	local has_picture, relic, src_relic = false, nil, nil
	each_child(card, function(p)
		if not p:IsVisible() then return false end
		if p:GetID() == "EventOptionSouvenirImage" then has_picture = true end
		if not src_relic and p:GetPanelType() == "Image" then
			local src = image_src(p)
			if type(src) == "string" and src ~= "" then
				local m = src:lower():match("dark_carnival_relic_([%w_]+)")
				if m and m ~= "" then src_relic = m:gsub("_png$", "") end
			end
		end
		if relic then return end
		local text = text_of(p)
		local title = text and upper(text:match("^%s*(.-)%s*$"))
		relic = title and SOUVENIR_BY_TITLE[title]
		local item = not relic and (item_by_title(title) or item_by_title(text))
		if item and item:find("^item_dark_carnival_relic_") then relic = item:gsub("^item_dark_carnival_relic_", "") end
	end)
	return has_picture and (relic or src_relic) or nil
end

do
	local shared = __require("assets.dc_shared")
	function shared.wr_sv_dialog(npc, ent, index)
		if not dialog or not ent or dialog.entindex ~= ent or dialog.npc ~= npc then return end
		local panel = find("EventNPCDialog")
		if not B.npc_panel_visible(panel, true) then return end
		local offered, selected = {}
		each_child(panel, function(card)
			if not card:IsVisible() then return false end
			local slot = tonumber((card:GetID() or ""):match("^EventOption(%d+)$"))
			if not slot then return end
			local id = card_souvenir(card)
			if id and id ~= "satchel" then
				offered[#offered + 1] = id
				if slot == index then selected = id end
			end
			return false
		end)
		if selected then return shared.wr_sv_prepare(offered, selected, npc) end
	end

	function B.wr_sv_offer(pick)
		if pick.kind ~= "offer" or not pick.item then return end
		local selected = pick.item:match("^item_dark_carnival_relic_([%w_]+)$")
		if not selected or selected == "satchel" then return end
		local offered, found = {}
		for _, entry in ipairs(shop.specials.offers) do
			local id = entry.item and entry.item:match("^item_dark_carnival_relic_([%w_]+)$")
			if id and id ~= "satchel" then
				offered[#offered + 1] = id
				if entry.index == pick.index and id == selected then found = true end
			end
		end
		if found then return shared.wr_sv_prepare(offered, selected, "limited_time_offer") end
	end
end

local function souvenir_stats(v, relic)
	if not v then return nil end
	local kind = dialog and STATS.npc_kind(dialog.npc)
	local o = (kind and v.dialogs[kind] or {})[relic] or (v.dialogs.DoorPrize or {})[relic]
	local held = v.souvenirs[relic]
	local st = {wr = held and held.wr, runs = held and held.n or 0, pick = o and o.offered >= 3 and o.pick_rate or nil}
	if st.runs < 2 and not st.pick then return nil end
	return st
end

local function best_souvenir(dialog_panel)
	local best, best_points, best_panel
	local best_new, best_new_points, best_new_panel
	local v = stats_view()
	local ach_sv = ACH.souvenir_mode()
	each_child(dialog_panel, function(p)
		if not p:IsValid() or not p:IsVisible() then return false end
		if not (p:GetID() or ""):match("^EventOption%d+$") then return end
		local relic = card_souvenir(p)
		local tier = relic and SOUVENIR_TIER[relic]
		local points = tier and TIER_POINTS[tier] or (relic and 1) or 0
		local st = relic and souvenir_stats(v, relic)
		if st then
			points = points + (st.pick or 0) * 5
			if st.wr and st.runs >= 2 then points = points + (st.wr - v.data.wr) * 100 * st.runs / (st.runs + 25) end
			points = math.max(0.5, points)
		end
		local bp_rank = relic and B.bp_souv(relic)
		if bp_rank then points = points + 3 - bp_rank * 0.5 end
		if relic then
			if not best_points or points > best_points then best, best_points, best_panel = relic, points, p end
			if ach_sv and not ACH.has_souvenir(relic) and (not best_new_points or points > best_new_points) then
				best_new, best_new_points, best_new_panel = relic, points, p
			end
		end
		return false
	end)
	if ach_sv and best_new then return best_new, best_new_points, best_new_panel end
	return best, best_points, best_panel
end

local function option_panel(dialog_panel, key)
	local titles = key and OPTION_TITLES[key]
	if not titles then return nil end
	local exact, partial
	each_child(dialog_panel, function(p)
		local t = text_of(p)
		if not t or t == "" then return end
		local ut = upper(t)
		for _, want in ipairs(titles) do
			if want and want ~= "" then
				if t == want or ut == upper(want) then
					exact = p
					return false
				elseif not partial and #want >= 4 and ut:find(upper(want), 1, true) then
					partial = p
				end
			end
		end
	end)
	local found = exact or partial
	for _ = 1, 16 do
		if not found then break end
		local ok_v, val = pcall(B._pvalid, found)
		if not (ok_v and val) then found = nil; break end
		local ok_id, fid = pcall(B._pid, found)
		if ok_id and type(fid) == "string" and fid:match("^EventOption%d+$") then break end
		local ok_p, par = pcall(B._pparent, found)
		found = ok_p and par or nil
	end
	if found then
		local ok_id, fid = pcall(B._pid, found)
		if not (ok_id and type(fid) == "string" and fid:match("^EventOption%d+$")) then found = nil end
	end
	return found
end

local function npc_target(panel)
	local dnpc = (dialog and type(dialog.npc) == "string") and dialog.npc or ""
	if dnpc == "" then return nil, nil end
	local hint, key = npc_choice(dnpc)
	local relic, points, souvenir_panel
	if dnpc:find("door_prize", 1, true) or dnpc:find("crumpy", 1, true) or dnpc:find("souvenir_dealer", 1, true) then
		relic, points, souvenir_panel = best_souvenir(panel)
	end
	if relic and points and points > 0 then
		local tier = SOUVENIR_TIER[relic]
		hint = string.format(S.npc_hint.souvenir, item_title(relic), tier or "?")
		local target = souvenir_panel
		for _ = 1, 16 do
			if not target then break end
			local ok_v, val = pcall(B._pvalid, target)
			if not (ok_v and val) then target = nil; break end
			local ok_id, tid = pcall(B._pid, target)
			if ok_id and type(tid) == "string" and tid:match("^EventOption%d+$") then break end
			local ok_p, par = pcall(B._pparent, target)
			target = ok_p and par or nil
		end
		if target then
			local ok_id, tid = pcall(B._pid, target)
			if not (ok_id and type(tid) == "string" and tid:match("^EventOption%d+$")) then target = nil end
		end
		return target, hint
	end
	if dnpc:find("egg_keeper", 1, true) then
		local egg_opt = option_panel(panel, "egg_keeper_turn_in_egg") or option_panel(panel, "egg_keeper_take_egg")
		if egg_opt then return egg_opt, hint end
		local leave_w = {"LEAVE", "DECLINE", "NO THANKS", "NEVERMIND", "NEVER MIND", "CANCEL", "CLOSE", "REFUSE", "PASS",
			"УЙТИ", "ОТКАЗАТЬСЯ", "НЕ НАДО", "ОТМЕНА", "ЗАКРЫТЬ", "ПОКИНУТЬ", "ОСТАВИТЬ", "НЕТ"}
		local danger_w = {"SCRAP", "DISMANTLE", "DESTROY", "SALVAGE", "SACRIFICE", "SELL",
			"РАЗОБРА", "СЛОМА", "УНИЧТОЖ", "УТИЛИЗ", "ПРОДА", "ПОЖЕРТВ"}
		local fallback_opt
		each_child(panel, function(p)
			if fallback_opt then return false end
			local ok_vis, vis = pcall(B._pvis, p)
			if not (ok_vis and vis) then return false end
			local ok_id, pid = pcall(B._pid, p)
			if not (ok_id and type(pid) == "string" and pid:match("^EventOption%d+$")) then return end
			local bad = false
			each_child(p, function(c)
				if bad then return false end
				local ok_cv, cvis = pcall(B._pvis, c)
				if not (ok_cv and cvis) then return false end
				local t = text_of(c)
				if not t or t == "" then return end
				local ut = " " .. (upper(t):gsub("[%s%p]+", " ")) .. " "
				for _, w in ipairs(leave_w) do
					if ut:find(" " .. w .. " ", 1, true) then bad = true return false end
				end
				for _, w in ipairs(danger_w) do
					if ut:find(w, 1, true) then bad = true return false end
				end
			end)
			if not bad then fallback_opt = p end
			return false
		end)
		if fallback_opt then return fallback_opt, hint end
	end
	return option_panel(panel, key), hint
end

local published = nil
local publish_next = 0
function B.safe_dismiss_index(panel)
	local leave_words = {"LEAVE", "DECLINE", "WALK AWAY", "NO THANKS", "NEVERMIND", "NEVER MIND",
		"NOTHING", "CANCEL", "SKIP", "CLOSE", "PASS", "BACK", "GOODBYE", "KEEP",
		"УЙТИ", "ОТКАЗА", "НИЧЕГО", "НЕ НАДО", "ОТМЕНА", "ПРОПУСТ", "ЗАКРЫТЬ", "НАЗАД",
		"ПОКИНУТЬ", "НЕ ТРОГАТЬ", "ОСТАВИТЬ", "ДО СВИД"}
	local danger_words = {"SCRAP", "DISMANTLE", "DESTROY", "SALVAGE", "TRADE", "SACRIFICE", "SELL",
		"РАЗОБРА", "СЛОМА", "УНИЧТОЖ", "УТИЛИЗ", "ОБМЕН", "ПРОДА", "ОТДАТЬ ЖИЗН", "ПОЖЕРТВ"}
	local opt0_danger = false
	local leave_idx
	each_child(panel, function(p)
		if not p:IsVisible() then return false end
		local id = p:GetID() or ""
		local idx = tonumber(id:match("^EventOption(%d+)$"))
		if not idx then return end
		local has_leave, has_danger = false, false
		each_child(p, function(c)
			if not c:IsVisible() then return false end
			local t = text_of(c)
			if not t or t == "" then return end
			local ut = upper(t)
			local uw = " " .. (ut:gsub("[%s%p]+", " ")) .. " "
			if item_by_title(t) then has_danger = true end
			for _, w in ipairs(danger_words) do
				if ut:find(w, 1, true) then has_danger = true break end
			end
			for _, w in ipairs(leave_words) do
				local hit
				if w:find("^[%u ]+$") then hit = uw:find(" " .. w .. " ", 1, true) else hit = ut:find(w, 1, true) end
				if hit then has_leave = true break end
			end
		end)
		if idx == 0 and has_danger and not has_leave then opt0_danger = true end
		if has_leave and not has_danger and not leave_idx then leave_idx = idx end
		return false
	end)
	if leave_idx ~= nil then return leave_idx end
	return opt0_danger and -1 or 0
end

function B.dialog_opts(panel)
	local out = {}
	each_child(panel, function(p)
		if not p:IsVisible() then return false end
		local idx = tonumber((p:GetID() or ""):match("^EventOption(%d+)$"))
		if not idx then return end
		local first, nm
		each_child(p, function(c)
			if not c:IsVisible() then return false end
			local t = text_of(c)
			if not t or t == "" then return end
			first = first or t
			if not nm and item_by_title(t) then nm, first = true, t end
		end)
		out[idx] = first and first:gsub("%s+", " "):sub(1, 60)
		return false
	end)
	return out
end

local function publish_npc_pick()
	local now = os.clock()
	if now < publish_next then return end
	publish_next = now + 0.25
	local panel = find("EventNPCDialog")
	local text = ""
	if dialog and B.npc_panel_visible(panel) then
		local npc_name = dialog.npc or ""
		local opts = B.dialog_opts(panel)
		opts.ent = dialog.entindex
		__require("assets.dc_shared").npc_opts = opts
		if npc_name:find("scrappy", 1, true) or npc_name:find("life_broker", 1, true) then
			text = string.format("%d:%d", dialog.entindex or -1, B.safe_dismiss_index(panel))
		else
			local target = npc_target(panel)
			local index = target and tonumber((target:GetID() or ""):match("^EventOption(%d+)$"))
			if index then
				text = string.format("%d:%d", dialog.entindex or -1, index)
			elseif npc_name:find("augment_tuner", 1, true) and (now - (dialog.opened or now)) >= 0.65 then
				text = string.format("%d:%d", dialog.entindex or -1, B.safe_dismiss_index(panel))
			end
		end
	end
	if text ~= published then
		published = text
		Config.WriteString("dc_shared", "npc_pick", text)
	end
end

local function souvenir_npc()
	local npc = dialog.npc
	return npc:find("door_prize", 1, true) or npc:find("crumpy", 1, true) or npc:find("souvenir_dealer", 1, true)
end

local function option_stats(panel)
	local v = stats_view()
	local kind, short = STATS.npc_kind(dialog.npc)
	local options = v and v.dialogs[kind] or {}
	local out = {}
	for key in pairs(OPTION_TITLES) do
		if key:sub(1, #short + 1) == short .. "_" then
			local card = option_panel(panel, key)
			local o = card and options[key:sub(#short + 2)]
			if o then
				out[card:GetID()] = {wr = o.wr, runs = o.picked or 0, pick = o.offered >= 3 and o.pick_rate or nil}
			end
		end
	end
	if souvenir_npc() then
		each_child(panel, function(p)
			if not (p:GetID() or ""):match("^EventOption%d+$") then return end
			local relic = card_souvenir(p)
			if relic then out[p:GetID()] = souvenir_stats(v, relic) or {none = true} end
			return false
		end)
	end
	return out, v
end

local function option_strip(r, st, v, bg)
	if st.none then
		local text = S.no_data
		local ts = measure(12, text)
		local x, y = r.x + r.w / 2 - ts.x / 2 - 10, r.y + r.h - ts.y - 26
		fill(x, y, ts.x + 20, ts.y + 10, Color(bg.r, bg.g, bg.b, 200), 6)
		Render.Text(font, 12, text, Vec2(x + 10, y + 5), Color(150, 150, 160, 255))
		return
	end
	local cells = {}
	if st.wr and st.runs >= 2 then
		local sure = st.runs >= STATS.MIN_BUYS
		cells[#cells + 1] = {big = STATS.pct(st.wr), small = string.format(S.win_runs, st.runs),
			color = sure and v and STATS.tone(st.wr, v.data.wr) or STATS.PLAIN}
	end
	if st.pick then cells[#cells + 1] = {big = STATS.pct(st.pick), small = S.picked_word, color = GOLD} end
	if #cells == 0 then return end
	local h = 44
	local x, y, w = r.x + 10, r.y + r.h - h - 14, r.w - 20
	fill(x, y, w, h, Color(bg.r, bg.g, bg.b, 235), 8)
	local cw = w / #cells
	for i, cell in ipairs(cells) do
		local cx = x + (i - 0.5) * cw
		local bs = measure(17, cell.big)
		Render.Text(font, 17, cell.big, Vec2(cx - bs.x / 2, y + 5), cell.color)
		local ss = measure(11, cell.small)
		Render.Text(font, 11, cell.small, Vec2(cx - ss.x / 2, y + 27), Color(165, 165, 175, 255))
		if i > 1 then Render.Line(Vec2(x + (i - 1) * cw, y + 9), Vec2(x + (i - 1) * cw, y + h - 9), Color(255, 255, 255, 25), 1) end
	end
end

local function mark_best(r)
	glow(r.x, r.y, r.w, r.h, GOLD, 10)
	frame_rect(r.x - 2, r.y - 2, r.w + 4, r.h + 4, GOLD, 10, 2.5)
	local s = measure(13, S.best_pick)
	local w, h = s.x + 26, s.y + 10
	local x, y = r.x + r.w / 2 - w / 2, r.y - h / 2
	fill(x, y, w, h, GOLD, h / 2)
	Render.Text(font, 13, S.best_pick, Vec2(x + 13, y + 5), Color(30, 22, 10, 255))
end

local npc_view = {at = 0, cards = {}}

local function read_npc_view(panel)
	local now = os.clock()
	if now < npc_view.at and npc_view.panel == panel then
		local all_ok = true
		for _, c in ipairs(npc_view.cards or {}) do
			local ok_v, valid = pcall(B._pvalid, c.panel)
			if not (ok_v and valid) then all_ok = false; break end
		end
		if all_ok and npc_view.target then
			local ok_t, tvalid = pcall(B._pvalid, npc_view.target)
			if not (ok_t and tvalid) then all_ok = false end
		end
		if all_ok then return npc_view end
	end
	local target, hint = npc_target(panel)
	local stats, v = option_stats(panel)
	local cards = {}
	each_child(panel, function(p)
		local id = p:GetID() or ""
		if not id:match("^EventOption%d+$") then return end
		if p:IsVisible() then cards[#cards + 1] = {id = id, panel = p} end
		return false
	end)
	local ok_tid, tid = false, nil
	if target then ok_tid, tid = pcall(B._pid, target) end
	npc_view = {at = now + 0.25, panel = panel, target = target, target_id = ok_tid and tid or nil, hint = hint, stats = stats, v = v, cards = cards}
	return npc_view
end

local function draw_npc()
	local panel = find("EventNPCDialog")
	if not B.npc_panel_visible(panel) then npc_view = {at = 0, cards = {}}; return end
	local tc = os.clock()
	if not B._npc_bg or tc >= (B._npc_bg_t or 0) then
		B._npc_bg, B._npc_bg_t = Menu.Style("additional_background"), tc + 0.50
	end
	local bg = B._npc_bg
	local view = read_npc_view(panel)
	local target_id, hint = view.target_id, view.hint
	for _, card in ipairs(view.cards) do
		local r = bounds(card.panel)
		if r and r.w > 0 then
			if target_id and card.id ~= target_id then fill(r.x, r.y, r.w, r.h, Color(0, 0, 0, 110), 8) end
			if view.stats[card.id] then option_strip(r, view.stats[card.id], view.v, bg) end
		end
	end
	local r = view.target and bounds(view.target)
	if r and r.w > 0 then mark_best(r) end
	if hint and not souvenir_npc() then
		local pr = bounds(panel)
		if pr then
			local line = S.advice .. ": " .. hint
			local s = measure(14, line)
			local x, y = pr.x + pr.w / 2 - s.x / 2, pr.y + pr.h + 8
			fill(x - 10, y - 5, s.x + 20, s.y + 10, Color(bg.r, bg.g, bg.b, 235), 6)
			Render.Text(font, 14, line, Vec2(x, y), GOLD)
		end
	end
end

local net = __require("assets.dc_net")

local buyer = {next = 0, gold = nil, key = nil, misses = 0, way = 1, done = false, visit = nil, skip = {}, bought_at = {}, crafted_items = {}}
B.crafted_items = buyer.crafted_items

local function selfplay_on()
	local w = PAGES.find(PAGES.main, "Self-Play", "Enable")
	return w ~= nil and w:Get()
end

local function row_affix(part, way)
	local aug = part.augments and part.augments[1]
	if not aug or way > 1 then return -1, 0 end
	local name = aug.title and ITEM_BY_TITLE[upper(aug.title)]
	local id = name and ITEM_IDS[name]
	if not id then return -1, 0 end
	local lvl = (aug.rarity and aug.rarity > 0) and math.floor(aug.rarity) or 1
	return id, lvl
end

B.BUY_ROW_JS = [[
try {
  var root = $.GetContextPanel();
  if (root && root.IsValid && root.IsValid()) {
    var target = null;
    var walk = function(p, depth) {
      if (!p || depth > 5 || target) return;
      if (p.visible === false) return;
      var pt = p.paneltype || '';
      var pid = (p.id || '').toLowerCase();
      if (p !== root && (pt === 'Button' || pt === 'TextButton' || pid.indexOf('buy') !== -1 || pid.indexOf('purchase') !== -1 || pid.indexOf('button') !== -1)) {
        if (p.enabled !== false && (!p.BHasClass || !p.BHasClass('Disabled'))) {
          target = p;
          return;
        }
      }
      var n = p.GetChildCount ? p.GetChildCount() : 0;
      for (var i = 0; i < n; i++) walk(p.GetChild(i), depth + 1);
    };
    walk(root, 0);
    $.DispatchEvent('Activated', target || root, 'mouse');
  }
} catch (e) {}
]]

local function affix_set(handles)
	local set = {}
	for _, ab in ipairs(Abilities.GetAll()) do
		local name = Entities.Contains(ab) and Ability.GetName(ab) or ""
		if name:find("^item_dark_carnival_affix_") then
			local idx = Entity.GetIndex(ab)
			set[idx] = name:lower()
			if handles then handles[idx] = ab end
		end
	end
	return set
end

function B.inv_signature()
	local hero = Heroes.GetLocal()
	if not hero then return "" end
	local parts = {}
	for slot = 0, 8 do
		local it = NPC.GetItemByIndex(hero, slot)
		parts[#parts + 1] = it and (slot .. ":" .. Ability.GetName(it)) or ""
	end
	return table.concat(parts, "|")
end

function B.count_owned(item_name)
	local hero = Heroes.GetLocal()
	if not (hero and item_name) then return 0 end
	local n = 0
	for slot = 0, 8 do
		local it = NPC.GetItemByIndex(hero, slot)
		if it and Ability.GetName(it) == item_name then n = n + 1 end
	end
	return n
end

function B.run_shop_script(js, panel)
	if not (Engine and Engine.RunScript) then return false end
	local ok, executed = pcall(Engine.RunScript, js, panel)
	return ok and executed == true
end

function B.part_panel_valid(part)
	if not (part and part.panel) then return false end
	local ok_v, val = pcall(part.panel.IsValid, part.panel)
	return ok_v and val == true
end

function B.all_parts_buyable(offer)
	if not (offer and offer.parts and #offer.parts > 0 and offer.slot ~= nil) then
		return false, "нет списка частей"
	end
	local missing = 0
	for _, part in ipairs(offer.parts) do
		if not part.owned then
			missing = missing + 1
			local has_id = part.item ~= nil and ITEM_IDS[part.item] ~= nil
			local has_panel = B.part_panel_valid(part)
			if not has_id and not has_panel then
				if not part.item then
					return false, "не распознана часть #" .. tostring(part.index)
				end
				return false, "нет ITEM_ID для " .. tostring(part.item)
			end
			if part.index == nil then
				return false, "нет индекса части " .. tostring(part.item or "?")
			end
		end
	end
	if missing == 0 then return false, "все части уже есть" end
	return true, nil
end

function B.slots_can_fit(offer)
	local hero = Heroes.GetLocal()
	if not hero then return false, 0 end
	local main_free, bp_free, counts_now = 0, 0, {}
	for slot = 0, 5 do
		local it = NPC.GetItemByIndex(hero, slot)
		if not it then main_free = main_free + 1
		else local nm = Ability.GetName(it); if nm then counts_now[nm] = (counts_now[nm] or 0) + 1 end end
	end
	for slot = 6, 8 do
		local it = NPC.GetItemByIndex(hero, slot)
		if not it then bp_free = bp_free + 1
		else local nm = Ability.GetName(it); if nm then counts_now[nm] = (counts_now[nm] or 0) + 1 end end
	end
	local total_free = main_free + bp_free
	local non_recipe_missing, owned_parts, has_recipe_missing = 0, 0, false
	for _, part in ipairs(offer.parts or {}) do
		if part.owned then
			owned_parts = owned_parts + 1
		elseif part.recipe then
			has_recipe_missing = true
		else
			non_recipe_missing = non_recipe_missing + 1
		end
	end
	if non_recipe_missing == 0 then return true, total_free end
	if non_recipe_missing == 1 and owned_parts > 0 then return true, total_free end
	if non_recipe_missing == 1 and offer.item then
		local _, auto_comb = B.pair_upgrade_info(offer.item, counts_now, nil)
		if auto_comb then return true, total_free end
	end
	local need_free = (not has_recipe_missing and non_recipe_missing >= 2) and (non_recipe_missing - 1) or non_recipe_missing
	return total_free >= need_free, total_free
end

function B.part_priority(part)
	local sc = part.price or 0
	for _, aug in ipairs(part.augments or {}) do
		if aug.fit == "great" then sc = sc + 5000
		elseif aug.fit == "good" then sc = sc + 1800
		elseif (aug.rarity or 1) < 0 then sc = sc - 2500 end
	end
	if part.price and part.old and part.price < part.old then sc = sc + 900 end
	return sc
end

function B.next_unowned_part(offer, skip_idx, max_price)
	local best, best_sc
	local any_non_recipe = false
	local bought_at = (buyer and buyer.bought_at) or nil
	for _, part in ipairs(offer.parts or {}) do
		local bought_recently = bought_at and part.item and bought_at[part.item] and (os.clock() - bought_at[part.item]) < 2.6
		if not bought_recently and not part.owned and part.index ~= nil and not (part.item and B.SWORDS[part.item] and B.sword_redundant(part.item, shop.counts or {})) then
			local can_buy = (part.item and ITEM_IDS[part.item]) or B.part_panel_valid(part)
			if not part.recipe then
				any_non_recipe = true
				local p = part.price or 0
				if can_buy and part.index ~= skip_idx and not part.disabled and (not max_price or (p > 0 and p <= max_price)) then
					local sc = B.part_priority(part)
					if not best or sc > best_sc then best, best_sc = part, sc end
				end
			end
		end
	end
	if best then return best end
	if any_non_recipe then return nil end
	for _, part in ipairs(offer.parts or {}) do
		if not part.owned and part.index ~= nil and part.index ~= skip_idx and not part.disabled and not (part.item and B.SWORDS[part.item] and B.sword_redundant(part.item, shop.counts or {})) then
			local can_buy = (part.item and ITEM_IDS[part.item]) or B.part_panel_valid(part)
			local p = part.price or 0
			if can_buy and (not max_price or (p > 0 and p <= max_price)) then
				return part
			end
		end
	end
	return nil
end

function B.find_offer(slot, item_name)
	for _, o in ipairs(shop.offers or {}) do
		if o.slot == slot and o.item == item_name then return o end
	end
	for _, o in ipairs(shop.offers or {}) do
		if o.item == item_name then return o end
	end
	return nil
end

B.ORB_AFFIX = {
	item_dark_carnival_affix_invoker_quas_level = "quas",
	item_dark_carnival_affix_invoker_wex_level = "wex",
	item_dark_carnival_affix_invoker_exort_level = "exort",
}

function B.orb_stats(hero)
	local out = {}
	for _, k in ipairs({"Strength", "Agility", "Intellect"}) do
		local v
		for _, fn in ipairs({"Get" .. k .. "Total", "Get" .. k}) do
			if v == nil and type(Hero[fn]) == "function" then
				local ok, r = pcall(Hero[fn], hero)
				if ok and type(r) == "number" then v = r end
			end
		end
		if v == nil and Entity.GetField then
			for _, f in ipairs({"m_fl" .. k .. "Total", "m_fl" .. k}) do
				if v == nil then
					local ok, r = pcall(Entity.GetField, hero, f)
					if ok and type(r) == "number" then v = r end
				end
			end
		end
		out[k] = v
	end
	for _, o in ipairs({"quas", "wex", "exort"}) do
		local ab = NPC.GetAbility(hero, "invoker_" .. o) or NPC.GetAbility(hero, "invoker_" .. o .. "_dc")
		local ok, lv = pcall(Ability.GetLevel, ab)
		out[o] = ab and ok and lv or nil
	end
	return out
end

function B.orb_fmt(st)
	local function f(v) return v and string.format("%.1f", v) or "?" end
	return string.format("Q%s W%s E%s | STR %s AGI %s INT %s", tostring(st.quas), tostring(st.wex), tostring(st.exort),
		f(st.Strength), f(st.Agility), f(st.Intellect))
end

function B.orb_move(hero, item, slot)
	local hud = Panorama.GetPanelByName("DotaHud", false)
	if not (hud and hud:IsValid()) then return false end
	local js = string.format(
		"try{var ot=(typeof dotaunitorder_t!=='undefined'&&dotaunitorder_t.DOTA_UNIT_ORDER_MOVE_ITEM)||19;var oi=(typeof PlayerOrderIssuer_t!=='undefined'&&PlayerOrderIssuer_t.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY)||3;if(typeof Game!=='undefined'&&Game.PrepareUnitOrders){Game.PrepareUnitOrders({OrderType:ot,TargetIndex:%d,AbilityIndex:%d,UnitIndex:%d,OrderIssuer:oi,Queue:false,ShowEffects:false});}}catch(e){}",
		math.floor(slot), math.floor(Entity.GetIndex(item)), math.floor(Entity.GetIndex(hero)))
	return pcall(Engine.RunScript, js, hud) == true
end

function B.orb_slot_of(hero, item)
	local want = Entity.GetIndex(item)
	for s = 0, 8 do
		local it = NPC.GetItemByIndex(hero, s)
		if it and Entities.Contains(it) and Entity.GetIndex(it) == want then return s end
	end
	return nil
end

function B.orb_probe_start(cycles, dl, known)
	if buyer.socket or buyer.tool_job or B.socket_move or B.close_grid_plan or shop_open() then Log.Write("[OrbProbe] занят сокет/магазин, позже") return end
	local hero = Heroes.GetLocal()
	if not (hero and Entities.Contains(hero) and Entity.IsAlive(hero)) then Log.Write("[OrbProbe] нет живого героя") return end
	if hero_key() ~= "invoker" then Log.Write("[OrbProbe] герой не Invoker: " .. hero_key()) return end
	local handles, host, host_slot, orb, seen = {}, nil, nil, nil, nil
	if known and known.item and Entities.Contains(known.item) then
		local ks = B.orb_slot_of(hero, known.item)
		if ks and ks <= 5 then host, host_slot, orb = known.item, ks, known.orb end
	end
	for idx, nm in pairs(host and {} or affix_set(handles)) do
		local o = B.ORB_AFFIX[nm]
		local aff = handles[idx]
		if o and aff and Entities.Contains(aff) then
			local owner = Entity.GetOwner(aff)
			local slot = owner and owner ~= hero and Entities.Contains(owner) and B.orb_slot_of(hero, owner)
			Log.Write(string.format("[OrbProbe] примочка %s lv=%s в %s слот %s", o, tostring(select(2, pcall(Ability.GetLevel, aff))),
				owner and owner ~= hero and Entities.Contains(owner) and tostring(Ability.GetName(owner)) or "?", tostring(slot)))
			if slot and slot <= 5 and not host then host, host_slot, orb = owner, slot, o end
			seen = seen or o
		end
	end
	local st0 = B.orb_stats(hero)
	Log.Write("[OrbProbe] старт: " .. B.orb_fmt(st0))
	if not host and seen then
		local gv = read_grid(true)
		for _, cell in ipairs(gv and gv.cells or {}) do
			if cell.slot <= 5 and not host then
				for _, sk in ipairs(cell.sockets or {}) do
					local ab = (sk.ability or ""):lower()
					local ti = (sk.title or ""):upper()
					if ab:find("invoker_" .. seen, 1, true) or ti:find(seen:upper(), 1, true) then
						local it = NPC.GetItemByIndex(hero, cell.slot)
						if it and Entities.Contains(it) then host, host_slot, orb = it, cell.slot, seen end
					end
				end
			end
		end
		if host then Log.Write(string.format("[OrbProbe] хост найден по окну гнёзд: слот %d", host_slot)) end
	end
	local scan
	if not host and seen then
		scan = {}
		for s = 0, 5 do
			local it = NPC.GetItemByIndex(hero, s)
			if it and Entities.Contains(it) then scan[#scan + 1] = {item = it, slot = s} end
		end
		if #scan > 0 then
			host, host_slot, orb = scan[1].item, scan[1].slot, seen
			Log.Write(string.format("[OrbProbe] владелец примочки не виден, ищу перебором %d предметов по падению уровня %s", #scan, seen))
		else
			scan = nil
		end
	end
	if not host then Log.Write("[OrbProbe] нет примочки на сферу в слотах 0-5") return end	local bp
	for s = 6, 8 do
		if not NPC.GetItemByIndex(hero, s) then bp = s break end
	end
	if not bp then Log.Write("[OrbProbe] рюкзак полон, освободи слот 6-8") return end
	B.orb_probe = {hero = hero, item = host, name = Ability.GetName(host), home = host_slot, bp = bp, orb = orb,
		cycle = 0, cycles = cycles or 3, phase = scan and "scan_out" or "out", scan = scan, scan_i = 1, at = 0, dl = dl or 0.35, deadline = 0, st0 = st0, base = st0, back_tries = 0}
	Log.Write(string.format("[OrbProbe] предмет %s слот %d, сфера %s, рюкзак %d, циклов %d", B.orb_probe.name, host_slot, orb, bp, B.orb_probe.cycles))
end

function B.orb_probe_step(t)
	local p = B.orb_probe
	if not p then return false end
	if p.pump then return B.orb_pump_step(p, t) end
	local hero = p.hero
	if not (Entities.Contains(hero) and Entities.Contains(p.item)) then
		Log.Write("[OrbProbe] герой или предмет пропал, стоп")
		B.orb_probe = nil
		return false
	end
	if t < p.at then return true end
	local cur = B.orb_slot_of(hero, p.item)
	if p.phase == "scan_out" then
		B.orb_move(hero, p.item, p.bp)
		p.phase, p.at, p.deadline = "scan_wait", t + p.dl, t + 3
	elseif p.phase == "scan_wait" then
		if cur == p.bp then
			local st1 = B.orb_stats(hero)
			local was, now_lv = p.st0[p.orb] or 0, st1[p.orb] or 0
			p.found = now_lv < was
			Log.Write(string.format("[OrbProbe] перебор: %s слот %d -> %s %d->%d %s", tostring(p.name), p.home, p.orb, was, now_lv, p.found and "ЭТО ОН" or "нет"))
			B.orb_move(hero, p.item, p.home)
			p.phase, p.at, p.deadline = "scan_back", t + p.dl, t + 3
		elseif t > p.deadline then
			Log.Write("[OrbProbe] перебор: предмет не ушёл в рюкзак, стоп")
			p.phase, p.at = "restore", t
		else
			p.at = t
		end
	elseif p.phase == "scan_back" then
		if cur == p.home then
			if p.found then
				local st = B.orb_stats(hero)
				p.st0, p.base, p.scan = st, st, nil
				Log.Write(string.format("[OrbProbe] хост: %s слот %d, начинаю %d циклов", tostring(p.name), p.home, p.cycles))
				p.phase, p.at = "out", t + p.dl * 2
			else
				p.scan_i = p.scan_i + 1
				local nx = p.scan and p.scan[p.scan_i]
				while nx and not Entities.Contains(nx.item) do
					p.scan_i = p.scan_i + 1
					nx = p.scan[p.scan_i]
				end
				if not nx then
					Log.Write("[OrbProbe] перебор: ни один предмет в слотах 0-5 не снижает уровень сферы, стоп")
					B.orb_probe = nil
					return false
				end
				p.item, p.home, p.name = nx.item, nx.slot, Ability.GetName(nx.item)
				p.phase, p.at = "scan_out", t + p.dl
			end
		elseif t > p.deadline then
			Log.Write("[OrbProbe] перебор: предмет не вернулся, возвращаю")
			p.phase, p.at = "restore", t
		else
			p.at = t
		end
	elseif p.phase == "out" then
		B.orb_move(hero, p.item, p.bp)
		p.phase, p.at, p.deadline = "wait_out", t + p.dl, t + 3
	elseif p.phase == "wait_out" then
		if cur == p.bp then
			local st1 = B.orb_stats(hero)
			if not p.pump or (p.cycle + 1) % 10 == 0 then Log.Write(string.format("[OrbProbe] #%d в рюкзаке: %s", p.cycle + 1, B.orb_fmt(st1))) end
			B.orb_move(hero, p.item, p.home)
			p.phase, p.at, p.deadline = "wait_back", t + p.dl, t + 3
		elseif t > p.deadline then
			Log.Write("[OrbProbe] предмет не ушёл в рюкзак за 3 с, стоп")
			p.phase, p.at = "restore", t
		else
			p.at = t
		end
	elseif p.phase == "wait_back" then
		if cur == p.home then
			p.phase, p.at = "measure", t + p.dl * 2 + 0.05
		elseif t > p.deadline then
			Log.Write("[OrbProbe] предмет не вернулся за 3 с, возвращаю")
			p.phase, p.at = "restore", t
		else
			p.at = t
		end
	elseif p.phase == "measure" then
		local st2 = B.orb_stats(hero)
		p.cycle = p.cycle + 1
		local function d(k) return (st2[k] and p.st0[k]) and string.format("%+.1f", st2[k] - p.st0[k]) or "?" end
		local okc, cd = pcall(Ability.GetCooldown, p.item)
		if not p.pump or p.cycle % 10 == 0 then
			Log.Write(string.format("[OrbProbe] #%d вернул: %s | дельта STR %s AGI %s INT %s | кд предмета %s",
				p.cycle, B.orb_fmt(st2), d("Strength"), d("Agility"), d("Intellect"), okc and string.format("%.1f", cd or 0) or "?"))
		end
		local g = 0
		for _, k in ipairs({"Strength", "Agility", "Intellect"}) do
			if st2[k] and p.st0[k] then g = g + st2[k] - p.st0[k] end
		end
		p.pos = (p.pos or 0) + (g > 0.05 and 1 or 0)
		p.st0 = st2
		if p.cycle >= p.cycles then
			local function tot(k) return (st2[k] and p.base[k]) and string.format("%+.1f", st2[k] - p.base[k]) or "?" end
			local function avg(k) return (st2[k] and p.base[k]) and string.format("%+.2f", (st2[k] - p.base[k]) / p.cycle) or "?" end
			Log.Write(string.format("[OrbProbe] итог за %d циклов: STR %s AGI %s INT %s", p.cycle, tot("Strength"), tot("Agility"), tot("Intellect")))
			Log.Write(string.format("[OrbProbe] в среднем за цикл: STR %s AGI %s INT %s | рост в %d/%d циклах: %s", avg("Strength"), avg("Agility"), avg("Intellect"), p.pos, p.cycle, p.pos == p.cycle and "стабильно" or "нестабильно"))
			B.orb_probe = nil
			return false
		end
		p.phase, p.at = "out", t + p.dl
	elseif p.phase == "restore" then
		if cur == p.home or (cur and cur <= 5) then
			Log.Write("[OrbProbe] предмет на месте, стоп")
			B.orb_probe = nil
			return false
		end
		p.back_tries = p.back_tries + 1
		if p.back_tries > 10 then
			Log.Write("[OrbProbe] не смог вернуть предмет из рюкзака, верни вручную: " .. tostring(p.name))
			B.orb_probe = nil
			return false
		end
		B.orb_move(hero, p.item, p.home)
		p.at = t + 0.5
	end
	return true
end

function B.between_rounds()
	local p = B._dc_hud
	if not (p and p:IsValid()) then
		local t = os.clock()
		if t < (B._dc_hud_next or 0) then return false end
		B._dc_hud_next = t + 1
		local root = Panorama.GetPanelByName("DotaHud", false)
		p = root and root:FindChildTraverse("DarkCarnivalGameHUD") or nil
		B._dc_hud = p
		if not p then return false end
	end
	return p:HasClass("Airlock") == true
end

function B.orb_pump_abort(hero)
	if not ui.orb_pump:Get() then return "выключено" end
	if not Entity.IsAlive(hero) then return "герой умер" end
	if not B.between_rounds() then return "раунд начался" end
	if shop_open() then return "открыт магазин" end
	if dialog then return "диалог NPC" end
	for _, u in ipairs(__require("assets.dc_fight").enemies(hero, Entity.GetAbsOrigin(hero), 1300) or {}) do
		if u.npc and Entities.Contains(u.npc) and not NPC.IsIllusion(u.npc) then return "враг рядом " .. tostring(u.name) end
	end
	return nil
end

function B.orb_pump_free_bp(hero)
	local free = {}
	for s = 6, 8 do
		if not NPC.GetItemByIndex(hero, s) then free[#free + 1] = s end
	end
	return free
end

function B.orb_pump_sig(hero)
	local ids = {}
	for s = 0, 5 do
		local it = NPC.GetItemByIndex(hero, s)
		if it and Entities.Contains(it) then ids[#ids + 1] = Entity.GetIndex(it) end
	end
	table.sort(ids)
	return table.concat(ids, ",")
end

function B.orb_pump_resolve(hero, list)
	local out = {}
	for s = 0, 5 do
		local it = NPC.GetItemByIndex(hero, s)
		if it and Entities.Contains(it) then
			local id = Entity.GetIndex(it)
			for _, h in ipairs(list) do
				if h.idx == id then out[#out + 1] = {item = it, idx = id, home = s, orb = h.orb, name = Ability.GetName(it)} end
			end
		end
	end
	return out
end

function B.orb_pump_save(p)
	local list, names = {}, {}
	for _, h in ipairs(p.hosts) do
		list[#list + 1] = {idx = h.idx, orb = h.orb}
		names[#names + 1] = string.format("%s (%s, слот %d)", tostring(h.name), tostring(h.orb), h.home)
	end
	B.orb_pump_cache = {sig = p.sig, hosts = list}
	Log.Write("[OrbPump] предметы с примочкой на сферу: " .. (#names > 0 and table.concat(names, ", ") or "нет"))
end

function B.orb_pump_begin(hero, t)
	if #B.orb_pump_free_bp(hero) == 0 then
		local rnd = B.current_round()
		if B.orb_pump_full_warn ~= rnd then
			B.orb_pump_full_warn = rnd
			Log.Write("[OrbPump] рюкзак полон, освободи слот 6-8")
		end
		B.orb_pump_next = t + 3
		return
	end
	local handles, hosts, scan, nseen, open = {}, {}, {}, 0, false
	for idx, nm in pairs(affix_set(handles)) do
		local o, aff = B.ORB_AFFIX[nm], handles[idx]
		if o and aff and Entities.Contains(aff) then
			nseen = nseen + 1
			local owner = Entity.GetOwner(aff)
			local slot = owner and owner ~= hero and Entities.Contains(owner) and B.orb_slot_of(hero, owner)
			if slot and slot <= 5 then
				local oid, dup = Entity.GetIndex(owner), false
				for _, h in ipairs(hosts) do if h.idx == oid then dup = true end end
				if not dup then hosts[#hosts + 1] = {item = owner, idx = oid, home = slot, orb = o, name = Ability.GetName(owner)} end
			else
				open = true
			end
		end
	end
	if nseen == 0 then
		B.orb_pump_cache, B.orb_pump_next = nil, t + 5
		return
	end
	local p = {pump = true, hero = hero, round = B.current_round(), t0 = t, at = 0, cycle = 0, batches = 0, back_tries = 0,
		moving = {}, rot = 1, sig = B.orb_pump_sig(hero) .. "|" .. nseen, dl = ui.orb_delay:Get() / 1000}
	local c = B.orb_pump_cache
	if c and c.sig == p.sig then
		if #c.hosts == 0 then B.orb_pump_next = t + 5 return end
		p.hosts = B.orb_pump_resolve(hero, c.hosts)
		if #p.hosts < #c.hosts then B.orb_pump_cache = nil return end
		p.base, p.phase = B.orb_stats(hero), "out"
	else
		if open then
			for s = 0, 5 do
				local it = NPC.GetItemByIndex(hero, s)
				if it and Entities.Contains(it) then
					local id, known = Entity.GetIndex(it), false
					for _, h in ipairs(hosts) do if h.idx == id then known = true end end
					if not known then scan[#scan + 1] = {item = it, idx = id, home = s, name = Ability.GetName(it)} end
				end
			end
		end
		p.hosts = hosts
		if #scan > 0 then
			p.scan, p.scan_i, p.phase = scan, 1, "scan_out"
			Log.Write(string.format("[OrbPump] ищу предметы с примочкой: %d по владельцу, перебираю %d предметов", #hosts, #scan))
		else
			B.orb_pump_save(p)
			if #hosts == 0 then return end
			p.base, p.phase = B.orb_stats(hero), "out"
		end
	end
	B.orb_probe = p
end

function B.orb_pump_out(p, t)
	local free = B.orb_pump_free_bp(p.hero)
	if #free == 0 then
		p.ending, p.phase, p.moving = "рюкзак полон", "restore", {}
		return
	end
	local batch, n = {}, math.min(#free, #p.hosts)
	for k = 1, n do
		local h = p.hosts[(p.rot + k - 2) % #p.hosts + 1]
		h.bp = free[k]
		batch[k] = h
		B.orb_move(p.hero, h.item, h.bp)
	end
	p.rot = (p.rot + n - 1) % #p.hosts + 1
	p.moving, p.phase, p.deadline = batch, "wait_out", t + 3
end

function B.orb_pump_step(p, t)
	local hero = p.hero
	if not Entities.Contains(hero) then
		B.orb_probe = nil
		return false
	end
	if p.phase ~= "restore" then
		local why = B.orb_pump_abort(hero)
		for _, m in ipairs(p.moving) do
			if not why and not Entities.Contains(m.item) then why = "предмет пропал" end
		end
		if why then p.ending, p.phase, p.at = why, "restore", 0 end
	end
	if t < p.at then return true end
	if p.phase == "scan_out" then
		local s = p.scan[p.scan_i]
		local free = B.orb_pump_free_bp(hero)
		if #free == 0 then
			p.ending, p.phase = "рюкзак полон", "restore"
			return true
		end
		s.bp, p.lv, p.arr = free[1], B.orb_stats(hero), nil
		B.orb_move(hero, s.item, s.bp)
		p.moving, p.phase, p.deadline = {s}, "scan_wait", t + 3
	elseif p.phase == "scan_wait" then
		local s = p.scan[p.scan_i]
		if B.orb_slot_of(hero, s.item) == s.bp then
			p.arr = p.arr or (t + p.dl)
			if t < p.arr then return true end
			local st = B.orb_stats(hero)
			for _, o in ipairs({"quas", "wex", "exort"}) do
				if not s.orb and (st[o] or 0) < (p.lv[o] or 0) then s.orb = o end
			end
			Log.Write(string.format("[OrbPump] перебор: %s слот %d -> %s", tostring(s.name), s.home, s.orb and ("примочка " .. s.orb) or "нет"))
			B.orb_move(hero, s.item, s.home)
			p.phase, p.deadline = "scan_back", t + 3
		elseif t > p.deadline then
			p.ending, p.phase = "предмет не ушёл в рюкзак за 3 с", "restore"
		end
	elseif p.phase == "scan_back" then
		local s = p.scan[p.scan_i]
		if B.orb_slot_of(hero, s.item) == s.home then
			if s.orb then p.hosts[#p.hosts + 1] = s end
			p.moving = {}
			p.scan_i = p.scan_i + 1
			while p.scan[p.scan_i] and not Entities.Contains(p.scan[p.scan_i].item) do p.scan_i = p.scan_i + 1 end
			if p.scan[p.scan_i] then
				p.phase = "scan_out"
			else
				p.scan = nil
				B.orb_pump_save(p)
				if #p.hosts == 0 then
					B.orb_probe = nil
					return false
				end
				p.base = B.orb_stats(hero)
				B.orb_pump_out(p, t)
			end
		elseif t > p.deadline then
			p.ending, p.phase = "предмет не вернулся за 3 с", "restore"
		end
	elseif p.phase == "out" then
		B.orb_pump_out(p, t)
	elseif p.phase == "wait_out" then
		local all = true
		for _, h in ipairs(p.moving) do
			if B.orb_slot_of(hero, h.item) ~= h.bp then all = false end
		end
		if all then
			for _, h in ipairs(p.moving) do B.orb_move(hero, h.item, h.home) end
			p.phase, p.deadline = "wait_back", t + 3
		elseif t > p.deadline then
			p.ending, p.phase = "предмет не ушёл в рюкзак за 3 с", "restore"
		end
	elseif p.phase == "wait_back" then
		local all = true
		for _, h in ipairs(p.moving) do
			if B.orb_slot_of(hero, h.item) ~= h.home then all = false end
		end
		if all then
			p.cycle, p.batches, p.moving = p.cycle + #p.moving, p.batches + 1, {}
			if p.batches % 10 == 0 then
				Log.Write(string.format("[OrbPump] %d перекладок: %s", p.cycle, B.orb_fmt(B.orb_stats(hero))))
			end
			if p.batches == 4 and p.base and p.base.Strength then
				local st = B.orb_stats(hero)
				if st.Strength and (st.Strength + (st.Agility or 0) + (st.Intellect or 0)) - (p.base.Strength + (p.base.Agility or 0) + (p.base.Intellect or 0)) < 1 then
					B.orb_pump_nogain = (B.orb_pump_nogain or 0) + 1
					p.ending, p.phase, p.at = "нет прироста статов", "restore", 0
					return true
				end
				B.orb_pump_nogain = 0
			end
			p.phase, p.at = "out", t + p.dl
		elseif t > p.deadline then
			p.ending, p.phase = "предмет не вернулся за 3 с", "restore"
		end
	elseif p.phase == "restore" then
		local done = p.back_tries > 0
		for _, m in ipairs(p.moving) do
			local cur = Entities.Contains(m.item) and B.orb_slot_of(hero, m.item)
			if p.back_tries == 0 or (cur and cur > 5) then
				if cur and cur > 5 then done = false end
				if cur then B.orb_move(hero, m.item, m.home) end
			end
		end
		p.back_tries = p.back_tries + 1
		if done or p.back_tries > 12 then
			if not done then
				Log.Write("[OrbPump] не смог вернуть предмет из рюкзака, повторю")
				B.orb_pump_lost, B.orb_pump_lost_at = p.moving, t + 1
			end
			B.orb_probe = nil
			B.orb_pump_next = t + 0.5
			B.orb_pump_report(p, p.ending)
			return false
		end
		p.at = t + 0.3
	end
	return true
end

function B.orb_pump_report(p, why)
	local st = Entities.Contains(p.hero) and B.orb_stats(p.hero) or {}
	local base = p.base or st
	local function d(k) return (st[k] and base[k]) and st[k] - base[k] or 0 end
	local s, a, i = d("Strength"), d("Agility"), d("Intellect")
	local tot = B.orb_pump_total or {s = 0, a = 0, i = 0, n = 0}
	tot.s, tot.a, tot.i, tot.n = tot.s + s, tot.a + a, tot.i + i, tot.n + p.cycle
	B.orb_pump_total = tot
	if p.cycle == 0 then return end
	Log.Write(string.format("[OrbPump] шлюз раунда %s: %d перекладок, STR/AGI/INT %+.1f/%+.1f/%+.1f за %.1f с, всего за матч %+.1f/%+.1f/%+.1f (%d перекладок)%s",
		tostring(p.round), p.cycle, s, a, i, os.clock() - p.t0, tot.s, tot.a, tot.i, tot.n,
		(why and why ~= "раунд начался") and (", пауза: " .. why) or ""))
end

function B.orb_pump_tick(t)
	local hero = Heroes.GetLocal()
	if not (hero and Entities.Contains(hero)) then return end
	if B.orb_pump_lost and not B.orb_probe and t >= (B.orb_pump_lost_at or 0) then
		B.orb_pump_lost_at = t + 1
		local left = {}
		for _, m in ipairs(B.orb_pump_lost) do
			local cur = Entities.Contains(m.item) and B.orb_slot_of(hero, m.item)
			if cur and cur > 5 then
				left[#left + 1] = m
				if not NPC.GetItemByIndex(hero, m.home) then B.orb_move(hero, m.item, m.home) end
			end
		end
		B.orb_pump_lost = #left > 0 and left or nil
	end
	if not B.orb_on() or B.autotest or (B.orb_pump_nogain or 0) >= 2 or not B.between_rounds() then return end
	local sh = __require("assets.dc_shared")
	local p, c = B.orb_probe, B.orb_pump_cache
	if p and p.pump then sh.orb_pump_hold_until = os.clock() + 1.5 end
	if p or t < (B.orb_pump_next or 0) then return end
	B.orb_pump_next = t + 0.25
	if dialog or buyer.socket or buyer.tool_job or B.socket_move or B.close_grid_plan or B.orb_pump_abort(hero) then return end
	local now = GameRules.GetGameTime()
	if now < (sh.dodge_until or 0) or now < (sh.cog_until or 0)
		or (sh.globe_active and sh.globe_active(hero)) or (sh.cog_wheels and sh.cog_wheels(hero, now))
		or (sh.wheels_busy and sh.wheels_busy()) then return end
	if c and #c.hosts > 0 and #B.orb_pump_free_bp(hero) > 0 then sh.orb_pump_hold_until = os.clock() + 1.5 end
	B.orb_pump_begin(hero, t)
end

function B.local_cheats_apply(on)
	local cmds = on and {"sv_cheats true", "dota_hero_god_mode true", "host_timescale 3"} or {"host_timescale 1", "dota_hero_god_mode false"}
	for _, c in ipairs(cmds) do pcall(Engine.ExecuteCommand, c) end
	Log.Write("[LocalTest] " .. table.concat(cmds, "; "))
end

function B.orb_host(hero)
	local handles = {}
	for idx, nm in pairs(affix_set(handles)) do
		local aff = handles[idx]
		if B.ORB_AFFIX[nm] and aff and Entities.Contains(aff) then
			local owner = Entity.GetOwner(aff)
			local slot = owner and owner ~= hero and Entities.Contains(owner) and B.orb_slot_of(hero, owner)
			if slot and slot <= 5 then return owner, slot end
			local loose = false
			for _, q in ipairs(B.loose_queue or {}) do if q == idx then loose = true end end
			if not loose and not (owner and owner == hero and B.slotted_affixes and B.slotted_affixes[idx] == nil and B.seen_affixes == nil) then return true, nil end
		end
	end
	return nil
end

function B.autotest_sp(on)
	local w = PAGES.find(PAGES.main, "Self-Play", "Enable")
	if w then pcall(w.Set, w, on) end
end

function B.autotest_end(msg)
	local a = B.autotest
	if not a then return end
	B.autotest = nil
	Log.Write("[OrbProbe] " .. msg)
	if a.sp_prev ~= nil and a.sp_prev ~= selfplay_on() then
		B.autotest_sp(a.sp_prev)
		Log.Write("[OrbProbe] autotest: Self-Play возвращён в " .. tostring(a.sp_prev))
	end
end

function B.autotest_start(cycles)
	if B.autotest or B.orb_probe then Log.Write("[OrbProbe] autotest уже идёт") return end
	if hero_key() ~= "invoker" then Log.Write("[OrbProbe] autotest: нужен Invoker") return end
	B.local_cheats_apply(true)
	local sp = selfplay_on()
	if not sp then B.autotest_sp(true) end
	local ok_gt, gt = pcall(GameRules.GetGameTime)
	B.autotest = {phase = "farm", cycles = cycles, dl = ui.orb_delay and ui.orb_delay:Get() / 1000 or 0.35, sp_prev = sp, t0 = ok_gt and gt or 0, next = 0}
	Log.Write(string.format("[OrbProbe] autotest старт: циклов %d, Self-Play был %s, фарм до примочки на сферу", cycles, tostring(sp)))
end

function B.autotest_tick(t)
	local a = B.autotest
	if not a then return end
	if a.phase == "probe" then
		if not B.orb_probe then B.autotest_end("autotest done") end
		return
	end
	if t < a.next then return end
	a.next = t + 0.5
	local ok_gt, gt = pcall(GameRules.GetGameTime)
	if ok_gt and gt and gt - a.t0 > 1500 then
		pcall(Engine.ExecuteCommand, "host_timescale 1")
		B.autotest_end("autotest: 25 игровых минут без примочки на сферу, стоп, host_timescale 1")
		return
	end
	if B.orb_probe or shop_open() or dialog or buyer.socket or buyer.tool_job or B.socket_move or B.close_grid_plan then return end
	local hero = Heroes.GetLocal()
	if not (hero and Entities.Contains(hero) and Entity.IsAlive(hero)) then return end
	if not B.orb_host(hero) then return end
	local bp
	for s = 6, 8 do
		if not NPC.GetItemByIndex(hero, s) then bp = s break end
	end
	if not bp then
		a.full_since = a.full_since or t
		if t - a.full_since > 10 and not a.full_logged then
			a.full_logged = true
			Log.Write("[OrbProbe] autotest: примочка стоит, но рюкзак полон, нужен свободный слот 6-8")
		end
		return
	end
	a.full_since = nil
	pcall(Engine.ExecuteCommand, "host_timescale 1")
	Log.Write("[OrbProbe] autotest: условия есть, host_timescale 1, старт проверки")
	B.orb_probe_start(a.cycles, a.dl)
	if B.orb_probe then a.phase = "probe" else a.next = t + 3 end
end

B.HP_GEAR = {item_octarine_core = true, item_bloodstone = true, item_heart = true, item_dc_trident = true,
	item_ultimate_scepter = true, item_skadi = true, item_satanic = true, item_black_king_bar = true,
	item_hydras_breath = true, item_power_treads = true}

function B.keep_for_fight(hero, name)
	if name ~= "item_ultimate_scepter" and name ~= "item_ultimate_scepter_2" then return false end
	local key = (NPC.GetUnitName(hero) or ""):gsub("_dc$", "")
	return key == "npc_dota_hero_crystal_maiden" or key == "npc_dota_hero_largo"
end

function B.swap_hp_bonus(item, name)
	if B.HP_GEAR[name] then return true end
	local s = ITEM_DATA[name] and ITEM_DATA[name].s
	if s and ((s.str or 0) > 0 or (s.hp or 0) > 0 or (s.all or 0) > 0) then return true end
	if not item then return false end
	local ok_l, lvl = pcall(Ability.GetLevel, item)
	lvl = math.max(0, ((ok_l and tonumber(lvl)) or 1) - 1)
	for _, key in ipairs({"bonus_health", "bonus_hp", "bonus_strength", "bonus_all_stats"}) do
		local ok, val = pcall(Ability.GetLevelSpecialValueFor, item, key, lvl)
		if ok and type(val) == "number" and val > 0 then return true end
	end
	return false
end

function B.swap_locked(hero, slot, name)
	if B.keep_for_fight(hero, name) then return true end
	local hp, mhp = Entity.GetHealth(hero) or 0, Entity.GetMaxHealth(hero) or 0
	return mhp > 0 and hp < mhp * 0.5 and B.swap_hp_bonus(NPC.GetItemByIndex(hero, slot), name)
end

function B.try_swap_backpack()
	local t = os.clock()
	if B.orb_probe then return end
	if B.swap_disabled or t < (B.swap_next or 0) then return end
	if not Engine.IsInGame() or Engine.GetLevelNameShort() ~= "camp" then return end
	if not selfplay_on() or shop_open() then return end
	B.swap_next = t + 2.0
	local hero = Heroes.GetLocal()
	if not hero or not Entities.Contains(hero) then return end

	if B.pending_swap then
		local ps = B.pending_swap
		B.pending_swap = nil
		local cur = NPC.GetItemByIndex(hero, ps.dst)
		if cur and Entities.Contains(cur) and Entity.GetIndex(cur) == ps.idx then
			if ps.old_idx then B.swap_tried[ps.old_idx] = t + 15 end
			B.swap_fails = 0
			Log.Write(string.format("[Build] Переложил %s из рюкзака в слот %d вместо %s", ps.bp_name, ps.dst, ps.old_name))
		else
			B.swap_fails = (B.swap_fails or 0) + 1
			if B.swap_fails >= 3 then
				B.swap_fails, B.swap_tried, B.swap_next = 0, {}, t + 20
			end
			return
		end
	end

	local main, bp_cands, main_free, boots_main = {}, {}, false, 0
	for slot = 0, 8 do
		local it = NPC.GetItemByIndex(hero, slot)
		if it then
			if not Entities.Contains(it) then return end
			local name, idx = Ability.GetName(it), Entity.GetIndex(it)
			local boots = ITEM_DATA[name] and ITEM_DATA[name].boots == true
			if slot <= 5 then
				if boots then boots_main = boots_main + 1 end
				main[#main + 1] = {slot = slot, name = name, idx = idx, boots = boots}
			elseif t >= (B.swap_tried[idx] or 0) then
				local ok, recipe = pcall(Item.IsRecipe, it)
				local filler = B.is_raw_component(name) or B.EARLY_JUNK[name]
				if ok and not recipe and (main_free or not filler) then
					bp_cands[#bp_cands + 1] = {slot = slot, name = name, idx = idx, boots = boots, filler = filler}
				end
			end
		elseif slot <= 5 then
			main_free = true
			main[#main + 1] = {slot = slot, name = "<empty>", keep = 0}
		end
	end
	if #bp_cands == 0 then return end

	local v = B.stats_view()
	local prof = hero_profile(v)

	local sock_bonus = {}
	local gv = read_grid(true)
	if gv and gv.cells then
		for _, cell in ipairs(gv.cells) do
			local filled = 0
			for _, sk in ipairs(cell.sockets or {}) do
				if not sk.empty then
					filled = filled + ((B.orb_on() and B.orb_affix(sk)) and 200 or ((sk.rarity or 1) >= 3 and 2 or 1))
				end
			end
			if filled > 0 then sock_bonus[cell.slot] = filled * 340 end
		end
	end

	for _, dst in ipairs(main) do
		if dst.idx then
			dst.keep = B.keep_score(dst.name, prof, v, nil) + (sock_bonus[dst.slot] or 0)
			dst.lock = B.swap_locked(hero, dst.slot, dst.name)
		end
	end
	local best_bp, worst_main, best_gain, s_key
	for _, src in ipairs(bp_cands) do
		local keep = B.keep_score(src.name, prof, v, nil) + (sock_bonus[src.slot] or 0)
		for _, dst in ipairs(main) do
			local legal = not dst.lock and not (src.filler and dst.idx)
				and not (src.boots and boots_main > 0 and not dst.boots)
				and not (dst.boots and boots_main == 1 and not src.boots)
			local gain = keep - dst.keep
			if legal and (not dst.idx or gain >= 350) and (not best_gain or gain > best_gain) then
				local key = src.idx .. ":" .. dst.slot
				if t >= (B.swap_tried[key] or 0) then
					best_bp, worst_main, best_gain, s_key = src, dst, gain, key
				end
			end
		end
	end
	if not best_bp or not Entities.Contains(hero) then return end
	local shared, now = __require("assets.dc_shared"), GameRules.GetGameTime()
	if now < (shared.dodge_until or 0) or now < (shared.cog_until or 0) or shared.globe_active(hero) or shared.cog_wheels(hero, now)
		or (shared.wheels_busy and shared.wheels_busy()) then return end
	local item_idx, hero_idx = best_bp.idx, Entity.GetIndex(hero)
	local hud = Panorama.GetPanelByName("DotaHud", false)
	if not (hud and hud:IsValid()) then return end
	B.swap_tried[s_key] = t + 15
	local js = string.format(
		"try{var ot=(typeof dotaunitorder_t!=='undefined'&&dotaunitorder_t.DOTA_UNIT_ORDER_MOVE_ITEM)||19;var oi=(typeof PlayerOrderIssuer_t!=='undefined'&&PlayerOrderIssuer_t.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY)||3;if(typeof Game!=='undefined'&&Game.PrepareUnitOrders){Game.PrepareUnitOrders({OrderType:ot,TargetIndex:%d,AbilityIndex:%d,UnitIndex:%d,OrderIssuer:oi,Queue:false,ShowEffects:false});}}catch(e){}",
		math.floor(worst_main.slot), math.floor(item_idx), math.floor(hero_idx)
	)
	local ok_js = B.run_shop_script(js, hud)
	if ok_js then
		B.pending_swap = {dst = worst_main.slot, idx = item_idx, bp_name = best_bp.name, old_name = worst_main.name, old_idx = worst_main.idx}
	end
end

B.REROLL_JS_1 = [[
try {
  var root = $.GetContextPanel();
  if (root && root.id !== 'RerollItem' && root.FindChildTraverse) {
    var found = root.FindChildTraverse('RerollItem');
    if (found) root = found;
  }
  if (root && root.IsValid && root.IsValid()) {
    var target = null;
    var walk = function(p, depth) {
      if (!p || depth > 5 || target) return;
      if (p.visible === false) return;
      var pt = p.paneltype || '';
      var pid = (p.id || '').toLowerCase();
      if (p !== root && (pt === 'Button' || pt === 'TextButton' || pid.indexOf('button') !== -1 || pid.indexOf('btn') !== -1)) {
        if (p.enabled !== false && (!p.BHasClass || !p.BHasClass('Disabled'))) {
          target = p;
          return;
        }
      }
      var n = p.GetChildCount ? p.GetChildCount() : 0;
      for (var i = 0; i < n; i++) walk(p.GetChild(i), depth + 1);
    };
    walk(root, 0);
    $.DispatchEvent('Activated', target || root, 'mouse');
  }
} catch (e) {}
]]

B.REROLL_JS_2 = [[
try {
  var root = $.GetContextPanel();
  if (root && root.id !== 'RerollItem' && root.FindChildTraverse) {
    var found = root.FindChildTraverse('RerollItem');
    if (found) root = found;
  }
  if (root && root.IsValid && root.IsValid()) {
    $.DispatchEvent('Activated', root, 'mouse');
    var n = root.GetChildCount ? root.GetChildCount() : 0;
    for (var i = 0; i < n; i++) {
      var ch = root.GetChild(i);
      if (ch && ch.visible !== false && ch.enabled !== false) {
        var pt = ch.paneltype || '';
        if (pt === 'Button' || pt === 'TextButton') {
          $.DispatchEvent('Activated', ch, 'keyboard');
          break;
        }
      }
    }
  }
} catch (e) {}
]]

function B.shop_signature()
	local parts = {}
	for _, o in ipairs(shop.offers or {}) do
		parts[#parts + 1] = tostring(o.item or "?") .. ":" .. tostring(o.cost or o.price or 0)
	end
	for _, e in ipairs((shop.specials and shop.specials.scrolls) or {}) do
		parts[#parts + 1] = "s:" .. tostring(e.aug and e.aug.ability or "?") .. ":" .. tostring(e.price or 0)
	end
	for _, e in ipairs((shop.specials and shop.specials.offers) or {}) do
		parts[#parts + 1] = "o:" .. tostring(e.item or "?") .. ":" .. tostring(e.price or 0)
	end
	parts[#parts + 1] = "r:" .. tostring(shop.specials and shop.specials.reroll or -1)
	return table.concat(parts, "|")
end

function B.free_total_slots()
	local hero = Heroes.GetLocal()
	if not hero then return 0 end
	local free = 0
	for slot = 0, 8 do
		if not NPC.GetItemByIndex(hero, slot) then free = free + 1 end
	end
	if free > 0 and B.orb_on() and #B.orb_pump_free_bp(hero) > 0 then free = free - 1 end
	return free
end

B.TOGGLE_PIN_JS = [[
try {
  var p = $.GetContextPanel();
  if (p && p.IsValid && p.IsValid()) {
    var target = p;
    var pt = p.paneltype || '';
    if (pt !== 'Button' && pt !== 'ToggleButton' && p.GetChildCount) {
      var n = p.GetChildCount();
      for (var i = 0; i < n; i++) {
        var ch = p.GetChild(i);
        if (ch && ch.visible !== false) {
          var ct = ch.paneltype || '';
          if (ct === 'Button' || ct === 'ToggleButton') { target = ch; break; }
        }
      }
    }
    $.DispatchEvent('Activated', target, 'mouse');
  }
} catch (e) {}
]]

function B.buy_craft_by_root_js(item_name, price, unique_price)
	local hud = Panorama.GetPanelByName("DotaHud", false)
	if not (hud and hud:IsValid()) then return false, true end
	local ok_find, marker = pcall(hud.FindChildTraverse, hud, "__dc_craft_dispatch")
	if not ok_find then return false, true end
	if not (marker and marker:IsValid()) then
		local created
		created, marker = pcall(Panorama.CreatePanel, "Label", "__dc_craft_dispatch", hud, "", "visibility: collapse;")
		if not (created and marker and marker:IsValid()) then return false, true end
	end
	local cleared, result = pcall(marker.SetText, marker, "")
	if not cleared or result == false then return false, true end
	local readable, before = pcall(marker.GetText, marker)
	if not readable or before ~= "" then return false, true end
	local safe_name = tostring(item_name or ""):gsub("[^%w_]", "")
	local js = string.format([[
(function(){
try {
  var hud = $.GetContextPanel();
  var basic = hud && hud.FindChildTraverse ? hud.FindChildTraverse('BasicItemsContainer') : null;
  if (!basic) return;
  var root = basic;
  for (var k = 0; k < 5; k++) {
    if (!root.GetParent || !root.GetParent()) break;
    root = root.GetParent();
    var rid = (root.id || '').toLowerCase();
    if (rid.indexOf('shop') !== -1 && rid.indexOf('container') === -1) break;
  }
  var skip = {'BasicItemsContainer':1,'EnchantmentScrollsContainer':1,'LimitedTimeOffersContainer':1,'LifeItem':1,'RerollItem':1};
  var badRe = /(life|reroll|refresh|replace|tome|socket|scroll|enchant|lock|pin|tool|жизн|обнов|переброс|заменит|сменит|свиток|свитк|сокет|ячейк|реролл|книг|фолиант|примочк|закреп)/i;
  var box = null, foundHdr = false;
  var cids = [
    'CraftableItemsContainer','CraftableFromInventory','CraftableContainer','InventoryCraftContainer',
    'CraftableRecipesContainer','CraftableItems','RecipeUpgradesContainer','UpgradeItemsContainer',
    'InventoryUpgradesContainer','AvailableUpgradesContainer','AvailableRecipesContainer',
    'CombineItemsContainer','QuickCraftContainer','QuickUpgradeContainer','OwnedRecipesContainer',
    'ShopCraftableContainer','BottomCraftContainer','CraftableRow','CraftableRecipes','RecipeBar','CraftableBar'
  ];
  for (var ci = 0; ci < cids.length; ci++) {
    var cp = root.FindChildTraverse ? root.FindChildTraverse(cids[ci]) : null;
    if (cp && cp.visible !== false) { box = cp; break; }
  }
  if (!box) {
    var hdrRe = /(CRAFTABLE|FROM INVENTORY|READY TO CRAFT|CAN BE CRAFTED|AVAILABLE RECIPE|AVAILABLE UPGRADE|МОЖНО СОБРАТ|МОЖНО СКРАФТ|МОЖНО СОЗДАТ|МОЖНО УЛУЧШ|ИЗ ИНВЕНТАР|ИЗ ПРЕДМЕТОВ|ДОСТУПНЫЕ РЕЦЕПТ|ДОСТУПНЫЕ УЛУЧШ|ДОСТУПНО ДЛЯ СБОРК|ГОТОВО К СБОРК|СОБРАТЬ ИЗ|СБОРКА ИЗ|КРАФТ ИЗ|РЕЦЕПТЫ ИЗ)/i;
    var findHdr = function(p, d) {
      if (!p || box || d > 8 || p.visible === false || skip[p.id || '']) return;
      if (p.paneltype === 'Label' && p.text) {
        if (hdrRe.test(String(p.text))) {
          box = p.GetParent ? p.GetParent() : null;
          foundHdr = true;
          return;
        }
      }
      var n = p.GetChildCount ? p.GetChildCount() : 0;
      for (var i = 0; i < n; i++) findHdr(p.GetChild(i), d + 1);
    };
    findHdr(root, 0);
  }
  if (!box) return;
  var scale = Math.max(1.0, (hud.actuallayoutwidth || 1920) / 1920);
  var maxW = Math.max(460, 420 * scale);
  var maxH = Math.max(150, 140 * scale);
  var wantName = '%s';
  var wantPrice = %d;
  var uniquePrice = %s;
  var btns = [];
  var walk = function(p, d) {
    if (!p || d > 5 || p.visible === false) return;
    var pid = p.id || '';
    if (skip[pid] || badRe.test(pid + ' ' + (p.className || '')) || p.enabled === false || (p.BHasClass && p.BHasClass('Disabled'))) return;
    var w = p.actuallayoutwidth || 0, h = p.actuallayoutheight || 0;
    if (w >= 55 && w <= maxW && h >= 22 && h <= maxH) {
      var images = 0, bad = false, iname = '', pnum = -1, button = null;
      var scan = function(q, qd) {
        if (!q || bad || qd > 4 || q.visible === false) return;
        if (skip[q.id || ''] || badRe.test((q.id || '') + ' ' + (q.className || ''))) { bad = true; return; }
        if (/^(Button|TextButton|ToggleButton)$/.test(q.paneltype)) {
          if (button || q.enabled === false || (q.BHasClass && q.BHasClass('Disabled'))) { bad = true; return; }
          button = q;
        }
        if (q.paneltype === 'DOTAItemImage') { images++; if (q.itemname && !iname) iname = String(q.itemname); }
        else if (q.paneltype === 'Image') {
          var icon = /items\/(?:dark_carnival_game_mode\/)?(\w+)\.png/i.exec(q.src || '');
          if (icon) { images++; if (!iname) iname = 'item_' + icon[1]; }
        }
        else if (q.paneltype === 'Label' && q.text) {
          if (badRe.test(String(q.text))) { bad = true; return; }
          var dig = /^[\s\d.,]+$/.test(q.text) ? String(q.text).replace(/[^\d]/g, '') : '';
          if (dig === '0' || (dig.length >= 2 && dig.length <= 5)) {
            if (pnum >= 0) { bad = true; return; }
            pnum = parseInt(dig, 10);
          }
        }
        var cn = q.GetChildCount ? q.GetChildCount() : 0;
        for (var j = 0; j < cn; j++) scan(q.GetChild(j), qd + 1);
      };
      scan(p, 0);
      if (!bad && images >= 1 && pnum >= 0) {
        btns.push({p: button || p, name: iname, price: pnum});
        return;
      }
    }
    var n = p.GetChildCount ? p.GetChildCount() : 0;
    for (var i = 0; i < n; i++) walk(p.GetChild(i), d + 1);
  };
  walk(box, 0);
  if (btns.length === 0 && foundHdr && box !== root && box.GetParent) {
    var gp = box.GetParent();
    if (gp && gp !== root && !skip[gp.id || '']) {
      var rh = root.actuallayoutheight || 1080;
      if ((gp.actuallayoutheight || 0) <= rh * 0.55) walk(gp, 0);
    }
  }
  var priced = btns.filter(function(b) { return b.price === wantPrice; });
  var named = wantName && btns.filter(function(b) { return b.name === wantName; });
  var pick;
  if (named && named.length) {
    var exact = priced.filter(function(b) { return b.name === wantName; });
    if (exact.length === 1) pick = exact[0];
  } else if (uniquePrice && priced.length === 1 && (!wantName || !priced[0].name)) {
    pick = priced[0];
  }
  var marker = hud.FindChildTraverse('__dc_craft_dispatch');
  if (pick && marker) {
    marker.text = 'dispatching';
    if ($.DispatchEvent('Activated', pick.p, 'mouse') !== false) marker.text = 'sent';
  }
} catch (e) {}
})();
]], safe_name, math.floor(price or -1), unique_price and "true" or "false")
	local ok, ran = pcall(Engine.RunScript, js, hud)
	local read, value = pcall(marker.GetText, marker)
	return ok and ran ~= false and read and value == "sent", read and value == ""
end

B.BUY_PANEL_JS = [[
try {
  var root = $.GetContextPanel();
  if (root && root.IsValid && root.IsValid()) {
    var target = null;
    var walk = function(p, depth) {
      if (!p || depth > 5 || target) return;
      if (p.visible === false) return;
      var pid = (p.id || '').toLowerCase();
      if (pid.indexOf('pin') !== -1 || pid.indexOf('lock') !== -1) return;
      var pt = p.paneltype || '';
      if (pt === 'Button' || pt === 'TextButton' || pid.indexOf('buy') !== -1 || pid.indexOf('purchase') !== -1) {
        if (p.enabled !== false && (!p.BHasClass || !p.BHasClass('Disabled'))) {
          target = p;
          return;
        }
      }
      var n = p.GetChildCount ? p.GetChildCount() : 0;
      for (var i = 0; i < n; i++) walk(p.GetChild(i), depth + 1);
    };
    walk(root, 0);
    $.DispatchEvent('Activated', target || root, 'mouse');
  }
} catch (e) {}
]]

function B.buy_row_by_root_js(slot_idx, row_idx, vis_idx)
	local hud = Panorama.GetPanelByName("DotaHud", false)
	if not (hud and hud:IsValid()) then return false end
	local js = string.format(
		"try{var hud=$.GetContextPanel();var c=hud&&hud.FindChildTraverse?hud.FindChildTraverse('BasicItemsContainer'):null;if(c){var card=c.GetChild(%d);var rows=card&&card.FindChildTraverse?card.FindChildTraverse('ItemComponentContainer'):null;if(rows){var row=rows.GetChild(%d);if(!row||row.visible===false){var vi=0;var n=rows.GetChildCount();for(var i=0;i<n;i++){var r=rows.GetChild(i);if(r&&r.visible!==false){if(vi===%d){row=r;break;}vi++;}}}if(row&&row.visible!==false){var btn=null;var walk=function(p,d){if(!p||d>4||btn||p.visible===false)return;var pt=p.paneltype||'';if((pt==='Button'||pt==='TextButton')&&p.enabled!==false&&(!p.BHasClass||!p.BHasClass('Disabled'))){btn=p;return;}var m=p.GetChildCount?p.GetChildCount():0;for(var j=0;j<m;j++)walk(p.GetChild(j),d+1);};walk(row,0);$.DispatchEvent('Activated',btn||row,'mouse');}}}}catch(e){}",
		math.floor(slot_idx or 0), math.floor(row_idx or 0), math.floor(vis_idx or 0)
	)
	return B.run_shop_script(js, hud)
end

function B.toggle_pin_panel(panel)
	if not panel then return false end
	local ok_v, val = pcall(panel.IsValid, panel)
	if not (ok_v and val) then return false end
	return B.run_shop_script(B.TOGGLE_PIN_JS, panel)
end

function B.card_part_counts(offer)
	local owned_all, owned_real, missing_n, non_rec_miss = 0, 0, 0, 0
	for _, pt in ipairs(offer.parts or {}) do
		if pt.owned then
			owned_all = owned_all + 1
			if pt.item ~= "item_boots" then
				owned_real = owned_real + 1
			end
		else
			missing_n = missing_n + 1
			if not pt.recipe then non_rec_miss = non_rec_miss + 1 end
		end
	end
	return owned_all, owned_real, missing_n, non_rec_miss
end

function B.send_lock_item(slot_idx, item_name, want_lock)
	if slot_idx == nil then return false end
	local idx = math.floor(slot_idx)
	if idx < 0 then return false end
	B.locked_slots = B.locked_slots or {}
	local ok = pcall(net.send, "dark_carnival_lock_item", {{"item_index", idx}})
	if not ok then return false end
	B.lock_pending = B.lock_pending or {}
	B.lock_pending[idx] = {item = item_name, want = want_lock == true, until_t = os.clock() + 1.4}
	B.bot_pins = B.bot_pins or {}
	if want_lock then
		B.locked_slots[idx] = item_name or true
		if item_name then B.bot_pins[item_name] = true end
	else
		B.locked_slots[idx] = nil
		if item_name then B.bot_pins[item_name] = nil end
	end
	return true
end

function B.manage_pins(money)
	if not (ui.auto_pin and ui.auto_pin:Get()) then return false end
	local t = os.clock()
	if t < (buyer.pin_next or 0) then return false end
	buyer.pin_tries = buyer.pin_tries or {}
	buyer.crafted_items = buyer.crafted_items or {}
	local save_it = shop.save_target and shop.save_target.kind ~= "craft" and shop.save_target.item or nil
	local counts = shop.counts or {}
	local v = shop.view
	local st = shop.state

	local want_map, cands, meta = {}, {}, {}
	for _, o in ipairs(shop.offers or {}) do
		if o.item and o.slot ~= nil then
			local owned_all, owned_real, missing_n = B.card_part_counts(o)
			local eff_owned = math.max(owned_all, B.effective_owned_parts(o, counts))
			local already_have = B.count_owned(o.item) > 0
			local is_banned = B.NEVER_BUY[o.item] == true or B.excluded(o.item) or not B.allow_partial_aura(o, money)
			local is_curse_noncore = (o.aug_fit == "curse") and not o.is_core
			local c_parent, _, c_depth, c_boot_p = B.core_part_of(o.item, v, counts)
			local c_pair = B.owned_pair_upgrade(o.item, counts, v)
			local is_guided_boot = o.is_boots_upgrade and (o.is_core or c_boot_p or (o.mult or 0) >= 1.0)
			local started_craft = owned_real > 0 or buyer.crafted_items[o.item] == true
			local cap_ok = B.cap_allows(o.item, eff_owned, st, o.is_core, o.cost, c_pair ~= nil, o.pinned, v, o.orb)
			local is_save = save_it ~= nil and o.item == save_it
			local is_ach_relic = ACH.is_target_relic(o.item) and o.aug_fit ~= "curse" and not already_have
			local ach_rp_pin, ach_rp_sib_pin = nil, 0
			if not is_ach_relic and o.aug_fit ~= "curse" then
				ach_rp_pin, ach_rp_sib_pin = B.target_relic_part(o.item, counts)
				ach_rp_sib_pin = ach_rp_sib_pin or 0
			end
			local is_ach_part = ach_rp_pin ~= nil
			meta[o] = {
				already_have = already_have, is_banned = is_banned, is_curse_noncore = is_curse_noncore,
				started_craft = started_craft, cap_ok = cap_ok, is_save = is_save,
				ach_keep = (not already_have) and o.aug_fit ~= "curse" and (is_ach_relic or is_ach_part),
				why_pin = (started_craft and "начатый крафт") or (is_save and "копим") or (o.is_core and "кор") or "билд",
			}
			if (not already_have) and (not is_banned) and (not is_curse_noncore) and (missing_n > 0 or is_save)
				and (started_craft or cap_ok or is_save or is_ach_relic or is_ach_part) and ((o.cost or 0) > money or o.pinned) then
				local gain_ok = started_craft or (o.gain == nil) or (o.gain > 0)
				local is_good_part = c_parent ~= nil and c_depth == 1 and (o.mult or 0) >= 0.90 and not B.is_raw_component(o.item)
				local is_good_upg = (o.is_upgrade and owned_real > 0 and (o.mult or 0) >= 0.85) or is_guided_boot
				local is_wanted = started_craft
					or is_ach_relic
					or is_ach_part
					or o.orb == true
					or (gain_ok and (
						(save_it ~= nil and o.item == save_it)
						or (o.is_core and (o.mult or 0) >= 0.88)
						or (c_pair ~= nil and (o.mult or 0) >= 0.85)
						or is_good_part
						or is_good_upg
						or (o.pinned and (o.mult or 0) >= 0.84)
					))
				if is_wanted then
					local pri = (started_craft and 5000 or 0)
						+ (is_ach_relic and 4200 or 0)
						+ (is_ach_part and (ach_rp_sib_pin > 0 and 2700 or 1900) or 0)
						+ (o.is_core and 2900 or 0)
						+ (c_pair and 1800 or 0)
						+ (is_good_upg and 1400 or 0)
						+ (is_guided_boot and 1200 or 0)
						+ (is_good_part and 950 or 0)
						+ ((save_it and o.item == save_it) and 1100 or 0)
						+ ((o.mult or 0) * 500)
					cands[#cands + 1] = {o = o, pri = pri, force = started_craft, offbuild_relic = (is_ach_relic or is_ach_part) and not o.is_core and not started_craft}
				end
			end
		end
	end
	local cand_score = {}
	for _, c in ipairs(cands) do
		local sc = c.pri + (c.o.pinned and 1500 or 0)
		if save_it and c.o.item == save_it then sc = sc + 2600 end
		c.score = sc
		cand_score[c.o] = sc
	end
	table.sort(cands, function(a, b) return (a.score or 0) > (b.score or 0) end)
	local max_pins = 2
	local kept_pins, kept_relic_pins = 0, 0
	local user_pin = {}
	for _, o in ipairs(shop.offers or {}) do
		if o.pinned and o.item and not (B.bot_pins and B.bot_pins[o.item]) and B.count_owned(o.item) == 0 then
			user_pin[o] = true
			kept_pins = kept_pins + 1
		end
	end
	for _, c in ipairs(cands) do
		if user_pin[c.o] then
			want_map[c.o] = true
		elseif kept_pins < max_pins and (not c.offbuild_relic or kept_relic_pins < 1) then
			want_map[c.o] = true
			kept_pins = kept_pins + 1
			if c.offbuild_relic then kept_relic_pins = kept_relic_pins + 1 end
		end
	end
	local pinned_list = {}
	for _, o in ipairs(shop.offers or {}) do
		if o.pinned then
			pinned_list[#pinned_list + 1] = {o = o, score = cand_score[o] or -math.huge}
		end
	end
	table.sort(pinned_list, function(a, b) return a.score < b.score end)
	local excess = #pinned_list - max_pins
	local forced_unpin = {}
	for _, pl in ipairs(pinned_list) do
		if excess <= 0 then break end
		if not want_map[pl.o] and B.bot_pins and B.bot_pins[pl.o.item] then
			forced_unpin[pl.o] = true
			excess = excess - 1
		end
	end

	for _, o in ipairs(shop.offers or {}) do
		local m = meta[o]
		if m and o.item and o.slot ~= nil then
			local want_pin = want_map[o] == true
			local bot_pin = B.bot_pins ~= nil and B.bot_pins[o.item] == true
			local hard_invalid = m.already_have or m.is_banned
			local unpin_why = nil
			if o.pinned and (bot_pin or m.already_have) and not (m.is_save and not m.already_have) then
				if m.already_have then unpin_why = "уже куплен"
				elseif m.is_banned then unpin_why = "в бане"
				elseif m.is_curse_noncore then unpin_why = "проклятье"
				elseif forced_unpin[o] == true then unpin_why = "лимит пинов"
				elseif (not m.cap_ok) and not m.started_craft and not m.ach_keep then unpin_why = "лимит слотов"
				elseif (not want_pin) and (o.mult or 0) < 0.82 and not m.started_craft and not m.ach_keep then unpin_why = "слабый предмет"
				end
			end
			local want_unpin = unpin_why ~= nil
			local pin_k = string.format("slot:%d:%s:1", math.floor(o.slot), o.item)
			if want_unpin and (not hard_invalid) and (buyer.pin_tries[pin_k] or 0) > 0 then
				want_unpin = false
			end
			local pk = string.format("slot:%d:%s:%s", math.floor(o.slot), o.item, want_pin and "1" or "0")
			if (want_pin and not o.pinned) or want_unpin then
				local tries = buyer.pin_tries[pk] or 0
				if tries < 1 then
					buyer.pin_tries[pk] = 1
					local opp = string.format("slot:%d:%s:%s", math.floor(o.slot), o.item, want_pin and "0" or "1")
					buyer.pin_tries[opp] = nil
					if B.send_lock_item(o.slot, o.item, want_pin) then
						o.pinned = want_pin
						shop.next = 0
						buyer.pin_next = t + 0.45
						Log.Write(string.format("[Build] %s %s (слот %d, %s)",
							want_pin and "Закрепили" or "Открепили",
							(o.item or "?"):gsub("^item_", ""), math.floor(o.slot + 1),
							want_pin and m.why_pin or tostring(unpin_why)))
						return true
					end
				end
			end
		end
	end
	local sp = shop.specials
	if sp and sp.aug_pin_panel then
		local emp = st and (st.empty_sockets or 0) or 1
		local want_aug_pin, all_weak_or_curse = false, true
		for _, sc in ipairs(sp.scrolls or {}) do
			if not sc.is_curse and sc.price and sc.price > 0 then
				local strong = sc.top_scroll or (sc.aug and (sc.aug.worth or 0) >= sc.price * 1.05)
				if strong and emp > 0 and sc.price > money then
					want_aug_pin = true
					all_weak_or_curse = false
				elseif strong then
					all_weak_or_curse = false
				end
			end
		end
		local apk = "aug:" .. (want_aug_pin and "1" or "0")
		if (want_aug_pin and not sp.aug_pinned) or (sp.aug_pinned and B.bot_aug_pin and all_weak_or_curse and not want_aug_pin) then
			local tries = buyer.pin_tries[apk] or 0
			if tries < 2 then
				buyer.pin_tries[apk] = tries + 1
				if B.toggle_pin_panel(sp.aug_pin_panel) then
					B.bot_aug_pin = want_aug_pin or nil
					shop.next = 0
					buyer.pin_next = t + 0.45
					Log.Write(string.format("[Build] %s слот примочек", want_aug_pin and "Закреплён" or "Откреплён"))
					return true
				end
			end
		end
	end
	return false
end

function B.pick_partial_craft(money)
	local free_tot = B.free_total_slots()
	if free_tot <= 0 then return nil, nil end
	local cap = B.max_items_cap()
	local cur_cap = B.owned_cap_count(shop.state)
	local crafts = shop.specials and shop.specials.crafts or {}
	if #crafts > 0 and not buyer.craft_disabled then
		for _, cr in ipairs(crafts) do
			local ck = (cr.item or cr.kind or "?") .. ":" .. tostring(cr.slot or cr.index or 0)
			if not buyer.skip[ck] and cr.cost and cr.cost >= 0 and (cur_cap >= cap - 1 or money < cr.cost + 1200) then
				return nil, nil
			end
		end
	end
	local lam = shop.lambda or 0.90
	local final_s = B.is_final_shop and B.is_final_shop() or false
	local st_item = shop.save_target and shop.save_target.kind ~= "craft" and shop.save_target.item or nil
	local st_cost = shop.save_target and shop.save_target.cost or 0
	local active_started, active_next_need = nil, 0
	if not final_s then
		for _, o in ipairs(shop.offers or {}) do
			if o.item and o.parts and B.count_owned(o.item) == 0 then
				local _, or_n, miss_n = B.card_part_counts(o)
				local is_st = (or_n > 0) or (buyer.crafted_items ~= nil and buyer.crafted_items[o.item] == true)
				local is_tgt = st_item ~= nil and o.item == st_item and (o.pinned or o.is_core or B.plan_index(o.item) ~= nil)
				if miss_n > 0 and (is_st or is_tgt) and (not active_started or is_st) then
					local np = B.next_unowned_part(o, nil, nil)
					active_started, active_next_need = o, (np and np.price) or o.cost or 0
				end
			end
		end
	end
	local protect_save = (not final_s) and (
		(active_started ~= nil and (active_next_need <= 0 or money >= active_next_need * 0.45))
		or (st_item ~= nil and st_cost > 0 and money >= st_cost * 0.40
			and (shop.save_target.pinned == true or shop.save_target.is_core == true or B.plan_index(st_item) ~= nil))
	)
	local best_offer, best_part, best_score
	for _, o in ipairs(shop.offers or {}) do
		local k = (o.item or "?") .. ":" .. tostring(o.slot or 0)
		if o.parts and #o.parts >= 2 and o.slot ~= nil and not buyer.skip[k] and not B.excluded(o.item) and B.count_owned(o.item) == 0 then
			local owned_n, owned_real, _, non_rec_miss = B.card_part_counts(o)
			local is_curse_noncore = (o.aug_fit == "curse") and not o.is_core
			local is_save_card = (st_item ~= nil and o.item == st_item) or (active_started ~= nil and o.item == active_started.item)
			if protect_save and not is_save_card and owned_real == 0 and not o.is_core
				and not (o.is_ach_relic and not (shop.save_target and shop.save_target.is_ach_relic)) then
			else
			local full_item_c = B.item_cost(o.item, o.cost or 0)
			local raw_held = 0
			if cur_cap >= cap - 1 and owned_real == 0 and shop.counts then
				for on, cnt in pairs(shop.counts) do
					if cnt > 0 and B.is_cap_item(on) and B.is_raw_component(on) and not (ITEM_DATA[on] and ITEM_DATA[on].boots) then
						raw_held = raw_held + cnt
					end
				end
			end
			local fresh_5_ok = (cur_cap < cap - 1) or (owned_real > 0) or (raw_held == 0 and full_item_c >= 3200 and (o.is_core or is_save_card))
			local allowed_by_cap = ((cur_cap < cap) and fresh_5_ok)
				or (owned_real > 0)
				or (o.is_boots_upgrade and owned_n > 0)
			local worth_craft = allowed_by_cap and (not is_curse_noncore) and (
				(owned_real > 0 and (o.mult or 0) >= 0.82)
				or (cur_cap < cap and o.is_core)
				or (cur_cap < cap - 1 and (o.mult or 0) >= 1.15 and (o.gain or 0) > lam * (o.cost or 0) * 0.95)
				or (cur_cap < cap and is_save_card)
			)
			local need_all = math.max(o.cost or 0, o.parts_sum or 0)
			if worth_craft and non_rec_miss > 0 and need_all > money then
				local slot_ok = (non_rec_miss == 1 and owned_n > 0) or (free_tot >= 2)
				if slot_ok then
					local pt = B.next_unowned_part(o, nil, money)
					if pt and not pt.recipe and (pt.price or 0) > 0 and (pt.price or 0) <= money and not B.excluded(pt.item) and not B.NEVER_BUY[pt.item] then
						local pk = k .. ":p" .. tostring(pt.index)
						if not buyer.skip[pk] then
							local sc = (is_save_card and 2600 or 0)
								+ (o.is_core and 2600 or 0)
								+ (o.pinned and 1200 or 0)
								+ owned_real * 1100 + owned_n * 400
								+ (o.mult or 0) * 800
								+ B.part_priority(pt) * 0.15
								- (need_all - money) * 0.10
							if not best_score or sc > best_score then
								best_offer, best_part, best_score = o, pt, sc
							end
						end
					end
				end
			end
			end
		end
	end
	return best_offer, best_part
end

function B.trident_target(v, tgt)
	tgt = tgt or "item_dc_trident"
	if B.count_owned(tgt) > 0 then return false end
	if B.plan_index(tgt) then return true end
	for _, p in ipairs((ITEM_DATA[tgt] or {}).parts or {}) do
		if p:find("^item_recipe_") and B.count_owned(p) > 0 then return true end
	end
	if buyer.crafted_items and buyer.crafted_items[tgt] then return true end
	for _, o in ipairs(shop.offers or {}) do
		if o.item == tgt and o.pinned then return true end
	end
	return false
end

function B.dual_blocks_trident(name, v)
	if not name then return false end
	for tgt, set in pairs(B.DISASM_FOR) do
		if set[name] and B.trident_target(v, tgt) then
			if not B.DUAL_SWORDS[name] then return not B.part_wanted(name), tgt end
			return not B.plan_index(name), tgt
		end
	end
	return false
end

function B.eats_reserved(name, v)
	if name and B.DUAL_SWORDS[name] and (B.count_owned("item_dc_trident") > 0 or B.count_owned("item_trident") > 0) then return true, "item_dc_trident" end
	if name and (name == "item_yasha" or name == "item_sange" or name == "item_kaya")
		and (B.count_owned("item_dc_trident") > 0 or B.count_owned("item_trident") > 0) then
		for _, o in ipairs({"item_yasha", "item_sange", "item_kaya"}) do
			if o ~= name and B.count_owned(o) > 0 then return true, "item_dc_trident" end
		end
	end
	local d = name and ITEM_DATA[name]
	if not (d and d.parts) then return false end
	for tgt, set in pairs(B.DISASM_FOR) do
		local td = ITEM_DATA[tgt]
		if name ~= tgt and not set[name] and td and td.parts then
			local hit = false
			for _, p in ipairs(td.parts) do
				if p == name then hit = false break end
				if not hit and not p:find("^item_recipe_") then
					for _, q in ipairs(d.parts) do
						if q == p then hit = B.count_owned(p) > 0 break end
					end
				end
			end
			if hit and B.trident_target(v, tgt) then return true, tgt end
		end
	end
	return false
end

function B.slot_aug_worth(slot, nm, v)
	local gview = B.read_grid and B.read_grid(true) or nil
	local best = 0
	for _, cell in ipairs(gview and gview.cells or {}) do
		if cell.slot == slot then
			for _, sock in ipairs(cell.sockets or {}) do
				if not sock.empty then
					best = math.max(best, (augment_worth({ability = sock.ability or "", title = sock.title, rarity = sock.rarity or 1, lines = sock.lines or {}}, nm, hero_profile(v), v)))
				end
			end
		end
	end
	return best
end

function B.finish_cost(tgt, nm)
	local inside = {}
	for _, p in ipairs((ITEM_DATA[nm] or {}).parts or {}) do inside[p] = true end
	local cost = 0
	for _, p in ipairs((ITEM_DATA[tgt] or {}).parts or {}) do
		if not inside[p] and B.count_owned(p) == 0 and (p:find("^item_recipe_") or B.missing_parts(tgt, nm) > 0) then cost = cost + ((ITEM_DATA[p] or {}).c or 0) end
	end
	return cost
end

function B.missing_parts(tgt, nm)
	local inside = {}
	for _, p in ipairs((ITEM_DATA[nm] or {}).parts or {}) do inside[p] = true end
	local hero = Heroes.GetLocal()
	local seen_self = false
	for slot = 0, 8 do
		local it = hero and NPC.GetItemByIndex(hero, slot)
		local on = it and Ability.GetName(it)
		if on == nm and not seen_self then seen_self = true
		elseif on then
			inside[on] = true
			if B.DUAL_SWORDS[on] then
				for _, p in ipairs((ITEM_DATA[on] or {}).parts or {}) do inside[p] = true end
			end
		end
	end
	local n = 0
	for _, p in ipairs((ITEM_DATA[tgt] or {}).parts or {}) do
		if not inside[p] and not p:find("^item_recipe_") then n = n + 1 end
	end
	return n
end

function B.recipe_owned(tgt)
	for _, p in ipairs((ITEM_DATA[tgt] or {}).parts or {}) do
		if p:find("^item_recipe_") and B.count_owned(p) == 0 then return false end
	end
	return true
end

function B.disassemble_duals_for_trident(t)
	local hero = Heroes.GetLocal()
	local player = Players and Players.GetLocal and Players.GetLocal() or nil
	if not (hero and player and Entity.IsAlive(hero)) then return false end
	local free = B.free_total_slots()
	local v = shop.view or B.stats_view()
	buyer.disasm = buyer.disasm or {}
	for slot = 0, 8 do
		local it = NPC.GetItemByIndex(hero, slot)
		local nm = it and Ability.GetName(it)
		local blk, tgt = B.dual_blocks_trident(nm, v)
		local need = blk and B.DISASM_FOR[tgt][nm]
		local why = blk and (need == true or B.count_owned(need) == 0) and (B.missing_parts(tgt, nm) > 0 and "missing part" or free < 1 and "no free slot"
			or gold() - (ui.max_lives:Get() and not buyer.skip["life:0"] and shop.specials and shop.specials.life and shop.specials.life.price or 0) < B.finish_cost(tgt, nm) and "gold"
			or not (B.missing_parts(tgt, nm) == 0 and B.recipe_owned(tgt)) and B.slot_aug_worth(slot, nm, v) > 300 and "socket worth" or "ok")
		if why and why ~= "ok" then
			buyer.disasm_note = buyer.disasm_note or {}
			if t >= (buyer.disasm_note[nm .. why] or 0) then
				buyer.disasm_note[nm .. why] = t + 30
				Log.Write("[Build] shop: keep " .. nm .. " for " .. tgt .. ": " .. why)
			end
		end
		if why == "ok" then
			local ok_d, can_d = pcall(Item.IsDisassemblable, it)
			local key = Entity.GetIndex(it)
			local rec = buyer.disasm[key] or {at = 0, n = 0}
			buyer.disasm[key] = rec
			if not (ok_d and can_d == false) and rec.n < 3 and t >= rec.at then
				rec.at, rec.n = t + 2.0, rec.n + 1
				local issuer = Enum.PlayerOrderIssuer and Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY or 3
				if pcall(Player.PrepareUnitOrders, player, Enum.UnitOrder.DOTA_UNIT_ORDER_DISASSEMBLE_ITEM, nil, Vector(0, 0, 0), it, issuer, hero, false, false, false, true, "dc_build") then
					Log.Write("[Build] shop: disassemble " .. nm .. " for " .. (tgt:gsub("^item_", ""):gsub("^dc_", "")))
					return true
				end
			end
		end
	end
	return false
end

function B.unlock_reserved_parts(t, only)
	local hero = Heroes.GetLocal()
	local player = Players and Players.GetLocal and Players.GetLocal() or nil
	if not (hero and player and Entity.IsAlive(hero)) then return false end
	local inv, have = {}, {}
	for slot = 0, 14 do
		local it = NPC.GetItemByIndex(hero, slot)
		local nm = it and Ability.GetName(it)
		if nm then
			inv[#inv + 1] = {it, nm}
			have[nm] = true
		end
	end
	buyer.unlock = buyer.unlock or {}
	local found = false
	for tgt in pairs(only and {[only] = true} or B.DISASM_FOR) do
		local td = ITEM_DATA[tgt]
		if td and td.parts and (not only or only == tgt) and not have[tgt] then
			local rk = (tgt:gsub("^item_", ""):gsub("^dc_", ""))
			local full, part = true, {}
			for _, p in ipairs(td.parts) do
				if p:find("^item_recipe_") then
					local rec = have[p] == true
					for nm in pairs(have) do
						if not rec and nm:find("^item_recipe_") and nm:sub(-#rk) == rk then rec = true end
					end
					full = full and rec
				else
					part[p] = true
					full = full and have[p] == true
				end
			end
			if full then
				for _, e in ipairs(inv) do
					local it, nm = e[1], e[2]
					local ok_l, lk = pcall(Item.IsCombineLocked, it)
					if part[nm] and ok_l and lk then
						found = true
						local key = Entity.GetIndex(it)
						local rec = buyer.unlock[key] or {at = 0, n = 0}
						buyer.unlock[key] = rec
						if rec.n < 4 and t >= rec.at then
							rec.at, rec.n = t + 1.0, rec.n + 1
							local issuer = Enum.PlayerOrderIssuer and Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY or 3
							local ord = Enum.UnitOrder.DOTA_UNIT_ORDER_SET_ITEM_COMBINE_LOCK or 32
							local sent = false
							local hud = rec.n > 2 and Panorama.GetPanelByName("DotaHud", false)
							if hud and hud:IsValid() then
								local ok_r, r = pcall(Engine.RunScript, string.format("try{Game.PrepareUnitOrders({OrderType:%d,AbilityIndex:%d,TargetIndex:0,UnitIndex:%d,OrderIssuer:%d,Queue:false,ShowEffects:false});}catch(e){$.Msg('dc unlock: '+e)}", math.floor(ord), math.floor(key), math.floor(Entity.GetIndex(hero)), math.floor(issuer)), hud)
								sent = ok_r and r ~= false
							else
								sent = pcall(Player.PrepareUnitOrders, player, ord, nil, Vector(0, 0, 0), it, issuer, hero, false, false, false, true, "dc_build")
							end
							if sent then
								Log.Write("[Build] shop: unlock combine " .. nm .. " for " .. tgt)
							else
								Log.Write("[Build] shop: unlock combine FAILED " .. nm .. " for " .. tgt)
							end
						end
					end
				end
			end
		end
	end
	return found
end

function B.sale_present(hero, job)
	if not Entity.IsAlive(hero) then return true end
	for slot = 0, 16 do
		local it = NPC.GetItemByIndex(hero, slot)
		if it and (it == job.item or Entity.GetIndex(it) == job.idx) then return true end
	end
	return false
end

function B.settle_swap(t)
	local job = buyer.sale
	if not job then return false end
	if t < job.poll then return true end
	local hero = Heroes.GetLocal()
	if hero ~= job.hero or job.visit ~= buyer.visit then
		buyer.sale, buyer.sale_blocked = nil, true
		return false
	end
	job.poll = t + 0.10
	local ok, present = pcall(B.sale_present, hero, job)
	if not ok or present then
		job.absent = nil
	elseif not job.absent then
		job.absent = t
	elseif t - job.absent >= 0.075 and (job.event or t - job.started >= 0.35) then
		buyer.sale = nil
		buyer.swaps = (buyer.swaps or 0) + 1
		buyer.next_swap_t = t + 3.0
		buyer.skip[job.card] = nil
		buyer.plan_logged = false
		shop.next = 0
		Log.Write("[Build] Продажа подтверждена: " .. tostring(job.nm))
		return false
	end
	if t - job.started < 1.6 then return true end
	buyer.sale, buyer.sale_blocked = nil, true
	buyer.plan_logged = false
	shop.next = 0
	Log.Write("[Build] Продажа не подтверждена: " .. tostring(job.nm) .. " — замены в этой лавке выключены")
	return false
end

function B.try_swap_weak_slot(money, final_s, t)
	if buyer.sale or buyer.sale_blocked then return false end
	local min_gold = final_s and 4500 or 6500
	if (money or 0) < min_gold then return false end
	if (buyer.swaps or 0) >= 2 or t < (buyer.next_swap_t or 0) then return false end
	local st = shop.state
	local cap = B.max_items_cap()
	if not st or B.owned_cap_count(st) < cap then return false end
	for _, cr in ipairs((shop.specials and shop.specials.crafts) or {}) do
		local ck = (cr.item or cr.kind or "?") .. ":" .. tostring(cr.slot or cr.index or 0)
			if not buyer.skip[ck] and cr.cost and cr.cost >= 0 and money >= cr.cost and not buyer.craft_disabled then
			return false
		end
	end
	local hero = Heroes.GetLocal()
	local player = Players and Players.GetLocal and Players.GetLocal() or nil
	if not (hero and player and Entity.IsAlive(hero)) then return false end

	local best_card, best_cs = nil, -math.huge
	local free_now = B.free_total_slots()
	for _, o in ipairs(shop.offers or {}) do
		local k = (o.item or "?") .. ":" .. tostring(o.slot or 0)
		if o.item and o.parts and o.slot ~= nil and not buyer.skip[k]
			and not B.NEVER_BUY[o.item] and not B.excluded(o.item) and not B.EARLY_JUNK[o.item]
			and not (B.REMOVED_742 and B.REMOVED_742[o.item])
			and B.count_owned(o.item) == 0 then
			local od = ITEM_DATA[o.item]
			local is_dup_boot = od and od.boots == true and B.owned_boot_branch(shop.counts) ~= nil
			local need_g = math.max(o.cost or 0, o.parts_sum or 0)
			local full_c = B.item_cost(o.item, need_g)
			local mult = o.mult or 0
			local curse_bad = (o.aug_fit == "curse") and not o.is_core
			if (not is_dup_boot) and (not curse_bad) and full_c >= 3800 and need_g > 0 and money >= need_g
				and mult >= 1.05 and B.all_parts_buyable(o) then
				local _, _, _, non_rec_miss = B.card_part_counts(o)
				local req_slots = math.max(1, non_rec_miss or 1)
				if (free_now + 1) >= req_slots then
					local sc = full_c * mult + (o.is_core and 1800 or 0)
					if sc > best_cs then best_card, best_cs = o, sc end
				end
			end
		end
	end
	if not best_card then return false end
	local new_c = B.item_cost(best_card.item, best_card.cost or 0)

	local filled_by_slot = {}
	local gview = B.read_grid and B.read_grid(true) or nil
	if not (gview and gview.cells) then return false end
	if gview and gview.cells then
		for _, cell in ipairs(gview.cells) do
			if cell.slot ~= nil then
				local f = 0
				for _, sock in ipairs(cell.sockets or {}) do
					if not sock.empty then f = f + (((B.orb_on() and B.orb_affix(sock)) or (sock.rarity or 1) >= 3) and 9 or 1) end
				end
				filled_by_slot[cell.slot] = f
			end
		end
	end

	local boot_br = B.owned_boot_branch(shop.counts)
	local victim, victim_nm, victim_c, victim_pri = nil, nil, 0, -math.huge
	for slot = 0, 8 do
		local it = NPC.GetItemByIndex(hero, slot)
		if it then
			local nm = Ability.GetName(it)
			if nm and B.is_cap_item(nm, it) then
				local d = ITEM_DATA[nm]
				local is_boot = d and d.boots == true
				local ok_c, ic = pcall(Item.GetCost, it)
				local oc = B.item_cost(nm, (ok_c and tonumber(ic)) or 1500)
				local used_by_card = B.is_part_of and B.is_part_of(nm, best_card.item, 1)
				local filled = filled_by_slot[slot] or 0
				if (not is_boot) and (not used_by_card) and oc < 2400 and filled <= 1 then
					local wrong_boot = B.is_wrong_boot_sibling(nm, boot_br, shop.counts)
					local dup_base = B.has_finished_parent_of(nm, shop.counts) ~= nil
					local is_raw = B.is_raw_component(nm)
					local is_junk = B.EARLY_JUNK[nm] == true
					local pri = nil
					if (wrong_boot or dup_base) and new_c >= 3800 then
						pri = 5000 - filled * 800 - oc
					elseif (is_raw or is_junk) and oc <= 1500 and filled == 0 then
						pri = 4200 - oc
					elseif (is_raw or is_junk) and oc <= 1400 and filled == 1 and money >= 9000 and new_c >= oc + 3000 then
						pri = 3000 - oc
					elseif filled == 0 and oc <= 1950 and (best_card.mult or 0) >= 1.15 and new_c >= 4400
						and ((final_s and money >= 7500) or money >= 11000) then
						pri = 2200 - oc
					end
					if pri and pri > victim_pri then
						victim, victim_nm, victim_c, victim_pri = it, nm, oc, pri
					end
				end
			end
		end
	end
	if not victim then return false end

	if not best_card.pinned and ui.auto_pin and ui.auto_pin:Get() then
		local ok_pin, pinned = pcall(B.send_lock_item, best_card.slot, best_card.item, true)
		if not (ok_pin and pinned) then return false end
		best_card.pinned = true
	end
	local sell_ord = Enum.UnitOrder and Enum.UnitOrder.DOTA_UNIT_ORDER_SELL_ITEM or 17
	local issuer = Enum.PlayerOrderIssuer and Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY or 3
	buyer.sale = {item = victim, idx = Entity.GetIndex(victim), hero = hero, visit = buyer.visit, started = t, poll = t + 0.12,
		card = (best_card.item or "?") .. ":" .. tostring(best_card.slot or 0), nm = victim_nm}
	local ok_sell, accepted = pcall(Player.PrepareUnitOrders, player, sell_ord, nil, Vector(0, 0, 0), victim, issuer, hero, false, false, false, true, "dc_build")
	if ok_sell and accepted ~= false then
		Log.Write(string.format("[Build] Замена слабого слота: продаём %s (%dg) ради %s (%dg, gold=%d)",
			victim_nm:gsub("^item_", ""), math.floor(victim_c),
			best_card.item:gsub("^item_", ""), math.floor(new_c), math.floor(money)))
		return true
	end
	buyer.sale = nil
	buyer.next_swap_t = t + 1.0
	return false
end

function build.OnUnitInventoryUpdated(unit)
	if not unit or unit ~= Heroes.GetLocal() then return end
	if buyer.sale and buyer.sale.hero == unit then buyer.sale.event = true end
	if dialog and dialog.npc == SHOPKEEPER then shop.next = math.min(shop.next or 0, os.clock() + 0.12) end
end

function B.underbuilt(money)
	local st = shop.state
	return money >= 3500 and st ~= nil and (st.free or 0) >= 2 and B.owned_cap_count(st) < B.max_items_cap()
end

function B.free_search_ok(sp, st, can_socket)
	local open = false
	for _, o in ipairs(shop.offers or {}) do
		if not o.item then return false end
		if not o.pinned then
			open = true
			if not B.NEVER_BUY[o.item] and B.count_owned(o.item) == 0 and o.aug_fit ~= "curse"
				and (o.is_core or o.is_ach_relic or o.is_ach_relic_part or (o.mult or 0) >= 1
				or (buyer.crafted_items and buyer.crafted_items[o.item])
				or B.path_step(shop.view, o.item) or B.plan_index(o.item)) then
				return false
			end
		end
	end
	if sp and not sp.aug_pinned and can_socket then
		for _, sc in ipairs(sp.scrolls or {}) do
			if not sc.is_curse and sc.top_scroll then return false end
		end
	end
	return open
end

function B.search_before_purchase(p, money)
	if not (p and ui.free_search and ui.free_search:Get() and ui.auto_reroll and ui.auto_reroll:Get()) then return false end
	local sp = shop.specials
	if not (sp and sp.reroll_ready and sp.reroll == 0 and sp.reroll_panel and sp.reroll_panel:IsValid()) then return false end
	if buyer.reroll_blocked or shop.save_target or (buyer.free_rerolls or 0) >= 6 or B.is_final_shop() or not B.underbuilt(money) then return false end
	if not p.item or (p.kind ~= nil and p.kind ~= "offer") or (p.cost or 0) < money * 0.60 or not B.is_cap_item(p.item)
		or p.pinned or p.is_core or p.is_upgrade or p.is_ach_relic or p.is_ach_relic_part or TOOL_GOLD[p.item]
		or (ITEM_DATA[p.item] or {}).boots or B.path_step(shop.view, p.item) or B.plan_index(p.item)
		or (buyer.crafted_items and buyer.crafted_items[p.item]) then return false end
	for _, o in ipairs(shop.picked or {}) do
		if o.item and (o.is_core or B.path_step(shop.view, o.item) or B.plan_index(o.item)) then return false end
	end
	return true
end

function B.can_reroll(money, life, want_max_life)
	if not (ui.auto_reroll and ui.auto_reroll:Get()) then return false, nil end
	if buyer.reroll_blocked then return false, nil end
	local final_s = B.is_final_shop()
	local counts = shop.counts or {}
	for _, o in ipairs(shop.offers or {}) do
		if o.pinned and o.item and o.parts and o.slot ~= nil and not B.NEVER_BUY[o.item] then
			local k = (o.item or "?") .. ":" .. tostring(o.slot or 0)
			if not buyer.skip[k] and B.count_owned(o.item) == 0 then
				local need_g = math.max(o.cost or 0, o.parts_sum or 0)
				local owned_all = math.max(B.card_part_counts(o), B.effective_owned_parts(o, counts))
				local has_pair = B.owned_pair_upgrade(o.item, counts, shop.view) ~= nil
				if need_g > 0 and money >= need_g and ((o.mult or 0) >= 0.80 or o.is_ach_relic or o.is_ach_relic_part)
					and B.cap_allows(o.item, owned_all, shop.state, o.is_core, o.cost, has_pair, true, shop.view, o.orb)
					and B.all_parts_buyable(o) and B.slots_can_fit(o) then
					return false, nil
				end
			end
		end
	end
	if not final_s and shop.save_target and shop.save_target.kind ~= "craft" and not shop.save_target.pinned then
		return false, nil
	end
	local sp = shop.specials
	if not (sp and sp.reroll_ready and sp.reroll ~= nil and sp.reroll_panel and sp.reroll_panel:IsValid()) then
		return false, nil
	end
	local cost = sp.reroll
	if cost ~= 0 and ((ui.no_paid_reroll and ui.no_paid_reroll:Get()) or (ui.free_search and ui.free_search:Get())) then return false, nil end
	if cost > 0 and B.current_round() <= 0 then return false, nil end
	if cost < 0 or cost > money then return false, nil end
	local st = shop.state
	local cap_n = B.owned_cap_count(st)
	local phase = B.build_phase(st, shop.view)
	local paid = buyer.rerolls or 0
	local has_open_sockets = st and (st.empty_sockets or 0) > 0 and (final_s or not (B.sockets_full_sig and B.sockets_full_sig == B.inv_signature()))
	local pinned_offers, unpinned_offers = 0, 0
	for _, o in ipairs(shop.offers or {}) do
		if o.item then
			if o.pinned then pinned_offers = pinned_offers + 1 else unpinned_offers = unpinned_offers + 1 end
		end
	end
	local aug_pinned = sp.aug_pinned == true
	if cost == 0 then
		if (buyer.free_rerolls or 0) >= 6 then return false, nil end
		if ui.free_search and ui.free_search:Get() then
			if B.free_search_ok(sp, st, has_open_sockets) then return true, 0 end
			return false, nil
		end
		if unpinned_offers == 0 and (aug_pinned or not has_open_sockets) then return false, nil end
		local any_buyable_now = false
		for _, o in ipairs(shop.offers or {}) do
			if o.item and not o.pinned then
				local need = math.max(o.cost or 0, o.parts_sum or 0)
				if need > 0 and money >= need then any_buyable_now = true break end
			end
		end
		local aug_use = has_open_sockets and not aug_pinned
		if not any_buyable_now and not aug_use then return false, nil end
		if pinned_offers >= 2 and unpinned_offers <= 1 and not aug_use then return false, nil end
		return true, 0
	end
	if final_s and has_open_sockets and not aug_pinned then
		local loose_n = 0
		for nm, c in pairs(st.counts or {}) do
			if type(nm) == "string" and nm:find("^item_dark_carnival_affix_") then loose_n = loose_n + (tonumber(c) or 0) end
		end
		if (st.empty_sockets or 0) > loose_n and paid < 25 and cost <= money then
			Log.Write(string.format("[Build] Финал: реролл ради примочек (пустых сокетов %d, свитков на руках %d, реролл за %d, золото %d, рероллов %d)",
				math.floor(st.empty_sockets or 0), math.floor(loose_n), math.floor(cost), math.floor(money), math.floor(paid)))
			return true, cost
		end
	end
	if (not final_s and (money < 1200 or (money - cost) < 750))
		or (final_s and (money < 1000 or (money - cost) < 600)) then
		return false, nil
	end
	if unpinned_offers == 0 then
		if not (has_open_sockets and not aug_pinned and money >= (final_s and 1800 or 3200)) then
			return false, nil
		end
	elseif pinned_offers >= 2 and unpinned_offers <= 1 then
		local hunting_scroll = phase == "affixes" and has_open_sockets and not aug_pinned and money >= 2600
		local rich_single = (final_s and money >= 2600) or (money >= 5500 and (money - cost) >= 3200)
		if not hunting_scroll and not rich_single then
			return false, nil
		end
	end
	if not final_s then
		for _, cr in ipairs(sp.crafts or {}) do
			if cr.cost and cr.cost > 0 and money < cr.cost + 900 then
				return false, nil
			end
		end
		if shop.save_target and shop.save_target.cost and (shop.save_target.cost - money) <= 850 then
			return false, nil
		end
		local last_life = want_max_life and life and not life.unknown and (life.total or 0) > 0 and (life.filled or 0) <= 1
		if last_life and life.price and money < life.price
			and money >= life.price * 0.72 and (life.price - money) <= 1100 then
			return false, nil
		end
	end
	if final_s then
		local max_f = money >= 6000 and 12 or 6
		local max_fc = money >= 6000 and 2000 or 1200
		if money >= 1200 and paid < max_f and cost <= math.min(max_fc, money * 0.24) and (money - cost) >= 700 then
			return true, cost
		end
		return false, nil
	end
	if phase == "affixes" and has_open_sockets then
		local max_ap = money >= 9000 and 8 or 4
		if money >= 1600 and paid < max_ap and cost <= math.min(900, money * 0.16) and (money - cost) >= 900 then
			return true, cost
		end
		if money < 2400 then return false, nil end
	elseif cap_n >= B.max_items_cap() and money < 2400 then
		return false, nil
	end
	if st and (st.free or 0) <= 0 and (st.bp_free or 0) <= 0 and phase ~= "affixes" and money < 4200 then
		return false, nil
	end
	local all_weak = unpinned_offers >= 2
	for _, o in ipairs(shop.offers or {}) do
		if not o.pinned and (o.is_core or (o.mult or 0) >= 0.96) and o.aug_fit ~= "curse" then
			all_weak = false
			break
		end
	end
	if money >= 18000 then
		if paid < 12 and cost <= math.min(2400, money * 0.12) and (money - cost) >= 6500 then return true, cost end
	elseif money >= 11000 then
		if paid < 8 and cost <= math.min(1600, money * 0.14) and (money - cost) >= 4800 then return true, cost end
	elseif money >= 7000 then
		if paid < 6 and cost <= math.min(1200, money * 0.16) and (money - cost) >= 3400 then return true, cost end
	elseif money >= 4500 then
		if paid < 4 and cost <= math.min(800, money * 0.14) and (money - cost) >= 2600 then return true, cost end
	elseif money >= 2800 then
		if paid < 3 and cost <= math.min(phase == "upgrade" and 650 or 500, money * (phase == "upgrade" and 0.16 or 0.13)) and (money - cost) >= 1700 then return true, cost end
	elseif money >= 1400 and unpinned_offers >= 2 and (all_weak or (st and (st.real_items or 0) <= 2)) then
		local max_p = all_weak and 2 or 1
		if paid < max_p and cost <= math.min(220, money * 0.12) and (money - cost) >= 1000 then return true, cost end
	end
	return false, nil
end

function B.trigger_reroll(way)
	local panel = shop.specials and shop.specials.reroll_panel
	if not (panel and panel:IsValid()) then
		panel = Panorama.GetPanelByName("DotaHud", false)
	end
	if not (panel and panel:IsValid()) then return false end
	local js = (way == 2) and B.REROLL_JS_2 or B.REROLL_JS_1
	return B.run_shop_script(js, panel)
end

B.CLICK_SOCKET_JS = [[
try {
  var p = $.GetContextPanel();
  if (p && p.IsValid && p.IsValid() && p.visible !== false) {
    var target = p;
    var pt = p.paneltype || '';
    if (pt !== 'Button' && pt !== 'TextButton' && p.GetChildCount) {
      var n = p.GetChildCount();
      for (var i = 0; i < n; i++) {
        var ch = p.GetChild(i);
        if (ch && ch.visible !== false && (ch.paneltype === 'Button' || ch.paneltype === 'TextButton')) {
          target = ch; break;
        }
      }
    }
    $.DispatchEvent('Activated', target, 'mouse');
  }
} catch (e) {}
]]

B.CLICK_CELL_JS = [[
try {
  var p = $.GetContextPanel();
  for (var c = p ? p.GetParent() : null, d = 0; c && d < 6; c = c.GetParent(), d++) {
    if (!c.IsValid() || c.visible === false || c.enabled === false || c.BHasClass('EmptySlot')) break;
    if (c.BHasClass('InventoryCell') || c.BHasClass('AutoSocketTarget')) {
      if (c.BHasClass('AutoSocketTarget') && !c.BHasClass('InvalidTarget')) $.DispatchEvent('Activated', c, 'mouse');
      break;
    }
  }
} catch (e) {}
]]

B.CLOSE_GRID_JS = [[
try {
  var grid = $.GetContextPanel();
  if (grid && grid.IsValid && grid.IsValid()) {
    var closed = false;
    var ids = ['CloseButton', 'CancelButton', 'ExitButton', 'DismissButton', 'Close'];
    for (var i = 0; i < ids.length; i++) {
      var b = grid.FindChildTraverse ? grid.FindChildTraverse(ids[i]) : null;
      if (b && b.IsValid && b.IsValid() && b.visible !== false && b.enabled !== false) {
        $.DispatchEvent('Activated', b, 'mouse');
        closed = true;
        break;
      }
    }
    if (!closed) {
      var gp = grid.GetParent ? grid.GetParent() : null;
      var searchRoot = gp || grid;
      var gr = grid.GetPositionWithinWindow ? grid.GetPositionWithinWindow() : {x: 0, y: 0};
      var gw = grid.actuallayoutwidth || 0;
      var bestBtn = null, bestScore = -1e9;
      var walk = function(p, d) {
        if (!p || d > 4 || p.visible === false) return;
        var pid = (p.id || '').toLowerCase();
        var pt = p.paneltype || '';
        if (pid === 'inventorygrid') return;
        if ((pt === 'Button' || pt === 'TextButton') || pid.indexOf('close') !== -1 || pid.indexOf('cancel') !== -1) {
          var pw = p.actuallayoutwidth || 0, ph = p.actuallayoutheight || 0;
          if (pw >= 16 && pw <= 88 && ph >= 16 && ph <= 88 && p.enabled !== false) {
            var pos = p.GetPositionWithinWindow ? p.GetPositionWithinWindow() : {x: 0, y: 0};
            var isClose = (pid.indexOf('close') !== -1 || pid.indexOf('cancel') !== -1) ? 5000 : 0;
            var sc = isClose + (pos.x - gr.x) - (pos.y - gr.y) * 2;
            if (isClose > 0 || (gw > 200 && pos.x >= gr.x + gw * 0.72 && pos.y <= gr.y + 120)) {
              if (sc > bestScore) { bestScore = sc; bestBtn = p; }
            }
          }
        }
        var n = p.GetChildCount ? p.GetChildCount() : 0;
        for (var i = 0; i < n; i++) walk(p.GetChild(i), d + 1);
      };
      walk(grid, 0);
      if (!bestBtn && searchRoot !== grid) walk(searchRoot, 0);
      if (bestBtn) {
        $.DispatchEvent('Activated', bestBtn, 'mouse');
        closed = true;
      }
    }
    if (!closed) {
      try { $.DispatchEvent('Cancel', grid); } catch (e2) {}
      try { $.DispatchEvent('UIPopupButtonClicked', grid); } catch (e3) {}
    }
  }
} catch (e) {}
]]

B.HIDE_GRID_JS = [[
try {
  var grid = $.GetContextPanel();
  if (grid && grid.IsValid && grid.IsValid() && grid.BHasClass && grid.BHasClass('ShowGrid')) {
    grid.RemoveClass('ShowGrid');
  }
} catch (e) {}
]]

B.OPEN_LOOSE_AUG_JS = [[
(function() {
  var hud = $.GetContextPanel(), idx = __DC_IDX__;
  try {
    function has(p, c) { return p && p.BHasClass && p.BHasClass(c); }
    function visible(p) {
      for (var q = p; q && q !== hud; q = q.GetParent()) {
        if (!q.IsValid() || q.visible === false || q.actualopacity <= 0.05 ||
            has(q,'EmptyStash') || has(q,'NoStash') || has(q,'EmptyAugment') ||
            has(q,'Hidden') || has(q,'Collapsed') || has(q,'IsTool') ||
            has(q,'Eldritch') || has(q,'Empty') || has(q,'ShopPanel') ||
            q.id === 'InventoryAugmentGrid' || q.id === 'NPCDialogPanel') return false;
      }
      return p.enabled !== false && p.actuallayoutwidth !== 0 && p.actuallayoutheight !== 0;
    }
    function children(root, cls) {
      return root.FindChildrenWithClassTraverse ? root.FindChildrenWithClassTraverse(cls) : [];
    }
    function add(p) {
      if (p && visible(p) && !children(p,'Eldritch').length && !children(p,'EmptyAugment').length &&
          !children(p,'IsTool').length && list.indexOf(p) < 0) list.push(p);
    }
    var list = [];
    children(hud,'StashEntry').forEach(function(p) {
      if (has(p,'IsAugment')) add(p);
    });
    if (!list.length) {
      children(hud,'AugmentStashPile').forEach(function(pile) {
        children(pile,'StashPileImage').forEach(add);
      });
    }
    if (!list.length) {
      ['LooseAugment','PendingAugment','FreeAugment','UnassignedAugment','HeldAugment','AugmentPickup'].forEach(function(id) {
        add(hud.FindChildTraverse(id));
        children(hud,id).forEach(add);
      });
    }
    if (!list.length) return;
    $.DispatchEvent('Activated', list[idx % list.length], 'mouse');
  } catch (e) {}
})();
]]

function B.loose_aug_js(idx)
	return (B.OPEN_LOOSE_AUG_JS:gsub("__DC_IDX__", tostring(math.floor(idx or 0)), 1))
end

function B.open_loose_ui(key, t)
	B.loose_open_tries = B.loose_open_tries or {}
	local n = B.loose_open_tries[key] or 0
	if n >= 3 then return false end
	if t < (B.loose_ui_next or 0) then return true end
	local ok_h, hud = pcall(Panorama.GetPanelByName, "DotaHud", false)
	if not (ok_h and hud) then return false end
	B.loose_open_tries[key] = n + 1
	B.loose_ui_next = t + 2.5
	pcall(Engine.RunScript, B.loose_aug_js(n), hud)
	Log.Write(string.format("[Build] Opening loose affix UI (%d/3) for %s", n + 1, tostring(key)))
	return true
end

function B.schedule_close_grid(t, delay)
	B.close_grid_plan = {at = (t or os.clock()) + (delay or 0.35), tries = 0}
end

function B.close_socket_grid(force_hide)
	local grid = find("InventoryAugmentGrid")
	if not grid then return false end
	local ok_v, val = pcall(grid.IsValid, grid)
	if not (ok_v and val) then return false end
	if not grid_open() then return true end
	if shop_open() then
		pcall(Engine.RunScript, B.HIDE_GRID_JS, grid)
	else
		pcall(Engine.RunScript, B.CLOSE_GRID_JS, grid)
		if force_hide then
			pcall(Engine.RunScript, B.HIDE_GRID_JS, grid)
		end
	end
	sockets.next = 0
	B._inv_grid_c = nil
	return true
end

function B.tick_close_grid()
	local plan = B.close_grid_plan
	if not plan then return end
	local t = os.clock()
	if not grid_open() then
		B.close_grid_plan = nil
		sockets.view = nil
		return
	end
	if t < plan.at then return end
	plan.tries = (plan.tries or 0) + 1
	B.close_socket_grid(plan.tries >= 3)
	if plan.tries >= 4 then
		B.close_grid_plan = nil
	else
		plan.at = t + 0.45
	end
end

function B.affix_name(aug)
	if not aug then return nil end
	local name = item_by_title(aug.title)
	if not name and aug.ability then
		if aug.ability:find("^item_dark_carnival_affix_[%w_]+$") then return aug.ability end
		name = "item_dark_carnival_affix_" .. aug.ability:gsub("^item_dark_carnival_affix_", "")
	end
	if name and name:find("^item_dark_carnival_affix_") and ITEM_IDS[name] then return name end
end

function B.same_augment(a, b)
	if not a or not b or (a.rarity and b.rarity and a.rarity ~= b.rarity) then return false end
	local lines = table.concat(a.lines or {}, "\n")
	local other = table.concat(b.lines or {}, "\n")
	if lines:find("%S") and other:find("%S") and lines ~= other then return false end
	local an, bn = B.affix_name(a), B.affix_name(b)
	if an and bn then return an == bn end
	if a.title and b.title and a.title:find("%S") then
		return a.title == b.title and a.ability ~= nil and a.ability == b.ability
	end
	if not a.ability or a.ability == "" or a.ability ~= b.ability then return false end
	return lines:find("%S") ~= nil and lines == other
end

function B.local_scroll(hero, aug, before)
	local name = B.affix_name(aug)
	if not hero or not (name or before) then return nil end
	local found
	for slot = 0, 8 do
		local it = NPC.GetItemByIndex(hero, slot)
		local nm = it and Ability.GetName(it)
		if nm and (nm == name or (not name and nm:find("^item_dark_carnival_affix_"))) and not (before and before[Entity.GetIndex(it)]) then
			if found and not name then return nil end
			found = found or it
		end
	end
	return found
end

function B.live_affix(idx, expected, name)
	local ent = Entity.Get(idx)
	if not ent or ent ~= expected or not Entities.Contains(ent) then return nil end
	local actual = Ability.GetName(ent)
	if actual and (actual == name or (not name and actual:find("^item_dark_carnival_affix_"))) then return ent end
end

function B.prune_socket_queue(hero, idx, affix)
	local queue = B.loose_queue or {}
	local slotted = {}
	if affix then
		slotted[idx] = affix
	elseif #queue > 0 and B.seen_affixes then
		local equipped, checked = {}, {}
		for slot = 0, 5 do
			local item = NPC.GetItemByIndex(hero, slot)
			if item and Entities.Contains(item) then equipped[item] = true end
		end
		for _, queued in ipairs(queue) do
			if not checked[queued] then
				checked[queued] = true
				local ent = B.live_affix(queued, B.seen_affixes[queued])
				if ent and equipped[Entity.GetOwner(ent)] then slotted[queued] = ent end
			end
		end
	end
	if not next(slotted) then return end
	B.slotted_affixes = B.slotted_affixes or {}
	for key, ent in pairs(slotted) do B.slotted_affixes[key] = ent end
	for i = #queue, 1, -1 do
		if slotted[queue[i]] then table.remove(queue, i) end
	end
end

function B.check_socket_moves(t)
	local move = B.socket_move
	if not move or t < (B.socket_check_at or 0) then return end
	B.socket_check_at = t + 0.25
	local expired = t >= move.until_t
	local hero = Heroes.GetLocal()
	local item_ok = move.item ~= nil and Entities.Contains(move.item)
	local affix = move.idx and B.live_affix(move.idx, move.affix, move.name)
	local view, filled, in_inv
	if item_ok and hero then
		local ok, grid = pcall(read_grid, true)
		view = ok and grid or nil
		for _, cell in ipairs(view and view.cells or {}) do
			if NPC.GetItemByIndex(hero, cell.slot) == move.item then
				for _, sock in ipairs(cell.sockets or {}) do
					if sock.index == move.index then
						filled = sock.empty == false and (move.idx ~= nil or B.same_augment(move.aug, sock))
						move.seen_empty = sock.empty == true and t or nil
						break
					end
				end
				break
			end
		end
	end
	if affix and hero then
		in_inv = false
		for slot = 0, 14 do
			if NPC.GetItemByIndex(hero, slot) == affix then in_inv = true break end
		end
	end
	if not filled and not in_inv and (B.tool_revision or 0) ~= (move.rev0 or 0) then
		local emp = B.grid_empty_sockets(view)
		filled = emp >= 0 and emp < (move.emp0 or -1)
		move.elsewhere = filled and move.seen_empty == t and t or nil
	end
	local state
	if not item_ok then
		state = "lost"
	elseif move.idx then
		if affix and Entity.GetOwner(affix) == move.item then
			state = "landed"
		elseif hero and not in_inv then
			if filled then state = "landed" elseif expired then state = move.inv and "left" or "missed" end
		end
	elseif filled then
		state = "landed"
	end
	if not state and not expired then return end
	B.socket_move = nil
	B._inv_grid_c = nil
	if buyer.socket == move.job then buyer.socket = nil end
	if move.idx then
		Log.Write(string.format("[Build] Loose affix sockets: before %d, after %d, result %s",
			math.floor(move.emp0 or -1), math.floor(B.grid_empty_sockets(view)), tostring(state or "expired")))
	end
	local function requeue(idx)
		B.loose_queue = B.loose_queue or {}
		for _, q in ipairs(B.loose_queue) do if q == idx then return end end
		B.loose_queue[#B.loose_queue + 1] = idx
	end
	if state == "landed" then
		if item_ok and move.elsewhere ~= t then
			B.filled_socks = B.filled_socks or {}
			B.filled_socks[Entity.GetIndex(move.item) .. ":" .. move.index] = os.clock() + 300
		end
		B.prune_socket_queue(hero, move.idx, affix)
		Log.Write(string.format("[Build] Socket %d confirmed on %s", move.index, Ability.GetName(move.item)))
	elseif state == "left" then
		B.prune_socket_queue(hero, move.idx, affix)
		Log.Write(string.format("[Build] Scroll left inventory, socket %d unconfirmed", move.index))
	elseif state == "missed" then
		B.loose_miss = B.loose_miss or {}
		B.loose_miss[move.idx] = (B.loose_miss[move.idx] or 0) + 1
		if B.loose_miss[move.idx] >= 6 then B.prune_socket_queue(hero, move.idx, affix) end
		B.loose_fail = B.loose_fail or {}
		B.loose_fail[move.idx] = t + math.min(90, 20 * B.loose_miss[move.idx])
		B.sock_hide_until = t + 20
		requeue(move.idx)
		B.filled_socks = B.filled_socks or {}
		B.filled_socks[Entity.GetIndex(move.item) .. ":" .. move.index] = t + 180
		Log.Write(string.format("[Build] Loose affix move unconfirmed (try %d), socket %d on %s", B.loose_miss[move.idx], move.index, Ability.GetName(move.item)))
		if not move.job and not move.inv and selfplay_on() and not grid_open() then B.open_loose_ui("loose#" .. move.idx, t) end
	elseif state == "lost" then
		Log.Write("[Build] Scroll placement dropped: destination item lost")
	else
		Log.Write("[Build] Scroll placement deferred: destination unconfirmed")
		if move.idx then
			B.loose_fail = B.loose_fail or {}
			B.loose_fail[move.idx] = t + 20
			requeue(move.idx)
		end
	end
	local job = move.job
	local ui = job and (state == "missed" or not state) and not job.ui_key and not buyer.socket and selfplay_on()
	if not ui and view and B.same_augment(view.placing, move.aug) and grid_open() and (move.job or not (B.loose_pick and B.loose_pick.n < 3)) then B.schedule_close_grid(t, 0.05) end
	B.loose_next = t + (state and 0.75 or 8)
	B.socket_retry_at = t + ((state or ui) and 0.75 or 8)
	if ui then
		job.ui_only, job.sent, job.next, job.why = true, nil, 0, "UI fallback unconfirmed"
		job.ui_key, job.until_t = (move.name or "scroll") .. "@" .. math.floor(t), t + 6
		buyer.socket = job
	end
end

function B.grid_empty_sockets(view)
	if not view and B.read_grid then
		local ok, g = pcall(B.read_grid, true)
		view = ok and g or nil
	end
	if not (view and view.cells) then return -1 end
	local n = 0
	for _, cell in ipairs(view.cells) do
		if (cell.slot or 9) <= 5 then
			for _, sock in ipairs(cell.sockets or {}) do
				if sock.empty then n = n + 1 end
			end
		end
	end
	return n
end

function B.loose_affix_n(counts)
	local n = 0
	for nm, c in pairs(counts or {}) do
		if type(nm) == "string" and nm:find("^item_dark_carnival_affix_") then n = n + (tonumber(c) or 0) end
	end
	return n
end

function B.place_socket(job, aug, affix, item, sock, panel, t, js)
	if B.socket_move or t < (B.socket_retry_at or 0) then return end
	if not sock or sock.empty ~= true or type(sock.index) ~= "number" then return end
	local ok, sent, idx, name
	if affix and Entities.Contains(affix) then
		idx, name = Entity.GetIndex(affix), Ability.GetName(affix) or B.affix_name(aug)
		affix = name and B.live_affix(idx, affix, name)
	else
		affix = nil
	end
	if not affix then idx, name = nil, nil end
	local emp0 = B.grid_empty_sockets()
	if panel then
		if not panel:IsValid() then return end
		ok, sent = pcall(Engine.RunScript, js or B.CLICK_SOCKET_JS, panel)
	else
		if not affix then return end
		ok, sent = pcall(net.send, "dark_carnival_move_affix", {{"affix", idx},
			{"dest_item", Entity.GetIndex(item)}, {"dest_slot", -1}, {"dest_socket", sock.index}})
	end
	if not ok or sent == false then
		if job then job.ui_only, job.why = true, "placement dispatch failed" end
		B.socket_retry_at = t + (panel and 1.2 or 0.3)
		B.loose_next = t + 1.2
		return
	end
	local hero, inv = affix and Heroes.GetLocal(), false
	for slot = 0, hero and 14 or -1 do
		if NPC.GetItemByIndex(hero, slot) == affix then inv = true break end
	end
	B.socket_move = {job = job, aug = aug, idx = idx, affix = affix, name = name, inv = inv,
		item = item, index = sock.index, until_t = t + 5, emp0 = emp0, rev0 = B.tool_revision or 0}
	B.sockets_full_sig = nil
	if job then job.sent, job.until_t = true, t + 5 end
end

local function socket_step()
	local job = buyer.socket
	if not job then return end
	local t = os.clock()
	if B.socket_move and B.socket_move.job == job then return end
	if B.socket_move or (not job.ui_only and t < (B.socket_retry_at or 0)) then job.until_t = math.max(job.until_t, t + 2.8) return end
	if t > job.until_t then
		Log.Write("[Build] Scroll placement deferred: " .. (job.why or "identity unavailable"))
		if job.ui_key and grid_open() and not B.close_grid_plan then B.schedule_close_grid(t, 0.15) end
		buyer.socket = nil
		return
	end
	if B.socket_move or B.close_grid_plan or job.sent or t < math.max(job.next or 0, B.socket_retry_at or 0) then return end
	job.next = t + 0.3
	local hero, view = Heroes.GetLocal(), read_grid(true)
	if not hero or not view or not job.aug then return end
	local open = grid_open()
	local affix = B.local_scroll(hero, job.aug, job.before)
	if not affix and job.before and not job.tool_visit then
		local hs, want = {}, B.affix_name(job.aug)
		for idx, nm in pairs(affix_set(hs)) do
			if not job.before[idx] and hs[idx] and Entities.Contains(hs[idx]) and (not want or nm == want:lower()) then
				if affix then affix = nil break end
				affix = hs[idx]
			end
		end
	end
	local direct = affix ~= nil and not job.ui_only
	if open then
		if not view.placing or (view.placing.rarity or 1) < 0 then return end
		if B.same_augment(job.aug, view.placing) then direct = false elseif not direct then return end
	end
	if not open and (not affix or job.ui_only) then
		if job.ui_key then B.open_loose_ui(job.ui_key, t) end
		return
	end
	local v = B.stats_view()
	local prof = hero_profile(v)
	local best, best_keep
	for _, cell in ipairs(view.cells) do
		local item = cell.slot <= 5 and NPC.GetItemByIndex(hero, cell.slot)
		if item and item ~= affix then
			for _, sock in ipairs(cell.sockets) do
				if sock.empty then
					local keep = B.keep_score(Ability.GetName(item), prof, v, job.aug)
					if not best or keep > best_keep then best, best_keep = {item = item, sock = sock}, keep end
				end
			end
		end
	end
	if not best then job.why = "no available socket" return end
	if open and not direct and not best.sock.panel then return end
	B.place_socket(job, job.aug, affix, best.item, best.sock, open and not direct and best.sock.panel, t)
end

function B.try_auto_socket_loose(sync_only)
	if buyer.pending_tool or buyer.tool_job or buyer.socket or B.socket_move or B.close_grid_plan then return end
	local t = os.clock()
	if t < (B.loose_next or 0) then return end
	local gopen = grid_open()
	local active_ui = gopen or shop_open()
	local has_q = (B.loose_queue and #B.loose_queue > 0) and not (B.sockets_full_sig and B.sockets_full_sig == B.last_inv_sig)
	B.loose_next = t + (gopen and 0.30 or (sync_only and 0.90 or (active_ui and 0.30 or (has_q and 1.1 or 2.5))))
	if not sync_only and not active_ui then
		local sh_w = __require("assets.dc_shared")
		if sh_w.wheels_busy and sh_w.wheels_busy() then return end
	end
	if not sync_only and not active_ui and B.seen_affixes ~= nil then
		local sh_al = __require("assets.dc_shared")
		local in_al = sh_al and sh_al.in_airlock
		if in_al == nil then
			local gh = find("DarkCarnivalGameHUD")
			if gh then
				local ok_al, v_al = pcall(B._pclass, gh, "Airlock")
				in_al = ok_al and v_al == true
			end
		end
		if not in_al then
			local sig_now = B.inv_signature()
			if sig_now ~= "" and sig_now == B.last_inv_sig and not has_q and t < (B.loose_rescan_at or 0) then
				return
			end
			B.loose_rescan_at = t + 6
		end
	end
	local handles = {}
	local cur = affix_set(handles)
	if not B.seen_affixes then
		B.loose_queue = {}
		B.shop_new_affixes = {}
		local hk0 = hero_key():lower()
		local hp0 = hk0 ~= "" and ("item_dark_carnival_affix_" .. hk0 .. "_") or nil
		for idx, nm in pairs(cur) do
			local is_hero_aff = (not hp0) or (nm:sub(1, #hp0) == hp0)
			local is_gen_aff = nm:find("^item_dark_carnival_affix_item_") ~= nil
				or nm:find("^item_dark_carnival_affix_support_") ~= nil
				or nm:find("^item_dark_carnival_affix_event_npc_") ~= nil
				or nm:find("^item_dark_carnival_affix_relic_") ~= nil
			if (is_hero_aff or is_gen_aff) and not (B.slotted_affixes and B.slotted_affixes[idx] == handles[idx])
				and not B.block_auto_affix(nm) then
				B.loose_queue[#B.loose_queue + 1] = idx
			end
		end
	else
		B.loose_queue = B.loose_queue or {}
		B.shop_new_affixes = B.shop_new_affixes or {}
		for idx in pairs(cur) do
			if B.seen_affixes[idx] ~= handles[idx] then
				if sync_only then
					B.shop_new_affixes[#B.shop_new_affixes + 1] = idx
				else
					B.loose_queue[#B.loose_queue + 1] = idx
				end
			end
		end
	end
	B.seen_affixes = handles
	if sync_only then return end

	local kept, queued = {}, {}
	for _, idx in ipairs(B.loose_queue) do
		if cur[idx] and not queued[idx] and not (B.slotted_affixes and B.slotted_affixes[idx] == handles[idx]) then
			kept[#kept + 1], queued[idx] = idx, true
		end
	end
	B.loose_queue = kept

	local open = grid_open()
	local view = open and read_grid() or nil
	if open then
		B.loose_grid_since = B.loose_grid_since or t
		local age = t - B.loose_grid_since
		if not view then
			if age >= 2.2 then
				B.loose_grid_since = nil
				B.schedule_close_grid(t, 0.05)
			end
			return
		end
		if not view.advice and view.placing then
			view.advice = socket_advice(view, hero_profile(B.stats_view()))
		end
		if not view.placing then
			if age >= 0.80 then
				local grid = find("InventoryAugmentGrid")
				if grid and t >= (B.grid_pick_block or 0) and not shop_open() then
					B.grid_pick_block, B.loose_grid_since = t + 20, t
					B.grid_pick_n = (B.grid_pick_n or 0) + 1
					pcall(Engine.RunScript, B.loose_aug_js(B.grid_pick_n - 1), grid)
					Log.Write("[Build] Selecting stash affix inside socket grid")
					return
				end
				B.loose_grid_since = nil
				B.schedule_close_grid(t, 0.05)
			end
			return
		end
		if view.placing.eldritch or (view.placing.rarity and view.placing.rarity < 0) then
			if age >= 1.2 then
				Log.Write("[Build] Пропускаем проклятую (Eldritch) примочку — закрываем окно сокетов")
				B.loose_grid_since = nil
				B.loose_next = t + 2.5
				B.schedule_close_grid(t, 0.05)
			end
			return
		end
		if age < 0.45 then return end
		local adv = view.advice
		if not (adv and adv.kind == "place" and adv.target and adv.target.cell and adv.target.sock) then
			if age >= 2.2 then
				B.sockets_full_sig = B.inv_signature()
				B.loose_grid_since = nil
				B.loose_next = t + 2.0
				B.schedule_close_grid(t, 0.05)
			end
			return
		end
		local hero = Heroes.GetLocal()
		local item = hero and NPC.GetItemByIndex(hero, adv.target.cell.slot)
		if not item or t < (B.socket_retry_at or 0) then return end
		local sock = adv.target.sock
		local pkey = (view.placing.ability or "") .. "|" .. (view.placing.title or "")
		if not B.loose_pick or B.loose_pick.key ~= pkey or t > B.loose_pick.until_t then
			B.loose_pick = {key = pkey, n = 0, until_t = t + 90}
		end
		local affix = B.local_scroll(hero, view.placing)
		local want = B.affix_name(view.placing)
		local ab = (view.placing.ability or ""):lower():gsub("_dc_", "_"):gsub("_dc$", "")
		want = want and want:lower()
		if not affix and (want or ab ~= "") then
			for idx, nm in pairs(cur) do
				local short = nm:gsub("^item_dark_carnival_affix_", ""):gsub("_dc_", "_"):gsub("_dc$", "")
				if (nm == want or (not want and (short == ab or short:sub(1, #ab + 1) == ab .. "_")))
					and not (B.slotted_affixes and B.slotted_affixes[idx] == handles[idx])
					and ((B.loose_miss or {})[idx] or 0) < 6 then
					if affix then affix = nil break end
					affix = handles[idx]
				end
			end
		end
		local mode
		repeat
			B.loose_pick.n = B.loose_pick.n + 1
			mode = ({"net", "gear", "cell"})[B.loose_pick.n]
		until not mode or (mode == "net" and affix) or (mode ~= "net" and sock.panel)
		if not mode then
			Log.Write("[Build] Loose affix prompt unanswered, closing socket grid")
			B.loose_grid_since = nil
			B.loose_next = t + 2.0
			B.schedule_close_grid(t, 0.05)
			return
		end
		B.place_socket(nil, view.placing, affix, item, sock, mode ~= "net" and sock.panel or nil, t, mode == "cell" and B.CLICK_CELL_JS or nil)
		return
	end

	B.loose_grid_since = nil
	B.slotted_affixes = B.slotted_affixes or {}

	local hero = Heroes.GetLocal()
	if not (hero and Entity.IsAlive(hero)) then return end
	local hk = hero_key():lower()
	local hero_pref = hk ~= "" and ("item_dark_carnival_affix_" .. hk .. "_") or nil

	local gview = read_grid(true)
	local available, filled_hero_total = {}, 0
	local filled_total = 0
	local filled_by_ab = {}
	if gview and gview.cells then
		for _, cell in ipairs(gview.cells) do
			local it_c = NPC.GetItemByIndex(hero, cell.slot)
			for _, sk in ipairs(cell.sockets or {}) do
				if sk.empty then
					if it_c and cell.slot <= 5 then
						available[#available + 1] = {item = it_c, slot = cell.slot, sock = sk}
					end
				else
					filled_total = filled_total + 1
					if sk.ability and sk.ability ~= "" then
						local la = sk.ability:lower():gsub("_dc$", "")
						filled_by_ab[la] = (filled_by_ab[la] or 0) + 1
						if hk ~= "" and la:find("^" .. hk .. "_") then
							filled_hero_total = filled_hero_total + 1
						end
					end
				end
			end
		end
	end

	for idx, ent in pairs(B.slotted_affixes) do
		if handles[idx] ~= ent then B.slotted_affixes[idx] = nil end
	end
	for _, idx in ipairs(B.shop_new_affixes or {}) do
		if cur[idx] and not queued[idx] and not B.slotted_affixes[idx] then
			B.loose_queue[#B.loose_queue + 1], queued[idx] = idx, true
		end
	end
	B.shop_new_affixes = {}
	if shop_open() or dialog ~= nil then return end
	local cur_sig = B.inv_signature()
	if cur_sig == "" then return end
	B.deferred_loose = B.deferred_loose or {}
	for didx in pairs(B.deferred_loose) do
		if not cur[didx] or B.slotted_affixes[didx] then B.deferred_loose[didx] = nil end
	end
	if B.last_inv_sig == nil then
		B.inv_sig_changed_at = t
	elseif B.last_inv_sig ~= cur_sig then
		B.sockets_full_sig = nil
		B.inv_sig_changed_at = t
		local qset = {}
		for _, qidx in ipairs(B.loose_queue or {}) do qset[qidx] = true end
		for didx in pairs(B.deferred_loose) do
			if cur[didx] and not B.slotted_affixes[didx] and not qset[didx] then
				B.loose_queue[#B.loose_queue + 1] = didx
				qset[didx] = true
			end
		end
	end
	B.last_inv_sig = cur_sig
	if B.sockets_full_sig and B.sockets_full_sig == cur_sig then return end
	if gview and #available == 0 and t >= (B.sock_hide_until or 0) then
		for _, qidx in ipairs(B.loose_queue or {}) do
			if cur[qidx] and not B.slotted_affixes[qidx] then B.deferred_loose[qidx] = true end
		end
		B.sockets_full_sig = cur_sig
		return
	end
	if t < (B.loose_open_next or 0) then return end

	if #available == 0 then
		if not gview and hero_pref then
			for _, qidx in ipairs(B.loose_queue or {}) do
				if (cur[qidx] or ""):sub(1, #hero_pref) == hero_pref then B.open_loose_ui("hud#" .. qidx, t) break end
			end
		end
		return
	end

	local ally_prefs = {}
	local ok_hl, all_heroes = pcall(Heroes.GetAll)
	if ok_hl and type(all_heroes) == "table" then
		for _, h in ipairs(all_heroes) do
			if h and h ~= hero then
				local un = (NPC.GetUnitName(h) or ""):gsub("^npc_dota_hero_", ""):lower()
				if un ~= "" and un ~= hk then
					ally_prefs[#ally_prefs + 1] = "item_dark_carnival_affix_" .. un .. "_"
				end
			end
		end
	end

	local mgr_slotted, mgr_ok = {}, false
	if Entity.GetField then
		if not (B._gm and Entities.Contains(B._gm)) then B.current_round() end
		local gm_ent = (B._gm and Entities.Contains(B._gm)) and B._gm or nil
		if gm_ent then
			pcall(function()
				local mgr = Entity.GetField(gm_ent, "m_hAffixManager")
				if type(mgr) == "number" and mgr > 0 and mgr ~= 16777215 and mgr ~= 4294967295 then
					mgr = Entity.Get(mgr & 0x3fff)
				end
				if type(mgr) == "userdata" then
					local n_it = tonumber(Entity.GetField(mgr, "m_vecItemState"))
					if not n_it or n_it < 0 then return end
					for ii = 0, math.min(n_it - 1, 64) do
						local base = string.format("m_vecItemState.%04d.m_vecSocketState", ii)
						local n_sk = tonumber(Entity.GetField(mgr, base)) or 0
						for jj = 0, math.min(n_sk - 1, 6) do
							local ah = Entity.GetField(mgr, string.format("%s.%04d.m_hAffix", base, jj))
							if type(ah) == "userdata" then
								local ai = Entity.GetIndex(ah)
								if ai and ai > 0 then mgr_slotted[ai] = true end
							elseif type(ah) == "number" and ah > 0 and ah ~= 16777215 then
								mgr_slotted[ah & 0x3fff] = true
							end
						end
					end
					mgr_ok = true
				end
			end)
		end
	end

	local in_queue = {}
	for _, qidx in ipairs(B.loose_queue or {}) do in_queue[qidx] = true end

	if type(HERO_PLAN) == "table" and B._plan_pref_hk ~= hk then
		B._plan_pref_hk = hk
		local pp = {}
		for ohk in pairs(HERO_PLAN) do
			if ohk ~= hk and type(ohk) == "string" then
				pp[#pp + 1] = "item_dark_carnival_affix_" .. ohk:lower() .. "_"
			end
		end
		B._plan_prefs = pp
	end

	local mgr_has_data = next(mgr_slotted) ~= nil or (mgr_ok and filled_total == 0)
	local filled_generic = math.max(0, filled_total - filled_hero_total)
	local recent_inv_chg = B.inv_sig_changed_at ~= nil and (t - B.inv_sig_changed_at) < 45.0
	local has_deferred = next(B.deferred_loose or {}) ~= nil
	local allow_unqueued_gen = mgr_has_data
		or (gview and filled_generic == 0)
		or (gview and #available > 0 and (recent_inv_chg or has_deferred))
		or (not gview and (next(B.slotted_affixes) == nil or has_deferred))
	local in_inv, any_inv = {}, false
	for s = 0, 14 do
		local it_s = NPC.GetItemByIndex(hero, s)
		if it_s then in_inv[Entity.GetIndex(it_s)] = true end
	end
	local hero_affs, generic_affs, hero_sock = {}, {}, {}
	local gen_out = 0
	for idx, nm in pairs(cur) do
		if not B.block_auto_affix(nm)
			and not nm:find("^item_dark_carnival_affix_relic_") then
			local ent = B.live_affix(idx, handles[idx], nm)
			local ow = ent and Entity.GetOwner(ent)
			if ow and ow ~= hero and hero_pref and nm:sub(1, #hero_pref) == hero_pref
				and Entities.Contains(ow) and Entity.GetOwner(ow) == hero then
				hero_sock[#hero_sock + 1] = nm
			end
			local mine = hero_pref and nm:sub(1, #hero_pref) == hero_pref
			if ent and (ow == nil or ow == hero) and not mgr_slotted[idx] and not in_inv[idx] and not mine then
				B.slotted_affixes[idx] = handles[idx]
				gen_out = gen_out + 1
			elseif ent and (ow == nil or ow == hero) and not mgr_slotted[idx] then
				if in_inv[idx] and ((B.loose_miss or {})[idx] or 0) < 6 then B.slotted_affixes[idx] = nil end
				if mine then
					hero_affs[#hero_affs + 1] = {idx = idx, name = nm, queued = in_queue[idx] == true}
				elseif (in_queue[idx] or (B.deferred_loose and B.deferred_loose[idx]) or allow_unqueued_gen)
					and (not B.slotted_affixes[idx]) and ((B.loose_fail or {})[idx] or 0) <= t then
					local is_ally = false
					for _, ap in ipairs(ally_prefs) do
						if nm:sub(1, #ap) == ap then is_ally = true break end
					end
					if not is_ally and B._plan_prefs then
						for _, op in ipairs(B._plan_prefs) do
							if nm:sub(1, #op) == op then is_ally = true break end
						end
					end
					if not is_ally then
						generic_affs[#generic_affs + 1] = {idx = idx, name = nm, queued = in_queue[idx] == true or (B.deferred_loose and B.deferred_loose[idx] == true)}
					end
				end
			end
		end
	end
	if #generic_affs > 1 then
		table.sort(generic_affs, function(a, b)
			if a.queued ~= b.queued then return a.queued end
			return a.idx < b.idx
		end)
	end

	for _, af in ipairs(hero_affs) do
		if in_inv[af.idx] then any_inv = true break end
	end
	local target_aff = nil
	if #hero_affs > 0 then
		local ab_left = {}
		for k, cnt in pairs(filled_by_ab) do ab_left[k] = cnt end
		for _, af in ipairs(hero_affs) do
			if B.slotted_affixes[af.idx] then
				local norm = af.name:gsub("_dc_", "_")
				for ab_k, rem in pairs(ab_left) do
					if rem > 0 and norm:find(ab_k, 1, true) then
						ab_left[ab_k] = rem - 1
						break
					end
				end
			end
		end
		for _, sn in ipairs(hero_sock) do
			local snorm = sn:gsub("_dc_", "_")
			for ab_k, rem in pairs(ab_left) do
				if rem > 0 and snorm:find(ab_k, 1, true) then
					ab_left[ab_k] = rem - 1
					break
				end
			end
		end
		local unmatched, fallback = {}, {}
		for _, af in ipairs(hero_affs) do
			if (not B.slotted_affixes[af.idx]) and ((B.loose_fail or {})[af.idx] or 0) <= t then
				local norm = af.name:gsub("_dc_", "_")
				local cov = nil
				if not mgr_has_data and not in_inv[af.idx] then
					for ab_k, rem in pairs(ab_left) do
						if rem > 0 and norm:find(ab_k, 1, true) then cov = ab_k break end
					end
				end
				if cov then
					ab_left[cov] = ab_left[cov] - 1
					fallback[#fallback + 1] = af
				else
					unmatched[#unmatched + 1] = af
				end
			end
		end
		table.sort(unmatched, function(a, b)
			if a.queued ~= b.queued then return a.queued end
			return a.idx < b.idx
		end)
		target_aff = unmatched[1]
		if (not target_aff) and (any_inv or (gview and (#hero_affs + #hero_sock > filled_hero_total))) then
			target_aff = fallback[1]
		end
	end
	if not target_aff and #generic_affs > 0 then
		target_aff = generic_affs[1]
	end

	if target_aff then
		local best_sock, best_keep
		local v = B.stats_view()
		local prof = hero_profile(v)
		local hint = {ability = target_aff.name, lines = {}}
		for _, candidate in ipairs(available) do
			if candidate.item ~= handles[target_aff.idx] then
				local keep = B.keep_score(Ability.GetName(candidate.item), prof, v, hint)
				if not best_sock or keep > best_keep then best_sock, best_keep = candidate, keep end
			end
		end
		if not best_sock then return end
		local ent = B.live_affix(target_aff.idx, handles[target_aff.idx], target_aff.name)
		local ent_ow = ent and Entity.GetOwner(ent)
		if ent and (ent_ow == nil or ent_ow == hero) then
			B.place_socket(nil, hint, ent, best_sock.item, best_sock.sock, nil, t)
		end
		return
	end
	if gview and #available > 0 and gen_out > filled_generic and not grid_open() and t >= (B.tray_next or 0) then
		B.tray_next = t + 20
		if B.open_loose_ui("tray@" .. cur_sig, t) then return end
	end
	local loose_n = 0
	for _, af in ipairs(hero_affs) do
		if not B.slotted_affixes[af.idx] then loose_n = loose_n + 1 end
	end
	if loose_n > 0 and t >= (B.loose_diag_next or 0) then
		B.loose_diag_next = t + 10
		Log.Write(string.format("[Build] Loose hero affix idle: hero_affs=%d hero_sock=%d filled_hero=%d mgr=%s avail=%d inv=%s",
			#hero_affs, #hero_sock, filled_hero_total, tostring(mgr_has_data), #available, tostring(any_inv)))
	end
	B.loose_open_next = t + 1.5
end

function B.socket_value(name, prof, v, state)
	local copy = name == "item_dark_carnival_socket_tool_duplicate"
	if not copy and name ~= "item_dark_carnival_socket_tool_upgrade" then return 0 end
	local hero = Heroes.GetLocal()
	local view = state and state._grid_view
	if view == nil then
		view = hero and read_grid(true) or false
		if state then state._grid_view = view end
	end
	if not view or view.placing then return 0 end
	local best, rank, space = nil, 0, false
	for _, cell in ipairs(view.cells) do
		local slot = cell.slot
		local host = slot >= 0 and slot < 6 and NPC.GetItemByIndex(hero, slot)
		local item = host and Entities.Contains(host) and Ability.GetName(host)
		if item then
			local keep = B.keep_score(item, prof, v, nil)
			for _, sock in ipairs(cell.sockets) do
				local level, ab = sock.rarity, sock.ability
				if sock.empty then
					space = true
				elseif level and level > 0 and level <= (copy and 8 or 7)
					and ab and ab ~= "" and not B.is_other_hero_ability(ab) then
					local aug = {ability = ab, rarity = level, title = sock.title, lines = sock.lines or {}}
					local worth, main, top = augment_worth(aug, item, prof, v, state)
					if worth and worth > 0 and (main or top or aug.fit == "great" or (level >= 4 and worth >= 900)) then
						local score = keep * 0.08 + worth * (top and 1.35 or main and 1.2 or 1)
						if copy then score = score * (1 + 0.06 * math.min(6, level)) end
						if score > rank then
							rank = score
							best = {hero = hero, host = host, id = Entity.GetIndex(host), item = item,
								slot = slot, index = sock.index, aug = aug, worth = worth, copy = copy,
								revision = B.tool_revision, name = name}
						end
					end
				end
			end
		end
	end
	if not best or (copy and not space) then return 0 end
	local n = B.owned_cap_count(state)
	local scale = n < 3 and 0.5 or n < 5 and 0.85 or 1.1
	local value = copy and math.max(1500, best.worth * 1.2) or math.max(1150, 380 + best.worth * 0.88)
	return value * scale, best
end

function B.tool_panel(job)
	local hero = Heroes.GetLocal()
	if not hero or hero ~= job.hero or job.revision ~= B.tool_revision then return end
	local host = NPC.GetItemByIndex(hero, job.slot)
	if host ~= job.host or not Entities.Contains(host) or Entity.GetIndex(host) ~= job.id
		or Ability.GetName(host) ~= job.item then return end
	local view = read_grid(true)
	if not view or view.placing then return end
	local panel, space
	for _, cell in ipairs(view.cells) do
		if cell.slot >= 0 and cell.slot < 6 and NPC.GetItemByIndex(hero, cell.slot) then
			for _, sock in ipairs(cell.sockets) do
				if sock.empty then
					space = true
				elseif cell.slot == job.slot and sock.index == job.index and sock.ability == job.aug.ability
					and sock.rarity == job.aug.rarity and sock.title == job.aug.title
					and table.concat(sock.lines or {}, "\n") == table.concat(job.aug.lines, "\n") then
					panel = sock.panel
				end
			end
		end
	end
	if (space or not job.copy) and panel and panel:IsValid() and (not job.ready or panel:IsVisible()) then return panel end
end

function B.prepare_tool(pick)
	local job = pick.tool_target
	if not job or job.name ~= pick.item or not ui.enable:Get() or not selfplay_on() or shop.save_target or grid_open()
		or B.socket_move or B.close_grid_plan or buyer.socket or buyer.tool_job or buyer.pending_tool
		or not pick.price or pick.price <= 0 or pick.price > gold() then return false end
	local valid, panel = pcall(B.tool_panel, job)
	if not valid or not panel then return false end
	for _, offer in ipairs(read_specials(shop.counts).offers) do
		if offer.index == pick.index and offer.item == pick.item and offer.price == pick.price then
			job.price, job.visit, job.before = pick.price, buyer.visit, affix_set()
			job.deadline = os.clock() + 5
			buyer.pending_tool = job
			return true
		end
	end
	return false
end

function B.tool_step(t)
	local job = buyer.tool_job
	if not job then return end
	if t >= job.deadline or Heroes.GetLocal() ~= job.hero or B.socket_move or B.close_grid_plan or buyer.socket then
		buyer.tool_job = nil
		if grid_open() and not B.close_grid_plan and not B.socket_move and not buyer.socket then B.schedule_close_grid(t, 0.1) end
		return
	end
	local open = grid_open()
	if not job.clicked then
		if not open or t < job.ready then return end
		local valid, panel = pcall(B.tool_panel, job)
		if not valid or not panel then return end
		job.clicked = t
		local ok, sent = pcall(Engine.RunScript, B.CLICK_SOCKET_JS, panel)
		if not ok or sent == false then buyer.tool_job = nil return end
		B.sockets_full_sig = nil
		return
	end
	if not job.copy then
		if not open or t >= job.clicked + 0.75 then
			buyer.tool_job = nil
			if open and not (read_grid(true) or {}).placing then B.schedule_close_grid(t, 0.1) end
		end
		return
	end
	local placing = open and (read_grid(true) or {}).placing
	local matching = placing and placing.rarity == job.aug.rarity and B.same_augment(job.aug, placing)
	local spawned = B.affix_name(job.aug) and B.local_scroll(job.hero, job.aug, job.before)
	if matching or (not open and spawned) then
		buyer.socket = {aug = job.aug, before = job.before, started = t, until_t = t + 3,
			tool_visit = job.visit, tool_hero = job.hero, ui_only = not spawned}
		buyer.tool_job = nil
	end
end

do
	local shared = __require("assets.dc_shared")
	local pending

	local function inventory()
		if not Engine.IsInGame() or Engine.GetLevelNameShort() ~= "camp" then return end
		local hero = Heroes.GetLocal()
		if not (hero and Entities.Contains(hero)) then return end
		local counts = {}
		for slot = 0, 8 do
			local it = NPC.GetItemByIndex(hero, slot)
			if it then
				if not Entities.Contains(it) then return end
				local id = Ability.GetName(it)
				if type(id) ~= "string" or id == "" then return end
				counts[id] = (counts[id] or 0) + 1
			end
		end
		return counts, hero
	end

	function B.wr_end(status, check, spent)
		local p = pending
		if not p then return end
		local actual
		if check and p.before then
			local ok, now, hero = pcall(inventory)
			if ok and now and hero == p.hero then
				for _, id in ipairs({p.selected, p.part}) do
					if (now[id] or 0) > (p.before[id] or 0) then actual = id break end
				end
				if not actual and p.price and B.loose_affix_n(now) > B.loose_affix_n(p.before) then actual = p.selected end
			end
		end
		if not actual and p.price and status == "spent" and tonumber(spent) and math.abs(spent - p.price) <= math.max(40, p.price * 0.12) then
			actual = p.selected
		end
		if not actual and status == "spent" then
			p.settling = true
			return
		end
		pending = nil
		pcall(shared.wr_confirm, p.token, actual, actual and "confirmed" or status)
	end

	function B.wr_settle()
		if pending and pending.settling then B.wr_end("unverified", true) end
	end

	function B.wr_begin(pick, part, reason)
		B.wr_end("unverified", true)
		if not shared then return end
		shared.wr_trial = B.veno_d5 and B.veno_d5() or false
		if not (shared.wr_choice and shared.wr_confirm) then return end
		local selected = pick and pick.item
		if not pick then selected = "reroll"
		elseif pick.unknown_craft then selected = "unknown_craft"
		elseif pick.aug and pick.aug.ability then selected = "scroll:" .. tostring(pick.aug.ability)
		elseif pick.kind == "life" then selected = "life"
		elseif type(selected) ~= "string" or selected == "" then return end
		local ids, sp = {}, shop.specials or {}
		for _, rows in ipairs({shop.offers or {}, sp.offers or {}, sp.crafts or {}}) do
			for _, row in ipairs(rows) do
				if not row.synthetic and not row.unknown_craft and type(row.item) == "string" and row.item ~= "" then
					ids[#ids + 1] = row.item
				end
			end
		end
		for _, row in ipairs(sp.scrolls or {}) do
			if row.aug and row.aug.ability then ids[#ids+1] = "scroll:" .. tostring(row.aug.ability) end
		end
		if sp.life then ids[#ids+1] = "life" end
		local p = {selected = selected, part = part and part.item}
		if selected:find("^scroll:") or selected == "life" or (pick and pick.kind == "offer") then p.price = tonumber(pick.cost or pick.price) end
		if pick then
			local ok, counts, hero = pcall(inventory)
			if ok then p.before, p.hero = counts, hero end
			if p.part then reason = reason .. ":" .. tostring(p.part) end
		end
		local ok, token = pcall(shared.wr_choice, "item", ids, selected, reason)
		if ok and token ~= nil then
			p.token = token
			pending = p
		end
	end

	function B.wr_reroll(way)
		pcall(B.wr_begin, nil, nil, way == 1 and "reroll" or "reroll_retry")
		local ok, sent = pcall(B.trigger_reroll, way)
		if not (ok and sent) then B.wr_end("failed") return false end
		return true
	end
end

local function send_purchase(pick, way, forced_part)
	pcall(B.wr_begin, pick, forced_part, tostring(pick.kind or "card") .. ":" .. tostring(way))
	local ok, sent, part, mode = pcall(B.wr_dispatch, pick, way, forced_part)
	if not ok then
		B.wr_end("failed")
		error(sent, 0)
	end
	if not sent then B.wr_end("failed") end
	return sent, part, mode
end

function B.click_craft_panel(pick)
	local pn = pick.panel
	if not pn or pn == (shop.specials and shop.specials.reroll_panel) then return false end
	local ok_v, val = pcall(pn.IsValid, pn)
	return ok_v and val == true and B.run_shop_script(B.BUY_PANEL_JS, pn)
end

function B.wr_dispatch(pick, way, forced_part)
	local function buy_by_id(id)
		net.send("dark_carnival_buy_item", {
			{"item_id", id},
			{"affix_id", -1},
			{"affix_level", 0},
			{"shop_item_index", -1},
			{"shop_component_index", -1},
		})
	end
	local function click_panel()
		if not (way == 2 and pick.panel) then return false end
		local ok_v, val = pcall(pick.panel.IsValid, pick.panel)
		return ok_v and val and B.run_shop_script(B.BUY_PANEL_JS, pick.panel)
	end
	if pick.kind == "craft" then
		local rid, rec_name, item_id = nil, nil, nil
		local is_free_craft = (pick.no_recipe == true) or ((pick.cost or pick.price or 0) == 0)
		if pick.item and not pick.unknown_craft then
			item_id = ITEM_IDS[pick.item]
			local short = pick.item:gsub("^item_", "")
			rec_name = "item_recipe_" .. short
			rid = ITEM_IDS[rec_name]
			if not rid and short:find("^dc_") then
				local alt = "item_recipe_" .. short:gsub("^dc_", "")
				if ITEM_IDS[alt] then rec_name, rid = alt, ITEM_IDS[alt] end
			elseif not rid then
				local alt = "item_recipe_dc_" .. short
				if ITEM_IDS[alt] then rec_name, rid = alt, ITEM_IDS[alt] end
			end
		end
		if is_free_craft then
			if way == 1 and (rid or item_id) then
				local nid = item_id or rid
				buy_by_id(nid)
				Log.Write(string.format("[Build] Бесплатный крафт 0g (net %s#%d): %s (way=1)",
					nid == rid and "recipe " or "", math.floor(nid), tostring(pick.item):gsub("^item_", "")))
				return true, nil
			end
			if way <= 3 and not pick.synthetic then
				if way <= 2 and B.click_craft_panel(pick) then
					Log.Write(string.format("[Build] Бесплатный крафт 0g (кнопка): %s (way=%d)",
						tostring(pick.item or "?"):gsub("^item_", ""), way))
					return true, nil
				end
				local sent, no_click = B.buy_craft_by_root_js(pick.unknown_craft and "" or pick.item, 0, pick.unique_price)
				if sent then
					Log.Write(string.format("[Build] Бесплатный крафт 0g (JS): %s (way=3)",
						tostring(pick.item or "?"):gsub("^item_", "")))
					return true, nil
				end
				if not no_click and not rid then return false, nil end
			end
			local fid = (way >= 4 and rid) or item_id or rid
			if pick.synthetic then fid = (way == 2 and item_id and rid and rid ~= item_id) and rid or nil end
			if fid then
				buy_by_id(fid)
				Log.Write(string.format("[Build] Бесплатный крафт 0g (net %s#%d): %s (way=%d)",
					fid == rid and "recipe " or "", math.floor(fid), tostring(pick.item):gsub("^item_", ""), way))
				return true, nil
			end
			return false, "free craft failed"
		end
		if way == 1 and rid then
			buy_by_id(rid)
			Log.Write(string.format("[Build] Крафт рецепта (net #%d): %s (%dg, way=1)",
				math.floor(rid), rec_name:gsub("^item_recipe_", ""), math.floor(pick.cost or 0)))
			return true, nil
		end
		if pick.synthetic then return false, "synthetic net recipe failed" end
		if way <= 3 then
			if way <= 2 and B.click_craft_panel(pick) then
				Log.Write(string.format("[Build] Крафт из инвентаря (кнопка): %s (%dg, way=%d)",
					tostring(pick.item or "?"):gsub("^item_", ""), math.floor(pick.cost or 0), way))
				return true, nil
			end
			if not B.buy_craft_by_root_js(pick.unknown_craft and "" or pick.item, pick.cost, pick.unique_price) then return false, nil end
			Log.Write(string.format("[Build] Крафт из инвентаря: %s (%dg, way=3)",
				tostring(pick.item or "?"):gsub("^item_", ""), math.floor(pick.cost or 0)))
			return true, nil
		end
		if rid then
			buy_by_id(rid)
			return true, nil
		end
		return false, nil
	elseif pick.kind == "life" then
		if click_panel() then return true, nil end
		net.send("dark_carnival_purchase_life", {})
		return true, nil
	elseif pick.kind == "scroll" and pick.index ~= nil then
		local job = {before = affix_set(), until_t = os.clock() + 2.8, aug = pick.aug}
		if click_panel() then buyer.socket = job return true, nil end
		local ok, sent = pcall(net.send, "dark_carnival_purchase_enchantment_scroll", {{"purchase_index", pick.index}})
		if not ok or sent == false then return false, nil end
		buyer.socket = job
		return true, nil
	elseif pick.kind == "offer" and pick.index ~= nil then
		if TOOL_GOLD[pick.item] and not B.prepare_tool(pick) then return false, nil end
		if click_panel() then return true, nil end
		net.send("dark_carnival_purchase_limited_time_offer", {{"purchase_index", pick.index}})
		return true, nil
	elseif pick.parts and pick.slot ~= nil then
		local part = forced_part or B.next_unowned_part(pick)
		local id = part and part.item and ITEM_IDS[part.item]
		if part and part.index ~= nil then
			if way == 1 or not buyer.mode_base then buyer.mode_base = B.preferred_buy_way or 4 end
			local mode = ((buyer.mode_base - 1 + (way - 1)) % 4) + 1
			if not id and (mode == 1 or mode == 3) then mode = (way % 2 == 1) and 2 or 4 end
			if mode == 2 and B.part_panel_valid(part) then
				if B.run_shop_script(B.BUY_ROW_JS, part.panel) then return true, part, mode end
			elseif mode == 4 then
				if B.buy_row_by_root_js(pick.slot, part.index, part.vis_index or part.index) then return true, part, mode end
			end
			if id then
				local affix, level = row_affix(part, mode == 3 and 2 or 1)
				net.send("dark_carnival_buy_item", {{"item_id", id}, {"affix_id", affix}, {"affix_level", level},
					{"shop_item_index", pick.slot}, {"shop_component_index", part.index}})
				buyer.bought_at[part.item or ("slot:" .. tostring(part.index))] = os.clock()
				return true, part, mode
			end
			if B.part_panel_valid(part) and B.run_shop_script(B.BUY_ROW_JS, part.panel) then
				return true, part, 2
			end
			if B.buy_row_by_root_js(pick.slot, part.index, part.vis_index or part.index) then
				return true, part, 4
			end
		end
	end
	return false, nil, nil
end

local function pick_key(pick)
	return (pick.item or (pick.aug and pick.aug.ability) or pick.kind or "?") .. ":" .. tostring(pick.slot or pick.index or 0)
end

local function finish_shopping(reason)
	buyer.done = true
	buyer.active = nil
	B.shop_done_at = os.clock()
	B.shop_finish_why = reason
	pcall(B.history_note)
	local sh = __require("assets.dc_shared")
	local eid = (dialog and dialog.entindex) or (sh and sh.shop_entindex) or -1
	Config.WriteString("dc_shared", "shop_done", tostring(eid))
	local extra = reason and (" (" .. reason .. ")") or ""
	local g_end = gold()
	pcall(B.record_departure, g_end)
	Log.Write("[Build] Лавка завершена, золото: " .. tostring(g_end) .. extra)
	local nb, ns, sk = 0, 0, {}
	for _ in pairs(buyer.bought_at or {}) do nb = nb + 1 end
	nb = math.max(nb, buyer.j_bought or 0)
	for k in pairs(buyer.skip or {}) do
		ns = ns + 1
		if ns <= 10 then sk[#sk + 1] = tostring(k) end
	end
	local st = shop.state
	local summary = string.format("gold %s -> %s, rerolls %d paid + %d free, bought %d, skipped %d [%s], empty sockets %s, swaps %d%s",
		type(buyer.j_g0) == "number" and string.format("%.0f", buyer.j_g0) or "?", type(g_end) == "number" and string.format("%.0f", g_end) or "?",
		math.floor(buyer.rerolls or 0), math.floor(buyer.free_rerolls or 0), nb, ns, table.concat(sk, " "),
		st and tostring(st.empty_sockets or 0) or "?", math.floor(buyer.swaps or 0), extra)
	Log.Write("[Build] Итог лавки: " .. summary)
	if sh and sh.jlog then pcall(sh.jlog, "j_shop", "round", tostring(sh.round_num or "?"), summary) end
	buyer.j_g0 = nil
end

local function force_read_shop(t, light)
	if shop.read_t and t - shop.read_t < 0.2 then return end
	if light then
		if shop.light_t and t - shop.light_t < 0.2 then return end
		shop.light_t = t
	else
		shop.read_t = t
		shop.next = t + 1.0
	end
	local profile_started = shop.profile_start()
	read_shop(buyer.skip["life:0"], light)
	shop.profile_finish("read", profile_started)
end

local function log_shop_plan(money)
	if buyer.plan_logged then return end
	buyer.plan_logged = true
	buyer.j_g0 = buyer.j_g0 or money
	local v = shop.view
	local src = (v and v.data and (v.data.games or 0) >= 12)
		and string.format("stats:%dg", math.floor(v.data.games)) or "offline_plan"
	local items = {}
	for i, p in ipairs(shop.picked or {}) do
		local nm = p.item or (p.aug and p.aug.ability) or p.kind or "?"
		local da_txt = (p.discount ~= nil or p.augments ~= nil) and string.format(",disc=%d,augs=%d", math.floor(tonumber(p.discount) or 0), #(p.augments or {})) or ""
		items[#items + 1] = string.format("%d)%s[%s,c=%d,net=%+d%s]", i, (nm:gsub("^item_", "")), tostring(p.tag or ""), math.floor(p.cost or 0), math.floor(p.net or 0), da_txt)
	end
	local save_txt = ""
	if shop.save_target then
		local st_tag = shop.save_target.kind == "craft" and "рецепт " or ""
		save_txt = string.format(" | копим на %s%s (%d/%d)", st_tag, (shop.save_target.item or "?"):gsub("^item_", ""), math.floor(money), math.floor(shop.save_target.cost or 0))
	end
	local craft_txt = ""
	local crs = shop.specials and shop.specials.crafts or {}
	if #crs > 0 then
		local cn = {}
		for _, cr in ipairs(crs) do
			cn[#cn + 1] = string.format("%s(%dg)", (cr.item or "recipe"):gsub("^item_", ""), math.floor(cr.cost or 0))
		end
		craft_txt = " | craft: " .. table.concat(cn, ",")
	end
	local cap_n = B.owned_cap_count(shop.state)
	local off_n = #(shop.offers or {})
	local gnote = money == 0 and ("/" .. tostring(B.last_gold_src or "?")) or ""
	local ph = B.build_phase(shop.state, shop.view)
	local ph_ru = ph == "affixes" and "примочки" or (ph == "upgrade" and "апгрейд" or "сбор")
	local lf = shop.specials and shop.specials.life
	local life_txt = lf and string.format(" | life %d/%d %dg", math.floor(lf.filled or 0), math.floor(lf.total or 0), math.floor(lf.price or 0)) or " | life -"
	Log.Write(string.format("[Build] План (%s, gold=%d%s, offers=%d, items=%d/%d [%s], lam=%.2f): %s%s%s%s",
		src, math.floor(money), gnote, math.floor(off_n), math.floor(cap_n), math.floor(B.max_items_cap()), ph_ru, shop.lambda or 0.95,
		#items > 0 and table.concat(items, " ") or "копить", save_txt, craft_txt, life_txt))
end

B.hist = {}
function B.history_key()
	local t = os.clock()
	local kc = B.hist_kc
	if kc and t < kc.at then return kc.key end
	local hk = hero_key()
	local key = (hk and hk ~= "") and (hk .. "_" .. tostring(B.match_difficulty())) or nil
	B.hist_kc = {at = t + 2, key = key}
	return key
end

function B.history_rec(key)
	local r = B.hist[key]
	if r then return r end
	r = {}
	local ok, raw = pcall(Config.ReadString, "dc_build_results", key, "")
	if ok and type(raw) == "string" then
		for id, n, w in raw:gmatch("([%w_]+),(%d+),(%d+);") do r[id] = {tonumber(n), tonumber(w)} end
	end
	B.hist[key] = r
	return r
end

function B.history_note()
	if not (ui.build_history and ui.build_history:Get()) then return end
	local ok, mid = pcall(GameRules.GetMatchID)
	mid = ok and tostring(mid or 0) or "0"
	local key, hero = B.history_key(), Heroes.GetLocal()
	if mid == "0" or not key or not hero then return end
	local owned = {}
	for i = 0, 5 do
		local it = NPC.GetItemByIndex(hero, i)
		local id = it and Ability.GetName(it)
		if id and ITEM_DATA[id] then owned[id] = true end
	end
	B.hist_pending = {mid = mid, key = key, owned = owned}
	local sh = __require("assets.dc_shared")
	if sh then sh.finish_build = B.finish_history end
end

function B.finish_history(outcome)
	local p = B.hist_pending
	if not p or (outcome ~= "win" and outcome ~= "loss") then return end
	B.hist_pending = nil
	local ok_m, cur_mid = pcall(GameRules.GetMatchID)
	cur_mid = ok_m and tostring(cur_mid or 0) or "0"
	if cur_mid ~= "0" and cur_mid ~= p.mid then return end
	local ok_l, last = pcall(Config.ReadString, "dc_build_results", "last", "")
	if ok_l and last == p.mid then return end
	local r = B.history_rec(p.key)
	p.owned._total = true
	for id in pairs(p.owned) do
		local row = r[id] or {0, 0}
		row[1], row[2] = row[1] + 1, row[2] + (outcome == "win" and 1 or 0)
		r[id] = row
	end
	local parts = {}
	for id, row in pairs(r) do parts[#parts + 1] = id .. "," .. row[1] .. "," .. row[2] .. ";" end
	Config.WriteString("dc_build_results", p.key, table.concat(parts))
	Config.WriteString("dc_build_results", "last", p.mid)
	Log.Write(string.format("[Build] История сборок: %s, %s, предметов %d", p.key, outcome, #parts - 1))
end

function B.history_mult(name, mult)
	if not (ui.build_history and ui.build_history:Get()) then return mult end
	local key = B.history_key()
	local r = key and B.history_rec(key)
	local row, tot = r and r[name], r and r._total
	if not (row and tot and row[1] >= 4 and tot[1] >= 6) then return mult end
	local delta = row[2] / row[1] - tot[2] / tot[1]
	return mult * (1 + B.clamp(delta * 0.3, -0.06, 0.06))
end

function B.special_live(pick)
	local pn = pick.panel
	if not pn then return true end
	local ok, gone = pcall(function()
		if not pn:IsValid() then return false end
		return pn:HasClass("Purchased") or pn:HasClass("SoldOut") or (pick.kind == "offer" and pn:HasClass("Owned"))
	end)
	return not (ok and gone)
end

function B.last_shop_check(t, money, final_s)
	if money < 1500 or not buyer.visit or buyer.rechecked == buyer.visit then return false end
	if not final_s and (shop.save_target or not B.underbuilt(money)) then return false end
	buyer.rechecked = buyer.visit
	cached["Currency"], cached["ShopFrame"], cached["BasicItemsContainer"], shop.read_t = nil, nil, nil, nil
	buyer.plan_logged, buyer.next, shop.next = false, t + 0.38, 0
	Log.Write(string.format("[Build] %s: ещё раз читаю лавку перед уходом (золото %d, карточек %d)",
		final_s and "Финал" or "Есть свободные слоты", math.floor(money), #(shop.offers or {})))
	return true
end

function B.draw_plan_panel(fr)
	local now = os.clock()
	local pc = B._plan_pc
	if not pc or now >= pc.at then
		local ru = language_code == "ru"
		local money = shop.money or 0
		local st = shop.state
		local rows = {}
		rows[1] = string.format(ru and "золото %d · предметы %d/%d · рероллы %d + %d беспл." or "gold %d · items %d/%d · rerolls %d + %d free",
			math.floor(money), math.floor(st and B.owned_cap_count(st) or 0), math.floor(B.max_items_cap()),
			math.floor(buyer.rerolls or 0), math.floor(buyer.free_rerolls or 0))
		local sv = shop.save_target
		if sv and (sv.cost or 0) > 0 then
			rows[#rows + 1] = string.format(ru and "копим: %s %d/%d (%d%%)" or "saving: %s %d/%d (%d%%)",
				(tostring(sv.item or sv.kind or "?"):gsub("^item_", "")), math.floor(money), math.floor(sv.cost),
				math.floor(math.min(1, money / sv.cost) * 100))
		end
		for i, p in ipairs(shop.picked or {}) do
			if i > 8 then break end
			local nm = p.item or (p.aug and p.aug.ability) or p.kind or "?"
			rows[#rows + 1] = string.format("%d) %s · %s · %dg · %+d", i, (tostring(nm):gsub("^item_", "")),
				tostring(p.tag or p.kind or "-"), math.floor(p.cost or p.price or 0), math.floor(p.net or 0))
		end
		if #(shop.picked or {}) == 0 then rows[#rows + 1] = ru and "план: нет выгодных покупок" or "plan: nothing worth buying" end
		local sk = 0
		for _ in pairs(buyer.skip or {}) do sk = sk + 1 end
		if sk > 0 then rows[#rows + 1] = string.format(ru and "пропущено: %d" or "skipped: %d", sk) end
		if buyer.done and B.shop_finish_why then rows[#rows + 1] = (ru and "итог: " or "done: ") .. tostring(B.shop_finish_why) end
		local w = 0
		for _, r in ipairs(rows) do w = math.max(w, measure(12, r).x) end
		pc = {at = now + 0.5, rows = rows, w = math.min(440, w + 20), title = ru and "РЕШЕНИЯ ЛАВКИ" or "SHOP DECISIONS"}
		B._plan_pc = pc
	end
	local h = 30 + #pc.rows * 16
	local x = fr.x - pc.w - 14
	local y = fr.y
	if x < 8 then x, y = fr.x, fr.y + fr.h + 8 end
	Render.FilledRect(Vec2(x, y), Vec2(x + pc.w, y + h), Color(16, 16, 20, 225), 6, Enum.DrawFlags.RoundCornersAll)
	Render.Text(font, 13, pc.title, Vec2(x + 10, y + 7), Color(235, 195, 110, 255))
	for i, r in ipairs(pc.rows) do
		Render.Text(font, 12, r, Vec2(x + 10, y + 12 + i * 16), Color(215, 215, 222, 255))
	end
end

local function auto_buy()
	local t = os.clock()
	if buyer.sale and B.settle_swap(t) then return end
	if buyer.socket then
		local sh_s = __require("assets.dc_shared")
		if sh_s then sh_s.shop_active_at = t end
		socket_step()
		return
	end
	if buyer.done or t < buyer.next then return end

	local money = gold()
	B.wr_settle()

	if buyer.reroll_wait then
		local rw = buyer.reroll_wait
		force_read_shop(t)
		local cur_sig_shop = B.shop_signature()
		local gold_dropped = money < rw.gold
		local paid_synced = (rw.cost or 0) <= 0 or gold_dropped or t >= rw.until_t
		if (cur_sig_shop ~= rw.sig and paid_synced) or gold_dropped then
			B.wr_end(cur_sig_shop ~= rw.sig and "rerolled" or "unverified")
			local spent = math.max(0, rw.gold - money)
			if (rw.cost or 0) == 0 and spent == 0 then
				buyer.free_rerolls = (buyer.free_rerolls or 0) + 1
				Log.Write(string.format("[Build] Бесплатный реролл лавки #%d (осталось %d)", buyer.free_rerolls, math.floor(money)))
			else
				buyer.rerolls = (buyer.rerolls or 0) + 1
			B.shop_rerolls_done = buyer.rerolls
				Log.Write(string.format("[Build] Реролл лавки #%d за %d (осталось %d)", buyer.rerolls, math.floor(spent), math.floor(money)))
			end
			buyer.reroll_wait = nil
			buyer.gold = nil
			buyer.skip = {["life:0"] = buyer.skip["life:0"]}
			for fk in pairs(buyer.card_fail or {}) do buyer.skip[fk] = true end
			buyer.scroll_buys = nil
			buyer.pin_tries = {}
			buyer.misses = 0
			buyer.plan_logged = false
			buyer.next = t + 0.35
			return
		elseif t < rw.until_t + (rw.way == 1 and 0.8 or 0) then
			buyer.next = t + 0.30
			return
		elseif rw.way == 1 then
			rw.way = 2
			rw.until_t = t + 1.15
			B.wr_end("unverified")
			B.wr_reroll(2)
			buyer.next = t + 0.65
			return
		else
			B.wr_end("unverified")
			buyer.reroll_wait = nil
			buyer.reroll_blocked = true
			Log.Write("[Build] Реролл лавки не обновил товары — завершаем визит")
		end
	end

	if buyer.gold ~= nil then
		local free_craft_ok = false
		if buyer.craft_expect and (buyer.craft_expect.price or 0) == 0 then
			local ce0 = buyer.craft_expect
			local got0 = (not ce0.unknown) and ce0.item and (B.count_owned(ce0.item) > (ce0.before or 0))
			local sig0 = ce0.unknown and (B.inv_signature() ~= ce0.sig)
			if got0 or sig0 then free_craft_ok = true end
		end
		if money < buyer.gold or free_craft_ok then
			local spent = math.max(0, buyer.gold - money)
			local bought_life = buyer.key == "life:0"
			local ce = buyer.craft_expect
			buyer.craft_expect = nil
			if ce then
				local got_item = (not ce.unknown) and ce.item and (B.count_owned(ce.item) > (ce.before or 0))
				local sig_changed = B.inv_signature() ~= ce.sig
				local price_ok = ((ce.price or 0) == 0 and spent == 0)
					or ((ce.price or 0) > 0 and math.abs(spent - ce.price) <= math.max(80, ce.price * 0.25))
				if (not ce.unknown and not got_item) or (ce.unknown and (not sig_changed or not price_ok)) then
					B.wr_end("unverified", true)
					if B.DISASM_FOR[ce.item] and B.unlock_reserved_parts(t, ce.item) then
						Log.Write("[Build] craft " .. tostring(ce.item) .. ": части заблокированы — включаем сборку и ждём")
						buyer.skip[ce.key or buyer.key or "?"] = true
						buyer.misses, buyer.way, buyer.gold = 0, 1, nil
						force_read_shop(t)
						buyer.next = t + 0.80
						return
					end
					Log.Write(string.format("[Build] СТОП craft: списано %dg (ожидалось %dg), но %s не появился в инвентаре — отключаем craft в этой лавке!",
						math.floor(spent), math.floor(ce.price or 0), tostring(ce.item or "?")))
					buyer.skip[ce.key or buyer.key or "?"] = true
					buyer.craft_disabled = true
					buyer.misses, buyer.way, buyer.gold = 0, 1, nil
					force_read_shop(t)
					buyer.next = t + 0.50
					return
				end
			end
			if ce and ce.item and not ce.unknown then
				B.craft_ok = B.craft_ok or {}
				B.craft_ok[ce.item] = true
				if B.craft_fail then B.craft_fail[ce.item] = nil end
			end
			local rr_c = shop.specials and shop.specials.reroll
			local exp_c = buyer.active and (buyer.active.cost or buyer.active.price)
			if not buyer.active then exp_c = buyer.expect_price end
			local shop_rerolled = false
			if rr_c and rr_c > 0 and math.abs(spent - rr_c) <= 2 and exp_c then
				if math.abs(spent - exp_c) >= 20 then
					shop_rerolled = true
				elseif buyer.shop_sig then
					force_read_shop(t)
					local old_set, fresh = {}, 0
					for e in buyer.shop_sig:gmatch("[^|]+") do old_set[(e:gsub(":[^:]*$", ""))] = true end
					for e in B.shop_signature():gmatch("[^|]+") do
						if not old_set[(e:gsub(":[^:]*$", ""))] then fresh = fresh + 1 end
					end
					shop_rerolled = fresh >= 2
				end
			end
			if shop_rerolled then
				B.wr_end("accidental_reroll")
				buyer.pending_tool = nil
				Log.Write(string.format("[Build] Списано %dg (= цена реролла %dg вместо %s) — обновляем витрину лавки",
					math.floor(spent), math.floor(rr_c), tostring(buyer.last_part_name or buyer.key or "?")))
				if not buyer.active and buyer.last_kind == "scroll" then buyer.socket = nil end
				if buyer.key then buyer.skip[buyer.key] = true end
				buyer.acc_rerolls = (buyer.acc_rerolls or 0) + 1
				buyer.shop_sig = nil
				if buyer.acc_rerolls >= 2 then
					buyer.misses, buyer.way, buyer.gold = 0, 1, nil
					finish_shopping("лишние рероллы вместо покупки")
					return
				end
				buyer.misses, buyer.way, buyer.gold = 0, 1, nil
				force_read_shop(t)
				buyer.next = t + 0.45
				return
			end
			if buyer.pending_tool then
				local job = buyer.pending_tool
				buyer.pending_tool = nil
				buyer.skip[buyer.key] = true
				if spent == job.price then
					job.ready, job.deadline = t + 0.35, t + 5
					buyer.tool_job = job
				elseif grid_open() then
					B.schedule_close_grid(t, 0.1)
				end
			end
			B.wr_end("spent", true, spent)
			if not buyer.active and buyer.key and buyer.last_kind == "offer" then buyer.skip[buyer.key] = true end
			if not buyer.active and buyer.key and buyer.last_kind == "scroll" then
				buyer.scroll_buys = buyer.scroll_buys or {}
				local sb = buyer.scroll_buys[buyer.key] or {n = 0}
				sb.n, sb.price = sb.n + 1, buyer.expect_price
				buyer.scroll_buys[buyer.key] = sb
			end
			if buyer.last_mode then B.preferred_buy_way = buyer.last_mode end
			Log.Write(string.format("[Build] Куплено %s за %d (осталось %d%s)",
				buyer.last_part_name or buyer.key or "?", math.floor(spent), math.floor(money),
				buyer.active and buyer.active.partial and ", часть" or ""))
			buyer.misses, buyer.way = 0, 1
			buyer.j_bought = (buyer.j_bought or 0) + 1
			buyer.gold = nil
			if bought_life then
				buyer.skip["life:0"] = true
				buyer.plan_logged = false
			end
			if buyer.active then
				buyer.active.wait_ui_until = t + 1.8
				buyer.active.last_spent_at = t
				buyer.active.sig_after = B.inv_signature()
				if buyer.active.partial then
					if buyer.active.item then
						buyer.crafted_items = buyer.crafted_items or {}
						buyer.crafted_items[buyer.active.item] = true
						B.crafted_items = buyer.crafted_items
					end
					buyer.active = nil
				end
			end
			B._held_rel_c = nil
			force_read_shop(t)
			buyer.next = t + (bought_life and 0.55 or 0.30)
			return
		else
			B.wr_end("failed", true)
			buyer.misses = buyer.misses + 1
			buyer.way = buyer.way + 1
			buyer.gold = nil
			local cf_item = buyer.craft_expect and buyer.craft_expect.item
			buyer.craft_expect = nil
			if buyer.active and buyer.last_mode and buyer.last_mode ~= 4 then B.preferred_buy_way = 4 end
			local tool_failed = buyer.pending_tool ~= nil
			buyer.pending_tool = nil
			local max_way = tool_failed and 1 or buyer.active and 4 or (buyer.last_kind == "craft" and 4 or 2)
			if buyer.way > max_way then
				local pinfo = buyer.last_part_name and string.format(" (id=%s, free=%d)", tostring(ITEM_IDS[buyer.last_part_name]), B.free_total_slots()) or ""
				Log.Write("[Build] Не удалось купить " .. tostring(buyer.last_part_name or buyer.key) .. pinfo .. ", пропуск")
				if buyer.active and buyer.active.partial and buyer.active.last_part_idx ~= nil then
					buyer.skip[(buyer.key or "?") .. ":p" .. tostring(buyer.active.last_part_idx)] = true
				else
					buyer.skip[buyer.key or "?"] = true
				end
				if buyer.active and buyer.key then
					local fk = (buyer.active.partial and buyer.active.last_part_idx ~= nil) and (buyer.key .. ":p" .. tostring(buyer.active.last_part_idx)) or buyer.key
					buyer.card_fail = buyer.card_fail or {}
					buyer.card_fail[fk] = true
				end
				if buyer.key == "life:0" then buyer.misses = math.max(0, buyer.misses - 2) end
				if cf_item then B.craft_fail = B.craft_fail or {} B.craft_fail[cf_item] = (B.craft_fail[cf_item] or 0) + 1 end
				buyer.way = 1
				buyer.active = nil
			elseif buyer.active then
				buyer.active.last_part_idx = nil
				buyer.active.wait_ui_until = 0
			end
		end
	end

	buyer.next = t + 0.70
	if buyer.misses >= 11 then
		finish_shopping("слишком много отказов")
		return
	end

	if B.disassemble_duals_for_trident(t) then
		buyer.next = t + 0.45
		return
	end

	if buyer.active then
		local act = buyer.active
		local function pin_partial(offer)
			buyer.crafted_items = buyer.crafted_items or {}
			buyer.crafted_items[act.item] = true
			if not (ui.auto_pin and ui.auto_pin:Get() and not offer.pinned and offer.slot ~= nil) then return false end
			if not B.send_lock_item(offer.slot, offer.item, true) then return false end
			offer.pinned = true
			buyer.pin_tries = buyer.pin_tries or {}
			buyer.pin_tries[string.format("slot:%d:%s:1", math.floor(offer.slot), offer.item)] = 1
			shop.next = 0
			buyer.pin_next = t + 0.45
			return true
		end
		force_read_shop(t, true)
		if B.count_owned(act.item) > act.before_count then
			Log.Write(string.format("[Build] Собрано полностью: %s (%.1fs, free %d)", tostring(act.item), t - (act.started or t), B.free_total_slots()))
			buyer.active = nil
			B.sockets_full_sig = nil
			buyer.next = t + 0.35
			return
		end
		local offer = B.find_offer(act.slot, act.item)
		if not offer then
			Log.Write("[Build] Карточка завершена/закрыта: " .. tostring(act.item))
			buyer.active = nil
			buyer.next = t + 0.35
			return
		end
		if act.last_part_idx ~= nil and t < (act.wait_ui_until or 0) then
			for _, pt in ipairs(offer.parts or {}) do
				if pt.index == act.last_part_idx and not pt.owned then
					buyer.next = t + 0.25
					return
				end
			end
			act.last_part_idx = nil
		end
		local next_part = B.next_unowned_part(offer, act.last_part_idx, act.partial and money or nil)
		if not next_part then
			local still_missing = act.partial and B.next_unowned_part(offer, nil, nil) or nil
			if still_missing then
				if pin_partial(offer) then
					Log.Write(string.format("[Build] Куплена часть %s — закрепили карточку для докрафта (осталось %d)",
						(act.item or "?"):gsub("^item_", ""), math.floor(money)))
				end
			elseif not act.partial then
				Log.Write("[Build] Все части куплены: " .. tostring(act.item))
			end
			buyer.active = nil
			buyer.next = t + 0.50
			return
		end
		if next_part.price and next_part.price > money then
			Log.Write(string.format("[Build] Не хватило золота дособрать %s (%s стоит %d, есть %d) — закрепляем",
				tostring(act.item), tostring(next_part.item), math.floor(next_part.price), math.floor(money)))
			pin_partial(offer)
			buyer.skip[pick_key(offer)] = true
			buyer.active = nil
			return
		end
		if t - act.started > 18 then
			Log.Write("[Build] Таймаут сборки карточки " .. tostring(act.item))
			buyer.skip[pick_key(offer)] = true
			buyer.active = nil
			return
		end
		buyer.key = pick_key(offer)
		buyer.last_part_name = next_part.item or ("part#" .. tostring(next_part.index))
		local ok_s, sent, mode = send_purchase(offer, buyer.way, next_part)
		if ok_s and sent then
			act.last_part_idx = sent.index
			act.price = sent.price
			buyer.last_mode = mode
			buyer.gold, buyer.shop_sig = money, B.shop_signature()
		else
			buyer.skip[buyer.key] = true
			buyer.active = nil
		end
		return
	end

	if not buyer.plan_logged then
		local tries = buyer.zero_gold_tries or 0
		if tries < 2 and (money == 0 or #(shop.offers or {}) == 0) then
			cached["Currency"], cached["ShopFrame"], cached["BasicItemsContainer"], B._gold_zero_until, shop.read_t = nil, nil, nil, nil, nil
			force_read_shop(t)
			money = gold()
			if money == 0 or #(shop.offers or {}) == 0 then
				buyer.zero_gold_tries = tries + 1
				buyer.next = t + 0.55
				return
			end
		end
	end
	force_read_shop(t)
	money = shop.money or gold()
	log_shop_plan(money)

	local cur_sig = B.inv_signature()
	local final_s = B.is_final_shop()
	local sh_act = __require("assets.dc_shared")
	local life = shop.specials and shop.specials.life
	if life and type(life.filled) == "number" then
		sh_act.wr_life, sh_act.wr_life_at = life.filled, GameRules.GetGameTime()
	end
	local life_key = life and pick_key(life) or "life:0"
	local want_max_life = (ui.max_lives:Get() or B.boss_lives_only()) and life and life.price and life.price > 0 and not buyer.skip[life_key]
	local can_buy_life = want_max_life and money >= life.price
	local pick
	if can_buy_life and B.life_urgent(life) then
		pick = life
	end
	if not pick and not buyer.craft_disabled then
		for _, p in ipairs(shop.picked or {}) do
			if p.kind == "craft" and (p.cost or p.price or 0) == 0 and not p.unknown_craft and not buyer.skip[pick_key(p)] then
				pick = p
				break
			end
		end
	end
	if not pick then
		for i, p in ipairs(shop.picked or {}) do
			local k = pick_key(p)
			if not buyer.skip[k] and p.kind ~= "life" then
				if p.kind == "craft" and (p.cost or 0) <= money then
					if buyer.craft_disabled then
						buyer.skip[k] = true
					else
						pick = p
						break
					end
				elseif p.kind == "scroll" and buyer.scroll_buys and buyer.scroll_buys[k]
					and (buyer.scroll_buys[k].n >= 2 or buyer.scroll_buys[k].price == p.price) then
				elseif p.kind == "scroll" and p.relic_need and not B.held_relics()[p.relic_need] then
				elseif p.kind == "scroll" and B.sockets_full_sig and B.sockets_full_sig == cur_sig and not (shop.state and (shop.state.empty_sockets or 0) > 0) then
					buyer.skip[k] = true
					Log.Write("[Build] Пропуск свитка (нет пустых сокетов)")
				elseif p.parts and p.slot ~= nil then
					local need_gold = math.max(p.cost or 0, p.parts_sum or 0)
					local buyable, why_no = B.all_parts_buyable(p)
					local fits, free_tot = B.slots_can_fit(p)
					local owned_all = math.max(B.card_part_counts(p), B.effective_owned_parts(p, shop.counts))
					local has_pair = B.owned_pair_upgrade(p.item, shop.counts or {}, shop.view) ~= nil
					if not B.cap_allows(p.item, owned_all, shop.state, p.is_core, p.cost, has_pair, p.pinned, shop.view, p.orb) then
						buyer.skip[k] = true
						Log.Write(string.format("[Build] Пропуск %s: лимит предметов (%d/%d, только апгрейды)",
							tostring(p.item):gsub("^item_", ""), math.floor(B.owned_cap_count(shop.state)), math.floor(B.max_items_cap())))
					elseif not buyable then
						buyer.skip[k] = true
						Log.Write("[Build] Пропуск " .. tostring(p.item) .. ": " .. tostring(why_no))
					elseif money < need_gold then
						buyer.skip[k] = true
					elseif not fits then
						buyer.skip[k] = true
						Log.Write(string.format("[Build] Пропуск %s: мало слотов (свободно %d)", tostring(p.item), math.floor(free_tot or 0)))
					else
						pick = p
						break
					end
				elseif (p.cost or 0) <= money then
					local is_equip_lto = p.kind == "offer" and p.item
						and p.item ~= "item_aghanims_shard"
						and not p.item:find("^item_dark_carnival_relic_")
						and not TOOL_GOLD[p.item]
					local lto_pair = is_equip_lto and B.owned_pair_upgrade(p.item, shop.counts or {}, shop.view) ~= nil
					if is_equip_lto and not B.cap_allows(p.item, 0, shop.state, p.is_core, p.cost, lto_pair, false, shop.view, p.orb) then
						buyer.skip[k] = true
						Log.Write(string.format("[Build] Пропуск LTO %s: лимит предметов (%d/%d, только апгрейды)",
							tostring(p.item):gsub("^item_", ""), math.floor(B.owned_cap_count(shop.state)), math.floor(B.max_items_cap())))
					elseif is_equip_lto and B.free_total_slots() < 1 then
						buyer.skip[k] = true
						Log.Write("[Build] Пропуск LTO " .. tostring(p.item) .. ": нет свободных слотов (9/9)")
					else
						pick = p
						break
					end
				end
			end
		end
	end
	if can_buy_life and not pick then pick = life end

	if not pick then
		local best_pin, best_pm
		for _, o in ipairs(shop.offers or {}) do
			local k = pick_key(o)
			if o.item and o.parts and o.slot ~= nil and not buyer.skip[k] and not B.NEVER_BUY[o.item] and not B.excluded(o.item) and B.count_owned(o.item) == 0 then
				local owned_all, owned_real = B.card_part_counts(o)
				local eff_owned = math.max(owned_all, B.effective_owned_parts(o, shop.counts))
				local started = owned_real > 0 or (buyer.crafted_items and buyer.crafted_items[o.item] == true)
				local curse_bad = (o.aug_fit == "curse") and not o.is_core
				if (o.pinned or started) and not curse_bad and ((o.mult or 0) >= 0.80 or o.is_ach_relic or o.is_ach_relic_part) then
					local need_gold = math.max(o.cost or 0, o.parts_sum or 0)
					local has_pair = B.owned_pair_upgrade(o.item, shop.counts or {}, shop.view) ~= nil
					if need_gold > 0 and money >= need_gold
						and B.cap_allows(o.item, eff_owned, shop.state, o.is_core, o.cost, has_pair, o.pinned, shop.view, o.orb)
						and B.all_parts_buyable(o) and B.slots_can_fit(o) then
						local pm = (started and 2.0 or 0) + (o.is_core and 1.0 or 0) + (o.mult or 0)
						if not best_pin or pm > best_pm then best_pin, best_pm = o, pm end
					end
				end
			end
		end
		if best_pin then
			pick = best_pin
			Log.Write(string.format("[Build] Покупаем закреплённый/начатый %s за %dg (items=%d/%d)",
				(pick.item or "?"):gsub("^item_", ""), math.floor(pick.cost or 0),
				math.floor(B.owned_cap_count(shop.state)), math.floor(B.max_items_cap())))
		end
	end

	local last_life = want_max_life and not life.unknown and (life.total or 0) > 0 and (life.filled or 0) <= 1
	local saving_last_life = (not final_s) and last_life and life.price and money < life.price
		and money >= life.price * 0.75 and (life.price - money) <= 1000
	if pick and saving_last_life and pick.kind ~= "life" and pick.kind ~= "craft" then
		if B.manage_pins(money) then
			if sh_act then sh_act.shop_active_at = t end
			buyer.next = t + 0.45
			return
		end
		finish_shopping(string.format("копим %d/%d на последнюю жизнь", math.floor(money), math.floor(life.price)))
		return
	end

	if not pick then
		if not saving_last_life and B.try_swap_weak_slot and B.try_swap_weak_slot(money, final_s, t) then
			if sh_act then sh_act.shop_active_at = t end
			buyer.next = t + 0.65
			return
		end
		if not saving_last_life then
			local p_offer, p_part = B.pick_partial_craft(money)
			if p_offer and p_part then
				local pk = pick_key(p_offer)
				if pk ~= buyer.key then buyer.way = 1 end
				buyer.key = pk
				buyer.active = {
					item = p_offer.item,
					slot = p_offer.slot,
					started = t,
					before_count = B.count_owned(p_offer.item),
					last_part_idx = nil,
					wait_ui_until = 0,
					partial = true,
				}
				buyer.last_part_name = p_part.item or ("part#" .. tostring(p_part.index))
				Log.Write(string.format("[Build] Пошаговый крафт %s: берём %s (%d/%d)",
					(p_offer.item or "?"):gsub("^item_", ""),
					(buyer.last_part_name):gsub("^item_", ""),
					math.floor(p_part.price or 0), math.floor(money)))
				local ok_s, sent, mode = send_purchase(p_offer, buyer.way, p_part)
				if ok_s and sent then
					if sh_act then sh_act.shop_active_at = t end
					buyer.active.last_part_idx = sent.index
					buyer.active.price = sent.price
					buyer.last_mode = mode
					buyer.gold, buyer.shop_sig = money, B.shop_signature()
					return
				else
					buyer.skip[pk .. ":p" .. tostring(p_part.index)] = true
					buyer.active = nil
				end
			end
		end

		if B.manage_pins(money) then
			if sh_act then sh_act.shop_active_at = t end
			buyer.next = t + 0.45
			return
		end

		local do_reroll, rcost = B.can_reroll(money, life, want_max_life)
		if do_reroll then
			local sig_before = B.shop_signature()
			if B.wr_reroll(1) then
				if sh_act then sh_act.shop_active_at = t end
				buyer.reroll_wait = {
					sig = sig_before,
					gold = money,
					cost = rcost,
					way = 1,
					until_t = t + 1.15,
				}
				buyer.next = t + 0.70
				return
			else
				buyer.reroll_blocked = true
			end
		end
		if B.last_shop_check(t, money, final_s) then return end
		local why = shop.save_target
			and string.format("копим на %s (%d%s)", (shop.save_target.item or "?"):gsub("^item_", ""),
				math.floor(shop.save_target.cost or 0), shop.save_target.pinned and ", закреплён" or "")
			or (final_s and "финальный закуп завершён" or "нет выгодных покупок")
		finish_shopping(why)
		return
	end

	if (pick.kind == "offer" or pick.kind == "scroll") and not B.special_live(pick) then
		buyer.skip[pick_key(pick)] = true
		Log.Write("[Build] Пропуск " .. tostring(pick.item or (pick.aug and pick.aug.ability) or pick.kind) .. ": карточка уже куплена или закрыта")
		buyer.next = t + 0.25
		return
	end
	if B.search_before_purchase(pick, money) then
		if sh_act then sh_act.shop_active_at = t end
		if B.manage_pins(money) then
			buyer.next = t + 0.45
			return
		end
		local sig_before = B.shop_signature()
		if B.wr_reroll(1) then
			Log.Write(string.format("[Build] Бесплатный поиск: откладываем %s (%dg), обновляем лавку",
				(tostring(pick.item):gsub("^item_", "")), math.floor(pick.cost or 0)))
			buyer.reroll_wait = {sig = sig_before, gold = money, cost = 0, way = 1, until_t = t + 1.15}
			buyer.next = t + 0.70
			return
		end
		buyer.reroll_blocked = true
	end
	if sh_act then sh_act.shop_active_at = t end

	local key = pick_key(pick)
	if key ~= buyer.key then buyer.way = 1 end
	buyer.key = key
	if pick.parts and pick.slot ~= nil then
		local is_part_step = (pick.kind == "part")
		buyer.active = {
			item = pick.item,
			slot = pick.slot,
			started = t,
			before_count = B.count_owned(pick.item),
			last_part_idx = nil,
			wait_ui_until = 0,
			partial = is_part_step,
		}
		local first_part = B.next_unowned_part(pick, nil, is_part_step and money or nil)
		buyer.last_part_name = first_part and (first_part.item or ("part#" .. tostring(first_part.index))) or pick.item
		local ok_s, sent, mode = send_purchase(pick, buyer.way, first_part)
		if ok_s and sent then
			buyer.active.last_part_idx = sent.index
			buyer.active.price = sent.price
			buyer.last_mode = mode
			buyer.gold, buyer.shop_sig = money, B.shop_signature()
		else
			Log.Write("[Build] Невозможно купить " .. key)
			buyer.skip[key] = true
			buyer.active = nil
		end
	else
		buyer.last_kind, buyer.expect_price = pick.kind, pick.cost or pick.price
		buyer.last_part_name = (pick.kind == "life" and (pick.tag or "life")) or pick.item or (pick.aug and pick.aug.ability) or pick.kind
		if pick.kind == "craft" then
			buyer.craft_expect = {
				key = key,
				item = pick.item,
				unknown = pick.unknown_craft == true,
				before = pick.item and B.count_owned(pick.item) or 0,
				sig = B.inv_signature(),
				price = pick.cost or pick.price or 0,
			}
		else
			buyer.craft_expect = nil
		end
		local ok_sv, record_sv = pcall(B.wr_sv_offer, pick)
		local ok_s = send_purchase(pick, buyer.way)
		if ok_s then
			if ok_sv and record_sv then pcall(record_sv) end
			buyer.gold, buyer.shop_sig = money, B.shop_signature()
		else
			Log.Write("[Build] Невозможно купить " .. key)
			buyer.skip[key] = true
			buyer.craft_expect = nil
			if pick.kind == "craft" and pick.item then B.craft_fail = B.craft_fail or {} B.craft_fail[pick.item] = (B.craft_fail[pick.item] or 0) + 1 end
		end
	end
end

local function in_mode()
	local tc = os.clock()
	if B._in_mode_t and tc < B._in_mode_t then return B._in_mode_v end
	local v = Engine.IsInGame() and Engine.GetLevelNameShort() == "camp"
	B._in_mode_v = v
	B._in_mode_t = tc + 0.25
	return v
end

local function refresh_shop()
	local now = os.clock()
	if shop.visit ~= (dialog and dialog.opened) then
		shop.visit, shop.next = dialog and dialog.opened, 0
		B._craft_box_c, B._craft_scan_next = nil, nil
	end
	if now < shop.next then return end
	if shop.read_t and now - shop.read_t < 0.2 then return end
	shop.read_t = now
	shop.next = now + 1.0
	local profile_started = shop.profile_start()
	read_shop(buyer.skip["life:0"])
	shop.profile_finish("read", profile_started)
end

function B.cancel_tool()
	if buyer.pending_tool then buyer.gold = nil end
	buyer.pending_tool, buyer.tool_job = nil, nil
	if buyer.socket and buyer.socket.tool_visit then buyer.socket = nil end
end

function build.OnUpdate()
	local p = B.orb_probe
	if p and not (ui.enable:Get() and in_mode()) then
		if p.phase ~= "restore" then p.phase, p.at = "restore", 0 end
		B.orb_probe_step(os.clock())
	end
	local cheats_on = ui.local_cheats and ui.local_cheats:Get() or false
	if cheats_on ~= B.cheats_state then
		if cheats_on or B.cheats_state ~= nil then B.local_cheats_apply(cheats_on) end
		B.cheats_state = cheats_on
	end
	if ui.orb_probe_req or ui.orb_auto_req then
		if not in_mode() then
			ui.orb_probe_req, ui.orb_auto_req = nil, nil
			Log.Write("[OrbProbe] не карта Dark Carnival (camp), кнопка пропущена")
		elseif not ui.enable:Get() then
			pcall(ui.enable.Set, ui.enable, true)
			Log.Write("[OrbProbe] Подсказки были выключены, включил для пробы")
		end
	end
	if not ui.enable:Get() or not in_mode() then B.wr_end("unverified") B.cancel_tool() return end
	local t_upd = os.clock()
	pcall(B.observe_combat, t_upd)
	local active_b = buyer.tool_job ~= nil or dialog ~= nil or buyer.socket ~= nil or B.close_grid_plan ~= nil
	if t_upd < (B._upd_next or 0) then return end
	B._upd_next = t_upd + (B.orb_probe and 0 or active_b and 0.08 or 0.14)
	shop.profile_enabled = ui.profile:Get()
	if ui.orb_probe_req then ui.orb_probe_req = nil; if not B.orb_probe then B.orb_probe_start(math.floor(ui.orb_cycles:Get()), ui.orb_delay:Get() / 1000) end end
	if ui.orb_auto_req then ui.orb_auto_req = nil; B.autotest_start(math.floor(ui.orb_cycles:Get())) end
	B.autotest_tick(t_upd)
	B.orb_pump_tick(t_upd)
	if B.orb_probe_step(t_upd) then return end
	recover_dialog()
	update_sockets()
	local is_shop = shop_open()
	if not (dialog and is_shop) then publish_npc_pick() end
	B.tick_close_grid()
	if selfplay_on() and t_upd >= (B._unlock_next or 0) then
		B._unlock_next = t_upd + 0.5
		if not B.unlock_reserved_parts(t_upd) and not is_shop and not B.trident_target(nil) then
			for dual in pairs(B.DUAL_SWORDS) do B.unlock_reserved_parts(t_upd, dual) end
		end
	end
	B.check_socket_moves(t_upd)
	if buyer.pending_tool or buyer.tool_job or (buyer.socket and buyer.socket.tool_visit) then
		if not selfplay_on() or not is_shop or not dialog or buyer.visit ~= dialog.opened
			or (buyer.socket and buyer.socket.tool_hero ~= Heroes.GetLocal()) then
			B.cancel_tool()
		elseif buyer.tool_job then
			local shared = __require("assets.dc_shared")
			if shared then shared.shop_active_at = t_upd end
			B.tool_step(t_upd)
			return
		end
	end
	if buyer.socket then socket_step() end
	local buying = is_shop and selfplay_on()
	if not buying or not dialog or buyer.visit ~= dialog.opened then B.wr_end("unverified", true) end
	if is_shop then
		refresh_shop()
		B._last_upd_t = t_upd
	end
	if buying then
		if buyer.visit ~= dialog.opened then
			buyer.visit, buyer.done, buyer.gold, buyer.key, buyer.misses, buyer.way, buyer.skip = dialog.opened, false, nil, nil, 0, 1, {}
			buyer.bought_at = {}
			buyer.j_bought = 0
			buyer.active, buyer.last_part_name, buyer.plan_logged, buyer.zero_gold_tries = nil, nil, false, 0
			buyer.j_g0 = nil
			buyer.craft_expect, buyer.craft_disabled = nil, false
			buyer.card_fail, buyer.scroll_buys, buyer.sale, buyer.sale_blocked = nil, nil, nil, nil
			for k in pairs(B.craft_fail or {}) do if tostring(k):find("^item_dc_craft_") then B.craft_fail[k] = nil end end
		buyer.swaps, buyer.next_swap_t = 0, 0
			buyer.rerolls, buyer.free_rerolls, buyer.reroll_wait, buyer.reroll_blocked = 0, 0, nil, false buyer.acc_rerolls = 0
			B.shop_rerolls_done = 0
			buyer.pin_tries, buyer.pin_next, buyer.last_mode = {}, 0, nil
			buyer.next = os.clock() + 0.65
			Config.WriteString("dc_shared", "shop_done", "")
		end
		auto_buy()
		B.try_auto_socket_loose(true)
	elseif selfplay_on() and not buyer.socket then
		B.try_auto_socket_loose(false)
		B.try_swap_backpack()
	end
end

function build.OnDraw()
	if not ui.enable:Get() or not in_mode() then return end
	B.img_budget = 4
	draw_sockets()
	recover_dialog()
	if not dialog then return end
	if shop_open() then
		if os.clock() - (B._last_upd_t or 0) > 0.35 then refresh_shop() end
		draw_shop()
	else
		draw_npc()
	end
end

B.TEAM = __require("assets.dc_team")
B.TEAM_AURAS = {
	item_pipe = {dup = 0.55, need_role = "SUPPORT_HEAL", also_role = "TANK_AURA", core_diff3 = true},
	item_crimson_guard = {dup = 0.55, need_role = "TANK_AURA", also_role = "SUPPORT_HEAL", core_diff3 = true},
	item_vladmir = {dup = 0.56, need_role = "SUPPORT_HEAL", also_role = "TANK_AURA", core_diff3 = true},
	item_guardian_greaves = {dup = 0.58, need_role = "SUPPORT_HEAL", core_diff3 = true, boots = true},
	item_assault = {dup = 0.62, need_role = "TANK_AURA", core_diff3 = true},
	item_shivas_guard = {dup = 0.66},
	item_veil_of_discord = {dup = 0.60, part_exempt = "item_bloodstone"},
	item_desolator = {dup = 0.64},
	item_ristuls_devotion = {dup = 0.64},
	item_boots_of_bearing = {dup = 0.62, family = "bearing"},
	item_dc_boots_of_bearing = {dup = 0.62, family = "bearing"},
	item_wraith_pact = {dup = 0.56, need_role = "SUPPORT_HEAL"},
}
B.SYNERGY_ITEMS = {
	spell = {
		item_octarine_core = true, item_kaya_and_sange = true, item_yasha_and_kaya = true,
		item_dc_trident = true, item_bloodstone = true, item_shivas_guard = true,
		item_ethereal_blade = true, item_refresher = true, item_ultimate_scepter = true,
		item_crellas_crozier = true, item_parasma = true, item_dagon_5 = true,
		item_dagon_4 = true, item_dagon_3 = true, item_veil_of_discord = true,
	},
	phys = {
		item_greater_crit = true, item_satanic = true, item_butterfly = true,
		item_mjollnir = true, item_bloodthorn = true, item_monkey_king_bar = true,
		item_skadi = true, item_assault = true, item_desolator = true,
		item_nullifier = true, item_silver_edge = true, item_berserkers_sabatons = true,
		item_treads_of_ermacor = true, item_slippers_of_the_abyss = true, item_swift_blink = true,
	},
	tank = {
		item_heart = true, item_shivas_guard = true, item_crimson_guard = true,
		item_pipe = true, item_eternal_shroud = true, item_blade_mail = true,
		item_assault = true, item_satanic = true, item_bloodstone = true,
		item_dc_giants_ring = true, item_ristuls_devotion = true, item_black_king_bar = true,
	},
	summon = {
		item_vladmir = true, item_assault = true, item_boots_of_bearing = true,
		item_dc_boots_of_bearing = true, item_octarine_core = true, item_refresher = true,
		item_conjurers_catalyst = true, item_dc_conjurers_catalyst = true,
		item_necronomicon_4 = true, item_necronomicon_3 = true, item_dc_ofrenda = true,
	},
}

function B.match_difficulty()
	return tonumber(STATS.read_difficulty()) or 1
end

function B.scan_ally_auras()
	local hero, now = Heroes.GetLocal(), os.clock()
	local cache = B._ally_aura_c
	if cache and cache.hero == hero and now < cache.expires then return cache.has, cache.size end
	local has, size = {}, 1
	if not hero or not Entity.IsEntity(hero) then return has, size end
	local team = Entity.GetTeamNum(hero)
	for _, ally in ipairs(Heroes.GetAll() or {}) do
		if ally ~= hero and Entity.IsEntity(ally) and Entity.GetTeamNum(ally) == team and not NPC.IsIllusion(ally) then
			size = size + 1
			for slot = 0, 8 do
				local item = NPC.GetItemByIndex(ally, slot)
				if item and Entities.Contains(item) then
					local name = Ability.GetName(item)
					local spec = B.TEAM_AURAS[name]
					if spec then has[name] = true end
					if spec and spec.family == "bearing" then
						has.item_boots_of_bearing, has.item_dc_boots_of_bearing = true, true
					elseif name == "item_mekansm" then
						has.item_guardian_greaves = true
					end
				end
			end
		end
	end
	B._ally_aura_c = {hero = hero, expires = now + 1, has = has, size = size}
	return has, size
end

function B.team_aura_wanted(name, prof, counts)
	local spec = B.TEAM_AURAS[name]
	if not spec or not spec.core_diff3 or B.match_difficulty() < 3 then return false end
	local has, size = B.scan_ally_auras()
	if size < 2 or has[name] or B.same_count(counts, name) > 0 then return false end
	if spec.boots then
		local branch = B.owned_boot_branch(counts)
		if (prof and prof.attacker) or (branch and branch ~= "arcane") then return false end
	end
	local hero = Heroes.GetLocal()
	if name == "item_assault" and prof and not prof.attacker and NPC.IsRanged(hero) then return false end
	local role, _, assigned = B.TEAM.roles(hero)
	return role == spec.need_role or (spec.also_role ~= nil and role == spec.also_role and not assigned[spec.need_role])
end

function B.team_aura_adjust(name, mult, tag, core, parent, prof, counts)
	local spec = B.TEAM_AURAS[name]
	if spec then
		local has = B.scan_ally_auras()
		if has[name] then
			if not spec.part_exempt or parent ~= spec.part_exempt then
				return mult * spec.dup, tag .. "+ally_dup", false
			end
		elseif B.team_aura_wanted(name, prof, counts) then
			return math.min(1.75, math.max(1.04, mult) + 0.40), tag .. "+team_aura", true
		end
	end
	return mult, tag, core
end

function B.ehp_survival_boost(name, mult, tag, owned)
	if B.SURVIVAL[name] and mult >= 0.85 and (owned or 0) == 0
		and B.match_difficulty() >= 3 and B.current_round() >= 4 then
		return mult + 0.30, tag .. "+ehp_chk"
	end
	return mult, tag
end

function B.run_vector()
	local hero, now = Heroes.GetLocal(), os.clock()
	local cache = B._run_vec_c
	if cache and cache.hero == hero and now < cache.expires then return cache.vec end
	local vec = {spell = 0, phys = 0, tank = 0, summon = 0}
	if not hero or not Entity.IsEntity(hero) then return vec end
	local function classify(id)
		local function has(words)
			for word in words:gmatch("%S+") do
				if id:find(word, 1, true) then return true end
			end
			return false
		end
		local function stat(key)
			return id:find("%f[%a]" .. key .. "%f[%A]") ~= nil
		end
		local spell = has("spell magic cooldown cdr cast_range aoe mana arcane octarine kaya intellect") or stat("int")
		if spell then vec.spell = vec.spell + 1 end
		if stat("agi") or has("agility attack crit cleave physical flak marksman")
			or (not spell and has("damage lifesteal")) then vec.phys = vec.phys + 1 end
		if has("armor health hp_ reflect shield resist regen tank block counter_helix berserkers_call") then
			vec.tank = vec.tank + 1
		end
		if has("ward summon totem illusion clone golem forge_spirit eidolon") then vec.summon = vec.summon + 1 end
	end
	for _, mod in ipairs(NPC.GetModifiers(hero) or {}) do
		local id = (Modifier.GetName(mod) or ""):lower()
		if id:find("relic") or id:find("souvenir") or id:find("dark_carnival_buff") then classify(id) end
	end
	local handles, inventory = {}, {}
	for slot = 0, 8 do
		local item = NPC.GetItemByIndex(hero, slot)
		if item then inventory[item] = true end
	end
	local prefix = "item_dark_carnival_affix_" .. hero_key():lower() .. "_"
	for idx, id in pairs(affix_set(handles)) do
		if id:sub(1, #prefix) == prefix or id:find("^item_dark_carnival_affix_item_") then
			local ent = handles[idx]
			local owner = ent and Entities.Contains(ent) and Entity.GetOwner(ent)
			if owner == hero or inventory[owner] then classify(id) end
		end
	end
	B._run_vec_c = {hero = hero, expires = now + 1.5, vec = vec}
	return vec
end

function B.run_synergy_mult(name, mult)
	if not name or mult < 0.90 then return mult end
	local vec = B.run_vector()
	local best, score = nil, 1
	for _, key in ipairs({"spell", "phys", "tank", "summon"}) do
		if vec[key] > score then best, score = key, vec[key] end
	end
	if best and B.SYNERGY_ITEMS[best][name] then
		return mult * (1 + math.min(0.14, 0.04 + (score - 2) * 0.025))
	end
	return mult
end

function build.OnGameEnd()
	B.wr_end("unverified")
	B.cancel_tool()
	if B.autotest then
		pcall(Engine.ExecuteCommand, "host_timescale 1")
		B.autotest_end("autotest: конец игры, стоп, host_timescale 1")
	end
	B.orb_probe, B.cheats_state = nil, nil
	B.room, B.cs_at = nil, nil
	B.orb_pump_total, B.orb_pump_cache, B.orb_pump_next, B.orb_pump_full_warn, B._dc_hud = nil, nil, nil, nil, nil
	B.orb_pump_lost, B.orb_pump_lost_at, B.orb_pump_nogain = nil, nil, nil
	B._ally_aura_c, B._run_vec_c = nil, nil
	B.income, B.departure, B.route, B._pair_log = nil, nil, nil, nil
	dialog, shop.offers, shop.picked, shop.save_target, shop.state, shop.view = nil, {}, nil, nil, nil, nil
	buyer.active, buyer.socket, buyer.done, buyer.gold, buyer.plan_logged = nil, nil, false, nil, false
	buyer.rerolls, buyer.free_rerolls, buyer.reroll_wait, buyer.reroll_blocked = 0, 0, nil, false buyer.acc_rerolls = 0
	B.shop_rerolls_done = 0
	B.swap_tried, B.swap_disabled, B.swap_fails, B.pending_swap, B.sockets_full_sig = {}, false, 0, nil, nil
	B.deferred_loose, B.last_inv_sig, B.inv_sig_changed_at = {}, nil, nil
	B.shop_done_at = nil
	B._in_mode_t, B._recover_next, B._upd_next, B._find_next = nil, nil, nil, nil
	B._shop_vis_t, B._shop_vis_v, B._npc_vis_t, B._npc_vis_v, B._npc_vis_p, shop._draw_c = nil, nil, nil, nil, nil, nil
	guide_cache = {at = 0}
	npc_view = {at = 0, cards = {}}
	B.seen_affixes, B.loose_queue, B.loose_grid_since, B.loose_next = nil, nil, nil, 0
	B.loose_open_tries, B.loose_open_next, B.close_grid_plan, B.match_seen_at = {}, 0, nil, nil
	B.slotted_affixes, B.shop_new_affixes = {}, {}
	B.loose_miss = {}
	B.socket_move, B.socket_check_at, B.socket_retry_at = nil, nil, nil
	B.locked_slots = {}
	B.bot_pins = {}
	B.bot_aug_pin = nil
	B.lock_pending = {}
	B._gold_panel, B._craft_box_c, B._craft_scan_next, B._last_upd_t = nil, nil, nil, nil
	B._gold_zero_until, B._inv_grid_c = nil, nil
	B._npc_bg, B._npc_bg_t = nil, nil
	buyer.crafted_items, buyer.unlock, buyer.disasm = {}, nil, nil
	local cf = nil
	for k, n in pairs(B.craft_fail or {}) do
		if not tostring(k):find("^item_dc_craft_") and not (B.craft_ok and B.craft_ok[k]) then
			cf = cf or {}
			cf[k] = math.min(n, 1)
		end
	end
	B.craft_fail = cf
	B.filled_socks, B.loose_fail, B.sock_hide_until = nil, nil, nil
	buyer.sale, buyer.sale_blocked = nil, nil
	B.crafted_items = buyer.crafted_items
	B._gm, B._plan_pref_hk, B._plan_prefs = nil, nil, nil
	B.bp_cache = nil
	Config.WriteString("dc_shared", "shop_done", "")
end

return build
end)()}

