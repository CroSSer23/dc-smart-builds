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
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "lich", "t", setmetatable(env, {__index = _G})))()
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end

local function unsafe_env(H, list, airlock)
	local env = {H = H, shared = {in_airlock = airlock}, active_list = list or {},
		Entity = {GetAbsOrigin = function() return {x = 0, y = 0, z = 0} end}}
	return fragment("function H.lich_channel_unsafe(hero, t)", "\nend\n", env, "\nend\nreturn H.lich_channel_unsafe")
end

check("Gaze window blocks a channel without gaze_until or a threat object", function()
	local f = unsafe_env({gaze_at = 100})
	assert(f("hero", 99.5) == true, "t=99.5 gaze_at=100 allowed a channel")
	assert(f("hero", 96.95) == true, "start of the -3.1 s window allowed a channel")
	assert(f("hero", 102.05) == true, "end of the +2.1 s window allowed a channel")
	assert(f("hero", 96.8) == false, "negative: 3.2 s before Gaze blocked the channel")
	assert(f("hero", 102.2) == false, "negative: 2.2 s after Gaze blocked the channel")
	assert(unsafe_env({})("hero", 99.5) == false, "negative: no Gaze and no threat blocked the channel")
	assert(f(nil, 99.5) == false, "negative: missing hero blocked the channel")
	assert(unsafe_env({gaze_at = 100}, nil, true)("hero", 99.5) == false, "negative: airlock blocked the channel")
end)

check("Chain Frost hold blocks a channel for 1.38 s", function()
	local f = unsafe_env({chain_hold = 99})
	assert(f("hero", 99.5) == true, "t=99.5 chain_hold=99 allowed a channel")
	assert(f("hero", 99) == true, "chain_hold start allowed a channel")
	assert(f("hero", 100.3) == true, "1.3 s after chain_hold allowed a channel")
	assert(f("hero", 100.4) == false, "negative: 1.4 s after chain_hold blocked the channel")
	assert(f("hero", 98.9) == false, "negative: before chain_hold blocked the channel")
end)

check("Chain Frost hazards are matched by their chain_frost flag", function()
	local lane = {chain_frost = true, x = -500, y = 0, ux = 1, uy = 0, w = 75, dist = 3000, t_exp = 101}
	assert(unsafe_env({}, {lane})("hero", 99.5) == true, "Chain Frost lane through the hero allowed a channel")
	local side = {chain_frost = true, x = -500, y = 400, ux = 1, uy = 0, w = 75, dist = 3000, t_exp = 101}
	assert(unsafe_env({}, {side})("hero", 99.5) == false, "negative: lane 400 to the side blocked the channel")
	local gone = {chain_frost = true, x = -500, y = 0, ux = 1, uy = 0, w = 75, dist = 3000, t_exp = 99}
	assert(unsafe_env({}, {gone})("hero", 99.5) == false, "negative: expired lane blocked the channel")
	local other = {x = -500, y = 0, ux = 1, uy = 0, w = 75, dist = 3000, t_exp = 101}
	assert(unsafe_env({}, {other})("hero", 99.5) == false, "negative: a non Chain Frost lane blocked the channel")
end)

local GAZE = "dark_carnival_lich_automaton_impending_gaze"
local function cast_env(H)
	local env = {H = H, active = {}, cast_seen = {}, MORPH = "dark_carnival_morphling_automaton_"}
	return fragment("local function register_cast_hazard(npc, idx, np, anm, kv, in_ch, t)", "\nend\n", env, "\nend\nreturn register_cast_hazard")
end

