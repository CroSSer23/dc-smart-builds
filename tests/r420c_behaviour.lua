local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function span(first, last)
	local i = assert(src:find(first, 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return i, j
end
local function cut(first, last)
	local i, j = span(first, last)
	return src:sub(i, j - 1)
end
local function fragment(first, last, env, tail, head)
	return assert(load((head or "") .. cut(first, last) .. (tail or ""), "r420c", "t", setmetatable(env, {__index = _G})))()
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local function toggle(v) return {Get = function() return v end} end
local V = {}
V.__index = V
V.__sub = function(a, b) return setmetatable({x = a.x - b.x, y = a.y - b.y, z = 0}, V) end
function V:Length2D() return math.sqrt(self.x * self.x + self.y * self.y) end
local function vec(x, y, z) return setmetatable({x = x, y = y, z = z or 0}, V) end
local function has(text) return src:find(text, 1, true) ~= nil end

check("item 1/13: survival clock is the raw phase_left and bonus rooms never hold", function()
	local body = cut("\tlocal exit_priority = want_exit or roshan_live\n", "\t\tif not free_wave then\n")
	local env = {want_exit = false, roshan_live = false, open = false, run = {encounter = "combat_3_x"}, hero = "h",
		ui = {objectives = toggle(true), fight = toggle(true)}, wants = function(k) return k == "Survive" end,
		phase_left = function() return 20 end, exit_spot = function() return vec(0, 2400) end}
	local fn = assert(load("local free_wave\n" .. body .. "end\nreturn free_wave, wave_exit, is_bonus_closed, left_seen", "surv", "t", setmetatable(env, {__index = _G})))
	local fw, we, closed = fn()
	assert(fw == false and we and we.y == 2400 and closed == false, "timed wave with an exit is not a hold")
	env.phase_left = function() return nil end
	fw = fn()
	assert(fw == true, "control: no clock is a free wave")
	env.run.encounter, env.phase_left = "bonus_globe", function() return 20 end
	fw, we, closed = fn()
	assert(closed == true and fw == nil and we == nil, "closed bonus room took the hold branch")
	assert(not has("if left then left = left + 10 end") and not has("run.free_wave ="), "+10 shift or run.free_wave still present")
end)

check("item 2: barrier opening resets shop and nav state once", function()
	local run = {in_airlock = true, talk_watch = {}, path = {}, talked = {[5] = "timeout", [6] = "done"}, wall_version = 2}
	local left
	local env = {run = run, phase_left = function() return left end, ext = {shop_working = no}, set_task = no,
		now = function() return 30 end, log = function() end, hero = "h", fight = {heroes = function() return {"h", "a"} end},
		Entity = {GetTeamNum = function() return 2 end}, NPC = {IsHero = yes, IsIllusion = no}}
	local fn = fragment("local function airlock_step(hero)\n", "\tlocal function in_this_room(n)", env, "return waiting_barrier\nend\nreturn airlock_step")
	left = nil
	assert(fn("h") == true and run.airlock_clock_seen == false, "waiting for the barrier with an ally")
	assert(run.talk_watch and run.talked[5] == "timeout", "control: no reset before the clock")
	left = 40
	assert(fn("h") == false and run.airlock_clock_seen == true and run.airlock_open_at == 30)
	assert(run.talk_watch == nil and run.path == nil and run.talked[5] == nil and run.talked[6] == "done" and run.wall_version == 3)
	assert(next(run.shop_timeout_at) == nil and next(run.talk_retries) == nil)
end)

check("item 9: active shop work keeps the airlock on the shop task", function()
	local task
	local run = {in_airlock = true}
	local env = {run = run, phase_left = function() return 20 end, ext = {shop_working = function() return {} end},
		set_task = function(k) task = k end}
	local fn = fragment("local function airlock_step(hero)\n", "\tlocal waiting_barrier = false", env, "return false\nend\nreturn airlock_step")
	assert(fn("h") == true and task == "shop")
	env.phase_left = function() return 6 end
	task = nil
	assert(fn("h") == false and task == nil, "control: last 8 s ignore the shop heartbeat")
end)

check("item 9: shop heartbeat stamps and expires", function()
	local sh = {}
	local env = {shared = sh, os = {clock = function() return 10 end}}
	local work = fragment("function ext.shop_working(ent)", "function ext.shop_early_close(", env, "return ext.shop_working", "local ext = {}\n")
	assert(work() == nil)
	sh.shop_work = {at = 9, started = 5, ent = 7}
	assert(work(7) == sh.shop_work and work() == sh.shop_work)
	assert(work(8) == nil, "other shopkeeper")
	sh.shop_work.at = 6
	assert(work(7) == nil, "stale heartbeat")
	local B = {}
	local buyer = {visit = 3}
	local env2 = {B = B, buyer = buyer, dialog = {entindex = 7}, __require = function() return sh end}
	fragment("function B.shop_heartbeat(t)", "local function auto_buy()", env2)
	sh.shop_work = nil
	local a = B.shop_heartbeat(20)
	assert(a and a.visit == 3 and a.ent == 7 and a.started == 20 and sh.shop_active_at == 20)
	assert(B.shop_heartbeat(21) == a and a.at == 21, "same visit keeps the record")
	buyer.done = true
	assert(B.shop_heartbeat(22) == nil, "control: finished buyer stops")
	assert(has("run.bex_mobile_next = nil\n\tshared.shop_work = nil"), "session reset keeps the heartbeat")
end)

check("item 3: shop retry after timeout waits 6 s and is limited", function()
	local body = cut("\t\tlocal has_timed_out_shop = false\n", "\t\tif npc and plates.watch_approach(hero, npc, \"shopkeeper\") then")
	assert(body:find("tries < 3 and since_to >= 6.0", 1, true) and body:find("log(\"shop: retry shopkeeper\"", 1, true))
	assert(has("local max_total = waiting_barrier and 55 or 18") and has("local max_stall = waiting_barrier and 50 or 10"))
	assert(has("run.shop_timeout_at[idx] = t"))
	assert(has("elseif run.in_airlock and not has_timed_out_shop and (now() - (run.airlock_at or now())) < 18 then"))
end)

check("item 4/5/6: skip_loot gates every airlock loot branch and bonus chest range is 1400", function()
	assert(has("local skip_loot = run.al_suspect or NPC.HasModifier(hero, PLATE) or (al_left and al_left <= 15)"))
	assert(has("(required and not run.al_suspect) or (not skip_loot and run.in_airlock and run.objectives.OpenEliteChest == nil"))
	assert(has("end, required and 4200 or 3200)"))
	assert(has("local bc_range = (#r_al >= 2) and 1400 or 2600") and not has("(#r_al >= 2) and 900 or 2600"))
	assert(has("if not skip_loot and run.in_airlock and (now() - (run.airlock_at or now())) < 70 then\n\t\tlocal extra = pick_room_npc("))
	assert(has("if not next(run.shop_finishes or {}) and run.objectives.GoShopping == nil"))
end)

check("item 7: crate interaction returns the attack result and records the elite chest site", function()
	local env = {ELITE_CHEST = "npc_dota_dark_carnival_elite_chest", run = {in_airlock = true}, now = function() return 9 end, set_task = no, NPC = {GetUnitName = function(n) return n.name end},
		Entity = {GetAbsOrigin = function(n) return n.p end}, plates = {watch_approach = yes}, walk_to = no,
		I = {chest_available = yes, begin = function() return "begun" end}}
	local hero = {p = vec(0, 0)}
	local result = true
	env.attack = function() return result end
	fragment("function I.chest(hero, target)", "\treturn I.begin(hero, target, \"chest\")\nend", env, "\treturn I.begin(hero, target, \"chest\")\nend\n")
	local crate = {name = "npc_dota_crate", p = vec(50, 0)}
	assert(env.I.chest(hero, crate) == true)
	result = false
	assert(env.I.chest(hero, crate) == false, "failed attack reported as progress")
	local elite = {name = "npc_dota_dark_carnival_elite_chest", p = vec(30, 0)}
	assert(env.I.chest(hero, elite) == "begun" and env.run.chest_site and env.run.chest_site.at == 9)
	env.run.chest_site, env.run.in_airlock = nil, false
	env.I.chest(hero, elite)
	assert(env.run.chest_site == nil, "control: stage chest is not an airlock site")
	assert(has("if issued ~= true or redirected or not Entities.Contains(npc) then return false end"))
end)

check("item 8: chest before shop needs a fresh chest and a drop", function()
	local drop = {kind = "life"}
	local picked
	local run = {airlock_at = 5, in_airlock = true, chest_opened = 10, shop_finishes = {}}
	local env = {run = run, ui = {objectives = toggle(true)}, NPC = {IsChannellingAbility = no, IsStunned = no},
		plates = {chest_drop = function() return drop and "orb", drop end, approach_pickup = function() picked = true end},
		phase_left = function() return 30 end, ext = {loot_unsafe = no}, fight = {enemies = function() return {} end},
		Entity = {GetAbsOrigin = function() return vec(0, 0) end}, log = no, net = {pick_option = no}, shared = {},
		Config = {WriteString = no}}
	local fn = fragment("function ext.chest_before_shop(hero, d, t, sd)", "local function handle_dialog(hero)", env, "return ext.chest_before_shop")
	assert(fn("h", {opened = 14, entindex = 3}, 15, "") == true and picked and run.chest_detour == 5)
	run.chest_detour, picked = nil, nil
	assert(fn("h", {opened = 14, entindex = 3}, 25, "") == false, "chest opened over 12 s ago")
	drop = nil
	assert(fn("h", {opened = 14, entindex = 3}, 15, "") == false, "control: nothing dropped")
end)

check("item 10: unsafe loot clears the chest state", function()
	local run = {task = "chest", chest_watch = {}, chest_stick = {}, chest_loot_until = 30, pickup_watch = {}}
	local env = {run = run, hp_frac = function() return 0.3 end, crowd_weight = function() return 5 end, engage_limit = function() return 3 end}
	local fn = fragment("function ext.loot_unsafe(hero, near)", "function ext.can_break_crate(", env, "return ext.loot_unsafe", "local ext = {}\n")
	assert(fn("h", {1}) == true and run.chest_watch == nil and run.chest_stick == nil and run.chest_loot_until == nil)
	assert(fn("h", {}) == false, "control: nobody near")
	assert(has("local unsafe_loot = ext.loot_unsafe(hero, fight.enemies(hero, pos, 650))"))
end)

check("item 11: crate breaking respects boss stages, the clock and a pending ship", function()
	local ship = false
	local env = {fight = {kk_ship_pending = function() return ship end}, TAG = "t"}
	local fn = fragment("function ext.can_break_crate(", "function ext.has_relic(", env, "return ext.can_break_crate", "local ext = {}\n")
	assert(fn("h", false, 20) == true and fn("h", false, nil) == true)
	assert(fn("h", true, 20) == false and fn("h", false, 12) == false)
	ship = true
	assert(fn("h", false, 30) == false)
	assert(has("if mcrate and ext.can_break_crate(hero, is_boss_stage) then"))
	assert(has("if far_crate and ext.can_break_crate(hero, is_boss_stage) and"))
end)

check("item 12: optional and escort gates use escort_active", function()
	assert(has("local escort_live = spot.escort_active(hero) ~= nil"))
	assert(has("if not unsafe_loot and opt_time_ok and ui.optional:Get() and optional_safe(hero) and optional_step(hero) then return true end"))
	assert(has("function spot.escort_active(hero)"))
end)

check("item 14: watchdog resets on attacks and stage change, nudge clears nav stick", function()
	local body = cut("\tlocal enc_now = (run.encounter or \"\"):lower()\n", "\t\t\trun.next_order = 0\n")
	assert(body:find("local moving = NPC.IsAttacking(hero) or fight.busy(hero)\n", 1, true), "running is not progress")
	assert(body:find("wd.stage ~= run.stage_start_at", 1, true) and body:find("t < wd.since", 1, true))
	assert(body:find("not ext.busy_at_rest(hero, t)", 1, true) and body:find("ROPE_WALKING", 1, true))
	assert(body:find("run.nav_stick, run.path_estimate, run.walk_detour = nil, nil, nil", 1, true))
end)

check("item 15: quiet curtain walks to a forward ally or the arena", function()
	local walked, task
	local env = {open = false, is_brawl = false, quiet_no_enemies = true, wants = function(k) return k == "DefeatBoss" end,
		is_boss_stage = false, run = {objectives = {}, stage_start_pos = vec(0, 0)}, shared = {}, now = function() return 5 end,
		pos = vec(0, 0), hero = "h", plates = {ally_info = function() return {{pos = vec(900, 0)}} end},
		set_task = function(k) task = k end, walk_to = function(p) walked = p end, hint_spot = function() end,
		spot = {arena_center = function() return vec(0, 600) end}, GridNav = {}, Vector = vec}
	local fn = assert(load(cut("\tlocal curtain_quiet = (not open)", "\tif wants(\"DefeatBoss\") and #fight.enemies(hero, pos, 3200) == 0") .. "return false",
		"curtain", "t", setmetatable(env, {__index = _G})))
	assert(fn() == true and walked.x == 900 and task == "approach")
	env.plates.ally_info = function() return {} end
	assert(fn() == true and walked.y == 600, "arena center fallback")
	env.open = true
	walked = nil
	assert(fn() == false and walked == nil, "control: open gate is not a curtain")
	assert(has("run.curtain_opened_at = run.stage_start_at"))
end)

check("item 16/17: optional pause after opening and boss heal cooldown", function()
	assert(has("if not run.opt_open_since then run.opt_open_since = now() end"))
	assert(has("run.boss_pickup_cd = t_bp + 2.2") or has("run.boss_pickup_cd ="))
	assert(has("run.boss_pickup_cd, run.opt_open_since, run.curtain_opened_at, run.chest_site, run.chest_opened, run.bex_check_at = nil"))
end)

check("item 18: stale plate peers near the stage start are ignored for 8 s", function()
	local body = cut("\t\tlocal valid_rpeers = rpeers\n", "\t\tif #valid_rpeers > 0")
	local function run_it(age, d)
		local env = {open = false, wants = no, rpeers = {{pos = vec(d, 0)}}, now = function() return 10 + age end,
			run = {stage_start_at = 10, stage_start_pos = vec(0, 0)}}
		return assert(load(body .. "return valid_rpeers", "vr", "t", setmetatable(env, {__index = _G})))()
	end
	assert(#run_it(3, 300) == 0, "peer still on the old exit plate")
	assert(#run_it(3, 1200) == 1 and #run_it(9, 300) == 1, "control: far peer or old stage")
end)

check("item 19: boss hunt ignores far stragglers and uses 12 s fresh window", function()
	assert(has("local fresh_stage = (t_now - (run.stage_start_at or 0)) < (is_boss_stage and 12.0 or 7.0)"))
	assert(has("if is_boss_stage and not is_b_far and du > 1400 and (fresh_stage or not live_boss) then"))
	assert(has("elseif is_boss_stage and team_hm and my_team_d and my_team_d > 750"))
	assert(has("if not behind_prev and (free_wave or not hold or fight.dist(hold.x, hold.y, u.x, u.y) <= (hunt_reach or 1800)) then"))
end)

check("item 20: Largo positions while singing", function()
	assert(has("function spot.largo_position(hero, units, pos, goal, anchor, t, hp, defending)"))
	assert(has("return spot.largo_position(hero, units, pos, goal, anchor, t, hp)"))
	assert(has("and spot.largo_position(hero, {}, pos, nil, nil, t_now, hp) then return true end"))
	local moved
	local run = {encounter = "r", last_move = nil}
	local env = {run = run, spot = {active = false, point_hazard = function() return 0 end, point_inside = yes},
		fight = {largo_support = function() return {allies = {}, radius = 780} end,
			nearest = function(_, _, u) return u[1] end, dist = function(ax, ay, bx, by) return math.sqrt((ax - bx) ^ 2 + (ay - by) ^ 2) end},
		walkable = yes, clear_line = yes, Vector = vec, set_task = no,
		move_to = function(p) moved = p run.last_move = {pos = p, sent_t = 5} end}
	fragment("function spot.largo_position(", "\nend\n", env, "\nend\n")
	local units = {{x = 120, y = 0, reach = 150}}
	assert(env.spot.largo_position("h", units, vec(0, 0), nil, nil, 5, 0.9) == true and moved and moved.x < 0, "did not step away from a melee creep")
	moved = nil
	assert(env.spot.largo_position("h", {}, vec(0, 0), nil, nil, 7, 0.9) == false and not moved, "control: nothing to position against")
end)

check("item 21: Bex Howling Mass and Curse Whistle", function()
	assert(has("if run._is_bex and ui.fight:Get() and t >= (run.bex_mobile_next or 0)"))
	assert(has("local sent, cp = fight.bex_step(hero, ctx)"))
	assert(has("and now() >= (run.bex_check_at or 0) and (phase_left() or 0) > 12 and fight.has_relic(hero, \"curse_whistle\") then"))
end)

check("item 22: ally projectile reservation deprioritises covered creeps", function()
	local env = {Entity = {IsEntity = yes, IsNPC = yes, GetTeamNum = function(e) return e.team end, IsAlive = yes, IsDormant = no,
		GetAbsOrigin = function(e) return e.p end, GetHealth = function(e) return e.hp end, GetIndex = function(e) return e.idx end},
		NPC = {IsHero = function(e) return e.hero == true end, IsIllusion = no, IsVisible = yes, GetMinDamage = function() return 60 end,
			GetBonusDamage = function() return 0 end, GetArmorDamageMultiplier = function() return 1 end},
		Entities = {Contains = yes}, __require = function() return {is_double = no} end,
		dist2d = function(ax, ay, bx, by) return math.sqrt((ax - bx) ^ 2 + (ay - by) ^ 2) end}
	local team = {target_score = function() return 100 end}
	env.team = team
	fragment("local pending, pending_count, last_launch = {}, 0, nil\n", "function team.should_yield_hp_orb(", env)
	local me = {team = 2, hero = true, p = vec(0, 0)}
	local ally = {team = 2, hero = true, p = vec(0, 0)}
	local a = {team = 3, p = vec(300, 0), hp = 40, idx = 1}
	local b = {team = 3, p = vec(300, 50), hp = 40, idx = 2}
	local ua, ub = {npc = a, hp = 40}, {npc = b, hp = 40}
	assert(team.priority_target({ua, ub}, 10) == ua, "control: lower index first")
	team.ally_shot(me, {isAttack = true, moveSpeed = 1200, source = ally, target = a}, 10)
	assert(team.covered(ua, 10.1) and not team.covered(ub, 10.1))
	assert(team.priority_target({ua, ub}, 10.1) == ub, "covered creep still preferred")
	assert(not team.covered(ua, 10.5), "reservation outlived the impact")
	team.ally_shot(me, {isAttack = true, moveSpeed = 1200, source = me, target = b}, 11)
	assert(not team.covered(ub, 11.1), "own shot reserved")
	assert(has("TEAM.ally_shot(Heroes.GetLocal(), data, now())"))
end)

check("item 23: revive waits while the cast is pending", function()
	local run = {}
	local env = {run = run}
	local fn = fragment("function ext.revive_pending(t, fell)", "local function pick_revive(hero)", env, "return ext.revive_pending", "local ext = {}\n")
	assert(fn(10, vec(0, 0)) == false)
	run.revive_cast, run.revive_at = "exit", 10
	assert(fn(11, vec(0, 0)) == true and fn(12, vec(0, 0)) == false)
	run.revive_target = {from = vec(0, 0), to = vec(500, 0)}
	assert(fn(12, vec(480, 0)) == true and run.revive_target.moved == true, "moved body counts as landed")
	assert(fn(18, vec(480, 0)) == false, "control: 7.5 s cap")
end)

check("item 24/25: wave-box hold order and regroup clock", function()
	assert(has("best.stopped = order(ORDER.DOTA_UNIT_ORDER_HOLD_POSITION) ~= false"))
	assert(has("run.team_goal = TEAM.regroup(hero, pos, wave_exit, hold_left, run.encounter, now())"))
end)

check("item 26: boss coins are swept before the backstage rush", function()
	assert(has("boss_sweep"))
	assert(has("function plates.chest_drop(hero, left)"))
end)

assert(#failed == 0, #failed .. " failed:\n" .. table.concat(failed, "\n"))
print("r420c behaviour OK")
