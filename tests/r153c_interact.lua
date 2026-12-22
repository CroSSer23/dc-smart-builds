local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function span(first, last)
	local i = assert(src:find(first, 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return i, j
end
local function fragment(first, last, env, tail, head, keep_last)
	local i, j = span(first, last)
	local body = src:sub(i, keep_last and j + #last - 1 or j - 1)
	return assert(load((head or "") .. body .. (tail or ""), "interact", "t", setmetatable(env, {__index = _G})))()
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local HEAD = "return function()\n"

local V = {}
V.__index = V
V.__sub = function(a, b) return setmetatable({x = a.x - b.x, y = a.y - b.y}, V) end
function V:Length2D() return math.sqrt(self.x * self.x + self.y * self.y) end
local function vec(x, y) return setmetatable({x = x, y = y}, V) end

local function world()
	local w = {T = 100, custom = true, threat = nil, obj = true, opt = true, tasks = {}, casts = 0, logs = {}}
	w.hero = {name = "npc_dota_hero_axe", x = 0, y = 0, idx = 1, hp = 1000, maxhp = 1000}
	w.run = {encounter = "combat_3_frogs", in_airlock = false, objectives = {}}
	w.plates = {watch_approach = yes}
	w.env = {
		plates = w.plates, run = w.run, now = function() return w.T end, TAG = "tag",
		ORDER = {DOTA_UNIT_ORDER_MOVE_TO_TARGET = 1},
		ui = {objectives = {Get = function() return w.obj end}, optional = {Get = function() return w.opt end}, fight = {Get = yes}},
		spot = {active = false},
		hp_frac = function(h) return h.hp / h.maxhp end,
		fight = {enemies = function() return w.foes or {} end},
		ext = {custom = function() return w.custom end, enabled = yes},
		shared = {hero_spell = function(_, name)
			if name == "ability_dark_carnival_open_chest" or name == "ability_dark_carnival_channel_outpost" then return name end
		end},
		__require = function() return {objective_danger = function() return w.threat end} end,
		__reset_pchan = function() end,
		__hero_channel_like = function(h) return h.chan == true end,
		set_task = function(a, b) w.tasks[#w.tasks + 1] = b or a end,
		log = function(m) w.logs[#w.logs + 1] = m end,
		order = function() return true end,
		order_interact = function() return true end,
		walk_to = function() w.walked = true end,
		attack = function() w.attacked = true end,
		outpost_done = function(n) return n.done == true end,
		Entity = {IsAlive = function(e) return e.alive ~= false end, GetAbsOrigin = function(e) return vec(e.x, e.y) end,
			GetIndex = function(e) return e.idx end, GetHealth = function(e) return e.hp or 100 end,
			GetMaxHealth = function(e) return e.maxhp or 100 end, IsSameTeam = no},
		Entities = {Contains = function(e) return e.gone ~= true end},
		NPC = {HasModifier = no, GetModifiers = function(e) return e.mods or {} end, HasState = no,
			IsChannellingAbility = function(e) return e.chan == true end, GetUnitName = function(e) return e.name end,
			GetMana = function() return 100 end},
		Modifier = {GetName = function(m) return m end},
		Enum = {ModifierState = {MODIFIER_STATE_OUT_OF_GAME = 1, MODIFIER_STATE_INVULNERABLE = 2}},
		Ability = {IsCastable = yes, CastTarget = function() w.casts = w.casts + 1 return true end},
	}
	fragment("plates.interact = {}\ndo\n", "function spot.party_allies(hero, center, radius)", w.env)
	w.I = w.plates.interact
	w.chest = {name = "npc_dota_dark_carnival_elite_chest", x = 100, y = 0, idx = 7}
	w.post = {name = "npc_dota_dark_carnival_channel_outpost", x = 150, y = 0, idx = 9}
	return w
end

check("chest begin owns run.interaction with a 1.15 s deadline", function()
	local w = world()
	assert(w.I.chest(w.hero, w.chest) == true, "chest not started")
	local it = w.run.interaction
	assert(it and it.kind == "chest" and it.target == w.chest and it.hero == w.hero, "no interaction")
	assert(math.abs(it.deadline - 101.15) < 1e-9 and w.run.chest_watch == it and w.casts == 1, "deadline or watch")
	w.T = 100.5
	assert(w.I.wait(w.hero, w.T) == true and w.tasks[#w.tasks] == "chest", "control: in-range wait dropped")
	w.T = 101.1
	assert(w.I.wait(w.hero, w.T) == true, "cancelled before the deadline")
	w.T = 101.2
	assert(w.I.wait(w.hero, w.T) == false and w.run.interaction == nil and w.run.chest_watch == nil, "kept past the deadline")
	assert(w.logs[#w.logs] == "interaction: retry, no completion")
end)

check("a seen chest channel outlives the deadline until it ends", function()
	local w = world()
	w.I.chest(w.hero, w.chest)
	w.hero.chan, w.T = true, 100.5
	assert(w.I.wait(w.hero, w.T))
	w.T = 103
	assert(w.I.wait(w.hero, w.T) == true, "live channel cancelled")
	w.hero.chan, w.T = false, 104
	assert(w.I.wait(w.hero, w.T) == true, "cancelled on the first quiet frame")
	w.T = 104.5
	assert(w.I.wait(w.hero, w.T) == false and w.run.interaction == nil, "ended channel kept")
end)

check("distance over 390, hero change, objectives off and the airlock flag cancel", function()
	local cases = {
		function(w) w.hero.x = -300 end,
		function(w) return {name = "x", x = 0, y = 0, idx = 2} end,
		function(w) w.obj = false end,
		function(w) w.run.in_airlock = true end,
		function(w) w.run.encounter = "combat_4_owls" end,
	}
	for i, mutate in ipairs(cases) do
		local w = world()
		w.I.chest(w.hero, w.chest)
		w.T = 100.3
		assert(w.I.wait(w.hero, w.T) == true, "control " .. i)
		local other = mutate(w)
		assert(w.I.wait(other or w.hero, w.T) == false, "case " .. i .. " kept")
		assert(w.run.interaction == nil and w.run.chest_watch == nil and w.run.channel_wait == nil, "case " .. i .. " state")
	end
	local w = world()
	w.I.chest(w.hero, w.chest)
	w.hero.x = -280
	assert(w.I.wait(w.hero, 100.3) == true, "380 u cancelled")
end)

check("opened chest is recorded and the retry slot cleared", function()
	local w = world()
	w.I.chest(w.hero, w.chest)
	w.chest.mods = {"modifier_dark_carnival_chest_opened"}
	assert(w.I.wait(w.hero, 100.4) == false)
	assert(w.run.opened_chests[7] == true and w.run.interact_retry[w.chest] == nil and math.abs(w.run.chest_loot_until - 103) < 1e-9)
	assert(w.I.chest_available(w.chest, w.chest.name) == false, "opened chest offered again")
end)

check("outpost channel waits 6.6 s and a threat defers it", function()
	local w = world()
	assert(w.I.begin(w.hero, w.post, "outpost") == true)
	assert(w.run.channel_wait == w.run.interaction and w.run.chest_watch == nil and w.tasks[#w.tasks] == "channel")
	w.T = 106.5
	assert(w.I.wait(w.hero, w.T) == true, "outpost dropped before 6.6 s")
	w.T = 106.7
	assert(w.I.wait(w.hero, w.T) == false and w.run.interaction == nil, "outpost kept past 6.6 s")
	assert(w.I.deferred(w.post) and not w.I.deferred(w.chest), "retry delay")
	w.T = 110
	assert(w.I.begin(w.hero, w.post, "outpost") == true)
	w.threat = "lethal"
	assert(w.I.wait(w.hero, 110.2) == false and w.run.interaction == nil and w.I.deferred(w.post), "threat ignored")
	w.custom, w.T = false, 113
	assert(w.I.begin(w.hero, w.post, "outpost") == true, "capture refused with the custom dodger off")
	w.opt = false
	assert(w.I.wait(w.hero, 113.1) == false, "optional off kept the outpost")
end)

check("a losing outpost channel hands control back to the brain", function()
	local w = world()
	w.I.begin(w.hero, w.post, "outpost")
	w.hero.chan, w.foes = true, {{}, {}}
	assert(w.I.wait(w.hero, 101) == true, "control: safe channel cancelled")
	w.hero.hp = 300
	assert(w.I.wait(w.hero, 101.5) == false and w.run.interaction == nil and w.I.deferred(w.post), "channel kept at 30% HP")
	local u, hp, foes = w.I.channel_unsafe(w.hero, {x = 0, y = 0})
	assert(u == true and hp == 0.3 and #foes == 2)
	w.hero.hp, w.foes = 900, {{}, {}, {}, {}, {}, {}, {}, {}, {}, {}}
	assert(w.I.channel_unsafe(w.hero, {x = 0, y = 0}) == true, "ten foes")
end)

local function gate(combo, has, waits)
	local calls = {cancel = 0, wait = 0, hud = 0}
	local env = {combo_held = function() return combo end, ext = {reason = ""}, shared = {}, t = 100, hero = "hero",
		run = {interaction = has and {} or nil}, read_hud = function() calls.hud = calls.hud + 1 end,
		ui = {sideshows = {Get = no}}, side = {detect_kind = function() end}, os = {clock = function() return 0 end},
		__require = function() return {cancel = function() end, busy = no} end,
		plates = {interact = {cancel = function() calls.cancel = calls.cancel + 1 end,
			wait = function() calls.wait = calls.wait + 1 return waits end}}}
	local r = fragment("\tif t >= (run.next_think or 0) and (not run._was_dc_dodge or os.clock() >= (run._obj_hud_next or 0)) then\n", "\tlocal alive = Entity.IsAlive(hero)\n",
		env, "return 'past'\nend", HEAD)()
	return r, calls
end

check("update gate: combo cancels, a live interaction holds the tick", function()
	local r, c = gate(true, true, true)
	assert(r == "past" and c.cancel == 1 and c.wait == 0, "combo kept the interaction")
	r, c = gate(false, true, true)
	assert(r == nil and c.wait == 1 and c.hud == 1, "live interaction not holding")
	r, c = gate(false, true, false)
	assert(r == "past" and c.wait == 1, "cancelled interaction still holds")
	r, c = gate(false, false, true)
	assert(r == "past" and c.wait == 0 and c.cancel == 0, "control: idle tick touched the interaction")
end)

check("update no longer derives run.interaction from chest_watch", function()
	local run = {chest_watch = {channeling = true, room = "r", started = 99}, encounter = "r", route_grid = nil}
	fragment("\tif run.route_grid and t >= run.route_until then run.route_grid = nil end\n", "\tlocal hidx = Entity.GetIndex(hero)\n",
		{run = run, t = 100}, "return 'past'\nend", HEAD)()
	assert(run.interaction == nil, "chest_watch still produces run.interaction")
end)

check("outposts route through the interaction begin", function()
	local begun
	local function step(d)
		local walked
		local env = {free = "op", pos = vec(0, 0), run = {}, hero = "hero", set_task = function() end,
			Entity = {GetAbsOrigin = function() return vec(d, 0) end},
			objective_walk = function(_, _, r) walked = r end,
			plates = {interact = {begin = function(_, n, k) begun = k return n == "op" end}}}
		local r = fragment("\t\tif free then\n\t\t\trun.op_target = free\n\t\t\tlocal fpos = Entity.GetAbsOrigin(free)\n",
			'\t\t\treturn plates.interact.begin(hero, free, "outpost")\n', env, "\t\tend\nend", HEAD, true)()
		return r, walked
	end
	begun = nil
	local r, walked = step(400)
	assert(r == true and walked == 125 and begun == nil, "control: far outpost not walked")
	r, walked = step(150)
	assert(r == true and walked == nil and begun == "outpost", "near outpost bypassed begin")
end)

check("airlock chests use the shared interaction", function()
	local got = {}
	local env = {hero = "hero", plates = {interact = {
		chest_available = function(n, name) got.avail = name return true end,
		chest = function(h, c) got.chest = c return "started" end}}}
	local avail, open = fragment("\tlocal function is_backstage_chest(name, n, for_quest)\n", '\tlocal required = wants("OpenEliteChest")\n',
		env, "return is_backstage_chest, open_chest_npc")
	assert(avail("npc_dota_dark_carnival_elite_chest", "c", true) == true and got.avail == "npc_dota_dark_carnival_elite_chest")
	assert(avail("npc_dota_treasure_chest", "c", true) == false, "quest accepts a plain chest")
	assert(avail("npc_dota_treasure_chest", "c", false) == true, "control: bonus chest rejected")
	assert(open("c") == "started" and got.chest == "c")
end)

check("outposts-complete event drops only an outpost interaction", function()
	local function fire(kind)
		local run = {interaction = {kind = kind}, encounter = "e", stage_start_at = 5}
		fragment("\t\tif data.notification_type == 16 and tonumber(data.objective_type) == 5 then\n", '\t\t\tlog("outposts complete", run.encounter)',
			{data = {notification_type = 16, objective_type = 5}, run = run, __reset_pchan = function() end}, "end")
		return run
	end
	local r = fire("outpost")
	assert(r.interaction == nil and r.next_order == 0 and r.next_think == 0)
	assert(fire("chest").interaction ~= nil, "control: chest interaction dropped")
end)

check("game end clears interaction retries", function()
	local run = {interaction = {}, interact_retry = {x = {}}, hand = {}}
	fragment("\trun.guard_zone, run.frontline, run.manual_until, run.hand = nil, false, nil, nil\n", "\tif run.jr_room then pcall(run.jr_room", {run = run, shared = {}})
	assert(run.interaction == nil and run.interact_retry == nil)
end)

check("dodger objective danger breaks only unsafe captures", function()
	local q
	local env = {D = {}, shared = {dc_dodger_native_active = true},
		HAZ = {active_list = function() return {1} end, safe_zones = function() return {} end, query = function() return q end},
		Entity = {GetAbsOrigin = function() return vec(0, 0) end}, hero_defenses = function() return {gt = 1, hp_frac = 0.9} end,
		count_nearby_barrage = function() return 0 end, should_dodge = yes,
		should_break_channel = function(qq) return qq.max_tier >= 3 end}
	fragment("function D.objective_danger(hero, diff)", "function D.air_tick(hero, t)", env)
	q = {max_tier = 3, primary = {label = "fire"}}
	assert(env.D.objective_danger("hero", 3) == "fire")
	q = {max_tier = 1}
	assert(env.D.objective_danger("hero", 3) == nil, "control: harmless hazard broke the channel")
	env.shared.dc_dodger_native_active, q = false, {max_tier = 3}
	assert(env.D.objective_danger("hero", 3) == nil, "inactive dodger reported danger")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r153c interact OK")
