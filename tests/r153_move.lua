local file = assert(io.open(arg[1], "rb"))
local src = file:read("a"):gsub("\r\n", "\n")
file:close()
local function section(first, last)
  local start = assert(src:find(first, 1, true), first)
  return src:sub(start, assert(src:find(last, start + #first, true), last) - 1)
end
local function chunk(text, name, env)
  assert(load(text, name, "t", setmetatable(env, {__index = _G})))()
  return env
end

local vec = {}
vec.__index = vec
local function V(x, y, z) return setmetatable({x = x, y = y, z = z or 0}, vec) end
function vec.__sub(a, b) return V(a.x - b.x, a.y - b.y, a.z - b.z) end
function vec.__add(a, b) return V(a.x + b.x, a.y + b.y, a.z + b.z) end
function vec.__mul(a, k) return V(a.x * k, a.y * k, a.z * k) end
function vec:Length2D() return math.sqrt(self.x ^ 2 + self.y ^ 2) end
local on, off = {Get = function() return true end}, {Get = function() return false end}
local function yes() return true end
local function no() return false end
local hero, enemy = {name = "hero"}, {name = "enemy"}
local harp = {name = "item_harpoon"}
local origin = {[hero] = V(0, 0, 0), [enemy] = V(400, 0, 0)}
local casts = {}

local Ability = {
  GetLevelSpecialValueFor = function() return nil end, IsHidden = no, IsActivated = yes, GetLevel = function() return 1 end,
  IsCastable = yes, IsInAbilityPhase = no, GetCooldown = function() return 0 end, GetCastRange = function() return 600 end,
  GetCastPoint = function() return 0.1 end, GetTargetType = function() return 0 end, GetName = function(a) return a.name end,
  CastTarget = function(a, target) casts[#casts + 1] = {ab = a, target = target} return true end
}
local NPC = {
  HasState = no, GetMana = function() return 100 end, IsStunned = no, IsChannellingAbility = no, IsRunning = no,
  GetCastRangeBonus = function() return 0 end, IsRanged = no, GetUnitName = function(u) return "npc_dota_" .. u.name end,
  GetItem = function(_, name) return name == "item_harpoon" and harp or nil end, HasModifier = no,
  GetMoveSpeed = function() return 300 end, GetHullRadius = function() return 24 end
}
local Entity = {
  IsAbility = yes, IsAlive = yes, GetTeamNum = function(u) return u == hero and 2 or 3 end,
  GetAbsOrigin = function(u) return origin[u] end
}
local Enum = {ModifierState = {MODIFIER_STATE_ROOTED = 1, MODIFIER_STATE_TETHERED = 2, MODIFIER_STATE_SILENCED = 3,
  MODIFIER_STATE_MUTED = 4, MODIFIER_STATE_MAGIC_IMMUNE = 5}, ButtonCode = {KEY_MOUSE1 = 1, KEY_MOUSE2 = 2}}
local mouse2 = false
local Input = {IsKeyDown = function(k) return k == 2 and mouse2 end}

local srun, sclock = {}, 10
local state_env = chunk(section("function ext.yield_s()", "local function hero_restricted(hero)"), "state", {
  ext = {}, run = srun, shared = {}, ui = {dodge_yield = {Get = function() return 550 end}}, Input = Input,
  Enum = Enum, NPC = NPC, now = function() return sclock end
})
local player_driving = assert(state_env.shared.player_driving, "shared.player_driving is not defined")
assert(player_driving(hero) == false)
srun.hand = {hero = hero, at = 10, move = true, until_t = 10.55}
assert(player_driving(hero, 10.3) == true)
local running = true
NPC.IsRunning = function() return running end
assert(player_driving(hero, 11.0) == true)
running = false
assert(player_driving(hero, 11.0) == false and srun.hand == nil)
srun.hand = {hero = hero, at = 10, move = true, until_t = 10.55}
assert(player_driving(hero, 12.7) == false and srun.hand == nil)
mouse2 = true
assert(player_driving(hero, 20) == true)
mouse2 = false
NPC.IsRunning = no

local ORDER = {DOTA_UNIT_ORDER_MOVE_TO_POSITION = 1, DOTA_UNIT_ORDER_MOVE_TO_TARGET = 2, DOTA_UNIT_ORDER_ATTACK_MOVE = 3,
  DOTA_UNIT_ORDER_ATTACK_TARGET = 4, DOTA_UNIT_ORDER_STOP = 21, DOTA_UNIT_ORDER_HOLD_POSITION = 10,
  DOTA_UNIT_ORDER_CAST_NO_TARGET = 8, DOTA_UNIT_ORDER_CAST_TOGGLE = 9}
local orun = {on = true}
local yield_manual = false
local ext = {enabled = yes, dodge_ids = {}, block_orders = {}, yield_orders = {}, own_tags = {}, last_manual_prep = -10,
  safe_no_dodge = yes}
local oclock = 50
chunk(section("function ext.on_order(src, data)", "local function ext_clear_line("), "on_order", {
  ext = ext, run = orun, ui = {enable = on, yield_manual = {Get = function() return yield_manual end}}, shared = {},
  in_mode = yes, Heroes = {GetLocal = function() return hero end}, Players = {GetLocal = function() return nil end},
  Entity = Entity, NPC = NPC, Input = Input, Enum = Enum, ORDER = ORDER, TAG = "dc_selfplay", now = function() return oclock end,
  fight = {manual_chakram = function() end}, SHOPKEEPER = "shop"
})
ext.on_order("prep", {order = ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, npc = hero, identifier = ""})
assert(orun.hand and orun.hand.hero == hero and orun.hand.move == true, "manual move did not write run.hand")
assert(math.abs(orun.hand.until_t - 50.55) < 1e-9 and orun.manual_until == orun.hand.until_t)
orun.hand = nil
ext.on_order("prep", {order = ORDER.DOTA_UNIT_ORDER_STOP, npc = hero, identifier = ""})
assert(orun.hand and math.abs(orun.hand.until_t - 51.0) < 1e-9 and orun.hand.move == false)
orun.hand = nil
ext.on_order("prep", {order = ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, npc = hero, identifier = ""})
assert(orun.hand == nil, "attack needs Manual Override")
ext.on_order("prep", {order = ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, npc = hero, identifier = "dc_selfplay"})
assert(orun.hand == nil, "own tagged order")
ext.on_order("added", {order = ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, npc = hero, identifier = ""})
assert(orun.hand == nil, "added without MOUSE2")
ext.on_order("prep", {order = ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, npc = hero, identifier = "", queue = true})
assert(orun.hand == nil, "queued order")
yield_manual, orun.in_airlock = true, true
ext.on_order("prep", {order = ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, npc = hero, identifier = ""})
assert(orun.hand and math.abs(orun.hand.until_t - 52.6) < 1e-9, "backstage manual hold is 2.6 s")
yield_manual, orun.in_airlock = false, nil

local sent = false
local order_text = section("local function order(kind, target, pos, ability, skip_clip)", "local function move_to(pos, attack_move, skip_clip)")
local oenv = chunk(order_text .. "\nreturn_order = order", "order", {
  hero_and_player = function() return hero, {} end, shared = {player_driving = function() return true end},
  ORDER = {DOTA_UNIT_ORDER_PICKUP_RUNE = 99, DOTA_UNIT_ORDER_ATTACK_TARGET = 4}, now = function() sent = true return 0 end,
  ext = {mode = function() sent = true return 1 end}
})
assert(oenv.return_order(1, nil, V(1, 1)) == false and not sent, "bot order sent while the player is driving")
local asked
oenv.shared.player_driving = function(h) asked = h return false end
pcall(oenv.return_order, 1, nil, V(1, 1))
assert(sent and asked == hero, "order must go out when the player is not driving")

local dodger_pos = V(0, 0, 0)
local grapple_shared = {}
local mods = {
  ["assets.dc_shared"] = grapple_shared,
  ["assets.dc_hazard"] = {query = function() return {danger = 0} end, eval_segment = function() return {end_danger = 0} end,
    landing_in_light = yes},
  ["assets.dc_nav"] = {traversable_xyz = yes, wall_blocked_xy = no, nearby_trees = function() return {} end, tree_active = yes},
  ["assets.dc_fight"] = {live_target = yes, reflecting = no}
}
local function req(name) return assert(mods[name], name) end
local genv = chunk(section('__loaders["assets.dc_grapple"] = function()', '__loaders["assets.dc_dodger"] = function()'), "grapple", {
  __loaders = {}, __require = req, Ability = Ability, NPC = NPC, Entity = Entity, Enum = Enum
})
mods["assets.dc_grapple"] = genv.__loaders["assets.dc_grapple"]()

local D = {roshan_path = yes, manual_roshan = function() return nil end}
local enemies = {{npc = enemy, x = 400, y = 0}}
local sent_marks = {}
local denv = chunk(section("function D.grapple_exit(", "\nreturn D\nend\nlocal __modules"), "dodger_preview", {
  D = D, __require = req, NPC = NPC, collect_enemies = function() return enemies end, tick_scan = {},
  auto_latency = function() return 0.05 end, face_time = function() return 0 end, TIER_HEAVY = 2, last_escape_t = 0,
  can_cast_ab = yes, mark_sent = function(ab) sent_marks[#sent_marks + 1] = ab end, stall_streak = {n = 0, last_t = 0},
  DODGER_TAG = "dc_dodger", COL_ESC = 7
})
assert(D.grapple_exit(hero, dodger_pos, V(2000, 0, 0), 10, nil, harp, nil, "dc_selfplay") == false and #casts == 0,
  "an exit grapple with a goal must not pull to an enemy")
assert(type(D.harpoon_escape) == "function", "D.harpoon_escape is not ported")
local def = {gt = 10, ms = 300, hull = 24}
local q = {danger = 1, count = 1, min_tti = 0.6, primary = {sh = "circle", t = 2, cc = false}}
assert(D.harpoon_escape(hero, dodger_pos, def, q, 0.05, {safe = true}, 0.2) == false and #casts == 0,
  "a safe walk in time must win over Harpoon")
def.gt = 11
assert(D.harpoon_escape(hero, dodger_pos, def, q, 0.05, {safe = false}, 0.9) == true, "dodge Harpoon not cast")
assert(#casts == 1 and casts[1].ab == harp and casts[1].target == enemy, "dodge Harpoon must pull to the enemy")
assert(sent_marks[1] == harp and D.state == "escape" and D.last_reason == "harpoon" and D.active == true)
assert(D.last_preview and D.last_preview.gx == 150 and denv.last_move_x == nil)
def.gt = 11.05
assert(D.harpoon_escape(hero, dodger_pos, def, q, 0.05, {safe = false}, 0.9) == false and #casts == 1, "harp_at throttle")
def.gt = 12
local qt = {danger = 1, count = 1, min_tti = 0.6, primary = {sh = "tracking", t = 3}}
assert(D.harpoon_escape(hero, dodger_pos, def, qt, 0.05, {safe = false}, 0.9) == false, "tracking projectiles are not dodged by Harpoon")
q.precaution_only = true
assert(D.harpoon_escape(hero, dodger_pos, def, q, 0.05, {safe = false}, 0.9) == false)
q.precaution_only = nil
grapple_shared.player_driving = function() return true end
def.gt = 14
assert(D.harpoon_escape(hero, dodger_pos, def, q, 0.05, {safe = false}, 0.9) == false and #casts == 1,
  "no Harpoon while the player is driving")
grapple_shared.player_driving = nil
local renv = chunk(section("function D.reset()", "function D.set_preview(on)"), "dodger_reset", {D = D, shared = {}})
D.harp_at, D.intent = 13, "fight"
D.reset()
assert(D.harp_at == nil and D.intent == nil and renv.last_move_x == nil, "D.reset must clear harp_at and intent")
local head = section("local rush_door = ctx and ctx.rush_door == true", "local live_lat = auto_latency()")
local commit = {}
local ienv = {D = {intent = "fight", commit = commit}, ctx = {exit_x = 5}, def = {gt = 1}, stall_streak = {n = 3},
  stall_dirs = {1}, detour_side = 1, detour_until = 9, last_move_x = 4,
  HAZ = {safe_zones = function() return {} end, light_handoff = no}}
chunk(head, "dodge_intent", ienv)
assert(ienv.D.intent == "exit" and ienv.D.commit == nil and ienv.last_move_x == nil and ienv.stall_streak.n == 0
  and #ienv.stall_dirs == 0, "dodge step must reset when the objective switches between fight, light and exit")
ienv.D.commit, ienv.last_move_x = commit, 4
chunk(head, "dodge_intent", ienv)
assert(ienv.D.commit == commit and ienv.last_move_x == 4, "same objective keeps the dodge step")
local tick = section("if q.danger > 0 and not finishing_commit and not predictive_intercept", "local t_escape = t_reach + margin_s")
local harp_calls = 0
local tenv = {q = {danger = 1}, finishing_commit = false, predictive_intercept = false, items_allowed = true, can_walk = true,
  rush_door = false, ctx_reason = "ok", D = {harpoon_escape = function() harp_calls = harp_calls + 1 return true end,
  mirana_escape = no, force_escape = no, wheel_lift = no}}
local function harp_tick() return assert(load(tick .. "\nreturn 'walk'", "harp_tick", "t", setmetatable(tenv, {__index = _G})))() end
assert(harp_tick() == true and harp_calls == 1, "dodge tick must try Harpoon before the walk escape")
tenv.rush_door = true
assert(harp_tick() == "walk" and harp_calls == 1, "no Harpoon while rushing the door")

local exit_run = {encounter = "combat_8", hold = {}}
local exit_log = {}
local dodger_calls = {}
local brain_ok = true
local uenv = chunk(section("function plates.techies_depart(hero, goal, t, roshan)", "function plates.exit_bend("), "unjam", {
  run = exit_run, plates = {clear_line_wide = yes}, shared = {}, spot = {active = false, landing_safe = yes},
  ui = {items = on, fight = on}, NPC = NPC, Entity = Entity, Enum = Enum, Ability = Ability, GridNav = {IsTraversable = yes},
  World = false, hero_restricted = no, TAG = "dc_selfplay", hp_frac = function() return 1 end, ext = {pt_on_cast = function() end},
  PILOT = {brain_item_ok = function() return brain_ok end, spell_ok = yes},
  fight = {spell_silenced = no, busy = no}, log = function(...) exit_log[#exit_log + 1] = {...} end,
  __require = function(name)
    assert(name == "assets.dc_dodger")
    return {grapple_exit = function(_, pos, goal, t, rosh, h, claw, tag)
      dodger_calls[#dodger_calls + 1] = {goal = goal, harp = h, tag = tag}
      return {eta = 0.5, gain = 0.4, ab = h}
    end}
  end
})
local plates = uenv.plates
exit_run.interaction = {kind = "chest"}
assert(plates.grapple_exit(hero, V(0, 0), V(1500, 0), 20) == false and #dodger_calls == 0)
exit_run.interaction = nil
brain_ok = false
assert(plates.grapple_exit(hero, V(0, 0), V(1500, 0), 20) == false and #dodger_calls == 0)
brain_ok = true
assert(plates.grapple_exit(hero, V(0, 0), V(1500, 0), 20) == true)
assert(dodger_calls[1].goal.x == 1500 and dodger_calls[1].harp == harp and dodger_calls[1].tag == "dc_selfplay")
assert(math.abs(exit_run.grapple_next - 21.05) < 1e-9 and exit_run.next_order == 20 and exit_run.path == nil)
assert(plates.grapple_exit(hero, V(0, 0), V(1500, 0), 20.5) == false and #dodger_calls == 1, "grapple exit retry window")

local clone_ab = {name = "crystal_maiden_crystal_clone"}
local hb = {}
local cm_casts = {}
local fight = {cm_field_locks = no, cm_field_pending = no, cm_clone_pending = no, cm_riding = no, has_relic = no,
  enemies = function() return {} end, context = function(_, pack) return {units = pack, hp = 1} end,
  spell_silenced = no, busy = no}
function hb.find_ab(_, names) return names[1] == clone_ab.name and clone_ab or nil end
hb.ready_ok = yes
function hb.cast_pos(ab, x, y) cm_casts[#cm_casts + 1] = {ab = ab, x = x, y = y} return true end
chunk(section("\tlocal function clone_start(hero, ctx, allow_fn)", "\tfunction fight.cm_follow(hero, ctx, allow_fn)"), "cm", {
  fight = fight, hb = hb, NPC = NPC, Entity = Entity, Ability = Ability, Vector = V, MAGIC_IMMUNE = 5,
  GameRules = {GetGameTime = function() return 30 end}, ready = yes,
  CLONE = {"crystal_maiden_crystal_clone", "crystal_maiden_crystal_clone_dc"},
  NOVA = {"crystal_maiden_crystal_nova_dc", "crystal_maiden_crystal_nova"},
  value = function(_, _, fallback) return fallback end,
  dist = function(ax, ay, bx, by) return math.sqrt((ax - bx) ^ 2 + (ay - by) ^ 2) end,
  watch_clone = function() hb.cm_observe = {} end
})
assert(type(fight.cm_exit_run) == "function", "fight.cm_exit_run is not ported")
assert(type(plates.cm_depart) == "function", "plates.cm_depart is not ported")
uenv.fight.cm_exit_run = fight.cm_exit_run
exit_run._is_cm = true
exit_run.next_order = 0
assert(plates.cm_depart(hero, V(1000, 0, 0), 30, 1000, 4, false, false, nil, nil, true) == true, "CM door hop not used")
assert(#cm_casts == 1 and cm_casts[1].ab == clone_ab and math.abs(cm_casts[1].x - 275) < 1e-6 and math.abs(cm_casts[1].y) < 1e-6)
assert(hb.cm_observe.exit == true and exit_run.cm_depart.clone and math.abs(exit_run.cm_depart.hop_after - 31.15) < 1e-9)
assert(math.abs(exit_run.next_order - 30.455) < 1e-9 and exit_run.next_think == exit_run.next_order and exit_run.path == nil)
assert(plates.cm_depart(hero, V(1000, 0, 0), 30.2, 1000, 4, false, false, nil, nil, true) == true and #cm_casts == 1, "hold after hop")
exit_run.cm_depart, exit_run.next_order = nil, 0
assert(plates.cm_depart(hero, V(600, 0, 0), 40, 600, 4, false, false, nil, nil, true) == false and #cm_casts == 1,
  "wave exit keeps the hop for a long run")
exit_run._is_cm = false
exit_run.cm_depart = nil
assert(plates.cm_depart(hero, V(1000, 0, 0), 50, 1000, 4, false, false, nil, nil, false) == false and #cm_casts == 1)
exit_run._is_cm = true
exit_run.interaction = {}
assert(plates.cm_depart(hero, V(1000, 0, 0), 60, 1000, 4, false, false, nil, nil, false) == false and #cm_casts == 1)
exit_run.interaction = nil
local vest = section("plates.exit_bend(route, pos, exit_goal, t_now)", "local direct_safe = dist_exit <= 1100")
assert(select(2, vest:gsub("plates%.cm_depart%(hero, ", "")) == 3, "vestibule bend, door crossing and waypoint must try the CM hop")
local surv = section("local flood = flood_raw or run.exit_commit_until ~= nil", "if run._is_axe and eff_d > 410")
assert(surv:find("plates.cm_depart(hero, via, t_fl, eff_d, left - travel, left <= travel + 1.35, false, nil, units, true)", 1, true))
assert(src:find('run._is_cm = hkl:gsub("_dc$", "") == "crystal_maiden"', 1, true))

local fwd = {[enemy] = V(-1, 0, 0)}
local ienv = chunk(section("\tfunction fight.i3_unit_intent(ctx)", "\tfunction fight.i3_ctx(ctx, opts)"), "intent", {
  fight = {heroes = function() return {} end}, Entity = {GetTeamNum = function() return 2 end,
    GetRotation = function(u) return {GetForward = function() return fwd[u] end} end},
  NPC = {GetAttackRange = function() return 150 end, IsAttacking = no}, origin = function() return 0, 0 end
})
local boss = {npc = enemy, x = 600, y = 0, big = true}
local away = {npc = {}, x = 0, y = 300, prio_destroy = true}
ienv.fight.i3_unit_intent({hero = hero, units = {boss, away}})
assert(boss.fdot_me == 1 and away.fdot_me == 0, "fdot_me is not produced")
fwd[enemy] = V(0, 1, 0)
ienv.fight.i3_unit_intent({hero = hero, units = {boss}})
assert(boss.fdot_me == 0 and boss.closing == false)
assert(section("local function size_up(units, hero)", "\nend\n"):find("fight.i3_unit_intent({hero = hero, units = units})", 1, true),
  "size_up must classify facing/closing every tick")

local loop = section("\tlocal boss_tgt, boss_chase, target_ir = nil, nil, target", "\tlocal cog_add") .. "\n"
  .. section("\tlocal close_melee = 0\n\tfor _, u in ipairs(units) do", "\tif run.body_trapped_pos and")
local ls = {boss_prof = {life_stealer = true}, boss_state = {enraged = true, cast_r = 0, aura_r = 0}, hull = 48,
  fdot_me = 0.1, closing = false, x = 450, y = 0, reach = 400, threat = 3}
local imp = {x = 100, y = 0, reach = 120, threat = 1}
local function melee_env(list) return {
  units = list, hx = 0, hy = 0, ranged = true, range = 600 + 24, hp = 0.9, PILOT = {visible = yes}, spot = {is_boss_unit = no},
  fight = {dist = function(ax, ay, bx, by) return math.sqrt((ax - bx) ^ 2 + (ay - by) ^ 2) end},
  __require = function(name) assert(name == "assets.dc_hazard") return {ls_flank = function(d, dot, closing, hp)
    return d >= 400 and dot ~= nil and dot <= 0.20 and not closing and hp >= 0.55 end} end
} end
local lenv = chunk(loop .. "\nreturn_cm = close_melee", "close_melee", melee_env({ls, imp}))
assert(ls.rage_flank == true, "rage_flank is not produced")
assert(lenv.return_cm == 1, "a flanked enraged Lifestealer is not close melee pressure")
ls.fdot_me = 0.9
lenv = chunk(loop .. "\nreturn_cm = close_melee", "close_melee", melee_env({ls, imp}))
assert(not ls.rage_flank and lenv.return_cm == 4)
