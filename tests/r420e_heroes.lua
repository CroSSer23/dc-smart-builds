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
local function fragment(first, last, env, tail, head)
	return assert(load((head or "") .. cut(first, last) .. (tail or ""), "r420e", "t", setmetatable(env, {__index = _G})))()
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
local function vec(x, y, z) return setmetatable({x = x, y = y, z = z or 0}, V) end

check("refresh_followup reads ctx.enabled on every ctx", function()
	local env = {fight = {boss_available = yes}}
	fragment("function fight.refresh_followup(ctx, ab)", "\nlocal function refresh_worth", env)
	local rf = env.fight.refresh_followup
	assert(rf({allow_spell = no}, "ult") == true, "Arc clone ctx without ctx.enabled was gated by allow_spell")
	assert(rf({enabled = no, allow_spell = yes}, "ult") == false, "negative: ctx.enabled refusing the ult must block Refresher")
	assert(rf({enabled = yes, allow_spell = no}, "ult") == true, "control: ctx.enabled allows the ult")
end)

local function meteor_env(o)
	local reports = {}
	local env = {
		NPC = {IsChannellingAbility = function() return o.channel end},
		Entity = {IsAlive = function() return o.alive ~= false end},
		fight = {enemies = function() return o.enemies or {} end},
	}
	fragment("function fight.observe_meteor(hero, t, report)", "function fight.meteor_cast(", env)
	env.fight.meteor_watch = {hero = "h", name = "item_meteor_hammer", at = 10, channel = 2, fall = 0.5, x = 0, y = 0, radius = 300, hits = 3}
	return env, function(...) reports[#reports + 1] = {...} end, reports
end

check("meteor_watch tracker reports the impact", function()
	local o = {channel = true, enemies = {{hp = 300, visible = true}, {hp = 200}, {hp = 500, decoy = true}}}
	local env, report, reports = meteor_env(o)
	env.fight.observe_meteor("h", 10.1, report)
	assert(env.fight.meteor_watch and env.fight.meteor_watch.start == 10.1 and #reports == 0, "channel start not tracked")
	env.fight.observe_meteor("h", 11.0, report)
	o.channel = false
	env.fight.observe_meteor("h", 12.1, report)
	assert(env.fight.meteor_watch and math.abs(env.fight.meteor_watch.impact - 12.6) < 1e-9 and #reports == 0, "impact time")
	env.fight.observe_meteor("h", 12.5, report)
	assert(env.fight.meteor_watch == nil and #reports == 1, "no impact report")
	assert(reports[1][2] == "meteor_result:item_meteor_hammer" and reports[1][3]:find("2 alive", 1, true) and reports[1][3]:find("~500 HP", 1, true)
		and reports[1][3]:find("forecast 3", 1, true), "report text: " .. tostring(reports[1][3]))
	local env2, report2, reports2 = meteor_env({channel = false})
	env2.fight.observe_meteor("h", 10.2, report2)
	assert(env2.fight.meteor_watch and #reports2 == 0, "negative: dropped before the channel window closed")
	env2.fight.observe_meteor("h", 10.5, report2)
	assert(env2.fight.meteor_watch == nil and reports2[1][3]:find("channel not confirmed", 1, true), "unconfirmed channel not reported")
	local mc = cut("function fight.meteor_cast(item, ctx, range)", "function fight.use_item(item, ctx)")
	assert(mc:find('if ctx.tag == "dc_selfplay" then\n\t\tlocal _, mname = fight.item_spec(item)\n\t\tfight.meteor_watch = {hero = hero, name = mname, at = t, channel = channel, fall = delay - channel,', 1, true),
		"meteor_cast does not arm the tracker")
	assert(src:find("\tif fight.meteor_watch then fight.observe_meteor(hero, t,", 1, true), "update never observes the meteor")
	assert(src:find("fight._reset_brains = function()\n\tfight.meteor, fight.meteor_watch = nil, nil\n", 1, true), "reset keeps a stale watch")
end)

local function book_env(world)
	local logs = {}
	local env = {
		run = {}, now = function() return env_t end, log = function(...) logs[#logs + 1] = {...} end,
		Heroes = {GetLocal = function() return "hero" end}, Players = {GetLocal = function() return "player" end},
		Player = {GetPlayerID = zero}, Entity = {GetIndex = function(u) return u.id end, IsAlive = yes},
		NPC = {GetUnitName = function(u) return u.name end, GetItem = function() return "book" end},
		Ability = {GetCooldown = zero}, ext = {},
		fight = {world = function() return world end, is_my_summon = function(_, u) return u.mine ~= false end},
	}
	fragment("\tfunction fight.book_units(hero, previous)", "\tfunction fight.spear_order(", env)
	fragment("function ext.book_order(name)", "function ext.book_pending(hero, t)", env)
	return env, logs
end

check("Necronomicon book_units and book_probe log the summoned warriors", function()
	local world = {{id = 1, name = "npc_dota_necronomicon_warrior_1", mine = false}}
	local env, logs = book_env(world)
	env.now = function() return 10 end
	env.ext.book_order("item_necronomicon_3")
	assert(env.run.book_watch and env.run.book_watch.name == "item_necronomicon_3" and next(env.run.book_watch.before) == nil, "no book watch")
	world[2] = {id = 2, name = "npc_dota_necronomicon_archer_2"}
	world[3] = {id = 3, name = "npc_dota_necronomicon_warrior_2"}
	env.ext.book_probe("hero", 10.3)
	assert(#logs == 0 and env.run.book_watch, "probed before the summon settled")
	env.ext.book_probe("hero", 10.6)
	assert(#logs == 1 and logs[1][1] == "book units observed" and logs[1][2] == "item_necronomicon_3" and logs[1][3] == 2 and env.run.book_watch == nil,
		"book units not counted")
	local env2, logs2 = book_env({})
	env2.now = function() return 10 end
	env2.ext.book_order("item_necronomicon")
	env2.ext.book_probe("hero", 10.6)
	assert(#logs2 == 0 and env2.run.book_watch, "negative: gave up before one second with no warriors")
	env2.ext.book_probe("hero", 11.1)
	assert(#logs2 == 1 and logs2[1][3] == 0, "missing summons not reported")
	assert(src:find("\tif fight.meteor_watch then", 1, true) and src:find("\text.book_probe(hero, t)\n", 1, true), "book_probe not called from the update")
end)

local function golem_env(o)
	local orders = {}
	local P = {hero = vec(0, 0), golem = vec(100, 0), mob = vec(300, 0)}
	local hz = o.hazard
	local field = {
		active_list = function() return hz and {1} or {} end, safe_zones = function() return {} end,
		query = function() return hz or {danger = 0, min_tti = 99, max_dout = 0} end,
		eval_segment = function() return {end_danger = 0, imminent_mid = false, exposure = 0, outside_safe = false} end,
	}
	local env = {
		hb = {}, dist = d2, Vector = vec, Log = nil,
		fight = {summon_ui = {golem = toggle(o.golem ~= false), dodge = toggle(o.dodge ~= false)}, clear_line = yes,
			heroes = function() return {} end, enemies = function() return {} end,
			volley_target = yes, golem_owned = yes,
			pick_summon_focus = function(_, _, list) return list[1] end},
		__require = function(name)
			if name == "assets.dc_hazard" then return field end
			if name == "assets.dc_shared" then return {} end
			return {traversable_xyz = yes}
		end,
		Entity = {IsEntity = yes, IsAlive = yes, IsDormant = no, GetTeamNum = function(u) return u == "mob" and 3 or 2 end,
			GetAbsOrigin = function(u) return P[u] end, GetIndex = function(u) return u == "golem" and 5 or 9 end},
		NPC = {IsStunned = no, GetMoveSpeed = function() return 340 end, GetHullRadius = function() return 30 end, IsAttacking = no,
			GetAttackRange = function() return 150 end, GetUnitName = function(u) return u end, IsIllusion = no},
		Enum = {UnitOrder = {DOTA_UNIT_ORDER_ATTACK_TARGET = 4, DOTA_UNIT_ORDER_MOVE_TO_POSITION = 1},
			PlayerOrderIssuer = {DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY = 2}},
		Player = {PrepareUnitOrders = function(player, kind, target, pos, _, issuer, unit, _, _, _, _, tag)
			orders[#orders + 1] = {player = player, kind = kind, target = target, pos = pos, unit = unit, tag = tag, issuer = issuer}
			return true
		end},
	}
	fragment("do\n\tlocal G = {}\n\thb.golem = G\n", "\ndo\n\tlocal golem = hb.golem\n", env)
	return env, orders
end

check("Chaotic Sacrifice golem attacks its own focus with per-golem orders", function()
	local env, orders = golem_env({})
	local G = env.hb.golem
	assert(G.is("npc_dota_warlock_golem_dc") and G.is("npc_dota_warlock_golem") and not G.is("npc_dota_warlock_minor_imp"))
	G.refresh("hero", {golem_run = {}, tag = "dc_selfplay"}, 10, "P", {"golem"}, 0, nil, {{npc = "mob", x = 300, y = 0}})
	assert(#orders == 1 and orders[1].kind == 4 and orders[1].target == "mob" and orders[1].unit == "golem" and orders[1].tag == "dc_selfplay"
		and orders[1].issuer == 2, "golem not sent at the mob")
	G.pulse("hero", 10.06, nil)
	assert(#orders == 1, "repeated attack order inside the throttle")
	local off, off_orders = golem_env({golem = false})
	off.hb.golem.refresh("hero", {golem_run = {}, tag = "dc_selfplay"}, 10, "P", {"golem"}, 0, nil, {{npc = "mob", x = 300, y = 0}})
	assert(#off_orders == 0 and off.hb.golem.units == nil, "negative: golem switch off still commanded the golem")
	local air, air_orders = golem_env({})
	air.hb.golem.refresh("hero", {golem_run = {in_airlock = true}, tag = "dc_selfplay"}, 10, "P", {"golem"}, 0, nil, {{npc = "mob", x = 300, y = 0}})
	assert(#air_orders == 0, "negative: golem commanded in the airlock")
end)

check("golem dodges hazards from its own position", function()
	local hazard = {danger = 1, min_tti = 0.2, max_dout = 60, primary = {x = 100, y = 0, sh = "circle"}, outside_safe = false}
	local env, orders = golem_env({hazard = hazard})
	env.hb.golem.refresh("hero", {golem_run = {}, tag = "dc_selfplay"}, 10, "P", {"golem"}, 0, nil, {{npc = "mob", x = 300, y = 0}})
	assert(#orders == 1 and orders[1].kind == 1 and env.hb.golem.units[5].mode == "dodge", "golem walked into the hazard")
	local env2, orders2 = golem_env({hazard = hazard, dodge = false})
	env2.hb.golem.refresh("hero", {golem_run = {}, tag = "dc_selfplay"}, 10, "P", {"golem"}, 0, nil, {{npc = "mob", x = 300, y = 0}})
	assert(#orders2 == 1 and orders2[1].kind == 4, "negative: Golem dodge off must keep attacking")
end)

local function summons_env(o)
	local orders, refreshed, resets, clone = {}, nil, 0, 0
	local P = {hero = vec(0, 0), golem = vec(50, 0), book = vec(80, 0), spirit = vec(60, 0)}
	local names = {hero = o.hero or "npc_dota_hero_lina", golem = "npc_dota_warlock_golem", book = "npc_dota_necronomicon_warrior_1",
		spirit = "npc_dota_invoker_forged_spirit"}
	local env = {
		hb = {summon_micro_t = -99, summon_target = {}, arc_warden_micro_clone = function() clone = clone + 1 end},
		golem = {is = function(n) return n == "npc_dota_warlock_golem" end, reset = function() resets = resets + 1 end,
			refresh = function(_, _, _, _, roster, mode, focus) refreshed = {roster = roster, mode = mode, focus = focus} end},
		GameRules = {GetGameTime = function() return o.t or 20 end}, Players = {GetLocal = function() return "P" end},
		Player = {GetPlayerID = zero, AttackTarget = function(_, u, target, _, _, _, tag) orders[#orders + 1] = {u, target, tag} return true end},
		Entity = {GetAbsOrigin = function(u) return P[u] end, GetIndex = function(u) return ({golem = 1, book = 2, spirit = 3, boss = 4, mob = 5})[u] or 9 end},
		NPC = {GetUnitName = function(u) return names[u] end, IsAttacking = no, IsIllusion = no},
		origin = function(u) return P[u].x, P[u].y end, dist = d2, spear_victim = function() end,
		fight = {world = function() return {"hero", "golem", "book", "spirit"} end, is_my_summon = function(_, u) return u ~= "hero" end,
			enemies = function() return {} end, summon_ui = {enable = toggle(o.enable ~= false), focus = toggle(o.mode or 0)},
			summon_focus = o.focus,
			pick_summon_focus = function(_, _, list, pref, mode)
				if mode == 2 and pref then for _, u in ipairs(list) do if u.npc == pref.npc then return u end end end
				return list[1]
			end},
	}
	fragment("\tfunction fight.micro_summons(hero, ctx)", "\tfunction fight.micro_summons_tick(", env)
	return env, orders, function() return refreshed, resets, clone end
end

check("micro_summons is the single summon owner with the golem split out", function()
	local units = {{npc = "mob", x = 200, y = 0}, {npc = "boss", x = 260, y = 0, big = true}}
	local env, orders, state = summons_env({})
	env.fight.micro_summons("hero", {player = "P", units = units, tag = "dc_selfplay"})
	local refreshed, resets = state()
	assert(#orders == 2 and orders[1][1] == "book" and orders[1][2] == "mob" and orders[2][1] == "spirit" and orders[1][3] == "dc_selfplay",
		"summons not commanded")
	assert(refreshed and #refreshed.roster == 1 and refreshed.roster[1] == "golem" and resets == 0, "golem not handed to its own controller")
	local env2, orders2, state2 = summons_env({mode = 2, focus = {npc = "boss", time = 18}})
	env2.fight.micro_summons("hero", {player = "P", units = units, tag = "dc_selfplay"})
	assert(#orders2 == 2 and orders2[1][2] == "boss" and orders2[2][2] == "boss", "Hero target mode ignored the hero's attack target")
	local env3, orders3 = summons_env({mode = 2, focus = {npc = "boss", time = 15}})
	env3.fight.micro_summons("hero", {player = "P", units = units, tag = "dc_selfplay"})
	assert(orders3[1][2] == "mob", "negative: stale hero target older than 4 s still steered the summons")
	local env4, orders4, state4 = summons_env({enable = false, hero = "npc_dota_hero_arc_warden"})
	env4.fight.micro_summons("hero", {player = "P", units = units, tag = "dc_selfplay"})
	local _, resets4, clone4 = state4()
	assert(#orders4 == 0 and resets4 == 1 and clone4 == 1, "Units off must stop summons but keep the Arc Warden double")
	assert(not src:find("function minions.OnUpdate", 1, true) and not src:find("fight.minion_evade", 1, true), "team/minions still issues summon orders")
	assert(src:find("ui.golem = menu:Find(\"Chaotic Sacrifice\") or menu:Switch(\"Chaotic Sacrifice\", true)", 1, true)
		and src:find("ui.dodge = menu:Find(\"Golem dodge\") or menu:Switch(\"Golem dodge\", true)", 1, true)
		and src:find('modes = {"Automatic", "Captains first", "Hero target", "Nearest"}', 1, true), "summons menu missing")
	assert(src:find("\tif kind == ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET and target and not skip_clip then\n\t\tfight.summon_focus = {npc = target, time = t}\n", 1, true),
		"hero attack orders do not record the summon focus")
	assert(src:find("\tctx.golem_run = run\n\tif not (opts.breakout or opts.local_defense) then fight.micro_summons(hero, ctx) end", 1, true), "fight_step lacks golem_run")
end)

check("micro_summons_tick runs the Arc double even with Units off", function()
	local seen = {}
	local function env_for(hero_name, enable)
		local env = {
			hb = {summon_micro_t = -99}, golem = {units = {1}, reset = function() seen.reset = true end, pulse = function() seen.pulse = true end},
			rd = {shared = {}}, GameRules = {GetGameTime = function() return 30 end}, Players = {GetLocal = function() return "P" end},
			NPC = {GetUnitName = function() return hero_name end, GetMana = function() return 10 end, GetMaxMana = function() return 10 end},
			Entity = {GetAbsOrigin = function() return vec(0, 0) end, IsAlive = yes, GetHealth = function() return 10 end, GetMaxHealth = function() return 10 end},
			fight = {enemies = function() return {} end, summon_ui = {enable = toggle(enable)}, set_combo_boss = function() end,
				micro_summons = function(_, ctx) seen.ctx = ctx return false end},
		}
		fragment("\tfunction fight.micro_summons_tick(", "\nend\n", env)
		return env
	end
	env_for("npc_dota_hero_arc_warden", false).fight.micro_summons_tick("hero", "dc_selfplay", false, nil, true, {}, yes, yes)
	assert(seen.reset and seen.ctx and seen.ctx.golem_run and seen.ctx.items_enabled == true and seen.ctx.allow_item, "Arc double skipped with Units off")
	seen = {}
	env_for("npc_dota_hero_lina", false).fight.micro_summons_tick("hero", "dc_selfplay", false, nil, true, {}, yes, yes)
	assert(seen.reset and seen.ctx == nil, "negative: Units off still ran summons for a non-Arc hero")
	local i = assert(src:find("\tif not combo_held() and ui.fight:Get() and not run.in_airlock then\n\t\tfight.micro_summons_tick(hero, TAG, false, shared.danger_at,", 1, true))
	assert(i < src:find("\text.pt_tick(hero)\n\tif alive and not globe and not wheels and not combo_held() then", i, true), "summon tick not before the combat block")
	assert(not src:find("fight.aw_clone_tick", 1, true), "second clone owner still wired")
end)

check("Azwraith spear focus keeps the accepted swing target for one attack", function()
	local relic = true
	local env = {hb = {}, fight = {has_relic = function(_, k) return relic and k == "juxtapose" end}}
	fragment("\tfunction fight.spear_order(", "\tlocal function spear_victim(", env)
	env.fight.spear_order("hero", "mob", 10, 1.0)
	assert(env.fight.spear_focus("hero", 11.2) == "mob" and env.fight.spear_focus("hero", 11.4) == nil, "spear window")
	relic = false
	assert(env.fight.spear_focus("hero", 10.5) == nil, "negative: spear focus without the relic")
	env.fight.spear_order("hero", "mob", 12, 1.0)
	assert(env.hb.spear == nil, "negative: spear stored without the relic")
	assert(src:find("function ext.swing_note(hero, npc, t)\n\tfight.spear_order(hero, npc, t, attack_interval(hero))", 1, true), "swings do not note the spear")
end)

local function tide_env(o)
	local casts = {}
	local P = {hero = vec(0, 0), target = vec(100, 0)}
	local env = {
		hb = {find_ab = function() return "tide" end, kk_charges = function() return o.charges or 1 end, kv = function(_, _, base) return base end,
			kk_ship_pending = function() return o.ship == true end,
			cast_tgt = function(ab, target, ctx) casts[#casts + 1] = {ab, target, ctx.tag} return true end},
		GameRules = {GetGameTime = function() return o.t or 10 end},
		Enum = {ModifierState = {MODIFIER_STATE_SILENCED = 1, MODIFIER_STATE_HEXED = 2, MODIFIER_STATE_DISARMED = 3}},
		NPC = {IsStunned = no, IsChannellingAbility = no, HasState = function(_, s) return o.state == s end, GetMana = function() return 100 end,
			GetAttackRange = function() return 150 end, GetAttackRangeBonus = zero},
		Ability = {GetCooldown = zero, GetLevel = function() return 2 end, IsCastable = yes},
		Entity = {IsDormant = no, GetTeamNum = function(u) return u == "hero" and 2 or 3 end},
		origin = function() return 0, 0 end,
		fight = {volley_target = yes, elite = no},
	}
	fragment("function fight.tide_cone(hero, point)", "function hb.kunkka(hero, ctx, allow_fn)", env)
	return env, casts
end

check("Kunkka tide swing uses cast_tide and cleave_score", function()
	local target = {npc = "target", x = 100, y = 0}
	local env, casts = tide_env({})
	assert(env.fight.cast_tide("hero", "target", {target}, "dc_selfplay", nil, 0.3, true) == false and #casts == 0,
		"urgent tide spent on a lone target with one charge")
	assert(env.fight.cast_tide("hero", "target", {target}, "dc_selfplay", nil, 0.3, false) == true and casts[1][1] == "tide" and casts[1][2] == "target",
		"control: normal tide refused")
	assert(env.hb.tide_hit and env.hb.tide_hit.n == 1, "tide hit not remembered")
	local env2, casts2 = tide_env({})
	local pack = {target, {npc = "a", x = 250, y = 0}, {npc = "b", x = 350, y = 20}}
	assert(env2.fight.cleave_score(env2.fight.tide_cone("hero", 0.3), pack, target, 0, 0) == 14, "cleave score")
	assert(env2.fight.cast_tide("hero", "target", pack, "dc_selfplay", nil, 0.3, true) == true and #casts2 == 1, "urgent tide refused on a packed cone")
	local env3, casts3 = tide_env({ship = true})
	assert(env3.fight.cast_tide("hero", "target", pack, "dc_selfplay", nil, 0.3, false) == false and #casts3 == 0, "negative: tide during a ship combo")
	local env4, casts4 = tide_env({})
	assert(env4.fight.cast_tide("hero", "target", pack, "dc_selfplay", function() return false end, 0.3, false) == false and #casts4 == 0,
		"negative: tide cast while the spell is switched off")
	local body = cut("function hb.kunkka(hero, ctx, allow_fn)", "\nend\n")
	assert(not body:find("tide", 1, true), "hb.kunkka still casts Tidebringer from the brain")
end)

check("swings route the Tidebringer order and tide_only stays a cast", function()
	local orders, casts, spear = {}, {}, {}
	local env = {
		run = {cleave = true}, shared = {}, TAG = "dc_selfplay", spell_user_enabled = yes, ORDER = {DOTA_UNIT_ORDER_ATTACK_TARGET = 4},
		order = function(kind, npc) orders[#orders + 1] = {kind, npc} return true, nil, false end,
		attack_interval = function() return 1.2 end, face_time = function() return 0.1 end, ext = {}, NPC = {GetUnitName = function(u) return u end, IsBoss = no},
		fight = {cast_tide = function(_, npc, units, tag, allow, point, tide_only) casts[#casts + 1] = {npc, tide_only} return casts.ok ~= false end,
			spear_order = function(_, npc) spear[#spear + 1] = npc end, largo_active = no, kk_ship_pending = no},
	}
	fragment("function ext.swing_order(hero, npc, t, point, units)", "function ext.book_order(name)", env)
	assert(env.ext.swing_order("hero", "mob", 5, 0.3, {{npc = "mob"}}) == true and #orders == 0 and casts[1][1] == "mob" and casts[1][2] == false,
		"cleave swing did not use Tidebringer")
	env.run.cleave = false
	assert(env.ext.swing_order("hero", "mob", 5, 0.3, {{npc = "mob"}}) == true and #orders == 1 and #casts == 1, "control: plain attack order")
	env.run.cleave = true
	assert(env.ext.swing_order("hero", "mob", 5, 0.3, nil) == true and #orders == 2 and #casts == 1, "negative: basic swing cast Tidebringer")
	assert(env.ext.tide_swing("hero", "mob", 6, 0.3, {{npc = "mob"}}) == true and env.run.swing.target == "mob" and casts[2][2] == true
		and env.run.last_shot == 6 and spear[1] == "mob", "tide_only swing not recorded")
	casts.ok = false
	env.run.swing = nil
	assert(env.ext.tide_swing("hero", "mob", 7, 0.3, {{npc = "mob"}}) == false and env.run.swing == nil and #orders == 2,
		"negative: tide_only fell back to an attack order")
	assert(src:find("\tif opts.tide and not fight.kk_ship_pending(hero, TAG) and ext.tide_swing(hero, opts.tide, now(), attack_point(hero), units) then return true end\n\tif not largo_in_song", 1, true),
		"fight_step does not take the tide swing before the brain")
	assert(src:find("\trun.cleave = hero_key(hero):find(\"kunkka\", 1, true) ~= nil and not exit_rush and not fight.brawl\n", 1, true)
		and src:find("or run.swing or run._is_bex or run.cleave or run.snap_physical", 1, true), "combat step does not mark the cleave hero")
	assert(src:find("\tlocal tide = run.cleave and ready and target and not (kiting_now or goal or run.guard_zone", 1, true)
		and src:find("snap_volley = volley or nil, tide = tide or nil})", 1, true), "tide never reaches fight_step")
end)

local function kisses_env(o)
	local orders, logs = {}, {}
	local env = {
		run = {kisses_at = o.at, _is_snapfire = true}, ext = {}, shared = {}, spot = {active = false, point_hazard = zero},
		hp_frac = function() return o.hp or 1 end, log = function(m) logs[#logs + 1] = m end, Vector = vec,
		ORDER = {DOTA_UNIT_ORDER_STOP = 2, DOTA_UNIT_ORDER_MOVE_TO_POSITION = 1},
		NPC = {HasModifier = function(_, m) return o.mod == true and m == "modifier_snapfire_mortimer_kisses" or (o.shred and m == "modifier_snapfire_lil_shredder_buff") end,
			GetAbility = function() return "ult" end},
		Ability = {GetCastRange = function() return 3000 end},
		Entity = {GetAbsOrigin = function() return vec(0, 0) end},
		fight = {enemies = function() return {} end, kisses_aim = function() return 900, 0 end},
		order = function(kind, _, pos) orders[#orders + 1] = {kind, pos} return true end,
	}
	fragment("function ext.kisses_active(hero, t)", "function ext.satanic_step(hero, t, target)", env)
	return env, orders, logs
end

check("Mortimer Kisses aim reads run.kisses_at", function()
	local env, orders = kisses_env({at = 10})
	assert(env.ext.kisses_step("hero", 10.2, false) == true and #orders == 0 and env.run.kisses_at == 10, "no hold before the ult modifier")
	assert(env.ext.kisses_active("hero", 10.2) == true, "kisses_active ignores the cast stamp")
	assert(env.ext.kisses_step("hero", 10.6, false) == false and env.run.kisses_at == nil, "stale kisses stamp kept")
	local env2, orders2 = kisses_env({at = 10, mod = true})
	assert(env2.ext.kisses_step("hero", 11, false) == true and orders2[1][1] == 1 and orders2[1][2].x == 900, "kisses not steered")
	assert(env2.ext.kisses_step("hero", 11.5, true) == true and orders2[2][1] == 2 and env2.run.kisses_at == nil, "leaving did not stop the ult")
	local env3, orders3 = kisses_env({mod = true})
	assert(env3.ext.kisses_step("hero", 11, false) == false and #orders3 == 0, "negative: steered an ult the bot never cast")
	local env4, orders4 = kisses_env({at = 10})
	assert(env4.ext.kisses_step("hero", 10.2, true) == false and #orders4 == 0 and env4.run.kisses_at == nil, "negative: held the pre-modifier window while leaving")
	assert(env.ext.kisses_active("hero", 17) == false, "negative: kisses_active after six seconds")
	assert(src:find("\t\tif run._is_snapfire and run.kisses_at and ext.kisses_step(hero, t, run.in_airlock or backstage_open() or not ui.fight:Get()) then return end\n", 1, true),
		"update does not aim the kisses with the leaving flag")
	assert(src:find("local shot_out = run._is_snapfire and run.kisses_at and dd.issued_step and ext.kisses_stop(hero, t)", 1, true),
		"dodge step stops kisses the bot never cast")
end)

check("Lil' Shredder volley reads run.snap_shred_t", function()
	local env = kisses_env({})
	env.run.snap_shred_t = 10
	assert(env.ext.snap_volley("hero", 10.5) == true, "fresh shredder cast not seen")
	assert(not env.ext.snap_volley("hero", 11.3), "negative: volley after the 1.2 s window")
	local env2 = kisses_env({shred = true})
	assert(env2.ext.snap_volley("hero", 50) == true, "control: shredder buff")
	assert(src:find("\tlocal volley = run.snap_physical and ext.snap_volley(hero, t)\n\tif volley and target and hp >= 0.48", 1, true),
		"combat step never reads the volley")
	assert(src:find("snap_shot = (snap and (ready_now or volley or (mcp or 2) < 0.10)) or nil,", 1, true), "snap_shot ignores the volley")
end)

check("item 9: between-wave support uses in_combat_tick (1200 or a boss), not a 1300 enemy gate", function()
	local function run_case(enemy_d, boss, wanted)
		local casts = 0
		local fight = {brawl = false, busy = no}
		fight.enemies = function(hero, p, r) return enemy_d and enemy_d <= r and {{}} or {} end
		fight.context = function() return {units = {}} end
		local hb = {SUPPORT = {oracle = function() casts = casts + 1 return true, 0.2 end}, observe_team = function() end}
		local env = {fight = fight, hb = hb, SILENCED = 1,
			Entity = {IsAlive = yes, GetAbsOrigin = function() return {x = 0, y = 0} end},
			NPC = {HasState = no, IsStunned = no, IsChannellingAbility = no, GetUnitName = function() return "npc_dota_hero_oracle" end}}
		fragment("function fight.support_idle(hero, ctx, allow_fn)", "\nfunction fight.aw_hold(", env)
		local run = {}
		local senv = {fight = fight, run = run, spot = {boss = boss}, wants = function(w) return wanted == w end,
			now = function() return 50 end, ui = {fight = toggle(true), items = toggle(false)},
			ext = {safe_no_dodge = no, enabled = no, pt_on_cast = function() end}, backstage_open = no,
			shared = {dodge_until = 0}, hero_restricted = no, TAG = "t", STATS = {read_difficulty = zero},
			PILOT = {}, spell_user_enabled = yes, log = function() end,
			Entity = {IsAlive = yes, GetAbsOrigin = function() return {x = 0, y = 0} end}}
		local body = fragment("\tlocal t_sup = now()\n", "\tif not ui.items:Get() then return false end", senv,
			"\treturn false\nend", "return function(hero)\n")
		return body("hero"), casts
	end
	local ok, n = run_case(1250)
	assert(ok == true and n == 1, "an enemy at 1250 still blocked the idle support")
	ok, n = run_case(800)
	assert(not ok and n == 0, "negative: an enemy at 800 allowed the idle support")
	ok, n = run_case(nil, "boss")
	assert(not ok and n == 0, "negative: a live boss allowed the idle support")
	ok, n = run_case(nil, nil, "DefeatBoss")
	assert(not ok and n == 0, "negative: a DefeatBoss objective allowed the idle support")
	ok, n = run_case(nil)
	assert(ok == true and n == 1, "control: an empty room did not run the support")
end)

check("item 9: combo refreshes the ability list every game second while the key is up", function()
	local refreshes, enabled, t = 0, true, 0
	local state = {next_action = 0, next_attack = 0, next_list = 0}
	local env = {ui = {enable = {Get = function() return enabled end}}, in_mode = yes, state = state, os = {clock = zero},
		Heroes = {GetLocal = function() return "hero" end}, GameRules = {GetGameTime = function() return t end},
		refresh_abilities = function() refreshes = refreshes + 1 end, shared = {combo_down = no}, combo = {}}
	fragment("function combo.OnUpdate()", "\tlocal push = true\n", env, "end\n")
	env.combo.OnUpdate()
	t = 1.05
	env.combo.OnUpdate()
	assert(refreshes == 2, "idle refresh was throttled beyond 1 s: " .. refreshes)
	assert(state.attack_target == nil, "key-up did not drop the attack target")
	t = 1.5
	env.combo.OnUpdate()
	assert(refreshes == 2, "negative: refreshed twice inside one second")
	enabled, t = false, 5
	env.combo.OnUpdate()
	assert(refreshes == 2, "negative: refreshed with the combo disabled")
end)

if #failed > 0 then error(#failed .. " failed:\n" .. table.concat(failed, "\n")) end
print("r420e heroes: refresh ctx.enabled, meteor_watch, book probe, golem, summons owner, Arc tick, spear, tide swing, kisses_at, snap volley OK")
