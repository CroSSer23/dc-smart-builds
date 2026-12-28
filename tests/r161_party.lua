local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local start = assert(src:find('{"tg_party", (function()', 1, true))
local first = assert(src:find("local tg = {}", start, true))
local last = assert(src:find("return tg\nend)()}", first, true))
local fragment = src:sub(first, last - 1) .. [[
return tg, ui, auth, gc_party, parse_gc_invite_json, report_difficulty, match, decode_so_object, parse_gc_party_json, send_party_invite
]]
local ingame, sent = false, {}
local clock, requests, response, storage, accepted = 100, {}, nil, {}, {}
local persisted = {}
local function noop() end
local function widget(_, name, value)
	local w = {name = name, value = value, ToolTip = noop, Icon = noop}
	function w:Set(v) self.value = v if self.callback then self.callback(self) end end
	function w:Get() return self.value end
	function w:Visible(v) self.visible = v end
	function w:ForceLocalization(v) self.label = v end
	function w:SetCallback(fn) self.callback = fn end
	function w:Gear() return self end
	function w:Combo(n, list, i) return widget(nil, n, i) end
	function w:Find(id) return persisted[id] end
	w.Switch, w.Input, w.Label, w.Button = widget, widget, widget, widget
	return w
end
local queue, diff, auto = widget(nil, "", false), widget(nil, "", 1), widget(nil, "", true)
local shared = {}
local function read(_, k, fallback) return storage[k] or fallback end
local function write(_, k, v) storage[k] = v end
local payload, steam_id = nil, "76561197960265729"
local modules = {
	["assets.dc_shared"] = shared,
	["assets.dc_menu"] = {group = widget, find = noop, reveal = noop, brief = noop},
	["assets.JSON"] = {
		encode = function(_, p) payload = p return "payload" end,
		decode = function() return response end
	},
	protobuf = {encodeFromJSON = function(_, p) return {binary = p, size = #p} end,
		decodeToJSONfromString = function(_, s) return s end}
}
local env = {
	__require = function(n) return modules[n] or {} end,
	Config = {ReadInt = read, ReadString = read, WriteInt = write, WriteString = write},
	Menu = {Find = function(_, _, tab, _, _, label)
		if tab == "Auto Queue" then return label == "Enable" and queue or diff end
		if tab == "Match Accept" then return auto end
	end},
	HTTP = {Request = function(method, url, opts, cb)
		assert(method == "POST")
		requests[#requests + 1] = {url = url, payload = payload, cb = cb}
		return true
	end},
	Engine = {IsInGame = function() return ingame end, GetBuildVersion = function() return 8765 end},
	GC = {GetSteamID = function() return steam_id end, SendMessage = function(_, code)
		sent[code] = (sent[code] or 0) + 1
		if code == 4503 then accepted[#accepted + 1] = payload end
		return true
	end},
	os = {clock = function() return clock end, time = function() return 1000 end},
	Log = {Write = noop}, Enum = {}, string = string, table = table, math = math,
	ipairs = ipairs, next = next, pairs = pairs, type = type, tonumber = tonumber,
	tostring = tostring, select = select, pcall = pcall, error = error, assert = assert,
	__tipwrap = function(s) return s end
}
local tg, ui, auth, gc, invite, difficulty, match, remove, roster, send_invite = assert(load(fragment, "party", "t", env))()
local function step(delta)
	clock = clock + (delta or 0.01)
	tg.OnUpdateEx()
	tg.OnFrame()
end
local function reply(req, data, code)
	response = data
	req.cb({code = code or 200, response = "fixture"})
end
local function sync(action, extra)
	gc.force_sync = true
	local n = #requests
	step()
	local req = requests[n + 1]
	assert(req and req.url:match("/api/party/sync$"), "party did not sync")
	extra = extra or {}
	extra.action, extra.ok, extra.difficulty = action, true, 5
	reply(req, extra)
	tg.OnFrame()
end
local key = "DC-1234-5678-9ABC"
assert(not ui.network:Get() and not ui.open_bot.visible and not ui.original_vps:Get())
ui.key:Set(key)
step(1)
assert(#requests == 0 and not shared.tg_party_on)
ui.network:Set(true)
assert(ui.open_bot.visible)
ui.key:Set("DC-A12")
step(1)
assert(#requests == 0 and auth.label:find("/key", 1, true))
ui.key:Set(key)
step(0.5)
assert(#requests == 0)
step(0.2)
assert(#requests == 1 and requests[1].url:match("^https://.+/api/auth/verify$"))
reply(requests[1], {ok = false, error = "invalid_key"}, 401)
assert(not auth.verified and auth.label:find("Cloudflare", 1, true))
ui.apply:Set(true)
reply(requests[2], {ok = true})
assert(auth.verified)
ui.party_on:Set(true)
local me = "76561197960265729"
roster({party_id = "420", leader_id = me, member_ids = {me, "101", "102"}})
sync("kick_members", {kick_steam_ids = {"102"}})
assert(sent[4504] == 1, "kick must work when no match just ended")
clock = clock + 10
ingame = true step(1) ingame = false step(1)
sync("kick_members", {kick_steam_ids = {"101"}})
assert(sent[4504] == 1, "friends kicked right after the match")
sync("leave_party")
assert(not sent[4505], "party left right after the match")
sync("leave_party", {remote_leave_seq = 1})
sync("idle", {remote_leave_seq = 2})
assert(sent[4505] == 1, "a leave asked by the player must work at once")
clock = clock + 46
sync("kick_members", {kick_steam_ids = {"101"}})
sync("leave_party")
assert(sent[4504] == 2 and sent[4505] == 2, "kick and leave must work again later")
print("OK")
