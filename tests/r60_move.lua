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

local ROPE_SRC = cut("function side.find_ability_matching(", "local rope = {") .. "\n"
	.. cut("local rope = {", "function sready.prop_model(e)") .. cut("function sready.prop_model(e)", "function sready._find_room_origin_raw(")
	.. cut("function sready._find_room_origin_raw(", "\n\tif kind == \"globe\" then") .. "\n" .. cut("\tif kind == \"rope\" then\n\t\tif rope.logic", "\telseif kind == \"cannon\" then")
	.. "\nend\nend\n" .. cut("function sready.sticky_mount(", "\nfunction ") .. cut("function sready.mount_allies(", "function sready.npc_is_occupied(")
	.. cut("function sready.rope_hold(", "function sready.log_once(hero") .. cut("function sready.step(hero", "function sready.advance_into_room(")
	.. cut("function side.detect_kind(", "local function sideshow_dump(") .. "\nreturn {side = side, sready = sready, rope = rope}"
local function bonus(floor)
	local W = {t = 100, log = {}, allies = {}, props = {}, airlocks = {}, units = {}, enc = "bonus_tight_rope"}
	local hero = {idx = 5, pos = vec(0, 0), mods = {}, name = "npc_dota_hero_axe", hero = true}
	local function rec(name) return function(...) W.log[#W.log + 1] = {name, ...} end end
	local run, plates = {encounter = W.enc}, {}
	local env = setmetatable({
		run = run, plates = plates, side = {pads = {}, prune_fx = noop, all_mods_str = function() return "" end, has_unicycle_race_mod = no}, Vector = vec, TAG = "t", PLATE = "plate",
		SHOPKEEPER = "npc_dota_dark_carnival_shopkeeper", ui = setmetatable({}, {__index = function() return {Get = yes} end}), log = noop, now = function() return W.t end,
		spot = {snap_walkable = function(p) return floor(p.x, p.y) and p or nil end}, exit_spot = noop, set_task = function(_, text) W.task = text end, walk_to = rec("walk"), move_to = rec("move"), order = rec("order"),
		stalled = no, wants = no, talk_to = noop, learn_wall_cell = noop, backstage_open = no, find_airlock = noop,
		fight = {world = function() return W.units end, heroes = function() return W.allies end, entities = function() return {} end},
		GridNav = {IsTraversable = function(p) return floor(p.x, p.y) end}, Log = {Write = noop},
		ORDER = setmetatable({}, {__index = function(_, k) return k end}), Modifier = {GetName = function(m) return m end},
		Ability = {IsHidden = no, IsActivated = yes, GetName = function(a) return a end},
		Entities = {Contains = yes}, NPC = {HasModifier = function(u, m) return u.mods ~= nil and u.mods[m] == true end, GetModifiers = function() return {} end, IsHero = function(u) return u.hero == true end, IsIllusion = no,
			GetUnitName = function(u) return u.name end, IsRunning = no, GetAbility = noop, GetAbilityByIndex = noop},
		Entity = {GetAbsOrigin = function(e) return e.pos end, GetIndex = function(e) return e.idx end, IsAlive = yes, IsEntity = yes, IsDormant = no, IsHero = no, GetTeamNum = function() return 2 end, GetClassName = function() return "x" end}
	}, {__index = _G})
	plates.get_scene_lists = function() return W.props, W.airlocks end
	plates.prop_model = function(e) return e.model end
	plates.entity_tag = function(e) return e.model or "" end
	plates.is_button_model = function(m) return m == "button" end
	plates.is_old_point, plates.is_old_npc, plates.near_path_ok, plates.point_visible, plates.clear_nav_cache = no, no, yes, yes, noop
	plates.start_is_old = no
	plates.assign_spot = function(_, _, points) return points[1] end
	plates.ally_info = function()
		local out = {}
		for _, a in ipairs(W.allies) do out[#out + 1] = {unit = a, pos = a.pos} end
		return out, {}, W.team
	end
	local api = assert(load(ROPE_SRC, "bonus", "t", env))()
	W.hero, W.run, W.sready, W.rope, W.side = hero, run, api.sready, api.rope, api.side
	api.sready.reset(W.enc)
	return W
end

local function corridor(dir) return function(x, y) return math.abs(y) <= 420 and x * dir <= 942 and x * dir >= -1900 end end
check("the rope side is read from the chasm, not from where the hero stands", function()
	for _, dir in ipairs({1, -1}) do
		local W = bonus(corridor(dir))
		W.airlocks = {{pos = vec(0, 0)}}
		W.hero.pos = vec(-300 * dir, 0)
		local origin = W.sready.find_room_origin(W.hero, "rope")
		assert(origin and math.abs(origin.x - 4462 * dir) < 80, "origin " .. tostring(origin and origin.x) .. " for " .. dir)
		W = bonus(corridor(dir))
		W.airlocks = {{pos = vec(0, 0)}}
		W.hero.pos = vec(600 * dir, 0)
		origin = W.sready.find_room_origin(W.hero, "rope")
		assert(origin and math.abs(origin.x - 4462 * dir) < 80, "control: hero already inside")
	end
end)

check("an unknown rope side is not remembered", function()
	local W = bonus(yes)
	W.airlocks = {{pos = vec(0, 0)}}
	W.hero.pos = vec(-300, 0)
	W.sready.rope_dir(W.hero, W.hero.pos, vec(0, 0))
	W.units = {{name = "npc_dota_dark_carnival_shopkeeper", pos = vec(-500, 0), idx = 90}}
	eq(W.sready.rope_dir(W.hero, W.hero.pos, vec(0, 0)), 1, "the shop is behind the entrance")
end)

check("the hero mounts a free rope on the far side of the entrance", function()
	local W = bonus(corridor(-1))
	W.airlocks = {{pos = vec(0, 0)}}
	W.hero.pos = vec(300, 0)
	W.allies = {{idx = 2, pos = vec(-942, -291), hero = true, mods = {modifier_dark_carnival_tight_rope_ready = true}}}
	assert(W.sready.rope_mount(W.hero), "no mount")
	local l = W.log[1]
	eq(l[1], "walk")
	assert(l[2].x < -850, "walks to " .. l[2].x)
	assert(math.abs(l[2].y + 291) > 88, "the ally's rope")
	W = bonus(corridor(-1))
	W.airlocks = {{pos = vec(0, 0)}}
	W.hero.pos = vec(300, 0)
	assert(W.sready.rope_mount(W.hero), "no mount alone")
	assert(W.log[1][2].x < 0, "alone walks to " .. W.log[1][2].x)
end)

check("a passing ally does not push the hero off a claimed rope", function()
	local function stands(ally_mods, idx)
		local W = bonus(corridor(1))
		W.hero.pos, W.hero.mods = vec(900, 0), {modifier_dark_carnival_tight_rope_ready = true}
		W.allies = {{idx = idx, pos = vec(940, 30), hero = true, mods = ally_mods}}
		W.units = W.allies
		W.sready.gather = function() return {}, false, {}, {} end
		for _ = 1, 30 do
			if not W.sready.step(W.hero, "balance act", nil, {rope = true, strict = true}) then return false end
			W.t = W.t + 0.1
		end
		return true
	end
	eq(stands({}, 2), true, "ally only walks by")
	eq(stands({modifier_dark_carnival_tight_rope_ready = true}, 2), false, "control: the ally owns the rope")
end)

check("a dead row of start plates is skipped as a whole", function()
	local function next_plate(team)
		local W = bonus(yes)
		W.run.encounter = "bonus_mystery_box"
		W.sready.reset("bonus_mystery_box")
		W.team = team
		local plates_at = {vec(20, 0), vec(220, 0), vec(420, 0), vec(1700, 0)}
		W.sready.gather = function()
			local out = {}
			for _, p in ipairs(plates_at) do if not W.sready.was_tried(p, 80) then out[#out + 1] = {pos = p, prio = 1.5} end end
			return out, true, {}, {}
		end
		for _ = 1, 30 do
			W.sready.step(W.hero, "mystery", nil, {mystery = true})
			W.t = W.t + 0.1
		end
		return W.sready.cur.pos.x
	end
	eq(next_plate(vec(1650, 0)), 1700, "team far away")
	eq(next_plate(vec(300, 0)), 220, "control: team at this row")
end)

check("a ball park wave is not taken for the globe game", function()
	local W = bonus(yes)
	W.run.encounter = "combat_ball_park"
	eq(W.side.detect_kind(W.hero), nil)
	W.run.encounter = "bonus_rolling_globe"
	eq(W.side.detect_kind(W.hero), "globe", "control")
end)

local LINK = cut("function ext.tick_session()", "ext.cam_held = false") .. (src:find("local function connection_banner()", 1, true) and cut("local function connection_banner()", "function selfplay.OnUpdateEx()") or "")
local function link(o)
	local W = {clk = 0, gt = 500, sent = {}, pos = vec(0, 0), paused = false}
	local label = {IsValid = yes, IsVisible = yes, GetID = function() return "" end, GetPanelType = function() return "Label" end, GetText = function() return o.text end, GetBounds = function() return {w = 200, h = 30} end, GetChildCount = function() return 0 end}
	local hud = {IsValid = yes, IsVisible = yes, GetID = function() return "DotaHud" end, GetPanelType = function() return "Panel" end, GetChildCount = function() return 1 end, GetChild = function() return label end}
	local on = {Get = yes}
	local ext = {set_session_status = noop, check_auto_leave = no}
	assert(load(LINK, "link", "t", setmetatable({
		ext = ext, run = {on = true, task = o.task}, ui = {enable = on, auto_reconnect = {Get = function() return o.off ~= true end}}, S = {sess = {}}, in_mode = yes, sready = {has_ready_mod = no}, hero_restricted = no,
		now = function() return W.gt end, os = {clock = function() return W.clk end}, Log = {Write = noop}, __require = function() return {utf8_lower = string.lower} end,
		Panorama = {GetPanelByName = function() return hud end}, GameRules = {GetGameState = function() return 5 end, IsPaused = function() return W.paused end, GetGameTime = function() return W.gt end},
		Enum = {GameState = {DOTA_GAMERULES_STATE_GAME_IN_PROGRESS = 5}}, Engine = {IsInGame = yes, ExecuteCommand = function(c) W.sent[#W.sent + 1] = c end},
		Heroes = {GetLocal = function() return W end}, Entity = {IsEntity = yes, IsAlive = yes, GetAbsOrigin = function() return W.pos end}, NPC = {IsAttacking = no}
	}, {__index = _G})))()
	function W.spend(sec, step)
		for _ = 1, sec do
			W.clk = W.clk + 1
			step(W)
			ext.tick_session()
		end
		return #W.sent
	end
	return W
end
check("a frozen game reconnects once", function()
	local W = link({text = "score"})
	eq(W.spend(9, noop), 0, "too early")
	eq(W.spend(6, noop), 1, "clock stands still")
	eq(W.sent[1], "disconnect")
	eq(W.spend(30, noop), 1, "repeated at once")
	local function play(w) w.gt = w.gt + 1 end
	eq(link({text = "score"}).spend(40, play), 0, "control: the clock runs")
	eq(link({text = "score", off = true}).spend(40, noop), 0, "control: switched off")
	eq(link({text = "score"}).spend(40, function(w) w.paused = true end), 0, "control: pause")
	eq(link({text = "Warning: Connection Problem"}).spend(14, play), 1, "warning and a stuck hero")
	eq(link({text = "Warning: Connection Problem"}).spend(40, function(w) play(w) w.pos = vec(w.gt * 100, 0) end), 0, "control: the hero walks")
	eq(link({text = "Warning: Connection Problem", task = "hold"}).spend(40, play), 0, "control: a planned hold")
end)

check("a quiet curtain room starts moving after two seconds", function()
	local code = cut("local function think(hero)", "\tif run.in_airlock then\n\t\trun.safe, run.hold = nil, nil") .. "end\nreturn think"
	local function go(idle, o)
		local walked = false
		local run = {objectives = {}, last_order_t = 100 - idle, encounter = "combat_5"}
		for k, v in pairs(o or {}) do run[k] = v end
		local mt = {__index = function() return no end}
		assert(load(code, "think", "t", setmetatable({
			run = run, ui = setmetatable({}, {__index = function() return {Get = yes} end}), now = function() return 100 end, hero_key = function() return "axe" end, shared = {}, set_task = noop, log = noop, TAG = "t",
			fight = setmetatable({enemies = function() return {} end, busy = no}, mt), ext = setmetatable({}, mt), PILOT = {}, level_up = no, outpost_chan_guard = no, handle_dialog = no, backstage_open = no, hint_spot = noop,
			spot = {final_quiet = no, transition_wait = no, arena_center = function() return vec(900, 0) end}, side = {detect_kind = function() return run.kind end}, sready = {has_ready_mod = no},
			wants = no, walk_to = function() walked = true end, Entity = {IsAlive = yes, GetAbsOrigin = function() return vec(0, 0) end}
		}, {__index = _G})))()({})
		return walked
	end
	eq(go(2.5), true)
	eq(go(1.5), false, "control: a fresh order")
	eq(go(9, {kind = "rope"}), false, "control: a bonus game")
	eq(go(9, {in_vestibule = true}), false, "control: waiting at the exit")
end)

check("pushing through the exit pack waits for a defended zone and a dialog", function()
	local code = "local via_used\n" .. cut("\t\t\tif ui.fight:Get() and cw >= 4 and eff_d > 600", "\t\t\tif follow_bend then") .. "\nreturn false"
	local function push(field)
		local run = {}
		if field then run[field] = true end
		return assert(load(code, "pack", "t", setmetatable({
			run = run, ui = {fight = {Get = yes}}, cw = 6, eff_d = 900, free_wave = false, flood = true, left = 9, travel = 5, buf = 5, hp_now = 0.8, t_fl = 100, hold = vec(900, 0), pos = vec(0, 0), units = {},
			fight = {}, carrying_crystal = no, waypoint = noop, plates = {arc_cover = yes}, shared = {}, set_task = noop
		}, {__index = _G})))()
	end
	eq(push(), true, "control")
	for _, k in ipairs({"guard_zone", "minigame", "dialog", "interaction"}) do eq(push(k), false, k) end
end)

check("sliding along a fence on the way out counts as being stuck", function()
	local code = "local goal, pos, t, hero = ...\n" .. cut("\tlocal w = run.walk\n\tif not w or (w.goal - goal)", "\t\t\tlocal ahead = w.next or goal", assert(src:find("walk: anti-oscillation", 1, true)))
		.. "\t\t\treturn true\n\t\tend\n\tend\n\treturn false"
	local function stuck(x, y, o)
		local run = {task = "to_exit", walk = {goal = vec(2000, 0), x = 0, y = 0, t = 0, stalls = 0, next = vec(600, 0)}}
		for k, v in pairs(o or {}) do run[k] = v end
		return assert(load(code, "slide", "t", setmetatable({run = run, shared = {}, NPC = {IsStunned = no}}, {__index = _G})))(vec(2000, 0), vec(x, y), 1.2, {})
	end
	eq(stuck(5, 120), true, "slides sideways")
	eq(stuck(5, 3), true, "control: stands")
	eq(stuck(120, 5), false, "control: advances")
	eq(stuck(5, 120, {task = "fight"}), false, "control: fighting")
	eq(stuck(5, 120, {backstage_since = 1}), false, "control: open exit")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("run memory storage and movement checks OK")
