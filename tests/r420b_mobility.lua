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
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "mobility", "t", setmetatable(env, {__index = _G})))()
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end

local ROSH = {x = 0, y = 0, r = 540}

local function escape(o)
	local D = {ward_fatal = no, forecast_veto = no}
	fragment("function D.roshan_path(def, hx, hy, x, y)", "\nfunction D.yield_manual(", {D = D})
	local casts, blinks, wheel_calls = {}, {}, {n = 0}
	local items, abils = o.items or {}, o.abils or {}
	local env = {
		D = D, TIER_LETHAL = 3, DODGER_TAG = "dc_dodger", last_escape_t = 0, WHEEL_HORIZON = 3.30, shared = {},
		can_cast_ab = function(ab) return ab ~= nil end, mark_sent = function() end,
		hero_forward = function() return o.fx or -1, o.fy or 0 end,
		check_walkable = function() return true, true end,
		auto_latency = function() return 0.03 end, face_time = function() return 0 end,
		Vector = function(x, y, z) return {x = x, y = y, z = z} end,
		__require = function() return {cast_delay = function() return 0 end,
			note_blink = function(_, x, y) blinks[#blinks + 1] = {x, y} end} end,
		collect_wheels = function() wheel_calls.n = wheel_calls.n + 1 return {}, {} end,
		wheel_future_risk = function(x, y) return o.risk and o.risk(x, y) or 0 end,
		Enum = {ModifierState = {MODIFIER_STATE_ROOTED = 3, MODIFIER_STATE_SILENCED = 2}},
		Entity = {IsAbility = function(ab) return type(ab) == "table" end},
		HAZ = {eval_segment = function(x0, y0, x1, y1) return o.land and o.land(x1, y1) or {end_danger = 0} end},
		NPC = {GetMana = function() return 500 end, HasState = no, GetCastRangeBonus = function() return 0 end,
			GetItem = function(_, n) return items[n] end, GetAbility = function(_, n) return abils[n] end},
		Ability = {
			GetLevelSpecialValueFor = function(ab, key) return ab.vals and ab.vals[key] end,
			GetCastRange = function(ab) return ab.range or 0 end, GetCurrentCharges = function() return 1 end,
			IsActivated = yes, IsHidden = no, GetCastPoint = function() return 0 end,
			CastPosition = function(ab, p) casts[#casts + 1] = {ab.name, p.x, p.y} return true end,
			CastNoTarget = function(ab) casts[#casts + 1] = {ab.name} return true end,
			CastTarget = function(ab) casts[#casts + 1] = {ab.name} return true end,
		},
	}
	local try = fragment("local forward_escapes = {", "\nlocal function humanizer_ready(", env, "\nreturn try_defensive_escape")
	return try, casts, blinks, wheel_calls
end

local function def(rosh, extra)
	local d = {gt = 100, hull = 24, ms = 300, hp_frac = 1, manual_roshan = rosh}
	for k, v in pairs(extra or {}) do d[k] = v end
	return d
end
local HERO = {x = 750, y = 0, z = 0}
local Q = {min_tti = 0.2, max_tier = 3, primary = {t = 3}}

check("Astral Step checks the stretched landing against Roshan", function()
	local astral = {name = "void_spirit_astral_step", range = 800, vals = {min_travel_distance = 200, max_travel_distance = 800}}
	local try, casts = escape({abils = {void_spirit_astral_step = astral}})
	local ok, name = try("hero", HERO, def(nil), Q, {x = 640, y = 0, z = 0, safe = false}, false)
	assert(ok == true and name == "void_spirit_astral_step", "control: free Astral Step not cast")
	assert(casts[1][2] == 550 and casts[1][3] == 0, "control: landing not stretched to the minimum " .. tostring(casts[1][2]))
	try, casts = escape({abils = {void_spirit_astral_step = astral}})
	ok = try("hero", HERO, def(ROSH), Q, {x = 640, y = 0, z = 0, safe = false}, false)
	assert(ok == false and #casts == 0, "Astral Step landed at 550,0 inside the Roshan leash")
	try, casts = escape({abils = {void_spirit_astral_step = astral}})
	ok = try("hero", HERO, def({x = 0, y = 2000, r = 540}), Q, {x = 640, y = 0, z = 0, safe = false}, false)
	assert(ok == true and #casts == 1, "negative: a far Roshan blocked Astral Step")
end)

check("Astral Step refuses a minimum travel beyond its range", function()
	local astral = {name = "void_spirit_astral_step", range = 150, vals = {min_travel_distance = 200, max_travel_distance = 800}}
	local try, casts = escape({abils = {void_spirit_astral_step = astral}})
	local ok = try("hero", HERO, def(nil), Q, {x = 640, y = 0, z = 0, safe = false}, false)
	assert(ok == false and #casts == 0, "Astral Step cast 200 past a 150 range")
	astral.range = 250
	try, casts = escape({abils = {void_spirit_astral_step = astral}})
	ok = try("hero", HERO, def(nil), Q, {x = 640, y = 0, z = 0, safe = false}, false)
	assert(ok == true and #casts == 1, "control: Astral Step within range not cast")
end)

check("Force Boots check their landing against Roshan; Pounce is not a forward escape", function()
	for _, allowed in ipairs({false, true}) do
		local try, casts = escape({abils = {slark_pounce = {name = "slark_pounce", vals = {pounce_distance = 700}}}})
		local ok = try("hero", HERO, def(nil), Q, {x = 640, y = 0, z = 0, safe = false}, allowed)
		assert(ok == false and #casts == 0, "Pounce used as a forward escape")
	end
	for _, case in ipairs({
		{key = "items", slot = "item_dc_force_boots", ab = {name = "item_dc_force_boots", vals = {push_length = 600}}, items = true},
		{key = "items", slot = "item_force_boots", ab = {name = "item_force_boots", vals = {push_length = 600}}, items = true},
	}) do
		local o = {[case.key] = {[case.slot] = case.ab}}
		local try, casts = escape(o)
		local ok, name = try("hero", HERO, def(nil), Q, {x = 640, y = 0, z = 0, safe = false}, case.items)
		assert(ok == true and name == case.slot, "control: " .. case.slot .. " not cast")
		try, casts = escape(o)
		ok = try("hero", HERO, def(ROSH), Q, {x = 640, y = 0, z = 0, safe = false}, case.items)
		assert(ok == false and #casts == 0, case.slot .. " jumped into the Roshan leash")
		try, casts = escape(o)
		ok = try("hero", HERO, def({x = 0, y = 2000, r = 540}), Q, {x = 640, y = 0, z = 0, safe = false}, case.items)
		assert(ok == true and #casts == 1, "negative: a far Roshan blocked " .. case.slot)
	end
end)

local WQ = {min_tti = 0.2, max_tier = 3, primary = {t = 3, wheel = true, ux = 1, uy = 0, spd = 865, w = 70}}
local W0 = {x = 0, y = 0, z = 0}
local function blink_items() return {item_blink = {name = "item_blink", range = 1200}} end

check("Blink crosses a wheel row without a walk point", function()
	local try, casts, blinks, wc = escape({items = blink_items()})
	local ok, name = try("hero", W0, def(nil), WQ, nil, true)
	assert(ok == true and name == "Blink", "no Blink through the wheel row")
	assert(casts[1][1] == "item_blink" and math.abs(casts[1][2] + 442) < 1e-6 and casts[1][3] == 0,
		"landing " .. tostring(casts[1][2]))
	assert(blinks[1][1] == casts[1][2] and wc.n >= 1, "blink not noted or lanes not collected")
end)

check("Blink skips an occupied landing behind the wheel row", function()
	local try, casts = escape({items = blink_items(), land = function(x)
		return {end_danger = x > -500 and 1 or 0}
	end})
	local ok = try("hero", W0, def(nil), WQ, nil, true)
	assert(ok == true and math.abs(casts[1][2] + 702) < 1e-6, "occupied first landing not skipped " .. tostring(casts[1] and casts[1][2]))
	try, casts = escape({items = blink_items(), risk = function(x) return x > -800 and 400 or 0 end})
	ok = try("hero", W0, def(nil), WQ, nil, true)
	assert(ok == true and math.abs(casts[1][2] + 942) < 1e-6, "wheel future risk ignored " .. tostring(casts[1] and casts[1][2]))
	try, casts = escape({items = blink_items(), land = function() return {end_danger = 0, wheel_hits = 1, wheel_now = 1} end})
	ok = try("hero", W0, def(nil), WQ, nil, true)
	assert(ok == false and #casts == 0, "Blink landed on a wheel")
	try, casts = escape({items = blink_items(), land = function() return {end_danger = 0, wheel_hits = 1, wheel_direct = 1} end})
	ok = try("hero", W0, def(nil), WQ, nil, true)
	assert(ok == false and #casts == 0, "Blink landed in a direct wheel lane")
	try, casts = escape({items = blink_items(), land = function() return {end_danger = 0, wheel_hits = 1} end})
	ok = try("hero", W0, def(nil), WQ, nil, true)
	assert(ok == true and #casts == 1 and math.abs(casts[1][2] + 442) < 1e-6, "grazing wheel_hits without wheel_now or wheel_direct blocked the Blink")
	try, casts = escape({items = blink_items(), land = function() return {end_danger = 1} end})
	ok = try("hero", W0, def(nil), WQ, nil, true)
	assert(ok == false and #casts == 0, "Blink landed in danger")
	try, casts = escape({items = blink_items()})
	ok = try("hero", W0, def({x = -700, y = 0, r = 300}), WQ, nil, true)
	assert(ok == false and #casts == 0, "Blink crossed the Roshan leash")
end)

check("Blink through a wheel row keeps the gates", function()
	local cases = {
		{"items off", def(nil), WQ, nil, false},
		{"walk point is safe", def(nil), WQ, {x = 300, y = 0, z = 0, safe = true}, true},
		{"tethered", def(nil, {tethered = true}), WQ, nil, true},
		{"late", def(nil), {min_tti = 0.5, max_tier = 3, primary = WQ.primary}, nil, true},
		{"predicted", def(nil), {min_tti = 0.2, max_tier = 3, primary = {t = 3, wheel = true, ux = 1, uy = 0, predicted = true}}, nil, true},
		{"no wheel", def(nil), {min_tti = 0.2, max_tier = 3, primary = {t = 3, ux = 1, uy = 0}}, nil, true},
		{"outside light", def(nil), {min_tti = 0.2, max_tier = 3, outside_safe = true, primary = WQ.primary}, nil, true},
		{"tracking soon", def(nil), {min_tti = 0.2, max_tier = 3, tracking_soon = true, primary = WQ.primary}, nil, true},
	}
	for _, c in ipairs(cases) do
		local try, casts = escape({items = blink_items()})
		try("hero", W0, c[2], c[3], c[4], c[5])
		for _, cast in ipairs(casts) do assert(cast[1] ~= "item_blink" or cast[2] >= 0, "wheel-row Blink fired: " .. c[1]) end
	end
	local short = {item_blink = {name = "item_blink", range = 400}}
	local try, casts = escape({items = short})
	assert(try("hero", W0, def(nil), WQ, nil, true) == false and #casts == 0, "Blink beyond its range")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r420b mobility OK")
