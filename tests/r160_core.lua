local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(a, b)
	local i = assert(src:find(a, 1, true), a)
	local j = assert(src:find(b, i + #a, true), b)
	return src:sub(i, j - 1)
end
local function chunk(code, env) return assert(load(code, "r160_core", "t", setmetatable(env, {__index = _G})))() end
local failed, count = {}, 0
local function check(name, fn)
	count = count + 1
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function none() end

local function updater(broken)
	local clock = 100
	local upd = {ui_auto = {Get = function() return true end}}
	local env = {upd = upd, AUTO_RETRY = 90, AUTO_RETRY_MAX = 3, STALE_RETRY = 20, CFG = "x",
		st = {st = "loading", retries = 0, tries = {}}, num = function() return 1 end,
		os = {clock = function() return clock end, remove = none, rename = function() return not broken end},
		Log = {Write = none}, Config = {WriteInt = none},
		read = function() return "old" end, save = function(path) return path ~= broken and not (broken == "s" and path == "s.tmp") end}
	local write = chunk(cut("local function plan_retry(", "local function num(") .. cut("local function fail(", "local function by_parts(") .. "\nreturn write", env)
	return env.st, function() write("1.6.0", "s", "body") end
end

check("a failed save of the update is tried again by itself", function()
	for _, broken in ipairs({"s.backup", "s.tmp", "s"}) do
		local st, write = updater(broken)
		write()
		assert(st.st == "error" and st.err == "err_write" and st.retry_at == 190 and st.tries["1.6.0"] == 1, broken)
		write() write() st.retry_at = nil write()
		assert(st.retry_at == nil, "retries never end")
	end
	local st, write = updater(nil)
	write()
	assert(st.st == "done" and st.retry_at == nil, "negative: a good save")
end)

local function tracer(w)
	local ring = {n = 0}
	local env = {shared = {dbg_ring = ring}, ui = {debug = {Get = function() return false end}},
		GameRules = {GetGameTime = function() return 1 end}, Log = {Write = none}, os = {clock = function() return w.t end},
		Engine = {GetCheatDirectory = function() return "d" end},
		io = {open = function() return {seek = function() return 0 end,
			write = function(_, s) if w.write then return nil, "disk full" end w.got = s return true end,
			close = function() w.closed = (w.closed or 0) + 1 if w.close then return nil, "disk full" end return true end} end}}
	return ring, chunk(cut("local function log(...)\n\tlocal parts = {\"[SelfPlay]\"", "local function set_task(") .. "\nreturn log", env)
end

check("trace lines wait for a save that worked", function()
	for _, bad in ipairs({"write", "close"}) do
		local w = {t = 10, [bad] = true}
		local ring, log = tracer(w)
		log("one")
		assert(not ring.flushed and w.closed == 1, bad .. ": lines counted as saved or the file left open")
		w[bad], w.t = nil, 20
		log("two")
		assert(ring.flushed == 2 and w.got:find("one", 1, true) and w.got:find("two", 1, true), "lines lost")
	end
end)

check("settings are read back from where they were written", function()
	local code = cut("local Config = (function()", "local __loaders") .. "\nreturn Config"
	local c = chunk(code, {Config = {ReadString = function() return "stale" end}, Log = {Write = none}})
	c.WriteString("a", "b", "new")
	assert(c.ReadString("a", "b", "") == "new")
	local kept = {}
	c = chunk(code, {Config = {ReadInt = function(_, n) return kept[n] end, WriteInt = function(_, n, v) kept[n] = v end}, Log = {Write = none}})
	c.WriteInt("a", "b", 5)
	assert(kept.b == 5 and c.ReadInt("a", "b") == 5, "negative: a full pair is used")
end)

check("a network event without a body is skipped", function()
	local env = {net = {}, protobuf = {decodeToJSONfromObject = function() error("nil body") end}}
	chunk(cut("function net.parse(msg)", "function net.pick_option("), env)
	assert(env.net.parse({message_id = 148}) == nil)
end)

check("a lasting error is logged again once a minute", function()
	local t, lines, fault = 0, 0, "boom"
	local line = assert(src:match("\n\t\t\tif not ok then\n(.-)\n\t\t\telse\n\t\t\t\tif __err_msg"))
	local hit = chunk("local __err_at, __err_msg, key, DC_VERSION = {}, {}, 'k', '1'\nreturn function(r, t0)\n" .. line .. "\nend",
		{Log = {Write = function() lines = lines + 1 end}})
	for _ = 1, 1200 do t = t + 0.1 hit(fault, t) end
	assert(lines == 2, "lines: " .. lines)
	hit("other", t)
	assert(lines == 3, "a new error was hidden")
end)

check("spell lists drop abilities that are gone", function()
	local live, made = {a = true, b = true}, 0
	local env = {fight = {is_ab = function(ab) return live[ab] == true end}, Entity = {GetIndex = function() return 1 end},
		os = {clock = function() return 5 end}, clone_spell = none, B_NO_TARGET = 1, B_POINT = 2, B_UNIT = 4, B_TOGGLE = 8, B_HIDDEN = 16,
		has = function(v, b) return v & b ~= 0 end,
		NPC = {GetAbilityByIndex = function(_, i) made = made + 1 return ({[0] = "a", "b"})[i] end},
		Ability = {GetName = function(ab) assert(live[ab], "arg is not an Ability") return ab end, IsAttributes = none, IsInnate = none, IsHidden = none,
			GetBehavior = function() return 1 end, IsPassive = none, IsUltimate = none}}
	env.fight.skipped, env.fight.spell_info, env.fight.COMBO_DEBUFFS = none, none, {}
	chunk(cut("local function live_spells(", "function fight.busy(hero)"), env)
	assert(#env.fight.combo_order({}) == 2)
	local before = made
	assert(#env.fight.combo_order({}) == 2 and made == before, "negative: the list is not rebuilt for nothing")
	live.b = nil
	local out = env.fight.combo_order({})
	assert(#out == 1 and out[1] == "a", "a dead ability is still offered")
	assert(#env.fight.hero_spells({}) == 1)
end)

check("Russian and Ukrainian text from the menu arrives readable", function()
	local shared = {}
	chunk(cut("local CYR = {", "function shared.hash32("), {shared = shared})
	assert(shared.utf8("\xC1\xEE\xF2 \xF1\xF2\xEE\xE8\xF2 1") == "Бот стоит 1")
	assert(shared.utf8("\xB8\xA8\xB3\xBF\xBA\xB4") == "ёЁіїєґ")
	assert(shared.utf8("Бот") == "Бот" and shared.utf8("bot") == "bot" and shared.utf8("") == "", "negative: good text is kept")
	assert(utf8.len(shared.utf8("\x80\x98x")) == 1)
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("OK " .. count)
