__modules[#__modules + 1] = {"sniper", (function()
local sniper = {}
local fight = __require("assets.dc_fight")

local PAGES = __require("assets.dc_menu")
local shared = __require("assets.dc_shared")

local TEXT = {
	en = {
		group = "Sniper", enable = "Kill-Steal Captains",
		enable_tip = "With Training Scope, auto-casts Assassinate on captains in range when it secures the kill (+3 agi stack).",
		finish_group = "Captains", finish = "Finish Captains",
		finish_tip = "While you play yourself, casts the finisher on a captain only when it is sure to kill.\nAxe leaps in with Culling Blade.\nWindranger: Powershot, needs Behemoth's Sinew.\nMirana: Arrow, needs Moonlit Fletching.\nHoodwink: Sharpshooter, needs Squirrel Scope.",
	},
	ru = {
		group = "Снайпер", enable = "Добивать капитанов",
		enable_tip = "С Training Scope сам даёт Assassinate в капитана, когда хватает урона (+3 ловкости за стак).",
		finish_group = "Капитаны", finish = "Добивать капитанов",
		finish_tip = "Когда вы играете сами, даёт добивающий скилл в капитана, только если он точно убьёт.\nAxe прыгает с Culling Blade.\nWindranger: Powershot, нужен Behemoth's Sinew.\nMirana: Arrow, нужен Moonlit Fletching.\nHoodwink: Sharpshooter, нужен Squirrel Scope.",
	},
}

local language_setting = Menu.Find("SettingsHidden", "", "", "", "Main", "Language")
local language_name = language_setting and language_setting:List()[language_setting:Get() + 1]
local S = TEXT[language_name and language_name:match("%a+")] or TEXT.en

local menu = PAGES.group(PAGES.fight, "Sniper")
menu:ForceLocalization(S.group)
local ui = {}
ui.enable = menu:Find("Assassinate Captains") or menu:Switch("Assassinate Captains", true, "\u{f05b}")
ui.enable:ForceLocalization(S.enable)
ui.enable:ToolTip(__tipwrap(S.enable_tip))

local RELIC = {axe = false, windrunner = "behemoths_sinew", mirana = "moonlit_fletching", hoodwink = "squirrel_scope"}
do
	local captains = PAGES.group(PAGES.fight, "Captains")
	captains:ForceLocalization(S.finish_group)
	local list = {}
	for _, key in ipairs({"axe", "windrunner", "mirana", "hoodwink"}) do
		list[#list + 1] = {key, "panorama/images/heroes/icons/npc_dota_hero_" .. key .. "_png.vtex_c", false}
	end
	ui.finish = captains:Find("Finish Captains") or captains:MultiSelect("Finish Captains", list, false)
	ui.finish:Icon("\u{f05b}")
	ui.finish:ForceLocalization(S.finish)
	ui.finish:ToolTip(__tipwrap(S.finish_tip))
end

local TAG = "dc_sniper"
local next_check, last_cast = 0, -10
local charging = false

local function no_side_casts() return false end

local function hold_charge(hero)
	local now = GameRules.GetGameTime()
	if now < (shared.dodge_until or 0) or shared.dc_spotlight_active then return fight.hw_evade(hero, now, TAG) end
	return fight.hw_charge(hero, now, TAG, no_side_casts, shared.danger_at)
end

local function finish_captain(hero, key, now, t)
	local relic = RELIC[key]
	if t - last_cast < 1 or NPC.IsStunned(hero) or NPC.IsSilenced(hero) or fight.busy(hero)
		or (relic and not fight.has_relic(hero, relic)) then return end
	local units = fight.enemies(hero, Entity.GetAbsOrigin(hero), 3200)
	if #units == 0 then return end
	local ctx = fight.i3_ctx(fight.context(hero, units, nil, TAG, true), {captains_only = true})
	if fight["finish_" .. key](hero, ctx) then
		last_cast = t
		charging = key == "hoodwink"
	end
end

function sniper.OnUpdate()
	if shared.halted then charging = false return end
	if shared.player_driving and shared.player_driving(Heroes.GetLocal()) then return end
	local t = os.clock()
	if charging then
		local owner = Heroes.GetLocal()
		charging = owner ~= nil and hold_charge(owner)
		if charging then return end
	end
	if t < next_check then return end
	next_check = t + 0.1
	if shared.sp_on or shared.in_airlock or Engine.GetLevelNameShort() ~= "camp" then return end
	local hero = Heroes.GetLocal()
	if not hero or not Entity.IsAlive(hero) then return end
	local key = (NPC.GetUnitName(hero) or ""):gsub("^npc_dota_hero_", ""):gsub("_dc$", "")
	if key == "sniper" then
		if not ui.enable:Get() then return end
	elseif RELIC[key] == nil or not ui.finish:Get(key) then return end
	local now = GameRules.GetGameTime()
	if now < (shared.dodge_until or 0) or shared.dc_spotlight_active then
		fight.sniper_evade(hero, now, TAG)
		return
	end
	if shared.globe_active(hero) or shared.cog_wheels(hero, now) then return end
	if key ~= "sniper" then return finish_captain(hero, key, now, t) end
	if fight.sniper_recheck(hero, now, TAG) then return end
	if NPC.IsStunned(hero) or NPC.IsSilenced(hero) or NPC.IsChannellingAbility(hero) or not fight.has_relic(hero, "training_scope") then return end
	local ability = NPC.GetAbility(hero, "sniper_assassinate_dc") or NPC.GetAbility(hero, "sniper_assassinate")
	if not ability or Ability.GetLevel(ability) <= 0 or t - last_cast < 1 then return end
	if Ability.IsInAbilityPhase(ability) or Ability.GetCooldown(ability) > 0 or not Ability.IsCastable(ability, NPC.GetMana(hero)) then return end
	local range = math.max(3000, Ability.GetCastRange(ability) or 0) + (NPC.GetCastRangeBonus(hero) or 0)
	local units = {}
	for _, u in ipairs(fight.enemies(hero, Entity.GetAbsOrigin(hero), range)) do
		if not NPC.IsHero(u.npc) and fight.hittable(u.npc)
			and not (Enum.ModifierState.MODIFIER_STATE_UNSELECTABLE and NPC.HasState(u.npc, Enum.ModifierState.MODIFIER_STATE_UNSELECTABLE)) then
			units[#units + 1] = u
		end
	end
	if #units == 0 then return end
	local ctx = fight.i3_ctx(fight.context(hero, units, nil, TAG, true), {captains_only = true})
	if fight.sniper_autocast(hero, ctx) then last_cast = t end
end

return sniper
end)()}

