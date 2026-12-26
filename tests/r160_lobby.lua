local src = assert(io.open(arg[1], "rb")):read("a"):gsub("\r\n", "\n")
local function cut(a, b)
	local i = assert(src:find(a, 1, true), a)
	local j = assert(src:find(b, i, true), b)
	return src:sub(i, j - 1)
end
local failed, count = {}, 0
local function report(name, f)
	count = count + 1
	local ok, e = pcall(f)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(e) end
end
local code = cut("local function role_ranked_order(", "\nlocal function try_pick()") .. cut("local function try_pick()", "\nend\n") .. "\nend\n"
local coll = cut("local function collection_order(", "\nlocal tickets = {}")
local rot = cut("local function rotated_order(", "\n\tpick.rot_order = fresh") .. "\n\tpick.rot_order = fresh\n\treturn fresh\nend\n"
local sw = cut("local function souvenir_wait()", "\nlocal function hero_order()")
local names = {"a", "b", "c", "d", "e"}
local function lobby(o)
	local ACH = o.ACH
	local cmds, t, sel = {}, 0, 0
	local H = {} for i, n in ipairs(names) do H[n] = {id = i} end
	local env = setmetatable({
		ACH = ACH, HEROES = H, ORDER = names, MSG = {unlock_reply = 1}, gc = {known = true}, now = function() return t end,
		pick = {tried = {}, since = 0, select_started = 0}, S = {pool = setmetatable({}, {__index = function(_, k) return k end})},
		pick_mode = function() return o.mode end, diff5_active = function() return false end, selected_hero_id = function() return sel end,
		hero_by_id = function(i) return names[i] end, hero_id = function(n) return H[n].id end, teammate_picked_ids = function() return o.taken or {} end,
		my_slot_index = function() return 1, 1 end, ticket_waiting = function() return false end, is_unlocked = function() return true end,
		souvenir_unlocked = function() return true end, fit_for = function() return o.fits or {} end, COLLECTION_SOUVENIRS = o.sv or {},
		hero_order = function() return {table.unpack(names)}, #names end, Log = {Write = function() end},
		pool_status = function(s) o.status = s end,
		ui = {pick_delay = {Get = function() return 0 end}, slot_stagger = {Get = function() return 0 end}, pick_retry = {Get = function() return 4 end}},
		Engine = {ExecuteCommand = function(c) cmds[#cmds + 1] = c:match("hero_(%w+)$") sel = H[cmds[#cmds]].id end},
	}, {__index = _G})
	env.HEROES = H
	env.TEAM = {hero_primary_role = function() return "X" end}
	local f = assert(load(coll .. rot .. sw .. "\nlocal function ranked(o) return collection_order(o, pick_mode()) end\n" .. code .. "\nreturn try_pick", "x", "t", env))()
	local at
	for i = 0, 80 do t = i * 0.5 f() if #cmds > 0 and not at then at = t end end
	return cmds[1], at, env
end
local function ach(o) o = o or {} return {gc_synced = o.synced, souvenirs = o.souvenirs or {}, collection_recent = {}, save = function() end,
	has_souvenir = function(k) return (o.souvenirs or {})[k] end, has_relic = function() return false end, relics_done = function() return false end, has_diff5 = function() return false end} end
report("rotation does not repeat a hero until the others had a turn", function()
	math.randomseed(7) local A, hist, rep = ach(), {}, 0
	for i = 1, 200 do local h = lobby({ACH = A, mode = 3}) hist[i] = h for k = 1, 4 do if hist[i - k] == h then rep = rep + 1 end end end
	assert(rep == 0, "repeats " .. rep)
end)
report("a hero that still misses souvenirs goes first", function()
	local A = ach({synced = true, souvenirs = {xa = true}}) A.collection_recent = {"b"}
	local h = lobby({ACH = A, mode = 6, sv = {a = {"xa"}, b = {"xb"}}, fits = {r = 4}})
	assert(h == "b", tostring(h))
end)
report("nothing left to collect still picks a hero in time", function()
	local A, seen = ach({synced = true, souvenirs = {z = true}}), {}
	for i = 1, 5 do local h, at = lobby({ACH = A, mode = 4}) assert(h, "no pick") assert(at > 15 and at < 17, at) assert(not seen[h], "same hero " .. h .. " again") seen[h] = true end
end)
report("missing collection data does not leave the lobby without a hero", function()
	local h, at = lobby({ACH = ach(), mode = 4, sv = {c = {"xc"}}}) assert(h == "c" and at > 15 and at < 17, tostring(h) .. tostring(at))
end)
report("negative: a normal souvenir pick stays at once", function()
	local h, at = lobby({ACH = ach({synced = true}), mode = 4, sv = {c = {"xc"}}}) assert(h == "c" and at == 0, tostring(h) .. tostring(at))
end)
report("a new language keeps the saved settings", function()
	local head = '__loaders["assets.dc_menu"] = function()'
	local c = cut(head, "\nfunction M.group(") .. "\nreturn M\nend"
	local cfg = {}
	local function boot(lang)
		local l = {}
		load(c, "m", "t", setmetatable({__loaders = l, Menu = {Find = function() return lang and {List = function() return {lang} end, Get = function() return 0 end} end},
			Config = {ReadString = function(a, b, d) return cfg[b] or d end, WriteString = function(a, b, v) cfg[b] = v end}}, {__index = _G}))()
		return l["assets.dc_menu"]()
	end
	boot(nil) assert(next(cfg) == nil)
	local m1 = boot("ru") local m2 = boot("en")
	assert(m1.main == "Главная" and m2.main == m1.main and m2.pick == m1.pick and m2.is_ru == false, m2.main)
	cfg = {} assert(boot("en").main == "Autoplay" and boot("ru").main == "Autoplay" and boot("ru").is_ru)
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("OK " .. count)
