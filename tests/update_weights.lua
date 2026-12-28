local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(first, last)
	local i = assert(src:find(first, 1, true), first)
	local _, stop = src:find(last, i + #first, true)
	return src:sub(i, assert(stop, last))
end
local version = assert(src:match('DC_VERSION = "([%d%.]+)"'))
local UPDATE = cut('__modules[#__modules + 1] = {"pilot_update"', "\nend)()}")
local NOTICE = cut('__modules[#__modules + 1] = {"update_notice"', "\nend)()}")
local HASH = cut("function shared.hash32(s)", "\nend\n")
local PATH = "C:/cheat\\scripts\\carnival_pilot_weights.txt"
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function weights(stamp, fmt) return "carnival_weights " .. (fmt or "1") .. " " .. stamp .. " 1\n" .. ("walk e0 abc\n"):rep(40000) .. "end\n" end

local function world(o)
	local W = {t = 10, files = {}, asked = {}, logs = {}, cfg = o.cfg or {}, drawn = {}, game = o.game or false, reloads = 0, latest = o.latest or version, cursor = {0, 0}, late = {}}
	W.files["C:/cheat\\scripts\\carnival_pilot.lua"] = 'local DC_VERSION = "' .. version .. '"\n'
	W.files[PATH] = o.have
	W.server = o.server
	local shared = {}
	local function widget(v)
		local w = {v = v}
		function w:Get() return self.v end
		function w:SetCallback(fn) self.cb = fn end
		function w:ForceLocalization(s) self.text = s end
		function w:ToolTip() end
		return w
	end
	local auto, button = widget(o.auto ~= false), widget()
	W.auto, W.button = auto, button
	local group = {ForceLocalization = function() end, Find = function() end, Switch = function() return auto end, Button = function() return button end}
	local modules = {}
	local env
	env = setmetatable({
		__modules = modules, DC_VERSION = version, shared = shared,
		__require = function(n) return n == "assets.dc_shared" and shared or {is_ru = true, service = "svc", group = function() return group end} end,
		__tipwrap = tostring,
		os = {clock = function() return W.t end, time = function() return 1790000000 + math.floor(W.t) end,
			remove = function(p) W.files[p] = nil return true end, rename = function(a, b) if (o.locked and a == PATH .. ".tmp") or (o.windows and W.files[b]) then return nil end W.files[b], W.files[a] = W.files[a], nil return true end},
		io = {open = function(p, mode)
			if mode == "wb" then
				if o.readonly or o.locked and p == PATH then return nil end
				return {write = function(self, s) W.files[p] = o.corrupt and p == PATH .. ".tmp" and ("!" .. s:sub(2)) or s return self end, close = function() return true end}
			end
			local body, at = W.files[p], 0
			if not body then return nil end
			return {read = function(_, n)
				local s = n == "a" and body:sub(at + 1) or body:sub(at + 1, at + n)
				at = at + #s
				return s
			end, seek = function(_, how, off) at = how == "end" and #body or off return at end, close = function() return true end}
		end},
		Engine = {GetCheatDirectory = function() return "C:/cheat" end, IsInGame = function() return W.game end, ReloadScriptSystem = function() W.reloads = W.reloads + 1 end},
		Log = {Write = function(s) W.logs[#W.logs + 1] = s end},
		Config = {ReadInt = function(_, k, d) return W.cfg[k] or d end, WriteInt = function(_, k, v) W.cfg[k] = v end, ReadString = function(_, k, d) return W.cfg[k] or d end, WriteString = function(_, k, v) W.cfg[k] = v end},
		HTTP = {Request = function(_, url, data, cb)
			local name, query = url:match("/pilot/([^?]+)%??(.*)")
			local github = url:find("githubusercontent", 1, true) ~= nil
			local range = data.headers and tonumber(data.headers.Range:match("bytes=(%d+)"))
			local from = range or tonumber(query:match("from=(%d+)"))
			W.asked[#W.asked + 1] = (github and "github " or "") .. name .. (from and " part" or "")
			local body
			if W.down and W.down(github, name, from) then cb({code = "0", error_message = "down"}) return true end
			assert(not github or not query:find("from="), "GitHub does not know this query")
			if name == "latest.txt" then body = W.latest
			elseif name == "weights.txt" and W.server then
				local v, stamp = W.server:match("^carnival_weights (%S+) (%S+)")
				body = table.concat({v, stamp, #W.server, W.sum or string.format("%08x", shared.hash32(W.server))}, " ") .. "\n"
			elseif name == "manifest.txt" and o.script then
				body = W.latest .. " " .. #o.script .. " " .. string.format("%08x", shared.hash32(o.script)) .. "\n"
			elseif name == "carnival_pilot.lua" and o.script then
				body = from and o.script:sub(from + 1, from + 262144) or o.script
			elseif name == "carnival_pilot_weights.txt" then
				body = from and not (github and o.no_range) and W.server:sub(from + 1, from + 262144) or W.server
			end
			local function answer() cb(body and {code = range and not o.no_range and "206" or "200", response = body} or {code = "404"}) end
			if o.slow then W.late[#W.late + 1] = answer else answer() end
			return true
		end},
		Vec2 = function(x, y) return {x = x, y = y} end, Color = function() return {} end,
		Enum = {FontCreate = {}, FontWeight = {}, DrawFlags = {}, ButtonCode = {KEY_MOUSE1 = 119}, EKeyEvent = {EKeyEvent_KEY_DOWN = 2, EKeyEvent_KEY_UP = 3}},
		Render = {LoadFont = function() return 1 end, ScreenSize = function() return {x = 1920, y = 1080} end, TextSize = function(_, size, s) return {x = utf8.len(s) * size * 0.55, y = size} end,
			FilledRect = function() end, Rect = function() end, Text = function(_, _, s, p) W.drawn[#W.drawn + 1] = {s, p.x, p.y} end},
		Input = {IsCursorInRect = function(x, y, w, h) local c = W.cursor return c[1] >= x and c[1] <= x + w and c[2] >= y and c[2] <= y + h end},
	}, {__index = _G})
	assert(load(HASH, "hash", "t", env))()
	shared.brain_file = function() return PATH, "1", "carnival_pilot_weights.txt" end
	shared.brain_reload = function() W.brain = (W.brain or 0) + 1 end
	assert(load(UPDATE .. "\n" .. NOTICE, "update", "t", env))()
	function W.tick(n)
		for _ = 1, n or 1 do
			W.t, W.drawn = W.t + 0.5, {}
			for _, m in ipairs(modules) do m[2].OnFrame() end
		end
	end
	function W.shows(text) for _, d in ipairs(W.drawn) do if d[1]:find(text, 1, true) then return d end end return false end
	function W.click(text)
		local d = assert(W.shows(text), "no button " .. text)
		W.cursor = {d[2] + 2, d[3] + 2}
		local down = modules[2][2].OnKeyEvent({key = 119, event = 2})
		return down, modules[2][2].OnKeyEvent({key = 119, event = 3})
	end
	function W.count(name) local n = 0 for _, a in ipairs(W.asked) do if a == name then n = n + 1 end end return n end
	return W
end
local OLD, NEW = weights("202612272000"), weights("202612282000")

check("new weights arrive by themselves and are used without a reload", function()
	for _, have in ipairs({OLD, false}) do
		local W = world({have = have or nil, server = NEW})
		W.tick(6)
		assert(W.files[PATH] == NEW and W.brain == 1 and W.reloads == 0, "weights were not replaced")
		assert(W.shows("Веса модели обновлены") and W.button.text == "Веса обновлены", "nothing tells the player")
		assert(not have or W.files[PATH .. ".backup"] == OLD, "no copy of the old weights")
		W.tick(20)
		assert(#W.drawn == 0, "the card never goes away")
	end
end)

check("the update button names the date of the installed weights", function()
	local W = world({have = OLD, server = OLD})
	W.tick(6)
	assert(W.button.text:find("веса от 27.12", 1, true), W.button.text)
	W = world({server = OLD, readonly = true})
	W.tick(6)
	assert(not W.button.text:find("веса от", 1, true), W.button.text)
end)

check("a failed replacement leaves the installed file intact", function()
	local ok = world({have = OLD, server = NEW, windows = true})
	ok.tick(6)
	assert(ok.files[PATH] == NEW and ok.files[PATH .. ".backup"] == OLD)
	for _, flag in ipairs({"locked", "corrupt"}) do
		local W = world({have = OLD, server = NEW, [flag] = true})
		W.tick(6)
		assert(W.files[PATH] == OLD and not W.brain, flag)
	end
end)

check("the same, older or foreign weights are left alone", function()
	for name, s in pairs({same = OLD, older = weights("202612262000"), format = weights("202612292000", "2")}) do
		local W = world({have = OLD, server = s})
		W.tick(6)
		assert(W.files[PATH] == OLD and W.count("carnival_pilot_weights.txt part") == 0 and #W.drawn == 0, name)
	end
	local W = world({have = OLD})
	W.tick(6)
	assert(W.count("weights.txt") == 1 and W.count("github weights.txt") == 1 and W.files[PATH] == OLD and #W.drawn == 0, "a server without weights")
end)

check("a cut local file is downloaded again", function()
	local W = world({have = OLD:sub(1, #OLD // 2), server = OLD})
	W.tick(6)
	assert(W.files[PATH] == OLD)
end)

check("a broken download never replaces the weights and is retried", function()
	local W = world({have = OLD, server = NEW})
	W.sum = "00000000"
	W.tick(6)
	assert(W.files[PATH] == OLD and W.shows("Файл битый") and W.shows("Повторить"))
	W.sum = nil
	W.click("Повторить")
	assert(W.files[PATH] == NEW, "a retry uses the answer of an earlier deploy")
	local B = world({have = OLD, server = NEW})
	B.sum = "00000000"
	B.tick(1200)
	local tries = B.count("weights.txt")
	assert(tries >= 2 and tries <= 6 and B.files[PATH] == OLD, "downloads: " .. tries)
	local P = world({have = OLD, server = NEW})
	P.tick(6)
	assert(P.files[PATH] == NEW and P.count("carnival_pilot_weights.txt part") == 2 and P.count("carnival_pilot_weights.txt") == 0, "not loaded in parts")
	local R = world({have = OLD, server = NEW, readonly = true})
	R.tick(6)
	assert(R.files[PATH] == OLD and R.shows("Не могу записать файл"))
end)

check("a silent server ends in an error, a late answer is dropped", function()
	local W = world({have = OLD, server = NEW, slow = true})
	W.tick(4)
	W.late[1]()
	W.tick(1)
	assert(W.count("weights.txt") == 1, "weights wait for the script check")
	W.late[2]()
	W.tick(300)
	assert(W.count("github weights.txt") > 0)
	W.late[3]()
	assert(W.files[PATH] == OLD, "an answer after the timeout was used")
end)

check("nothing is downloaded during a match, it starts after it", function()
	local W = world({have = OLD, server = NEW, game = true})
	W.tick(20)
	assert(W.count("weights.txt") == 0 and W.files[PATH] == OLD)
	W.game = false
	W.tick(3)
	assert(W.files[PATH] == NEW)
end)

check("with automatic updates off the notice asks and the click updates", function()
	local W = world({have = OLD, server = NEW, auto = false})
	W.tick(6)
	assert(W.shows("Вышли новые веса модели") and W.files[PATH] == OLD, "no notice")
	local down, up = W.click("Обновить")
	assert(down == false and up == false, "the click reaches the game")
	W.tick(1)
	assert(W.files[PATH] == NEW)
	local L = world({have = OLD, server = NEW, auto = false})
	L.tick(6)
	L.click("Позже")
	L.tick(200)
	assert(#L.drawn == 0 and L.files[PATH] == OLD, "the notice came back")
end)

check("a new script is announced on start even with automatic updates off", function()
	local W = world({have = OLD, server = OLD, auto = false, latest = "99.0.0"})
	W.tick(6)
	assert(W.shows("Вышло обновление Carnival Pilot 99.0.0") and W.shows("Сейчас стоит " .. version) and W.count("manifest.txt") == 0)
	W.click("Обновить")
	assert(W.count("manifest.txt") == 1)
end)

check("the card tells about a finished update once and leaves the game alone", function()
	local a, b, c = version:match("(%d+)%.(%d+)%.(%d+)")
	local cfg = {tried = a * 1000000 + b * 10000 + c * 100}
	local W = world({have = OLD, server = OLD, cfg = cfg})
	W.tick(6)
	assert(W.shows("Carnival Pilot обновлён до " .. version), "no message after the update")
	local again = world({have = OLD, server = OLD, cfg = cfg})
	again.tick(6)
	assert(#again.drawn == 0, "shown on every load")
	local G = world({have = OLD, server = OLD, auto = false, latest = "99.0.0", game = true})
	G.tick(6)
	assert(G.shows("Вышло обновление"))
	G.tick(60)
	assert(#G.drawn == 0, "the card covers the match")
end)

check("a lost part is asked again without starting over", function()
	local W = world({have = OLD, server = NEW})
	local lost = 0
	W.down = function(_, _, from) if from and from > 0 and lost < 3 then lost = lost + 1 return true end end
	W.tick(6)
	assert(W.files[PATH] == NEW and W.count("carnival_pilot_weights.txt part") == 5 and W.count("github weights.txt") == 0)
end)

check("GitHub continues where the server stopped", function()
	local W = world({have = OLD, server = NEW})
	W.down = function(github, _, from) return not github and from and from > 0 end
	W.tick(6)
	assert(W.files[PATH] == NEW and W.brain == 1, "no reserve")
	assert(W.count("github carnival_pilot_weights.txt part") == 1, "started over: " .. table.concat(W.asked, ", "))
end)

check("a dead server is replaced by GitHub completely, whatever GitHub makes of a range", function()
	for _, no_range in ipairs({false, true}) do
		local W = world({have = OLD, server = NEW, no_range = no_range})
		W.down = function(github) return not github end
		W.tick(6)
		assert(W.files[PATH] == NEW and W.count("github latest.txt") == 1, tostring(no_range))
	end
	local P = world({have = OLD, server = NEW})
	P.down = function(github, _, from) return not github or from end
	P.tick(6)
	assert(P.files[PATH] == NEW and P.count("github carnival_pilot_weights.txt") == 1, "a refused range has no way out")
end)

check("weights trained meanwhile are never overwritten", function()
	local MINE = weights("202612292000")
	local W = world({have = OLD, server = NEW, auto = false})
	W.tick(6)
	W.files[PATH] = MINE
	W.click("Обновить")
	assert(W.files[PATH] == MINE and W.count("carnival_pilot_weights.txt part") == 0, "a click on an old card")
	local L = world({have = OLD, server = NEW})
	L.down = function(_, _, from) if from and from > 0 then L.files[PATH] = MINE end end
	L.tick(6)
	assert(L.files[PATH] == MINE, "written while the download ran")
end)

check("a pending update survives failed retries and comes when the server is back", function()
	for _, github in ipairs({"dead", "behind"}) do
		local W = world({have = OLD, server = NEW})
		W.down = function(gh, name, from)
			if gh and github == "behind" and name == "weights.txt" then W.server = OLD return false end
			W.server = NEW
			return name ~= "latest.txt" and (gh or from or W.count("weights.txt") > 1)
		end
		W.tick(6)
		assert(W.shows("Сервер не ответил"), github .. ": no error")
		W.tick(220)
		W.down, W.server = nil, NEW
		W.tick(220)
		assert(W.files[PATH] == NEW, github .. ": not updated after the server returned")
	end
end)

check("two broken sources do not cause endless downloads", function()
	local W = world({have = OLD, server = NEW})
	W.sum = "00000000"
	local other = weights("202612282100")
	W.down = function(gh) W.server = gh and other or NEW return false end
	W.tick(6000)
	local n = W.count("weights.txt")
	assert(n <= 5 and W.files[PATH] == OLD, "manifest requests in 50 minutes: " .. n)
end)

check("Later on the script leaves the weights card", function()
	local W = world({have = OLD, server = NEW, auto = false, latest = "99.0.0"})
	W.tick(6)
	W.click("Позже")
	W.tick(1)
	assert(W.shows("Вышли новые веса модели"), "weights are not announced")
	W.click("Обновить")
	W.tick(1)
	assert(W.files[PATH] == NEW and W.count("manifest.txt") == 0, "the wrong update started")
end)

check("the script falls back to GitHub too", function()
	local new = '\r\nlocal DC_VERSION = "99.0.0"\r\n' .. ("x = 1\r\n"):rep(90000) .. "return suite"
	for name, down in pairs({
		dead = function(github) return not github end,
		files = function(github, file) return not github and file == "carnival_pilot.lua" end,
		half = function(github, file, from) return not github and file == "carnival_pilot.lua" and (not from or from > 0) or github and file == "carnival_pilot.lua" and not from end,
	}) do
		local W = world({have = OLD, server = OLD, latest = "99.0.0", script = new})
		W.down = down
		W.tick(6)
		assert(W.files["C:/cheat\\scripts\\carnival_pilot.lua"] == new, name)
		W.tick(6)
		assert(W.reloads > 0, name .. " no reload")
	end
	local N = world({have = OLD, server = OLD, latest = "99.0.0", script = new})
	N.down = function() return true end
	N.tick(1200)
	assert(N.files["C:/cheat\\scripts\\carnival_pilot.lua"]:find(version, 1, true) and #N.asked < 40, "requests without an end: " .. #N.asked)
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("update weights OK")
