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
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "audit", "t", setmetatable(env, {__index = _G})))()
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local STR, AGI, INT, ALL = 0, 1, 2, 3

local function treads_env(o)
	local env = {casts = 0, clock = o.t or 10, cur = o.cur, prim = o.prim, name = o.name or "npc_dota_hero_axe", on = o.on ~= false}
	env.ui = {pt_abuse = {Get = function() return env.on end}}
	env.run = {}
	env.shared = {player_driving = no}
	env.ext = {}
	env.TAG = "dc_selfplay"
	env.log = function() end
	env.now = function() return env.clock end
	env.hero_restricted = no
	env.fight = {busy = no}
	env.Enum = {Attributes = {DOTA_ATTRIBUTE_STRENGTH = STR, DOTA_ATTRIBUTE_AGILITY = AGI, DOTA_ATTRIBUTE_INTELLECT = INT, DOTA_ATTRIBUTE_ALL = ALL}}
	env.NPC = {GetItem = function(_, n) return n == "item_power_treads" and "pt" or nil end, GetUnitName = function() return env.name end,
		GetMana = function() return 500 end, IsStunned = no}
	env.PowerTreads = {GetStats = function() return env.cur end}
	env.Hero = {GetPrimaryAttribute = function() return env.prim end}
	env.Ability = {IsCastable = yes, CastNoTarget = function(ab, q, push, fast, tag)
		assert(ab == "pt" and tag == "dc_selfplay")
		env.casts = env.casts + 1
		return true
	end}
	env.Entity = {IsAlive = yes}
	fragment("function ext.pt_item(hero)", "ext.DIFF_TABLE = {", env)
	return env
end

check("treads restore the primary attribute", function()
	local e = treads_env({cur = AGI, prim = STR})
	e.ext.pt_tick("hero")
	assert(e.casts == 1, "casts " .. e.casts)
	assert(e.run.pt_press and e.run.pt_press.from == AGI)
	local same = treads_env({cur = STR, prim = STR})
	same.ext.pt_tick("hero")
	assert(same.casts == 0, "toggled at home")
	local uni = treads_env({cur = AGI, prim = ALL})
	uni.ext.pt_tick("hero")
	assert(uni.casts == 1, "universal heroes keep Strength")
end)

check("treads stay untouched when the setting is off", function()
	local e = treads_env({cur = AGI, prim = STR, on = false})
	e.run.pt_cycle = {}
	e.ext.pt_tick("hero")
	assert(e.casts == 0 and e.run.pt_cycle == nil and e.run.pt_scan == nil)
	e.ext.pt_on_cast("hero", 0.4)
	assert(e.casts == 0 and e.run.pt_cycle == nil)
end)

check("treads flip to Intelligence for the cast point", function()
	local e = treads_env({cur = STR, prim = STR})
	e.ext.pt_on_cast("hero", 0.3)
	assert(e.casts == 1, "casts " .. e.casts)
	local c = e.run.pt_cycle
	assert(c and math.abs(c.spend - 10.3) < 1e-9 and math.abs(c.back_at - 10.42) < 1e-9)
	e.cur, e.clock = AGI, 10.2
	e.ext.pt_tick("hero")
	assert(e.casts == 2, "intermediate step not continued")
	e.cur, e.clock = INT, 10.5
	e.ext.pt_tick("hero")
	assert(e.run.pt_cycle == nil and e.casts == 3, "no return to primary after the cast")
end)

check("treads skip short casts, Arc Warden and Intelligence heroes", function()
	local quick = treads_env({cur = STR, prim = STR})
	quick.ext.pt_on_cast("hero", 0.1)
	assert(quick.casts == 0 and quick.run.pt_cycle == nil)
	local agi = treads_env({cur = AGI, prim = AGI})
	agi.ext.pt_on_cast("hero", 0.2)
	assert(agi.casts == 0)
	local arc = treads_env({cur = STR, prim = STR, name = "npc_dota_hero_arc_warden"})
	arc.ext.pt_on_cast("hero", 0.5)
	assert(arc.casts == 0)
	arc.ext.pt_tick("hero")
	assert(arc.casts == 1 and arc.run.pt_press.from == STR, "Arc Warden home is Agility")
	local int = treads_env({cur = STR, prim = INT})
	int.ext.pt_on_cast("hero", 0.5)
	assert(int.casts == 0 and int.run.pt_cycle == nil)
end)

