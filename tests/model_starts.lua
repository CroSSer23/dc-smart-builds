local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(a, b, env, tail)
	local i = assert(src:find(a, 1, true), a)
	local j = assert(src:find(b, i + #a, true), b)
	return assert(load(src:sub(i, j - 1) .. (tail or ""), "s", "t", setmetatable(env, {__index = _G})))()
end
local kit = {lina_laguna_blade_dc = {n = "lina_laguna_blade_dc", lvl = 1, cd = 0}, lina_dragon_slave = {n = "lina_dragon_slave", lvl = 4, cd = 0},
	mirana_leap = {n = "mirana_leap", lvl = 4, cd = 0}}
local PILOT = {net = {join = function(a, b) local o = {} for _, v in ipairs(a) do o[#o + 1] = v end for _, v in ipairs(b) do o[#o + 1] = v end return o end}}
local tactical, shared, relic = {}, {}, false
cut("PILOT.MODEL_STARTS = {", "function PILOT.model_count(", {PILOT = PILOT, shared = shared, fight = {tactical_spells = tactical, has_relic = function() return relic end},
	NPC = {GetAbility = function(_, n) return kit[n] end},
	Ability = {GetLevel = function(a) return a.lvl end, GetCooldown = function(a) return a.cd end, GetBehavior = function(a) return a.beh or 0 end, GetName = function(a) return a.n end}})
local held
local base = {"rule"}
local function step(t, want, more)
	local ctx = {hp = 1, mana = 1, mind = {held = held, t = t, want = want, odds = {0.3, 0.6, 0.9}, slot = {lina_laguna_blade = 1, lina_dragon_slave = 2, mirana_leap = 3}}}
	for k, v in pairs(more or {}) do ctx[k] = v end
	local order = PILOT.model_first("hero", ctx, base)
	return ctx.lead and ctx.lead.n, order
end
local function lasting(want, more)
	held = {}
	step(10, want) step(10.2, want)
	return step(10.4, want, more)
end
held = {}
assert(not step(10, {true, false, false}) and not step(10.2, {true, false, false}), "a single glimpse is not enough")
local name, order = step(10.4, {true, false, false})
assert(name == "lina_laguna_blade_dc" and order[1].n == name and order[2] == "rule" and #base == 1, "a lasting wish leads the order")
assert(lasting({true, true, false}) == "lina_dragon_slave", "the surest ability goes first")
kit.lina_dragon_slave.cd = 3
assert(lasting({true, true, false}) == "lina_laguna_blade_dc", "an ability on cooldown hides nothing")
kit.lina_dragon_slave.cd = 0
assert(not lasting({false, false, true}), "movement abilities stay with the rules")
for key, v in pairs({hp = 0.4, mana = 0.1, kiting = true, dodge_only = true, dodge_pending = true, exit_rush = true, free_window = 0.3, wheels = true}) do
	local got, same = lasting({true, false, false}, {[key] = v})
	assert(not got and same == base, "the model started a cast with " .. key)
end
shared.cog_until = 11
assert(not lasting({true, false, false}), "hands off during cogs")
shared.cog_until = nil
kit.lina_laguna_blade_dc.beh = 128 | 8
assert(not lasting({true, false, false}), "channels stay with the rules")
kit.lina_laguna_blade_dc.beh = 8
held = {}
step(10, {true}) step(10.2, {false}) step(10.3, {true})
assert(not step(10.5, {true}), "an interrupted wish starts over")
tactical.lina_laguna_blade = true
assert(not lasting({true, false, false}, {formation = true}), "formation abilities stay with the rules")
tactical.lina_laguna_blade = nil
held = {}
local ctx = {hp = 1, mana = 1}
assert(PILOT.model_first("hero", ctx, base) == base and not ctx.lead, "no model, no change")
for bare in pairs(PILOT.MODEL_STARTS) do
	for _, move in ipairs({"leap", "charge", "astral", "timber", "grapple", "cookie", "scurry", "dissimilate", "illuminate", "powershot", "torrent", "strike_array", "call_down", "wraith", "arrow", "homing"}) do
		assert(not bare:find(move, 1, true), bare .. " moves or holds the hero")
	end
end

local worth = cut("local function precious_ok(ctx)", "\nlocal function leaves_ult_mana(hero, ability, ctx)", {DC_COMBAT = {careful = function() return false end}, precious = function(a) return a == "ult" end,
	clone_spell = function() return false end, single_ok_spell = function() return false end, Ability = {GetCooldownLength = function() return 20 end, IsUltimate = function() return false end}}, "\nreturn worth")
assert(worth(1, 1, {units = {{}}, min_hits = 3, mana = 1, lead = "nova"}, "nova"), "the model may hit one target")
assert(not worth(1, 1, {units = {{}}, min_hits = 3, mana = 1}, "nova"), "the rules keep their bar")
assert(not worth(0, 0, {units = {{}}, lead = "nova"}, "nova"), "never into empty ground")
assert(not worth(1, 1, {units = {{}}, lead = "ult"}, "ult") and worth(1, 2, {units = {{}, {}}, lead = "ult"}, "ult"), "an ultimate needs two targets or a big one")
print("model starts OK")
