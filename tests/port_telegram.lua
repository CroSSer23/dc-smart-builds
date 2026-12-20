local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local party = assert(src:find('{"tg_party",', 1, true))
local first = assert(src:find("local function j_encode(tbl)", party, true))
local last = assert(src:find("local function get_target_size()", first, true))
local fragment = src:sub(first, last - 1) .. [[
return get_tg_key, get_server_list, post_json, reset_party_server
]]

local function widget(value)
	local callback
	return {
		Get = function() return value end,
		Set = function(self, v)
			value = v
			if callback then callback(self) end
		end,
		SetCallback = function(_, fn) callback = fn end,
		Visible = function() end
	}
end

local key, other = "DC-A123-B456-7890", "DC-0123-4567-89AB"
local primary, fallback = "http://primary.invalid", "https://fallback.invalid"
local custom = "https://custom.invalid"
local auth, sync, report = "/api/auth/verify", "/api/party/sync", "/api/match/log"
local ui = {
	network = widget(false), server_url = widget(""), key = widget(key), original_vps = widget(false),
	log_matches = widget(false), share_version = widget(false), test_log = widget(false)
}
local requests, results, now = {}, {}, 100
local env = {
	ui = ui, CFG = "test", DC_VERSION = "test",
	TG_BOT_URL = "https://bot.invalid", PRIMARY_VPS_URL = primary, FALLBACK_CF_URL = fallback,
	type = type, pcall = pcall, ipairs = ipairs, pairs = pairs, tostring = tostring, tonumber = tonumber,
	string = string, math = math, table = table, utf8 = utf8, os = {clock = function() return now end},
	Log = {Write = function() end},
	Config = {
		ReadString = function(_, name, default) return name == "tg_key" and other or default end,
		WriteString = function() end
	},
	JSON = {
		encode = function(_, payload) return '{"key":"' .. payload.key .. '"}' end,
		decode = function(_, body)
			if body == '{"ok":true}' then return {ok = true} end
			if body == '{"ok":false}' then return {ok = false} end
		end
	},
	HTTP = {Request = function(method, url, options, cb)
		requests[#requests + 1] = {method = method, url = url, body = options.data, reply = cb}
		return true
	end}
}
local get_tg_key, get_server_list, post_json, reset_party_server = assert(load(fragment, "telegram", "t", env))()

local function servers(...)
	local list, wanted = get_server_list(), {...}
	assert(#list == #wanted, ("Telegram servers: expected %d, got %d"):format(#wanted, #list))
	for i, expected in ipairs(wanted) do
		assert(list[i] == expected, "unexpected Telegram server order")
	end
end

local function post(path)
	return post_json(path, {key = key}, function(ok, data, code)
		results[#results + 1] = {ok = ok, code = code}
	end, "test")
end

local function blocked(path)
	local before = #requests
	assert(not post(path) and #requests == before, "blocked Telegram request sent")
end

local function endpoint(before, base, path)
	local req = requests[before + 1]
	assert(#requests == before + 1 and req and req.url == base .. path, "unexpected Telegram endpoint")
	assert(req.method == "POST" and req.body == '{"key":"' .. key .. '"}')
	return req
end

local function send(path, base)
	local before, count = #requests, #results
	assert(post(path) and #results == count, "premature Telegram callback")
	return endpoint(before, base, path)
end

local function reply(req, code, body)
	req.reply({code = code, response = body or (code == 200 and '{"ok":true}' or '{"ok":false}')})
end

local function finish(req, code, body)
	local before, count = #requests, #results
	reply(req, code, body)
	assert(#requests == before, "unexpected retry for " .. code)
	assert(#results == count + 1 and results[#results].ok == (code == 200) and results[#results].code == code)
end

local function retry(path, code)
	local req = send(path, primary)
	local before, count = #requests, #results
	reply(req, code)
	assert(#results == count, "callback before fallback")
	return endpoint(before, fallback, path)
end

local function stale(req, code)
	local before, count = #requests, #results
	reply(req, code)
	assert(#requests == before and #results == count, "stale Telegram reply applied or retried")
end

blocked(auth)
blocked(sync)
ui.network:Set(true)
servers(fallback)
finish(send(auth, fallback), 503)
finish(send(auth, fallback), 200)
blocked(report)
ui.original_vps:Set(true)
servers(primary, fallback)
finish(retry(auth, 503), 200)
ui.log_matches:Set(true)
finish(send(report, fallback), 200)
ui.log_matches:Set(false)
finish(send(sync, primary), 401)
finish(retry(sync, 502), 200)
now = now + 59
finish(send(sync, fallback), 200)
now = now + 2
finish(send(sync, primary), 200)

ui.server_url:Set(custom .. "/")
servers(custom)
finish(send(auth, custom), 500)
for _, url in ipairs({"bad url", "http://custom.invalid", "https://bad host.invalid"}) do
	ui.server_url:Set(url)
	servers()
	blocked(auth)
end
ui.server_url:Set("")
reset_party_server()
for code = 400, 499 do
	if code ~= 408 then finish(send(sync, primary), code, "") end
end
finish(retry(sync, 408), 200)
finish(send(sync, fallback), 200)
finish(send(auth, primary), 200)

for _, path in ipairs({auth, sync}) do
	for _, disable in ipairs({false, true}) do
		for _, code in ipairs({200, 503}) do
			reset_party_server()
			local req = send(path, primary)
			local pending = retry(path, 502)
			if disable then ui.network:Set(false) else reset_party_server() end
			stale(req, code)
			stale(pending, 200)
			ui.network:Set(true)
		end
	end
end

reset_party_server()
local pending = send(auth, primary)
ui.key:Set(other)
stale(pending, 503)
ui.key:Set(key)
pending = send(sync, primary)
ui.original_vps:Set(false)
stale(pending, 200)
ui.network:Set(false)
assert(get_tg_key() == "", "key exposed while offline")
ui.network:Set(true)
ui.key:Set("DC-1234")
assert(get_tg_key() == "", "incomplete key accepted")
ui.key:Set("Key: dc\u{2011}a1\u{200B}23\u{A0}\u{2013} b456-\u{FEFF}7890")
assert(get_tg_key() == key, "copied Telegram key not normalized")
ui.key:Set("")
assert(get_tg_key() == "", "cleared key restored from config")