check("Gaze cast phase sets gaze_at from its KV in the shared cast path", function()
	local H = {}
	local reg = cast_env(H)
	local r = reg("lich", 7, {x = 0, y = 0}, GAZE, {sh = "buff", cp = 0.3, dly = 4}, false, 50)
	assert(r == false, "Gaze registered a hazard object")
	assert(H.gaze_at and math.abs(H.gaze_at - 54.3) < 1e-9 and H.gaze_source == "lich", "Gaze cast did not set gaze_at=t+cp+dly: " .. tostring(H.gaze_at))
	reg("lich2", 8, {x = 0, y = 0}, GAZE, {sh = "buff", cp = 0.3, dly = 4}, false, 52)
	assert(math.abs(H.gaze_at - 54.3) < 1e-9 and H.gaze_source == "lich", "negative: a repeat inside the window moved gaze_at")
	reg("lich2", 8, {x = 0, y = 0}, GAZE, {sh = "buff", cp = 0.5, dly = 4}, false, 57)
	assert(math.abs(H.gaze_at - 61.5) < 1e-9 and H.gaze_source == "lich2", "Gaze after the window did not re-arm from KV")
	local H2 = {}
	cast_env(H2)("x", 9, {x = 0, y = 0}, "dark_carnival_other_buff", {sh = "buff", cp = 0.3, dly = 4}, false, 50)
	assert(H2.gaze_at == nil, "negative: another buff set gaze_at")
	assert(not src:find("gaze_until", 1, true), "stale gaze_until producer is still in the bundle")
end)

local function move_env(roshan_ok)
	local HAZ = {}
	local env = {HAZ = HAZ, D = {roshan_path = function() return roshan_ok end, note_escape = function() end, watch_volley = function() end}, Players = false}
	local fn = fragment("local function issue_dodge_move(hero, pt, hx, hy, why, hold, def, filter_fn, forecast, ctx)", "\nend\n", env, "\nend\nreturn issue_dodge_move")
	return fn, HAZ
end

check("Dodging a Chain Frost stamps chain_hold for the channel gate", function()
	local fn, HAZ = move_env(true)
	assert(fn("hero", {x = 100, y = 0}, 0, 0, "why", false, {gt = 99}, nil, {primary = {chain_frost = true}}) == false)
	assert(HAZ.chain_hold == 99, "Chain Frost dodge did not set chain_hold")
	assert(unsafe_env(HAZ)("hero", 99.5) == true, "chain_hold from the dodge did not block a channel")
	fn, HAZ = move_env(true)
	fn("hero", {x = 100, y = 0}, 0, 0, "why", true, {gt = 99}, nil, {primary = {chain_frost = true}})
	assert(HAZ.chain_hold == 99, "Chain Frost hold move did not set chain_hold")
	fn, HAZ = move_env(true)
	fn("hero", {x = 100, y = 0}, 0, 0, "why", false, {gt = 99}, nil, {primary = {label = "other"}})
	assert(HAZ.chain_hold == nil, "negative: another hazard set chain_hold")
	fn, HAZ = move_env(false)
	fn("hero", {x = 100, y = 0}, 0, 0, "why", false, {gt = 99, manual_roshan = true}, nil, {primary = {chain_frost = true}})
	assert(HAZ.chain_hold == nil, "negative: rejected manual Roshan move set chain_hold")
end)

check("Airlock and reset clear Lich timers", function()
	local function clear_in(e)
		e.clear_marks = fragment("local function clear_marks()", "\nend\n", e, "\nend\nreturn clear_marks")
		return e
	end
	local H = {chain_hold = 5, gaze_at = 6, gaze_source = "lich", fire_tracks = {}, leaps = {}}
	local env = clear_in({H = H, shared = {in_airlock = true}, active = {}, active_list = {}, safe_zones = {}})
	fragment("\tif shared.in_airlock then\n\t\tclear_marks()\n", "\n\tsync_linear_projectiles(t)", env, "\nend", "return function()\n")()
	assert(H.chain_hold == nil and H.gaze_at == nil and H.gaze_source == nil, "airlock kept Lich timers")
	H = {chain_hold = 5, gaze_at = 6, gaze_source = "lich", wheel_anchors = {x = 1}}
	env = clear_in({H = H})
	fragment("function H.reset()", "\nend\n", env, "\nend\nreturn H.reset")()
	assert(H.chain_hold == nil and H.gaze_at == nil and H.gaze_source == nil, "reset kept Lich timers")
	assert(next(H.wheel_anchors) == nil, "control: reset did not run")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r420b lich OK")
