local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(first, last)
	local i = assert(src:find(first, 1, true), first)
	return src:sub(i, assert(src:find(last, i + #first, true), last) - 1)
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if ok then print("ok   " .. name) else print("FAIL " .. name) failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local function zero() return 0 end
local function none() return {} end

local function reactive(o)
	local w = {t = 10, accept = true, on = true, orders = {}, marks = 0}
	local ally = {id = "ally", x = 200}
	local env = setmetatable({
		sent = {}, HEXED = 1, MUTED = 2, SILENCED = 3, INVULNERABLE = 4, OUT_OF_GAME = 5, MAGIC_IMMUNE = 6, UNTARGETABLE = 7,
		dist = function(a, b, c, d) return math.sqrt((a - c) ^ 2 + (b - d) ^ 2) end, log = function() end, __hero_channel_like = no,
		GameRules = {GetGameTime = function() return w.t end}, Entities = {Contains = yes},
		Entity = {IsAlive = yes, IsDormant = no, GetMaxHealth = function() return 1000 end, GetTeamNum = function() return 2 end,
			GetHealth = function(u) return u == ally and o.ally_hp or o.hp or 1000 end, GetIndex = function(u) return u end,
			GetAbsOrigin = function(u) return {x = u == ally and ally.x or 0, y = 0, z = 0} end},
		NPC = {HasModifier = no, IsStunned = no, HasState = no, IsIllusion = no, HasScepter = no,
			GetMana = function() return o.mana or 1000 end, GetMaxMana = function() return 1000 end},
		Ability = {GetName = function(a) return a end, GetLevel = function() return 1 end, GetToggleState = function() return w.on end,
			Toggle = function(a)
				w.orders[#w.orders + 1] = a
				if w.accept then w.on = not w.on end
				return w.accept
			end},
	}, {__index = _G})
	env.mark = function(a) w.marks = w.marks + 1 env.sent[a] = w.t end
	env.rd = {last_t = 0, MIN_DT = 0, ROOTED = 8, DISARMED = 9, ATTACK_IMMUNE = 10, armlet_toggle_t = -99, shared = {},
		DISPEL_SPELLS = {}, SELF_SAVE_SPELLS = {}, TEAM_SAVE_SPELLS = {"voodoo_restoration"},
		reset = function() env.rd.last_t = 0 end, restore = no, guard_step = no, armlet = no, try_item_self = no, try_item_ally = no, shukuchi_ready = no,
		sample = function(u) return u == ally and 0.4 or 0, 9 end,
		scan_inv = function() return {item_revenants_brooch = o.brooch} end, get_spells = none,
		find_spell = function(_, name) return name == "voodoo_restoration" and o.voodoo or nil end}
	env.fight = {heroes = function() return o.ally_hp and {ally} or {} end, enemies = function() return o.units or {} end,
		reactive_cast_until = zero, save_protected = no, lethal_eta = no, need_bloodstone = no}
	local helper = src:find("function rd.toggle(", 1, true) and cut("function rd.toggle(", "\nend\n") .. "\nend\n" or ""
	assert(load(helper .. cut("function fight.reactive_defense_tick(", "do\n\tlocal prev_reset"), "reactive", "t", env))()
	function w.tick(t)
		w.t = t
		return env.fight.reactive_defense_tick("hero", "dc_selfplay", true, {})
	end
	return w
end

local FOES = {{x = 100, y = 0}}
local CASES = {
	{"idle Voodoo off", {voodoo = "voodoo"}, true},
	{"idle Brooch off", {brooch = "brooch"}, true},
	{"self save Voodoo on", {voodoo = "voodoo", hp = 200, units = FOES}, false},
	{"team save Voodoo on", {voodoo = "voodoo", ally_hp = 200, units = FOES}, false},
}
for _, c in ipairs(CASES) do
	check(c[1] .. ": a refused toggle is not counted as a cast", function()
		local w = reactive(c[2])
		w.on, w.accept = c[3], false
		assert(w.tick(10) == false and #w.orders >= 1 and w.marks == 0, "refused toggle reported as done")
		local sent = #w.orders
		w.accept = true
		assert(w.tick(10.1) == true and #w.orders == sent + 1 and w.marks == 1, "no retry after a refused toggle")
	end)
	check(c[1] .. ": an accepted toggle is sent once in half a second", function()
		local w = reactive(c[2])
		w.on = c[3]
		assert(w.tick(10) == true and #w.orders == 1 and w.marks == 1, "toggle not sent")
		w.on = c[3]
		assert(w.tick(10.3) == false and #w.orders == 1, "toggle repeated too early")
		assert(w.tick(10.6) == true and #w.orders == 2, "toggle not repeated after half a second")
	end)
end
check("a toggle stamp from before a clock restart does not block the next one", function()
	local w = reactive({voodoo = "voodoo"})
	assert(w.tick(5000) == true and w.marks == 1)
	w.on = true
	assert(w.tick(20) == true and w.marks == 2, "old stamp blocks the toggle")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("rf fight OK")
