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
	local env = {spot = {}, run = {}, shared = {}, NPC = {}, fight = {}, plates = {}}
	local calls = 0
	env.spot.resume_boss = function() calls = calls + 1 return true end
	local fn = fragment("\t\trun.breakout, run.body_jam = nil, nil\n\tend\n", "\tlocal shield = not (drain", env, "\nreturn 'flow' end",
		"return function(pending_attack, ready)\nif false then\n")
	assert(fn(true, true) == true and calls == 0, "running swing was interrupted")
	assert(fn(false, true) == true and calls == 1, "control: resume attack lost")
end)

if #failed > 0 then error(#failed .. " failed:\n" .. table.concat(failed, "\n")) end
print("r60 combat OK")
