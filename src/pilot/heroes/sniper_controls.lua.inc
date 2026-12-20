__modules[#__modules + 1] = {"sniper", (function()
local sniper = {}
local fight = __require("assets.dc_fight")

local PAGES = __require("assets.dc_menu")
local shared = __require("assets.dc_shared")

local TEXT = {
	en = {
		group = "Sniper", enable = "Kill-Steal Captains",
		enable_tip = "Auto-casts Assassinate on captains in range when it secures the kill (+3 agi stack).",
	},
	ru = {
		group = "Снайпер", enable = "Добивать капитанов",
		enable_tip = "Сам даёт Assassinate в капитана, когда хватает урона (+3 ловкости за стак).",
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
ui.enable:ToolTip(S.enable_tip)

local TAG = "dc_sniper"
local ELITE = "modifier_dark_carnival_elite_"
local next_check, last_cast = 0, -10

local function worth(npc)
	local name = NPC.GetUnitName(npc) or ""
	if not NPC.IsConsideredHero(npc) or name:find("boss", 1, true) or name:find("automaton", 1, true) or name:find("roshan", 1, true) then return false, 1 end
	local scale = 1
	for _, m in ipairs(NPC.GetModifiers(npc) or {}) do
		local mod = Modifier.GetName(m) or ""
		if mod:sub(1, #ELITE) == ELITE then
			if mod:find("counterspell", 1, true) then return false, 0 end
			if mod:find("bulwark", 1, true) then scale = 0.25 end
		end
	end
	return true, scale
end

local function shot_damage(hero, ability)
	return NPC.GetTrueDamage(hero) + Ability.GetLevelSpecialValueFor(ability, "damage")
end

function sniper.OnUpdate()
	local t = os.clock()
	if t < next_check then return end
	next_check = t + 0.1
	if not ui.enable:Get() or shared.sp_on or shared.in_airlock or Engine.GetLevelNameShort() ~= "camp" then return end
	local hero = Heroes.GetLocal()
	if not hero or NPC.GetUnitName(hero) ~= "npc_dota_hero_sniper" or not Entity.IsAlive(hero) then return end
	local now = GameRules.GetGameTime()
	if now < (shared.dodge_until or 0) or shared.globe_active(hero) or shared.cog_wheels(hero, now) then return end
	if NPC.IsStunned(hero) or NPC.IsSilenced(hero) or NPC.IsChannellingAbility(hero) then return end
	local ability = NPC.GetAbility(hero, "sniper_assassinate_dc")
	if not ability or Ability.GetLevel(ability) <= 0 or t - last_cast < 1 then return end
	if Ability.IsInAbilityPhase(ability) or Ability.GetCooldown(ability) > 0 or not Ability.IsCastable(ability, NPC.GetMana(hero)) then return end
	local range = Ability.GetCastRange(ability) + NPC.GetCastRangeBonus(hero)
	local damage = shot_damage(hero, ability)
	local best, best_hp
	for _, npc in ipairs(NPCs.InRadius(Entity.GetAbsOrigin(hero), range, Entity.GetTeamNum(hero), Enum.TeamType.TEAM_ENEMY, true, true) or {}) do
		if not NPC.IsHero(npc) and fight.hittable(npc)
			and not (Enum.ModifierState.MODIFIER_STATE_UNSELECTABLE and NPC.HasState(npc, Enum.ModifierState.MODIFIER_STATE_UNSELECTABLE)) then
			local ok, scale = worth(npc)
			local hp = Entity.GetHealth(npc)
			if ok and hp <= damage * scale * NPC.GetArmorDamageMultiplier(npc) * 0.9 and (not best or hp > best_hp) then
				best, best_hp = npc, hp
			end
		end
	end
	if not best then return end
	Ability.CastTarget(ability, best, false, true, true, TAG)
	last_cast = t
end

return sniper
end)()}

