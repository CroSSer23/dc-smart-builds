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

local function cut(first, last, from)
	local a = assert(src:find(first, from or 1, true), first)
	return src:sub(a, assert(src:find(last, a + #first, true), last) - 1)
end
local function no() return false end
local V = {}
V.__index = V
local function vec(x, y, z) return setmetatable({x = x, y = y, z = z or 0}, V) end
V.__sub = function(a, b) return vec(a.x - b.x, a.y - b.y, a.z - b.z) end
V.__add = function(a, b) return vec(a.x + b.x, a.y + b.y, a.z + b.z) end
function V:Length2D() return math.sqrt(self.x ^ 2 + self.y ^ 2) end

local NAV = "local path_length\n" .. cut("local function cell_of(v)", "function plates.roshan_escape_pt(")
	.. cut("function plates.roshan_escape_pt(", "local pick_skirt_detour") .. cut("local function exit_spot(", "local function hint_spot(")
	.. "\nreturn {ensure = ensure_path, length = path_length, exit = exit_spot, blocked = wall_cell_blocked}"
local function nav_world(o)
	o = o or {}
	local W = {t = 100, f = 1, builds = 0, pos = vec(0, 0), temp = {}, trees = {}, units = {}, banned = {}, old = {}}
	local run = {encounter = "combat_1", stage_start_at = 50}
	local plates = {
		route_scale = function() return 0 end, hot_segment = no, point_visible = yes, is_old_npc = no, is_bad_npc = no,
		is_old_point = function(p, r)
			for _, q in ipairs(W.old) do if (p - q):Length2D() < r then return true end end
			return false
		end,
		ban_npc = function(n) W.banned[#W.banned + 1] = n end, ally_info = function() return {}, W.ready or {}, nil end
	}
	local function count() return #W.temp end
	local env = setmetatable({
		run = run, plates = plates, shared = {}, fight = {world = function() return W.units end}, GRID = 64, Vector = vec,
		SHOPKEEPER = "shop", NPC_PREFIX = "npc_dota_dark_carnival_event", log = noop, now = function() return W.t end,
		phase_left = function() return W.left end, wants = function(k) return W.want == k end, hero_restricted = no,
		find_airlock = noop, spot = {}, ui = {},
		nearest_npc = function(_, ok) for _, u in ipairs(W.units) do if ok(u.name, u) then return u end end end,
		GlobalVars = {GetFrameCount = function() return W.f end},
		Heroes = {GetLocal = function() return W end},
		Entity = {GetAbsOrigin = function(e) return e.pos end, IsEntity = yes, IsAlive = yes, IsDormant = no, GetIndex = function(e) return e.idx end},
		Entities = {Contains = yes},
		NPC = {IsRunning = no, GetUnitName = function(e) return e.name end},
		Tree = {IsActive = function(t) return not t.cut end},
		Trees = {GetAll = function() return W.trees end},
		TempTrees = {Count = count, GetAll = function() return W.temp end},
		GridNav = {IsTraversable = yes, BuildPath = function(a, b) W.builds = W.builds + 1 return W.path and W.path(a, b) or {b} end}
	}, {__index = _G})
	W.run, W.plates, W.env = run, plates, env
	W.api = assert(load(NAV, "nav", "t", env))()
	function W.step(dt) W.t, W.f = W.t + dt, W.f + 1 end
	return W
end

check("a tree planted across the route drops the stored route at once", function()
	local W = nav_world()
	local goal = vec(1200, 0)
	W.api.ensure(W.pos, goal)
	W.step(0.3)
	W.api.ensure(W.pos, goal)
	eq(W.builds, 1, "control: the unchanged room rebuilds the route")
	W.temp = {{pos = vec(600, 0)}}
	W.step(0.3)
	W.api.ensure(W.pos, goal)
	assert(W.builds >= 2, "the route through the new tree is kept")
	eq(W.plates.path_hits_walls({goal}, W.t, W.pos), true)
	W.temp = {{pos = vec(600, 900)}}
	W.step(0.3)
	eq(W.plates.path_hits_walls({goal}, W.t, W.pos), false, "a moved tree still blocks")
end)

check("a route does not survive a new room", function()
	local W = nav_world()
	local goal = vec(1200, 0)
	W.api.ensure(W.pos, goal)
	W.step(0.1)
	W.run.encounter, W.run.stage_start_at = "combat_2", 100
	W.api.ensure(W.pos, goal)
	eq(W.builds, 2)
end)

check("a learned wall beside the line blocks the hero's shoulder", function()
	local W = nav_world()
	W.env.shared.learn_wall(480, 80, 30)
	eq(W.plates.path_hits_walls({vec(960, 50)}, W.t, vec(0, 50)), true)
	eq(W.plates.clear_line_wide(vec(0, 50), vec(960, 50), 22), false)
	eq(W.plates.path_hits_walls({vec(960, 20)}, W.t, vec(0, 20)), false, "control: a clear lane")
	eq(W.plates.clear_line_wide(vec(0, 20), vec(960, 20), 22), true, "control: a clear lane")
end)

check("trees two map sections away are known", function()
	local W = nav_world()
	W.pos = vec(100, 0)
	W.trees = {{pos = vec(-2400, 0)}}
	eq(W.plates.tree_blocked_pt(-2400, 0), true)
	W.trees[1].cut = true
	W.step(3)
	eq(W.plates.tree_blocked_pt(-2400, 0), false, "control: a felled tree")
end)

check("a route that stops short counts the remaining gap", function()
	local W = nav_world()
	W.path = function(_, b) return {vec(b.x - 200, 0)} end
	local ok, len = W.plates.path_ok(vec(0, 0), vec(1000, 0))
	eq(ok, true)
	eq(len, 1000)
	W.path = nil
	eq(select(2, W.plates.path_ok(vec(0, 0), vec(2000, 0))), 2000, "control: a full route")
end)

local function walk_to_shop(left, label)
	local W = nav_world()
	local shop = {name = "shop", idx = 7, pos = vec(900, 0)}
	W.run.in_airlock, W.left, W.want = true, left, "GoShopping"
	local ok = true
	for _ = 1, 20 do ok = ok and W.plates.watch_approach(W, shop, label) W.step(0.5) end
	return ok, #W.banned
end
check("the shop behind the closed barrier is not given up", function()
	eq(select(2, walk_to_shop(nil, "shopkeeper")), 0)
	eq(select(2, walk_to_shop(100, "shopkeeper")), 1, "control: an open barrier")
end)

check("the marker of the previous room is not an exit", function()
	local W = nav_world()
	local name = "npc_dota_building_airlock_indicator"
	W.old = {vec(3000, 0)}
	W.run.safe = vec(0, 0)
	W.units = {{name = name, idx = 1, pos = vec(3000, 100)}}
	eq(W.api.exit(W), nil)
	W.units[2] = {name = name, idx = 2, pos = vec(0, 2600)}
	W.step(3)
	eq(W.api.exit(W).y, 2600, "control: the new marker")
end)

check("an open gate looks for the exit again after an empty search", function()
	local W = nav_world()
	eq(W.api.exit(W), nil)
	W.units = {{name = "npc_dota_building_airlock_indicator", idx = 2, pos = vec(0, 2600)}}
	W.step(0.2)
	eq(W.api.exit(W), nil, "control: a closed gate uses the stored answer")
	eq((W.api.exit(W, true) or vec(0, 0)).y, 2600)
end)

local OPT = "npc_dota_dark_carnival_"
local FIELD = cut("local function alive_named(name)", "local function attack(npc)") .. cut("local function objective_walk(", "local function first_modifier(")
	.. cut("local function optional_step(hero)", "\tlocal all_crystals = {}", src:find("if not optional_safe(hero) then return false end\n\tlocal pos", 1, true) - 60) .. "\nend\n"
	.. cut("function plates.classify_pickup(e)", "function plates.is_other_owner(") .. cut("function plates.loot_route(", "function plates.regen_lane(")
	.. cut("function plates.approach_pickup(", "function plates.loot_low(") .. "\nreturn {walk = objective_walk, optional = optional_step}"
local function field()
	local W = {t = 100, hp = 1, pos = vec(0, 0), log = {}, foes = {}, allies = {}, units = {}, crowd = 0, desc = ""}
	local function rec(name) return function(...) W.log[#W.log + 1] = {name, ...} end end
	local run, plates = {}, {}
	local hero = {pos = W.pos}
	local env = setmetatable({
		run = run, plates = plates, ext = {rune_class = no, loot_unsafe = no}, OPT = OPT, TAG = "t", Vector = vec, __hero_channel_like = no, __reset_pchan = noop,
		shared = {}, ui = setmetatable({}, {__index = function() return {Get = yes} end}), log = noop, now = function() return W.t end,
		fight = {enemies = function() return W.foes end, world = function() return W.units end, nearest = noop, dist = function(a, b, c, d) return math.sqrt((a - c) ^ 2 + (b - d) ^ 2) end},
		hp_frac = function() return W.hp end, crowd_weight = function() return W.crowd end, engage_limit = function() return 4 end,
		fight_step = no, stalled = no, waypoint = function(_, g) return g end, set_task = noop, optional_safe = yes, carrying_crystal = no,
		walk_to = rec("walk"), combat_step = rec("combat"), move_to = rec("move"), order = rec("order"), outpost_done = no,
		spot = {assign_pads = function(_, list) return list[1] end, guard_perimeter = function(...) W.log[#W.log + 1] = {"guard", ...} return true end},
		TEAM = {optional_group_ok = yes}, ORDER = setmetatable({}, {__index = function(_, k) return k end}),
		Enum = {ModifierState = {MODIFIER_STATE_UNSELECTABLE = 1, MODIFIER_STATE_OUT_OF_GAME = 2}, TeamType = {TEAM_FRIEND = 1}},
		Entity = {GetAbsOrigin = function(e) return e.pos end, IsAlive = yes, IsDormant = no, GetIndex = function(e) return e.idx end,
			GetTeamNum = function() return 2 end, GetHealth = function() return W.hp * 100 end, GetMaxHealth = function() return 100 end},
		Entities = {Contains = yes},
		Heroes = {GetLocal = function() return hero end, InRadius = function(p, r)
			local out = {}
			for _, a in ipairs(W.allies) do if (a.pos - p):Length2D() <= r then out[#out + 1] = a end end
			return out
		end},
		NPC = {GetUnitName = function(e) return e.name end, IsHero = no, IsIllusion = no, HasState = no, HasModifier = no, IsStunned = no, GetMoveSpeed = function() return 300 end, GetAttackRange = function() return 150 end}
	}, {__index = _G})
	W.hero, W.run, W.plates = hero, run, plates
	plates.pickup_desc = function() return W.desc end
	plates.mana_frac = function() return 1 end
	plates.interact = {deferred = no, begin = function(_, op) W.log[#W.log + 1] = {"begin", op} return true end}
	W.api = assert(load(FIELD, "field", "t", env))()
	return W
end

check("tokens, sacks and heart props are recognised", function()
	local W = field()
	local function kind(d) W.desc = d return (W.plates.classify_pickup({})) end
	eq(kind("models/props/carnival_token.vmdl"), "coin")
	eq(kind("candy_corn_pile"), "coin")
	eq(kind("models/heart001.vmdl"), "life")
	eq(kind("candy_heal"), "hp", "control: healing candy")
end)

check("a low hero keeps clear of a long-reaching or elite enemy near a drop", function()
	local W = field()
	W.hp = 0.3
	local function route(u)
		W.foes = {u}
		return W.plates.loot_route(W.hero, W.pos, vec(300, 0), "hp", W.t)
	end
	eq(route({x = 300, y = 500, reach = 450}), false, "reach ignored")
	eq(route({x = 300, y = 600, elite = true}), false, "elite ignored")
	eq(route({x = 300, y = 500, reach = 150}), true, "control: a short reach")
	W.foes = {{x = 300, y = 100, reach = 150}}
	W.run.minigame = "rope"
	eq(W.plates.loot_route(W.hero, W.pos, vec(300, 0), "hp", W.t), true, "bonus room")
end)

local function stand(kind)
	local W = field()
	local e = {idx = 5, pos = vec(60, 0)}
	local held = 0
	for _ = 1, 40 do
		if not W.plates.approach_pickup(W.hero, e, {idx = 5, kind = kind, pos = e.pos, d = 60}, 5) then break end
		held = held + 0.1
		W.t = W.t + 0.1
	end
	local again = 0
	for _, l in ipairs(W.log) do if l[1] == "move" and l[3] == true then again = again + 1 end end
	return held, again
end
check("an extra life is clicked again and not dropped after a second", function()
	local held, again = stand("life")
	assert(held > 1.4, "given up after " .. held)
	assert(again >= 3, "clicks " .. again)
	held, again = stand("coin")
	assert(held < 1.1 and again == 0, "control: a coin " .. held .. " " .. again)
end)

check("the objective walk turns into a fight in a crowd or while fleeing", function()
	local W = field()
	W.foes = {{x = 200, y = 0}}
	local function first(crowd, lock)
		W.crowd, W.run.flee_lock, W.log = crowd, lock, {}
		W.api.walk(W.hero, vec(900, 0), 155, {smooth_walk = true})
		return W.log[1][1]
	end
	eq(first(1), "walk", "control: a thin crowd")
	eq(first(4), "combat", "crowd")
	eq(first(1, {t = W.t + 0.5}), "combat", "fleeing")
	eq(first(1, {t = W.t - 0.5}), "walk", "control: the escape is over")
end)

check("a third hero takes the free outpost or guards", function()
	local W = field()
	local a, b = {name = OPT .. "channel_outpost", pos = vec(600, 0)}, {name = OPT .. "channel_outpost", pos = vec(0, 1500)}
	W.units = {a, b}
	W.allies = {{pos = vec(620, 0)}, {pos = vec(580, 0)}}
	W.api.optional(W.hero)
	eq(W.log[1][1], "walk")
	eq(W.log[1][2], b.pos, "joins a full outpost")
	W.units, W.log, W.run.op_target = {a}, {}, nil
	W.api.optional(W.hero)
	eq(W.log[1][1], "guard")
	W.allies[2], W.log, W.run.op_target = nil, {}, nil
	W.api.optional(W.hero)
	eq(W.log[1][2], a.pos, "control: one ally leaves room for a second")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("run memory storage and movement checks OK")
