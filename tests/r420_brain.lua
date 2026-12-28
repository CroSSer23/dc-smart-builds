local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function span(first, last)
	local i = assert(src:find(first, 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return i, j
end
local function cut(first, last)
	local i, j = span(first, last)
	return src:sub(i, j - 1)
end
local function fragment(first, last, env, tail, head, skip)
	local body = cut(first, last)
	if skip then body = body:sub(#first + 1) end
	return assert(load((head or "") .. body .. (tail or ""), "r420", "t", setmetatable(env, {__index = _G})))()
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
local V = {}
V.__index = V
V.__sub = function(a, b) return setmetatable({x = a.x - b.x, y = a.y - b.y, z = 0}, V) end
function V:Length2D() return math.sqrt(self.x * self.x + self.y * self.y) end
local function vec(x, y) return setmetatable({x = x, y = y, z = 0}, V) end

local function cast_env(o)
	local casts = {}
	local env = {rd = {save_sent = function() end}, ready = yes, has = function(b, bit) return b == bit end,
		B_TOGGLE = 1, B_UNIT = 2, B_NO_TARGET = 4, B_POINT = 8,
		fight = {nether_ward = no, cast_route_ok = yes, save_protected = function(u) return o.protected == u end},
		Ability = {GetName = function(ab) return ab end, GetBehavior = function(ab) return ab:find("enrage", 1, true) and 4 or 2 end,
			GetCastRange = function() return 700 end,
			CastNoTarget = function(ab) casts[#casts + 1] = ab return true end,
			CastTarget = function(ab, tgt) casts[#casts + 1] = ab .. ">" .. tgt return true end},
		NPC = {HasModifier = function(_, m) return o.mods and o.mods[m] == true end, GetCastRangeBonus = zero},
		Entity = {GetAbsOrigin = function() return vec(0, 0) end}}
	fragment("function rd.cast_spell_on(", "\nfunction rd.try_item_self(", env)
	return env.rd.cast_spell_on, casts
end

check("reactive saves skip a unit already under Shallow Grave or False Promise", function()
	local fn, casts = cast_env({protected = "ally"})
	assert(fn("hero", "dazzle_shallow_grave_dc", "ally", nil, 300, "t", false) == false and #casts == 0, "second grave on a graved ally")
	assert(fn("hero", "oracle_false_promise", "ally", nil, 300, "t", false) == false and #casts == 0, "second promise on a promised ally")
	assert(fn("hero", "dazzle_shallow_grave_dc", "other", nil, 300, "t", false) == true and casts[1] == "dazzle_shallow_grave_dc>other", "negative: unprotected ally lost the save")
end)

check("reactive Enrage is not recast while Enrage is up", function()
	local fn, casts = cast_env({mods = {modifier_ursa_enrage_dc = true}})
	assert(fn("hero", "ursa_enrage_dc", "hero", nil, 0, "t", false) == false and #casts == 0, "Enrage recast while active")
	fn, casts = cast_env({})
	assert(fn("hero", "ursa_enrage", "hero", nil, 0, "t", false) == true and casts[1] == "ursa_enrage", "negative: Enrage blocked without the buff")
end)

check("reactive Satanic needs a hittable enemy and working heals", function()
	local units = {}
	local env = {NPC = {HasModifier = no}, rd = {}, fight = {}}
	local used = {}
	env.rd.try_item_self = function(_, _, name) used[#used + 1] = name return true end
	env.fight.can_heal = yes
	env.fight.can_drain = function(_, u) return u == units end
	local fn = fragment('rd.try_item_self(hero, inv, "item_royale_with_cheese", t, mana, tag, push, reason) then return true end\n\t\t\tend\n',
		'\t\t\tif enemies_950 > 0 and not NPC.HasModifier(hero, "modifier_item_bloodstone_active")', env,
		"\nreturn false end", "return function(hero, inv, enemies_950, self_disarm, units, t, mana, tag, push, reason)\n", true)
	assert(fn("hero", {item_satanic = 1}, 1, false, units, 5, 100, "t", false, "low") == true and used[1] == "item_satanic", "control: Satanic not used")
	used = {}
	assert(fn("hero", {item_satanic = 1}, 1, false, {}, 5, 100, "t", false, "low") == false and #used == 0, "Satanic fired with nothing to drain")
	env.fight.can_heal = no
	assert(fn("hero", {item_satanic = 1}, 1, false, units, 5, 100, "t", false, "low") == false and #used == 0, "Satanic fired under heal block")
	env.fight.can_heal = yes
	assert(fn("hero", {}, 1, false, units, 5, 100, "t", false, "low") == false and #used == 0, "Satanic probed without the item")
end)

check("dodger treats Pierce the Veil as ethereal", function()
	local list = fragment("local ETHEREAL_MODS = {", "local UNKILLABLE_MODS", {}, "return ETHEREAL_MODS")
	local set = {}
	for _, m in ipairs(list) do set[m] = true end
	assert(set.modifier_ghost_state, "control: ghost state lost")
	assert(set.modifier_muerta_pierce_the_veil_buff, "Pierce the Veil not ethereal")
	assert(not set.modifier_muerta_pierce_the_veil, "the permanent passive modifier counted as ethereal")
	local unk = fragment("local UNKILLABLE_MODS = {", "local SUSTAIN_MODS", {}, "return UNKILLABLE_MODS")
	assert(table.concat(unk, ","):find("modifier_dazzle_shallow_grave_dc", 1, true), "Shallow Grave dc not unkillable")
end)

check("Chain Frost windup favours a sidestep around Lich", function()
	local fn = fragment("local sc = bonus + roshan_bonus - t_reach*reach_w - seg.exposure*2000\n", "\t\t\tif strictly_safe and pull and dist > 10 and def.bkb_rem", {},
		"\nreturn sc end", "return function(sc, strictly_safe, pull, dist, q, ctx, hx, hy, dx, dy)\n", true)
	local q = {primary = {chain_frost = true, layer = "cast", x = 0, y = 0}}
	local radial = fn(1000, true, nil, 200, q, nil, 400, 0, 200, 0)
	local side = fn(1000, true, nil, 200, q, nil, 400, 0, 0, 200)
	assert(side == 1000 and math.abs(radial - 820) < 1e-6, "radial run not penalised: " .. tostring(radial))
	assert(fn(1000, true, nil, 200, q, {manual_play = true}, 400, 0, 200, 0) == 1000, "manual play penalised")
	assert(fn(1000, true, nil, 200, {primary = {chain_frost = true, layer = "lin", x = 0, y = 0}}, nil, 400, 0, 200, 0) == 1000, "live ball penalised")
	assert(fn(1000, true, nil, 200, q, nil, 100, 0, 200, 0) == 1000, "point-blank penalised")
end)

check("Life Drain is a unit-target buff, not a 1200 blast", function()
	local kv = fragment("local KV_ABILITIES = {", "\n}\n", {}, "\n}\nreturn KV_ABILITIES")
	local ld = kv.dark_carnival_pugna_automaton_life_drain
	assert(ld and ld.sh == "buff" and ld.r == nil and ld.dmax == 120, "Life Drain still a circle")
	assert(kv.dark_carnival_pugna_automaton_nether_blast.r == 250, "control: Nether Blast radius lost")
	local H = {}
	fragment("H.UNIT_GEOMETRY_KEYS = {", "\n}\n", {H = H}, "\n}\n")
	assert(H.UNIT_GEOMETRY_KEYS.dark_carnival_pugna_automaton_life_drain == nil, "Life Drain radius override kept")
	assert(H.UNIT_GEOMETRY_KEYS.dark_carnival_pugna_automaton_nether_blast, "control: geometry keys lost")
end)

local function drain_scan(o)
	local names = {pugna = "npc_dota_pugna_automaton", dcp = "npc_dota_dark_carnival_pugna_automaton"}
	local env = {TIER_LETHAL = 3, safe_uname = function(n) return names[n] end,
		Entity = {IsEntity = function(e) return e ~= nil end, IsAlive = yes, GetAbsOrigin = function() return {x = 10, y = 20, z = 0} end,
			GetIndex = function() return 7 end},
		H = {can_interrupt_drain = function(h, s, t) return o.interrupt == true and h == "hero" and t == 5 and s ~= nil end}}
	local fn = fragment("\t\t\t\t\t\t\telseif not siphon and not (src and Entity.IsEntity(src) and Entity.IsAlive(src)) then\n",
		"\n\t\t\t\t\t\tend\n\t\t\t\t\tend\n\t\t\t\tend\n\t\t\tend\n\t\tend\n\tend\n\tif t >= next_prune_t", env,
		"\nreturn active end", "return function(hero, t, siphon, src, npcs, active)\nif false then\n")
	return fn("hero", 5, false, o.src, o.npcs or {}, o.active or {})
end

check("drain scan drops the escape zone while the bot interrupts", function()
	local a = drain_scan({src = "pugna", interrupt = false})
	assert(a["drain:7"] and a["drain:7"].r == 1460, "control: drain zone lost")
	a = drain_scan({src = "pugna", interrupt = true, active = {["drain:7"] = {}}})
	assert(a["drain:7"] == nil, "drain zone kept while interrupting")
	a = drain_scan({npcs = {"dcp"}, interrupt = false})
	assert(a["drain:7"], "Dark Carnival Pugna automaton not resolved as drain source")
end)

local function interrupt_env(o)
	local reg = {}
	local env = {run = {on = true, encounter = o.room or "combat_4_pugna_automaton", minigame = o.minigame},
		ui = {fight = toggle(true)}, wants = function(k) return o.want == k end, hp_frac = function() return o.hp or 1 end,
		PILOT = {yielding = function() return o.yield == true end}, clear_line = yes,
		NPC = {GetUnitName = function(n) return n == "pugna" and "npc_dota_dark_carnival_pugna_automaton" or "npc_dota_x" end,
			IsStunned = no, IsVisible = yes},
		Entity = {IsSameTeam = no, IsDormant = no, GetAbsOrigin = function(n) return n == "hero" and vec(0, 0) or vec(150, 0) end},
		fight = {busy = no, can_strike = function(_, u) return o.reach ~= false and u.npc ~= nil end},
		spot = {boss_live_state = function() return {life_drain = o.drain ~= false} end},
		__require = function() return reg end}
	fragment("function spot.can_interrupt_drain(hero, src, t)", "local function target_in_range(", env)
	return env.spot, reg
end

check("drain interrupt commits only on an immediate hit", function()
	local sp, reg = interrupt_env({})
	assert(reg.can_interrupt_drain == sp.can_interrupt_drain, "hazards cannot see the interrupt rule")
	assert(sp.can_interrupt_drain("hero", "pugna", 5) == true, "control: no interrupt")
	assert(not interrupt_env({drain = false}).can_interrupt_drain("hero", "pugna", 5), "interrupt without a channel")
	assert(not interrupt_env({reach = false}).can_interrupt_drain("hero", "pugna", 5), "interrupt chases out of range")
	assert(not interrupt_env({hp = 0.5}).can_interrupt_drain("hero", "pugna", 5), "interrupt at low hp")
	assert(not interrupt_env({minigame = true}).can_interrupt_drain("hero", "pugna", 5), "interrupt in a minigame")
	assert(not interrupt_env({room = "combat_3_x"}).can_interrupt_drain("hero", "pugna", 5), "interrupt outside the boss fight")
	assert(not interrupt_env({yield = true}).can_interrupt_drain("hero", "pugna", 5), "interrupt during an Umbrella dodge")
	assert(not sp.can_interrupt_drain("hero", "other", 5), "interrupt on a non-Pugna unit")
	local u = {npc = "pugna", boss_state = {life_drain = true}}
	assert(sp.drain_target("hero", {{npc = "x"}, u}, 5) == u, "drain target not found")
end)

check("boss live state marks a channelled Life Drain", function()
	local function st(name, channel)
		local env = {run = {}, spot = {boss_profile = function() end, BOSS_DANGER_CASTS = {}},
			__require = function() return {EXTRA_SLOTS = {}, ls_rage = no} end, now = function() return 5 end,
			Entity = {GetIndex = function() return 3 end, IsAbility = yes},
			NPC = {GetModifiers = function() return {} end, GetUnitName = function() return "npc_dota_pugna_automaton" end,
				GetAbilityByIndex = function(_, i) return i == 0 and "ab" or nil end},
			Ability = {IsPassive = no, IsInAbilityPhase = no, IsChannelling = function() return channel end, GetName = function() return name end}}
		fragment("function spot.boss_live_state(npc, name, t_now)", "function spot.boss_aoe_radius(", env)
		return env.spot.boss_live_state("npc", "npc_dota_pugna_automaton", 5)
	end
	assert(st("dark_carnival_pugna_automaton_life_drain", true).life_drain == true, "Life Drain channel not flagged")
	assert(not st("dark_carnival_pugna_automaton_nether_blast", true).life_drain, "other channel flagged")
end)

check("combat finish prefers the drain interrupt", function()
	local env = {run = {encounter = "combat_4_pugna_automaton"}, fight = {brawl = false}, shared = {}, wants = no,
		spot = {active = false}, ui = {ported_extra = toggle(true)}, ext = {formation_focus = no, elite_finish = function() return "elite" end}}
	local fn = fragment('set_task("fight", "duel")\n\t\treturn true\n\tend\n\n', "\tlocal target = finish or target_in_range", env,
		"\nreturn finish end", "return function(hero, units, pos, range, goal, exit_rush, door_left, t)\n", true)
	env.spot.drain_target = function() return "pugna" end
	assert(fn("hero", {}, vec(0, 0), 500, nil, nil, nil, 5) == "pugna", "drain interrupt lost to the elite finish")
	assert(fn("hero", {}, vec(0, 0), 500, nil, nil, true, 5) == false, "drain interrupt at the door")
	env.spot.drain_target = function() end
	assert(fn("hero", {}, vec(0, 0), 500, nil, nil, nil, 5) == "elite", "control: elite finish lost")
	local pf = fragment("\tlocal pf = not goal", "\n", {ext = {formation_focus = function() return "P" end}},
		"\nreturn pf end", "return function(goal, boss_chase, drain, hero, units, pos, hp, t, exit_rush, range)\n")
	assert(pf(nil, nil, "pugna") == false and pf(nil, nil, nil) == "P", "formation focus replaces the drain target")
	local cond = cut("\tif boss_tgt and target ~= boss_tgt and not run.coffin_tgt", " then\n"):gsub("^\tif ", "")
	local boss = assert(load("return function(boss_tgt, target, drain, run) return " .. cond .. " end", "boss", "t", {}))()
	assert(not boss("b", "pugna", "pugna", {}) and boss("b", "x", nil, {}), "boss priority replaces the drain target")
end)

local MS = {MODIFIER_STATE_INVULNERABLE = 1, MODIFIER_STATE_UNTARGETABLE = 2, MODIFIER_STATE_OUT_OF_GAME = 3, MODIFIER_STATE_ATTACK_IMMUNE = 4}
local function chest_env(o)
	local env = {run = {}, ELITE_CHEST = "npc_dota_dark_carnival_elite_chest", Enum = {ModifierState = MS},
		I = {deferred = no}, Heroes = {GetLocal = function() return "hero" end},
		Modifier = {GetName = function() return "" end},
		Entity = {IsAlive = yes, IsDormant = no, IsSameTeam = function() return o.ally == true end, GetHealth = function() return 50 end,
			GetIndex = function() return 9 end},
		NPC = {IsWaitingToSpawn = no, HasModifier = no, GetModifiers = function() return {} end,
			HasState = function(_, s) return o.state == s end}}
	fragment("local function chest_done(target, name)", "function I.cancel()", env)
	return env.I
end

check("resource crates are filtered before ranking", function()
	local I = chest_env({})
	assert(I.chest_available("c", "npc_dota_crate", "hero") == true, "control: healthy crate rejected")
	assert(I.chest_available("c", "npc_dota_vase") == true, "control: crate without hero argument rejected")
	assert(chest_env({state = 2}).chest_available("c", "npc_dota_crate", "hero") == false, "untargetable crate kept")
	assert(chest_env({state = 4}).chest_available("c", "npc_dota_vase", "hero") == false, "attack-immune vase kept")
	assert(chest_env({ally = true}).chest_available("c", "npc_dota_crate", "hero") == false, "allied crate kept")
	assert(chest_env({ally = true}).chest_available("c", "npc_dota_dark_carnival_elite_chest", "hero") == true, "negative: chest filtered as a crate")
	assert(chest_env({state = 1}).resource_crate("hero", "c", "npc_dota_crate") == false, "invulnerable crate kept")
	assert(I.resource_crate("hero", "c", "npc_dota_dark_carnival_elite_chest") == false, "chest counted as a resource crate")
end)

check("crate searches use the resource crate filter", function()
	local env = {hero = "hero", pos = {z = 0}, run = {}, lskip = {},
		plates = {interact = {resource_crate = function(h, n, name) return h == "hero" and n == "good" and name == "npc_dota_crate" end}},
		Entity = {GetAbsOrigin = function() return {z = 0} end}}
	local function pred(first, last)
		local text = cut(first, last)
		local body = text:match("(function%(name, n%).-end)%s*$")
		local fn = assert(load("return " .. body, "pred", "t", setmetatable(env, {__index = _G})))()
		assert(fn("npc_dota_crate", "good"), "control: good crate rejected in " .. first:sub(1, 40))
		assert(not fn("npc_dota_crate", "bad"), "dying crate accepted in " .. first:sub(1, 40))
	end
	pred("local crate = need_res and nearest_npc(hero, ", ", 620)")
	pred("local far_crate = nearest_npc(hero, ", ", need_r2 and 900 or 360)")
	pred("local mcrate = nearest_npc(hero, ", ", 450)")
	pred("local lcrate = nearest_npc(hero, ", ", crate_r)")
end)

check("airlock and chest pass the hero into chest_available", function()
	local seen
	local env = {plates = {interact = {chest_available = function(n, name, h) seen = h return true end}}, hero = "hero"}
	local fn = fragment("local function is_backstage_chest(name, n, for_quest)", "\tlocal function open_chest_npc", env, "\nreturn is_backstage_chest")
	assert(fn("npc_dota_crate", "c") == true and seen == "hero", "airlock chest check without the hero")
	local attacked, begun
	local env2 = {I = {chest_available = function(_, _, h) seen = h return true end, begin = function() begun = true return true end},
		NPC = {GetUnitName = function() return "npc_dota_crate" end, HasState = yes}, Entity = {GetAbsOrigin = function() return vec(0, 0) end, IsSameTeam = no},
		Enum = {ModifierState = MS}, set_task = function() end, attack = function(t) attacked = t return true end, run = {}}
	seen = nil
	fragment("function I.chest(hero, target)", '\treturn I.begin(hero, target, "chest")\nend', env2, '\treturn I.begin(hero, target, "chest")\nend\n')
	assert(env2.I.chest("hero", "c") == true and seen == "hero", "chest without the hero")
	assert(attacked == "c" and not begun, "validated crate channelled instead of attacked")
end)

local function wave_env(o)
	local moves, tasks = {}, {}
	local env = {run = {on = true, encounter = "combat_3_x", stage_start_at = 5, axe_boxes = o.boxes, _is_axe = o.axe, anim = o.anim},
		ui = {fight = toggle(true)}, wants = function(k) return k == "Survive" end, shared = {}, spot = {active = false, point_hazard = zero},
		PILOT = {yielding = no}, hp_frac = function() return 1 end, walkable = yes, log = function() end, ORDER = {}, order = yes,
		set_task = function(a, b) tasks[#tasks + 1] = a .. ":" .. tostring(b) end, move_to = function(p) moves[#moves + 1] = p end,
		Vector = function(x, y, z) return {x = x, y = y, z = z} end, hero_key = function() return o.key or "sniper" end,
		NPC = {IsRanged = function() return o.ranged == true end, GetAttackRange = function() return o.range or 150 end,
			GetAttackRangeBonus = zero, IsRunning = no, IsStunned = no},
		fight = {dist = d2, lc_duel_live = function() return o.duel end, elite = no, busy = no, aw_field = o.field}}
	env.ext, env.plates = {}, {}
	fragment("function ext.axe_wave_box(hero, pos, units, t)", "function plates.wave_search(", env)
	return env.ext.axe_wave_box, moves, tasks
end

check("wave boxes guide every hero to its own standing distance", function()
	local box = function(x, stage) return {[1] = {room = "combat_3_x", stage = stage == nil and 5 or stage, at = 1, expires = 9, x = x, y = 0}} end
	local fn, moves = wave_env({ranged = true, range = 550, boxes = box(800)})
	assert(fn("hero", {x = 0, y = 0, z = 0}, {}, 6) == true and moves[1] and math.abs(moves[1].x - 315) < 1e-6, "ranged hero ignored the wave box")
	fn, moves = wave_env({ranged = true, range = 550, boxes = box(100)})
	assert(fn("hero", {x = 0, y = 0, z = 0}, {}, 6) == true and moves[1] and math.abs(moves[1].x + 330) < 1e-6, "ranged hero stood on the spawn")
	fn, moves = wave_env({ranged = true, range = 550, boxes = box(480)})
	assert(fn("hero", {x = 0, y = 0, z = 0}, {}, 6) == true and #moves == 0, "ranged hero left its firing spot")
	fn, moves = wave_env({ranged = false, axe = true, boxes = box(500)})
	assert(fn("hero", {x = 0, y = 0, z = 0}, {}, 6) == true and moves[1] and math.abs(moves[1].x - 295) < 1e-6, "control: Axe stand point changed")
	fn, moves = wave_env({ranged = true, range = 550, boxes = box(800, 3)})
	assert(fn("hero", {x = 0, y = 0, z = 0}, {}, 6) == false, "control: stale stage accepted")
	local b = box(800)
	b[1].stage = nil
	fn, moves = wave_env({ranged = true, range = 550, boxes = b})
	assert(fn("hero", {x = 0, y = 0, z = 0}, {}, 6) == true and #moves == 1, "first marker before the stage clock dropped")
	fn, moves = wave_env({ranged = true, range = 550, boxes = box(800), anim = {t = 5.9, point = 0.3}})
	assert(fn("hero", {x = 0, y = 0, z = 0}, {}, 6) == false and #moves == 0, "stepped during the attack point")
	fn, moves = wave_env({ranged = true, range = 550, boxes = box(800), duel = {}})
	assert(fn("hero", {x = 0, y = 0, z = 0}, {}, 6) == false, "stepped out of a duel")
	fn, moves = wave_env({ranged = true, range = 550, boxes = box(800), key = "arc_warden", field = {x = 0, y = 0, r = 300, until_t = 9}})
	assert(fn("hero", {x = 0, y = 0, z = 0}, {}, 6) == false, "Arc Warden left its field")
end)

check("wave box markers are recorded for every hero", function()
	local env = {run = {_ui_en = true, _in_mode_v = true, on = true, _is_axe = false, encounter = "combat_3_x", stage_start_at = 5},
		ext = {}, fight = {brawl = false}, now = function() return 6 end, side = {}, spot = {}, selfplay = {}}
	fragment("function selfplay.OnParticleCreate(data)", "function selfplay.OnParticleUpdate(data)", env)
	env.selfplay.OnParticleCreate({index = 4, name = "summoning_box_target"})
	assert(env.run.axe_boxes and env.run.axe_boxes[4] and env.run.axe_boxes[4].expires == 8, "non-Axe hero ignored the wave marker")
	env.run.axe_boxes, env.run.minigame = nil, true
	env.selfplay.OnParticleCreate({index = 5, name = "summoning_box_target"})
	assert(env.run.axe_boxes == nil, "wave marker recorded during a minigame")
end)

check("game end clears wave boxes and the native minigame kind", function()
	local env = {run = {axe_boxes = {1}, native_kind = "cannon", hud_polled = 99}}
	fragment("\trun.grapple_next, run.minigame = nil, false\n", "\trun._hero_idx, run._ui_en, run._ui_debug", env)
	assert(env.run.axe_boxes == nil and env.run.native_kind == nil and env.run.minigame == false, "state survives game end")
	assert(env.run.hud_polled == nil, "HUD poll stamp survives game end")
end)

local function uni_env(native)
	local env = {run = {on = true, _ui_en = true, minigame = true, native_kind = "unicycle"}, shared = {}, side = {},
		ui = {sideshows = toggle(true), enable = toggle(true), native_games = toggle(native), uni_unstick = toggle(true), ported_extra = toggle(true)},
		ORDER = {DOTA_UNIT_ORDER_MOVE_TO_POSITION = 1}, now = function() return 5 end, Vector = vec, combo_held = no,
		Heroes = {GetLocal = function() return "hero" end}, Input = {IsKeyDown = no}, Enum = {ButtonCode = {}},
		Entity = {IsAlive = yes, GetAbsOrigin = function() return vec(0, 0) end}, hero_restricted = no,
		move_to = function() end}
	return env
end

check("Umbrella minigames own the unicycle", function()
	local env = uni_env(true)
	fragment("function side.uni_note(data)", "function side.uni_block(data)", env)
	local order = {identifier = "dark_carnival_unicycle", order = 1, position = {x = 5, y = 5}}
	env.side.uni_note(order)
	assert(env.side.uni_watch == nil, "unicycle orders tracked while Umbrella drives")
	env = uni_env(false)
	fragment("function side.uni_note(data)", "function side.uni_block(data)", env)
	env.side.uni_note(order)
	assert(env.side.uni_watch and env.side.uni_watch.orders == 1, "control: unicycle tracking lost")
	env = uni_env(true)
	fragment("function side.uni_block(data)", "function side.uni_unyield(t)", env)
	env.side.uni_watch = {goal = vec(1, 1), tick = 5, until_t = 9}
	assert(env.side.uni_block(order) == false, "Umbrella unicycle order swallowed")
	env.ui.native_games = toggle(false)
	assert(env.side.uni_block(order) == true, "control: unstick hold lost")
	env = uni_env(true)
	fragment("function side.uni_unstick(hero, t)", "\nend\n", env, "\nend\n")
	env.side.uni_watch = {last = 5, goal = vec(400, 0), until_t = 9, next = 0}
	assert(env.side.uni_unstick("hero", 5) == false and env.side.uni_watch == nil, "unstick fought Umbrella's unicycle")
end)

check("native minigame gate", function()
	local env = uni_env(true)
	fragment("function shared.native_minigame()", "function side.uni_note(data)", env)
	assert(env.shared.native_minigame(), "native minigame not detected")
	env.run.native_kind = nil
	assert(not env.shared.native_minigame(), "brawl handed to Umbrella")
	env.run.native_kind = "cannon"
	env.ui.native_games = toggle(false)
	assert(not env.shared.native_minigame(), "native mode without the switch")
end)

local POLL = "\tif t >= (run.next_think or 0) and (not run._was_dc_dodge or os.clock() >= (run._obj_hud_next or 0)) then\n"
local function native_env(kind)
	local calls = {}
	local env = {run = {next_think = 0, on = true, minigame = false, encounter = "bonus_x", in_airlock = false}, shared = {}, calls = calls,
		ui = {sideshows = toggle(true), enable = toggle(true), native_games = toggle(true)},
		Entity = {IsAlive = yes}, combo_held = no, ext = {}, plates = {interact = {cancel = function() end, wait = no}},
		__require = function() return {cancel = function() end, busy = no} end,
		read_hud = function() calls[#calls + 1] = "hud" end, side = {detect_kind = function() return kind[1] end},
		sideshow_step = function(_, k) calls[#calls + 1] = k return true end}
	env.clock = 0
	env.os = {clock = function() return env.clock end}
	fragment("function shared.native_minigame()", "function side.uni_note(data)", env)
	local fn = fragment(POLL, "\tlocal globe = alive and shared.globe_active(hero)\n", env,
		"\nreturn 'fall' end", "return function(hero, t)\n")
	return fn, env, calls
end

check("Umbrella-driven minigame takes over on its first think tick", function()
	local kind = {"cannon"}
	local fn, env, calls = native_env(kind)
	assert(fn("hero", 5) == nil, "our combat ran on the first minigame tick")
	assert(calls[1] == "hud" and calls[2] == "cannon" and env.run.minigame == true and env.run.native_kind == "cannon", "minigame state not polled before the bypass")
	assert(env.run.hud_polled == 5 and math.abs(env.run.next_think - 5.1) < 1e-9, "poll stamp or think throttle")
	for i = #calls, 1, -1 do calls[i] = nil end
	assert(fn("hero", 5.05) == nil and #calls == 0, "stage handler ran inside the think throttle")
	env.run.next_think = 0
	kind[1] = nil
	env.run.encounter = "combat_1"
	assert(fn("hero", 6) == "fall" and env.run.minigame == false and env.run.native_kind == nil, "stale minigame bypass after the minigame ended")
	kind[1] = "brawl"
	env.run.encounter = "bonus_player_battle"
	assert(fn("hero", 7) == "fall" and env.run.minigame == true and env.run.native_kind == nil, "Big Top Brawl handed to Umbrella")
	kind[1] = "cannon"
	env.ui.native_games = toggle(false)
	for i = #calls, 1, -1 do calls[i] = nil end
	assert(fn("hero", 8) == "fall" and calls[1] == "hud" and calls[2] == nil, "negative: bypass without the Umbrella Minigames switch")
end)

check("minigame poll is throttled during our dodges", function()
	local kind = {"cannon"}
	local fn, env, calls = native_env(kind)
	env.ui.native_games = toggle(false)
	env.run._was_dc_dodge, env.run._obj_hud_next, env.clock = true, 10, 5
	fn("hero", 5)
	assert(#calls == 0 and env.run.hud_polled == nil, "HUD polled every dodge frame")
	env.clock = 11
	fn("hero", 5)
	assert(calls[1] == "hud" and env.run.minigame == true, "control: HUD never polled during a dodge")
end)

check("later HUD read is skipped once the tick was polled", function()
	local reads = 0
	local env = {run = {hud_polled = 5}, read_hud = function() reads = reads + 1 end}
	local fn = fragment("\tif run.hud_polled ~= t then read_hud() end\n", "\tsurvey_optional(hero)\n", env, "\nend", "return function(t)\n")
	fn(5)
	assert(reads == 0, "HUD read twice in one tick")
	fn(6)
	assert(reads == 1, "control: unpolled tick skipped the HUD")
end)

check("Umbrella Minigames switch", function()
	local made = {}
	local env = {ui = {sideshows = {Gear = function(_, n) return n end}}, objg = "objg", language_code = "en",
		switch = function(g, id, def, icon, title, tip) made[#made + 1] = {g, id, def, title, tip} return toggle(def) end}
	fragment("\tui.native_games = switch(ui.sideshows:Gear(", "\tui.uni_unstick = switch(objg", env)
	assert(made[1] and made[1][1] == "Minigame Settings" and made[1][2] == "Umbrella Minigames" and made[1][3] == true, "switch missing or not on by default")
	assert(made[1][4] == "Use Umbrella minigames" and made[1][5]:find("Big Top Brawl", 1, true), "EN labels")
	env.language_code = "ru"
	fragment("\tui.native_games = switch(ui.sideshows:Gear(", "\tui.uni_unstick = switch(objg", env)
	assert(made[2][4] == "Мини-игры через Umbrella", "RU label")
end)

local DRAIN = "\tif finish and t >= (shared.dodge_until or 0) and hp >= 0.35 and not NPC.IsStunned(hero)\n"
local function drain_env(o)
	local orders, tasks, logs = {}, {}, {}
	local st = {stunned = false, states = {}}
	local env = {run = {}, shared = {dodge_until = o.dodge_until or 0, danger_at = function() return o.danger or 0 end},
		NPC = {GetUnitName = function(u) return u end, IsBoss = no, IsStunned = function() return st.stunned end, HasState = function(_, s) return st.states[s] == true end},
		Enum = {ModifierState = {MODIFIER_STATE_DISARMED = "disarm", MODIFIER_STATE_TETHERED = "teth"}},
		fight = {busy = no, largo_active = no, dist = d2, kk_ship_pending = no}, spot = {point_hazard = function() return o.hazard or 0 end},
		ORDER = {DOTA_UNIT_ORDER_ATTACK_TARGET = 4}, face_time = zero, Entity = {GetHealth = function() return 900 end},
		order = function(kind, npc) orders[#orders + 1] = {kind, npc} return true end,
		set_task = function(a, b) tasks[#tasks + 1] = a .. ":" .. tostring(b) end,
		log = function(m) logs[#logs + 1] = m end, ext = {swing_note = function() end}}
	fragment("function ext.swing_order(hero, npc, t, point, units)", "function ext.swing_note(hero, npc, t)", env)
	local fn = fragment(DRAIN, "\tlocal left = phase_left()\n", env, "\nreturn 'flow' end",
		"return function(finish, hero, hx, hy, hp, t, swinging, ready, point) local drain = finish\n")
	return fn, env, orders, tasks, logs, st
end

check("Life Drain is interrupted by a committed attack even while kiting", function()
	local pugna = {npc = "pugna", name = "npc_dota_pugna_automaton", x = 300, y = 0}
	local fn, env, orders, tasks, logs = drain_env({})
	assert(fn(pugna, "hero", 0, 0, 0.5, 5, false, true, 0.3) == true, "drain swing not committed")
	assert(orders[1] and orders[1][1] == 4 and orders[1][2] == "pugna", "attack not ordered on the drain source")
	assert(tasks[1] == "fight:interrupt_drain" and logs[1] == "interrupt drain", "task or log missing")
	assert(env.run.swing and env.run.swing.target == "pugna" and env.run.last_shot == 5, "swing not recorded")
	fn, env, orders = drain_env({})
	assert(fn(pugna, "hero", 0, 0, 0.5, 5, true, false, 0.3) == true and #orders == 0, "swing interrupted mid attack point")
	fn, env, orders = drain_env({})
	assert(fn(pugna, "hero", 0, 0, 0.5, 5, false, false, 0.3) == "flow" and #orders == 0, "attack before the swing is ready")
	fn, env, orders = drain_env({})
	assert(fn(nil, "hero", 0, 0, 0.5, 5, false, true, 0.3) == "flow" and #orders == 0, "negative: committed without a drain")
	fn, env, orders = drain_env({dodge_until = 9})
	assert(fn(pugna, "hero", 0, 0, 0.5, 5, false, true, 0.3) == "flow" and #orders == 0, "attacked during a dodge")
	fn, env, orders = drain_env({})
	assert(fn(pugna, "hero", 0, 0, 0.3, 5, false, true, 0.3) == "flow" and #orders == 0, "attacked at low health")
	fn, env, orders = drain_env({hazard = 0.9})
	assert(fn(pugna, "hero", 0, 0, 0.5, 5, false, true, 0.3) == "flow" and #orders == 0, "attacked inside a hazard")
	fn, env, orders = drain_env({danger = 0.9})
	assert(fn(pugna, "hero", 0, 0, 0.5, 5, false, true, 0.3) == "flow" and #orders == 0, "attacked inside danger")
	local st
	fn, env, orders, tasks, logs, st = drain_env({})
	st.states.teth, env.is_tethered = true, true
	assert(fn(pugna, "hero", 0, 0, 0.5, 5, false, true, 0.3) == "flow" and #orders == 0, "attacked while tethered")
	st.states.teth, env.is_tethered, st.states.disarm = nil, nil, true
	assert(fn(pugna, "hero", 0, 0, 0.5, 5, false, true, 0.3) == "flow" and #orders == 0, "attacked while disarmed")
end)

check("drain commit sits before kiting and the coffin rescue yields to it", function()
	local body = cut(DRAIN, "\tlocal left = phase_left()\n")
	local i = src:find(DRAIN, 1, true)
	local k = src:find("\tlocal kiting_now = ", 1, true)
	local a = src:find("\tif (not shield and attack_cast(nil, tide, volley, ready)) or pending_attack then return true end", i, true)
	assert(i and a and i < a and body:find("interrupt_drain", 1, true), "drain commit after the kite/attack path")
	local env = {run = {}, fight = {brawl = false, dist = d2}, PILOT = {yielding = no, visible = yes, coffin_ok = function() return true, 1 end},
		spot = {is_bad_target = no}}
	local fn = fragment("\tlocal cog_add\n\trun.coffin_tgt = nil\n", "\tlocal cog = boss_tgt and", env, "\nreturn target, boss_chase end",
		"return function(goal, exit_rush, drain, hp, t, hero, hx, hy, units, range, target, target_ir, boss_chase)\n")
	local box = {name = "npc_dota_summon_box", decoy = true, x = 900, y = 0}
	local units = {box}
	local pugna = {npc = "pugna"}
	local tg, chase = fn(nil, false, pugna, 0.8, 5, "hero", 0, 0, units, 500, pugna, pugna, nil)
	assert(tg == pugna and chase == nil and env.run.coffin_tgt == nil, "coffin rescue replaced the drain target")
	tg, chase = fn(nil, false, nil, 0.8, 5, "hero", 0, 0, units, 500, nil, nil, nil)
	assert(chase == box and env.run.coffin_tgt == box, "control: coffin rescue lost")
	assert(k and i and k < i, "control: kiting computed before the commit")
end)

check("Ward shield step is skipped while breaking a drain", function()
	local env = {run = {encounter = "combat_4_pugna_automaton"}, fight = {brawl = false}, shared = {dodge_until = 0},
		spot = {point_hazard = zero, ward_in_reach = function() return {npc = "ward"} end}, wants = no}
	local fn = fragment("\tlocal shield = not (drain or exit_rush", "\tif shield then\n", env, "\nreturn shield end",
		"return function(drain, exit_rush, goal, door_left, trapped, target, hp, t, hero, units, pos, range)\n")
	assert(fn({npc = "pugna"}, false, nil, nil, false, nil, 0.8, 5) == false, "ward shield chosen over the drain interrupt")
	assert(fn(nil, false, nil, nil, false, nil, 0.8, 5).npc == "ward", "control: ward shield lost")
end)

check("Chain Frost hazards carry the chain_frost flag", function()
	local active = {}
	local env = {is_morph_spell = no, ent_forward = function() return 1, 0, true end, short_label = function(a) return a end, cast_seen = {}, morph_series = {}}
	local fn = fragment("\t\tlocal bomb = anm == \"dark_carnival_lich_automaton_icicle_bomb\"", "\telseif sh == \"donut\" then", env,
		"\nend", "return function(anm, kv, npc, np, t, t0, cp, r, in_ch, exact_cast, active, id, idx)\n")
	local kv = {t = 3, d = 3000, w = 75, spd = 700, dmax = 1550}
	fn("dark_carnival_lich_automaton_chain_frost_linear", kv, "lich", {x = 0, y = 0}, 5, 5, 2, 0, false, true, active, "cast:1", 1)
	assert(active["cast:1"] and active["cast:1"].layer == "cast" and active["cast:1"].chain_frost == true, "cast Chain Frost lost its flag")
	fn("dark_carnival_lich_automaton_icicle", kv, "lich", {x = 0, y = 0}, 5, 5, 2, 0, false, true, active, "cast:2", 1)
	assert(active["cast:2"] and active["cast:2"].chain_frost == nil, "negative: icicle flagged as Chain Frost")
	local lin = cut("\tactive[id] = {\n\t\tid=id, layer=\"lin\", sh=\"capsule\"", "\t\tlaunch=launch, ox=start.x")
	assert(lin:find("chain_frost=rule and rule.pat==\"chain_frost\" or nil", 1, true), "linear Chain Frost lost its flag")
end)

if #failed > 0 then error(#failed .. " failed:\n" .. table.concat(failed, "\n")) end
