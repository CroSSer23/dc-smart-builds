__modules[#__modules + 1] = {"combo", (function()
local combo = {}

local fight = __require("assets.dc_fight")
local PAGES = __require("assets.dc_menu")
local shared = __require("assets.dc_shared")

local TEXT = {
	en = {
		group = "Combo", enable = "Enable", key = "Hold Key", abilities = "Spells", items = "Items",
		enable_tip = "Hold in fight to cast spells and items near cursor.\nTemporarily pauses Autoplay while held.",
		key_tip = "Active while held.",
		beats = "Play Largo’s song on beat",
		abilities_tip = "Updates automatically for your current hero.",
		items_tip = "BKB and Manta stay off so Dodger can use them.",
		no_hero = "Pick a hero first",
	},
	ru = {
		group = "Комбо", enable = "Включить", key = "Клавиша", abilities = "Скиллы", items = "Предметы",
		enable_tip = "Зажмите в бою — кастует скиллы и предметы у курсора.\nПока держите, бот на паузе.",
		key_tip = "Работает при удержании.",
		beats = "Играть ноты Ларго в такт",
		abilities_tip = "Список обновляется под текущего героя.",
		items_tip = "BKB и Manta выключены — их использует доджер.",
		no_hero = "Сначала выберите героя",
	},
}

local language_setting = Menu.Find("SettingsHidden", "", "", "", "Main", "Language")
local language_name = language_setting and language_setting:List()[language_setting:Get() + 1]
local language_code = language_name and language_name:match("%a+")
local S = TEXT[language_code] or TEXT.en

local CONFIG = "dc_combo"
local menu = PAGES.group(PAGES.fight, "Combo")
menu:ForceLocalization(S.group)

local ui = {}
PAGES.combo_ui = ui
ui.enable = menu:Find("Enable") or menu:Switch("Enable", true, "\u{f0e7}")
ui.enable:ForceLocalization(S.enable)
ui.enable:ToolTip(__tipwrap(S.enable_tip))
ui.key = menu:Find("Combo Key") or menu:Bind("Combo Key", Enum.ButtonCode.KEY_SPACE, "\u{f11c}")
ui.key:ForceLocalization(S.key)
ui.key:ToolTip(__tipwrap(S.key_tip))
local combo_blocked = false
function shared.combo_down()
	local k1, k2 = ui.key:Buttons()
	if not (ui.key:IsDown() and (k1 or 0) > 0 and Input.IsKeyDown(k1) and ((k2 or 0) <= 0 or Input.IsKeyDown(k2))) then
		combo_blocked = false
		return false
	end
	if (Input.IsInputCaptured and Input.IsInputCaptured()) or (Input.IsPopupOpen and Input.IsPopupOpen())
		or (shared.native_minigame and shared.native_minigame()) then combo_blocked = true end
	return not combo_blocked
end
ui.beats = menu:Find("Largo Beat Assist") or menu:Switch("Largo Beat Assist", false)
ui.beats:ForceLocalization(S.beats)

ui.abilities = menu:Find("Combo Abilities") or menu:MultiSelect("Combo Abilities", {}, true)
ui.abilities:ForceLocalization(S.abilities)
ui.abilities:ToolTip(__tipwrap(S.abilities_tip))

local item_list = {}
for _, name in ipairs(fight.COMBO_ITEMS) do
	item_list[#item_list + 1] = {name, fight.item_icon_path(name), not fight.ITEMS[name].dodge}
end
ui.items = menu:Find("Combo Items") or menu:MultiSelect("Combo Items", item_list, false)
do
	local listed = {}
	for _, name in ipairs(fight.COMBO_ITEMS) do listed[name] = true end
	fight.brain_item_enabled = function(name) return not listed[name] or ui.items:Get(name) end
end
ui.items:ForceLocalization(S.items)
ui.items:ToolTip(__tipwrap(S.items_tip))

local shown = ""

local function spell_allowed(name)
	local key, default = fight.spell_setting(name)
	return Config.ReadInt(CONFIG, key, default) == 1
end

local function refresh_abilities(hero)
	local names = {}
	local hname = (NPC.GetUnitName(hero) or ""):lower()
	if hname:find("invoker", 1, true) and fight.INVOKER_ALL_SPELLS then
		for _, n in ipairs(fight.INVOKER_ALL_SPELLS) do names[#names + 1] = n end
	else
		for _, ab in ipairs(fight.hero_spells(hero)) do names[#names + 1] = Ability.GetName(ab) end
	end
	local key = table.concat(names, ",")
	if key == shown then return end
	shown = key
	local list = {}
	for _, name in ipairs(names) do list[#list + 1] = {name, fight.spell_icon_path(name), spell_allowed(name)} end
	ui.abilities:Update(list, true)
end

ui.abilities:SetCallback(function(this)
	for _, name in ipairs(this:List()) do
		Config.WriteInt(CONFIG, (fight.spell_setting(name)), this:Get(name) and 1 or 0)
	end
end)

local TAG = "dc_combo"
local SEARCH = 1600
local EARLY = {blink = true, toggle = true, buff = true, self = true, disable = true, pull = true}

local state = {next_action = 0, next_attack = 0, attack_target = nil, next_list = 0}

local function in_mode()
	return Engine.GetLevelNameShort() == "camp"
end

local function pick_focus(units, cx, cy, hx, hy)
	local best, pick = math.huge, nil
	for _, u in ipairs(units) do
		local d = fight.dist(cx, cy, u.x, u.y)
		if u.hero and d < 900 and d < best then best, pick = d, u end
	end
	if pick then return pick end
	for _, u in ipairs(units) do
		local d = fight.dist(cx, cy, u.x, u.y)
		if d < 600 and d < best then best, pick = d, u end
	end
	return pick or fight.nearest(hx, hy, units)
end

local function try_items(ctx, early)
	local items = fight.items_in_order(ctx.hero, function(name) return fight.ITEMS[name] ~= nil and ui.items:Get(name) end)
	for _, item in ipairs(items) do
		local spec = fight.item_spec(item)
		if spec and (EARLY[spec.role] == true) == early and fight.use_item(item, ctx) then return true end
	end
	return false
end

local function try_spells(ctx)
	local name = NPC.GetUnitName(ctx.hero)
	local squirrel = name == "npc_dota_hero_hoodwink" or name == "npc_dota_hero_hoodwink_dc"
	local sniper = name == "npc_dota_hero_sniper" or name == "npc_dota_hero_sniper_dc"
	if sniper or squirrel or name == "npc_dota_hero_kunkka" or name == "npc_dota_hero_kunkka_dc" then
		local fired, cp = fight.hero_brain_step(ctx.hero, ctx, function(ab)
			return ui.abilities:Get(Ability.GetName(ab))
		end)
		if fired then return cp end
		if sniper or squirrel or fight.kk_ship_pending(ctx.hero, TAG) then return nil end
	end
	for _, ab in ipairs(fight.hero_spells(ctx.hero)) do
		if ui.abilities:Get(Ability.GetName(ab)) and fight.cast_spell(ab, ctx) then
			return Ability.GetCastPoint(ab, true) or 0
		end
	end
	return nil
end

local function ability_ticked(name)
	return ui.abilities:Get(name) ~= false
end

local function keep_attacking(ctx, now, cursor)
	if now < state.next_attack then return end
	local hero, player = ctx.hero, ctx.player
	if fight.largo_active(hero) then state.attack_target = nil return end
	local target = ctx.focus
	if target then
		if state.attack_target ~= target.npc or not NPC.IsAttacking(hero) then
			Player.AttackTarget(player, hero, target.npc, false, ctx.push == true, true, TAG)
			state.attack_target = target.npc
		end
		state.next_attack = now + 0.3
	else
		if ctx.push then
			Player.PrepareUnitOrders(player, Enum.UnitOrder.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, cursor, nil,
				Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, hero, false, false, true, true, TAG)
		else
			NPC.MoveTo(hero, cursor, false, false, nil, true, TAG)
		end
		state.attack_target = nil
		state.next_attack = now + 0.15
	end
end

function combo.OnUpdate()
	local down = shared.combo_down()
	local tc = os.clock()
	if not down then
		state.attack_target = nil
		if tc < (state._idle_next or 0) then return end
		state._idle_next = tc + 2.0
		if not ui.enable:Get() or not in_mode() then return end
		local hero = Heroes.GetLocal()
		if hero then refresh_abilities(hero) end
		return
	end
	if not ui.enable:Get() or not in_mode() then return end
	local hero = Heroes.GetLocal()
	if not hero then return end
	local now = GameRules.GetGameTime()
	if now >= state.next_list then
		state.next_list = now + 1
		refresh_abilities(hero)
	end
	if shared.player_driving and shared.player_driving(hero) then
		state.attack_target = nil
		return
	end
	local push = true
	local hname_l = (NPC.GetUnitName(hero) or ""):lower()
	local is_invoker = hname_l:find("invoker", 1, true) ~= nil
	local is_bex = hname_l:find("bex", 1, true) ~= nil
	if not Entity.IsAlive(hero) or now < (shared.dodge_until or 0) or shared.globe_active(hero) or shared.cog_wheels(hero, now) then return end
	if is_invoker and fight.invoker_fast_tick then
		fight.invoker_fast_tick(hero, TAG, false)
	end
	if hname_l:find("largo", 1, true) and ui.beats:Get() and not fight.busy(hero)
		and fight.largo_beat_tick(hero, TAG, push) then
		state.next_action = math.max(state.next_action, now + 0.1)
		return
	end
	if hname_l:find("largo", 1, true) and fight.largo_hold(hero, GameRules.GetGameTime()) then return end
	if now < state.next_action then return end
	if is_bex and fight.bex_shrieking(hero, shared.dc_spotlight_active)
		and fight.bex_check_shriek_stop(hero, fight.enemies(hero, Entity.GetAbsOrigin(hero), 1190 + (NPC.GetCastRangeBonus(hero) or 0)), TAG, push, shared.danger_at) then
		state.next_action = now + 0.08
		return
	end
	if NPC.IsChannellingAbility(hero) then
		local pos_c = Entity.GetAbsOrigin(hero)
		if fight.kotl_check_release and fight.kotl_check_release(hero, fight.enemies(hero, pos_c, 500), TAG, push, shared.danger_at) then
			state.next_action = now + 0.08
			return
		end
	end
	if fight.hw_charge(hero, GameRules.GetGameTime(), TAG, function(ab) return ui.abilities:Get(Ability.GetName(ab)) end, shared.danger_at) then
		state.next_action = now + 0.05
		return
	end
	if fight.busy(hero) then return end
	if fight.recall_chakram(hero, TAG, push) then
		state.next_action = now + 0.1
		return
	end

	local hx, hy = fight.origin(hero)
	local cursor = Input.GetWorldCursorPos()
	local units = fight.enemies(hero, Entity.GetAbsOrigin(hero), SEARCH)
	local focus = #units > 0 and pick_focus(units, cursor.x, cursor.y, hx, hy) or nil
	local ctx = fight.context(hero, units, focus, TAG, push)

	if #units > 0 then
		if not fight.kk_ship_pending(hero, TAG) and try_items(ctx, true) then
			state.next_action = now + 0.1
			return
		end
		if is_invoker and fight.invoker_step then
			local inv_state, inv_cp = fight.invoker_step(hero, ctx, ability_ticked)
			if inv_state == "cast" then
				state.next_action = now + math.max(0.08, (inv_cp or 0.05) + 0.07)
				state.attack_target = nil
				return
			end
		elseif is_bex and fight.bex_step then
			local bex_state, bex_cp = fight.bex_step(hero, ctx, ability_ticked)
			if bex_state == "cast" then
				state.next_action = now + math.max(0.10, (bex_cp or 0.2) + 0.08)
				state.attack_target = nil
				return
			end
		else
			local cast_point = try_spells(ctx)
			if cast_point then
				state.next_action = now + cast_point + 0.12
				state.attack_target = nil
				return
			end
		end
		if fight.kk_ship_pending(hero, TAG) then return end
		if try_items(ctx, false) then

			state.next_action = now + 0.1
			return
		end
	elseif is_invoker and fight.invoker_auto_orbs then
		fight.invoker_auto_orbs(hero, TAG, push)
	end
	keep_attacking(ctx, now, cursor)
end

function combo.OnGameEnd()
	combo_blocked = false
	shown = ""
	state.next_action, state.next_attack, state.attack_target, state.next_list = 0, 0, nil, 0
	fight.forget()
end

return combo
end)()}

