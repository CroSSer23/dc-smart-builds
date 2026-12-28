local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local start = assert(src:find('{"tg_party", (function()', 1, true))
local first = assert(src:find("local tg = {}", start, true))
local last = assert(src:find("return tg\nend)()}", first, true))
local fragment = src:sub(first, last - 1) .. [[
return tg, ui, auth, gc_party, parse_gc_invite_json, report_difficulty, match, decode_so_object, parse_gc_party_json, send_party_invite
]]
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
	Engine = {IsInGame = function() return false end, GetBuildVersion = function() return 8765 end},
	GC = {GetSteamID = function() return steam_id end, SendMessage = function(_, code)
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
sync("accept_invite", {from_steam_id = "101", from_party_id = "300", auto_queue = true, manage_auto_queue = true})
assert(shared.tg_party_on and not queue:Get() and gc.waiting_for_invite(clock))
local until_t = auth.want_accept_until
sync("accept_invite", {from_steam_id = "101", from_party_id = "300"})
assert(auth.want_accept_until == until_t)
sync("wait_in_pool", {pool_same_diff = 3})
assert(gc.waiting_for_invite(clock) and auth.want_accept_party == "300")
invite({sender_id = "101", party_id = "301"})
step()
assert(#accepted == 0)
invite({sender_id = "101", party_id = "300"})
step()
assert(#accepted == 1 and accepted[1].party_id == "300" and accepted[1].client_version == 8765)
gc.force_sync = true
step()
local late = requests[#requests]
step(13)
reply(late, {ok = true, action = "accept_invite", from_steam_id = "101", from_party_id = "300"})
assert(not gc.waiting_for_invite(clock) and not gc.pending_accept_pid)
local me = "76561197960265729"
gc.members = {{steam_id = me}, {steam_id = "101"}, {steam_id = "102"}}
gc.party_id = "400"
response = {party_id = "300"}
remove(2003, "old", true)
assert(gc.party_id == "400" and #gc.members == 3)
assert(not gc.kick_member("101", "test"))
assert(not send_invite("125"))
response = {}
remove(2003, "unknown", true)
assert(gc.party_id == "400" and gc.roster_pending)
roster({party_id = "420", leader_id = me})
assert(#gc.members == 0 and gc.roster_pending)
roster({party_id = "420", leader_id = me, member_ids = {me, "101", "102"}})
assert(#gc.members == 3 and not gc.roster_pending)
gc.leader_id, gc.state = me, "UI"
local ready = {manage_auto_queue = true, auto_queue = true, target_size = 4, party_size = 4}
sync("ready_to_queue", ready)
assert(not queue:Get() and auth.party_txt:find("3/4", 1, true))
gc.members[4] = {steam_id = "103"}
gc.leader_id = "101"
sync("ready_to_queue", ready)
assert(not queue:Get())
gc.leader_id = me
sync("ready_to_queue", ready)
assert(queue:Get() and diff:Get() == 4)
gc.pause_auto_accept("test")
assert(not auto:Get())
sync("idle", {remote_search = 0})
assert(not shared.tg_party_on and not queue:Get() and auto:Get())
sync("idle")
assert(not shared.tg_party_on and not requests[#requests].payload.want_search)
sync("ready_to_queue", {remote_search = 1, manage_auto_queue = true, auto_queue = true, target_size = 4})
assert(shared.tg_party_on and queue:Get())
ui.manage_aq:Set(false)
assert(not shared.tg_party_on and not queue:Get())
ui.manage_aq:Set(true)
sync("ready_to_queue", ready)
assert(shared.tg_party_on and queue:Get())
ui.log_matches:Set(true)
assert(difficulty({diff_hud = true, diff = 5}, {diff = 3}) == 5)
assert(difficulty({diff = 4}, {diff = 1}) == 4)
assert(difficulty({diff = 0}, {diff = 6}) == 6)
match.pending_post = {snap = {}}
ui.log_matches:Set(false)
assert(not match.pending_post)
gc.pause_auto_accept("test")
assert(not auto:Get())
ui.network:Set(false)
assert(auto:Get() and not shared.tg_party_on and not queue:Get() and not auth.verified)
local before = #requests
step()
assert(#requests == before)
ui.network:Set(true)
step()
local stale = requests[#requests]
ui.server_url:Set("https://private.invalid")
step(1)
reply(stale, {ok = true})
assert(not auth.verified and not ui.open_bot.visible and #requests == before + 1)
ui.apply:Set(true)
assert(requests[#requests].url == "https://private.invalid/api/auth/verify")
reply(requests[#requests], {ok = true})
assert(auth.verified)
gc.pause_auto_accept("test")
ui.party_on:Set(false)
assert(auto:Get())
ui.key:Set("")
step(1)
assert(not auth.verified and storage.tg_key == "" and not shared.tg_party_on)
ui.server_url:Set("")
before = #requests
ui.key:Set(key)
step(1)
assert(#requests == before)
persisted["Telegram Network"] = widget(nil, "", true)
persisted["TG Key"] = widget(nil, "", "DC-0001-0002-0003")
persisted["Custom Server URL"] = widget(nil, "", "")
assert(storage.server_url == "https://private.invalid")
local after_reload, reloaded_ui = assert(load(fragment, "party reload", "t", env))()
assert(reloaded_ui.server_pending and reloaded_ui.server_url:Get() == "")
assert(reloaded_ui.network:Get() and reloaded_ui.key:Get() == "DC-0001-0002-0003")
after_reload.OnUpdateEx()
after_reload.OnFrame()
assert(#requests == before)
ui.apply:Set(true)
assert(#requests == before + 1)
steam_id = "76561197960265730"
reply(requests[#requests], {ok = true})
assert(not auth.verified)
step(1.1)
assert(requests[#requests].payload.steam_id == steam_id)
reply(requests[#requests], {ok = false}, 429)
before = #requests
step(31)
assert(#requests == before and not auth.verified)
print("Telegram lobby, invitations, difficulty, consent and queue OK")
