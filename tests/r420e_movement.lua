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
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "movement", "t", setmetatable(env, {__index = _G})))()
end
local function fn(name, env)
	return fragment("function " .. name .. "(", "\nend\n", env, "\nend\nreturn " .. name)
end
local failed = {}
local function check(name, body)
	local ok, err = pcall(body)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local function zero() return 0 end
local V = {}
V.__index = V
V.__sub = function(a, b) return setmetatable({x = a.x - b.x, y = a.y - b.y, z = 0}, V) end
function V:Length2D() return math.sqrt(self.x * self.x + self.y * self.y) end
local function vec(x, y, z) return setmetatable({x = x, y = y, z = z or 0}, V) end

check("wheel_delay credits the turn already spent after an accepted wheel step", function()
	local fwd = {1, 0}
	local env = {D = {}, NPC = {IsRunning = yes}, Entity = {GetAbsOrigin = function() return vec(0, 0) end},
		hero_forward = function() return fwd[1], fwd[2] end}
	local delay = fn("D.wheel_delay", env)
	local c = {sent = true, wheel_sent = 10, progress = true, hero = "h", x = 100, y = 0}
	local turn, lag = delay(c, "h", 10.1, 0.3, 0.12)
	assert(math.abs(turn - 0.2) < 1e-9 and lag == 0.12, "credit " .. tostring(turn) .. " " .. tostring(lag))
	turn, lag = delay(c, "h", 10.25, 0.1, 0.12)
	assert(turn == 0 and math.abs(lag - 0.06) < 1e-9, "late credit " .. tostring(turn) .. " " .. tostring(lag))
	c.wheel_sent = nil
	turn, lag = delay(c, "h", 10.1, 0.3, 0.12)
	assert(turn == 0.3 and lag == 0.12, "negative: an unsent wheel step got credit")
	c.wheel_sent, fwd = 10, {-1, 0}
	turn = delay(c, "h", 10.1, 0.3, 0.12)
	assert(turn == 0.3, "negative: a hero facing away got credit")
end)

check("note_escape opens a Ravage edge window that edge_window holds", function()
	local h = {ravage = true, sh = "circle", t0 = 12, r = 300, id = 5, cast_start = 3, x = 0, y = 0}
	local list = {h}
	local env = {D = {}, meteor = function(x) return x.meteor end, HAZ = {active_list = function() return list end}}
	fn("D.note_escape", env)
	local window = fn("D.edge_window", env)
	env.D.note_escape(h, {gt = 10, hull = 24}, 0, 0)
	assert(env.D.edge and env.D.edge.ravage == 5 and env.D.edge.pad == 569, "Ravage edge not noted")
	assert(window({x = 400, y = 0}, 11) == true, "edge_window released inside the Ravage pad")
	assert(window({x = 700, y = 0}, 11) == false, "negative: edge_window held outside the pad")
	list = {}
	assert(window({x = 400, y = 0}, 11) == false and env.D.edge == nil, "negative: a gone Ravage kept the window")
	env.D.edge = nil
	env.D.note_escape({sh = "circle", x = 0, y = 0}, {gt = 10, hull = 24}, 0, 0)
	assert(env.D.edge == nil, "negative: a plain circle opened an edge window")
end)

