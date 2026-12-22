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
		auto_pin_tip = "Saves cards needed for your build. When you reopen the shop, it only adds pins for unfinished items and key components. It never spends gold or removes pins during review.",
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
		auto_pin_tip = "Закрепляет нужные карточки сборки. При повторном открытии лавки только добавляет закрепы начатых предметов и важных компонентов. Золото не тратит, закрепы не снимает.",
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
PAGES.shop_ui = ui
do
	ui.enable = menu:Find("Enable") or menu:Switch("Enable", true, "\u{f0ad}")
	ui.enable:ForceLocalization(language_code == "ru" and "Включить" or "Enable")
	ui.enable:ToolTip(__tipwrap(S.enable_tip))
	ui.refresh_stats = menu:Find("Refresh Stats") or menu:Button("Refresh Stats", function() end)
	ui.refresh_stats:SetCallback(function()
		if STATS and STATS.force_refresh then STATS.force_refresh() end
	end)
	ui.refresh_stats:ForceLocalization(language_code == "ru" and "Обновить статистику" or "Refresh Stats")
	ui.refresh_stats:ToolTip(__tipwrap(language_code == "ru"
		and "Загрузить свежую статистику сборок и винрейтов."
		or "Re-download latest replay stats and item builds."))

	local ab_menu = PAGES.group(PAGES.shop, "Auto-Buy")
	ab_menu:ForceLocalization(language_code == "ru" and "Авто-закуп" or "Auto-Buy")
	ui.max_lives = ab_menu:Find("Max Lives First") or ab_menu:Switch("Max Lives First", true, "\u{f21e}")
	ui.max_lives:ForceLocalization(S.max_lives)
	ui.max_lives:ToolTip(__tipwrap(S.max_lives_tip))
	ui.mobility = ab_menu:Find("Defensive Mobility Items") or ab_menu:Switch("Defensive Mobility Items", false, "\u{f0e7}")
	ui.mobility:ForceLocalization(language_code == "ru" and "Защитная мобильность" or "Defensive mobility items")
	ui.mobility:ToolTip(__tipwrap(language_code == "ru"
		and "Сложность 4+, малоподвижный герой: разрешает Blink и Wind Waker, если статистика DC Brain подтверждает пользу. Eul и Wind Waker: только из сборки, Eul также с 10-го раунда (Урса с 6-го), второй Eul не берётся. Применяет их доджер. Выключено: не покупаются никогда"
		or "Diff 4+, immobile hero: allows Blink and Wind Waker when DC Brain stats confirm them. Eul and Wind Waker: only from the build, Eul also from round 10 (Ursa from 6), never a second Eul. The dodger casts them. Off: never bought"))
	ui.survivability = ab_menu:Find("Favor Survivability") or ab_menu:Switch("Favor Survivability", false, "\u{f004}")
	ui.survivability:ForceLocalization(S.survivability)
	ui.survivability:ToolTip(__tipwrap(S.survivability_tip))
	ui.bp_src = ab_menu:Find("Build Source") or ab_menu:Combo("Build Source", language_code == "ru" and {"Своя", "Battlepass"} or {"Own", "Battlepass"}, 0)
	ui.bp_src:Icon("\u{f0ad}")
	ui.bp_src:ForceLocalization(language_code == "ru" and "Сборка" or "Build source")
	ui.bp_src:ToolTip(__tipwrap(language_code == "ru"
		and ("Battlepass: сборки с battlepass.ru (Балаган безумия, снимок " .. tostring(BP and BP.stamp) .. "). Маршрут выбирается по сувенирам, примочкам и вкачанным умениям (только маршруты от 200 игр) и держится за уже купленное. Меняет основные предметы, сапоги, стартовую закупку и приоритет сувениров. Героя нет в данных: своя сборка")
		or ("Battlepass: builds from battlepass.ru (Insanity, snapshot " .. tostring(BP and BP.stamp) .. "). The route is picked from souvenirs, augments and learned skills (routes with 200+ games only) and sticks to items already bought. Changes core items, boots, opening buys and souvenir priority. Hero not in the data: own build")))
	ui.adaptive = ab_menu:Find("Relic-Adaptive Build") or ab_menu:Switch("Relic-Adaptive Build", false, "\u{f0d0}")
	ui.adaptive:ForceLocalization(language_code == "ru" and "Сборка под сувениры" or "Relic-adaptive build")
	ui.adaptive:ToolTip(__tipwrap(language_code == "ru"
		and "Подстраивает покупки под сувениры, примочки и вкачанные умения: связанные предметы, упор в атаку или магию, ценность примочек основного умения. Отдельные правила для Hoodwink и сувениров вроде Raging Rotor"
		or "Tunes purchases to held souvenirs, augments and learned skills: linked items, attack or spell focus, value of augments for the main skill. Extra rules for Hoodwink and souvenirs such as Raging Rotor"))
	ui.kunkka_sabre = ab_menu:Find("Kunkka Echo Sabre") or ab_menu:Switch("Kunkka Echo Sabre", false, "\u{f0d0}")
	ui.kunkka_sabre:ForceLocalization(language_code == "ru" and "Кунка: сабля с зарядом" or "Kunkka: Echo Sabre charge")
	ui.kunkka_sabre:ToolTip(__tipwrap(language_code == "ru"
		and "Кунка держит Echo Sabre под +1 заряд: не покупает Гарпун и Dragon Lance, выбирает маршрут Tidebringer, свиток +1 заряда ценится выше"
		or "Kunkka keeps Echo Sabre for +1 charge: skips Harpoon and Dragon Lance, picks the Tidebringer route and values the +1 charge scroll higher"))
	ui.item_rules = ab_menu:Find("Hero And Team Item Rules") or ab_menu:Switch("Hero And Team Item Rules", true, "\u{f0ad}")
	ui.item_rules:ForceLocalization(language_code == "ru" and "Правила для героя и команды" or "Hero and team item rules")
	ui.item_rules:ToolTip(__tipwrap(language_code == "ru"
		and "Largo не берёт криты, Venomancer и Snapfire не берут MoM и Slippers, Oracle выше ценит предметы на магию, в команде не дублируются ауры союзников, сувениры оцениваются по роли героя. Выключено: без этих правил"
		or "Largo skips crits, Venomancer and Snapfire skip MoM and Slippers, Oracle values spell items higher, no duplicate ally auras in a team, souvenirs are valued by hero role. Off: none of these rules"))
	ui.shop_mode = ab_menu:Find("Purchase Mode") or ab_menu:Combo("Purchase Mode", language_code == "ru" and {"Текущий", "Строго по сборке", "Адаптивный", "Выживание", "Урон", "Коллекция"} or {"Current", "Strict build", "Adaptive", "Survival", "Damage", "Collection"}, 0)
	ui.shop_mode:Icon("\u{f07a}")
	ui.shop_mode:ForceLocalization(language_code == "ru" and "Режим покупок" or "Purchase mode")
	ui.shop_mode:ToolTip(__tipwrap(language_code == "ru"
		and "Текущий: как раньше. Строго по сборке: только предметы сборки и их части, сапоги, сердца, свитки и реликвии. Адаптивный: учитывает прошлый бой (урон, дальность, ману, разовые удары), доход между лавками, план из шести целей и копит на следующую. Выживание и Урон: то же с уклоном в защиту или урон. Коллекция: то же плюс приоритет реликвий для достижений"
		or "Current: as before. Strict build: only build items and their parts, boots, hearts, scrolls and relics. Adaptive: reads the last fight (damage, reach, mana, burst hits), income between shops and a six-target plan, and saves for the next target. Survival and Damage: same with a defense or damage tilt. Collection: same plus priority for achievement relics"))
	ui.next_boss = ab_menu:Find("Next Boss") or ab_menu:Combo("Next Boss", language_code == "ru" and {"Авто", "Гуль", "Тайдхантер", "Пагна", "Свен", "Морфлинг", "Лич", "Кольяччи", "Аганим"} or {"Auto", "Lifestealer", "Tidehunter", "Pugna", "Sven", "Morphling", "Lich", "Cogliacci", "Aghanim"}, 0)
	ui.next_boss:Icon("\u{f54c}")
	ui.next_boss:ForceLocalization(language_code == "ru" and "Следующий босс" or "Next boss")
	ui.next_boss:ToolTip(__tipwrap(language_code == "ru"
		and "Только для адаптивных режимов. В лавке перед боссом предметы против него ценятся выше. Авто: Кольяччи с 13 раунда, иначе общий набор (BKB, Force Staff, Pike, Satanic)"
		or "Adaptive modes only. In the shop before the boss, items that counter it are worth more. Auto: Cogliacci from round 13, otherwise a generic set (BKB, Force Staff, Pike, Satanic)"))
	do
		local life_gear = ui.max_lives:Gear("Lives Settings")
		ui.hearts_regular = life_gear:Find("Hearts Regular") or life_gear:Slider("Hearts Regular", 0, 4, 2, "%d")
		ui.hearts_regular:ForceLocalization(language_code == "ru" and "Сердец в обычной лавке" or "Hearts in a regular shop")
		ui.hearts_regular:ToolTip(__tipwrap(language_code == "ru" and "Покупать сердце в первую очередь, пока их меньше этого числа" or "Buy a heart first while you have fewer than this"))
		ui.hearts_boss = life_gear:Find("Hearts Boss") or life_gear:Slider("Hearts Boss", 0, 4, 4, "%d")
		ui.hearts_boss:ForceLocalization(language_code == "ru" and "Сердец перед боссом" or "Hearts before a boss")
		ui.hearts_boss:ToolTip(__tipwrap(language_code == "ru" and "То же для лавки перед боссом" or "Same for the shop before a boss"))
		local old_bl = life_gear:Find("Lives Only Before Boss")
		if old_bl and old_bl.Visible then pcall(old_bl.Visible, old_bl, false) end
		ui.final_hearts = life_gear:Find("Spend spare gold on final lives") or life_gear:Switch("Spend spare gold on final lives", true)
		ui.final_hearts:ForceLocalization(language_code == "ru" and "Остаток на жизни перед финалом" or "Buy extra lives with final surplus")
		ui.final_hearts:ToolTip(__tipwrap(language_code == "ru" and "Если закупка и поиск завершены, докупает доступные жизни сверх цели перед боссом. Требуется включённая покупка жизней." or "After purchases and searches, use spare gold to fill remaining hearts above the boss target. Requires life purchases."))
	end
	ui.boss_lives = ab_menu:Find("Lives Only Before Boss") or ab_menu:Switch("Lives Only Before Boss", true, "\u{f6e2}")
	ui.boss_lives:ForceLocalization(language_code == "ru" and "Сердца только перед боссом" or "Hearts only before a boss")
	ui.boss_lives:ToolTip(__tipwrap(language_code == "ru" and "Работает, когда основной переключатель сердец выключен: покупать сердца только в лавке перед боссом" or "Works when the main hearts switch is off: buy hearts only in the shop before a boss"))
	do
		local function sync_lives_vis()
			local show_boss = not (ui.max_lives and ui.max_lives:Get() == true)
			if ui.boss_lives and ui.boss_lives.Visible then pcall(ui.boss_lives.Visible, ui.boss_lives, show_boss) end
		end
		ui.max_lives:SetCallback(sync_lives_vis)
		sync_lives_vis()
	end
	ui.auto_pin = ab_menu:Find("Auto-Pin Build Items") or ab_menu:Switch("Auto-Pin Build Items", true, "\u{f08d}")
	ui.auto_pin:ForceLocalization(S.auto_pin)
	ui.auto_pin:ToolTip(__tipwrap(S.auto_pin_tip))
	ui.manual_pin = ab_menu:Find("Build Manually Pinned Items") or ab_menu:Switch("Build Manually Pinned Items", true, "\u{f08d}")
	ui.manual_pin:ForceLocalization(language_code == "ru" and "Собирать закреплённые вручную" or "Build manually pinned items")
	ui.manual_pin:ToolTip(__tipwrap(language_code == "ru" and "Сохраняет закреп при обновлении лавки. В режимах меты другие предметы сборки можно купить раньше. В остальных режимах копит на закреп."
		or "Keep your pin across rerolls. Meta modes can buy other build items first. Other modes save for the pinned item."))
	ui.auto_reroll = ab_menu:Find("Auto-Reroll Shop") or ab_menu:Switch("Auto-Reroll Shop", true, "\u{f021}")
	ui.auto_reroll:ForceLocalization(S.auto_reroll)
	ui.auto_reroll:ToolTip(__tipwrap(S.auto_reroll_tip .. (language_code == "ru" and " Откройте шестерёнку, чтобы задать способ, приоритет и бюджет." or " Open the gear to set payment, priority and budget.")))
	ui.free_search = ab_menu:Find("Free Rolls Only") or ab_menu:Switch("Free Rolls Only", false, "\u{f002}")
	ui.free_search:ForceLocalization(language_code == "ru" and "Искать только за 0 золота" or "Free rolls only")
	ui.free_search:ToolTip(__tipwrap(language_code == "ru"
		and "С авто-рероллом ищет цели сборки только бесплатными обновлениями (до 6 за визит) и не берёт дорогую вещь вне сборки, пока есть бесплатный реролл. Платные рероллы не делает."
		or "With Auto-Reroll on, searches for build targets with free rolls only (up to 6 per visit) and holds an expensive off-build buy while a free roll is left. Never pays for a roll."))
	ui.no_paid_reroll = ab_menu:Find("No Paid Rerolls") or ab_menu:Switch("No Paid Rerolls", false, "\u{f05e}")
	ui.no_paid_reroll:ForceLocalization(language_code == "ru" and "Без платных рероллов" or "No paid rerolls")
	ui.no_paid_reroll:ToolTip(__tipwrap(language_code == "ru" and "Запрещает рероллы лавки за золото. Бесплатные обновления остаются." or "Forbids rerolling the shop for gold. Free rolls still happen."))
	ui.free_search:Visible(false)
	ui.no_paid_reroll:Visible(false)
	do
		local ru = language_code == "ru"
		local rolls = ui.auto_reroll:Gear("Reroll Settings")
		ui.roll_payment = rolls:Find("Roll payment") or rolls:Combo("Roll payment", ru and {"Только бесплатно", "Платно только в финале", "Бесплатно и за золото"}
			or {"Free only", "Paid only in final shop", "Free and paid"}, (ui.free_search:Get() or ui.no_paid_reroll:Get()) and 0 or 2)
		ui.roll_payment:ForceLocalization(ru and "Способ обновления" or "Roll payment")
		ui.roll_payment:ToolTip(__tipwrap(ru and "Бесплатные замены доступны во всех режимах. До 6 за раунд. В финале платные замены ограничены 25% начального баланса и 2 400 золота."
			or "All modes allow up to six free rolls each round. Final paid rolls are capped at 25% of opening gold and 2,400 gold."))
		ui.roll_priority = rolls:Find("Roll priority") or rolls:Combo("Roll priority", ru and {"После всех покупок", "Сначала предметы сборки", "Сначала поиск основы"}
			or {"After all purchases", "Build items first", "Search for core first"}, 1)
		ui.roll_priority:ForceLocalization(ru and "Когда начинать поиск" or "When to start rolling")
		ui.roll_priority:ToolTip(__tipwrap(ru and "Средний режим откладывает второстепенные покупки, последний ещё и обычные примочки. Жизни, ручные закрепы, очиститель и доступные улучшения сохраняют приоритет."
			or "Build first defers secondary purchases. Core first also defers ordinary scrolls. Keep lives, manual pins, cleansers and affordable upgrades."))
		ui.roll_round = rolls:Find("First roll round") or rolls:Slider("First roll round", 1, 13, 1, "%d")
		ui.roll_round:ForceLocalization(ru and "С какого этапа" or "First round")
		ui.roll_gold = rolls:Find("Minimum roll balance") or rolls:Slider("Minimum roll balance", 0, 12000, 0, "%d")
		ui.roll_gold:ForceLocalization(ru and "Минимум золота для старта" or "Minimum balance to start")
		ui.roll_reserve = rolls:Find("Gold after paid roll") or rolls:Slider("Gold after paid roll", 0, 8000, 1000, "%d")
		ui.roll_reserve:ForceLocalization(ru and "Оставлять на закупку" or "Keep for purchases")
		local function refresh_rolls()
			local payment = ui.roll_payment:Get()
			ui.roll_reserve:Visible(payment ~= 0)
			if (payment == 0) ~= ui.free_search:Get() then ui.free_search:Set(payment == 0) end
		end
		ui.roll_payment:SetCallback(refresh_rolls)
		refresh_rolls()
	end
	ui.cleanse = ab_menu:Find("Cleanse cursed augments") or ab_menu:Switch("Cleanse cursed augments", true, "\u{f0d0}")
	ui.cleanse:ForceLocalization(language_code == "ru" and "Снимать проклятия примочек" or "Cleanse cursed augments")
	ui.cleanse:ToolTip(__tipwrap(language_code == "ru" and "Покупает очиститель для подтверждённой жуткой примочки в основных слотах. Перед применением перепроверяет предмет и гнездо."
		or "Buy a cleanser for a confirmed curse in equipped gear. Recheck the item and socket before use."))
	ui.protect = ab_menu:Find("Protect Components") or ab_menu:Switch("Protect Components", true, "\u{f023}")
	ui.protect:ForceLocalization(language_code == "ru" and "Защита от автосборки" or "Protect Components from Auto-Combine")
	ui.protect:ToolTip(__tipwrap(language_code == "ru" and "Временно блокировать конфликтующую сборку Kaya, Yasha и Sange. Ручные блокировки сохраняются."
		or "Prevent unintended Kaya, Yasha and Sange combinations. Manual locks are preserved."))
	ui.protect:SetCallback(function() if not ui.protect:Get() then ui.unlock_req = true end end)
	ui.sell_weak = ab_menu:Find("Sell a Weak Item for a Strong One") or ab_menu:Switch("Sell a Weak Item for a Strong One", true, "\u{f155}")
	ui.sell_weak:ForceLocalization(language_code == "ru" and "Продавать слабые предметы" or "Sell a weak item for a strong one")
	ui.sell_weak:ToolTip(__tipwrap(language_code == "ru" and "Освобождает место для более сильной покупки. После покупки готовой вещи продаёт лишние базовые части без примочек, если они не нужны в других рецептах или закрепах."
		or "Make room for a stronger purchase. After a direct purchase sell unused, unsocketed raw parts only if no other recipe or pin needs them."))
	ui.build_history = ab_menu:Find("Local Build History") or ab_menu:Switch("Local Build History", false, "\u{f1da}")
	ui.build_history:ForceLocalization(language_code == "ru" and "Своя история сборок" or "Local build history")
	ui.build_history:ToolTip(__tipwrap(language_code == "ru"
		and "Запоминает в локальном конфиге, с какими предметами герой побеждал и проигрывал на этой сложности, и слегка (до ±6%) сдвигает оценку предметов по вашим забегам. Ничего не отправляет."
		or "Stores in the local config which items this hero won and lost with at this difficulty and nudges item scores (up to ±6%) by your own runs. Nothing is uploaded."))
	ui.custom_guide = ab_menu:Find("Custom RU Guide Panel") or ab_menu:Switch("Custom RU Guide Panel", false, "\u{f2be}")
	ui.custom_guide:ForceLocalization(S.guide_custom)
	ui.custom_guide:ToolTip(__tipwrap(S.guide_custom_tip))

	local dbg_menu = PAGES.group(PAGES.shop, "Shop Debug")
	dbg_menu:ForceLocalization(language_code == "ru" and "Отладка" or "Debug")
	ui.profile = dbg_menu:Find("Profile Shop Performance") or dbg_menu:Switch("Profile Shop Performance", false, "\u{f201}")
	ui.profile:ForceLocalization(S.profile)
	ui.profile:ToolTip(__tipwrap(S.profile_tip))
	ui.plan_panel = dbg_menu:Find("Decision Panel") or dbg_menu:Switch("Decision Panel", false, "\u{f0ae}")
	ui.plan_panel:ForceLocalization(language_code == "ru" and "Панель решений лавки" or "Shop decision panel")
	ui.plan_panel:ToolTip(__tipwrap(language_code == "ru" and "Рядом с лавкой: золото, лимит предметов, рероллы, цель накопления и план покупок с кодом причины у каждой строки." or "Next to the shop: gold, item cap, rerolls, saving target and the buy plan with a reason code on each row."))
	local ru = language_code == "ru"
	if DC_DEV_BUILD then
		ui.orb_probe = dbg_menu:Find("Invoker Orb Probe") or dbg_menu:Button("Invoker Orb Probe", function() end)
		ui.orb_probe:SetCallback(function() ui.orb_probe_req = true end)
		ui.orb_probe:ForceLocalization(ru and "Проба сфер Инвокера (БЕТА, непротестовано)" or "Invoker orb probe (BETA, untested)")
		ui.orb_probe:ToolTip(__tipwrap(ru and "Убирает предмет с примочкой на сферу в рюкзак и возвращает (число циклов и паузу задают ползунки ниже), пишет статы в лог [OrbProbe]" or "Moves the orb-augment item to the backpack and back (cycles and delay from the sliders below), logs stats as [OrbProbe]"))
		ui.local_cheats = dbg_menu:Find("Local Test Cheats") or dbg_menu:Switch("Local Test Cheats", false, "\u{f0e7}")
		ui.local_cheats:ForceLocalization(ru and "Читы для локального теста" or "Local test cheats")
		ui.local_cheats:ToolTip(__tipwrap(ru and "sv_cheats, god mode, host_timescale 3. Только в своём лобби. Выключение возвращает timescale 1" or "sv_cheats, god mode, host_timescale 3. Own lobby only. Off restores timescale 1"))
		ui.orb_auto = dbg_menu:Find("Invoker Orb Autotest") or dbg_menu:Button("Invoker Orb Autotest", function() end)
		ui.orb_auto:SetCallback(function() ui.orb_auto_req = true end)
		ui.orb_auto:ForceLocalization(ru and "Автотест сфер Инвокера (БЕТА, непротестовано)" or "Invoker orb autotest (BETA, untested)")
		ui.orb_auto:ToolTip(__tipwrap(ru and "Своё лобби: читы и timescale 3, бот фармит, пока примочка на сферу не встанет в предмет и не будет свободного слота рюкзака, потом timescale 1 и проба N циклов, лог [OrbProbe]" or "Own lobby: cheats and timescale 3, bot farms until an orb augment is socketed and a backpack slot is free, then timescale 1 and an N-cycle probe, log [OrbProbe]"))
		ui.orb_cycles = dbg_menu:Find("Orb Probe Cycles") or dbg_menu:Slider("Orb Probe Cycles", 1, 300, 20, "%d")
		ui.orb_cycles:ForceLocalization(ru and "Циклов перекладки" or "Probe cycles")
		ui.orb_cycles:ToolTip(__tipwrap(ru and "Сколько раз убрать и вернуть предмет: и для пробы, и для автотеста" or "How many move-out/move-back cycles, for both probe and autotest"))
	end
	ui.orb_delay = dbg_menu:Find("Orb Probe Delay") or dbg_menu:Slider("Orb Probe Delay", 1, 500, 80, "%dms")
	ui.orb_delay:ForceLocalization(ru and "Пауза перекладки" or "Move delay")
	ui.orb_delay:ToolTip(__tipwrap(ru and "Пауза после каждой команды перемещения. Меньше = быстрее. Если статы начнут отставать или предмет не успевает переехать, подними" or "Pause after each move order. Lower = faster. Raise it if stats lag or moves fail"))
	ui.orb_pump = PAGES.moved_switch(ab_menu, PAGES.group(PAGES.tricks, "Item tricks"), "Invoker Orb Abuse", false, "\u{f0e7}")
	pcall(function() PAGES.group(PAGES.tricks, "Item tricks"):ForceLocalization(language_code == "ru" and "Предметы" or "Items") end)
	ui.orb_pump:ForceLocalization(ru and "Абуз сфер Инвокера" or "Invoker orb abuse")
	ui.orb_pump:ToolTip(__tipwrap(ru and "Invoker: магазин в приоритете берёт примочки QUAS/WEX/EXORT LEVELS, бережёт предметы с ними и держит слот рюкзака свободным, а в шлюзе между раундами бот сам перекладывает эти предметы в рюкзак и обратно (каждая перекладка даёт статы). Покупает только при включённом Self-Play. Это эксплойт, его могут заметить и наказать. Стоп при враге в 1300, смерти, старте раунда, магазине, диалоге NPC или если статы не растут, предмет возвращается на место" or "Invoker: the shop prioritizes QUAS/WEX/EXORT LEVELS augments, protects the items holding them and keeps a backpack slot free; in the airlock between rounds the bot moves those items to the backpack and back by itself (each move gives stats). Buys only with Self-Play on. This is an exploit and may be detected. Stops on an enemy within 1300, death, round start, shop, NPC dialog or when stats do not grow; items are put back"))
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