check("treads pause after repeated foreign corrections", function()
	local e = treads_env({cur = AGI, prim = STR})
	for i = 0, 4 do
		e.clock = 10 + i * 0.45
		e.ext.pt_tick("hero")
	end
	assert(e.casts == 4, "casts " .. e.casts)
	assert(e.run.pt_guard.pause and math.abs(e.run.pt_guard.pause - 15.8) < 1e-9)
	e.clock = 15
	e.ext.pt_tick("hero")
	assert(e.casts == 4, "pause ignored")
end)

check("hero brain casts hand the cast point to the treads", function()
	local got
	local env = {hb_fired = true, hb_cp = 0.33, hb_inst = false, hkl = "lina", units = {}, opts = {}, ctx = {}, on_the_move = false, is_arc = false,
		hero = "hero", run = {}, now = function() return 5 end, log = function() end, fight = {},
		ext = {pt_on_cast = function(h, cp) got = {h, cp} end}}
	local r = fragment('	if hb_fired then\n		log("brain", hkl', "	for _, ab in ipairs(ctx.mind and PILOT.model_first(hero, ctx, fight.combo_order(hero)) or fight.combo_order(hero)) do", env, "\nreturn false")
	assert(r == true and got and got[1] == "hero" and got[2] == 0.33)
	got = nil
	env.hb_fired = false
	fragment('	if hb_fired then\n		log("brain", hkl', "	for _, ab in ipairs(ctx.mind and PILOT.model_first(hero, ctx, fight.combo_order(hero)) or fight.combo_order(hero)) do", env, "\nreturn false")
	assert(got == nil)
end)

