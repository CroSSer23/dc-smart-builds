local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function noop() end
local function yes() return true end

local function module_src(name)
	local head = '__modules[#__modules + 1] = {"' .. name .. '", '
	local i = assert(src:find(head, 1, true), name)
	local j = assert(src:find("\nend)()}", i, true), name)
	return "return " .. src:sub(i + #head, j + 6)
end

local function encode(v)
	if type(v) == "table" then
		if next(v) == nil or v[1] ~= nil then
			local out = {}
			for i, x in ipairs(v) do out[i] = encode(x) end
			return "[" .. table.concat(out, ",") .. "]"
		end
		local keys, out = {}, {}
		for k in pairs(v) do keys[#keys + 1] = k end
		table.sort(keys)
		for _, k in ipairs(keys) do out[#out + 1] = encode(tostring(k)) .. ":" .. encode(v[k]) end
		return "{" .. table.concat(out, ",") .. "}"
	elseif type(v) == "string" then
		return '"' .. v:gsub('[%c"\\]', function(c) return string.format("\\u%04x", c:byte()) end) .. '"'
	elseif v == nil then
		return "null"
	end
	return tostring(v)
end
local function decode(s)
	local pos = 1
	local value
	local function ws() pos = s:find("[^ \t\r\n]", pos) or #s + 1 end
	function value()
		ws()
		local c = s:sub(pos, pos)
		if c == "{" then
			local t = {}
			pos = pos + 1
			ws()
			if s:sub(pos, pos) == "}" then pos = pos + 1 return t end
			repeat
				local k = value()
				ws()
				assert(s:sub(pos, pos) == ":", "json colon at " .. pos)
				pos = pos + 1
				t[k] = value()
				ws()
				c = s:sub(pos, pos)
				pos = pos + 1
			until c ~= ","
			assert(c == "}", "json object at " .. pos)
			return t
		elseif c == "[" then
			local t = {}
			pos = pos + 1
			ws()
			if s:sub(pos, pos) == "]" then pos = pos + 1 return t end
			repeat
				t[#t + 1] = value()
				ws()
				c = s:sub(pos, pos)
				pos = pos + 1
			until c ~= ","
			assert(c == "]", "json array at " .. pos)
			return t
		elseif c == '"' then
			local out = {}
			pos = pos + 1
			while true do
				local ch = s:sub(pos, pos)
				assert(ch ~= "", "json string")
				if ch == '"' then pos = pos + 1 break end
				if ch == "\\" then
					local e = s:sub(pos + 1, pos + 1)
					if e == "u" then
						out[#out + 1] = utf8.char(tonumber(s:sub(pos + 2, pos + 5), 16))
						pos = pos + 6
					else
						out[#out + 1] = ({n = "\n", r = "\r", t = "\t", b = "\b", f = "\f"})[e] or e
						pos = pos + 2
					end
				else
					out[#out + 1] = ch
					pos = pos + 1
				end
			end
			return table.concat(out)
		end
		local word = s:match("^[%w%.%+%-]+", pos)
		assert(word, "json value at " .. pos)
		pos = pos + #word
		if word == "true" then return true elseif word == "false" then return false elseif word == "null" then return nil end
		return assert(math.tointeger(tonumber(word)) or tonumber(word), word)
	end
	return value()
end
local codec = {encode = function(_, v) return encode(v) end, decode = function(_, s) return decode(s) end}

local function widget(v)
	local w = {v = v}
	function w:Get() return self.v end
	function w:Set(x) self.v = x end
	w.ForceLocalization, w.ToolTip, w.SetCallback = noop, noop, noop
	return w
end
local function group()
	return {
		Find = noop, ForceLocalization = noop,
		Switch = function(_, _, d) return widget(d) end,
		Input = function(_, _, d) return widget(d) end,
		Label = function() return widget() end,
		Button = function() return widget() end,
	}
end
local menu = {main = "Main", service = "Service", group = function() return group() end, brief = function() end}

local DIR = "C:\\cheat"
local RUNS = DIR .. "\\dc_pilot_runs.jsonl"
local files, locked = {}, {}
local function open(path, mode)
	if mode:find("r") and (files[path] == nil or locked[path]) then return nil end
	if mode:find("w") or files[path] == nil then files[path] = "" end
	local pos = 0
	return {
		seek = function(_, whence, off)
			if whence == "end" then pos = #files[path] else pos = off or 0 end
			return pos
		end,
		read = function() local s = files[path]:sub(pos + 1) pos = #files[path] return s end,
		write = function(self, ...) files[path] = files[path] .. table.concat({...}) return self end,
		close = yes,
	}
end

local clk, gt, mid, alive = 0, 0, 51, true
local requests = {}
local hero = {}
local shared = {run = {on = true, encounter = "combat_9_sven_automaton", jr_gold = function() return 0 end}}
local GS = {DOTA_GAMERULES_STATE_GAME_IN_PROGRESS = 5, DOTA_GAMERULES_STATE_POST_GAME = 6}
local state = GS.DOTA_GAMERULES_STATE_GAME_IN_PROGRESS
local modules = {["assets.dc_menu"] = menu, ["assets.dc_shared"] = shared, ["assets.dc_stats"] = {difficulty = 5}, ["assets.JSON"] = codec}
local env = setmetatable({
	DC_VERSION = "1.5.2",
	__require = function(name) return assert(modules[name], name) end,
	__tipwrap = function(s) return s end,
	io = {open = open},
	os = {clock = function() return clk end, time = function() return 10 end, date = os.date},
	Log = {Write = noop},
	Menu = {Find = noop},
	HTTP = {Request = function(_, _, opts, cb) requests[#requests + 1] = {body = opts.data, cb = cb} return true end},
	Engine = {GetCheatDirectory = function() return DIR .. "\\" end, IsInGame = yes, GetLevelNameShort = function() return "camp" end},
	GameRules = {
		GetGameTime = function() return gt end, GetMatchID = function() return mid end,
		GetGameState = function() return state end, GetGameEndTime = function() return 0 end,
		GetLobbyObjectJson = function() return "" end,
	},
	Enum = {GameState = GS, TeamType = {TEAM_ENEMY = 3}},
	Heroes = {GetLocal = function() return hero end, GetAll = function() return {hero} end},
	Entities = {Contains = function(e) return e ~= nil end, GetAll = function() return {} end},
	Entity = {
		IsAlive = function() return alive end, GetTeamNum = function() return 2 end, GetAbsOrigin = function() return {} end,
		GetHealth = function() return 1000 end, GetClassName = function() return "" end, IsNPC = yes, IsAbility = yes,
	},
	NPC = {GetUnitName = function() return "npc_dota_hero_axe" end, GetItemByIndex = noop, IsIllusion = function() return false end},
	NPCs = {InRadius = function() return {} end},
	Ability = {GetName = function() return "item_x" end},
	Panorama = {GetPanelByName = noop},
}, {__index = _G})

local report = assert(load(module_src("bugreport"), "bugreport", "t", env))()
local history = assert(load(module_src("run_history"), "run_history", "t", env))()

local function play(match)
	mid, gt, alive, state = match, 0, true, GS.DOTA_GAMERULES_STATE_GAME_IN_PROGRESS
	shared.round_num = 7
	for _ = 1, 4 do
		gt = gt + 0.5
		history.OnUpdate()
		history.OnFrame()
	end
	history.OnGameEnd()
	clk = clk + 31
	history.OnFrame()
	return files[RUNS]:match("([^\n]+)\n$")
end
local function pump()
	clk = clk + 23
	local n = #requests
	report.OnUpdate()
	if #requests == n then return end
	local body = decode(requests[#requests].body)
	requests[#requests].cb({code = 200, response = '{"ok":true,"id":"20261222T101010-abcdef"}'})
	return body
end
local function sections(body)
	local runs = assert(body.log:match("^===== RUNS dc_pilot_runs%.jsonl =====\n(.-)\n\n"), "no runs block")
	return runs
end
local function sent()
	local out = {}
	while true do
		local b = pump()
		if not b then return out end
		out[#out + 1] = b
	end
end

local L1 = play(51)
local L2 = play(52)
local got = sent()

check("U4 two Axe matches started in the same second are both reported", function()
	assert(decode(L1).started == 10 and decode(L2).started == 10, "fixture: os.time must be the same second")
	assert(decode(L1).match_id == "51" and decode(L2).match_id == "52", "fixture: match ids " .. tostring(L1) .. " " .. tostring(L2))
	local keys = {}
	for i, b in ipairs(got) do keys[i] = b.key end
	assert(#got == 2, "reports sent " .. #got .. " keys " .. table.concat(keys, ","))
	assert(keys[1] == "10/axe/51" and keys[2] == "10/axe/52", "keys " .. table.concat(keys, ","))
end)

check("U5 delayed report keeps its run as the last line of an unbroken runs block", function()
	assert(got[1], "first report not sent")
	local runs = sections(got[1])
	assert(runs ~= "" and not runs:find("\n\n", 1, true), "blank line inside runs block")
	assert(runs:match("([^\n]+)$") == L1, "delayed report run is not last: " .. runs:sub(-80))
	assert(runs == L1 .. "\n" .. L2 .. "\n" .. L1, "runs block " .. #runs)
	if got[2] then assert(sections(got[2]) == L1 .. "\n" .. L2, "matching last line must not repeat") end
end)

local L3 = play(53)
locked[RUNS] = true
local empty = sent()
locked[RUNS] = nil

check("U5 empty or unreadable history gives no blank line before the run", function()
	assert(#empty == 1, "reports " .. #empty)
	local runs = sections(empty[1])
	assert(runs == L3, "runs block starts with " .. string.format("%q", tostring(runs):sub(1, 20)))
	assert(not empty[1].log:find("=====\n\n", 1, true), "blank line after the RUNS header")
end)

check("U4 control: a re-queued run is sent once and a run without match id keeps the legacy key", function()
	local L4 = play(54)
	shared.enqueue_report(decode(L4), L4)
	local once = sent()
	assert(#once == 1, "re-sent run sent " .. #once .. " times")
	play(0)
	local legacy = sent()
	assert(#legacy == 1 and legacy[1].key == "10/axe", "legacy key " .. tostring(legacy[1] and legacy[1].key))
	play("12 34")
	local odd = sent()
	assert(#odd == 1 and odd[1].key == "10/axe", "unsafe match id leaked into key " .. tostring(odd[1] and odd[1].key))
end)

check("U5 control: report whose run is already last sends the history unchanged", function()
	local L6 = play(56)
	local one = sent()
	assert(#one == 1, "reports " .. #one)
	local runs = sections(one[1])
	assert(runs:match("([^\n]+)$") == L6 and select(2, runs:gsub(L6:gsub("%p", "%%%0"), "")) == 1, "run repeated or missing")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r85 stats: match id report keys, unbroken runs block OK")
