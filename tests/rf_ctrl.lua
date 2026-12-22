local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function span(first, last)
	local i = assert(src:find(first, 1, true), first)
	return i, assert(src:find(last, i + #first, true), last)
end
local function cut(first, last)
	local i, j = span(first, last)
	return src:sub(i, j - 1)
end
local function fragment(first, last, env, tail, head)
	return assert(load((head or "") .. cut(first, last) .. (tail or ""), "ctrl", "t", setmetatable(env, {__index = _G})))()
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if ok then print("ok   " .. name) else print("FAIL " .. name) failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function noop() end
local function yes() return true end
local function no() return false end

local chunk = "local __loaders, __loaded = {}, {}\nlocal function __require(name)\n local m = __loaded[name]\n if m == nil then m = assert(__loaders[name], name)() __loaded[name] = m end\n return m\nend\n"
	.. cut('__loaders["assets.dc_shared"]', '__loaders["assets.dc_net"]')
	.. cut('__loaders["assets.dc_escape"]', "local __modules = {}")
	.. "\n__loaded[\"assets.dc_fight\"] = setmetatable({world=function() return {} end}, {__index=function() return function() return nil end end})\nreturn __require"
local function stub()
	return setmetatable({}, {__index = function(t, k) local fn = function() return nil end rawset(t, k, fn) return fn end})
end
local V = {}
V.__index = V
local function vec(x, y, z) return setmetatable({x = x, y = y, z = z or 0}, V) end
V.__sub = function(a, b) return vec(a.x - b.x, a.y - b.y, (a.z or 0) - (b.z or 0)) end
V.__add = function(a, b) return vec(a.x + b.x, a.y + b.y, (a.z or 0) + (b.z or 0)) end
function V:Length2D() return math.sqrt(self.x ^ 2 + self.y ^ 2) end
function V:Length() return math.sqrt(self.x ^ 2 + self.y ^ 2 + (self.z or 0) ^ 2) end
function V:Normalized() local l = self:Length2D() return vec(self.x / l, self.y / l, 0) end

local function boot()
	local T = {now = 100}
	local ents = {}
	local env = {}
	local B = {T = T, env = env}
	function B.unit(o) o.__ent = true; ents[#ents + 1] = o; return o end
	env.Vector = vec
	env.GameRules = setmetatable({GetGameTime = function() return T.now end}, getmetatable(stub()))
	env.Engine = setmetatable({GetLevelNameShort = function() return "dc_room" end, IsInGame = function() return true end}, getmetatable(stub()))
	env.Entity = setmetatable({
		IsEntity = function(e) return type(e) == "table" and e.__ent == true end,
		IsAbility = function(e) return type(e) == "table" and e.__ab == true end,
		GetIndex = function(e) return e.idx end,
		GetAbsOrigin = function(e) return vec(e.x, e.y, e.z or 0) end,
		IsAlive = function(e) return not e.dead end,
		GetTeamNum = function(e) return e.team or 3 end,
		IsSameTeam = function(a, b) return (a.team or 3) == (b.team or 3) end,
		GetHealth = function(e) return e.hp or 1000 end,
		GetMaxHealth = function(e) return e.maxhp or 1000 end,
		IsHero = function(e) return e.hero == true end,
		IsNPC = function() return true end,
		IsDormant = function() return false end,
		GetRotation = function(e) return {GetForward = function() return vec(e.fx or 1, e.fy or 0) end} end,
	}, getmetatable(stub()))
	env.NPC = setmetatable({
		GetUnitName = function(e) return e.name end,
		HasModifier = function(e, m) return e.mods and e.mods[m] or false end,
		GetModifiers = function() return {} end,
		GetHullRadius = function() return 24 end,
		GetMoveSpeed = function() return 320 end,
		GetAttackRange = function() return 150 end,
		GetAttackRangeBonus = function() return 0 end,
		IsRanged = function() return false end,
		HasState = function() return false end,
		IsChannellingAbility = function(e) return e.channel == true end,
		GetAbility = function() return nil end,
		GetItem = function() return nil end,
		GetAbilityByIndex = function(e, slot) return e.abs and e.abs[slot] end,
		IsStunned = function() return false end,
		IsRooted = function() return false end,
	}, getmetatable(stub()))
	env.Ability = setmetatable({
		GetName = function(a) return a.name end,
		IsPassive = function() return false end,
		IsInAbilityPhase = function(a) return a.phase == true end,
		IsChannelling = function(a) return a.ch == true end,
		GetLevel = function() return 1 end,
		GetCooldown = function() return 0 end,
		IsHidden = function() return false end,
	}, getmetatable(stub()))
	env.Heroes = {GetLocal = function() return T.hero end, GetAll = function() return {T.hero} end}
	env.Players = stub()
	env.NPCs = {GetAll = function() return ents end, InRadius = function() return ents end}
	env.Entities = setmetatable({Contains = function() return true end}, getmetatable(stub()))
	env.Enum = setmetatable({}, {__index = function(t, k) local s = setmetatable({}, {__index = function(t2, k2) local n = #k2 rawset(t2, k2, n) return n end}) rawset(t, k, s) return s end})
	env.Color = function(...) return {...} end
	env.Log = {Write = function() end}
	env.Menu, env.Render = stub(), stub()
	env.Modifier, env.Particle, env.Abilities, env.Trees, env.GridNav, env.World = stub(), stub(), stub(), stub(), stub(), stub()
	env.Config = {ReadString = function(_, _, d) return d end, ReadInt = function(_, _, d) return d end, WriteString = function() end, WriteInt = function() end}
	setmetatable(env, {__index = _G})
	local req = assert(load(chunk, "bundle", "t", env))()
	B.H, B.D, B.shared = req("assets.dc_hazard"), req("assets.dc_dodger"), req("assets.dc_shared")
	B.hero = B.unit({name = "npc_dota_hero_axe", idx = 1, x = 0, y = 0, team = 2, hero = true})
	T.hero = B.hero
	B.H.tick(B.hero)
	function B.step(dt) T.now = T.now + (dt or 0.01) B.H.tick(B.hero) end
	function B.rows(pred)
		local out = {}
		for _, h in ipairs(B.H.active_list()) do if pred(h) then out[#out + 1] = h end end
		return out
	end
	return B
end

check("a cushion attached to the whoopie clown after it was created is not a hazard", function()
	local B = boot()
	local clown = B.unit({name = "npc_dota_dark_carnival_whoopie_clown", idx = 9, x = 100, y = 0, team = 3})
	local other = B.unit({name = "npc_dota_thinker", idx = 10, x = 100, y = 0, team = 3})
	local function attach(index, ent)
		B.H.on_particle_create({index = index, fullName = "particles/units/heroes/hero_ringmaster/ringmaster_innate_whoopee_cushion.vpcf"})
		B.step()
		B.H.on_particle_update_ent({index = index, controlPoint = 0, entity = ent})
		B.step()
		return #B.rows(yes)
	end
	assert(attach(71, clown) == 0, "the clown's own cushion stayed a hazard")
	assert(attach(72, other) == 1, "negative: a cushion on the ground was dropped")
end)

check("an infest that is only ready does not count as an infest about to burst", function()
	local B = boot()
	B.shared.boss_active_name = "npc_dota_life_stealer_automaton"
	local boss = B.unit({name = "npc_dota_life_stealer_automaton", idx = 21, x = 300, y = 0, team = 3})
	B.env.NPC.GetModifiers = function(e) return e == boss and {"m"} or {} end
	local function bursts(name)
		B.env.Modifier.GetName = function() return name end
		for _ = 1, 60 do B.step(0.05) end
		return #B.rows(function(h) return h.id == "infest:21" end)
	end
	local base = "modifier_dark_carnival_life_stealer_automaton_infest"
	assert(bursts(base) == 1, "negative: the real infest is not a hazard")
	for _, tail in ipairs({"_ready", "_cooldown", "_immunity", "_counter", "_intrinsic"}) do
		assert(bursts(base .. tail) == 0, tail .. " was read as a burst")
	end
	assert(bursts(base .. "_ally") == 1, "negative: the infest on an ally is not a hazard")
end)

check("the hit list of a report starts over when the game clock does", function()
	local B = boot()
	local source = B.unit({name = "npc_x", idx = 5, x = 1, y = 1, team = 3})
	local function hit(at)
		B.T.now = at
		B.H.tick(B.hero)
		B.H.on_entity_hurt({target = B.hero, source = source, ability = {name = "frog_emerge"}, damage = 100})
		return #B.shared.hazard_hits
	end
	assert(hit(900) == 1 and hit(901) == 2, "negative: two hits of one game are not kept")
	B.H.reset()
	assert(#B.shared.hazard_hits == 2, "negative: the list was gone before the report after the game")
	assert(hit(50) == 1 and B.shared.hazard_hits[1].time == 50, "hits of the previous game stayed in the list")
end)

local function umbrella(on)
	local clock, sets, cfg = 100, {}, {}
	local switch = {on = on}
	function switch:Get() return self.on end
	function switch:Set(v) sets[#sets + 1] = v self.on = v return true end
	local U = {switch = switch, sets = sets, fail = false, own = {}}
	local run, ext, shared = {}, {umb_next_poll = 0, cb_dodger_next = 0}, {dodger_custom = yes}
	local quiet = {ForceLocalization = noop, Visible = noop, SetCallback = noop}
	local env = {
		run = run, ext = ext, shared = shared, selfplay = {}, side = {retry_globe = noop, globe = {}}, sready = {}, PILOT = {},
		ui = {umb_status = quiet, umb_back = quiet}, language_code = "en", ORDER = {}, log = noop, Log = {Write = noop},
		Menu = {Find = function(...)
			return table.concat({...}, "|") == "Miscellaneous|Other|Dark Carnival|Main|Dodger|Enable Dodger" and switch or nil
		end},
		Config = {ReadInt = function(a, b, d) return cfg[a .. b] or d end, WriteInt = function(a, b, v) cfg[a .. b] = v return true end},
		os = setmetatable({clock = function() return clock end}, {__index = os}),
	}
	fragment("function ext.probe_umbrella()", "function ext.dodge_step(t, issued)", env)
	ext.clear_dodge = noop
	env.selfplay_on_update_body = function()
		ext.chg_dodger(true)
		U.own[#U.own + 1] = shared.umbrella_hold()
		if U.fail then error("synthetic") end
	end
	fragment("function selfplay.OnUpdate()", "function selfplay.OnPrepareUnitOrders(data)", env)
	function U.ticks(n, fail)
		U.fail = fail
		for _ = 1, n do clock = clock + 1 / 30 pcall(env.selfplay.OnUpdate) end
	end
	return U
end

check("a script error on every tick hands Umbrella's dodger back once instead of switching it to and fro", function()
	local u = umbrella(true)
	u.ticks(60, false)
	assert(#u.sets == 1 and u.switch.on == false and u.own[#u.own], "negative: a healthy bot does not hold the switch")
	u.ticks(300, true)
	assert(#u.sets == 2, #u.sets - 1 .. " switch changes during 10 s of errors")
	assert(u.switch.on == true and u.own[#u.own] == false, "both dodgers move the hero while the bot fails")
	u.ticks(45, false)
	assert(#u.sets == 3 and u.switch.on == false and u.own[#u.own], "the bot did not take the switch back after the errors")
end)

check("one script error does not take the hero away from the bot's own dodger", function()
	local u = umbrella(true)
	u.ticks(30, false)
	u.ticks(1, true)
	u.ticks(60, false)
	assert(#u.sets == 1 and u.switch.on == false and u.own[#u.own], "one error moved the switch")
end)

check("with Umbrella's dodger off by choice the own dodger keeps working through errors", function()
	local u = umbrella(false)
	u.ticks(90, true)
	assert(#u.sets == 0 and u.switch.on == false, "the switch was turned on for the player")
	assert(u.own[#u.own] == true, "nobody dodges")
end)

check("the own dodger keeps running when it takes over right after a player's click", function()
	local t, resets = 0, 0
	local dd = {running = false}
	function dd.reset() dd.running = false resets = resets + 1 end
	local shared, run = {}, {_dodger = dd}
	local ext = {custom = yes, charging = no}
	local env = setmetatable({shared = shared, run = run, ext = ext, alive = true, globe = false, hero = "h", combo_held = no,
		now = function() return t end}, {__index = _G})
	fragment("function ext.dodge_step(t, issued)", "function ext.on_order(src, data)", env)
	local gate = assert(load("local t = ...\n" .. cut("\text.custom_live = ext.custom() and alive", "\tif ext.custom_live and not run.minigame and not GameRules"), "gate", "t", env))
	local function ticks(from, n)
		local live = 0
		for i = 0, n - 1 do
			t = from + i / 30
			gate(t)
			if ext.custom_live then
				live, dd.running, run._was_dc_dodge = live + 1, true, true
				ext.dodge_step(t, true)
			end
		end
		return live
	end
	ext.reason, shared.dodge_until = "manual", 10.55
	assert(ticks(10.2, 6) == 0, "negative: the dodger ran while the player steers")
	resets = 0
	assert(ticks(10.56, 6) == 6 and resets == 0, "the dodger was switched off in the middle of its own dodge")
end)

check("dodging without autoplay releases a finisher shot the bot itself is holding", function()
	local D, hb, stops, freed = {}, {}, 0, 0
	local aiming = true
	hb.valid_ab = function(a) return a ~= nil end
	hb.hoodwink_release = function() freed = freed + 1 hb.hw.shot = nil return true end
	local env = {
		run = {_dodger = D}, ext = {chg_dodger = noop}, shared = {}, fight = {}, hb = hb, D = D, HAZ = {}, log = noop,
		hw_fn = {skill = function() return "release" end}, combo_held = no, in_mode = yes,
		hud_panel = function() return {HasClass = no, GetClassList = function() return {"combat_3_frogs"} end} end,
		ui = {manual_saves = {Get = no}}, STATS = {read_difficulty = function() return 3 end},
		GameRules = {GetGameState = function() return 5 end}, Heroes = {GetLocal = function() return "hero" end},
		Vector = vec, Entity = {IsAlive = yes, GetAbsOrigin = function() return vec(0, 0) end},
		NPC = {GetAttackRange = function() return 600 end, GetAttackRangeBonus = function() return 0 end, HasModifier = no, IsStunned = no},
		Ability = {IsHidden = no, IsInAbilityPhase = function() return aiming end}, Players = {GetLocal = function() return "player" end},
		Player = {PrepareUnitOrders = function() stops = stops + 1 return true end},
		Enum = {GameState = {}, UnitOrder = {}, PlayerOrderIssuer = {}},
	}
	fragment("function fight.hw_evade(hero, t, tag)", "function fight.hw_charge(", env)
	fragment("\tlocal function current_aim(hero, t, tag)", "\tfunction fight.sniper_recheck(", env)
	local step = fragment("local function issue_dodge_move(", "\tlocal player = Players and Players.GetLocal", env,
		"\n\treturn 'step'\nend\nreturn issue_dodge_move")
	local moves = {}
	function D.tick(hero, ctx) moves[#moves + 1] = step(hero, vec(200, 0), 0, 0, "test", false, {gt = 10}, nil, nil, ctx) end
	fragment("function ext.release_manual()", "function plates.cm_cycle(hero, t)", env)
	local function dodge() env.ext.manual_dodge() return moves[#moves] end
	assert(dodge() == "step", "negative: no shot, yet no step")
	hb.hw = {hero = "hero", shot = {tag = "player", at = 9, start = 9, expires = 14}}
	assert(dodge() == "step" and freed == 0, "negative: a shot that is not the finisher's was released")
	hb.hw.shot.tag = "dc_sniper"
	assert(dodge() == true and freed == 1, "the hero was told to walk while the Sharpshooter was still held")
	assert(dodge() == "step", "no step after the release")
	hb.sniper_aim = {hero = "hero", ability = "assassinate", tag = "dc_sniper", at = 9, end_at = 14}
	assert(dodge() == true and stops == 1, "the aimed Assassinate was not stopped")
end)

local function live_bundle()
	local w = assert(io.open("tests/whole_bundle.lua", "rb"))
	local base, cuts = w:read("a"):gsub('\ncheck%("every callback runs in the camp.*$', "\n")
	w:close()
	assert(cuts == 1, "tests/whole_bundle.lua no longer has the checks this file cuts off")
	assert(load(base))()
	local W = whole_world({})
	W.widgets["Miscellaneous|Other|Dark Carnival|Autoplay|Self-Play|Enable"].value = true
	W.tick(10)
	local want = {run = "next_order", spot = "hold_in_range", selfplay = "OnGameEnd", plates = "path_ok", shared = "learn_wall"}
	local seen, found = {}, {W = W}
	local function walk(fn)
		if seen[fn] then return end
		seen[fn] = true
		for i = 1, 255 do
			local name, v = debug.getupvalue(fn, i)
			if not name then return end
			if type(v) == "function" then walk(v)
			elseif type(v) == "table" then
				if want[name] and v[want[name]] ~= nil then found[name] = found[name] or v end
				if not seen[v] then
					seen[v] = true
					for _, x in next, v do if type(x) == "function" then walk(x) end end
				end
			end
		end
	end
	for _, fn in pairs(W.suite) do if type(fn) == "function" then walk(fn) end end
	for name in pairs(want) do assert(found[name], name .. " is not reachable from the callbacks") end
	return found
end

local bundle

check("retry times of one game do not hold the hero back in the next", function()
	bundle = live_bundle()
	local run = bundle.run
	local keys = {"boss_stop_at", "light_stop_at", "ring_stop", "phase_retry_at", "last_orbit_t", "last_cast_t", "curtain_hold_t", "greedy_until"}
	for _, k in ipairs(keys) do run[k] = 5000 end
	bundle.selfplay.OnGameEnd()
	local left = {}
	for _, k in ipairs(keys) do if (run[k] or 0) > 0 then left[#left + 1] = k end end
	assert(#left == 0, "left from the last game: " .. table.concat(left, ", "))
	local env = bundle.W.env
	env.NPC.IsRunning, env.NPC.IsAttacking = yes, no
	bundle.spot.hold_in_range(env.Heroes.GetLocal(), 20, false)
	assert(run.boss_stop_at and run.boss_stop_at < 21, "the first stop in range of the new game was not sent")
end)

check("a new rope room forgets when the last step onto the rope was", function()
	local rope = {mount_step_t = 5000, fwd_next = 5000}
	fragment("\t\tif run.rope_fresh then\n", "\t\tlocal jump_ab = NPC.GetAbility(hero, \"dark_carnival_tight_rope_jump\")",
		{run = {rope_fresh = true}, rope = rope, plates = {clear_nav_cache = noop}})
	assert((rope.mount_step_t or 0) == 0 and (rope.fwd_next or 0) == 0, "the step times of the last room stayed")
end)

check("walls forgotten at the airlock barrier no longer block routes", function()
	local run, plates, env = bundle.run, bundle.plates, bundle.W.env
	local hero = env.Heroes.GetLocal()
	local a = env.Entity.GetAbsOrigin(hero)
	local b = env.Vector(a.x + 700, a.y, a.z)
	local blocked = {}
	for x = 300, 420, 32 do for y = -3000, 3000, 32 do blocked[#blocked + 1] = {a.x + x, a.y + y} end end
	run.wall_cells, run.path_ok_cache, run.task = nil, nil, nil
	assert(plates.path_ok(a, b), "negative: the way is closed without walls")
	for _, p in ipairs(blocked) do bundle.shared.learn_wall(p[1], p[2], 30) end
	assert(not plates.path_ok(a, b), "negative: the learned walls do not close the way")
	local peers, done = plates.ally_info, plates.backstage_interior_done
	plates.backstage_interior_done = no
	plates.ally_info = function() return {{pos = env.Vector(a.x + 900, a.y, a.z)}} end
	local moved = plates.step_to_barrier(hero, a)
	local version = run.wall_version
	local again = plates.step_to_barrier(hero, a)
	plates.ally_info, plates.backstage_interior_done = peers, done
	assert(moved == false and again == false and run.wall_cells == nil, "negative: the walls were not forgotten")
	assert(plates.path_ok(a, b), "the route stayed closed by walls that are gone")
	assert(run.wall_version == version, "routes are thrown away on every tick at the barrier")
end)

check("the tree map is read from the game once per frame", function()
	local frame, clock, reads, trees = 1, 10, 0, {}
	local run, plates = {}, {}
	fragment("function plates.refresh_trees()", "function plates.grid_ok(x, y, z)", {
		run = run, plates = plates, GRID = 64, now = function() reads = reads + 1 return clock end,
		cell_of = function(v) return math.floor(v / 64) end, grid_key = function(x, y) return x * 4096 + y end,
		GlobalVars = {GetFrameCount = function() return frame end}, Heroes = {GetLocal = function() return "hero" end},
		TempTrees = {GetAll = function() return trees end, Count = function() return #trees end},
		Entity = {IsEntity = yes, GetAbsOrigin = function(e) return e == "hero" and vec(0, 0) or e end},
	})
	assert(not plates.tree_blocked_pt(300, 0), "negative: a tree out of nowhere")
	local first = reads
	for _ = 1, 50 do plates.tree_blocked_pt(300, 0) end
	assert(reads == first, reads - first .. " more clock reads in the same frame")
	trees[1], frame, clock = vec(300, 0), 2, 10.03
	assert(plates.tree_blocked_pt(300, 0), "negative: a new tree is not seen on the next frame")
	trees, frame, clock = {}, 3, 10.06
	assert(not plates.tree_blocked_pt(300, 0), "negative: a cut tree still blocks on the next frame")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("rf ctrl OK")