check("the update tick drives the treads", function()
	local ticked
	local i, j = span("\n	ext.pt_tick(hero)\n", "	if alive and not globe and not wheels and not combo_held() then\n		local yld = PILOT.yielding(t)")
	assert(j - i == #"\n	ext.pt_tick(hero)\n", "tick is not right before the combat block")
	fragment("\n	ext.pt_tick(hero)\n", "	if alive and not globe and not wheels and not combo_held() then\n		local yld = PILOT.yielding(t)",
		{ext = {pt_tick = function(h) ticked = h end}, hero = "hero"})
	assert(ticked == "hero")
end)

check("game end clears treads state and Cogliacci identity", function()
	local run = {pt_cycle = {}, pt_next = 9, pt_press = {}, pt_scan = 3, cog_identity = {}}
	fragment("	run.aw_scan_at, run.aw_runes, fight.aw_rune_spawn_t = nil, nil, nil\n", "	rope_pad_offset = nil", {run = run, fight = {}})
	assert(run.pt_cycle == nil and run.pt_next == 0 and run.pt_press == nil and run.pt_scan == nil and run.cog_identity == nil)
end)

local function boss_env(o)
	local e = {alive = true, dormant = false, hp = o.hp or 400, cap = 10000, clockv = 0}
	e.run = {encounter = o.room or "combat_16_cogliacci_transformed"}
	e.shared = {}
	e.spot = {boss = "cog", active = false, is_stage_boss = function(_, n) return n ~= "" end}
	e.ui = {fight = {Get = yes}}
	e.enemies = {}
	e.any_boss = nil
	e.fight = {enemies = function() return e.enemies end}
	e.backstage_open = no
	e.Entity = {IsEntity = yes, IsAlive = function() return e.alive end, IsDormant = function() return e.dormant end,
		GetHealth = function() return e.hp end, GetMaxHealth = function() return e.cap end, GetAbsOrigin = function() return {x = 0, y = 0} end}
	e.Entities = {Contains = yes}
	e.NPC = {GetUnitName = function() return o.name or "npc_dota_boss_cogliacci" end}
	e.os = {clock = function() return e.clockv end}
	fragment("function spot.cog_room()", "function spot.scan(hero, t)", e)
	e.spot.find_any_boss = function() return e.any_boss end
	return e
end

check("Cogliacci identity survives a short spotlight gap", function()
	local e = boss_env({})
	e.spot.publish_boss(100)
	assert(e.shared.stage_boss == "cog" and e.shared.boss_active_name == "npc_dota_boss_cogliacci")
	local id = e.run.cog_identity
	assert(id and id.low == true and id.at == 100 and id.npc == "cog")
	e.dormant, e.spot.active = true, true
	e.spot.publish_boss(101)
	assert(e.shared.stage_boss == nil, "dormant boss published")
	assert(e.shared.boss_active_name == "npc_dota_boss_cogliacci" and id.light == 101)
	e.spot.active = false
	e.spot.publish_boss(101.5)
	assert(e.shared.boss_active_name == "npc_dota_boss_cogliacci", "lights grace")
	e.spot.publish_boss(102.5)
	assert(e.shared.boss_active_name == nil and e.run.cog_identity == id)
	e.spot.publish_boss(110)
	assert(e.run.cog_identity == nil, "identity outlived 9 s")
end)

check("other bosses carry no identity and stop at the open gate", function()
	local e = boss_env({room = "combat_9_sven_automaton", name = "npc_dota_sven_automaton"})
	e.spot.publish_boss(50)
	assert(e.shared.stage_boss == "cog" and e.run.cog_identity == nil)
	e.dormant = true
	e.spot.publish_boss(51)
	assert(e.shared.stage_boss == nil and e.shared.boss_active_name == nil)
	e.dormant, e.run.backstage_open = false, true
	e.spot.publish_boss(52)
	assert(e.shared.stage_boss == nil, "published after the gate opened")
end)

check("final quiet holds only after a low transformed Cogliacci left", function()
	local e = boss_env({hp = 300})
	e.spot.publish_boss(200)
	e.alive = false
	assert(e.spot.final_quiet("hero", 203) == true)
	e.enemies = {{}}
	assert(e.spot.final_quiet("hero", 203) == false, "enemies present")
	e.enemies = {}
	assert(e.spot.final_quiet("hero", 210) == false, "after 9 s")
	e.alive = true
	assert(e.spot.final_quiet("hero", 203) == false, "boss still alive")
	local high = boss_env({hp = 9000})
	high.spot.publish_boss(200)
	high.alive = false
	assert(high.spot.final_quiet("hero", 202) == false, "boss was not low")
	local first = boss_env({room = "combat_15_cogliacci", hp = 100})
	first.spot.publish_boss(200)
	first.alive = false
	assert(first.spot.final_quiet("hero", 202) == false, "first phase")
end)

check("think holds on the final quiet and the update publishes the boss", function()
	local task
	local env = {now = function() return 1 end, hero = "hero", run = {cog_chase = {}, boss_path = {}}, quiet = true}
	env.spot = {final_quiet = function(h, t) assert(h == "hero" and t == 1) return env.quiet end}
	env.set_task = function(a, b) task = a .. "/" .. b end
	local first, last = "	if spot.final_quiet(hero, now()) then", "	if Entity.IsAlive(hero) and not run.in_airlock and not run.in_vestibule"
	assert(fragment(first, last, env, "\nreturn 'pass'") == nil and task == "hold/final result" and env.run.cog_chase == nil)
	task, env.quiet, env.run.cog_chase = nil, false, {}
	assert(fragment(first, last, env, "\nreturn 'pass'") == "pass" and task == nil and env.run.cog_chase ~= nil)
	local published
	local u = {hero = "hero", t = 7, run = {}, Entity = {IsAlive = no}, shared = {},
		spot = {scan = function() end, publish_boss = function(t) published = t end}}
	fragment("	if Entity.IsAlive(hero) then spot.scan(hero, t) else spot.active, spot.aim, spot.best = false, nil, nil end\n", "	ext.tick(hero, t)", u)
	assert(published == 7, "update does not publish through spot.publish_boss")
end)

if #failed > 0 then error(#failed .. " failed:\n" .. table.concat(failed, "\n")) end
