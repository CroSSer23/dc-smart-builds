local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(first, last)
	local i = assert(src:find(first, 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return src:sub(i, j - 1)
end
local function fragment(first, last, env, tail, head)
	return assert(load((head or "") .. cut(first, last) .. (tail or ""), "r60", "t", setmetatable(env, {__index = _G})))()
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local function zero() return 0 end
local function d2(ax, ay, bx, by) return math.sqrt((ax - bx) ^ 2 + (ay - by) ^ 2) end
local V = {}
V.__index = V
local function vec(x, y, z) return setmetatable({x = x, y = y, z = z or 0}, V) end
V.__sub = function(a, b) return vec(a.x - b.x, a.y - b.y, (a.z or 0) - (b.z or 0)) end
V.__add = function(a, b) return vec(a.x + b.x, a.y + b.y, (a.z or 0) + (b.z or 0)) end
V.__mul = function(a, b) return vec(a.x * b, a.y * b, (a.z or 0) * b) end
function V:Length2D() return math.sqrt(self.x * self.x + self.y * self.y) end

local MOVE, AMOVE, ATTACK, HOLD = 1, 2, 3, 4
local function orders_env()
	local w = {t = 10, sent = {}, hero = vec(0, 0), running = true, attacking = false, act = "allow", dead = {}, hp = {}, at = {}, name = {}, bosses = {}, accept = true}
	local env = {
		now = function() return w.t end, Vector = vec, TAG = "bot", ISSUER = 0, log = no, spell_user_enabled = yes, clear_line = yes,
		hero_and_player = function() return "H", "P" end, set_task = function(a, b) w.env.run.task, w.env.run.why = a, b end,
		run = {task = "fight", encounter = "combat_7_broodmother", _dodger = {filter_order = function(_, kind, target)
			w.asked = (w.asked or 0) + 1
			if type(w.act) == "function" then return w.act(kind, target) end
			return w.act, w.dest
		end}},
		shared = {dc_dodger_native_active = true, dodge_until = 0}, spot = {},
		ui = {ported_extra = {Get = yes}},
		ext = {mode = function() return 2 end, custom = yes, block_orders = {}, swing_note = function() end},
		fight = {largo_active = function() return w.song == true end, transforming = function(u) return w.changing == u end, kk_ship_pending = no, dist = d2,
			cast_tide = no, spear_order = no},
		Enum = {ModifierState = {}},
		ORDER = {DOTA_UNIT_ORDER_MOVE_TO_POSITION = MOVE, DOTA_UNIT_ORDER_ATTACK_MOVE = AMOVE, DOTA_UNIT_ORDER_ATTACK_TARGET = ATTACK, DOTA_UNIT_ORDER_HOLD_POSITION = HOLD},
		Heroes = {GetLocal = function() return "H" end}, Entities = {Contains = yes},
		Entity = {IsEntity = yes, IsAlive = function(u) return not w.dead[u] end, IsDormant = no, GetHealth = function(u) return w.hp[u] or 500 end,
			GetAbsOrigin = function(u) return u == "H" and w.hero or w.at[u] or vec(100, 0) end},
		NPC = {IsRunning = function() return w.running end, IsAttacking = function() return w.attacking end, IsStunned = no,
			GetUnitName = function(u) return w.name[u] or "creep" end, IsBoss = function(u) return w.bosses[u] == true end, GetHullRadius = function() return 24 end,
			GetAttackRange = function() return 500 end, GetAttackRangeBonus = zero},
		attack_point = function() return 0.3 end, face_time = function() return 0.1 end, attack_interval = function() return 1 end,
		Player = {PrepareUnitOrders = function(_, kind, target, pos)
			if w.accept == false then return false end
			w.sent[#w.sent + 1] = {kind = kind, target = target, pos = pos, t = w.t}
			return true
		end},
	}
	w.env = env
	fragment("function ext.attackable(target)", "\nfunction ext.port_clock(", env)
	w.order, w.move = fragment("function ext.remember_walk(", "\nlocal path_length\n", env, "\nreturn order, move_to")
	env.order = w.order
	fragment("function ext.swing_order(", "function ext.tide_swing(", env)
	env.ext.swing_note = function() end
	w.attack = fragment("local function attack(npc)", "\nlocal function objective_walk(", env, "\nreturn attack")
	return w, env
end

check("attack orders are refused on dying and transforming targets and forget the old walk", function()
	local w, env = orders_env()
	w.hp.mob = 0
	env.run.last_move = {attack_target = "mob"}
	assert(not w.order(ATTACK, "mob") and #w.sent == 0 and env.run.last_move == nil, "zero health target attacked")
	w.hp.mob, w.changing = 500, "mob"
	assert(not w.order(ATTACK, "mob") and #w.sent == 0, "transforming target attacked")
	w.changing = nil
	assert(w.order(ATTACK, "mob") == true and w.sent[1].target == "mob", "control: healthy target refused")
end)

check("Largo keeps his song: no attack orders, attack-move becomes a walk", function()
	local w, env = orders_env()
	w.song = true
	env.run.swing, env.run.anim, env.run.last_shot = {}, {}, 9
	assert(not w.order(ATTACK, "mob") and #w.sent == 0 and not (env.run.swing or env.run.anim or env.run.last_shot), "attack during the song")
	assert(w.order(AMOVE, nil, vec(300, 0)) == true and w.sent[1].kind == MOVE, "attack-move during the song")
	w.song = false
	assert(w.order(AMOVE, nil, vec(300, 0)) == true and w.sent[2].kind == AMOVE, "control: attack-move outside the song changed")
end)

check("a fresh detour is not replaced by a point on the same safe segment", function()
	local w, env = orders_env()
	w.act, w.dest = "redirect", vec(300, 0)
	local ok, at, redirected = w.order(MOVE, nil, vec(500, 200))
	assert(ok == true and redirected and at.x == 300 and #w.sent == 1)
	w.t, w.dest = 10.1, vec(330, 5)
	ok, at, redirected = w.order(MOVE, nil, vec(510, 200))
	assert(ok == true and redirected and at.x == 300 and #w.sent == 1, "detour resent along the same segment")
	assert(math.abs(env.run.next_order - 10.145) < 1e-9, "reused detour delay")
	w.dest = vec(0, 330)
	w.order(MOVE, nil, vec(510, 200))
	assert(#w.sent == 2 and w.sent[2].pos.y == 330, "control: a different detour must be sent")
	w.t = 10.5
	w.order(MOVE, nil, vec(510, 200))
	assert(#w.sent == 3, "control: a stale detour must be refreshed")
end)

check("Cogliacci unicycle sidestep holds pursuit orders for its first steps", function()
	local w, env = orders_env()
	env.run.encounter = "combat_15_cogliacci"
	env.run._dodger.last_escape_step = {hero = "H", at = 9.95, label = "cog_unicycle", x = 200, y = 0}
	local ok, _, _, why = w.order(ATTACK, "mob")
	assert(not ok and why == "escape" and #w.sent == 0, "attack cancelled the sidestep")
	assert(env.run.next_order > 10 and env.run.next_order <= 10.04 + 1e-9, "retry delay " .. tostring(env.run.next_order))
	w.t = 10.2
	assert(w.order(ATTACK, "mob") == true, "control: the sidestep never releases")
	w, env = orders_env()
	env.run._dodger.last_escape_step = {hero = "H", at = 9.95, label = "cog_unicycle", x = 200, y = 0}
	assert(w.order(ATTACK, "mob") == true, "control: other rooms wait too")
end)

check("order pacing: attacks 0.03 s, walks 0.06 s, a rejected order forgets the walk", function()
	local w, env = orders_env()
	w.order(ATTACK, "mob")
	assert(math.abs(env.run.next_order - 10.03) < 1e-9, "attack delay " .. tostring(env.run.next_order))
	w.order(MOVE, nil, vec(400, 0))
	assert(math.abs(env.run.next_order - 10.06) < 1e-9, "walk delay " .. tostring(env.run.next_order))
	env.run.last_move, w.accept = {pos = vec(1, 1)}, false
	assert(not w.order(MOVE, nil, vec(0, 400)) and env.run.last_move == nil, "rejected walk still remembered")
end)

check("a hero that has not started running yet does not get the same walk again", function()
	local w, env = orders_env()
	w.running = false
	env.run.task = "approach"
	w.move(vec(600, 0))
	w.t, env.run.task = 10.2, "hunt"
	w.move(vec(610, 0))
	assert(#w.sent == 1, "approach walk resent after 0.2 s")
	w.t = 10.3
	w.move(vec(610, 0))
	assert(#w.sent == 2, "control: a lost walk must be resent")
	w.t, env.run.task = 10.35, "fight"
	w.move(vec(610, 0))
	assert(#w.sent == 3, "control: another task must send its own walk")
end)

check("objective attack is repeated only when it was really lost", function()
	local w, env = orders_env()
	env.run.last_move = {pos = vec(1, 1), attack = false, until_t = 99, sent_t = 10, attack_target = "door"}
	w.attack("door")
	assert(#w.sent == 1, "a walk record counted as an attack")
	w.t = 10.1
	w.attack("door")
	assert(#w.sent == 1, "control: attack repeated at once")
	w.t, w.running = 10.4, false
	w.attack("door")
	assert(#w.sent == 2, "standing hero never repeats the attack")
	w.t, w.attacking = 10.8, true
	w.attack("door")
	assert(#w.sent == 2, "control: attacking hero gets a new order")
end)

check("a blocked attack step hits the closest reachable enemy instead", function()
	local w, env = orders_env()
	w.act = function(_, target) return target == "far" and "block" or "allow" end
	local units = {{npc = "far", x = 450, y = 0}, {npc = "mid", x = 400, y = 0}, {npc = "near", x = 150, y = 0}, {npc = "box", x = 60, y = 0, decoy = true}}
	assert(env.ext.swing_order("H", "far", 10, 0.3, units) == true, "no fallback attack")
	assert(w.sent[#w.sent].kind == ATTACK and w.sent[#w.sent].target == "near" and env.run.swing.target == "near", "wrong fallback")
	w, env = orders_env()
	w.act = "block"
	assert(not env.ext.swing_order("H", "far", 10, 0.3, units) and env.run.swing == nil, "control: everything blocked")
	w, env = orders_env()
	w.act, w.dest = "redirect", vec(0, 200)
	local _, _, redirected = env.ext.swing_order("H", "far", 10, 0.3, units)
	assert(redirected and env.run.swing == nil and w.sent[1].kind == MOVE and #w.sent == 1, "control: a detour must not be cancelled")
end)

check("every swing respects the song and the free dodge window", function()
	local w, env = orders_env()
	env.shared.dc_dodger_pending = {free_window = 0.44}
	assert(not env.ext.swing_order("H", "mob", 10, 0.3) and #w.sent == 0, "swing started inside a short dodge window")
	env.shared.dc_dodger_pending = {free_window = 0.46}
	assert(env.ext.swing_order("H", "mob", 10, 0.3) == true and #w.sent == 1, "control: long window refused")
	w, env = orders_env()
	w.song = true
	assert(not env.ext.swing_order("H", "mob", 10, 0.3) and #w.sent == 0, "swing during the song")
end)

check("a swing that never starts is released after its acknowledgement time", function()
	local w, env = orders_env()
	env.ext.swing_order("H", "mob", 10, 0.3)
	local clock = env.ext.attack_clock
	assert(env.run.last_shot == 10 and env.run.last_move == nil, "shot not recorded")
	assert(clock("H", 10.2, 0, 0, 500, 1) == true, "control: swing dropped too early")
	local held, ready = clock("H", 10.35, 0, 0, 500, 1)
	assert(not held and ready and env.run.swing == nil, "ghost swing blocks the next attack")
	w.t = 11
	env.ext.swing_order("H", "mob", 11, 0.3)
	w.attacking = true
	assert(clock("H", 11.35, 0, 0, 500, 1) == true, "control: confirmed swing dropped")
	w.dead.mob = true
	assert(not clock("H", 11.36, 0, 0, 500, 1), "swing held on a dead target")
	w, env = orders_env()
	w.bosses.boss = true
	env.ext.swing_order("H", "boss", 10, 0.3)
	assert(env.ext.attack_clock("H", 10.4, 0, 0, 500, 1) == true, "boss swing needs the longer acknowledgement")
end)

local function finish_env(o)
	local w, env = orders_env()
	env.spot.point_hazard = function() return o.hazard or 0 end
	env.fight.busy = no
	env.NPC.HasState = no
	env.run.anim = o.anim
	local fn = fragment("\tlocal spa, point = attack_interval(hero), attack_point(hero)\n", "\tlocal left = phase_left()\n", env, "\nreturn 'flow' end",
		"return function(hero, t, hx, hy, hp, range, finish, drain)\n")
	return fn, w, env
end

check("a nearly dead elite is finished by its own swing before any spell or step", function()
	local elite = {npc = "elite", name = "captain", x = 300, y = 0}
	local fn, w, env = finish_env({})
	assert(fn("H", 10, 0, 0, 0.6, 500, elite) == true and w.sent[1] and w.sent[1].target == "elite", "elite not attacked")
	assert(env.run.task == "fight" and env.run.why == "finish_elite" and env.run.swing.target == "elite", "swing not recorded")
	fn, w = finish_env({anim = {t = 9.9, point = 0.3}})
	assert(fn("H", 10, 0, 0, 0.6, 500, elite) == true and #w.sent == 0, "running swing interrupted")
	fn, w = finish_env({hazard = 0.9})
	assert(fn("H", 10, 0, 0, 0.6, 500, elite) == "flow" and #w.sent == 0, "control: attacked inside a hazard")
	fn, w = finish_env({})
	assert(fn("H", 10, 0, 0, 0.3, 500, elite) == "flow" and #w.sent == 0, "control: attacked at low health")
	fn, w = finish_env({})
	assert(fn("H", 10, 0, 0, 0.6, 500, nil) == "flow" and #w.sent == 0, "control: attacked without a finish")
end)

check("a running swing ends the step before boss, ward, rune and spell decisions", function()
	local env = {spot = {point_hazard = zero}, run = {}, shared = {}, NPC = {IsStunned = no}, fight = {busy = no}, plates = {}, t = 10, hp = 1, close_melee = 0}
	local calls = 0
	env.spot.resume_boss = function() calls = calls + 1 return true end
	local fn = fragment("\t\trun.breakout, run.body_jam = nil, nil\n\tend\n", "\tlocal shield = not (drain", env, "\nreturn 'flow' end",
		"return function(pending_attack, ready)\nif false then\n")
	assert(fn(true, true) == true and calls == 0, "running swing was interrupted")
	assert(fn(false, true) == true and calls == 1, "control: resume attack lost")
end)

local EMPTY = {lc_arena = true, wr_released = true, arena = true, arena_check = true, foreign_t = true, satanic_t = true, last_cmd = true, lc_duel = true, best = true, boss = true}
local function stub(t)
	return setmetatable(t or {}, {__index = function(s, k) if EMPTY[k] then return nil end local fn = function() end rawset(s, k, fn) return fn end})
end
local STEP_FROM = src:find("function plates.tethered(hero)", 1, true) and "function plates.tethered(hero)" or "local function combat_step("
local function step_env(o)
	local w, env = orders_env()
	w.running = o.running == true
	w.casts, w.queue = {}, {}
	local name = o.hero or "sniper"
	local ranged = o.ranged ~= false
	w.name.H, w.act = "npc_dota_hero_" .. name, "allow"
	w.mods, w.states = o.mods or {}, o.states or {}
	local hp = o.hp or 0.9
	w.hp.H = 2000 * hp
	local function has(set) return function(u, k) return u == "H" and set[k] == true or type(set[u]) == "table" and set[u][k] == true end end
	for k, v in pairs({HasModifier = has(w.mods), HasState = has(w.states), IsRanged = function() return ranged end, GetCurrentLevel = function() return 15 end,
		GetMinDamage = function() return 100 end, GetBonusDamage = zero, GetMoveSpeed = function() return 300 end, IsVisible = yes, GetMana = function() return 500 end,
		GetItem = function(_, n) return o.items and o.items[n] or nil end, GetAbility = function(_, n) return o.abilities and o.abilities[n] or nil end,
		GetModifiers = function() local l = {} for k in pairs(w.mods) do l[#l + 1] = k end return l end,
		GetAttackRange = function(u) return u == "H" and (ranged and 600 or 150) or 150 end}) do env.NPC[k] = v end
	for k, v in pairs({GetMaxHealth = function(u) return u == "H" and 2000 or 1000 end, IsSameTeam = no}) do env.Entity[k] = v end
	for _, k in ipairs({"NPC", "Entity", "fight", "spot", "ext", "ui"}) do stub(env[k]) end
	env.plates, env.PILOT, env.TEAM, env.STATS = stub(), stub(), stub(), stub()
	env.Entities, env.GridNav = {Contains = yes}, {IsTraversable = yes}
	env.Modifier = {GetName = function(m) return m end}
	env.Ability = stub({GetLevel = function() return 1 end, GetCooldown = zero, IsCastable = yes})
	local states = {}
	for _, k in ipairs({"ROOTED", "TETHERED", "DISARMED", "INVULNERABLE", "ATTACK_IMMUNE", "MUTED"}) do states["MODIFIER_STATE_" .. k] = k end
	env.Enum = {ModifierState = states}
	env.RING = {cos = {}, sin = {}}
	for i = 1, 16 do env.RING.cos[i], env.RING.sin[i] = math.cos(i * math.pi / 8), math.sin(i * math.pi / 8) end
	env.HERO_PLAN, env.PLATE = {[name] = {attacker = true}}, "plate"
	env.DC_COMBAT = {careful = function() return o.careful == true end}
	env.hero_key = function() return name end
	env.hp_frac = function() return hp end
	env.wants = function(k) return o.wants == k end
	env.phase_left = function() return o.left end
	env.run.encounter = o.room or "combat_7_broodmother"
	env.run.on, env.run._dodger = true, nil
	for k, v in pairs(o.run or {}) do env.run[k] = v end
	env.run.jl = no
	env.shared.dc_dodger_native_active = o.native == true
	env.shared.danger_at = function() return o.danger or 0 end
	env.walkable = function() return o.walk ~= false end
	env.clear_line = function(a, b) return not (o.wall and o.wall(b.x, b.y)) end
	for _, k in ipairs({"lane_cost", "stuck_cost", "closed_cost", "spot_cost"}) do env[k] = zero end
	env.size_up, env.ally_anchor, env.learn_wall_cell = no, function() end, no
	env.hero_restricted, env.stalled, env.boss_dump, env.backstage_open = no, no, no, no
	env.best_spot = function() return 300, 0, 5, 0, 300, 0 end
	env.walk_to = function(p) w.queue[#w.queue + 1] = {"walk", p.x, p.y} end
	env.nearest_pickup = function() return o.drop, o.drop and {pos = vec(200, 0)} end
	env.sustain, env.move_to = no, w.move
	env.fight_step = function(_, _, _, _, opts) w.casts[#w.casts + 1] = opts return o.cast == true end
	env.attack_point = function() return 0.3 end
	env.exit_spot = function() end
	env.target_in_range = function(_, units, hx, hy, range)
		local best
		for _, u in ipairs(units) do
			if not u.decoy and d2(hx, hy, u.x, u.y) <= range + (u.hull or 24) and (not best or (u.prio_destroy or 0) > (best.prio_destroy or 0)) then best = u end
		end
		return best
	end
	for k, v in pairs({brawl = false, busy = no, elite = function(u) return u.elite == true end, can_strike = function(_, u) return u.near ~= false end, hittable = yes, volley_target = yes, largo_active = no, lc_duel_live = no,
		combat_health = function(_, v) return v end, room_boss = no, aw_hold = no, aw_shot = yes, aw_rune_spawn_t = false, heroes = function() return {} end, has_relic = no,
		boss_available = yes, spire_blocked = no, bex_mass_active = no, troll_trance = function() return o.trance == true end, context = function() return {} end,
		nearest = function(x, y, list) local b for _, u in ipairs(list) do if not b or d2(x, y, u.x, u.y) < d2(x, y, b.x, b.y) then b = u end end return b end}) do env.fight[k] = v end
	for k, v in pairs({active = false, best = false, boss = o.boss, point_hazard = zero, is_bad_target = no, is_reachable = yes, filter_reachable = function(_, u) return u, true, u end, is_boss_unit = function(n) return n:find("boss", 1, true) ~= nil or n:find("automaton", 1, true) ~= nil end,
		is_stage_boss = function(n, name2) return (name2 or n):find("boss", 1, true) ~= nil end, point_inside = yes, boss_front_dot = zero, guard_eggs = function(u) return u end, boss_ranged_gap = function() return 0, 0, false end,
		cog_first = function(u) return u.name == "npc_dota_boss_cogliacci" end, cog_room = function() return o.cog == true end}) do env.spot[k] = v end
	for k, v in pairs({loaded = yes, visible = function(u) return u.visible ~= false end, yielding = no, wave_exit = function() end, clown_swarm = function(_, _, _, h) return o.swarm == true and h < 2 end}) do env.PILOT[k] = v end
	for k, v in pairs({grid_ok = yes, tree_blocked_pt = no, clear_line_wide = yes, breakout_lane = function() return 200 end, breakout_safe = yes, breakout_step = no,
		pressure_ring = function() return o.close or {}, o.press or 0 end, approach_pickup = function() w.queue[#w.queue + 1] = {"heal"} return true end}) do env.plates[k] = v end
	for k, v in pairs({DIFF_TABLE = {{engage = 1, buffer = 1, tank_ehp = 1800, tank_run = 0.34}}, diff_cfg = function() return {engage = 1, buffer = 1, diff = 3} end, boss_attack_safe = function() return o.unsafe ~= true end, enabled = yes}) do env.ext[k] = v end
	env.ui = setmetatable({items = {Get = yes}, fight = {Get = yes}, arena_tactics = {Get = yes}, ported_extra = {Get = yes}}, {__index = function() return {Get = no} end})
	fragment("function ext.tide_swing(", "\nfunction ext.book_order(", env)
	fragment("ext.TRUE_TANKS = {", "function ext.attackable(target)", env)
	fragment("function ext.lc_arena(hero, t)", "function plates.approach_lane(", env)
	fragment("function ext.light_satanic(hero, pos, t, light)", "function ext.lc_arena(", env)
	fragment("function spot.burst_pressure(t, hp)", "function spot.peel(", env)
	fragment("function spot.hold_in_range(hero, t, frontline)", "function spot.resume_boss(", env)
	env.engage_limit = function() return o.limit or 8 end
	env.attack_buff_up = fragment("local AOE_ATTACK_BUFFS = ", "\nlocal function attack_interval(", env, "\nreturn attack_buff_up")
	local combat_step = fragment(STEP_FROM, "\nlocal IMMEDIATE, NO_TARGET = 2048, 4", env, "\nreturn combat_step")
	function w.step(units, ...) return combat_step("H", units, ...) end
	function w.unit(id, x, y, more)
		local u = {npc = id, name = "npc_dota_creature_" .. id, x = x, y = y, hull = 24, reach = 150, threat = 1, hp = 500, hits_to_kill = 5, vx = 0, vy = 0, visible = true}
		for k, v in pairs(more or {}) do u[k] = v end
		w.at[id], w.name[id], w.hp[id] = vec(x, y), u.name, u.hp
		return u
	end
	function w.last() return w.sent[#w.sent] or {} end
	return w, env
end

check("a tethered hero breaks the anchor instead of walking away", function()
	local w = step_env({hp = 0.4, states = {TETHERED = true}, limit = 1})
	local units = {w.unit("anchor", 200, 0, {prio_destroy = 1300, ranged = true, threat = 0}), w.unit("mob", 90, 0, {threat = 6})}
	assert(w.step(units) and w.last().kind == ATTACK and w.last().target == "anchor", "anchor not attacked while tethered")
	w = step_env({hp = 0.4, limit = 1})
	units = {w.unit("mob", 90, 0, {threat = 6})}
	w.step(units)
	assert(w.last().kind == MOVE, "control: free hero did not back off")
end)

check("a one-hit mob is finished before a crowd step only when the hit can go out", function()
	local function crowd(o)
		o.ranged, o.hero, o.limit = false, o.hero or "ursa", o.limit or 1
		local w, env = step_env(o)
		local units = {w.unit("weak", 120, 0, {hp = 20, hits_to_kill = o.hits or 0.2, threat = 0.4})}
		for i = 1, o.n or 5 do units[#units + 1] = w.unit("mob" .. i, 260 * math.cos(i * 1.05), 260 * math.sin(i * 1.05), {threat = 1.6}) end
		if o.prep then o.prep(env) end
		w.step(units)
		return w.last().kind, w.last().target
	end
	local kind, target = crowd({})
	assert(kind == ATTACK and target == "weak", "one-hit mob left alive")
	assert(crowd({hits = 4}) == MOVE, "negative: a healthy mob does not hold the hero")
	assert(crowd({hp = 0.45}) == MOVE, "negative: a wounded hero leaves")
	assert(crowd({prep = function(e) e.spot.point_hazard = function() return 0.6 end end}) == MOVE, "negative: a hazard is left")
	assert(crowd({prep = function(e) e.ext.swing_order = function() return false end end}) == MOVE, "negative: a refused hit does not stop the escape")
	local tides = 0
	local function kunkka(cast)
		return crowd({hero = "kunkka", hits = 4, prep = function(e)
			e.Entity.GetMaxHealth = function() return 1000 end
			e.fight.tide_cone = function() return {} end
			e.fight.cleave_score = function() return 21 end
			e.fight.cast_tide = function() tides = tides + 1 return cast end
		end})
	end
	assert(kunkka(true) ~= MOVE and tides > 0, "ready cleave over a pack not used")
	assert(kunkka(false) == MOVE, "negative: no cleave to cast")
end)

check("a priority object out of reach is chased between shots at the boss", function()
	local w, env = step_env({wants = "DefeatBoss", run = {anim = {t = 9.6, point = 0.2}}})
	local boss = w.unit("boss", 500, 0, {name = "npc_dota_boss_x", big = true, ranged = true})
	local spire = w.unit("ward", -1200, 0, {prio_destroy = 1300, ranged = true})
	w.step({boss, spire})
	assert(w.last().kind == MOVE and w.last().pos.x < -100, "object ignored while the boss is in reach")
	w, env = step_env({wants = "DefeatBoss", run = {anim = {t = 9.6, point = 0.2}}})
	w.step({w.unit("boss", 500, 0, {name = "npc_dota_boss_x", big = true, ranged = true})})
	assert(w.last().kind ~= MOVE and env.run.focus == "boss", "control: hero left the boss without the object")
end)

check("an orbiting shield is struck in reach and led when it is not", function()
	local function run_shield(x, vy, more)
		local w, env = step_env({ranged = false, hero = "axe", room = "combat_9_sven_automaton", states = more})
		local orb = w.unit("orb", x, 0, {name = "npc_dota_warcry_orbit_shield", attack_only = true, prio_destroy = 1100, vy = vy, ranged = true, threat = 0, hp = 3})
		w.step({orb, w.unit("sven", 700, 0, {name = "npc_dota_sven_automaton", big = true})})
		return w, env
	end
	local w, env = run_shield(120, 0)
	assert(w.last().kind == ATTACK and w.last().target == "orb" and env.run.task == "boss", "shield in reach ignored")
	w = run_shield(500, 250)
	assert(w.last().kind == MOVE and w.last().pos.y > 20, "moving shield not intercepted ahead of its path")
	w = run_shield(500, 0)
	assert(w.last().kind == MOVE and math.abs(w.last().pos.y) < 1, "control: standing shield led as if it moved")
end)

check("an ice spire is shot by the hero who can finish it first", function()
	local function spires(close)
		local w, env = step_env({room = "combat_5_lich_automaton", hp = 0.55})
		local units = {w.unit("full", 200, 0, {name = "npc_dota_lich_ice_spire", hp = 1000, ranged = true, threat = 0}),
			w.unit("weak", 0, 400, {name = "npc_dota_lich_ice_spire", hp = 100, ranged = true, threat = 0})}
		if close then units[3] = w.unit("mob", 90, 0, {threat = 3}) end
		w.step(units)
		return w, env
	end
	local w, env = spires()
	assert(w.last().kind == ATTACK and w.last().target == "weak" and env.run.why == "ice_spire", "nearly dead spire not chosen")
	w, env = spires(true)
	assert(env.run.why ~= "ice_spire", "control: spire shot while hugged at low health")
end)

check("a marked enemy gets the hit or one short step", function()
	local MARK, DEBUFF = "modifier_item_dark_carnival_relic_mark", "modifier_item_dark_carnival_relic_mark_debuff"
	local function marked(x, relic)
		local w, env = step_env({mods = {[MARK] = relic, far = {[DEBUFF] = true}}})
		w.step({w.unit("near", 300, 0, {ranged = true}), w.unit("far", 0, x, {ranged = true})})
		return w, env
	end
	local w, env = marked(500, true)
	assert(w.last().kind == ATTACK and w.last().target == "far" and env.run.why == "marked", "marked enemy in reach not attacked")
	w, env = marked(800, true)
	assert(w.last().kind == MOVE and w.last().pos.y > 100 and w.last().pos.y < 260, "no short step toward the marked enemy")
	w = marked(500, false)
	assert(w.last().target == "near", "control: mark followed without the relic")
end)

check("Dark Seer uses the gap between swings for a short arc", function()
	local BOOTS = "modifier_item_dark_carnival_relic_proximity_mine"
	local function seer(boots, hazard)
		local w, env = step_env({hero = "dark_seer", ranged = false, mods = {[BOOTS] = boots}, run = {anim = {t = 9.5, point = 0.2}}})
		env.attack_interval = function() return 1.6 end
		if hazard then env.spot.point_hazard = function(x, y) return (x ~= 0 or y ~= 0) and 1 or 0 end end
		w.step({w.unit("mob", 130, 0)})
		return w, env
	end
	local w, env = seer(true)
	assert(w.last().kind == MOVE and d2(w.last().pos.x, w.last().pos.y, 130, 0) <= 166 and env.run.seer_arc, "no arc between swings")
	w = seer(false)
	assert(w.last().kind ~= MOVE, "control: arc without the relic")
	w = seer(true, true)
	assert(w.last().kind ~= MOVE, "control: arc through a hazard")
end)

local function ring_env(o)
	local w, env = step_env({hero = "legion_commander", ranged = false, hp = o.hp or 0.9})
	env.fight.lc_arena = {owner = "H", x = o.x or 0, y = 0, r = 500, until_t = 20, started = 9, verify_at = o.verify, ability = "ult"}
	return w, env
end

check("the arena owner fights and stays inside the ring", function()
	local w, env = ring_env({})
	w.step({w.unit("inside", 130, 0), w.unit("outside", 0, 700, {big = true})})
	assert(w.last().kind == ATTACK and w.last().target == "inside" and env.run.why == "legion_arena", "victim inside the ring not attacked")
	w, env = ring_env({x = 700})
	w.step({w.unit("inside", 800, 0), w.unit("outside", -130, 0)})
	assert(w.last().kind == MOVE and w.last().pos.x > 300 and env.run.why == "legion_arena", "owner outside the ring did not return")
	w, env = ring_env({x = 700, verify = 9.5})
	w.step({w.unit("inside", 800, 0), w.unit("outside", -130, 0)})
	assert(env.fight.lc_arena == nil and env.run.why ~= "legion_arena", "failed arena cast still holds the owner")
end)

check("the arena owner hits an enemy in reach when the ring is empty", function()
	local w = ring_env({x = -350})
	w.step({w.unit("outside", 160, 0)})
	assert(w.last().kind == ATTACK and w.last().target == "outside", "stands idle next to an enemy")
	local _, env = ring_env({x = -380})
	local dest
	env.spot.ring_step("H", env.fight.lc_arena, w.unit("outside", 900, 0), vec(0, 0), 174, 10, 0.9, false, true, 0.2, {}, false,
		function(x) dest = x return true end)
	assert(dest == -380, "leaves the ring for a far enemy")
end)

check("the arena owner stays in his own ring with the ally arena switch off", function()
	local w, env = ring_env({x = 700})
	env.ui.arena_tactics = {Get = no}
	w.step({w.unit("inside", 800, 0), w.unit("outside", -130, 0)})
	assert(w.last().kind == MOVE and w.last().pos.x > 300 and env.run.why == "legion_arena", "own arena ignored")
	env.fight.lc_arena = nil
	env.ext.lc_arena = function() return {x = 0, y = 0, r = 500} end
	assert(env.ext.formation_focus("H", {w.unit("ally_prey", 120, 0)}, vec(0, 0), 1, 10, false, 174) == nil and env.run.guard_zone == nil,
		"control: the switch no longer covers an ally arena")
end)

local function orbit_env(o)
	local w, env = step_env({hero = o.ranged and "sniper" or "slark", ranged = o.ranged == true, hp = o.hp, wants = "DefeatBoss", limit = 40})
	env.engage_limit = function() return 40 end
	env.Engine = {IsInGame = yes, GetLevelNameShort = function() return "camp" end}
	env.Entity.GetRotation = function() return {GetForward = function() return {x = o.front and -1 or 0, y = o.front and 0 or 1} end} end
	fragment("function spot.boss_orbit_spot(", "function spot.box_chaser(", env)
	fragment("function spot.boss_swing(", "function spot.resume_boss(", env)
	env.fight.motion = function() return 0, 0, 0, 0 end
	env.spot.is_stage_boss = yes
	fragment("function ext.boss_attack_safe(", "function ext.kisses_active(", env)
	env.run.anim = {t = o.shot or 5, point = 0.2}
	local boss = {name = "npc_dota_boss_x", big = true, hull = 48, reach = 200, hits_to_kill = 90, boss_prof = o.prof, boss_state = o.state or {}}
	for k, v in pairs(o.boss or {}) do boss[k] = v end
	w.step({w.unit("boss", o.d, 0, boss)})
	local last = w.last()
	return last.kind == MOVE and d2(last.pos.x, last.pos.y, o.d, 0) or nil, last
end

check("a wounded melee hero leaves the execute range of a boss", function()
	local prof = {style = "melee", cull_hp = 0.32, cull_r = 450}
	local d, last = orbit_env({d = 170, hp = 0.3, prof = prof})
	assert(d and d > 350, "stays at " .. tostring(d))
	d, last = orbit_env({d = 170, hp = 0.5, prof = prof})
	assert(last.kind == ATTACK, "control: a healthy hero stopped hitting")
	d, last = orbit_env({d = 170, hp = 0.3, prof = {style = "melee"}})
	assert(last.kind == ATTACK, "control: a boss without an execute is avoided")
end)

check("a hero steps out of the damaging circle around a boss", function()
	local frost, caster = {aura_r = 420}, {boss_style = "caster", caster_boss = true, ranged = true}
	local d = orbit_env({d = 170, hp = 0.4, prof = {pref_r = 540}, state = frost, boss = caster})
	assert(d and d > 300, "wounded melee hero stays at " .. tostring(d))
	d = orbit_env({d = 400, hp = 0.9, ranged = true, prof = {pref_r = 540}, state = frost, boss = caster})
	assert(d and d > 470, "shooter stays at " .. tostring(d))
	local _, last = orbit_env({d = 400, hp = 0.9, ranged = true, prof = {pref_r = 540}, boss = caster})
	assert(last.kind == ATTACK, "control: no circle, no shot")
end)

check("a boss without a frontal attack is not circled between shots", function()
	local caster = {boss_style = "caster", caster_boss = true, ranged = true}
	local function front(plain)
		return orbit_env({d = 520, hp = 0.29, ranged = true, front = true, shot = 9.6, prof = {pref_r = 520, no_front_pen = not plain}, boss = caster})
	end
	assert(front(false) == nil, "the shooter walks around a caster boss")
	assert(front(true) ~= nil, "control: a frontal attack is not avoided")
end)

check("the distance to a boss follows its kind and what it is doing", function()
	local function r(b, range, ranged, dist)
		local env = {spot = {}, Heroes = {GetLocal = function() end}}
		fragment("function spot.boss_standoff(", "function spot.box_chaser(", env)
		return (env.spot.boss_standoff(b, dist or 500, range, ranged))
	end
	assert(r({caster_boss = true, boss_prof = {pref_r = 520}}, 650, true) == 520, "caster distance")
	assert(r({caster_boss = true, boss_prof = {pref_r = 620}}, 500, true) == 475, "control: caster out of attack range")
	assert(r({boss_style = "hybrid", boss_prof = {ranged_min = 470}}, 600, true) == 516, "hybrid distance")
	assert(r({boss_prof = {smash_reach = 400}}, 600, true) == 454, "smash distance")
	assert(r({boss_prof = {ranged_min = 445}}, 600, true) == 510, "calm melee boss distance")
	assert(r({on_me = true, boss_prof = {ranged_min = 445}}, 600, true) == 540, "attacking melee boss distance")
end)

check("a shooter steps out of a pack earlier but keeps an active attack buff", function()
	local function leaves(hp, threat, buff, careful)
		local w, env = step_env({hp = hp, limit = 1, careful = careful})
		env.attack_buff_up = function() return buff end
		local pack = {}
		for i = 1, 4 do pack[i] = w.unit("m" .. i, 340 * math.cos(i * 0.3), 340 * math.sin(i * 0.3), {reach = 100, hits_to_kill = 9, threat = threat}) end
		w.step(pack)
		return env.run.dbg:find("EVADE", 1, true) ~= nil
	end
	assert(leaves(0.70, 1.3), "stays in the pack at 70% health")
	assert(leaves(0.75, 1.5), "stays in the heavy pack at 75% health")
	assert(not leaves(0.70, 1), "control: leaves a light pack")
	assert(not leaves(0.90, 1.5), "control: leaves the pack while healthy")
	assert(not leaves(0.70, 1.3, true), "leaves the pack during an attack buff")
	assert(leaves(0.40, 1.3, true), "control: the buff holds a dying hero")
	assert(leaves(0.70, 1, false, true), "control: the careful style waits for a heavier pack")
end)

check("the arena prefers the enemy that dies first", function()
	local w, env = ring_env({})
	env.run.why = nil
	w.step({w.unit("tough", 120, 0, {hits_to_kill = 9}), w.unit("weak", 0, 130, {hits_to_kill = 1})})
	assert(w.last().target == "weak", "arena victim ignores hits to kill")
	env.fight.lc_arena.until_t = 5
	assert(env.ext.formation_focus("H", {}, vec(0, 0), 1, 10, false, 174) == nil and env.run.guard_zone == nil and env.fight.lc_arena == nil, "control: expired arena kept")
end)

check("Battle Trance keeps the hero hitting instead of breaking out", function()
	local function troll(o)
		local w, env = step_env({hero = "troll_warlord", ranged = false, hp = 0.3, trance = o.trance, press = 4, limit = 2, run = {_is_troll = true, anim = o.anim}, danger = o.danger})
		local broke = 0
		env.plates.breakout_step = function() broke = broke + 1 return true end
		env.spot.peel = function() broke = broke + 1 return true end
		local units = {}
		for i = 1, 4 do units[i] = w.unit("m" .. i, 90 * math.cos(i), 90 * math.sin(i)) end
		env.plates.pressure_ring = function() return units, 4 end
		env.run.body_trapped_until, env.run.body_trapped_pos = 20, {x = 0, y = 0}
		w.step(units)
		return w, env, broke
	end
	local w, env, broke = troll({trance = true})
	assert(w.last().kind == ATTACK and env.run.why == "trance" and broke == 0, "trance hero left contact")
	w, env, broke = troll({trance = true, anim = {t = 9.6, point = 0.2}})
	assert(#w.sent == 0 and env.run.why == "trance" and broke == 0, "trance hero moved between swings")
	w, env, broke = troll({trance = false})
	assert(env.run.why ~= "trance" and broke > 0, "control: no breakout without the trance")
end)

check("Arc Warden stands in the magnetic field and shoots", function()
	local function arc(hold, danger)
		local w, env = step_env({hero = "arc_warden", hp = 0.5, limit = 1, danger = danger})
		env.fight.aw_hold = function() return hold end
		w.step({w.unit("mob", 400, 0, {threat = 6, reach = 700})})
		return w, env
	end
	local w, env = arc(true)
	assert(w.last().kind == ATTACK and env.run.why == "magnetic_field", "field abandoned")
	w, env = arc(false)
	assert(env.run.why ~= "magnetic_field", "control: field task without a field")
	w, env = arc(true, 0.6)
	assert(env.run.why ~= "magnetic_field", "control: field held under danger")
end)

check("Satanic is pressed in ordinary combat and not only in the light", function()
	local pressed = 0
	local w, env = step_env({ranged = false, hero = "slark", hp = 0.35})
	env.ext.light_satanic = function(_, _, _, light) pressed = pressed + (light == nil and 1 or 0) return true end
	assert(w.step({w.unit("mob", 120, 0, {threat = 0.5})}) == true and pressed == 1, "Satanic not considered outside the light")
	w, env = step_env({ranged = false, hero = "slark", hp = 0.35, run = {survive_boss = true}})
	env.ext.light_satanic = function() pressed = pressed + 1 return true end
	w.step({w.unit("mob", 120, 0, {threat = 0.5})})
	assert(pressed == 1, "control: Satanic considered while surviving a boss")
end)

check("a ranged hero keeps its gap from the finale boss", function()
	local function finale(x, name)
		local w, env = step_env({wants = "DefeatBoss", native = true})
		env.spot.boss_orbit_spot = function() end
		w.step({w.unit("cog", x, 0, {name = name, big = true, caster_boss = true, hp = 9000})})
		return w, env
	end
	local w = finale(200, "npc_dota_boss_cogliacci")
	assert(w.last().kind == MOVE and d2(w.last().pos.x, w.last().pos.y, 200, 0) > 225, "no step out of the bounce radius")
	w = finale(450, "npc_dota_boss_cogliacci")
	assert(w.last().kind == ATTACK, "control: boss not attacked from a safe gap")
	w = finale(200, "npc_dota_boss_x")
	assert(w.last().kind == ATTACK, "control: other caster boss made the hero step away")
end)

check("a melee hero swings at an add when the way to the finale boss is shut", function()
	local function cog(walk, boss_x)
		local w, env = step_env({hero = "slark", ranged = false, wants = "DefeatBoss", walk = walk})
		w.step({w.unit("cog", boss_x, 0, {name = "npc_dota_boss_cogliacci", big = true, caster_boss = true, hp = 9000}), w.unit("add", 0, 130, {hits_to_kill = 1})})
		return w, env
	end
	local w = cog(false, 600)
	assert(w.last().kind == ATTACK and w.last().target == "add", "blocked approach wastes the ready swing")
	w = cog(true, 600)
	assert(w.last().kind == MOVE and w.last().pos.x > 100, "finale boss not approached")
	w = cog(true, 130)
	assert(w.last().kind == ATTACK and w.last().target == "cog", "boss in contact lost to an add")
end)

check("a healthy tank keeps contact with a melee boss", function()
	local function front(hero, hp)
		local w, env = step_env({hero = hero, ranged = false, hp = hp, wants = "DefeatBoss"})
		env.run.anim = {t = 9.6, point = 0.2}
		w.step({w.unit("a", 130, 0, {name = "npc_dota_boss_a", big = true, boss_style = "melee"}), w.unit("add", 0, 130, {hits_to_kill = 1})})
		return w, env
	end
	local _, env = front("axe", 0.8)
	assert(env.run.front_boss == "a" and env.run.focus == "a", "tank does not hold the melee boss")
	_, env = front("slark", 0.8)
	assert(env.run.front_boss == nil, "control: fragile hero holds the boss")
	_, env = front("axe", 0.4)
	assert(env.run.front_boss == nil, "control: wounded tank holds the boss")
end)

check("a boxed hero cuts the weakest body out of the wall", function()
	local function boxed(stuck)
		local w, env = step_env({ranged = false, hero = "slark", hp = 0.9, limit = 40})
		local units = {w.unit("thick", 90, 0, {hp = 900}), w.unit("thin", 0, 150, {hp = 80}), w.unit("mid", -90, 0, {hp = 700})}
		env.plates.pressure_ring = function() return units, stuck and 3 or 0 end
		if stuck then env.run.body_trapped_until, env.run.body_trapped_pos = 20, {x = 0, y = 0} end
		w.step(units)
		return w, env
	end
	local w, env = boxed(true)
	assert(w.last().target == "thin" and env.run.task == "cornered", "weakest blocker not attacked")
	w, env = boxed(false)
	assert(env.run.task ~= "cornered", "control: open hero acts cornered")
end)

check("a wounded hero takes a near heal before chasing a boss and still walks to a caster boss", function()
	local function low(hp, drop, caster)
		local w, env = step_env({hp = hp, wants = "DefeatBoss", drop = drop, limit = 40})
		w.step({w.unit("cog", 1500, 0, {name = "npc_dota_boss_x", big = true, ranged = true, caster_boss = caster, reach = 400, threat = 0})})
		return w, env
	end
	local w, env = low(0.2, "cube", true)
	assert(w.queue[1] and w.queue[1][1] == "heal" and #w.sent == 0, "heal pickup skipped")
	w, env = low(0.1, nil, true)
	assert(w.last().kind == MOVE and w.last().pos.x > 100 and env.run.task == "approach", "caster boss not approached at low health")
	w, env = low(0.1, nil, false)
	assert(env.run.task ~= "approach", "control: melee boss approached at low health")
	w = low(0.5, "cube", true)
	assert(#w.queue == 0 and w.last().kind == MOVE, "control: healthy hero detours for a heal")
end)

check("a wounded hero returns to a far boss from a lower health", function()
	local function walks(hp, ranged, item)
		local w, env = step_env({hp = hp, ranged = ranged, hero = ranged and "sniper" or "slark", wants = "DefeatBoss", limit = 40, items = item and {item_satanic = "satanic"}})
		w.step({w.unit("far", 1500, 0, {name = "npc_dota_boss_x", big = true, on_me = true, threat = 0})})
		return env.run.task == "approach"
	end
	assert(walks(0.15, true) and not walks(0.13, true), "ranged limit")
	assert(walks(0.21, false) and not walks(0.19, false), "melee limit")
	assert(walks(0.15, false, true) and not walks(0.13, false, true), "melee limit with life steal")
end)

check("a hero in the middle of a cast is not steered by the escape and exit helpers", function()
	local busy = false
	local env = {plates = {step_safe = yes, breakout_lane = no}, spot = {}, shared = {}, run = {}, hero_restricted = no, Vector = vec, RING = {},
		fight = {busy = function() return busy end, dist = d2},
		NPC = {IsStunned = no, IsChannellingAbility = no, GetHullRadius = function() return 24 end, GetMoveSpeed = function() return 300 end}}
	fragment("function plates.recheck_escape(", "function spot.cog_first(u)", env)
	local function stuck()
		env.run.mv = {escape = true, t = 9.5, x = 0, y = 0, a = 0}
		return env.plates.recheck_escape("H", 5, 0, 10)
	end
	assert(stuck() == true, "control: a stuck escape is not noticed")
	busy = true
	assert(stuck() == false and env.run.mv ~= nil, "a cast counts as a stuck escape")
	fragment("function plates.exit_lane_step(", "\nend\n", env, "\nend")
	env.run = {encounter = "r", exit_side = {room = "r", at = 9.9, dest = vec(200, 0), pos = vec(0, 0), side = 1}}
	local mobs = {{}, {}, {}, {}}
	assert(env.plates.exit_lane_step("H", vec(0, 0), mobs, vec(900, 0), 10, 0.5, 3) == false, "a cast is walked over")
	busy = false
	assert(env.plates.exit_lane_step("H", vec(0, 0), mobs, vec(900, 0), 10, 0.5, 3) == true, "control: the running side step is lost")
end)

check("melee between two counterattack swings holds its ground", function()
	local w, env = step_env({hero = "axe", ranged = false, hp = 0.47, run = {anim = {t = 9.6, point = 0.2}}, running = true})
	env.PILOT.pack_contact = yes
	local peeled = 0
	env.spot.peel = function() peeled = peeled + 1 return true end
	local units = {w.unit("mob", 120, 0)}
	w.step(units)
	assert(peeled == 0 and env.run.why == "frontline" and w.last().kind == HOLD, "standing hero peeled away between swings")
	w, env = step_env({hero = "axe", ranged = false, hp = 0.47, run = {anim = {t = 9.6, point = 0.2}}})
	env.spot.peel = function() peeled = peeled + 1 return true end
	w.step({w.unit("mob", 120, 0)})
	assert(peeled == 1, "control: hero without contact did not peel")
end)

check("melee behind a wall and area buffs are weighed", function()
	local function pack(walled)
		local w, env = step_env({hp = 0.6, limit = 2, wall = walled and function() return true end or nil})
		local units = {}
		for i = 1, 9 do units[i] = w.unit("m" .. i, 400, i * 10) end
		w.step(units)
		return env.run.dbg or ""
	end
	assert(not pack(true):find("OVER", 1, true), "pack behind a wall counted as a full crowd")
	assert(pack(false):find("OVER", 1, true), "control: open pack not counted")
	for _, name in ipairs({"modifier_arc_warden_magnetic_field", "modifier_legion_commander_overwhelming_odds"}) do
		local _, env = step_env({mods = {[name] = true}})
		assert(env.attack_buff_up("H"), name .. " not counted as an attack window")
	end
	local _, env = step_env({mods = {modifier_other = true}})
	assert(not env.attack_buff_up("H"), "control: unrelated buff counted")
end)

local function size_env(o)
	o = o or {}
	local face, reach, swings = {}, {}, {}
	local env = {
		now = function() return 10 end, hero_key = function() return "axe" end, clear_line = yes, HERO_PLAN = {}, DC_COMBAT = {careful = no},
		run = {_hero_idx = "H", encounter = "r", jl = no, pressure_time = function() return 99 end}, shared = {}, plates = {}, selfplay = {},
		ui = {exp_tactics = {Get = function() return o.tactics == true end}}, STATS = {read_difficulty = function() return o.diff or 1 end}, ext = {},
		spot = {boss_profile = function() return o.ranged and {style = "melee", ranged_min = 500} or nil end, boss_aoe_radius = zero, is_boss_unit = no,
			boss_live_state = function() return {enraged = o.enraged, extra_r = 0, cast_r = 0, aura_r = 0} end},
		fight = {brawl = false, dist = d2, heroes = function() return o.allies or {} end},
		GameRules = {GetGameTime = function() return 10 end},
		origin = function(u) return u.x or 0, u.y or 0 end,
		Entity = {GetMaxHealth = function(u) return u == "H" and 2000 or u.cap or 1000 end, GetHealth = function() return 2000 end, GetIndex = function(u) return u end,
			IsEntity = yes, IsNPC = yes, IsAlive = yes, IsDormant = no, GetTeamNum = function() return 2 end,
			GetRotation = function(u) return {GetForward = function() return face[u] or vec(-1, 0) end} end},
		NPC = {GetCurrentLevel = function() return 10 end, GetMinDamage = function(u) return u == "H" and 100 or 60 end, GetBonusDamage = zero, IsRanged = function(u) return u == "H" and o.ranged == true end,
			GetAttackRange = function(u) return u == "H" and (o.ranged and 700 or 100) or u.range or 100 end, GetAttackRangeBonus = zero, GetHullRadius = function() return 24 end,
			GetUnitName = function(u) return u.name end, IsAttacking = no, IsIllusion = no},
	}
	fragment("ext.DIFF_TABLE = {", "ext.TRUE_TANKS = {", env)
	fragment("\tfunction fight.i3_unit_intent(ctx)", "\tfunction fight.i3_ctx(ctx, opts)", env)
	fragment("function selfplay.OnEntityHurt(data)\n", "\t\tlocal p = run.pressure\n", env, "end end")
	local size_up = fragment("local CASTER_REACH = {", "\nfunction spot.cog_room()", env, "\nreturn size_up")
	return function(name, x, y, more)
		local npc = {name = name, x = x, y = y, range = more and more.range, cap = more and more.cap}
		face[npc] = more and more.face
		local u = {npc = npc, name = name, x = x, y = y, hp = 800, hull = 24, vx = 0, vy = 0}
		for k, v in pairs(more or {}) do u[k] = v end
		if more and more.hurt then env.selfplay.OnEntityHurt({target = "H", source = npc, damage = 20}) end
		size_up({u}, "H")
		return u, env
	end
end

check("a mob that fights somebody else weighs less than the one that hits the hero", function()
	local size = size_env()
	local mine, back = size("npc_dota_mob", 100, 0), size("npc_dota_mob", 600, 0, {face = vec(1, 0)})
	assert(mine.on_me and not back.on_me and back.threat < mine.threat * 0.5, "facing away weighs as much as contact")
	local charge = size("npc_dota_mob", 600, 0, {vx = -300})
	assert(charge.closing and charge.threat > mine.threat, "charging mob does not weigh more")
	local hit = size("npc_dota_mob", 600, 0, {face = vec(1, 0), hurt = true})
	assert(hit.on_me and hit.threat > back.threat * 3, "recent attacker still counted as busy")
	local ally = size_env({allies = {{x = 600, y = 100}}})("npc_dota_mob", 600, 0)
	assert(ally.ally_engaged and ally.threat < mine.threat * 0.3, "mob on a teammate keeps full weight")
end)

check("sizes of tentacles, counters, coffins and bosses follow what they can do", function()
	local size = size_env()
	assert(size("npc_dota_dark_carnival_tendril", 300, 0).ranged and size("npc_dota_reach", 300, 0, {range = 700}).ranged, "long reach counted as melee")
	assert(not size("npc_dota_mob", 300, 0).ranged, "control: plain mob counted as ranged")
	local box = size("npc_dota_summon_box", 200, 0)
	assert(box.decoy and box.threat == 0 and box.reach == 0, "sleeping coffin repels the hero")
	local shield = size("npc_dota_orbit_shield", 200, 0, {prio_destroy = 1100, attack_only = true, hp = 3, cap = 3})
	assert(shield.hits_to_kill == 3, "hit counter ignored")
	local seal, plain = size("npc_dota_undead_ogre_seal", 100, 0, {big = true}), size("npc_dota_giant", 100, 0, {big = true})
	assert(seal.threat > plain.threat * 1.8, "heavy hitter weighed as any big enemy")
	local function reach(face) return size_env({ranged = true})("npc_dota_giant", 600, 0, {big = true, face = face, range = 200, hull = 48}).reach end
	assert(reach(vec(1, 0)) == 313, "busy boss keeps a wide reach")
	assert(reach(vec(-1, 0)) == 500, "control: boss on the hero lost his reach")
end)

check("danger weights grow with difficulty only when the tactics switch is on", function()
	local function frog(tactics, diff) return size_env({tactics = tactics, diff = diff})("npc_dota_frog_shaman", 100, 0).threat end
	assert(math.abs(frog(true, 5) / frog(true, 1) - 1.9) < 0.01, "difficulty does not raise the weight")
	assert(frog(false, 5) == frog(false, 1), "control: switch off still scales")
end)

local function cost_env(over)
	local env = {fight = {dist = d2}, run = {}, now = function() return 10 end,
		shared = {danger_at = function(x) return x > 500 and 1 or 0 end}, spot = {outside_penalty = zero}}
	for k, v in pairs(over or {}) do env[k] = env[k] or {} for a, b in pairs(v) do env[k][a] = b end end
	fragment("function spot.point_hazard(", "function plates.pressure_ring(", env)
	local from = src:find("local function unit_depth(", 1, true) and "local function unit_depth(" or "local function spot_cost("
	local fn = fragment(from, "local CELL = 128", env, "\nreturn spot_cost")
	return function(x, y, units) return fn(x, y, units or {}, 0, nil, 0, 0) end
end

check("place cost knows caster bosses, objects, movement and running dodger", function()
	local cost = cost_env()
	local function u(more) local r = {x = 0, y = 0, reach = 200, threat = 2, hull = 24} for k, v in pairs(more or {}) do r[k] = v end return r end
	assert(cost(150, 0, {u({prio_destroy = 1300})}) == 0, "object to break repels the hero")
	assert(cost(150, 0, {u()}) > 1, "control: mob does not repel")
	local boss = u({caster_boss = true, reach = 0, hull = 48, big = true})
	assert(cost(300, 0, {boss}) == 0 and cost(60, 0, {boss}) > 2, "caster boss cost is not body only")
	assert(cost(300, 0, {u({vx = 400})}) > cost(300, 0, {u()}) + 0.5, "coming mob costs the same as a standing one")
	local giant = u({big = true, hull = 48, reach = 150})
	assert(cost(60, 0, {giant}) > cost(60, 0, {u({reach = 150, hull = 48})}) + 3, "standing inside a boss is free")
	assert(cost(600, 0) == 6, "control: field weight")
	assert(cost_env({shared = {dc_dodger_native_active = true}})(600, 0) == 2.5, "running dodger still outweighed by the field")
end)

check("place cost keeps the hero in his arena and field", function()
	local ring = {x = 0, y = 0, r = 400, until_t = 20}
	local cost = cost_env({run = {guard_zone = ring}, fight = {lc_arena = ring}})
	assert(cost(100, 0) == -0.75 and cost(480, 0) > 2, "ring does not hold the hero")
	assert(cost_env({fight = {aw_field = ring}})(100, 0) == -0.55, "own field has no pull")
	assert(cost_env({fight = {lc_arena = {x = 0, y = 0, r = 400, until_t = 5}}})(100, 0) == 0, "control: expired arena pulls")
end)

local function light_env(o)
	local w = {t = 10, zones = {}, world = {}, gone = {}}
	local env = {now = function() return w.t end, run = {encounter = "combat_15_cogliacci", stage_start_at = 1}, shared = {}, ext = {}, Vector = vec,
		ui = {spotlight = {Get = yes}}, wants = yes, log = no, plates = {}, Enum = {ModifierState = {}},
		fight = {dist = d2, world = function() return w.world end, room_boss = function(n) return n:find("boss", 1, true) ~= nil end, stage_name = yes},
		__require = function() return {KV_ABILITIES = {}, safe_zones = function() return w.zones end} end,
		GridNav = {IsTraversable = yes}, Entities = {Contains = function(u) return not w.gone[u] end},
		Entity = {IsEntity = yes, IsAlive = yes, IsDormant = function(u) return u.dormant == true end, IsSameTeam = function(_, u) return u.mine == true end,
			GetAbsOrigin = function(u) return vec(u.x or 0, u.y or 0) end, GetTeamNum = function(u) return u.mine and 2 or 3 end, GetIndex = function(u) return u.id end, GetMaxHealth = function() return 5000 end},
		NPC = {GetUnitName = function(u) return u.name end, IsHero = no, HasState = no, IsVisible = yes, HasModifier = no, GetModifiers = function() return {} end, GetAbility = function() end}}
	w.env, w.hero = env, {mine = true, name = "npc_dota_hero_h"}
	env.spot = {}
	local stop = src:find("\nlocal function cog_wheel_signal(", 1, true) and "\nlocal function cog_wheel_signal("
	env.spot = fragment("local spot = {\n\tboss = nil", stop, env, "\nreturn spot")
	fragment("function spot.hook_dist(", "\nfunction spot.publish_boss(", env)
	fragment("function spot.scan(hero, t)", "\nfunction spot.safe_point_in(", env)
	return w, env.spot
end

check("lights come from the live field first and forget reused effects", function()
	local w, spot = light_env()
	w.zones[1] = {x = 300, y = 0, r = 300}
	spot.on_particle_create({index = 7, fullName = "x/cogliacci_spotlight_lightshaft.vpcf"})
	spot.on_particle_update({index = 7, controlPoint = 0, position = vec(-900, 0)})
	spot.scan(w.hero, 10)
	assert(#spot.lights == 1 and spot.best.x == 300, "tracked light ignored")
	w.zones = {}
	spot.scan(w.hero, 10.1)
	assert(spot.active and spot.best.x == -900, "control: effect light not used as a fallback")
	spot.on_particle_create({index = 7, fullName = "x/other.vpcf"})
	spot.scan(w.hero, 10.2)
	assert(not spot.active, "reused effect index still shines")
	spot.on_particle_create({index = 8, fullName = "x/cogliacci_spotlight_arena.vpcf"})
	assert(spot.particles[8] == nil, "stage centre taken for a light")
	spot.on_particle_create({index = 9, fullName = "x/cogliacci_spotlight_lightshaft.vpcf"})
	spot.scan(w.hero, 5)
	assert(spot.particles[9] == nil, "effect survives a clock rewind")
end)

check("a cached boss must still be a live enemy of this room", function()
	local w, spot = light_env()
	local boss, other = {id = 1, name = "npc_dota_boss_a", x = 500}, {id = 2, name = "npc_dota_boss_b", x = 300}
	w.world = {boss}
	spot.scan(w.hero, 10)
	assert(spot.boss == boss and spot.find_any_boss(w.hero, vec(0, 0)) == boss, "control: boss not found")
	boss.dormant, w.world = true, {boss, other}
	spot.scan(w.hero, 10.1)
	assert(spot.boss == other, "dormant boss kept")
	boss.dormant = nil
	w.t = 10.1
	assert(spot.find_any_boss(w.hero, vec(0, 0)) == boss, "control: cache dropped too early")
	w.env.run.stage_start_at = 2
	assert(spot.find_any_boss(w.hero, vec(0, 0)) == other, "cache survives the next stage")
	other.mine = true
	assert(spot.find_any_boss(w.hero, vec(0, 0)) == boss, "converted boss kept")
end)

check("an object to break stays a candidate on ground the grid calls closed", function()
	local env = {run = {}, fight = {dist = d2}, spot = {is_boss_unit = no, is_bad_target = no, is_reachable = no, mark_bad_target = no}, Entities = {Contains = yes}}
	fragment("function spot.filter_reachable(", "\nfunction spot.snap_walkable(", env)
	local ward, mob = {npc = {}, prio_destroy = 1300, x = 0, y = 0}, {npc = {}, x = 0, y = 0}
	local good, any = env.spot.filter_reachable(vec(0, 0), {mob, ward}, 10)
	assert(any and #good == 1 and good[1] == ward, "object dropped as unreachable")
	good, any = env.spot.filter_reachable(vec(0, 0), {mob}, 10)
	assert(not any, "control: closed mob counted as reachable")
end)

local function train_env(name, level)
	local w = {t = 50, points = 2, sent = 0, accept = true}
	local ab = {name = name, level = level or 0, id = 7}
	w.ab = ab
	local env = {run = {train_blocked = {}}, ui = {ported_extra = {Get = no}}, now = function() return w.t end,
		next_skill = function() return (w.env.run.train_blocked[7] or 0) <= w.t and ab or nil end,
		ORDER = {DOTA_UNIT_ORDER_TRAIN_ABILITY = 11}, order = function() w.sent = w.sent + 1 return w.accept end, Log = {Write = no},
		Hero = {GetAbilityPoints = function() return w.points end}, Entity = {GetIndex = function(a) return a.id end},
		NPC = {GetAbility = function() return ab end}, Ability = {GetName = function(a) return a.name end, GetLevel = function(a) return a.level end}}
	w.env = env
	w.step = fragment("local function level_up(hero)", "\nlocal function nearest_npc(", env, "\nreturn level_up")
	return w
end

check("a learned skill is confirmed by its own level even when a new point arrives", function()
	local w = train_env("a")
	assert(w.step("h") and w.sent == 1)
	w.ab.level, w.t = 1, 50.7
	assert(w.step("h") and w.sent == 2 and not w.env.run.train_fails, "learned skill blocked")
	w.t = 51.4
	w.step("h")
	assert(w.sent == 2 and w.env.run.train_blocked[7] > w.t, "control: refused skill not paused")
	w.t = 52.7
	w.step("h")
	assert(w.sent == 3, "first refusal pauses the skill for too long")
end)

check("an order that never left does not count as a failed skill", function()
	local w = train_env("a")
	w.accept = false
	assert(w.step("h") == false and w.env.run.last_train == nil, "unsent order recorded")
	w.accept = true
	assert(w.step("h") == true and w.env.run.last_train, "control: sent order not recorded")
end)

check("Marci keeps raising her jump before level twelve", function()
	local function pick(name)
		local ab = {name = name, id = 1}
		local env = {now = function() return 5 end, run = {train_blocked = {}}, hero_key = function() return "marci" end, plates = {skill_open = no},
			ui = {ported_extra = {Get = yes}}, HERO_PLAN = {}, STATS = {}, fight = {skipped = yes, spell_info = no},
			NPC = {GetCurrentLevel = function() return 5 end, GetUnitName = function() return "npc_dota_hero_marci" end,
				GetAbilityByIndex = function(_, i) return i == 0 and ab or nil end},
			Entity = {GetIndex = function(a) return a.id end},
			Ability = {GetName = function(a) return a.name end, GetLevel = function() return 1 end, IsHidden = no, CanBeUpgraded = yes, IsUltimate = no}}
		return (fragment("local function next_skill(hero)", "\nlocal function level_up(", env, "\nreturn next_skill")("h"))
	end
	assert(pick("marci_companion_run_dc"), "jump skipped")
	assert(not pick("marci_other"), "control: skipped spell trained")
end)

local function guard_env(items)
	local w = {t = 10, cast = {}, units = {}, hazards = {}, imminent = {}, zones = {}, allies = {}, mods = {}, cd = {}}
	local hero = {id = 1, x = 0, y = 0, hp = 1000}
	w.hero, w.allies[1], w.shared = hero, hero, {}
	w.imm = function(a) return w.imminent[a] end
	local rd = {guard_t = -99, shared = w.shared, DISARMED = 5}
	local env = {rd = rd, receipt_charges = zero, sent = {}, MAGIC_IMMUNE = 1, INVULNERABLE = 2, OUT_OF_GAME = 3, B_NO_TARGET = 4, MUTED = 6, HEXED = 7,
		has = yes, mark = function(i) w.env.sent[i.id] = w.t end, log = no, __hero_channel_like = no, origin = function(a) return a.x, a.y end, dist = d2,
		special = function(_, keys) return keys[1]:find("radius") and 1200 or keys[1]:find("duration") and 8 or 0 end,
		__require = function() return {active_list = function() return w.hazards end, safe_zones = function() return w.zones end, imminent_hits = function(a) return w.imminent[a] end,
			wheel_impact = function() return w.wheel end,
			query = function(_, _, _, f) local n = 0 for _, h in ipairs(w.hazards) do if f(h, h.eta or 0) then n = n + 1 end end return {count = n} end} end,
		fight = {ITEMS = {crimson = {guard = "attack"}, robe = {guard = "attack", flame = true}, pipe = {guard = "magic"}, arcanist = {guard = "pure"}},
			heroes = function() return w.allies end, enemies = function() return w.units end, item_buff_active = no, busy = no, kk_ship_pending = function() return w.ship end,
			transforming = no, boss_available = yes},
		Entities = {Contains = yes},
		Entity = {IsEntity = yes, GetIndex = function(a) return a.id end, GetAbsOrigin = function(a) return vec(a.x, a.y) end, GetTeamNum = function() return 2 end, IsAlive = yes, IsDormant = no,
			GetHealth = function(a) return a.hp end, GetMaxHealth = function() return 1000 end, GetRotation = no},
		NPC = {HasModifier = function(a, m) return a.boxed and m:find("mystery_box") ~= nil end, HasState = no, IsIllusion = no, IsStunned = no, GetMana = zero, GetHullRadius = function() return 24 end,
			GetAttackRange = function() return 500 end, IsAttacking = function(a) return a.attacking == true end, GetMinDamage = function() return 200 end},
		Ability = {IsHidden = no, IsActivated = yes, GetBehavior = zero, IsCastable = yes, GetCooldown = function(i) return w.cd[i.id] or 0 end, GetCurrentCharges = zero,
			CastNoTarget = function(i) w.cast[#w.cast + 1] = i.name return true end}}
	w.env = env
	fragment("function rd.guard_covered(", "\nfunction fight.guard_step(", env)
	function w.step(names)
		local inv = {}
		for i, n in ipairs(names) do inv[n] = {name = n, id = 100 + i} end
		w.t = w.t + 0.1
		return rd.guard_step(hero, inv, w.units, w.t, false, "bot")
	end
	return w
end

check("team guard items answer real impacts and pick the most urgent one", function()
	local w = guard_env()
	local wheel = {dt = "pure"}
	w.hazards = {{dt = "magic", eta = 5}}
	assert(not w.step({"pipe", "arcanist"}), "control: distant magic answered")
	w.wheel, w.hazards = 0.3, {wheel}
	assert(w.step({"arcanist"}) and w.cast[1] == "arcanist", "wheel about to hit ignored")
	w = guard_env()
	w.hazards = {{dt = "magic", burn = true, eta = 0.2}}
	assert(w.step({"pipe"}), "burning ground ignored")
	w = guard_env()
	w.hero.hp = 900
	w.hazards = {wheel}
	w.imminent[w.hero] = {{h = {dt = "magic"}, damage = 300, tti = 0.2}}
	w.units = {{npc = {id = 9, attacking = true}, x = 200, y = 0, big = true}}
	assert(w.step({"crimson", "pipe"}) and w.cast[1] == "pipe", "less urgent guard used first")
end)

check("a Satanic hit on a boss waits for the wind-up like every other hit", function()
	for _, boss in ipairs({true, false}) do
		local orders = {}
		local env = {ext = {in_main_slots = yes, kisses_active = no, satanic_step = no, swing_note = no}, run = {}, shared = {}, TAG = "bot", ORDER = {DOTA_UNIT_ORDER_ATTACK_TARGET = ATTACK},
			NPC = {HasModifier = function(_, m) return m == "modifier_item_satanic_unholy" end, HasState = no, IsStunned = no, IsChannellingAbility = no, IsRanged = yes, IsAttacking = no,
				GetAttackRange = function() return 600 end, GetAttackRangeBonus = zero, GetHullRadius = function() return 24 end, GetUnitName = function(n) return n end, IsBoss = function() return boss end},
			Enum = {ModifierState = {}}, hp_frac = function() return 0.4 end, ui = {items = {Get = yes}}, spot = {point_hazard = zero}, clear_line = yes, Vector = vec,
			fight = {largo_active = no, kk_ship_pending = no, enemies = function() return {{npc = "mob", x = 300, y = 0, hp = 100}} end, dist = d2},
			Entity = {IsAlive = yes, IsDormant = no, IsEntity = yes, GetAbsOrigin = function() return vec(300, 0) end},
			attack_point = function() return 0.3 end, face_time = zero, attack_interval = function() return 1 end, set_task = no,
			order = function(_, npc) orders[#orders + 1] = npc return true, nil, false end}
		fragment("function ext.light_satanic(hero, pos, t, light)", "function ext.lc_arena(", env)
		pcall(fragment, "function ext.swing_order(", "function ext.swing_note(", env)
		assert(env.ext.light_satanic("H", vec(0, 0), 5) == true and #orders == 1, "control: first hit not sent")
		env.ext.light_satanic("H", vec(0, 0), 5.25)
		assert(#orders == (boss and 1 or 2), boss and "boss hit sent again during its wind-up" or "control: lost hit on a mob not repeated")
	end
end)

check("a guard covers a far ally once and waits while its aura lasts", function()
	local w = guard_env()
	local ally = {id = 2, x = 1100, y = 0, hp = 500}
	w.allies[2] = ally
	w.units = {{npc = {id = 9}, x = 2000, y = 0}}
	assert(not w.step({"crimson"}), "control: nobody attacked")
	w.shared.static_hits = {[9] = {source = w.units[1].npc, unit = ally, at = w.t}}
	assert(not w.step({"crimson"}), "control: shot from out of reach counted")
	w.units[1].x = 1500
	ally.boxed = true
	assert(not w.step({"crimson"}), "boxed ally guarded")
	ally.boxed = nil
	w.shared.static_hits[9].at = w.t
	w.ship = true
	assert(not w.step({"crimson"}), "guard interrupts a pending ship")
	w.ship = nil
	assert(w.step({"crimson"}), "shot already flying at an ally ignored")
	w.cd[101], w.t = 40, w.t + 3
	w.units[1].npc.attacking = true
	assert(not w.step({"robe", "crimson"}), "second guard stacked on the active aura")
	w.t = w.t + 6
	assert(w.step({"robe"}), "control: guard blocked after the aura ended")
end)

check("the fire robe is also spent on a pack or a boss inside its flame", function()
	local w = guard_env()
	for i = 1, 3 do w.units[i] = {npc = {id = 10 + i}, x = 600 + i, y = 0} end
	assert(not w.step({"crimson"}), "control: plain guard used without a threat")
	assert(w.step({"robe"}) and w.cast[1] == "robe", "flame ignored on a pack")
	w = guard_env()
	w.units[1] = {npc = {id = 11}, x = 600, y = 0}
	assert(not w.step({"robe"}), "control: flame spent on one creep")
end)

check("Crystal Maiden rooted in her steered field keeps casting and shooting", function()
	local w = {mode = "cast"}
	local env = {plates = {}, run = {}, shared = {}, TAG = "bot", ui = {exp_tactics = {Get = no}, items = {Get = yes}}, log = no, spell_user_enabled = yes, backstage_open = no, set_task = no, attack_interval = function() return 1 end, attack_point = function() return 0.3 end,
		PILOT = {combat_spell_ok = yes, brain_item_ok = yes}, target_in_range = function() return w.target end, Enum = {ModifierState = {}},
		ext = {control_locked = no, enabled = no, attack_clock = function() return false, true end, pt_on_cast = no, elite_finish = no,
			swing_order = function(_, npc) w.shot = npc w.env.run.swing = {release = 11} return true end},
		Entity = {IsAlive = yes, GetAbsOrigin = function() return vec(0, 0) end}, NPC = {GetAttackRange = function() return 600 end, GetAttackRangeBonus = zero, HasState = no, IsChannellingAbility = no},
		fight = {engage_radius = {}, cm_field_actions = function() return w.free ~= false end, cm_field_steers = function() return w.fixed ~= false end, cm_riding = no,
			enemies = function() return {{npc = "mob", x = 300, y = 0}} end, context = function() return {} end, dist = d2,
			hero_brain_step = function(_, ctx) w.no_dash = ctx.no_dash return w.mode == "cast", 0.3 end, cm_hold_steer = function(t) w.hold = t end}}
	w.env = env
	fragment("function plates.cm_field_step(", "\nfunction selfplay.OnUpdate()", env)
	assert(env.plates.cm_field_step("cm", 10) and w.hold > 10.3 and w.no_dash and env.run.next_order > 10.3, "spell not cast inside the field")
	env.run, w.mode, w.target = {}, "none", {npc = "mob", x = 300, y = 0}
	assert(env.plates.cm_field_step("cm", 10) and w.shot == "mob" and w.hold == 11, "no attack inside the field")
	w.free, w.shot = false, nil
	assert(not env.plates.cm_field_step("cm", 12) and not w.shot, "control: acts without a free cast")
	w.free, w.fixed = true, false
	assert(not env.plates.cm_field_step("cm", 12), "control: mobile field taken from the usual fight")
end)

check("a boss that only casts does not make a route crowded", function()
	local env = {plates = {}}
	fragment("function plates.crowded_route(", "\nfunction plates.evade_at_gate(", env)
	local a, b = {x = 300, y = 0, big = true}, {x = 400, y = 0}
	assert(env.plates.crowded_route(vec(0, 0), {a, b}, vec(600, 0), 0.4), "control: blocked route is free")
	a.caster_boss = true
	assert(not env.plates.crowded_route(vec(0, 0), {a, b}, vec(600, 0), 0.4), "caster boss blocks the route")
end)

check("a sturdy melee hero keeps hitting a pack that makes a frail one step out", function()
	local function fights(hero, careful, hp, n, ranged)
		local w = step_env({hero = hero, ranged = ranged or false, hp = hp or 0.44, limit = 3.5, careful = careful})
		local pack = {}
		for i = 1, n or 5 do pack[i] = w.unit("m" .. i, 100 * math.cos(i * 1.25), 100 * math.sin(i * 1.25)) end
		w.step(pack)
		return w.sent[1] ~= nil and w.sent[1].kind == ATTACK
	end
	assert(fights("axe"), "Axe left the pack at half health")
	assert(not fights("ursa"), "control: a frail melee hero stays in the pack")
	assert(not fights("axe", true), "control: the careful style no longer pulls back")
	assert(fights("ursa", false, 0.5), "a melee hero leaves the pack at half health")
	assert(fights("sniper", false, 0.5, 2, true), "a ranged hero runs from two mobs at half health")
	assert(not fights("sniper", false, 0.42, 2, true), "control: a badly hurt ranged hero stays")
	assert(not fights("sniper", true, 0.5, 2, true), "control: the careful style no longer pulls back at half health")
end)

check("a melee tank is measured by health, armor, level and difficulty", function()
	local armor, level = 0, 20
	local env = {ext = {}, hero_key = function(h) return h end, STATS = {}, Entity = {GetMaxHealth = function() return 1700 end},
		NPC = {IsRanged = no, GetPhysicalArmorValue = function() return armor end, GetCurrentLevel = function() return level end}}
	fragment("ext.DIFF_TABLE = {", "function ext.attackable(target)", env)
	local tank, tiers = env.ext.is_true_tank, env.ext.DIFF_TABLE
	assert(not tank("axe", tiers[1]), "bare health is enough")
	armor = 10
	assert(tank("axe", tiers[1]) and not tank("axe", tiers[5]) and not tank("ursa", tiers[1]), "armor or difficulty ignored")
	level = 1
	assert(tank("axe", tiers[3]), "early levels use the late threshold")
end)

check("the main loop thinks twice as often next to enemies and lets a sent field start", function()
	local w = {near = {}, cleared = 0}
	local env = {t = 10, hero = "H", alive = true, globe = false, wheels = false, combo_held = no, backstage_open = no, wants = no, spot = {}, shared = {}, plates = {},
		run = {next_think = 0, _is_cm = true}, ui = {fight = {Get = yes}, debug = {Get = no}, exp_tactics = {Get = no}}, PILOT = {yielding = no},
		fight = {cm_field_pending = function() return w.pending end, cm_clear_field = function() w.cleared = w.cleared + 1 end, cm_field_active = no, meteor_wait = no, enemies = function() return w.near end},
		NPC = {GetUnitName = function() return "npc_dota_hero_axe" end, IsChannellingAbility = no},
		Entity = {GetHealth = function() return 100 end, IsAlive = yes, GetAbsOrigin = function() return vec(0, 0) end}}
	local function tick()
		env.run.next_think = 0
		fragment("\t\telseif ui.fight:Get() and (NPC.IsChannellingAbility(hero) or fight.cm_field_active(hero)) then", "\n\tif run.jr then", env, "", "local t = t\ndo\n if false then\n")
		return env.run.next_think
	end
	assert(math.abs(tick() - 10.1) < 1e-9, "control: quiet step")
	w.near[1] = {}
	assert(math.abs(tick() - 10.05) < 1e-9, "slow step next to an enemy")
	env.run.in_airlock = true
	assert(math.abs(tick() - 10.1) < 1e-9, "control: fast step in the airlock")
	w.pending = true
	assert(tick() == 0 and w.cleared == 3, "the hero acts before the field starts")
end)

if #failed > 0 then error(#failed .. " failed:\n" .. table.concat(failed, "\n")) end
print("r60 combat OK")
