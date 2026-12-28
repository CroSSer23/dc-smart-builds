local f = assert(io.open(assert(arg[1]), "rb"))
local code = f:read("a")
f:close()
local w = assert(io.open("tests/whole_bundle.lua", "rb"))
local base, cuts = w:read("a"):gsub('\r\n', "\n"):gsub('\ncheck%("every callback runs in the camp.*$', "\n")
w:close()
assert(cuts == 1, "tests/whole_bundle.lua no longer has the checks this file cuts off")
local function swap(from, to)
	local at, stop = base:find(from, 1, true)
	assert(at and not base:find(from, stop, true), "mock changed: " .. from)
	base = base:sub(1, at - 1) .. to .. base:sub(stop + 1)
end
swap("local widgets = {}\n", "local widgets, groups = opt.keep or {}, {}\n\tW.order, W.groups, W.sets, W.saved = {}, groups, {}, opt.saved or {}\n")
swap("widgets[key] = widgets[key] or widget(key, value, list)", [[if not widgets[key] then
					if W.saved[key] ~= nil then value = W.saved[key] end
					widgets[key] = widget(key, value, list)
					widgets[key].kind = kind
				end
				W.order[#W.order + 1] = key]])
swap("widgets[key] = widgets[key] or widget(key, default)", [[if not widgets[key] then
				if W.saved[key] ~= nil then default = W.saved[key] end
				widgets[key] = widget(key, default)
				widgets[key].kind = "Slider"
			end
			W.order[#W.order + 1] = key]])
swap("function w:Set(v) self.value = v return true end", [[function w:Set(a, b)
			W.sets[#W.sets + 1] = path
			if b ~= nil then self.value[a] = b else self.value = a end
			return true
		end]])
swap("local g = {}\n", "local g = groups[path] or {shown = true}\n\t\tif groups[path] then return g end\n\t\tgroups[path] = g\n\t\tfunction g.Visible(_, b) g.shown = b end\n\t\tfunction g.Parent() return {Visible = function(_, b) W.tabs = W.tabs or {} W.tabs[path:match(\"^[^|]+|[^|]+|[^|]+|([^|]+)\")] = b end} end\n")
swap("local widgets, groups = opt.keep", "W.opt = opt\n\tlocal widgets, groups = opt.keep")
local env = setmetatable({}, {__index = _G})
env._G = env
swap("io = {open = function() return nil end},", "io = {open = function(_, mode) return opt.files ~= false and mode == \"ab\" and {close = function() end, write = function() return true end, seek = function() return 0 end} or nil end},")
local function chunk(src)
	env.arg = nil
	local mock = base:gsub("^.-\nlocal failed = {}\n", "local src = ...\nlocal failed = {}\n", 1)
	assert(load(mock, "mock", "t", env))(src)
	return env.whole_world
end
local ROOT = "Miscellaneous|Other|Dark Carnival|"
local ALL = "Autoplay|Quick start|Show All Settings"
local PAGES = {"Autoplay", "Fight", "Shop", "Lobby", "Leave & Service"}
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function at(W, id) return assert(W.widgets[ROOT .. id], "no widget " .. id) end
local function start(opt)
	opt = opt or {}
	local saved = {}
	for id, v in pairs(opt.saved or {}) do saved[ROOT .. id] = v end
	opt.saved = saved
	local W = chunk(opt.src or code)(opt)
	W.loaded_sets = #W.sets
	W.hud = env.whole_shop({})
	if not opt.idle then W.tick(20) end
	W.clean()
	return W
end
local function press(W, id, v)
	local w = at(W, id)
	w.value = v
	if w.fn then w.fn(w) end
end
local function group_of(id) return id:match("^([^|]+|[^|]+)|") end
local function rows(W, page)
	local list, n, seen = {}, 0, {}
	for _, key in ipairs(W.order) do
		local id = key:sub(#ROOT + 1)
		if not seen[id] and id:match("^[^|]+") == page and select(2, id:gsub("|", "")) == 2 then
			seen[id] = true
			if W.widgets[key].shown and W.groups[ROOT .. group_of(id)].shown then n, list[id] = n + 1, true end
		end
	end
	return n, list
end
local function picture(W, skip)
	local out = {}
	for key, w in pairs(W.widgets) do if key ~= skip then out[key] = w.shown ~= false end end
	for key, g in pairs(W.groups) do out["group " .. key] = g.shown ~= false end
	return out
end
local function same(a, b, what)
	for k, v in pairs(a) do assert(b[k] == v, what .. ": " .. k .. " is " .. tostring(b[k]) .. ", want " .. tostring(v)) end
	for k in pairs(b) do assert(a[k] ~= nil, what .. ": extra " .. k) end
end

local WANT = {
	Autoplay = {"Quick start", "Show All Settings", "Run status", "Current binds", "Normal run", "Farm achievements", "Manual run", "Start tip", "Release controls",
		"/Self-Play", "Enable", "Pause Key", "Show Status", "/Dodger", "Dodger Mode", "Dodger: looking…", "/Emergency Stop", "Emergency Stop Key"},
	Fight = {"What It Does", "Fight", "Combat Style", "Use Items", "/Objectives", "Objectives", "Optional Objectives", "Sideshows", "Farm Open Gate",
		"/Combo", "Enable", "Combo Key"},
	Shop = {"Build Helper", "Enable", "/Auto-Buy", "Max Lives First", "Purchase Mode", "Auto-Reroll Shop", "Build targets sniper", "Build exclusions sniper"},
	Lobby = {"Hero Select", "Auto Pick", "Hero Order", "Heroes", "Ready Up", "/Upgrades", "Spend Upgrade Points", "Unlock Heroes Mode",
		"/Auto Search", "Enable", "Difficulties", "Status", "/Telegram & Party", "Telegram Network",
		"/Achievements", "Farm Souvenirs", "Farm Relics", "Achievement Progress", "Achievement Diff5 Progress"},
	["Leave & Service"] = {"Auto-Leave", "Auto Disconnect End", "Auto Leave", "Status: Idle", "/Compatibility", "Restore Umbrella dodger",
		"/Bug Report", "What went wrong", "Auto send runs", "Send bug report", "Auto report status", "/Run Statistics", "Stats Total",
		"/Pilot Updates", "Pilot Auto Update", "Pilot Update Action"},
}
local counts = {}
check("short mode shows exactly the essential rows of every page", function()
	local W = start()
	assert(at(W, ALL).value == false and at(W, ALL).kind == "Switch", "the switch is not off by default")
	assert(W.order[1] == ROOT .. ALL, "the switch is not the first row")
	for _, page in ipairs(PAGES) do
		local n, got = rows(W, page)
		local group, want = nil, {}
		for i, id in ipairs(WANT[page]) do
			if i == 1 or id:sub(1, 1) == "/" then group = id:gsub("^/", "") else want[page .. "|" .. group .. "|" .. id] = true end
		end
		for id in pairs(want) do assert(got[id], "missing " .. id) end
		for id in pairs(got) do assert(want[id], "extra " .. id) end
		counts[page] = {after = n}
	end
	press(W, ALL, true)
	for _, page in ipairs(PAGES) do
		counts[page].before = rows(W, page) - (page == "Autoplay" and 1 or 0)
		assert(counts[page].before >= counts[page].after - 1, page)
	end
	assert(rows(W, "Shop") > 15, "the full shop page is not back")
end)

check("a file error is shown in the short menu", function()
	local group = "Leave & Service|Run History"
	assert(at(start({files = false}), group .. "|Run summary").shown, "the error is hidden")
	local W = start()
	assert(not at(W, group .. "|Run summary").shown and not W.groups[ROOT .. group].shown, "rows without an error are shown")
end)

check("choices made on the two removed pages keep working in their new place", function()
	local moves = {["Goals|Achievements|Farm Souvenirs"] = "Lobby|Achievements|Farm Souvenirs", ["Goals|Achievements|Farm Relics"] = "Lobby|Achievements|Farm Relics",
		["Memory & Stats|Run Memory|Learn From Runs"] = "Leave & Service|Run Memory|Learn From Runs"}
	for _, on in ipairs({false, true}) do
		local saved = {}
		for old in pairs(moves) do saved[old] = on end
		local W = start({saved = saved})
		assert(W.tabs.Goals == false and W.tabs["Memory & Stats"] == false, "an old page is still in the list")
		for old, new in pairs(moves) do
			assert(at(W, new).value == on and at(W, old).value == on, "choice lost: " .. old)
			press(W, new, not on)
			W.tick(20)
			assert(at(W, new).value == not on and at(W, old).value == not on, "new choice lost: " .. new)
			at(W, old).value = on
			W.tick(20)
			assert(at(W, new).value == on, "another config is not followed: " .. old)
		end
		press(W, ALL, true)
		for _, page in ipairs({"Goals", "Memory & Stats"}) do assert(rows(W, page) == 0, "rows left on " .. page) end
	end
end)

check("empty groups disappear with their rows and come back", function()
	local W = start()
	local empty = {"Autoplay|Pilot", "Fight|Captains", "Fight|Units", "Shop|Shop Debug", "Leave & Service|Visuals"}
	for _, on in ipairs({false, true, false}) do
		press(W, ALL, on)
		for _, g in ipairs(empty) do assert(W.groups[ROOT .. g].shown == on, g) end
	end
	for path, g in pairs(W.groups) do
		if g.shown and select(2, path:gsub("|", "")) == 4 then
			local any = false
			for key, w in pairs(W.widgets) do any = any or key:sub(1, #path + 1) == path .. "|" and w.shown end
			assert(any or path:find("Fight|Achievements", 1, true), "empty box " .. path)
		end
	end
end)

check("full mode shows what the menu without short mode shows", function()
	local at_sync = code:find("\tM.full = M.all == nil or M.all:Get() == true", 1, true)
	assert(at_sync, "no short mode")
	local plain = code:gsub("M%.full = M%.all == nil or M%.all:Get%(%) == true", "M.full = true", 1)
	local head = assert(plain:find("function M.brief(rows, group)", 1, true))
	plain = plain:sub(1, head + #"function M.brief(rows, group)" - 1) .. " do return end" .. plain:sub(head + #"function M.brief(rows, group)")
	for _, saved in ipairs({{}, {["Shop|Auto-Buy|Max Lives First"] = false, ["Shop|Auto-Buy|Purchase Mode"] = 3}, {["Autoplay|Self-Play|Show Status"] = false, ["Leave & Service|Auto-Leave|Auto Leave"] = 0},
		{["Lobby|Telegram & Party|Telegram Network"] = true, ["Fight|Objectives|Sideshows|Minigame Settings|Umbrella Minigames"] = false}}) do
		local full = {[ALL] = true}
		for k, v in pairs(saved) do full[k] = v end
		local want = picture(start({src = plain, saved = saved}))
		same(want, picture(start({saved = full})), "loaded in full mode")
		local W = start({saved = saved})
		press(W, ALL, true)
		same(want, picture(W), "switched to full mode")
	end
end)

check("a changed setting stays visible, its row never vanishes while it is edited", function()
	local changed = {["Shop|Auto-Buy|Build Source"] = 1, ["Shop|Auto-Buy|Defensive Mobility Items"] = true, ["Leave & Service|Auto-Leave|Disconnect Wait"] = 300,
		["Autoplay|Dodger|Dodger Key"] = 77, ["Fight|Captains|Finish Captains"] = {sniper = true, axe = true}, ["Fight|Units|Focus"] = 1,
		["Leave & Service|Run History|Config Name"] = "mine", ["Fight|Combo|Combo Items"] = {}}
	local W = start({saved = changed})
	for id in pairs(changed) do
		assert(at(W, id).shown, "hidden: " .. id)
		assert(W.groups[ROOT .. group_of(id)].shown, "group hidden: " .. id)
	end
	assert(not at(W, "Fight|Units|Golem dodge").shown and not at(W, "Shop|Auto-Buy|Protect Components").shown, "unchanged rows shown")
	press(W, "Shop|Auto-Buy|Defensive Mobility Items", false)
	W.tick(20)
	assert(at(W, "Shop|Auto-Buy|Defensive Mobility Items").shown, "the row vanished under the cursor")
	press(W, ALL, true)
	press(W, "Shop|Auto-Buy|Protect Components", false)
	press(W, ALL, false)
	assert(not at(W, "Shop|Auto-Buy|Defensive Mobility Items").shown, "a row set back to its default stays")
	assert(at(W, "Shop|Auto-Buy|Protect Components").shown, "a row changed in the full menu is hidden")
	local gear = start({saved = {["Shop|Auto-Buy|Hero And Team Item Rules|Hero Rules|Kunkka Echo Sabre"] = true, ["Leave & Service|Auto-Leave|Surrender Hopeless Solo|Surrender Settings|Max Kill Time"] = 200}})
	assert(at(gear, "Shop|Auto-Buy|Hero And Team Item Rules").shown and at(gear, "Leave & Service|Auto-Leave|Surrender Hopeless Solo").shown, "a change inside a gear is out of reach")
end)

check("folds and the short menu both have to agree", function()
	local W = start({saved = {["Autoplay|Self-Play|Show Round"] = false, ["Shop|Auto-Buy|Next Boss"] = 3, ["Shop|Auto-Buy|Lives Only Before Boss"] = false}})
	local round, timer, boss, lives = at(W, "Autoplay|Self-Play|Show Round"), at(W, "Autoplay|Self-Play|Show Timer"), at(W, "Shop|Auto-Buy|Next Boss"), at(W, "Shop|Auto-Buy|Lives Only Before Boss")
	local function expect(a, b, c, d, what)
		local got = table.concat({tostring(round.shown), tostring(timer.shown), tostring(boss.shown), tostring(lives.shown)}, " ")
		local want = table.concat({tostring(a), tostring(b), tostring(c), tostring(d)}, " ")
		assert(got == want, what .. ": got " .. got .. ", want " .. want)
	end
	local function fold(open)
		at(W, "Autoplay|Self-Play|Show Status").value = open
		at(W, "Shop|Auto-Buy|Purchase Mode").value = open and 2 or 0
		press(W, "Shop|Auto-Buy|Max Lives First", not open)
		W.tick(20)
	end
	fold(false)
	expect(false, false, false, false, "folded, short")
	press(W, ALL, true)
	expect(false, false, false, false, "folded, full")
	fold(true)
	expect(true, true, true, true, "open, full")
	press(W, ALL, false)
	expect(true, false, true, true, "open, short")
	fold(false)
	expect(false, false, false, false, "folded again, short")
	for _, on in ipairs({true, false, true}) do
		press(W, ALL, on)
		W.tick(20)
		for _, id in ipairs({"Shop|Auto-Buy|Free Rolls Only", "Shop|Auto-Buy|No Paid Rerolls", "Lobby|Hero Select|Fill Missing Role", "Lobby|Hero Select|Hero Priority Mode", "Lobby|Hero Select|Pool Status",
			"Lobby|Hero Select|Diff5 Warning", "Leave & Service|Compatibility|Umbrella dodger status", "Fight|What It Does|Arena Tactics", "Fight|Sniper|Assassinate Captains", "Lobby|Telegram & Party|TG Key",
			"Lobby|Telegram & Party|Auto Party Finder", "Autoplay|Quick start|Undo start"}) do assert(not at(W, id).shown, "made visible: " .. id) end
	end
end)

check("hearts before a boss can be switched off once hearts are off", function()
	local id = "Shop|Auto-Buy|Lives Only Before Boss"
	local W = start()
	assert(not at(W, id).shown, "shown while hearts are on")
	press(W, "Shop|Auto-Buy|Max Lives First", false)
	assert(at(W, id).shown and at(W, id).value == true, "the bot buys hearts and the row is hidden")
end)

check("settings changed by a preset or another config appear without a reload", function()
	local W = start()
	at(W, "Shop|Auto-Buy|Build Source").value = 1
	at(W, "Leave & Service|Auto-Leave|Safe Leave").value = false
	W.tick(60)
	assert(at(W, "Shop|Auto-Buy|Build Source").shown and at(W, "Leave & Service|Auto-Leave|Safe Leave").shown, "changed rows stay hidden")
end)

check("Telegram rows follow the network switch in the short menu", function()
	local W = start({saved = {["Lobby|Telegram & Party|Telegram Network"] = true}})
	local TG = "Lobby|Telegram & Party|"
	at(W, TG .. "Telegram Network").value = true
	W.tick(20)
	for id, want in pairs({["TG Key"] = true, ["TG Party Status"] = true, ["TG Match Logs"] = true, ["Auto Party Finder"] = true}) do assert(at(W, TG .. id).shown == want, id) end
end)

check("combo ability list appears in the short menu only when a spell is off", function()
	local id = "Fight|Combo|Combo Abilities"
	for _, off in ipairs({false, true}) do
		local W = chunk(code)({saved = {}})
		W.cfg["dc_combo/spell:sniper_shrapnel_dc"] = off and 0 or nil
		local ability = {name = "sniper_shrapnel_dc", item = true, idx = 9}
		W.env.NPC.GetAbilityByIndex = function(_, i) return i == 0 and ability or nil end
		W.env.Ability.GetMaxLevel, W.env.Ability.GetLevel = function() return 4 end, function() return 1 end
		local list = at(W, id)
		function list:Update(items)
			self.list, self.value = {}, {}
			for i, r in ipairs(items) do self.list[i], self.value[r[1]] = r[1], r[3] end
		end
		W.hud = env.whole_shop({})
		W.tick(40)
		assert(#list:List() > 0, "the list was never filled")
		assert(list.shown == off, "spell off " .. tostring(off) .. ", shown " .. tostring(list.shown))
		press(W, ALL, true)
		assert(list.shown, "hidden in the full menu")
	end
end)

check("the switch writes no other setting and applies without a tick", function()
	local W = start()
	local before, sets = {}, #W.sets
	for key, w in pairs(W.widgets) do before[key] = w.value end
	for _, on in ipairs({true, false, true}) do
		press(W, ALL, on)
		assert(at(W, "Shop|Auto-Buy|Protect Components").shown == on, "not applied at once")
	end
	assert(#W.sets == sets, "Set() on " .. tostring(W.sets[#W.sets]))
	for key, w in pairs(W.widgets) do assert(key == ROOT .. ALL or w.value == before[key], "value changed: " .. key) end
	at(W, ALL).value = false
	W.tick(20)
	assert(not at(W, "Shop|Auto-Buy|Protect Components").shown, "a value loaded with another config is not followed")
end)

check("a script reload keeps the mode, with new widgets and with the old ones", function()
	for _, on in ipairs({true, false}) do
		local fresh = picture(start({saved = {[ALL] = on}, idle = true}))
		assert(fresh[ROOT .. "Shop|Auto-Buy|Protect Components"] == on, "mode is lost")
		local W = start({saved = {[ALL] = not on}, idle = true})
		at(W, ALL).value = on
		local again = start({keep = W.widgets, idle = true})
		assert(at(again, "Shop|Auto-Buy|Protect Components").shown == on and at(again, "Fight|Units|Focus").shown == on, "rows keep the old mode")
		for key, w in pairs(again.widgets) do assert(w == W.widgets[key], "recreated " .. key) end
	end
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
local line, before, after = {}, 0, 0
for _, page in ipairs(PAGES) do
	local c = counts[page]
	line[#line + 1], before, after = page .. " " .. c.before .. " -> " .. c.after, before + c.before, after + c.after
end
print("menu short: " .. table.concat(line, ", ") .. ", total " .. before .. " -> " .. after .. " OK")
