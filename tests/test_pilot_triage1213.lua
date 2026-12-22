local path = assert(arg[1], "usage: lua test_pilot_triage1213.lua <carnival_pilot.lua>")
local f = assert(io.open(path, "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(a, b)
	local i = assert(src:find(a, 1, true), a)
	local j = assert(src:find(b, i + #a, true), b)
	return src:sub(i, j - 1)
end
local function run_chunk(code, env)
	setmetatable(env, {__index = _G})
	return assert(load(code, "chunk", "t", env))()
end
local passed = 0
local function ok(cond, msg)
	assert(cond, msg)
	passed = passed + 1
end

do
	local orders = {}
	local env = {run = {}, now = function() return 10 end, ORDER = {DOTA_UNIT_ORDER_ATTACK_TARGET = 4},
		order = function(_, n) orders[#orders + 1] = n return true end, Entity = {GetAbsOrigin = function() return 0 end},
		Entities = {Contains = function() return true end}, Heroes = {GetLocal = function() return "H" end},
		NPC = {IsRunning = function() return true end, IsAttacking = function() return false end}}
	local attack = run_chunk(cut("local function attack(npc)", "\nlocal function objective_walk(") .. "\nreturn attack", env)
	env.run.last_move = {attack_target = "X"}
	attack("X")
	ok(#orders == 1, "attack: empty deadline must order")
	attack("X")
	ok(#orders == 1, "attack: live deadline must not reorder")
	env.run.last_move.until_t = 9
	attack("X")
	ok(#orders == 2, "attack: expired deadline must order")
end

do
	local orders, st = {}, {attacking = false, running = false}
	local env = {run = {}, now = function() return 10 end, ORDER = {DOTA_UNIT_ORDER_ATTACK_TARGET = 4},
		order = function(_, n) orders[#orders + 1] = n return true end, Entity = {GetAbsOrigin = function() return 0 end},
		NPC = {IsAttacking = function() return st.attacking end, IsRunning = function() return st.running end}}
	local blk = cut("\tif not largo_in_song and focus and not on_the_move and not no_attack then\n", "\t\treturn true\n")
	local step = run_chunk("return function(focus)\nlocal largo_in_song, on_the_move, no_attack = false, false, false\n" .. blk .. "\t\treturn true\n\tend\nreturn false\nend", env)
	local foc = {npc = "X"}
	env.run.last_move = {attack_target = "X"}
	st.running = true
	step(foc)
	ok(#orders == 1, "fight_step: record without deadline must order even while running")
	step(foc)
	ok(#orders == 1, "fight_step: live deadline must not reorder")
	env.run.last_move.until_t = 9
	step(foc)
	ok(#orders == 1, "fight_step: expired deadline while busy keeps current action")
	st.running = false
	step(foc)
	ok(#orders == 2, "fight_step: expired deadline while idle must order")
	env.run.last_move = nil
	step(foc)
	ok(#orders == 3, "fight_step: no record must order")
end

local sock_code = cut("function B.check_socket_moves(t)\n", "\nfunction B.place_socket(")
local function sock_case(st)
	st.alive = st.alive or {}
	st.inv = st.inv or {}
	st.pruned = 0
	local env = {}
	env.B = {socket_move = st.move, filled_socks = nil,
		live_affix = function() return st.affix end,
		prune_socket_queue = function(h, _, a) st.pruned = st.pruned + 1 assert(h or a, "prune without hero and affix") end,
		same_augment = function(a, b) return a ~= nil and b ~= nil and a.tag ~= nil and a.tag == b.tag end,
		schedule_close_grid = function() end}
	env.buyer = {socket = st.move.job}
	env.selfplay_on = function() return false end
	env.Heroes = {GetLocal = function() return "hero" end}
	env.Entities = {Contains = function(e) return e ~= nil and st.alive[e] == true end}
	env.Entity = {GetOwner = function() return st.owner end, GetIndex = function() return 7 end}
	env.NPC = {GetItemByIndex = function(_, slot) return st.inv[slot] end}
	env.Ability = {GetName = function(e) assert(st.alive[e], "GetName on missing entity") return "item_x" end}
	env.read_grid = function() return st.grid end
	env.grid_open = function() return false end
	env.Log = {Write = function(s) st.log = s end}
	env.os = {clock = function() return 0 end}
	run_chunk(sock_code, env)
	st.B = env.B
	return env.B
end
local function mv() return {idx = 5, affix = "A", name = "n", item = "I", index = 2, until_t = 5, job = {}, inv = true} end
local function grid(empty, tag) return {cells = {{slot = 0, sockets = {{index = 2, empty = empty, tag = tag}}}}} end

do
	local st = {move = mv(), affix = "A", alive = {A = true}, inv = {[1] = "A"}, grid = grid(false)}
	local B = sock_case(st)
	B.check_socket_moves(0.3)
	ok(B.socket_move == nil and B.filled_socks == nil, "socket: lost item finishes without cache")
	ok(st.log:find("item lost", 1, true) and not B.loose_fail and st.pruned == 0, "socket: lost item logs, no penalty, no prune")
	ok(math.abs(B.socket_retry_at - 1.05) < 1e-9, "socket: lost item retries quickly")
end

do
	local st = {move = mv(), affix = nil, alive = {I = true}, inv = {[0] = "I"}, grid = grid(true)}
	local B = sock_case(st)
	B.check_socket_moves(1)
	ok(B.socket_move ~= nil, "socket: vanished affix with empty socket waits")
	B.socket_check_at = 0
	B.check_socket_moves(5.1)
	ok(B.socket_move == nil and B.filled_socks == nil, "socket: vanished affix, empty socket, no cache")
	ok(st.log:find("unconfirmed", 1, true) and st.log:find("left", 1, true) and st.pruned == 1 and not B.loose_fail, "socket: vanished affix reported as left")
end

do
	local st = {move = mv(), affix = "A", owner = "hero", alive = {I = true, A = true}, inv = {[0] = "I", [1] = "A"}, grid = grid(false)}
	local B = sock_case(st)
	B.check_socket_moves(1)
	ok(B.socket_move ~= nil, "socket: occupied by another while scroll in bag waits")
	B.socket_check_at = 0
	B.check_socket_moves(5.2)
	ok(B.socket_move == nil and B.filled_socks == nil and st.pruned == 0, "socket: occupied by another, no cache, no prune")
	ok(B.loose_fail and B.loose_fail[5] and st.log:find("deferred", 1, true), "socket: occupied by another deferred with penalty")
end

do
	local st = {move = mv(), affix = nil, alive = {I = true}, inv = {[0] = "I"}, grid = grid(true)}
	local B = sock_case(st)
	B.check_socket_moves(1)
	ok(B.socket_move ~= nil, "socket: ui delay waits")
	st.grid = grid(false)
	B.socket_check_at = 0
	B.check_socket_moves(1.5)
	ok(B.socket_move == nil and B.filled_socks and B.filled_socks["7:2"], "socket: ui delay then filled caches")
	ok(st.log:find("confirmed", 1, true) and st.pruned == 1, "socket: ui delay then confirmed and pruned")
end

do
	local st = {move = mv(), affix = "A", owner = "I", alive = {I = true, A = true}, inv = {[0] = "I"}, grid = grid(false)}
	local B = sock_case(st)
	B.check_socket_moves(0.3)
	ok(B.socket_move == nil and B.filled_socks and st.log:find("confirmed", 1, true), "socket: real success confirmed")
end

do
	local m = mv()
	m.idx, m.affix, m.aug = nil, nil, {tag = "q"}
	local st = {move = m, alive = {I = true}, inv = {[0] = "I"}, grid = grid(false, "z")}
	local B = sock_case(st)
	B.check_socket_moves(1)
	ok(B.socket_move ~= nil, "socket ui path: other augment does not land")
	st.grid = grid(false, "q")
	B.socket_check_at = 0
	B.check_socket_moves(1.5)
	ok(B.socket_move == nil and B.filled_socks, "socket ui path: matching augment lands")
end

do
    local function no() return false end
    local function yes() return true end
    local function vec(x, y, z)
        return setmetatable({x=x,y=y,z=z,Length2D=function() return math.sqrt(x*x+y*y) end},
            {__sub=function(a,b) return vec(a.x-b.x,a.y-b.y,0) end})
    end
    local sent, accept = {}, true
    local env = {plates={grid_ok=yes, breakout_lane=function() return 1 end, breakout_safe=yes},
        shared={}, run={encounter="room", path={}, last_move={}}, Enum={ModifierState={}}, Vector=vec,
        NPC={IsStunned=no,IsChannellingAbility=no,IsRunning=no,HasModifier=no,GetHullRadius=function() return 24 end},
        ui={items={Get=no}}, ORDER={DOTA_UNIT_ORDER_MOVE_TO_POSITION=1}, set_task=function() end,
        order=function(kind,_,dest) assert(kind==1) sent[#sent+1]=dest return accept end,
        fight={dist=function(x,y,a,b) return math.sqrt((x-a)^2+(y-b)^2) end}}
    env.ext = {}
    run_chunk(cut("function ext.same_walk(", "local function order(kind,") ..
        cut("function plates.breakout_step(", "function plates.make_gap(") ..
        cut("function plates.combat_move_active(", "function plates.defend_exit("),env)
    local run, p = env.run, env.plates
    local pos, goal, near = vec(0,0,0), vec(800,0,0), {{x=10,y=10},{x=50,y=50}}
    local function step(t, at) return p.exit_unjam(1, at or pos, near, goal, t) end
    ok(not step(0) and not step(.39) and #sent==0, "exit waits for jam")
    ok(step(.4) and #sent==1 and sent[1].x==275 and sent[1].y==0, "breakout follows goal")
    ok(run.body_jam and run.breakout and not run.last_move and not run.path, "breakout forgets old path")
    local moved, pinned = p.breakout_step(1,pos,near,.74,goal,2)
    ok(not moved and pinned and #sent==1,"cannot push through pinned body")
    run.encounter="next"
    ok(not step(.9) and not step(1.6) and not step(2.1,vec(63,0,0)), "room, gap, progress restart watch")
    env.shared.dc_dodger_pending=true
    ok(not step(2.6,vec(63,0,0)) and #sent==1, "yield keeps priority")
    env.shared.dc_dodger_pending=nil
    accept=false
    ok(not step(2.7,vec(63,0,0)) and #sent==2 and not run.breakout, "rejected order does not start breakout")
    local last={attack=false,pos=goal,sent_t=0,until_t=1}
    ok(p.combat_move_active(1,last,goal,.23) and not p.combat_move_active(1,last,goal,.24), "move grace period")
    last.stamped,last.room=true,"next"
    env.shared.dodge_until=.1
    ok(not p.combat_move_active(1,last,goal,.15), "stale move after dodge")
end

do
	local clock, state, looked = 0, 5, 0
	local env = {Heroes = {GetLocal = function() return 1 end}, Entities = {Contains = function() return true end},
        Entity = {IsAlive = function() return true end}, history = {}, current = {result = "active"}, next_result = nil, post_seen = nil,
		os = {clock = function() return clock end},
		Engine = {IsInGame = function() return true end, GetLevelNameShort = function() return "camp" end},
		GameRules = {GetGameState = function() return state end},
		Enum = {GameState = {DOTA_GAMERULES_STATE_POST_GAME = 6}},
		shared = {}, Log = {Write = function() end}, refresh = function() end,
		engine_outcome = function() looked = looked + 1 return "win", "lobby" end,
		post_result = function() return nil end}
	env.checkpoint = function() end
	run_chunk(cut("local function resolve(result, src)", "\nlocal function loadout(hero)"), env)
	env.history.OnFrame()
	clock, state = 0.15, 6
	env.history.OnFrame()
	ok(looked == 1 and env.current.result == "win", "history: first post_game frame within 0.15s looks up result")
	ok(env.current.post_seen == true, "history: post_game noted")
	local commits = 0
	env.finish = function(reason)
		commits = commits + 1
		env.saved = env.current.result == "active" and reason or env.current.result
		env.current, env.deadline, env.next_result, env.post_seen, env.loss_source = nil, nil, nil, nil, nil
	end
	env.current, env.deadline, env.next_result = {result="active"}, 12, 1
	env.current.loss_source = "panel"
	env.post_result = function(late) if late then return "win" end end
	clock = 3
	env.history.OnFrame()
	env.history.OnFrame()
	ok(commits == 1 and env.saved == "win", "late victory wins once")
	env.deadline, env.next_result = 12, 1
	env.current, env.loss_source, clock = {result="active",post_dead=true}, nil, 13
	env.history.OnFrame()
	ok(env.saved == "unknown", "death alone cannot decide outcome")
    env.deadline, env.next_result = 12, 1
    env.current = {result="active",post_dead=true,post_seen=true}
    env.history.OnFrame()
    ok(env.saved == "loss", "death and postgame confirm loss")
end

do
    local env = {PILOT={},shared={dodge_until=1}}
    run_chunk(cut("function PILOT.yielding(t)", "function spot.boss_orbit_spot"),env)
    ok(env.PILOT.yielding(.99) and not env.PILOT.yielding(1), "dodge expiry")
    env.shared.cog_until=2
    ok(env.PILOT.yielding(1.9) and not env.PILOT.yielding(2), "Cogliacci expiry")
end

print("triage1213 checks passed: " .. passed)
