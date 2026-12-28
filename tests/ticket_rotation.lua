local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(a, b)
	local i = assert(src:find(a, 1, true), a)
	local j = assert(src:find(b, i, true), b)
	return src:sub(i, j - 1)
end
local names = {"a", "b", "c", "d", "e", "f"}
local scarce = {c = 1, f = 2, a = 3, e = 4, b = 5, d = 6}
local rotate = "local function rotated_order("
local code = cut("local function collection_order(", "\nlocal tickets = {}")
	.. "\n" .. cut(rotate, "\n\tpick.rot_order = fresh") .. "\n\tpick.rot_order = fresh\n\treturn fresh\nend\n"
	.. cut("local function ticket_rank(", "\nlocal function pool_status(") .. "\n"
	.. cut("local function souvenir_wait()", "\nlocal function hero_order()") .. "\n"
	.. cut("local function chosen_hero()", "\nend\n") .. "\nend\n"
	.. cut("local function role_ranked_order(", "\nlocal function try_pick()") .. "\n" .. cut("local function try_pick()", "\nend\n") .. "\nend\n"
	.. "return try_pick, chosen_hero"
local function lobby(ACH, mode, o)
	o = o or {}
	local H, by, rewards, counts = {}, {}, {}, {}
	for i, n in ipairs(names) do
		H[n], by[i], rewards[n], counts[i] = {id = i}, n, {i}, o.random and math.random(0, 3) or scarce[n]
	end
	local cmd, sel, t = nil, 0, 100
	local on = {Get = function() return not o.farm_off end}
	local env = setmetatable({ACH = ACH, HEROES = H, ORDER = names, MSG = {unlock_reply = 1}, gc = {known = true, season = 1, account = 7},
		now = function() return t end, pick = {tried = {}, since = 0, select_started = 0}, S = {pool = {}}, pick_mode = function() return mode end,
		diff5_active = function() return false end, selected_hero_id = function() return sel end, hero_by_id = function(i) return by[i] end,
		hero_id = function(n) return H[n].id end, teammate_picked_ids = function() return {} end, my_slot_index = function() return 1, 1 end,
		ticket_waiting = function() return false end, is_unlocked = function(n) return n ~= o.locked end, souvenir_unlocked = function() return true end,
		fit_for = function() return {} end, COLLECTION_SOUVENIRS = {}, hero_order = function() local pool = {table.unpack(names, 1, o.pool)} return pool, #pool end,
		Log = {Write = function() end}, pool_status = function() end, TICKET_REWARDS = {rewards}, TICKET_WORLD = {5},
		tickets = {counts = counts, account = 7, world = 5}, TEAM = {hero_primary_role = function() return "X" end, role_score = function() return 0 end},
		ui = {farm = on, auto_pick = {Get = function() return true end}, pick_delay = {Get = function() return 0 end}, slot_stagger = {Get = function() return 0 end},
			pick_retry = {Get = function() return 4 end}},
		Engine = {ExecuteCommand = function(c) cmd = c:match("hero_(%w+)$") sel = H[cmd].id end}}, {__index = _G})
	local try, shown = assert(load(code, "lobby", "t", env))()
	local expected = shown()
	try()
	assert(cmd == expected, "the menu shows " .. tostring(expected) .. " but the pick is " .. tostring(cmd))
	try()
	return cmd
end
local function ach(recent)
	return {collection_recent = recent or {}, save = function() end, has_diff5 = function() return false end, has_souvenir = function() return false end,
		has_relic = function() return false end, relics_done = function() return false end}
end
local function play(A, mode, n, o)
	local out = {}
	for i = 1, n do out[i] = lobby(A, mode, o) end
	return table.concat(out)
end

math.randomseed(3)
local A = ach()
assert(play(A, 3, 6) == "cfaebd", "six picks take six heroes, the scarcest unplayed one first")
local second = play(A, 3, 6)
assert(second == "cfaebd", "a new round holds every hero again: " .. second)
for _, size in ipairs({3, 4, 6}) do
	for _, random in ipairs({false, true}) do
		local P = ach()
		local all = play(P, 3, size * 8, {pool = size, random = random})
		for first = 1, #all, size do
			local round, seen = all:sub(first, first + size - 1), {}
			for h in round:gmatch(".") do
				assert(not seen[h], "a hero twice in one round of " .. size .. ": " .. all)
				seen[h] = true
			end
			assert(first == 1 or all:sub(first, first) ~= all:sub(first - 1, first - 1), "the same hero twice in a row: " .. all)
		end
	end
end
local last = second:sub(-1)
for _ = 1, 40 do
	local h = lobby(A, 3)
	assert(h ~= last, "the same hero twice in a row")
	last = h
end
local seen = {}
for h in play(A, 3, 12):gmatch(".") do seen[h] = true end
for _, n in ipairs(names) do assert(seen[n], "a hero is never reached: " .. n) end
assert(play(ach({"c", "f"}), 3, 1) == "a", "heroes from the saved history count as played")
assert(play(ach({"f", "e", "d", "c", "b", "a"}), 3, 6) == "cfaebd", "a saved history with every hero starts a new round")
assert(play(ach(), 3, 6, {locked = "c"}) == "faebdf", "a locked hero does not stop the rotation")
local plain = play(ach(), 3, 6, {farm_off = true})
for _, n in ipairs(names) do assert(plain:find(n, 1, true), "guard: rotation without tickets") end
local B = ach()
assert(play(B, 0, 3) == "ccc" and #B.collection_recent == 0 and B.rotation_round == nil, "guard: list order keeps the plain ticket ranking")
local C = ach()
play(C, 6, 3)
assert(C.rotation_round == nil and #C.collection_recent == 3, "guard: farm goals do not touch the round")
assert(not cut("pick.select_started, ", "\n"):find("rot_order", 1, true), "the order shown before hero selection must stay the order of the pick")
print("ticket rotation OK")
