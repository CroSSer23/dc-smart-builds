local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(a, b)
	local i = assert(src:find(a, 1, true), a)
	return src:sub(i, assert(src:find(b, i + #a, true), b) - 1)
end
local relic, level = nil, {}
local plates = {}
local env = setmetatable({plates = plates, run = {train_blocked = {}}, fight = {has_relic = function(_, k) return k == relic end},
	NPC = {GetAbility = function(_, n) return not n:find("_dc$") and n or nil end}, Entity = {GetIndex = function(a) return a end},
	Ability = {GetLevel = function(a) return level[a] or 0 end, IsHidden = function() return false end, CanBeUpgraded = function(a) return a ~= "spirit_breaker_nether_strike" or level.six end}}, {__index = _G})
assert(load(cut("plates.SOUV = {", "\n}\n") .. "\n}", "souv", "t", env))()
assert(load(cut("function plates.skill_open(", "\nfunction plates.wait_prize("), "open", "t", env))()
local function first(r, known)
	relic, level = r, known or {}
	return (plates.skill_open("H", "spirit_breaker", 1, 10) or "none"):gsub("spirit_breaker_", "")
end
assert(first("frenzied_whistle") == "charge_of_darkness", "the charge souvenir opens with the charge")
assert(first("frenzied_whistle", {spirit_breaker_charge_of_darkness = 1}) == "greater_bash")
assert(first(nil) == "greater_bash" and first("heavy_dice") == "greater_bash", "other openings stay")
assert(first("planeshifting_gauntlets", {six = true}) == "nether_strike")
print("spirit breaker opening OK")
