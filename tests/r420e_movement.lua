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

check("infest exits: build_candidates walks out of every Life Stealer infest circle", function()
	local cs, sn = {}, {}
	for i = 1, 24 do local a = (i - 1) * math.pi / 12 cs[i], sn[i] = math.cos(a), math.sin(a) end
	local H = {}
	pcall(fn, "H.infest_exits", {H = H})
	H.infest_zones = {a = {x = 0, y = 0, r = 500}, b = {x = 400, y = 0, r = 500}}
	local noop = function() end
	local env = {D = {exit_angles = noop, volley_edges = noop, ball_angles = noop}, HAZ = H, RAY_N = 24, RAY_COS = cs, RAY_SIN = sn,
		meteor = no, radial_gaps = noop, WHEEL_HORIZON = 3.3}
	local build = fragment("local function build_candidates(", "\nend\n", env, "\nend\nreturn build_candidates")
	local cands = build(0, 0, 24, {primary = {infest = true, x = 0, y = 0}}, {}, nil, 10, nil, {}, 300)
	local exits = {}
	for _, c in ipairs(cands) do if c.bonus == 600 then exits[#exits + 1] = c end end
	assert(#exits == 24, "infest exits " .. #exits)
	for _, c in ipairs(exits) do
		for _, z in pairs(H.infest_zones) do
			assert(math.sqrt((c.x - z.x) ^ 2 + (c.y - z.y) ^ 2) >= z.r + 24 + 32 - 1e-6, "exit left inside a circle")
		end
	end
	local east = exits[1]
	assert(math.abs(east.x - 956) < 1e-6 and math.abs(east.y) < 1e-6, "east exit must clear the far circle " .. east.x)
	H.infest_zones = {a = {x = 0, y = 0, r = 1200}}
	cands = build(0, 0, 24, {primary = {infest = true, x = 0, y = 0}}, {}, nil, 10, nil, {}, 300)
	for _, c in ipairs(cands) do assert(c.bonus ~= 600, "negative: exit beyond 1050 added") end
	H.infest_zones = {a = {x = 0, y = 0, r = 500}}
	cands = build(0, 0, 24, {primary = {x = 0, y = 0}}, {}, nil, 10, nil, {}, 300)
	for _, c in ipairs(cands) do assert(c.bonus ~= 600, "negative: exits without an infest primary") end
end)

check("infest zone always dodges and exit_run keeps the should_dodge head", function()
	local zones = {}
	local env = {HAZ = {safe_zones = function() return zones end}}
	local sd = fragment("local function should_dodge(", "\n\tif (hz.dt", env, "\nend\nreturn should_dodge")
	local def = {gt = 10, bkb_rem = 0, eth_rem = 0}
	local ok, why = sd({infest = true, self_host = true, dt = "none"}, 0, def, 3, false, 1)
	assert(ok == true and why == "infest", "infest host zone not dodged: " .. tostring(why))
	zones = {{}}
	ok, why = sd({finale_center = true}, 0, def, 3, false, 1)
	assert(ok == false and why == "keep_spotlight", "finale clearance moved the hero out of the light")
	ok, why = sd({precaution = true, swipe_reach = true}, 0, def, 3, false, 1, {exit_run = true})
	assert(ok == false and why == "exit_reach", "exit run reversed for a ready swipe")
	ok, why = sd({roshan_body = true}, 0, def, 3, false, 1, {exit_run = true, exit_roshan = true})
	assert(ok == false and why == "exit_steer", "Roshan body not steered on exit")
	zones = {}
	ok = sd({finale_center = true}, 0, def, 3, false, 1)
	assert(ok == nil, "negative: finale clearance without a light must fall through")
end)


check("Spotlight hurt hook validates the light with two ticks and the hurt match accepts the hero index", function()
	local calls = {}
	local function hurt_env()
		calls = {}
		local env = {hero_ref = "hero", shared = {}, next_scan_t = 5, gt_now = function() return 20 end, is_ally_npc = no,
			safe_uname = function() return "npc_dota_boss_cogliacci" end, MORPH = "dark_carnival_morphling_automaton_",
			Ability = {GetName = function(a) return a end},
			Entity = {IsEntity = yes, IsAlive = yes, GetIndex = function(u) return (u == "hero" or u == "hero2") and 4 or 9 end,
				GetAbsOrigin = function() return vec(0, 0) end},
			H = {repeated_hit = no, cov_add = function() end,
				check_light = function(h, t, amount) calls[#calls + 1] = {"light", h, amount} end,
				shrapnel_confirm = function(t) calls[#calls + 1] = {"shrapnel", t} end},
			seen_hits = {}, KV_ABILITIES = {}, CAST_SKIP = {}, __require = function() return nil end}
		fragment("function H.hurt_hooks(data, name, t)", "\nend\n", env, "\nend\n")
		fragment("function H.on_entity_hurt(data)", "\nend\n", env, "\nend\n")
		return env
	end
	local env = hurt_env()
	env.H.on_entity_hurt({target = "hero2", source = "cog", ability = "dark_carnival_cogliacci_spotlight", damage = 30})
	assert(calls[1] and calls[1][1] == "light" and calls[1][2] == "hero" and calls[1][3] == 30, "a darkness tick on a second hero handle did not reach check_light")
	env = hurt_env()
	env.H.on_entity_hurt({target = "hero", source = "morph", ability = "dark_carnival_morphling_automaton_sniper_shrapnel", damage = 30})
	assert(calls[1] and calls[1][1] == "shrapnel" and calls[1][2] == 20, "a copied Shrapnel hit did not confirm the shrapnel")
	env = hurt_env()
	env.H.on_entity_hurt({target = "ally", source = "cog", ability = "dark_carnival_cogliacci_spotlight", damage = 30})
	assert(#calls == 0, "negative: damage on another unit reached the hooks")
	local sz = {id = "pt:1", x = 0, y = 0, r = 230}
	local hp = {pos = vec(40, 0)}
	local function light_env()
		local H = {}
		local env = {H = H, safe_zones = {sz}, next_sp_scan_t = 9, Log = nil,
			Entity = {IsEntity = yes, GetMaxHealth = function() return 1000 end, GetHealth = function() return 900 end,
				GetAbsOrigin = function() return hp.pos end}}
		fragment("function H.check_light(hero, t, amount)", "\nend\n", env, "\nend\n")
		return H, env
	end
	local H, lenv = light_env()
	H.check_light("hero", 10, 40)
	assert(H.light_retry == nil and H.light_damage and H.light_damage.id == "pt:1", "first tick did not arm the light check")
	H.check_light("hero", 10.1, 40)
	assert(H.light_retry and H.light_retry.x == 0 and math.abs(H.light_retry.expires - 11.35) < 1e-9 and H.light_retry.radius == 138 and lenv.next_sp_scan_t == 0,
		"a second darkness tick inside the light did not flag the light for a retry")
	H = light_env()
	H.check_light("hero", 10, 40)
	H.check_light("hero", 10.03, 40)
	assert(H.light_retry == nil, "negative: a duplicate event in one frame flagged the light")
	H = light_env()
	H.check_light("hero", 10, 200)
	H.check_light("hero", 10.1, 200)
	assert(H.light_retry == nil, "negative: a heavy hook hit flagged the light")
	hp.pos = vec(300, 0)
	H = light_env()
	H.check_light("hero", 10, 40)
	H.check_light("hero", 10.1, 40)
	assert(H.light_retry == nil and H.light_damage == nil, "negative: a hit outside the light flagged it")
end)

check("Shrapnel confirm promotes a pending copied Shrapnel and ground keeps the centre after the first tick", function()
	local active = {}
	local env = {active = active, hero_x = 0, hero_y = 0, hero_hull = 24, MORPH = "dark_carnival_morphling_automaton_",
		KV_ABILITIES = {dark_carnival_morphling_automaton_sniper_shrapnel = {t = 2, dly = 1.2, dmax = 420, dur = 8}}}
	local H = {}
	env.H = H
	for _, name in ipairs({"H.shrapnel_warning", "H.shrapnel_confirm", "H.shrapnel_ground"}) do
		fragment("function " .. name .. "(", "\nend\n", env, "\nend\n")
	end
	active.a = {id = "a", x = 100, y = 0, r = 300, t0 = 9, t_exp = 20, pending_shrapnel = true, ability_name = "dark_carnival_morphling_automaton_sniper_shrapnel"}
	H.shrapnel_confirm(10)
	assert(active.a.pending_shrapnel == nil, "a copied Shrapnel hit left the pending zone ignored")
	active.b = {id = "b", x = 100, y = 0, r = 300, t0 = 9.5, t_exp = 20, morph_mark = true, landing = "marker"}
	active.a = nil
	H.shrapnel_confirm(10.5)
	assert(active.b.ability_name == "dark_carnival_morphling_automaton_sniper_shrapnel" and active.b.eta == 10.7 and active.b.shrapnel_end == 18.7,
		"a Morphling 300 marker hit by Shrapnel did not become a Shrapnel warning")
	assert(H.shrapnel_ground(active.b, 10.6) == false and active.b.landing == "marker", "negative: ground before the first tick")
	assert(H.shrapnel_ground(active.b, 11) == false and active.b.sh == "zone" and active.b.landing == nil and active.b.t_hit == 0, "warning did not turn into a ground zone")
	active.c = {id = "c", x = 120, y = 0, sh = "zone", t_exp = 30, ability_name = "dark_carnival_morphling_automaton_sniper_shrapnel"}
	assert(H.shrapnel_ground(active.b, 11) == true, "a live thinker zone did not replace the warning")
	active.c, active.b = nil, nil
	active.d = {id = "d", x = 900, y = 0, r = 300, t0 = 9.5, t_exp = 20, pending_shrapnel = true}
	H.shrapnel_confirm(10.5)
	assert(active.d.pending_shrapnel == true, "negative: a pending zone away from the hero was confirmed")
end)


check("a flagged light loses its rank to the live thinker light until the retry expires", function()
	local H = {}
	local pick = fragment("\t\telseif hz.sh == \"safe_zone\" then\n", "\t\telseif hz.label==\"razor_plasmafield\"", {H = H},
		"\t\tend\n\tend\n\treturn safe_zones\nend",
		"return function(list, t)\n\tlocal sn, light_rank, safe_zones = 0, 0, {}\n\tfor _, hz in ipairs(list) do\n\t\tif false then\n")
	local pt = {id = "pt", layer = "pt", sh = "safe_zone", x = 0, y = 0, r = 230}
	local th = {id = "th", layer = "think", sh = "safe_zone", x = 500, y = 0, r = 230, t_exp = 12}
	local z = pick({pt, th}, 10)
	assert(#z == 1 and z[1] == pt, "control: the particle light did not outrank the thinker")
	H.light_retry = {at = 10, expires = 11.25, x = 0, y = 0, radius = 138}
	z = pick({pt, th}, 10.2)
	assert(#z == 1 and z[1] == th, "a light flagged by two darkness ticks still won over the thinker")
	z = pick({pt, th}, 11.3)
	assert(#z == 1 and z[1] == pt, "negative: an expired retry still demoted the light")
	th.t_exp = 10.4
	z = pick({pt, th}, 10.2)
	assert(z[1] == th and #z == 1, "a dying thinker must stay at thinker rank above the suspect light")
end)


check("boss approach: ranged keeps clear of a Life Stealer facing the hero, melee keeps the turn", function()
	local facing = 0.9
	local spot = {boss_front_dot = function() return facing end}
	local env = {spot = spot, fight = {dist = function(ax, ay, bx, by) return math.sqrt((ax - bx) ^ 2 + (ay - by) ^ 2) end},
		NPC = {GetAttackRange = function() return 150 end, GetHullRadius = function() return 24 end}}
	fragment("function spot.boss_ranged_gap(", "\nend\n", env, "\nend\n")
	fragment("function spot.boss_ranged_close(", "\nend\n", env, "\nend\n")
	local ls = {x = 0, y = 0, npc = "ls", hull = 48, boss_prof = {life_stealer = true, aoe_r = 500}}
	local d, near, walk = spot.boss_ranged_gap(ls, 700, 0, 1, 568)
	assert(near == 595 and walk == false, "ranged approach walked into the front of a Life Stealer: near=" .. tostring(near))
	assert(spot.boss_ranged_close(ls, 560, 0, 1, 600, "hero") == true, "a ranged hero inside the front arc still swung from the boss block")
	facing = 0.1
	d, near, walk = spot.boss_ranged_gap(ls, 700, 0, 1, 568)
	assert(near == 0 and walk == true, "negative: a Life Stealer facing away still blocked the approach")
	assert(spot.boss_ranged_close(ls, 560, 0, 1, 600, "hero") == false, "negative: behind the boss counted as too close")
	local axe = {x = 0, y = 0, npc = "axe", hull = 48, boss_prof = {cull_hp = 0.32, cull_r = 450}}
	d, near, walk = spot.boss_ranged_gap(axe, 700, 0, 0.2, 440)
	assert(walk == false, "a ranged walk into the cull radius at low health was allowed")

	local function melee(native, turn)
		local run = {boss_path = "old", _dodger = {boss_approach = function(h, b, reach, prev) return {x = 100, y = 0}, turn end}}
		local moved
		local menv = {run = run, shared = {dc_dodger_native_active = native}, ranged = false, range = 150, hx = 0, hy = 0, hp = 1, t = 1,
			boss_tgt = {x = 400, y = 0, hull = 48, npc = "boss"}, pos = {z = 0}, hero = "h", spot = {point_hazard = zero},
			clear_line = yes, walkable = yes, Vector = function(x, y, z) return {x = x, y = y, z = z} end,
			move = function(x, y, label) moved = {x, y, label} return "moved" end, NPC = env.NPC}
		local body = fragment("\t\tlocal native = shared.dc_dodger_native_active", "\t\tif ready then\n", menv,
			"\t\treturn \"none\"\n\tend\nend", "return function()\n\tdo\n")
		return body(), run, moved
	end
	local res, run, moved = melee(true, "left")
	assert(res == "moved" and run.boss_path == "left" and run.focus == "boss" and moved[3] == "approach", "melee approach dropped the dodger turn")
	res, run = melee(true, nil)
	assert(res == "moved" and run.boss_path == "old", "negative: a nil turn wiped the stored melee boss path")
	res, run, moved = melee(false, nil)
	assert(res == "moved" and math.abs(moved[1] - 245) < 1e-9, "melee without the native dodger did not take the direct step")
end)


check("filter_order_core lets an attack order through without the Pilot-only wheel, live-area and stall vetoes", function()
	local function run(o)
		local seg = o.seg or {max_tier = 3, end_danger = 1, end_tti = 1.2}
		local D = {light_attack_ok = yes, returns_to_hazard = no, forecast_veto = no, engage_shield = no}
		local HAZ = {query = function() return o.inside or {danger = 0} end, light_handoff = no, ball_ahead = no,
			eval_segment = function() return seg end}
		local env = {D = D, HAZ = HAZ, shared = {}, check_context = yes, ORDER_MOVE = 1, ORDER_AMOVE = 3, ORDER_ATK = 4,
			Entity = {GetAbsOrigin = function(u) return u == "hero" and {x = 0, y = 0, z = 0} or {x = 800, y = 0, z = 0} end, IsEntity = yes},
			NPC = {GetAttackRange = function() return 150 end, GetAttackRangeBonus = zero}, melee_hulls = function() return 48 end,
			hero_defenses = function() return {gt = 10, ms = 300, hull = 24, hp_frac = 1} end, count_nearby_barrage = function() return 1 end,
			should_dodge = yes, nearest_spotlight = function() return nil end, meteor = no, face_time = function() return 0.1 end,
			WHEEL_ORDER = {lag = 0.05}, TIER_HEAVY = 2, stall_dirs = {{1, 0}}, stall_lane = function() return -1, true end,
			wheel_barrage = yes, order_segment = function() return seg end, os = {clock = zero}, gt_now = function() return 10 end,
			collect_enemies = function() return {}, {}, 0, nil, {} end, check_walkable = function() return false, false end,
			segment_bodyblocked = no, detour_until = 0, detour_side = 0, creep_crowd_penalty = zero}
		fragment("function D.filter_order_core(", "\nend\n", env, "\nend\n")
		return D.filter_order_core("hero", 4, "boss", nil, 3, {encounter = "cogliacci", is_boss = true})
	end
	assert(run({}) == "allow", "a cogliacci attack was blocked by the Pilot-only wheel_barrage or stall-lane veto")
	assert(run({inside = {danger = 0, live_area = {r = 200}}, seg = {max_tier = 1, end_danger = 0}}) == "allow", "an attack was blocked by the Pilot-only live_area flag")
	assert(run({seg = {max_tier = 1, end_danger = 0, live_area = true}}) == "allow", "an attack was blocked by a segment live_area")
	assert(run({inside = {danger = 1, primary = {}}}) == "block", "negative: an attack from inside a live hazard was allowed")
	local blocked = run({seg = {max_tier = 3, end_danger = 1, end_tti = 0.3, wheel_hits = 1}})
	assert(blocked ~= "allow", "negative: an attack into an imminent wheel lane was allowed")
end)


local function tick_env(extra)
	local D = {}
	local env = {D = D, HAZ = {escape = {urgent = function(h) return h and h.urgent end}}, NPC = {IsRunning = yes},
		TIER_HEAVY = 2, TIER_LETHAL = 3, WHEEL_ORDER = {lag = 0.05}, hx = 0, hy = 0, hz_z = 0, hero = "h", hpos = {x = 0, y = 0},
		def = {gt = 10, ms = 300, hull = 24}, can_walk = true, rush_door = false, track = false, spot_sz = nil, shared = {},
		face_time = function() return 0.1 end, filter_fn = yes, hero_forward = function() return 1, 0 end}
	for k, v in pairs(extra or {}) do env[k] = v end
	return env, D
end

check("D.tick resumes a wheel continuation and holds the wheel_finish run", function()
	local env, D = tick_env({collect_wheels = function() return {{wheel = true, id = "w"}}, {} end, wheel_future_risk = function() return 100 end,
		HAZ = {escape = {urgent = no}, eval_segment = function() return {end_danger = 0} end}})
	local body = fragment("\tdo\n\t\tlocal c = D.commit\n\t\tlocal resume\n",
		"\n\tif q.danger <= 0 and not q.outside_safe and can_walk and NPC.IsRunning(hero) then\n\t\tlocal fx, fy = hero_forward(hero)", env,
		"\n\treturn nil, finishing_commit, predictive_intercept\nend", "return function(q)\n\tlocal finishing_commit, predictive_intercept = false, false\n")
	D.follow_wheel = function() return {t_reach = 0.4} end
	D.commit = {continuation = {x = 1}, x = 100, y = 0}
	local q = {danger = 0}
	local r, fin = body(q)
	assert(r == nil and fin == true and q.danger == 3 and q.min_tti == 0.4 and q.primary and q.primary.id == "w", "a live wheel continuation was not resumed")
	D.follow_wheel = function() return nil end
	D.commit = {continuation = {x = 1}, x = 100, y = 0}
	r, fin = body({danger = 0})
	assert(fin == false and D.commit.continuation == nil, "negative: a dead continuation was kept")
	D.wheel_delay = function(c, h, t, ft, lag) return ft, lag end
	D.commit = {wheel_until = 11, sent = true, x = 200, y = 0, remaining = 300}
	r = body({danger = 0})
	assert(r == true and D.state == "step" and D.last_reason == "wheel_finish", "the accepted wheel step was not finished")
	env.wheel_future_risk = function() return 2500 end
	D.commit, D.state, D.last_reason = {wheel_until = 11, sent = true, x = 200, y = 0, remaining = 300}, nil, nil
	r = body({danger = 0})
	assert(r == nil and D.commit.wheel_until == nil, "negative: a risky wheel finish was held")
end)

check("D.tick intercepts ranged and urgent shots ahead and holds a verified jelly crossing", function()
	local seg = {}
	local env, D = tick_env({HAZ = {escape = {urgent = function(h) return h and h.urgent end}, eval_segment = function() return seg end}})
	local body = fragment("\tif q.danger <= 0 and not q.outside_safe and can_walk and NPC.IsRunning(hero) then\n\t\tlocal fx, fy = hero_forward(hero)",
		"\n\tlocal spotlight_drift = false", env, "\n\treturn nil, predictive_intercept\nend",
		"return function(q)\n\tlocal predictive_intercept = false\n")
	seg = {first_hit = {t = 1, ranged_shot = true, sh = "capsule"}, min_tti = 0.7, max_danger = 1, max_tier = 1}
	local q = {danger = 0}
	local _, pi = body(q)
	assert(pi == true and q.primary == seg.first_hit, "a ranged shot 0.7 s ahead was not intercepted")
	seg = {first_hit = {t = 2, urgent = true, sh = "circle"}, min_tti = 0.8, max_danger = 1, max_tier = 2}
	env.rush_door = true
	_, pi = body({danger = 0})
	assert(pi == true, "an urgent escape hazard was waved through on a door rush")
	env.rush_door = false
	seg = {first_hit = {t = 2, sh = "zone", burn = true}, min_tti = 0.3, max_danger = 1, max_tier = 2}
	_, pi = body({danger = 0})
	assert(pi == true, "a burning soft zone was treated as soft")
	seg = {first_hit = {t = 2, sh = "zone"}, min_tti = 0.3, max_danger = 1, max_tier = 2}
	_, pi = body({danger = 0})
	assert(pi == false, "negative: a soft zone was intercepted")
	seg = {first_hit = {t = 1, sh = "capsule", bounce = true}, min_tti = 0.7, max_danger = 1, max_tier = 1}
	_, pi = body({danger = 0})
	assert(pi == false, "negative: a light bounce 0.7 s ahead was intercepted")
	seg = {}
	env.shared.goal = {x = 400, y = 0, until_t = 12}
	D.jelly_path = yes
	local r = body({danger = 1, primary = {jelly = true}})
	assert(r == true and D.last_reason == "jelly_cross" and D.commit == nil, "a verified jelly crossing was interrupted")
	D.last_reason = nil
	env.hero_forward = function() return 0, 1 end
	r = body({danger = 1, primary = {jelly = true}})
	assert(r == nil and D.last_reason == nil, "negative: a hero facing away kept the jelly crossing")
end)

check("D.tick uses the wheel arrival gate", function()
	local arrival, risk, predicted, flying = 1.5, 300, false, {{x = 500, y = 0}}
	local env, D = tick_env({collect_wheels = function() return flying, {}, 0, 0 end,
		wheel_future_risk = function() return risk, {wheel = true, predicted = predicted} end,
		wheel_barrage = no, wheel_phase = function() return 1 end, ctx = {}, WHEEL_HORIZON = 3.3})
	D.wheel_arrival = function() return arrival end
	local body = fragment("\tif q.danger <= 0 and not q.outside_safe and can_walk then\n\t\tlocal flying_w, spawn_w, w_ax, w_ay = collect_wheels(def.gt)",
		"\n\tif q.danger <= 0 and not q.outside_safe and can_walk and not rush_door then", env, "\nend", "return function(q)\n")
	local q = {danger = 0}
	body(q)
	assert(q.danger == 2.5 and q.min_tti == 1.5, "an unpredicted wheel arriving in 1.5 s at risk 300 was ignored")
	arrival, risk, flying = 2.8, 240, {{x = 1}, {x = 2}, {x = 3}}
	q = {danger = 0}
	body(q)
	assert(q.danger == 2.5 and q.min_tti == 2.8, "a three-wheel volley arriving in 2.8 s was ignored")
	arrival, risk, predicted, flying = 1.5, 300, true, {{x = 1}}
	q = {danger = 0}
	body(q)
	assert(q.danger == 0, "negative: a predicted wheel below 460 risk triggered")
	arrival, predicted, risk = 2.5, false, 900
	q = {danger = 0}
	body(q)
	assert(q.danger == 0, "negative: a single wheel 2.5 s out triggered")
end)

check("D.tick lazy dodge excludes urgent shots and meteors, and a self host skips the defensive escape", function()
	local env, D = tick_env({t_escape = 0.3, meteor = function(h) return h and h.meteor end, spotlight_drift = false,
		finishing_commit = false, predictive_intercept = false, COL_LAZY = 1, ctx = {swing_rem = 0},
		try_defensive_escape = function() return true, "bkb" end})
	local body = fragment("\tlocal incoming_ray = q.primary and q.primary.radial_ray", "\t\tlocal used, esc_name = try_defensive_escape(hero, hpos, def, q, best_pt, items_allowed)",
		env, "\t\treturn \"escape\"\n\tend\n\treturn \"none\"\nend", "return function(q, best_pt)\n")
	local pt = {x = 100, y = 0, safe = true}
	local function q(p, tti) return {primary = p, min_tti = tti or 2, all_exact_tti = true, danger = 1, max_tier = 3} end
	assert(body(q({label = "x"}), pt) == false and D.state == "lazy", "control: an exact slow hazard did not wait lazily")
	assert(body(q({hook = true}), pt) ~= false, "a hook shot was dodged lazily")
	assert(body(q({meteor = true}), pt) ~= false, "a meteor was dodged lazily")
	assert(body(q({ranged_shot = true}, 0.8), pt) ~= false, "a ranged shot inside 0.85 s was dodged lazily")
	assert(body(q({urgent = true}), pt) ~= false, "an urgent escape hazard was dodged lazily")
	env.can_walk = false
	assert(body(q({self_host = true}, 0.2), nil) == "none", "a self-hosted infest triggered a defensive escape")
	assert(body(q({label = "y"}, 0.2), nil) == "escape", "negative: a lethal hit with no walk did not escape")
end)


check("should_dodge uses the ready, urgent and clown volley returns instead of the Pilot precaution clause", function()
	local volley = false
	local env = {TIER_LETHAL = 3, TIER_HEAVY = 2, TIER_CHIP = 0, CHIP_THRESH = {}, shared = {}, all_barrier = function() return 0 end,
		NPC = {GetUnitName = function() return "npc_dota_hero_lina" end}, Entity = {GetAbsOrigin = function() return vec(0, 0) end},
		HAZ = {clown_volley = function() return volley end,
			escape = {urgent = fragment("function E.urgent(h)", "\nend\n", {}, "\nend\nreturn E.urgent", "local E = {}\n")}}}
	local sd = fragment("local function should_dodge(hz, tti, def, diff, rush_door, barrage_mult", "\nend\n", env, "\nend\nreturn should_dodge")
	local function def() return {gt = 10, hero = "h", hull = 24, cur_hp = 1000, max_hp = 1000, hp_frac = 1, magic_res = 0.25, phys_red = 0,
		bkb_rem = 0, eth_rem = 0, grave_rem = 0} end
	assert(select(2, sd({jump_ready = true, precaution = true, t = 2, dt = "phys", dmax = 0}, 0.4, def(), 3)) == "jump_ready", "jump_ready lost")
	assert(select(2, sd({gush = true, t = 1, dt = "magic", dmax = 10}, 0.4, def(), 3)) == "gush", "gush lost")
	assert(select(2, sd({flop_ready = true, precaution = true, t = 2, dt = "phys", dmax = 0}, 0.4, def(), 3)) == "escape", "urgent ready row lost")
	local want, why = sd({cleave_ready = true, precaution = true, sh = "cone", t = 2, dt = "phys", dmax = 0}, 0.4, def(), 3)
	assert(want == false and why == "tank_chip", "a zero-damage ready cone was dodged at full HP: " .. tostring(why))
	want, why = sd({ranged_shot = true, t = 1, dt = "phys", dmax = 275}, 0.4, def(), 4)
	assert(want == true and why == "clown_volley", "a late clown shot was tanked: " .. tostring(why))
	want, why = sd({ranged_shot = true, t = 1, dt = "phys", dmax = 275}, 0.4, def(), 2)
	assert(why ~= "clown_volley", "negative: a single early clown shot counted as a volley")
	volley = true
	want, why = sd({ranged_shot = true, t = 1, dt = "phys", dmax = 275}, 0.4, def(), 2)
	assert(want == true and why == "clown_volley", "two clown shots at once were tanked: " .. tostring(why))
end)


check("should_break_channel has no Pilot-only precaution exception", function()
	local brk = fragment("local function should_break_channel(q, def)", "\nend\n", {TIER_LETHAL = 3, TIER_HEAVY = 2}, "\nend\nreturn should_break_channel")
	assert(brk({precaution_only = true, primary = {precaution = true}, max_tier = 3}, {hp_frac = 1}) == true, "a lethal precaution kept the channel")
	assert(brk({max_tier = 1}, {hp_frac = 1}) == false, "negative: a chip threat broke the channel")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r420e movement OK")
