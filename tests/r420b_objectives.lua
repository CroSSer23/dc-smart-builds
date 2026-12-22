local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function span(first, last)
	local i = assert(src:find(first, 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return i, j
end
local function fragment(first, last, env, tail, head)
	local i, j = span(first, last)
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "r420b", "t", setmetatable(env, {__index = _G})))()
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
local function toggle(v) return {Get = function() return v end} end
local HEAD = "return function()\n"
local V = {}
V.__index = V
V.__sub = function(a, b) return setmetatable({x = a.x - b.x, y = a.y - b.y, z = (a.z or 0) - (b.z or 0)}, V) end
function V:Length2D() return math.sqrt(self.x * self.x + self.y * self.y) end
local function vec(x, y, z) return setmetatable({x = x, y = y, z = z or 0}, V) end
local function rot(x, y) return {GetForward = function() return vec(x, y) end} end
local ORDER = {DOTA_UNIT_ORDER_MOVE_TO_POSITION = 1, DOTA_UNIT_ORDER_ATTACK_TARGET = 4, DOTA_UNIT_ORDER_CAST_NO_TARGET = 8}
local MOUNT = "modifier_dark_carnival_rolling_globe_on_ball"

local function globe_env(o)
	local clock, orders, notes = o.clock or 100, {}, {}
	local widget = {v = true}
	function widget.Get() return widget.v end
	function widget.Set(_, v) widget.v = v end
	local env = {
		side = {globe = {center = o.center or vec(0, 0)}, hazards = o.hazards or {}, rewards = {}, prune_fx = function() end},
		run = {on = true, minigame = true}, ORDER = ORDER, Vector = vec, now = function() return o.t or 10 end,
		ui = {enable = toggle(true), sideshows = toggle(true), native_games = toggle(o.native == true), debug = toggle(false)},
		Menu = {Find = function(...) local a = {...} return a[4] == "Main" and a[6] == "Rolling Globe Helper" and widget or nil end},
		Log = {Write = function(m) notes[#notes + 1] = m end},
		os = {clock = function() return clock end},
		order = function(kind, target, pos, ab, skip) orders[#orders + 1] = {kind = kind, pos = pos, ab = ab, skip = skip} return true end,
		fight = {heroes = function() return {} end}, sready = {find_room_origin = function() return o.center or vec(0, 0) end},
		log = function() end, Heroes = {GetLocal = function() return "hero" end}, Players = {GetLocal = function() return "pl" end},
		Entity = {GetAbsOrigin = function() return o.pos or vec(100, 0) end, IsAlive = yes, GetRotation = function() return o.rot or rot(1, 0) end},
		NPC = {IsStunned = no, HasModifier = function(_, m) return m == MOUNT end, GetAbility = function() return "dash" end},
		Ability = {IsCastable = yes},
	}
	fragment("do\nlocal GLOBE_DASH", "\nlocal function airlock_step(hero)", env)
	return env, orders, widget, notes
end

check("globe pilot drives the mounted hero with Umbrella help off", function()
	local env, orders, widget = globe_env({})
	env.side.drive_globe("hero", 10, nil)
	assert(#orders == 1 and orders[1].kind == ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION and orders[1].skip == true, "no roll order")
	assert(widget.v == false and env.side.globe.pilot ~= nil, "Umbrella Rolling Globe Helper not paused")
	env.side.release_globe()
	assert(widget.v == true and env.side.globe.pilot == nil, "helper not restored on release")
end)

check("globe pilot steers out of a bomb marker", function()
	local env, orders = globe_env({hazards = {[1] = {pos = vec(250, 0), r = 355, expires = 13, globe_marker = true}}})
	env.side.drive_globe("hero", 10, nil)
	assert(#orders == 1 and orders[1].pos.x < 100, "rolled toward the bomb: " .. tostring(orders[1] and orders[1].pos.x))
end)

check("negative: globe pilot releases far from the arena", function()
	local env, orders, widget = globe_env({pos = vec(5000, 0)})
	env.side.globe.center = nil
	env.side.drive_globe("hero", 10, nil)
	assert(#orders == 0 and widget.v == true and env.side.globe.pilot == nil, "drove outside the globe arena")
end)

check("Mad Dash needs a confirmed drift against facing", function()
	local env = globe_env({t = 10})
	local data = {order = ORDER.DOTA_UNIT_ORDER_CAST_NO_TARGET, ability = "dash", identifier = "umbrella_globe", npc = "hero"}
	assert(env.side.block_dash(data) == true, "foreign dash allowed without drift")
	env.side.globe.drift = {confirmed = true, hero = "hero", t = 9.95, fx = 1, fy = 0}
	assert(env.side.block_dash(data) == false, "confirmed drift still blocked")
	data.identifier = "dc_combo"
	env.side.globe.drift = nil
	assert(env.side.block_dash(data) == false, "negative: own combo dash blocked")
	local env2 = globe_env({native = true})
	assert(env2.side.block_dash({order = 8, ability = "dash", identifier = "x", npc = "hero"}) == false, "negative: native help blocked")
end)

check("drift sampling confirms after 0.16 s against facing", function()
	local px = 0
	local env = globe_env({})
	env.Entity.GetAbsOrigin = function() return vec(px, 0) end
	for i = 0, 4 do
		px = -6 * i
		env.side.sample_drift("hero", i * 0.06)
	end
	assert(env.side.globe.drift.confirmed == true, "drift not confirmed")
	env.run.minigame = false
	env.side.sample_drift("hero", 0.4)
	assert(env.side.globe.drift == nil, "negative: drift kept outside the minigame")
end)

check("sideshow globe branch calls the pilot only without Umbrella help", function()
	local function run_branch(native)
		local drives = {}
		local env = {
			side = {globe = {}, drive_globe = function(...) drives[#drives + 1] = {...} end},
			NPC = {GetAbility = function() return "dash" end, HasModifier = function(_, m) return m == MOUNT end, GetModifiers = function() return {} end},
			Entities = {Contains = yes}, Ability = {IsHidden = no, IsActivated = yes},
			Entity = {GetAbsOrigin = function() return vec(0, 0) end}, backstage_open = no, phase_left = function() return 30 end,
			plates = {clear_nav_cache = function() end}, sready = {}, set_task = function() end, shared = {},
			ui = {native_games = toggle(native)}, log = function() end,
		}
		local fn = fragment('\telseif kind == "globe" then\n', '\telseif kind == "rope" then\n', env,
			"\tend\n\treturn 'fell'\nend", "return function(hero, t)\n\tlocal kind = 'globe'\n\tif false then\n")
		return fn("hero", 10), drives
	end
	local r, drives = run_branch(false)
	assert(r == true and #drives == 1 and drives[1][1] == "hero" and drives[1][2] == 10 and drives[1][3] == "dash", "pilot not driven")
	r, drives = run_branch(true)
	assert(r == true and #drives == 0, "negative: drove under Umbrella help")
end)

check("mounted tick reaches the globe step without Umbrella help", function()
	local function tick(native)
		local steps = {}
		local env = {
			globe = true, hero = "hero", shared = {}, run = {}, side = {globe = {open = true}}, plates = {clear_nav_cache = function() end},
			phase_left = function() return nil end, set_task = function() end, log = function() end,
			ui = {sideshows = toggle(true), native_games = toggle(native)},
			sideshow_step = function(h, k) steps[#steps + 1] = k return true end,
		}
		fragment("\tif globe then\n\t\tshared.goal = nil\n", "\tif fight.void_phase and ext.void_phase_tick(hero, t) then return end", env,
			"\n\treturn 'fell'\nend", HEAD)()
		return steps
	end
	local steps = tick(false)
	assert(#steps == 1 and steps[1] == "globe", "globe step skipped while mounted")
	assert(#tick(true) == 0, "negative: globe step under Umbrella help")
end)

check("OnUpdate restores the helper when Umbrella help returns", function()
	local function upd(native)
		local calls = {retry = 0, release = 0}
		local env = {
			selfplay = {}, selfplay_on_update_body = function() end, ext = {}, Log = {Write = function() end},
			side = {globe = {pilot = {t = 10}}, retry_globe = function() calls.retry = calls.retry + 1 end,
				release_globe = function() calls.release = calls.release + 1 end},
			run = {on = true, minigame = true}, ui = {sideshows = toggle(true), native_games = toggle(native)},
			Heroes = {GetLocal = function() return "hero" end}, Entity = {IsAlive = yes}, now = function() return 10.1 end,
		}
		fragment("function selfplay.OnUpdate()", "\nfunction selfplay.OnPrepareUnitOrders(data)", env)
		env.selfplay.OnUpdate()
		return calls
	end
	local c = upd(true)
	assert(c.retry == 1 and c.release == 1, "helper kept paused under Umbrella help")
	c = upd(false)
	assert(c.retry == 1 and c.release == 0, "negative: live pilot released")
	assert(src:find("if in_mode() and side.block_dash(data) then return false end", 1, true), "dash guard not wired")
	assert(src:find("\tif not ui.native_games:Get() then side.sample_drift(hero, t) end", 1, true), "drift sampler not wired")
	assert(src:find("function side.reset_fx()\n\tif side.release_globe then side.release_globe() end", 1, true), "reset keeps the helper paused")
end)

check("globe bomb markers and impacts become hazards", function()
	local env = {side = {hazards = {}, rewards = {}, pads = {}, projs = {}, globe = {center = vec(0, 0, 100)}},
		run = {encounter = "bonus_rolling_globe"}, now = function() return 50 end, Vector = vec}
	fragment("function side.on_particle_destroy(data)", "\nfunction side.prune_fx(t)", env)
	env.side.rewards[7] = {kind = "bomb", pos = vec(10, 20, 300), land_pos = vec(15, 25, 100)}
	env.side.on_particle_destroy({index = 7})
	local h = env.side.hazards[7]
	assert(h and h.name == "globe_impact" and h.r == 355 and h.pos.x == 15, "bomb landing not tracked")
	env.side.hazards[8] = {pos = vec(1, 1), r = 355, expires = 60, globe_marker = true}
	env.side.on_particle_destroy({index = 8})
	assert(env.side.hazards[8] and math.abs(env.side.hazards[8].expires - 50.28) < 1e-6, "marker dropped at once")
	env.side.rewards[9] = {kind = "gold", pos = vec(1, 1, 120)}
	env.side.on_particle_destroy({index = 9})
	assert(env.side.hazards[9] == nil, "negative: gold drop made a hazard")
end)

local function farm_env(o)
	local orders, logs = {}, {}
	local units = o.units or {{npc = "creep", x = 100, y = 0, hp = 300, name = "npc_dota_creep"}}
	local env = {
		ui = {exit_farm = toggle(o.farm ~= false), fight = toggle(true), chicken = toggle(false)},
		fight = {brawl = false, largo_active = no, kk_ship_pending = no, enemies = function() return units end, dist = d2, elite = no},
		run = {objectives = {}}, shared = {}, spot = {active = false, point_hazard = zero}, TAG = "dc_selfplay",
		NPC = {IsStunned = no, IsChannellingAbility = no, GetMana = function() return 100 end, GetMaxMana = function() return 100 end,
			GetMoveSpeed = function(u) return u == "rosh" and 450 or 300 end, GetAttackRange = function() return 150 end,
			GetAttackRangeBonus = zero, IsAttacking = no, IsRunning = no, GetHullRadius = function() return 24 end},
		Entity = {GetAbsOrigin = function() return vec(0, 0) end, IsAlive = yes, IsDormant = no, IsEntity = yes},
		hp_frac = function() return o.hp or 0.9 end, clear_line = yes, Vector = vec,
		attack_point = function() return 0.3 end, attack_interval = function() return 1.4 end, face_time = function() return 0.1 end,
		order = function(kind, target) orders[#orders + 1] = {kind = kind, target = target} return true end, ORDER = ORDER,
		log = function(...) logs[#logs + 1] = {...} end, set_task = function(a, b) orders.task = a .. ":" .. b end,
		plates = {}, ext = {swing_note = function() end},
	}
	fragment("function plates.exit_farm(", "local function stage_step(", env, nil, "local plates = plates\n")
	return env, orders, logs
end

check("Farm Open Gate swings in place while Roshan is far", function()
	local env, orders = farm_env({})
	local route = {goal = vec(400, 0), phase = "approach", depth = -300}
	assert(env.plates.exit_farm("hero", route, "rosh", vec(-2600, 0), 10, nil) == true, "no farm at the open gate")
	assert(orders[1].kind == ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET and orders[1].target == "creep" and orders.task == "fight:exit farm", "no swing")
	assert(route.farm_at == 10 and env.run.swing and env.run.swing.target == "creep", "farm state not kept")
end)

check("negative: Farm Open Gate leaves on threat, Roshan, health or toggle", function()
	local route = function() return {goal = vec(400, 0), phase = "approach", depth = -300} end
	assert(farm_env({hp = 0.7}).plates.exit_farm("hero", route(), "rosh", vec(-2600, 0), 10) == false, "farmed below 75%")
	assert(farm_env({}).plates.exit_farm("hero", route(), "rosh", vec(-1500, 0), 10) == false, "farmed with Roshan close")
	assert(farm_env({farm = false}).plates.exit_farm("hero", route(), "rosh", vec(-2600, 0), 10) == false, "farmed with the toggle off")
	local big = {{npc = "brute", x = 100, y = 0, hp = 900, big = true}}
	assert(farm_env({units = big}).plates.exit_farm("hero", route(), "rosh", vec(-2600, 0), 10) == false, "farmed beside a big enemy")
	assert(farm_env({}).plates.exit_farm("hero", route(), "rosh", vec(-2600, 0), 10, 3) == false, "farmed past the phase timer")
end)

local boss_a, boss_b = span("\t\tlocal enc_c = (run.encounter or \"\"):lower()\n\t\tlocal is_boss_room_now", "\t\tlocal boss_just_died")
local BOSS_ROOM = src:sub(boss_a, boss_b - 1)
local function vest(o)
	local calls, logs = {}, {}
	local route = o.route or {phase = "approach", goal = vec(500, 0), depth = -300}
	local env = {
		plates = {exit_plan = function() return route end, exit_dodge_ctx = function() end,
			exit_farm = function(...) calls[#calls + 1] = {...} return o.farm == true end},
		hero = "hero", exit_goal = vec(500, 0), t_now = 10, run = {encounter = o.enc or "combat_2_trolls", objectives = {}, swing = {}},
		pos = vec(0, 0), roshan_live = true, roshan = "rosh", roshan_pos = vec(-2600, 0), open = true, fleft = 40,
		hp_frac = function() return 0.9 end, PILOT = {yielding = no}, log = function(...) logs[#logs + 1] = {...} end,
	}
	local r = fragment("local route = plates.exit_plan(hero, exit_goal, t_now)", "\t\tlocal past_threshold = route.phase", env,
		"\nreturn 'fell'\nend", HEAD .. BOSS_ROOM)()
	return r, calls, route, env, logs
end

check("open gate offers Farm Open Gate within 700 of the door", function()
	local r, calls = vest({farm = true})
	assert(r == true and #calls == 1 and calls[1][3] == "rosh" and calls[1][5] == 10 and calls[1][6] == 40, "farm branch missing")
	local r2, calls2, route2 = vest({enc = "combat_5_boss_ringmaster", farm = true})
	assert(r2 == "fell" and #calls2 == 0 and route2.farm_done == true, "negative: farmed in a boss room")
	local route3 = {phase = "approach", goal = vec(500, 0), depth = -300, farm_at = 8}
	local r3, _, _, env3, logs3 = vest({route = route3, farm = false})
	assert(r3 == "fell" and route3.farm_done == true and env3.run.swing == nil and logs3[1][1] == "exit farm ended", "farm end not logged")
end)

check("exit dodge context waits while farming", function()
	local probes = 0
	local env = {run = {backstage_since = 1}, Entity = {GetAbsOrigin = function() probes = probes + 1 return nil end},
		hp_frac = function() return 0.9 end, plates = {}}
	fragment("local function next_exit_turn(", "function plates.follow_exit_bend(", env)
	local ctx = {}
	env.plates.exit_dodge_ctx(ctx, "hero", vec(500, 0), {phase = "approach", farm_at = 5}, 10)
	assert(probes == 0 and ctx.exit_run == false, "dodger got the exit lane while farming")
	env.plates.exit_dodge_ctx(ctx, "hero", vec(500, 0), {phase = "approach", farm_at = 5, farm_done = true}, 10)
	assert(probes == 1, "negative: finished farm still mutes the exit context")
end)

local function boost(o)
	local casts = {}
	local env = {
		Entity = {IsAlive = yes, GetRotation = function() return o.rot or rot(1, 0) end},
		NPC = {IsStunned = no, IsChannellingAbility = no, GetMana = function() return 200 end, HasState = no, HasModifier = no,
			GetItem = function(_, nm) return nm == "item_dc_force_boots" and "fb" or nil end, GetAbility = function() return nil end},
		Ability = {IsCastable = yes, GetCooldown = zero, GetName = function() return "item_dc_force_boots" end, GetLevel = function() return 1 end,
			GetLevelSpecialValueFor = zero, GetBehavior = function() return 8 end, IsPassive = no, GetCastRange = function() return 1200 end,
			CastTarget = function(ab, target) casts[#casts + 1] = {ab, target} return true end,
			CastNoTarget = function(ab) casts[#casts + 1] = {ab} return true end, CastPosition = function() return true end},
		Enum = {ModifierState = {MODIFIER_STATE_MUTED = 1, MODIFIER_STATE_SILENCED = 2}},
		shared = {}, run = {exit_route = {step = 1}}, ext = {enabled = no}, ui = {items = toggle(true), fight = toggle(true)},
		plates = {door_through_pt = function() return vec(900, 0) end, blink_safe = yes}, PILOT = {yielding = no},
		stalled = function() return o.stalled == true end, spot = {landing_safe = function() return o.unsafe ~= true end},
		fight = {item_buff_active = no, shukuchi = no, note_blink = function() end, enemies = function() return {} end,
			cast_delay = zero, nether_ward = no}, spell_user_enabled = yes, log = function() end, set_task = function() end, TAG = "dc_selfplay",
	}
	fragment("function plates.door_boost(", "function plates.exit_farm(", env, nil, "local plates = plates\n")
	return env.plates.door_boost("hero", vec(0, 0), vec(800, 0), o.dist or 800, 10), casts
end

check("Force Boots push toward the open door", function()
	local r, casts = boost({})
	assert(r == true and #casts == 1 and casts[1][1] == "fb" and casts[1][2] == "hero", "no Force Boots at 800 facing the door")
	r, casts = boost({dist = 400, stalled = true})
	assert(r == true and #casts == 1, "no Force Boots when stalled at the door")
end)

check("negative: Force Boots held facing away, close or into danger", function()
	local r, casts = boost({rot = rot(-1, 0)})
	assert(r == false and #casts == 0, "pushed away from the door")
	r, casts = boost({dist = 400})
	assert(r == false and #casts == 0, "pushed at 400 without a stall")
	r, casts = boost({unsafe = true})
	assert(r == false and #casts == 0, "pushed into an unsafe landing")
end)

check("outpost stays done after the team event until the stage changes", function()
	local run = {interaction = {kind = "outpost"}, encounter = "combat_1_posts", stage_start_at = 5, objectives = {}}
	fragment("\t\tif data.notification_type == 16 and tonumber(data.objective_type) == 5 then\n", '\t\t\tlog("outposts complete", run.encounter)',
		{data = {notification_type = 16, objective_type = 5}, run = run, __reset_pchan = function() end}, "end")
	local env = {run = run, NPC = {HasModifier = no, HasState = no, GetModifiers = function() return {} end},
		Enum = {ModifierState = {}}, Modifier = {GetName = function() return "" end}}
	local done = fragment("local function outpost_done(npc)", "\nlocal function carrying_crystal(hero)", env, "\nreturn outpost_done")
	assert(done({}) == true, "outpost picked again after the completion event")
	run.stage_start_at = 9
	assert(done({}) == true, "outpost key drops on a timestamp change without the stage reset")
	fragment("\t\trun.outposts_cleared, run.obj_done, run.outpost_abort_at", "\t\trun.pickup_watch, run.pickup_skip_temp", {run = run})
	assert(done({}) == false, "negative: next stage outpost still done")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r420b objectives OK")