check("imminent_hits keeps only impacts within 0.55 s, sorted", function()
	local a = {ability_name = "a", dt = "magic", sh = "tracking", target_ent = "u", impact = 10.4}
	local b = {ability_name = "a", dt = "phys", sh = "tracking", target_ent = "u", impact = 10.2}
	local env = {H = {WHEEL_PAD = 64}, active_list = {a, b}, KV_ABILITIES = {a = {dmax = 500}}, eval_one = no}
	local hits = fn("H.imminent_hits", env)("u", 0, 0, 10, 24)
	assert(hits and #hits == 2 and hits[1].h == b and hits[2].h == a and hits[1].damage == 500, "hits not sorted")
	a.impact, b.impact = 11, 11
	assert(fn("H.imminent_hits", env)("u", 0, 0, 10, 24) == nil, "negative: a late impact counted")
	a.impact, a.precaution = 10.3, true
	assert(fn("H.imminent_hits", env)("u", 0, 0, 10, 24) == nil, "negative: a precaution zone counted")
end)

check("lethal_impact returns the time of a killing hit", function()
	local hp = 300
	local env = {D = {difficulty = 3}, shared = {}, gt_now = function() return 10 end, all_barrier = zero,
		Entity = {IsEntity = yes, IsAlive = yes, IsDormant = no, GetAbsOrigin = function() return vec(0, 0) end},
		HAZ = {active_list = function() return {1} end, imminent_hits = function()
			return {{h = {dt = "pure", layer = "trk", target_ent = "u", source_idx = 1}, tti = 0.3, damage = 1000}} end},
		hero_defenses = function() return {hull = 24, bar_magic = 0, bar_phys = 0, bar_all = 0, cur_hp = hp,
			grave_rem = 0, bkb_rem = 0, eth_rem = 0, max_hp = 2000, magic_res = 0.25, phys_red = 0.2} end}
	local lethal = fn("D.lethal_impact", env)
	assert(lethal("u", 3) == 0.3, "a killing shot was not reported")
	hp = 5000
	assert(lethal("u", 3) == nil, "negative: a survivable shot was reported")
	hp, env.shared.in_airlock = 300, true
	assert(lethal("u", 3) == nil, "negative: airlock reported a lethal hit")
end)

check("returns_to_hazard blocks a walk back into a meteor", function()
	local h = {sh = "circle", meteor = true, x = 300, y = 0, r = 200, t_hit = 12}
	local env = {D = {}, shared = {}, meteor = function(x) return x.meteor end,
		HAZ = {active_list = function() return {h} end, METEOR_PAD = 72}}
	fn("D.chain_return", env)
	local back = fn("D.returns_to_hazard", env)
	local def = {gt = 10, hull = 24, ms = 300}
	assert(back("hero", {x = 0, y = 0}, 600, 0, def, yes) == true, "a walk into the meteor passed")
	assert(back("hero", {x = 0, y = 0}, -600, 0, def, yes) == false, "negative: a walk away was blocked")
	assert(back("hero", {x = 0, y = 0}, 600, 0, def, no) == false, "negative: a filtered meteor blocked")
end)

check("keep_sidestep keeps an accepted detour only while it stays valid", function()
	local seg = {end_danger = 0}
	local env = {D = {}, NPC = {IsRunning = yes}, check_walkable = function() return true, true end, segment_bodyblocked = no,
		HAZ = {eval_segment = function() return seg end}, face_time = zero, WHEEL_ORDER = {}}
	local keep = fn("D.keep_sidestep", env)
	local prev = {pos = {x = 200, y = 0}, start = {x = -50, y = 0}, at = 9.9, requested = {x = 500, y = 10}}
	local def = {gt = 10, hull = 24, ms = 300}
	assert(keep(prev, "h", {x = 0, y = 0, z = 0}, 500, 0, def, {}, yes) == true, "a valid detour was dropped")
	assert(keep(prev, "h", {x = 0, y = 0, z = 0}, -500, 0, def, {}, yes) == false, "negative: a reversed goal kept the detour")
	prev.at = 9.5
	assert(keep(prev, "h", {x = 0, y = 0, z = 0}, 500, 0, def, {}, yes) == false, "negative: a stale detour was kept")
	prev.at, seg.wheel_hits = 9.9, 1
	assert(keep(prev, "h", {x = 0, y = 0, z = 0}, 500, 0, def, {}, yes) == false, "negative: a wheel-hit detour was kept")
end)

check("boss_approach walks a filtered step toward the boss", function()
	local hit_direct = false
	local env = {D = {}, Entity = {GetAbsOrigin = function() return vec(0, 0) end}, nearest_spotlight = no,
		hero_defenses = function() return {gt = 10, hull = 24, ms = 300} end,
		collect_enemies = function() return nil, {} end, check_walkable = function() return true, true end,
		segment_bodyblocked = no, face_time = zero, WHEEL_ORDER = {}, Vector = vec,
		HAZ = {eval_segment = function(_, _, x, y)
			local direct = math.abs(y) < 1
			return {end_danger = 0, exposure = 0, blast_hit = hit_direct and direct or nil}
		end}}
	local approach = fn("D.boss_approach", env)
	local u = {x = 1000, y = 0, npc = 7}
	local dest, turn = approach("h", u, 300)
	assert(dest and math.abs(dest.x - 280) < 1e-6 and math.abs(dest.y) < 1e-6 and turn == nil, "direct step missing")
	hit_direct = true
	dest, turn = approach("h", u, 300)
	assert(dest and math.abs(dest.y) > 1 and turn and turn.npc == 7 and turn.until_t == 10.45, "no side step around a hit")
	assert(approach("h", {x = 200, y = 0, npc = 7}, 300) == nil, "negative: a boss in reach got a step")
	env.D.active = true
	assert(approach("h", u, 300) == nil, "negative: an active dodge got a boss step")
end)

check("hold_button stops once on the pad and keeps the contact", function()
	local orders = 0
	local run = {in_airlock = true, encounter = "e", airlock_at = 1}
	local env = {run = run, Vector = vec, NPC = {IsRunning = yes}, fight = {busy = no}, log = function() end,
		ORDER = {DOTA_UNIT_ORDER_STOP = 1}, order = function() orders = orders + 1 return true end, set_task = function() end}
	local hold = fragment("local function hold_button(hero,pos,pad,t)", "\nend\n", env, "\nend\nreturn hold_button")
	assert(hold("h", vec(10, 0), vec(40, 0), 5) == true and orders == 1, "no stop on the plate")
	assert(run.plate_spot.x == 40 and run.plate_lock_until == 5.38 and run.plate_contact.pad.x == 40, "pad not kept")
	hold("h", vec(12, 0), vec(40, 0), 5.1)
	assert(orders == 1 and run.plate_contact.at == 5.1, "negative: a second stop inside the retry window")
	run.plate_contact = nil
	hold("h", vec(10, 0), vec(300, 0), 6)
	assert(run.plate_spot.x == 10 and run.plate_contact.pad == nil, "negative: a far pad was taken")
end)

check("cleave_gap measures the cone edge", function()
	local gap = fn("E.cleave_gap", {E = {}})
	local h = {x = 0, y = 0, fx = 1, fy = 0, ang = 0.5, r = 500}
	assert(gap(h, 200, 0, 24) < 0, "a point in the cone was outside")
	assert(gap(h, -200, 0, 24) > 0, "negative: a point behind the boss was inside")
end)

check("commit clears on arrival or after finish_by", function()
	local D = {}
	local clear = fragment("\tif D.commit and ((D.commit.x-hx)^2+(D.commit.y-hy)^2<=22^2", "\tif D.commit then\n\t\tlocal t_now = clock_tick",
		{D = D}, "\nend", "return function(hx,hy,def)\n")
	D.commit = {x = 20, y = 0, finish_by = 20}
	clear(0, 0, {gt = 10})
	assert(D.commit == nil, "an arrived step was kept")
	D.commit = {x = 300, y = 0, finish_by = 9}
	clear(0, 0, {gt = 10})
	assert(D.commit == nil, "an overdue step was kept")
	D.commit = {x = 300, y = 0, finish_by = 20}
	clear(0, 0, {gt = 10})
	assert(D.commit ~= nil, "negative: a live step was cleared")
end)

check("trample and lich control keep a padded requery", function()
	local padded
	local env = {D = {}, HAZ = {query = function(_, _, _, _, pad) padded.pad = pad return padded end}}
	local pass = fragment("\tif q.primary and (q.primary.trample or q.primary.swipe_reach", "\tif D.commit and q.danger <= 0 and not q.outside_safe then",
		env, "\nreturn q,finishing_commit\nend", "return function(q,hx,hy,def,filter_fn)\nlocal finishing_commit=false\n")
	pass({primary = {trample = true}, danger = 1}, 0, 0, {gt = 10})
	assert(env.D.trample_clear == 10.48, "trample did not open the clear window")
	padded = {primary = {trample = true}, danger = 1}
	local q, fin = pass({danger = 0}, 0, 0, {gt = 10.2})
	assert(q == padded and fin == true and padded.pad == 86, "trample edge was released")
	q, fin = pass({danger = 0}, 0, 0, {gt = 11})
	assert(q ~= padded and fin == false, "negative: trample window outlived 0.48 s")
	env.D.trample_clear, env.D.after_control = nil, 10.3
	padded = {escape = true, danger = 1}
	q, fin = pass({danger = 0}, 0, 0, {gt = 10.1})
	assert(q == padded and fin == true and padded.pad == 62, "post-control requery missing")
	q, fin = pass({danger = 0}, 0, 0, {gt = 10.5})
	assert(fin == false, "negative: post-control requery after its window")
end)

check("order wheel segments carry the forecast hold", function()
	local w = fragment("local WHEEL_ORDER = {", "\n", {WHEEL_DELAY = 0.09}, "\nreturn WHEEL_ORDER")
	assert(w.forecast_hold == 0.55, "forecast_hold missing")
	assert(w.lag == 0.09, "control: WHEEL_ORDER lag changed")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r420e movement OK")
