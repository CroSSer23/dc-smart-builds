local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(a, b, env, tail)
	local i = assert(src:find(a, 1, true), a)
	local j = assert(src:find(b, i + #a, true), b)
	return assert(load(src:sub(i, j - 1) .. (tail or ""), "s", "t", setmetatable(env, {__index = _G})))()
end
local hb, targets = {}, {}
cut("function hb.ally_threat(", "function hb.urgent_lethal(", {hb = hb, dist = function(a, b, c, d) return math.sqrt((a - c) ^ 2 + (b - d) ^ 2) end,
	NPC = {IsStunned = function(u) return u == "stunned" end, GetAttackTarget = function(u) return targets[u] end}})
local rows = {{unit = "me", hp = 0.1}, {unit = "weak", hp = 0.3}, {unit = "fine", hp = 0.9}, {unit = "stunned", hp = 0.8}}
hb.support_rows = function() return rows end
local units = {{npc = "a", x = 100, y = 0}, {npc = "b", x = 200, y = 0}, {npc = "c", x = 5000, y = 0}, {npc = "d", x = 50, y = 0, immune = true}}
local function threat(map, fits)
	targets = map
	local u, ally = hb.ally_threat("me", {units = units}, 0, 0, 800, fits)
	return u and u.npc, ally and ally.unit
end
assert(not threat({a = "me", b = "fine"}), "neither the hero nor a healthy ally counts")
local npc, ally = threat({a = "stunned", b = "weak"})
assert(npc == "b" and ally == "weak", "the weakest ally first")
assert(threat({a = "stunned"}) == "a", "a stunned ally counts")
assert(not threat({c = "weak"}) and not threat({d = "weak"}), "out of reach or immune")
assert(threat({a = "weak", b = "weak"}, function(u) return u.npc == "b" end) == "b", "the spell can refuse a target")

local cds, off, costs = {}, {}, 100
local fight, mem = {refresh_followup = function(ctx) return not ctx.no_boss end}, {cast_broken = {}}
cut("fight.INVOKER_REFRESH = {", "function fight.invoker_step(", {fight = fight, invoker_mem = mem, INVOKER_SPELLS = {}, GameRules = {GetGameTime = function() return 0 end},
	inv_orb_info = function() return {}, {} end, inv_find_ability = function(_, c) return cds[c] and c end, inv_recipe_learned = function() return true end,
	inv_spell_allowed = function(c) return not off[c] end, inv_spell_cd = function(c) return cds[c] end, Ability = {GetManaCost = function() return costs end}})
local function refresh(ctx, mana) return fight.invoker_refresh("hero", ctx or {}, mana or 1000) end
cds = {invoker_chaos_meteor = 30, invoker_emp = 20}
assert(not refresh(), "two spent spells are not enough")
cds.invoker_tornado = 4
assert(not refresh(), "a spell that is almost back does not count")
cds.invoker_tornado = 15
assert(refresh(), "three spent spells are worth a Refresher")
assert(not refresh({no_boss = true}) and not refresh(nil, 150), "no reachable target or no mana for the next two spells")
off.invoker_emp = true
assert(not refresh(), "a spell switched off by the player does not count")
local worth = cut("local function refresh_worth(", "function fight.boss_item(", {fight = {order_mana = function() return 1000 end, invoker_refresh = function() return true end},
	Ability = {GetManaCost = function() return 0 end, GetName = function(i) return i end}, NPC = {GetUnitName = function() return "npc_dota_hero_invoker" end}}, "\nreturn refresh_worth")
assert(worth("hero", "item_refresher", {}) and not worth("hero", "item_ex_machina", {}), "an item that does not reset spells is not spent on them")
print("ally help OK")
