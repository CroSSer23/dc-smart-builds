__modules[#__modules + 1] = {"minions", (function()
local minions = {}

local fight = __require("assets.dc_fight")
local PAGES = __require("assets.dc_menu")

local TEXT = {
	en = {
		group = "Units & Illusions", enable = "Units & Illusions", focus = "Focus",
		enable_tip = "Combat summons and illusions. Arc Warden's double has a separate controller.",
		focus_tip = "Who your units attack first.",
		modes = {"Automatic", "Captains first", "Hero target", "Nearest"},
		golem = "Chaotic Sacrifice",
		golem_tip = "Chaotic Sacrifice golems fight near their owner and follow between packs. When the owner dies, they help surviving allies.",
		dodge = "Golem dodge",
		dodge_tip = "The golem dodges from its own position. Requires Dodger and golem control.",
	},
	ru = {
		group = "Юниты и иллюзии", enable = "Юниты и иллюзии", focus = "Фокус",
		enable_tip = "Призывы и иллюзии во время боя. Двойник Arc Warden управляется отдельно.",
		focus_tip = "Кого юниты бьют в первую очередь.",
		modes = {"Автоматически", "Сначала капитаны", "Цель героя", "Ближайший"},
		golem = "Вести голема в бой",
		golem_tip = "Голем Chaotic Sacrifice атакует рядом с героем и догоняет его на переходах. После смерти героя помогает живым союзникам.",
		dodge = "Уклонение голема",
		dodge_tip = "Голем выбирает безопасный путь со своей позиции. Требуется включить «Доджер» и управление големом.",
	},
}

local language_setting = Menu.Find("SettingsHidden", "", "", "", "Main", "Language")
local language_name = language_setting and language_setting:List()[language_setting:Get() + 1]
local S = TEXT[language_name and language_name:match("%a+")] or TEXT.en

local menu = PAGES.group(PAGES.fight, "Units")
menu:ForceLocalization(S.group)
local ui = {}
ui.enable = menu:Find("Units & Illusions") or menu:Switch("Units & Illusions", true, "\u{f0c0}")
ui.enable:ForceLocalization(S.enable)
ui.enable:ToolTip(__tipwrap(S.enable_tip))
ui.focus = menu:Find("Focus") or menu:Combo("Focus", S.modes, 0)
ui.focus:Icon("\u{f05b}")
ui.focus:ForceLocalization(S.focus)
ui.focus:ToolTip(__tipwrap(S.focus_tip))
ui.golem = menu:Find("Chaotic Sacrifice") or menu:Switch("Chaotic Sacrifice", true)
ui.golem:ForceLocalization(S.golem)
ui.golem:ToolTip(__tipwrap(S.golem_tip))
ui.dodge = menu:Find("Golem dodge") or menu:Switch("Golem dodge", true)
ui.dodge:ForceLocalization(S.dodge)
ui.dodge:ToolTip(__tipwrap(S.dodge_tip))
fight.summon_ui = ui

return minions
end)()}
