local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function eq(got, want, what)
	if got ~= want then error((what or "value") .. ": got " .. tostring(got) .. ", want " .. tostring(want), 2) end
end
local function noop() end
local function yes() return true end

local AXE = "npc_dota_hero_axe"
local MEMORY do
	local head = '__modules[#__modules + 1] = {"run_memory", '
	local i = assert(src:find(head, 1, true), "run_memory")
	MEMORY = "return " .. src:sub(i + #head, assert(src:find("\nend)()}", i, true)) + 6)
end
local function row(id, crowd, extra)
	local deaths = {}
	for i = 1, crowd do deaths[i] = {context = "crowd", task = "fight"} end
	local r = {hero = AXE, difficulty = "5", match_id = tostring(id), started = id * 4000, first = 60, last = 1260, max_round = 9, boss_met = true, result = "loss", deaths = deaths}
	for k, v in pairs(extra or {}) do r[k] = v end
	return r
end
local function boot(w)
	w.clk, w.opened, w.fail, w.mode = 0, 0, w.fail or {}, w.mode or "ok"
	local env = setmetatable({
		Config = {ReadString = function(_, k, d) return w.cfg[k] or d end,
			WriteString = function(_, k, v)
				if w.fail[k] then return false end
				w.cfg[k] = v
				return true
			end},
		__modules = {}, os = {clock = function() return w.clk end},
		Engine = {IsInGame = function() return false end, GetCheatDirectory = function() return "C:\\cheat" end},
		__require = function(name)
			return name == "assets.dc_shared" and {run = {on = true}} or {decode = function(_, s) return w.rows[tonumber(s:match("%d+"))] end}
		end,
		io = {open = function(path)
			w.opened = w.opened + 1
			if w.mode == "locked" then return nil, path .. ": Permission denied", 13 end
			if w.mode == "missing" then return nil, path .. ": No such file or directory", 2 end
			if w.mode == "unknown" then return nil end
			local text, pos = "", 0
			for i = 1, #w.rows do text = text .. i .. ' "result":"loss"\n' end
			return {close = yes, seek = function(_, whence, off) pos = whence == "end" and #text or off return pos end,
				read = function() return text:sub(pos + 1):match("^[^\n]*\n") end}
		end},
	}, {__index = _G})
	return assert(load(MEMORY, "run_memory", "t", env))(), w
end
local function frames(m, w, n)
	for _ = 1, n do w.clk = w.clk + 1 m.OnFrame() end
end
local function levels(m)
	local p = m.profile(AXE, 5)
	return p and p.levels.crowd .. p.levels.exit .. p.levels.boss or "none"
end
local function reboot(w) return boot({cfg = w.cfg, rows = w.rows, fail = w.fail, mode = w.mode}) end

check("a run is marked as seen only after its profile is stored", function()
	local m, w = boot({cfg = {imported = "1"}, rows = {}, fail = {axe_d5 = true}})
	m.note_run(row(1, 2))
	eq(levels(m), "100", "usable in this session")
	eq(w.cfg.seen, nil, "seen without a profile")
	local again, w2 = reboot(w)
	w2.fail.axe_d5 = nil
	again.note_run(row(1, 2))
	eq(levels(again), "100", "the same match counts after a restart")
	eq(again.totals().runs, 1)
	eq(w2.cfg.seen, "1")
end)

check("a refused profile save is repeated until it is stored", function()
	for _, key in ipairs({"axe_d5", "index", "seen"}) do
		local m, w = boot({cfg = {imported = "1"}, rows = {}, fail = {[key] = true}})
		m.note_run(row(1, 2))
		w.fail[key] = nil
		frames(m, w, 6)
		local again = reboot(w)
		eq(levels(again), "100", key .. " after a retry")
		again.note_run(row(1, 2))
		eq(again.totals().runs, 1, key .. " counted once")
	end
end)

check("control: a stored profile is not written again", function()
	local m, w = boot({cfg = {imported = "1"}, rows = {}})
	m.note_run(row(1, 2))
	w.cfg.axe_d5 = "mark"
	frames(m, w, 20)
	eq(w.cfg.axe_d5, "mark")
	eq(w.cfg.seen, "1")
	eq(w.cfg.imported, "1")
end)

check("a refused reset is repeated and survives a restart", function()
	local m, w = boot({cfg = {imported = "1"}, rows = {}})
	m.note_run(row(1, 2))
	w.fail.axe_d5 = true
	eq(m.reset(AXE, 5), true)
	w.fail.axe_d5 = nil
	frames(m, w, 6)
	eq(levels((reboot(w))), "000", "reset of one hero")
	m.note_run(row(2, 2))
	w.fail.index, w.fail.axe_d5 = true, true
	m.reset_all()
	w.fail.index, w.fail.axe_d5 = nil, nil
	frames(m, w, 6)
	eq(levels((reboot(w))), "none", "reset of everything")
end)

check("unreadable journal ends the attempts of one session only", function()
	for _, mode in ipairs({"locked", "unknown"}) do
		local rows = {}
		for i = 1, 5 do rows[i] = row(i, i < 3 and 2 or 1) end
		local m, w = boot({cfg = {}, rows = rows, mode = mode})
		frames(m, w, 5)
		eq(m.ready(), true, mode .. " blocks the page")
		local tries = w.opened
		m.note_run(row(6, 2))
		eq(levels(m), "100", "session is usable")
		frames(m, w, 20)
		eq(w.opened, tries, "session keeps reading")
		rows[6] = row(6, 2)
		local again, w2 = reboot(w)
		w2.mode = "ok"
		frames(again, w2, 10)
		eq(again.totals().runs, 6, "all runs after a restart")
		eq(levels(again), "300", "learned in the order of play")
		eq(again.recent(1)[1].run.id, "6")
		local third, w3 = reboot(w2)
		frames(third, w3, 5)
		eq(w3.opened, 0, "imported twice")
		eq(third.totals().runs, 6)
	end
end)

check("runs of an unfinished import are kept when the journal lacks them", function()
	local rows = {row(1, 0), row(2, 0)}
	local m, w = boot({cfg = {}, rows = rows, mode = "locked"})
	frames(m, w, 5)
	for i = 10, 19 do m.note_run(row(i, 2)) end

	local again, w2 = reboot(w)
	frames(again, w2, 5)
	eq(again.totals().runs, 10, "still locked")
	eq(levels(again), "300")
	eq(again.reset(AXE, 5), true)
	local last, w3 = reboot(w2)
	w3.mode = "ok"
	frames(last, w3, 10)
	assert(last.totals().runs >= 10, "lost " .. last.totals().runs)
	eq(last.recent(1)[1].run.id, "19")
	eq(levels(last), "000", "the reset is undone")
end)

check("a stored part of the import does not count as the whole import", function()
	local m, w = boot({cfg = {}, rows = {row(1, 2), row(2, 2, {hero = "npc_dota_hero_lina"})}, fail = {axe_d5 = true}})
	frames(m, w, 6)
	eq(m.ready(), true)
	local again, w2 = reboot(w)
	w2.fail.axe_d5 = nil
	frames(again, w2, 6)
	eq(levels(again), "100", "refused profile is read again")
	eq(again.totals().runs, 2)
end)

check("control: a missing journal finishes the import", function()
	local m, w = boot({cfg = {}, rows = {}, mode = "missing"})
	frames(m, w, 5)
	eq(m.ready(), true)
	eq(w.cfg.imported, "1")
	local again, w2 = reboot(w)
	eq(again.ready(), true)
	frames(again, w2, 5)
	eq(w2.opened, 0)
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("run memory storage and movement checks OK")
