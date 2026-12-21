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
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "boss", "t", setmetatable(env, {__index = _G})))()
end
local function between(first, last)
	local i, j = span(first, last)
	return src:sub(i + #first, j - 1)
end
local function expr(code, env)
	return assert(load("return " .. code, "expr", "t", setmetatable(env, {__index = _G})))()
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local function zero() return 0 end
local function noop() end
local function d2(ax, ay, bx, by) return math.sqrt((ax - bx) ^ 2 + (ay - by) ^ 2) end
local function vec(x, y, z) return {x = x, y = y, z = z or 0} end

check("Cogliacci stays transforming while the room name is empty", function()
	local sh = {run_stage = "", run = {last_combat_room = "combat_15_cogliacci"}}
	local fight = {}
	fragment("function fight.transforming(npc, name, hp)", "function fight.elite(u)", {
		fight = fight, __require = function() return sh end, INVULNERABLE = 1,
		NPC = {HasModifier = function(_, m) return m == "modifier_dark_carnival_cogliacci_borrowed_time_fx" end, HasState = no},
		Entity = {GetHealth = function() return 5000 end, IsNPC = yes}, GameRules = {GetGameTime = zero},
	})
	assert(fight.transforming("cog", "npc_dota_boss_cogliacci") == true, "empty room after combat_15 ignored")
	sh.run_stage = "combat_15_cogliacci"
	assert(fight.transforming("cog", "npc_dota_boss_cogliacci") == true)
	sh.run_stage, sh.run.last_combat_room = "", "combat_3_frogs"
	assert(fight.transforming("cog", "npc_dota_boss_cogliacci") == false, "other rooms must not carry over")
	sh.run.last_combat_room = "combat_15_cogliacci"
	assert(fight.transforming("cog", "npc_dota_sven_automaton") == false, "only Cogliacci transforms")
end)

check("own-dodger switch is published and gates the order filter only when switched off", function()
	local mode = 1
	local shared = {}
	fragment("shared.dodger_custom = function()", "local DODGE_PATHS = {", {shared = shared, dmode_w = {Get = function() return mode end}})
	local line = between("function D.filter_order_core(hero, kind, target, pos, diff, context)\n", "\tif not check_context(hero, context)")
	local gate = assert(load("local shared, pos = ... " .. line .. " return 'run'", "gate", "t"))
	assert(gate(shared, "p") == "run", "custom dodger on must filter")
	mode = 0
	assert(gate(shared, "p") == "run", "Umbrella mode must keep the default filter")
	mode, shared.dodger_custom_off = 1, true
	assert(gate(shared, "p") == "allow", "custom dodger hotkey off must not run our filter")
end)

check("live interact orders set run.interaction", function()
	local function tick(run)
		return fragment("\tlocal t = now()\n\tif run.route_grid and t >= run.route_until then run.route_grid = nil end\n",
			"\tlocal hidx = Entity.GetIndex(hero)", {run = run, now = function() return 10 end}, "\nreturn run.interaction")
	end
	local cw = {npc = 1, until_t = 11.6, hp0 = 900, maxhp = 1000}
	assert(tick({channel_wait = cw}) == cw, "outpost channel not an interaction")
	local chest = {idx = 3, arrived = 9}
	assert(tick({chest_watch = chest}) == chest, "chest open not an interaction")
	assert(tick({channel_wait = {npc = 1, until_t = 10.45}}) == nil, "walking to the outpost is not an interaction")
	assert(tick({channel_wait = {npc = 1, until_t = 9, hp0 = 900}, chest_watch = {idx = 3, started = 9}}) == nil, "stale state kept")
end)

check("flamethrower casts register a static widening lane", function()
	local active = {}
	local reg = fragment("local function cast_spec(anm, ab)", "function H.on_unit_animation(data)", {
		H = {}, active = active, cast_seen = {}, TIER_LETHAL = 3, TIER_HEAVY = 2, MORPH = "dc_morph_", SONG = "dc_song",
		CAST_SKIP = {}, is_morph_spell = no, short_label = function(a) return a end,
		ent_forward = function() return 0, 1, true end,
		KV_ABILITIES = {
			dark_carnival_flamethrower = {t = 1, sh = "cone", dt = "magic", cp = 1, ch = 2, ang = 0.45, r = 750, dmax = 175},
			some_cone = {t = 1, sh = "cone", dt = "magic", cp = 0.5, r = 500, dmax = 100},
		},
	}, "\nreturn register_cast_hazard")
	local kv = {t = 1, sh = "cone", dt = "magic", cp = 1, ch = 2, ang = 0.45, r = 750, dmax = 175}
	assert(reg("clown", 7, vec(100, 200), "dark_carnival_flamethrower", kv, false, 10) == true)
	local h = active["flame:7"]
	assert(h and h.sh == "capsule" and h.static_beam and h.t_hit == 11 and h.dist == 750 and h.w == 195, "no flame lane")
	assert(h.ux == 0 and h.uy == 1 and h.x == 100 and h.dmax == 2100 and math.abs(h.ew - (195 + 750 * 0.17)) < 1e-6)
	assert(active["cast:7"] == nil, "flamethrower also left a cone")
	reg("clown", 7, vec(100, 200), "dark_carnival_flamethrower", kv, true, 10.2)
	assert(active["flame:7"] == h and h.t_hit == 0 and math.abs(h.ew - (195 + 750 * 0.4142)) < 1e-6, "channel not widened")
	assert(reg("clown", 8, vec(0, 0), "some_cone", {t = 1, sh = "cone", cp = 0.5, r = 500, dmax = 100}, false, 10) == true)
	assert(active["cast:8"] and active["cast:8"].sh == "cone" and active["flame:8"] == nil, "other cones changed")
end)

local function orbit(st, prof, ranged, hx)
	local spot = {active = false}
	fragment("function spot.boss_orbit_spot(b, hx, hy, z, units, buffer, range, ranged, t, ready)", "function spot.resume_window(hero, t)", {
		spot = spot, run = {}, shared = {}, ui = {},
		Engine = {IsInGame = yes, GetLevelNameShort = function() return "camp" end},
		Entities = {Contains = yes}, Entity = {IsEntity = yes, GetRotation = function() return {GetForward = function() return {x = -1, y = 0} end} end},
		fight = {hittable = yes, dist = d2, motion = function() return 0, 0, 0, 0 end},
		spot_cost = zero, stuck_cost = zero, walkable = yes, Heroes = {GetLocal = function() return nil end},
	})
	local b = {npc = "boss", name = "npc_dota_sven_automaton", x = 0, y = 0, hull = 48, reach = 700, ranged = false,
		boss_prof = prof, boss_state = st}
	local ox, oy = spot.boss_orbit_spot(b, hx, 0, 0, {}, 0, ranged and 624 or 174, ranged, 1, false)
	return ox and d2(ox, oy, 0, 0)
end
check("boss orbit keeps outside an enraged boss reach", function()
	local sven = {flank_heavy = true, ranged_min = 490, aoe_r = 460}
	local d = orbit({enraged = true, extra_r = 670, aura_r = 0, cast_r = 0}, sven, true, 500)
	assert(d and d > 640, "ranged orbit inside God's Strength reach " .. tostring(d))
	d = orbit({enraged = false, extra_r = 0, aura_r = 0, cast_r = 0}, sven, true, 500)
	assert(d and d < 600, "calm boss orbit pushed out " .. tostring(d))
	d = orbit({enraged = true, extra_r = 670, aura_r = 0, cast_r = 0}, sven, false, 200)
	assert(d and d > 400, "melee hero stays inside enraged cleave " .. tostring(d))
end)

local function chaser_env()
	local spot = {cog_first = function(u) return u.name == "npc_dota_boss_cogliacci" end}
	fragment("function spot.box_chaser(hero, units, pos, range)", "function spot.resume_window(hero, t)", {
		spot = spot, run = {}, Vector = vec, clear_line = yes,
		fight = {volley_target = yes, boss_available = yes},
		NPC = {GetHullRadius = function() return 24 end, IsStunned = no, GetAttackRange = function() return 150 end,
			IsAttacking = no, GetMinDamage = function() return 100 end, GetBonusDamage = zero, GetArmorDamageMultiplier = function() return 1 end},
		Entity = {GetHealth = function() return 1000 end, GetMaxHealth = function() return 1000 end},
	})
	return spot
end
local function clown(x, y, vx, vy)
	return {name = "npc_dota_cogliacci_box_clown", npc = {}, x = x, y = y, vx = vx, vy = vy, hull = 24, hits_to_kill = 6}
end
check("ranged hero turns on two closing box clowns", function()
	local spot = chaser_env()
	local a, b = clown(300, 0, -200, 0), clown(0, 350, 0, -300)
	a.hits_to_kill = 2
	local pos = vec(0, 0)
	assert(spot.box_chaser("hero", {a, b}, pos, 624) == a, "closing pair not chased")
	assert(spot.box_chaser("hero", {b}, pos, 624) == nil, "a lone calm clown is not a chaser")
	assert(spot.box_chaser("hero", {a, b, {prio_destroy = true, x = 900, y = 0}}, pos, 624) == nil, "priority object ignored")
	assert(spot.box_chaser("hero", {clown(700, 0, -200, 0), clown(0, 650, 0, -200)}, pos, 624) == nil, "far clowns chased")
end)

check("box chaser becomes the target and forces kiting", function()
	local other, chaser = {name = "add"}, {name = "npc_dota_cogliacci_box_clown"}
	local function pick(room, ranged)
		local env = {run = {encounter = room}, ranged = ranged, fight = {brawl = false}, shared = {},
			spot = {active = false, box_chaser = function() return chaser end}, t = 5, hero = "hero", units = {}, pos = vec(0, 0), range = 624,
			target = other, focus = other, boss_chase = other, goal = nil, exit_rush = false, door_left = nil}
		return fragment('\tlocal enc_t = run.encounter or ""\n', "\tif run._is_troll and not (", env, "\nreturn target, focus, boss_chase")
	end
	local tg, fo, bc = pick("combat_15_cogliacci", true)
	assert(tg == chaser and fo == chaser and bc == nil, "chaser not targeted")
	tg = pick("combat_3_frogs", true)
	assert(tg == other, "box chaser outside Cogliacci rooms")
	tg = pick("combat_15_cogliacci", false)
	assert(tg == other, "melee heroes do not box-chase")
	local code = between("\tlocal kiting_now = ", "\n")
	local env = {box_chaser = chaser, exit_rush = false, hp = 0.9, careful = false, close_melee = 0, t = 0,
		engage_limit = function() return 9 end, shared = {}}
	assert(expr(code, env) == true, "box chaser does not kite")
	env.box_chaser = nil
	assert(expr(code, env) == false)
	local wave = between("\tlocal close_n, press = plates.pressure_ring(pos, units)\n\tif not ", "\n\t\tand t >= (run.hazard_hold or 0)")
	local resume = between("spot.resume_boss(hero, units, pos, target, t, hp, ranged, kiting_now, point,\n\t\t", ") then return true end")
	local genv = {box_chaser = chaser, run = {encounter = "combat_15_cogliacci"}, fight = {brawl = false, lc_duel_live = no},
		spot = {active = false}, shared = {}, wants = no, NPC = {IsStunned = no}, t = 1, hero = "hero"}
	assert(expr(wave, genv) and expr(resume, genv), "wave recover or dodge resume ignores the chaser")
	genv.box_chaser = nil
	assert(not expr(wave, genv) and not expr(resume, genv))
end)

check("Arc Warden cover peels and fires on a crowded exit approach", function()
	local plates, run, used = {}, {}, {}
	local name = "npc_dota_hero_arc_warden"
	fragment("function plates.arc_cover(hero, units, t, slack, hp, boxed, step)", "function plates.sb_exit_cover(hero, pos, goal, t)", {
		plates = plates, run = run, shared = {}, spot = {active = false}, hero_restricted = no, ext = {enabled = yes}, PILOT = {spell_ok = yes},
		NPC = {GetUnitName = function() return name end, IsStunned = no, IsChannellingAbility = no},
		fight = {busy = no, context = function() return {} end,
			aw_overlap = function(_, ctx) used[#used + 1] = "overlap" return ctx.trapped and false end,
			aw_peel = function(_, ctx) used[#used + 1] = ctx.exit_rush and "peel_exit" or "peel" return true, 0.2 end},
	})
	assert(plates.arc_cover("hero", {}, 10, 5, 0.8, false) == true and math.abs(run.next_order - 10.3) < 1e-6)
	assert(used[1] == "peel_exit" and #used == 1)
	run.next_order, used = 0, {}
	assert(plates.arc_cover("hero", {}, 10, math.huge, 0.8, true) == true and used[1] == "overlap" and used[2] == "peel")
	run.next_order, used = 0, {}
	assert(plates.arc_cover("hero", {}, 10, 1.0, 0.8, false) == false and #used == 0, "short slack still cast")
	name = "npc_dota_hero_sniper"
	assert(plates.arc_cover("hero", {}, 10, 5, 0.8, false) == false and #used == 0, "non Arc hero cast")
	local covered, walked
	local p = {exit_pressure = yes, exit_deadline = no, exit_unjam = no,
		arc_cover = function(_, _, _, slack) covered = slack return true end}
	local function late_env(cw)
		covered, walked = nil, false
		local env = {plates = p, run = {hold = {}}, shared = {}, ui = {fight = {Get = yes}}, stalled = no, set_task = noop,
			waypoint = function() return vec(1, 1) end, walk_to = function() walked = true end}
		fragment("function plates.exit_late(hero, pos, hold, units, dist, left, travel, hp, cw, t)", "function plates.crowded_route(pos, units, goal, hp)", env)
		return p.exit_late("hero", vec(0, 0), vec(900, 0), {}, 900, 20, 6, 0.8, cw, 5)
	end
	assert(late_env(3) == true and covered == 14 and not walked, "crowded exit approach did not cover")
	assert(late_env(1) == true and covered == nil and walked, "single chaser still covered")
end)

if #failed > 0 then error(#failed .. " failed:\n" .. table.concat(failed, "\n"), 0) end
