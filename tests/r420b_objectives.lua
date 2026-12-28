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

check("the exit context waits while the hero stays at the open door", function()
	local env = {run = {}, Entity = {GetAbsOrigin = function() return vec(0, 0) end}, hp_frac = function() return 0.9 end, plates = {exit_approach = function() end}}
	fragment("local function next_exit_turn(", "function plates.exit_approach(", env, "\nplates.turn = next_exit_turn")
	env.next_exit_turn = env.plates.turn
	fragment("function plates.exit_dodge_ctx(", "function plates.follow_exit_bend(", env)
	local ctx = {}
	env.plates.exit_dodge_ctx(ctx, "hero", vec(500, 0), nil, 10)
	assert(not (ctx.exit_run or ctx.exit_lane or ctx.rush_door or ctx.exit_flow), "dodger got the exit lane while fighting")
	env.run.backstage_since = 1
	env.plates.exit_dodge_ctx(ctx, "hero", vec(500, 0), {phase = "approach", goal = vec(500, 0)}, 10)
	assert(ctx.exit_lane and ctx.rush_door and ctx.exit_flow, "negative: a leaving hero still has no exit context")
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
	fragment("function plates.door_boost(", "local function stage_step(", env, nil, "local plates = plates\n")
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
	fragment("\t\trun.outposts_cleared, run.obj_done, run.op_target", "\t\trun.pickup_watch, run.pickup_skip_temp", {run = run})
	assert(done({}) == false, "negative: next stage outpost still done")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r420b objectives OK")
