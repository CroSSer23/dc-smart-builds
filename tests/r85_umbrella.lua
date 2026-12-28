local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function span(first, last)
	local i = assert(src:find(first, 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return i, j
end
local function fragment(first, last, env, tail, head)
	local i, j = span(first, last)
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "r85", "t", setmetatable(env, {__index = _G})))()
end
local function between(first, last)
	local i, j = span(first, last)
	return src:sub(i + #first, j - 1)
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function noop() end
local function yes() return true end
local function no() return false end

local CARNIVAL = "Miscellaneous|Other|Dark Carnival|Main|Dodger|Enable Dodger"
local GLOBAL = "General|Main|Dodger|Main|General|Enable"

local function world(opt)
	opt = opt or {}
	local clock = {t = opt.t or 100}
	local events, logs, cfg = {}, {}, {["dc_pilot.umb_dodge_held"] = opt.held}
	local function widget(name, v)
		local w = {v = v, sets = {}, refuse = false, throws = false}
		function w:Get() return self.v end
		function w:Set(x)
			self.sets[#self.sets + 1] = x
			events[#events + 1] = name .. ":" .. tostring(x)
			if self.throws then error("menu rebuilt") end
			if self.refuse then return false end
			self.v = x
			return true
		end
		return w
	end
	local wid = {carnival = widget("carnival", opt.carnival), global = widget("global", opt.global), main = widget("main", true)}
	local paths = {[CARNIVAL] = opt.carnival ~= nil and wid.carnival or nil, [GLOBAL] = opt.global ~= nil and wid.global or nil,
		["Miscellaneous|Other|Dark Carnival|Main|General|Enable Dark Carnival"] = wid.main}
	local D = {}
	D.reset = function() D.running = false end
	local hud = {HasClass = no, GetClassList = function() return {"combat_3_frogs"} end}
	local env
	env = {
		ext = {umb_next_poll = 0, cb_dodger_next = 0}, run = {}, shared = {}, D = D,
		ui = {umb_status = {ForceLocalization = noop, Visible = noop},
			umb_back = {SetCallback = function(self, fn) self.cb = fn end},
			manual_saves = {Get = no}},
		ORDER = {}, language_code = "en", log = noop,
		Menu = {Find = function(...) return paths[table.concat({...}, "|")] end},
		Config = {
			ReadInt = function(a, b, d) local v = cfg[a .. "." .. b] if v == nil then return d end return v end,
			WriteInt = function(a, b, v) cfg[a .. "." .. b] = v return true end,
		},
		Log = {Write = function(s) logs[#logs + 1] = s end},
		os = setmetatable({clock = function() return clock.t end}, {__index = os}),
		in_mode = yes, combo_held = no,
		Heroes = {GetLocal = function() return "hero" end}, Entity = {IsAlive = yes},
		GameRules = {GetGameState = function() return 5 end, IsPaused = no},
		Enum = {GameState = {DOTA_GAMERULES_STATE_GAME_IN_PROGRESS = 5}},
		hud_panel = function() return hud end,
		STATS = {read_difficulty = function() return 3 end},
		NPC = {GetAttackRange = function() return 600 end, GetAttackRangeBonus = function() return 0 end},
		__require = function(name) assert(name == "assets.dc_dodger", name) return D end,
		tick_scan = {}, clear_motion = noop, gt_now = function() return clock.t end,
		check_context = function() return true, true, "" end,
		fight = {largo_results = noop, void_phase = nil}, plates = {interact = {cancel = noop}}, set_task = noop,
	}
	env.shared.dodger_custom = function() return opt.custom ~= false end
	fragment("function ext.probe_umbrella()", "function ext.dodge_step(t, issued)", env)
	assert(load(between("\tif spent > (run.think_ms or 0) then run.think_ms = spent end\nend\n", "function plates.cm_cycle(hero, t)"),
		"r85y", "t", env))()
	fragment("function D.tick(hero, ctx)", "\tif not can_walk then clear_motion() end\n", env,
		"\tevents[#events + 1] = 'moves'\n\tD.reached_moves = true\n\treturn true\nend\n")
	env.events = events
	env.ext.release_dodge = function() env.ext.custom_live = false end
	local body = fragment("local function selfplay_on_update_body()\n", "\trun._ui_en = true\n", env, "end\nreturn selfplay_on_update_body")
	env.ui.enable = {Get = function() return opt.autoplay == true end}
	env.ui.manual_dodge = {Get = function() return opt.manual == true end}
	return {env = env, ext = env.ext, D = D, w = wid, cfg = cfg, logs = logs, events = events, clock = clock, body = body,
		manual = function() env.run._manual_dctx = env.run._manual_dctx or {} env.ext.manual_dodge() end}
end

local function index_of(list, v)
	for i, x in ipairs(list) do if x == v then return i end end
end

check("U2 manual dodger turns off both Umbrella dodgers and reads them back before its first order", function()
	local u = world({carnival = true, global = true})
	u.manual()
	assert(u.w.carnival.v == false, "carnival dodger left on")
	assert(u.w.global.v == false, "global Umbrella dodger left on while the custom dodger steers")
	local moved = index_of(u.events, "moves")
	assert(moved, "dodger never reached its movement step")
	assert(index_of(u.events, "carnival:false") < moved and index_of(u.events, "global:false") < moved,
		"orders issued before Umbrella dodgers were confirmed off: " .. table.concat(u.events, ","))
	assert(u.env.shared.dc_dodger_native_active == true, "native flag")
	assert(u.cfg["dc_pilot.umb_dodge_held"] == 3, "receipt for both switches not persisted: " .. tostring(u.cfg["dc_pilot.umb_dodge_held"]))
	assert(u.ext.chg_off == true, "status")
end)

check("U2 a silently refused Set(false) blocks the custom dodger and claims no receipt", function()
	local u = world({carnival = true, global = false})
	u.w.carnival.refuse = true
	u.manual()
	assert(u.w.carnival.v == true, "mock")
	assert(not u.D.reached_moves, "custom dodger steered while the Umbrella dodger is still on")
	assert(u.D.last_reason == "umbrella" and u.env.shared.dc_dodger_native_active == false, "blocked state not reported")
	assert(not u.ext.chg_off, "switch marked as disabled by Pilot without readback")
	assert((u.cfg["dc_pilot.umb_dodge_held"] or 0) == 0, "receipt written for a switch Pilot did not change")
	local waits = 0
	for _, l in ipairs(u.logs) do if l:find("exclusive control", 1, true) then waits = waits + 1 end end
	assert(waits == 1, "waiting notice")
	u.w.carnival.refuse = false
	u.clock.t = u.clock.t + 0.3
	u.manual()
	assert(u.w.carnival.v == false and u.D.reached_moves, "dodger did not take over once the switch turned off")
end)

check("U2 the global dodger refusing keeps the custom dodger idle even though the carnival switch turned off", function()
	local u = world({carnival = true, global = true})
	u.w.global.refuse = true
	u.manual()
	assert(u.w.carnival.v == false and u.w.global.v == true, "mock")
	assert(not u.D.reached_moves and u.D.last_reason == "umbrella", "custom dodger steered next to the global Umbrella dodger")
	assert(u.cfg["dc_pilot.umb_dodge_held"] == 1, "carnival receipt")
end)

check("U2 control: both Umbrella dodgers already off or absent, nothing is toggled and the dodger runs", function()
	local u = world({carnival = false, global = false})
	u.manual()
	assert(#u.w.carnival.sets == 0 and #u.w.global.sets == 0, "toggled a switch Pilot does not own")
	assert(u.D.reached_moves and u.env.shared.dc_dodger_native_active == true, "dodger blocked")
	assert(not u.ext.chg_off and (u.cfg["dc_pilot.umb_dodge_held"] or 0) == 0, "receipt")
	local v = world({carnival = nil, global = nil})
	v.manual()
	assert(v.D.reached_moves, "missing widgets must not block")
end)

check("U3 failed restore keeps the receipt and retries until the readback confirms", function()
	local u = world({carnival = true, global = false})
	u.manual()
	assert(u.w.carnival.v == false, "setup")
	u.w.carnival.refuse = true
	u.clock.t = u.clock.t + 0.1
	u.ext.release_manual()
	assert(u.w.carnival.v == false and #u.w.global.sets == 0, "mock")
	assert(u.ext.chg_off == true, "receipt dropped after a refused Set(true)")
	assert(u.cfg["dc_pilot.umb_dodge_held"] == 1, "persisted receipt lost: " .. tostring(u.cfg["dc_pilot.umb_dodge_held"]))
	u.w.carnival.refuse = false
	for _ = 1, 5 do
		u.clock.t = u.clock.t + 0.1
		u.body()
	end
	assert(u.w.carnival.v == true, "restore never retried")
	assert(not u.ext.chg_off and u.cfg["dc_pilot.umb_dodge_held"] == 0, "receipt not cleared after confirmed restore")
end)

check("U3 restart with autoplay off and manual dodge off restores a held Umbrella dodger in custom mode", function()
	local u = world({carnival = false, global = true, held = 1, custom = true})
	u.w.carnival.refuse = true
	for _ = 1, 30 do
		u.clock.t = u.clock.t + 0.1
		u.body()
	end
	assert(u.w.carnival.v == false and #u.w.carnival.sets >= 2, "restore not retried while refused")
	assert(u.cfg["dc_pilot.umb_dodge_held"] == 1, "receipt dropped on restart")
	u.w.carnival.refuse = false
	for _ = 1, 30 do
		u.clock.t = u.clock.t + 0.1
		u.body()
	end
	assert(u.w.carnival.v == true, "held Umbrella dodger never restored after restart")
	assert(u.cfg["dc_pilot.umb_dodge_held"] == 0, "receipt")
	assert(#u.w.global.sets == 0, "touched the global dodger without a receipt")
end)

check("U3 restore keeps retrying past the first five seconds", function()
	local u = world({carnival = false, held = 1, custom = false})
	u.w.carnival.refuse = true
	for _ = 1, 80 do
		u.clock.t = u.clock.t + 0.1
		u.body()
	end
	local tries = #u.w.carnival.sets
	assert(tries >= 15 and tries <= 22, "retry cadence " .. tries)
	u.w.carnival.refuse = false
	for _ = 1, 25 do
		u.clock.t = u.clock.t + 0.1
		u.body()
	end
	assert(u.w.carnival.v == true and u.cfg["dc_pilot.umb_dodge_held"] == 0, "late retry")
end)

check("U3 control: without a receipt a user-disabled Umbrella dodger is never turned on", function()
	local u = world({carnival = false, global = false, custom = true})
	for _ = 1, 10 do
		u.clock.t = u.clock.t + 0.1
		u.body()
	end
	assert(#u.w.carnival.sets == 0 and #u.w.global.sets == 0, "restored a switch Pilot never turned off")
end)

check("U3 a global-only receipt restores the global dodger and leaves the carnival switch alone", function()
	local v = world({carnival = false, global = false, held = 2})
	v.clock.t = v.clock.t + 0.1
	v.body()
	assert(v.w.global.v == true and #v.w.carnival.sets == 0, "wrong switch restored")
end)

check("U3 Restore Umbrella button restores every switch the custom dodger turned off", function()
	local u = world({carnival = true, global = true})
	u.manual()
	assert(u.w.carnival.v == false and u.w.global.v == false, "setup")
	u.ui = u.env.ui
	u.ui.umb_back.cb()
	assert(u.env.shared.dodger_custom_off == true, "custom dodger left on")
	assert(u.w.carnival.v == true and u.w.global.v == true, "button left an Umbrella dodger off")
	assert(not u.ext.chg_off and u.cfg["dc_pilot.umb_dodge_held"] == 0, "receipt")
end)

local function updater(opt)
	local clock = {t = opt.t or 10}
	local reloads = 0
	local game = {on = false}
	local auto = {v = true}
	function auto:Get() return self.v end
	local btn = {SetCallback = function(self, fn) self.cb = fn end, ForceLocalization = noop}
	local group = {Find = function() return nil end, Switch = function() return auto end, Button = function() return btn end,
		ForceLocalization = noop}
	local env = {
		__modules = {},
		__require = function(name)
			if name == "assets.dc_menu" then return {service = {}, group = function() return group end} end
			return {hash32 = function() return 0 end}
		end,
		Menu = {Find = function() return nil end},
		Config = {ReadInt = function(_, _, d) return d end, WriteInt = noop},
		Log = {Write = noop},
		Engine = {IsInGame = function() return game.on end, ReloadScriptSystem = function() reloads = reloads + 1 end,
			GetCheatDirectory = function() return "" end},
		HTTP = {Request = function() return false end},
		DC_VERSION = "1.5.2",
		os = setmetatable({clock = function() return clock.t end}, {__index = os}),
	}
	fragment('__modules[#__modules + 1] = {"pilot_update", (function()', '__modules[#__modules + 1] = {"update_notice"', env)
	local upd = env.__modules[1][2]
	local st
	for i = 1, 60 do
		local name, value = debug.getupvalue(upd.OnFrame, i)
		if name == nil then break end
		if name == "st" then st = value end
	end
	assert(st, "updater state")
	st.next_check = 1e9
	st.st, st.latest = "done", "1.5.3"
	return {upd = upd, st = st, clock = clock, game = game, auto = auto, btn = btn, reloads = function() return reloads end}
end

check("U6 automatic reload is cancelled when a match starts during the 2 s delay and re-armed after it", function()
	local u = updater({})
	u.upd.OnFrame()
	assert(u.st.reload_at and u.reloads() == 0, "auto reload not armed")
	u.game.on = true
	u.clock.t = u.clock.t + 2.1
	u.upd.OnFrame()
	assert(u.reloads() == 0, "scripts reloaded inside a match")
	u.clock.t = u.clock.t + 5
	u.upd.OnFrame()
	assert(u.reloads() == 0 and not u.st.reload_at, "re-armed in a match")
	u.game.on = false
	u.upd.OnFrame()
	u.clock.t = u.clock.t + 2.1
	u.upd.OnFrame()
	assert(u.reloads() == 1, "reload not resumed after the match")
end)

check("U6 automatic reload is cancelled when auto-update is switched off during the delay", function()
	local u = updater({})
	u.upd.OnFrame()
	u.auto.v = false
	u.clock.t = u.clock.t + 2.1
	u.upd.OnFrame()
	assert(u.reloads() == 0, "reloaded with auto-update off")
	u.clock.t = u.clock.t + 10
	u.upd.OnFrame()
	assert(u.reloads() == 0 and not u.st.reload_at, "re-armed with auto-update off")
end)

check("U6 control: automatic reload outside a match and manual reload in a match still fire", function()
	local u = updater({})
	u.upd.OnFrame()
	u.clock.t = u.clock.t + 2.1
	u.upd.OnFrame()
	assert(u.reloads() == 1, "automatic reload")
	local m = updater({})
	m.game.on, m.auto.v = true, false
	m.upd.OnFrame()
	assert(not m.st.reload_at, "auto armed in a match")
	m.btn.cb()
	m.clock.t = m.clock.t + 0.25
	m.upd.OnFrame()
	assert(m.reloads() == 1, "manual reload button stopped working")
end)

if #failed > 0 then error(table.concat(failed, "\n")) end
print("r85 umbrella: dual-dodger readback, restore receipts, reload recheck OK")
