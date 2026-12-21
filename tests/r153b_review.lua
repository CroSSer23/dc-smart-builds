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
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "review", "t", setmetatable(env, {__index = _G})))()
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local function empty() return {} end
local HEAD = "return function()\n"

check("dodger keeps the escape holds when the hazards are gone", function()
	local env = {can_walk = true, D = {cm_until = 100.4}, HAZ = {active_list = empty, safe_zones = empty},
		collect_enemies = function() return nil end, hero = "hero", hpos = {}, gt_now = function() return 100 end,
		tick_scan = {}, stall_streak = {}}
	local early = fragment("\tif can_walk and not D.commit and not D.recentering", "\tlocal def = hero_defenses(hero)\n", env, "return 'hold'\nend", HEAD)
	assert(early() == "hold", "push flight dropped")
	env.D = {cyclone_until = 100.1}
	assert(early() == "hold", "cyclone dropped")
	env.D = {}
	assert(early() == false and env.D.state == "clear", "idle tick kept running")
end)

local function brain_gate(sh)
	local calls = 0
	local env = {t = 100, hero = "hero", alive = true, globe = false, wheels = true, run = {}, shared = sh, TAG = "tag",
		combo_held = no, spell_user_enabled = yes, ui = {fight = {Get = yes}, items = {Get = yes}}, PILOT = {yielding = no},
		ext = {reason = "", enabled = yes}, Entity = {GetHealth = function() return 100 end, GetMaxHealth = function() return 1000 end},
		fight = {reactive_defense_tick = function() calls = calls + 1 return true end}}
	fragment("\tif (globe and true or false) ~= (run.globe_was == true) then", "\text.custom_live = ext.custom() and alive", env, "return 'past'\nend", HEAD)()
	return calls
end

check("a pending self or ally cyclone blocks the reactive saves", function()
	assert(brain_gate({}) == 1, "low-HP save never ran")
	assert(brain_gate({cyclone_until = 100.1}) == 0, "save overwrote the self cyclone")
	assert(brain_gate({ally_cyclone_until = 100.5}) == 0, "save overwrote the ally cyclone")
	local stale = {cyclone_until = 100.5, ally_cyclone_until = 101}
	assert(brain_gate(stale) == 1 and stale.cyclone_until == nil and stale.ally_cyclone_until == nil, "stale stamps kept")
end)

check("Wind Waker on an ally waits out a self cyclone", function()
	local sh = {cyclone_until = 100.1}
	local gate = fragment("\tlocal wn, cy = rd.wind_next or 0, sh.ally_cyclone_until or 0\n", "\tlocal item = NPC.GetItem(hero, \"item_wind_waker\"",
		{rd = {shared = sh}, sh = sh}, "return 'cast'\nend", "return function(hero, t)\n")
	assert(gate("hero", 100) == false, "ally cyclone during self lift")
	sh.cyclone_until = nil
	assert(gate("hero", 100) == "cast")
end)

