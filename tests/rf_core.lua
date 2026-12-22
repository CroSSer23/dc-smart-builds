local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function fragment(first, last, env, tail)
	local i = assert(src:find(first, 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return assert(load(src:sub(i, j - 1) .. (tail or ""), "=core", "t", setmetatable(env, {__index = _G})))()
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if ok then print("ok   " .. name) else print("FAIL " .. name) failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function noop() end
local function yes() return true end

local function queue_module(shared, live)
	local widgets = {}
	local function widget(id, value)
		local w = {value = value}
		function w:Get(key) if key then return self.value[key] == true end return self.value end
		function w:List() return {} end
		function w:ListEnabled() return {} end
		w.Icon, w.ForceLocalization, w.ToolTip, w.Update = noop, function(self, s) self.text = s end, noop, noop
		widgets[id] = w
		return w
	end
	local group = {Find = function() end, ForceLocalization = noop, Switch = function(_, id, v) return widget(id, v) end,
		MultiCombo = function(_, id) return widget(id, {}) end, Label = function(_, id) return widget(id) end}
	local pages = setmetatable({find = noop, is_ru = false}, {__index = function() return function() return group end end})
	local queue = fragment("local queue = {}\n", "\nreturn queue\nend)()}", {
		os = {clock = function() return live.clock end}, io = {open = noop}, __tipwrap = function(s) return s end,
		__require = function(name) return name == "assets.dc_shared" and shared or name == "assets.dc_menu" and pages or {encode = noop, decode = noop} end,
		Menu = {Find = noop, Create = function() return group end}, Log = {Write = noop}, GC = {},
		Config = {ReadString = function(_, _, d) return d end, ReadInt = function(_, _, d) return d end, WriteString = noop, WriteInt = noop},
		Engine = {GetCheatDirectory = function() return "C:" end, IsInGame = function() return live.in_game end,
			CanAcceptMatch = function() return live.found end, AcceptMatch = function() live.accepts = live.accepts + 1 end},
		Heroes = {GetLocal = noop}, Panorama = {GetPanelByName = noop},
	}, "\nreturn queue")
	widgets.Enable.value = true
	return queue, widgets
end

check("a found match is accepted while party search is on and never during the party pause", function()
	local shared, live = {tg_party_on = true}, {clock = 100, found = true, accepts = 0}
	local queue, widgets = queue_module(shared, live)
	local function play(seconds)
		live.accepts = 0
		for _ = 1, seconds do live.clock = live.clock + 1 queue.OnFrame() end
		return live.accepts
	end
	assert(play(9) == 3, "party match not accepted")
	live.found, live.in_game = false, true
	play(1)
	assert(widgets.Status.text:find("in a match", 1, true), widgets.Status.text)
	live.found, live.in_game, shared.accept_pause_until = true, false, live.clock + 15
	assert(play(14) == 0, "accepted the match the party is leaving")
	shared.tg_party_on = false
	shared.accept_pause_until = live.clock + 15
	assert(play(14) == 0, "pause ignored without queue management")
	assert(play(9) > 0, "accept never came back")
	widgets["Auto Accept"].value = false
	assert(play(9) == 0, "option off")
end)

check("the party pause holds without the client accept option and ends in time", function()
	local shared, clock, gc = {}, 50, {}
	fragment("local function accept_widget()", "function tg.OnPreReload()", {shared = shared, gc_party = gc, aq_state = {},
		os = {clock = function() return clock end}, Menu = {Find = noop}, Log = {Write = noop}})
	gc.pause_auto_accept("test")
	assert(shared.accept_pause_until == 65, "no shared pause")
	gc.tick_auto_accept_restore(60)
	assert(shared.accept_pause_until == 65, "pause dropped early")
	gc.tick_auto_accept_restore(65)
	assert(shared.accept_pause_until == nil, "pause kept")
	gc.pause_auto_accept("test")
	gc.tick_auto_accept_restore(math.huge)
	assert(shared.accept_pause_until == nil, "pause survives a disconnect")
end)

check("the updater finds the running file under any name", function()
	local i = assert(src:find("local function script_path()", 1, true))
	local j = assert(src:find("\nlocal function read(path)", i, true))
	local own, files = "C:\\u\\scripts\\my_pilot.lua", {}
	local function path_of(chunk)
		return assert(load(src:sub(i, j) .. "\nreturn script_path()", chunk, "t", setmetatable({
			DC_VERSION = "1.5.4", NAME = "carnival_pilot.lua", st = {}, Engine = {GetCheatDirectory = function() return "C:\\u" end},
			io = {open = function(p) return files[p] and {read = function() return files[p] end, close = yes} end},
		}, {__index = _G})))()
	end
	files[own] = 'local DC_VERSION = "1.5.4"'
	assert(path_of("@" .. own) == own, "renamed script not found")
	files["C:\\u\\scripts\\carnival_pilot.lua"] = 'local DC_VERSION = "1.4.0"'
	assert(path_of("@" .. own) == own, "another copy chosen")
	files[own] = nil
	assert(path_of("=script") == "C:\\u\\scripts\\carnival_pilot.lua", "default name lost")
end)

check("the dodger key follows a rebuilt client menu", function()
	local clock, page, live, shared = 10, "Main", nil, {}
	local function widget(v) return {v = v, Get = function(self) return self.v end, Set = function(self, x) self.v = x end} end
	local dodger = fragment("function ext.probe_umbrella()", "function ext.running_dodger(", {
		os = {clock = function() return clock end}, shared = shared, ext = {},
		Menu = {Find = function(_, b, c, d) return b == "Other" and c == "Dark Carnival" and d == page and live or nil end},
	}, "\nreturn shared.umbrella_dodger")
	assert(dodger() == nil)
	clock, live = 13, widget(true)
	assert(dodger() == live, "switch not found")
	live = widget(true)
	assert(dodger() == live, "replaced switch still cached")
	clock, page = 16, ""
	assert(dodger() == live, "moved switch not found")
	live = nil
	assert(dodger() == nil, "removed switch still used")
end)

check("the boss log line has no counters that nothing measures", function()
	local lines = {}
	local match = {boss_stats = {}, boss_cur = {short_name = "cog", start_t = 0, hazards = {detected = 0, missed = 0, late = 0, ambiguous = 0}}}
	local finalize = fragment("local function finalize_boss_stats(killed, closing)", "local function boss_stats_tick(hero, t)",
		{match = match, shared = {}, os = {clock = function() return 10 end}, Log = {Write = function(s) lines[#lines + 1] = s end}}, "\nreturn finalize_boss_stats")
	finalize(true, true)
	assert(#lines == 1 and lines[1]:find("boss_hits=0", 1, true) and not lines[1]:find("threats=", 1, true), lines[1])
	local rec = match.boss_stats[1]
	for _, k in ipairs({"hazard_detected", "hazard_missed", "hazard_late", "hazard_ambiguous"}) do assert(rec[k] == 0, k .. " left the report") end
end)

local function disk(files, opt)
	opt = opt or {}
	local io = {open = function(path, mode)
		if opt.locked == path and mode ~= "rb" then return nil, "locked" end
		if mode == "rb" and not files[path] then return nil, "missing" end
		if mode == "wb" or not files[path] then files[path] = "" end
		local pos = 0
		return {
			seek = function(_, whence, n) pos = whence == "end" and #files[path] or n or 0 return pos end,
			read = function() return files[path]:sub(pos + 1) end,
			write = function(self, ...) if opt.full then return nil, "disk full" end files[path] = files[path] .. table.concat({...}) return self end,
			close = yes,
		}
	end}
	local os = {clock = os.clock, time = os.time,
		remove = function(path) if opt.busy or not files[path] then return nil end files[path] = nil return true end,
		rename = function(a, b) if opt.no_rename or files[b] or not files[a] then return nil end files[a], files[b] = nil, files[a] return true end}
	return io, os
end

check("trimming the run journal never loses it", function()
	local row = ("x"):rep(99) .. "\n"
	local full = row:rep(25000)
	local kept = full:sub(-1048576):gsub("^[^\n]*\n", "", 1)
	local function trim(opt)
		local files = {runs = full}
		local io, os = disk(files, opt)
		fragment("local function rotate()", "local function probe()", {file = "runs", io = io, os = os, put = src:find("local function put(path, text)", 1, true)
			and fragment("local function put(path, text)", "local function rotate()", {io = io}, "\nreturn put")}, "\nreturn rotate")()
		return files
	end
	assert(trim({full = true}).runs == full, "a full disk emptied the journal")
	assert(trim({busy = true}).runs == full, "a busy journal changed")
	for _, opt in ipairs({{}, {no_rename = true}}) do
		local files = trim(opt)
		assert(files.runs == kept and files["runs.tmp"] == nil, "wrong tail")
	end
	local files = {["runs.tmp"] = kept}
	local io, os = disk(files)
	fragment("local function probe()", "local function checkpoint()", {file = "runs", io = io, os = os, rotate = noop, Log = {Write = noop}}, "\nreturn probe")()
	assert(files.runs == kept, "interrupted trim not finished")
end)

check("a finished run survives a locked journal", function()
	local files, opt = {ckpt = "{old}", runs = "{before}\n"}, {locked = "runs"}
	local io, os = disk(files, opt)
	local noted, sent, store = {}, {}, {}
	local env = {file = "runs", ckpt = "ckpt", io = io, os = os, history = {}, rotate = noop, refresh = noop, enabled = {Get = yes}, Log = {Write = noop},
		current = {hero = "npc_dota_hero_axe", started = 7, result = "active", deaths = {}},
		json = {encode = function(_, t) local c = {} for k, v in pairs(t) do c[k] = v end store[#store + 1] = c return "{" .. #store .. "}" end,
			decode = function(_, s) return store[tonumber(s:match("%d+"))] end},
		memory = {end_run = noop, note_run = function(r) noted[#noted + 1] = r.result end},
		shared = {report_note = noop, enqueue_report = function(r) sent[#sent + 1] = r.result end}}
	fragment("local function checkpoint()", "local function recover()", env, "\n_ENV.checkpoint, _ENV.clear_checkpoint = checkpoint, clear_checkpoint")
	local finish = fragment("local function finish(reason)", "local function post_result(late)", env, "\nreturn finish")
	finish("win")
	assert(env.current == nil and table.concat(noted, ",") == "win" and table.concat(sent, ",") == "win", "result lost: " .. #noted .. " learned, " .. #sent .. " sent")
	opt.locked = nil
	fragment("local function recover()", "local function restore()", env, "\nreturn recover")()
	local row = files.runs:match("\n(.-)\n$")
	assert(row and store[tonumber(row:match("%d+"))].result == "win" and files.ckpt == "", "journal row not recovered")
	assert(#sent == 1 and store[tonumber(row:match("%d+"))].reported == nil, "the run is reported " .. #sent .. " times")
	env.current = {hero = "npc_dota_hero_axe", started = 8, result = "active", deaths = {}}
	finish("loss")
	assert(noted[#noted] == "loss" and sent[#sent] == "loss" and files.ckpt == "", "normal finish changed")
end)

check("a late match log does not open the next run's souvenirs", function()
	local commits, posts = 0, 0
	local env = {match = {}, ui = {log_matches = {Get = yes}}, get_tg_key = function() return "k" end, get_base_url = function() return "u" end,
		read_dota_duration = function() return 60 end, get_steam_info = function() return "1" end, Log = {Write = noop},
		ACH = {counts = function() return 1, 2, 3 end, mark_diff5 = noop, commit_pending_souvenirs = function() commits = commits + 1 end},
		post_json = function(_, body) posts = posts + 1 assert(body.outcome == "win" and body.souvenirs_n == 1) end}
	local send = fragment("local function report_difficulty(snap,pg)", "\nlocal gc_party = ", env, "\nreturn send_match_log")
	send("win", {}, {match_id = 5, hero = "npc_dota_hero_axe"})
	assert(posts == 1 and commits == 0, "finished run marked the first boss again")
	env.match.match_id, env.match.hero = 6, "npc_dota_hero_axe"
	send("win", {})
	assert(posts == 2 and commits == 1, "live win no longer commits")
end)

check("restoring unsent reports keeps every row on disk", function()
	local rows = '1\t{"started":1}\n0\t{"started":2}\n0\t{"started":3}\n'
	local files, writes, shared = {pending = rows}, {}, {}
	local io = disk(files)
	local open = io.open
	io.open = function(path, mode)
		local f = open(path, mode)
		local write = f and f.write
		if f then f.write = function(self, text) writes[#writes + 1] = select(2, text:gsub("\n", "\n")) return write(self, text) end end
		return f
	end
	local restore = fragment("local function persist()", "local function complete(", {queue = {}, pending = "pending", note = noop, shared = shared, io = io,
		ui = {auto = {Get = yes}}, codec = {decode = function(_, s) return {started = tonumber(s:match("%d+")), hero = "npc_dota_hero_axe", deaths = {}} end}}, "\nreturn restore_pending")
	restore()
	assert(table.concat(writes, ",") == "3" and files.pending == rows, "rows per write " .. table.concat(writes, ","))
	shared.enqueue_report({started = 4, hero = "npc_dota_hero_axe", deaths = {}}, '{"started":4}')
	shared.enqueue_report({started = 5, hero = "npc_dota_hero_axe", deaths = {}}, '{"started":5}', 0)
	assert(table.concat(writes, ",") == "3,4,5", "new report not saved")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
