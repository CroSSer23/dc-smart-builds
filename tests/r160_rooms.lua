local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(a, b)
	local i = assert(src:find(a, 1, true), a)
	local j = assert(src:find(b, i + #a, true), b)
	return src:sub(i, j - 1)
end
local function chunk(code, env) return assert(load(code, "r160_rooms", "t", setmetatable(env, {__index = _G})))() end
local failed, count = {}, 0
local function check(name, fn)
	count = count + 1
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function none() end
local function yes() return true end
local V = {}
V.__index = V
V.__sub = function(a, b) return setmetatable({x = a.x - b.x, y = a.y - b.y, z = 0}, V) end
function V:Length2D() return math.sqrt(self.x ^ 2 + self.y ^ 2) end
local function vec(x) return setmetatable({x = x, y = 0, z = 0}, V) end

local function walk_out(start, left0, danger, calm)
	local run = {hold = {exit = vec(0), pos = vec(0)}, encounter = "combat_1_bubble_frogs", wall_version = 1, stage_start_at = 0}
	local t, x = 100, start
	local plates = {refresh_trees = none, exit_tail = none}
	local env = {run = run, plates = plates, ui = {ported_extra = {Get = yes}}, fight = {}, spot = {}, shared = {}, follow = none,
		ensure_path = function(p) return {from = p} end}
	chunk(cut("function plates.exit_bend(", "function plates.exit_tail("), env)
	chunk(cut("function plates.exit_window(", "function plates.exit_pressure("), env)
	local first = src:find("\t\t\tlocal leaving = run.hold and", 1, true) and "\t\t\tlocal leaving = run.hold and" or "\t\t\tlocal follow_bend = bend"
	local decide = chunk("return function(bend, free_wave, eff_d, left, travel, buf, early)\n" ..
		cut(first, "\t\t\tif ui.fight:Get() and cw >= 4 and eff_d > 600") .. "\nreturn follow_bend end", env)
	local turns, prev = 0, nil
	while t < 100 + left0 do
		local left, d = left0 - (t - 100), math.abs(x)
		local bend, rem
		if left <= 35 then bend, rem = plates.exit_bend(run.hold, vec(x), vec(0), t) end
		local path = rem or d
		local travel = math.max(1.22 * path, 1.45 * d, 1.35 * (d + 420)) / 300
		local buf = danger and math.floor(t * 2) % 2 == 0 and 10 or 5
		if calm then travel, buf = math.max(1.15 * path, 1.2 * d) / 300, 3 end
		local go = decide(bend, not plates.exit_window(left, travel, buf, calm), math.max(d, path), left, travel, buf, calm and 0 or 4) and true or false
		if prev ~= nil and go ~= prev then turns = turns + 1 end
		prev = go
		if go or left < travel + buf then x = math.max(0, x - 30) else x = math.min(start, x + 30) end
		t = t + 0.1
	end
	return turns, x
end

check("a hero that started to leave does not turn back again and again", function()
	for _, c in ipairs({{1500, 34}, {1500, 34, true}, {700, 30}, {2500, 34}}) do
		local turns, x = walk_out(table.unpack(c))
		assert(turns <= 12, c[1] .. ": turns " .. turns)
		assert(x < 440, c[1] .. ": never reached the exit")
		local early = walk_out(c[1], c[2])
		turns, x = walk_out(c[1], c[2], false, true)
		assert(turns <= 6 and turns < early, c[1] .. ": healthy turns " .. turns .. " of " .. early)
		assert(x < 440, c[1] .. ": healthy never reached the exit")
	end
end)

check("the start plate is held until the wave begins", function()
	local code = cut("\tlocal holdout_wait = NPC.HasModifier(hero", "\tif ui.objectives:Get() and on_stage_plate")
	local function held(w)
		local env = {PLATE = "P", now = function() return w.t or 105 end, NPC = {HasModifier = function(_, m) return w.off ~= true and m == "P" end},
			run = {objectives = {StandOnPressurePlate = w.obj ~= false}, encounter = w.room or "combat_13_holdout_stadium", stage_start_at = 100, holdout_go_at = w.go},
			wants = function(o) return o == "Survive" or o == "StandOnPressurePlate" and w.obj == false end, phase_left = none,
			fight = {enemies = function(_, _, r) return (w.enemy or 1500) <= r and {1} or {} end}}
		return chunk("local hero, pos = {}, {}\n" .. code .. "\nreturn on_stage_plate and true or false", env)
	end
	assert(held({}), "walked off to a distant creep")
	assert(not held({enemy = 800}), "negative: an enemy is close")
	assert(not held({go = 104}), "negative: the wave has begun")
	assert(held({go = 50}), "a signal of an earlier room")
	assert(not held({t = 121}), "negative: waited long enough")
	assert(not held({room = "combat_5_x"}), "negative: another room")
end)

check("only our settings are decoded at the start of a run", function()
	local slice = chunk(cut("local function cfg_slice(", "local function cfg_print()") .. "\nreturn cfg_slice", {})
	local function key(k, v) return '\n    "' .. k .. '": ' .. v end
	local P = "Miscellaneous/Other/Dark Carnival/"
	local list = {key("A/B", '{\n        "' .. P .. 'x": true\n    }'), key(P .. "Shop/One", "true"), key("General/Main/Dodger/Main/General/Enable", "false"), key("Z/Y", "1"), key(P .. "Shop/Two", '{\n        "a": true\n    }')}
	for _, nl in ipairs({"\n", "\r\n"}) do
		local out = slice(("{" .. table.concat(list, ",") .. "\n}"):gsub("\n", nl))
		assert(out:find("Shop/One", 1, true) and out:find("Shop/Two", 1, true) and out:find("Dodger", 1, true), out)
		assert(not out:find("Z/Y", 1, true) and not out:find("A/B", 1, true), "foreign keys left")
		assert(out:sub(1, 1) == "{" and out:sub(-1) == "}" and select(2, out:gsub("{", "")) == select(2, out:gsub("}", "")), out)
	end
	assert(slice('{"one":1}') == '{"one":1}', "negative: another layout is decoded whole")
end)

check("an item set to never buy does not stay pinned", function()
	local banned = {}
	local B = {excluded = function(id) return banned[id] == true end}
	chunk(cut("function B.keep_pin(o)", "function B.manual_choice("), {B = B, ui = {manual_pin = {Get = yes}}})
	local o = {item = "item_butterfly", pinned = true, manual_pin = true}
	assert(B.keep_pin(o), "negative: a manual pin is kept")
	banned.item_butterfly = true
	assert(B.keep_pin(o) == false)
end)

check("the last shop may spend spare gold in strict mode", function()
	local line = assert(src:match("\n([^\n]*p%.spare = B%.spare_items%([^\n]*)"))
	local run = function(strict, round)
		local p = {flexible = true}
		assert(load("local p, strict, c, state, B, rule, flex = ...\n" .. line))(p, strict, {round = round}, {}, {spare_items = function() return {1} end, owned_boot_branch = none})
		return p.spare ~= nil
	end
	assert(run(true, 14) and run(false, 14) and run(false, 10))
	assert(not run(true, 12), "negative: strict keeps to the build before the last shop")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("OK " .. count)
