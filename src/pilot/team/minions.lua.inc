__modules[#__modules + 1] = {"minions", (function()
local minions = {}

local fight = __require("assets.dc_fight")
local PAGES = __require("assets.dc_menu")
local shared = __require("assets.dc_shared")

local TEXT = {
	en = {
		group = "Units & Illusions", enable = "Units & Illusions", focus = "Focus",
		enable_tip = "Illusions, summons and controlled creeps join the fight while Self-Play runs.",
		focus_tip = "Who your units attack first.",
		modes = {"Captains first", "Same target as hero", "Nearest"},
	},
	ru = {
		group = "Юниты и иллюзии", enable = "Юниты и иллюзии", focus = "Фокус",
		enable_tip = "Иллюзии, саммоны и подконтрольные крипы дерутся вместе с ботом (Self-Play).",
		focus_tip = "Кого юниты бьют в первую очередь.",
		modes = {"Сначала капитаны", "Цель героя", "Ближайший"},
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

ui.evade = menu:Find("Evade Hazards") or menu:Switch("Evade Hazards", false, "\u{f70c}")
fight.minions_enabled = function() return ui.enable:Get() end
local TAG = "dc_minions"
local ELITE = "modifier_dark_carnival_elite_"
local LEASH, SEARCH, NEAR, FOLLOW = 1200, 900, 700, 400
local st = {next_tick = 0, hero_target = nil, sp = nil, orders = {}}

local function rank(u)
	if u.prio_destroy then return 4 end
	if u.big then return 3 end
	if NPC.IsConsideredHero(u.npc) then return 2 end
	for _, m in ipairs(NPC.GetModifiers(u.npc) or {}) do
		if Modifier.GetName(m):sub(1, #ELITE) == ELITE then return 1 end
	end
	return 0
end

local function captain(units, hx, hy)
	local best, best_d, pick = 0, math.huge, nil
	for _, u in ipairs(units) do
		if u.visible ~= false then
			local r = rank(u)
			if r > 0 then
				local d = fight.dist(hx, hy, u.x, u.y)
				if u.npc == st.focus then d = d * 0.5 end
				if r > best or (r == best and d < best_d) then best, best_d, pick = r, d, u end
			end
		end
	end
	return pick
end

local function hero_focus(units)
	local t = st.hero_target
	if not t or os.clock() - (st.hero_target_t or 0) > 4 then return nil end
	for _, u in ipairs(units) do
		if u.npc == t and u.visible ~= false then return u end
	end
	return nil
end

local function my_units(hero, pid)
	local out = {}
	local team = Entity.GetTeamNum(hero)
	for _, u in ipairs(fight.world()) do
		if u ~= hero and Entity.GetTeamNum(u) == team and Entity.IsAlive(u) and NPC.IsControllableByPlayer(u, pid)
			and not NPC.IsCourier(u) and not NPC.IsStructure(u) and not NPC.IsWaitingToSpawn(u)
			and (NPC.IsIllusion(u) or not NPC.IsHero(u))
			and not (fight.is_tempest_double(hero, u) and GameRules.GetGameTime() - (fight.clone_micro_t or -99) >= 0 and GameRules.GetGameTime() - (fight.clone_micro_t or -99) < 0.5) then
			out[#out + 1] = u
		end
	end
	return out
end

function minions.evade(u, p, t)
	local H = __require("assets.dc_hazard")
	if not (H and H.query and p) then return false end
	local hull = NPC.GetHullRadius(u) or 24
	local q = H.query(p.x, p.y, nil, function(h) return (h.dmax or 1) > 0 and (h.t or 0) >= 2 and h.layer ~= "guard" and not h.precaution and tostring(h.id):sub(1, 5) ~= "aura:" end, nil, u, hull)
	local h = q.primary
	if q.outside_safe or q.count == 0 or not h or q.min_tti > 1.2 or not (h.x and h.y) or (h.dmax or 1) <= 0
		or h.break_tether or h.sh == "tracking" or h.sh == "donut" then return false end
	local x, y
	if h.sh == "capsule" and h.ux and h.uy then
		local perp = (p.x - h.x) * -h.uy + (p.y - h.y) * h.ux
		local side = perp >= 0 and 1 or -1
		local step = (h.w or 100) + hull + 70 - math.abs(perp)
		if step <= 0 then return false end
		x, y = p.x - h.uy * side * step, p.y + h.ux * side * step
	elseif h.r and (h.sh == "circle" or h.sh == "zone" or h.sh == "wheel_proj") then
		local dx, dy = p.x - h.x, p.y - h.y
		local d = math.sqrt(dx * dx + dy * dy)
		if d < 8 then dx, dy, d = 1, 0, 1 end
		local out = h.r + hull + 70
		x, y = h.x + dx / d * out, h.y + dy / d * out
	else
		return false
	end
	local idx = Entity.GetIndex(u)
	local o = st.orders[idx]
	if o and o.key == "evade" and t < o.t then return true end
	NPC.MoveTo(u, Vector(x, y, p.z), false, false, false, true, TAG)
	st.orders[idx] = {key = "evade", t = t + 0.6}
	return true
end
fight.minion_evade = minions.evade

function minions.OnUpdate()
	local t = os.clock()
	if t < st.next_tick then return end
	st.next_tick = t + 0.3
	if not ui.enable:Get() or Engine.GetLevelNameShort() ~= "camp" then return end
	if st.sp == nil then st.sp = PAGES.find(PAGES.main, "Self-Play", "Enable") or false end
	if not st.sp or not st.sp:Get() or shared.sp_on == false then return end
	local hero, player = Heroes.GetLocal(), Players.GetLocal()
	if not hero or not player or not Entity.IsAlive(hero) then return end
	if shared.globe_active(hero) or fight.nothl_recent(hero) then return end
	local list = my_units(hero, Player.GetPlayerID(player))
	if #list == 0 then return end
	local hpos = Entity.GetAbsOrigin(hero)
	local units = fight.enemies(hero, hpos, SEARCH)
	local mode = ui.focus:Get()
	local focus
	if mode == 0 then
		focus = captain(units, hpos.x, hpos.y) or hero_focus(units)
	elseif mode == 1 then
		focus = hero_focus(units) or captain(units, hpos.x, hpos.y)
	end
	st.focus = focus and focus.npc
	local near = {}
	if not focus then
		for _, e in ipairs(units) do
			if e.visible ~= false and fight.dist(hpos.x, hpos.y, e.x, e.y) <= NEAR then near[#near + 1] = e end
		end
	end
	for _, u in ipairs(list) do
		local upos = Entity.GetAbsOrigin(u)
		local dist = (upos - hpos):Length2D()
		local target = nil
		local evading = ui.evade:Get() and minions.evade(u, upos, t)
		if dist <= LEASH and not evading then
			local e = focus or fight.nearest(upos.x, upos.y, near)
			target = e and e.npc
		end
		local idx = Entity.GetIndex(u)
		local o = st.orders[idx]
		local key = evading and "evade" or target or hero
		if not o or o.key ~= key or t >= o.t then
			local sent = false
			if target then
				Player.AttackTarget(player, u, target, false, false, true, TAG)
				sent = true
			elseif dist > FOLLOW then
				NPC.MoveTo(u, hpos, false, false, false, true, TAG)
				sent = true
			end
			if sent then
				if o then o.key, o.t = key, t + 1 else st.orders[idx] = {key = key, t = t + 1} end
			end
		end
	end
end

function minions.OnPrepareUnitOrders(data)
	if data and data.order == Enum.UnitOrder.DOTA_UNIT_ORDER_ATTACK_TARGET and data.target and data.npc == Heroes.GetLocal() then
		st.hero_target, st.hero_target_t = data.target, os.clock()
	end
end

function minions.OnGameEnd()
	st.next_tick, st.hero_target, st.orders = 0, nil, {}
end

return minions
end)()}