check("dodger took-branch follow-ups for a Mirana stop and a self cyclone", function()
	local tasks = {}
	local env = {t = 100, run = {swing = "s", last_move = "m"}, dd = {last_reason = "stop_mirana"}, fight = {cm_field_active = yes},
		set_task = function(a, b) tasks[#tasks + 1] = b end}
	local took = fragment("\t\t\t\t\tif dd.cyclone_until and t < dd.cyclone_until then\n", "\t\t\t\t\tlocal shot_out", env, "return 'rest'\nend", HEAD)
	assert(took() == "rest")
	local r = env.run
	assert(r.next_dodge_cast == 100.25 and r.next_order == 100 and r.next_think == 100 and r.swing == nil and r.last_move == nil, "stop not re-armed")
	env.run, env.dd = {}, {last_reason = "step"}
	assert(took() == "rest" and env.run.next_dodge_cast == nil and env.run.next_order == nil, "ordinary step re-armed")
	env.run, env.dd = {cog_chase = "c"}, {cyclone_until = 100.15, last_reason = "Eul"}
	assert(took() == nil and env.run.cog_chase == nil and tasks[#tasks] == "Eul", "cog chase kept through a cyclone")
end)

check("dodger-on proxy follows the custom dodger switch, not the mode", function()
	local shared = {dodger_custom = no}
	fragment("shared.auto_dodge_v4 = ", "\nlocal DODGE_PATHS", {shared = shared})
	assert(shared.auto_dodge_v4:Get() == true, "Umbrella mode switched off the Arc double and the order filter")
	shared.dodger_custom_off = true
	assert(shared.auto_dodge_v4:Get() == false, "Restore Umbrella kept the native consumers")
end)

check("push_log has no producer until a recent-log reader exists", function()
	local shared = {}
	local function log() end
	fragment("shared.jlog = log\n", "function run.jr_gold()", {shared = shared, log = log})
	assert(shared.jlog == log)
	assert(shared.push_log == nil, "BossStats lines duplicated into the trace")
end)

check("a chest watch counts as an interaction only in its room and time", function()
	local env = {t = 100, run = {encounter = "combat_3"}}
	local function interaction() fragment("\trun.interaction = (run.channel_wait", "\tlocal hidx = Entity.GetIndex(hero)", env) return env.run.interaction end
	local cw = {arrived = 99, started = 98, room = "combat_3"}
	env.run.chest_watch = cw
	assert(interaction() == cw, "live chest dropped")
	env.run.encounter = "combat_4"
	assert(interaction() == nil, "chest from another room")
	env.run.encounter, cw.started = "combat_3", 80
	assert(interaction() == nil, "stale chest watch")
	env.run.chest_watch, env.run.channel_wait = nil, {hp0 = 1, until_t = 101}
	assert(interaction() == env.run.channel_wait)
	local mk = {run = {encounter = "combat_3"}, idx = 5, t = 100}
	fragment("\t\tif not cw or cw.idx ~= idx then\n", "\t\tlocal is_elite = (cname ==", mk)
	assert(mk.run.chest_watch.room == "combat_3", "chest watch without a room")
end)

check("game end clears the cyclone stamps", function()
	local env = {run = {interaction = {}}, shared = {cyclone_until = 5, ally_cyclone_until = 6}}
	fragment("\trun.cm_unpin_after, run.team_goal, run.last_combat_room, run.interaction = nil, nil, nil, nil\n", "\tif run.jr_room then", env)
	assert(env.run.interaction == nil)
	assert(env.shared.cyclone_until == nil and env.shared.ally_cyclone_until == nil, "stamps survive the match")
end)

local function dodger(items, mods)
	local D = {roshan_path = yes, ward_fatal = no}
	local casts = {}
	local env = {
		D = D, TIER_HEAVY = 2, TIER_LETHAL = 3, DODGER_TAG = "dc_dodger", COL_ESC = "esc", ISSUER = 9,
		last_escape_t = 0, stall_streak = {n = 0, last_t = 0}, tick_scan = {}, WHEEL_ORDER = {lag = 0.09}, shared = {}, casts = casts,
		hero_forward = function() return 1, 0 end, can_cast_ab = yes, mark_sent = function() end,
		check_walkable = function() return true, true end, collect_enemies = function() return {}, {} end,
		segment_bodyblocked = no, auto_latency = function() return 0.05 end, face_time = function() return 0.1 end,
		Vector = function(x, y, z) return {x = x, y = y, z = z} end,
		Enum = {ModifierState = {MODIFIER_STATE_MUTED = 1}},
		Entity = {GetAbsOrigin = function() return {x = 0, y = 0, z = 0} end},
		HAZ = {landing_in_light = yes, finale_channel_unsafe = no, query = function() return {danger = 0, outside_safe = false} end,
			eval_segment = function() return {end_danger = 0} end, wheel_impact = function() return 0.2 end, active_list = empty},
		Ability = {GetLevelSpecialValueFor = function(ab, key) return ab.vals[key] end, GetCastPoint = function() return 0 end,
			IsHidden = no, GetLevel = function() return 1 end, IsActivated = yes, GetBehavior = function() return 0 end,
			CastTarget = function(ab, target) casts[#casts + 1] = {ab.name, target} return true end},
		NPC = {IsChannellingAbility = no, HasState = no, IsRunning = no, GetMana = function() return 500 end,
			HasModifier = function(_, m) return mods[m] == true end, GetItem = function(_, n) return items[n] end,
			GetAbility = function() return nil end, GetItemByIndex = function() return nil end},
	}
	env.cookie_value = fragment("local function cookie_value(", "local function astral_limits(", env, "\nreturn cookie_value")
	fragment("function D.force_escape(", "local burst_samples = {}\nfunction D.tick(hero, ctx)", env)
	return D, env
end

check("force escape uses Force Staff only", function()
	local q = {primary = {t = 2, sh = "circle"}, min_tti = 0.7, count = 1, danger = 1}
	local DEF = {gt = 100, hull = 24, ms = 300}
	local pike = {name = "item_hurricane_pike", vals = {push_length = 600, push_time = 0.5}}
	local staff = {name = "item_force_staff", vals = {push_length = 600, push_time = 0.5}}
	local D, env = dodger({item_hurricane_pike = pike}, {})
	assert(D.force_escape("hero", {x = 0, y = 0, z = 0}, DEF, q, 0.05, nil, nil) == false and #env.casts == 0, "pushed with Pike")
	D, env = dodger({item_force_staff = staff}, {modifier_item_hurricane_pike_active = true})
	assert(D.force_escape("hero", {x = 0, y = 0, z = 0}, DEF, q, 0.05, nil, nil) == true and env.casts[1][1] == "item_force_staff", "Pike buff vetoed the staff")
	D, env = dodger({item_force_staff = staff}, {modifier_item_forcestaff_active = true})
	assert(D.force_escape("hero", {x = 0, y = 0, z = 0}, DEF, q, 0.05, nil, nil) == false, "pushed mid flight")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r153b review OK")
