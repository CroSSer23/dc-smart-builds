local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function span(first, last)
	local i = assert(src:find(first, 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return i, j
end
local function text(first, last)
	local i, j = span(first, last)
	return src:sub(i, j - 1)
end
local function fragment(first, last, env, tail, head)
	return assert(load((head or "") .. text(first, last) .. (tail or ""), "r420c", "t", setmetatable(env, {__index = _G})))()
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local function toggle(v) return {Get = function() return v end} end
local function loose(t)
	return setmetatable(t or {}, {__index = function() return no end})
end
local HEAD = "return function()\n"
local function id(a) return a end

check("generic blocklist is complete", function()
	local env = {fight = {}}
	fragment("fight.GENERIC_BLOCK = {", "\n}\n", env, "\n}")
	local g = env.fight.GENERIC_BLOCK
	assert(g.shredder_chakram and g.shredder_chakram_2 and g.shredder_twisted_chakram and g.crystal_maiden_brilliance_aura_dc)
	assert(g.legion_commander_duel and g.snapfire_mortimer_kisses_dc and g.sniper_assassinate)
	assert(not g.crystal_maiden_brilliance_aura and not g.legion_commander_duel_dc and not g.lina_laguna_blade)
end)

local function cast_head(tag_fn)
	local env = {fight = loose({ab_block = {}, hb_owned = {}}), ready = yes, SILENCED = 1,
		NPC = {HasState = no}, Entity = {GetIndex = function() return 1 end}, GameRules = {GetGameTime = function() return 10 end},
		Ability = {GetName = id}}
	fragment("fight.GENERIC_BLOCK = {", "\n}\n", env, "\n}")
	env.fight.managed_spell = function(n) return n == "ursa_earthshock" end
	fragment("function fight.cast_spell(ability, ctx)\n", "	local info = fight.spell_info(ability)\n", env, "	return 'pass'\nend")
	return env
end

check("cast_spell honours rejected, free_window, managed and blocklist", function()
	local env = cast_head()
	local cs = env.fight.cast_spell
	local function ctx(t) t.hero, t.units = t.hero or "h", t.units or {1} return t end
	assert(cs("lina_laguna_blade", ctx({tag = "dc_combo"})) == "pass", "control")
	assert(cs("lina_laguna_blade", ctx({tag = "dc_combo", rejected = {lina_laguna_blade = true}})) == false, "rejected ability")
	assert(cs("lina_laguna_blade", ctx({tag = "dc_combo", rejected = {other = true}})) == "pass", "rejected other")
	local asked
	env.fight.cast_window = function(ab) asked = ab return false end
	assert(cs("lina_laguna_blade", ctx({tag = "dc_combo", free_window = 0.4})) == false and asked == "lina_laguna_blade", "free_window")
	env.fight.cast_window = yes
	assert(cs("lina_laguna_blade", ctx({tag = "dc_combo", free_window = 0.4})) == "pass", "free_window open")
	assert(cs("ursa_earthshock", ctx({tag = "dc_selfplay"})) == false, "selfplay managed")
	assert(cs("ursa_earthshock", ctx({tag = "dc_combo"})) == "pass", "combo managed")
	assert(cs("shredder_chakram", ctx({tag = "dc_combo"})) == false, "blocklist")
end)

check("MANAGED holds the expected set", function()
	local env = {fight = {}}
	fragment("fight.MANAGED = {", "\n}\n", env, "\n}")
	local m, n = env.fight.MANAGED, 0
	for _ in pairs(m) do n = n + 1 end
	assert(n == 124, "count " .. n)
	for _, k in ipairs({"bex_shriek", "bex_tendril", "bex_cosmic_horrors", "largo_dc_catchy_lick", "marci_companion_run", "shredder_flamethrower", "crystal_maiden_crystal_clone"}) do
		assert(m[k], k)
	end
	assert(not m.spirit_breaker_bulldoze and not m.spirit_breaker_planar_pocket and not m.void_spirit_aether_remnant)
end)

check("target_order uses target_ready and does not mark", function()
	local marked, cast = 0, 0
	local env = {fight = {target_ready = function(_, _, t) return t == "ok" end, live_target = yes},
		mark = function() marked = marked + 1 end,
		Ability = {CastTarget = function() cast = cast + 1 return true end}}
	fragment("function fight.target_order(ctx, ab, target)", "function fight.fits_before_dodge(", env)
	local to = env.fight.target_order
	assert(to({}, "ab", "bad") == false and cast == 0)
	assert(to({}, "ab", "ok") == true and cast == 1 and marked == 0)
end)

check("cast_nt marks rejection and cast name", function()
	local env = {hb = {ab_beh = function() return 0 end}, fight = {fits_before_dodge = yes}, has = no, B_NO_TARGET = 4, mark = function() end,
		Ability = {GetCastPoint = function() return 0.2 end, GetName = id, CastNoTarget = function(ab) return ab ~= "bad" end}}
	fragment("function hb.reject(", "\nend\n", env, "\nend")
	fragment("function hb.on_turn(ab, ctx, tgt)", "function hb.cast_tgt(ab, tgt, ctx)", env)
	local ctx = {}
	assert(env.hb.cast_nt("bad", ctx) == false and ctx.rejected and ctx.rejected.bad)
	assert(env.hb.cast_nt("good", ctx) == true and ctx.cast_name == "good" and not ctx.rejected.good)
end)

check("burst_spent caps order mana for the frame", function()
	local env = {fight = {}, cur_frame = function() return 1 end, GameRules = {GetGameTime = function() return 5 end},
		NPC = {GetMana = function() return 300 end}, Ability = {GetManaCost = function() return 100 end}}
	fragment("function fight.order_mana(hero, ctx)", "function fight.lethal_eta(", env)
	local ctx = {}
	assert(env.fight.order_mana("h", ctx) == 300)
	assert(env.fight.burst_spent("h", ctx, "it", 300) == 200)
	assert(env.fight.order_mana("h", ctx) == 200 and env.fight.order_mana("other", ctx) == 300)
end)

check("leaves_ult_mana skips inactive or disabled ults and uses burst mana", function()
	local act = true
	local env = {fight = {is_ab = yes, order_mana = function(_, ctx) return ctx and ctx.burst_left or 250 end},
		Entities = {Contains = yes},
		NPC = {GetAbilityByIndex = function(_, i) return i == 5 and "ult" or nil end},
		Ability = {IsUltimate = function(a) return a == "ult" end, GetLevel = function() return 1 end, IsHidden = no,
			GetCooldown = function() return 0 end, IsActivated = function() return act end,
			GetManaCost = function(a) return a == "ult" and 200 or 100 end}}
	local fn = fragment("local function leaves_ult_mana(", "local function fighting_range(ctx)", env, "return leaves_ult_mana")
	assert(fn("h", "nuke", {big = true}) == false, "control")
	act = false
	assert(fn("h", "nuke", {big = true}) == true, "inactive ult")
	act = true
	assert(fn("h", "nuke", {big = true, enabled = function(a) return a ~= "ult" end}) == true, "disabled ult")
	assert(fn("h", "nuke", {big = true, burst_left = 400}) == true, "ctx mana")
end)

check("combo_order phases are ordered", function()
	local info = {lina_dragon_slave = {kind = "line"}, lina_laguna_blade = {kind = "unit"}, muerta_the_calling = {kind = "ground"}}
	local list = {"lina_laguna_blade", "lina_dragon_slave", "odd_spell", "muerta_the_calling"}
	local env = {fight = {spell_info = function(a) return info[a] end, hero_spells = function() return list end}, clone_spell = no,
		Entity = {GetIndex = function() return 3 end},
		Ability = {GetName = id, IsUltimate = function(a) return a == "lina_laguna_blade" or a == "muerta_the_calling" end}}
	fragment("fight.COMBO_DEBUFFS = {", "function fight.hero_spells(hero)", env)
	local out = env.fight.combo_order("h")
	assert(table.concat(out, ",") == "muerta_the_calling,odd_spell,lina_dragon_slave,lina_laguna_blade", table.concat(out, ","))
end)

check("manual combo iterates hero spells with the real cast point", function()
	local cast
	local env = {fight = {hero_spells = function() return {"a"} end, combo_order = function() return {"b"} end, cast_delay = function() return 0.25 end,
		cast_spell = function(ab) cast = ab return true end},
		ui = {abilities = toggle(true)}, NPC = {GetUnitName = function() return "npc_dota_hero_lina" end},
		Ability = {GetName = id, GetCastPoint = function(_, real) return real and 0.4 or 0.1 end}}
	local fn = fragment("local function try_spells(ctx)", "local function ability_ticked(name)", env, "return try_spells")
	assert(fn({hero = "h"}) == 0.4 and cast == "a")
end)

check("manual combo stops attacking while Largo plays", function()
	local attacked
	local env = {state = {next_attack = 0, attack_target = "old"}, fight = {largo_active = yes},
		Player = {AttackTarget = function() attacked = true end}, NPC = {IsAttacking = no}}
	local fn = fragment("local function keep_attacking(ctx, now, cursor)", "function combo.OnUpdate()", env, "return keep_attacking")
	fn({hero = "h", player = "p", focus = {npc = "u"}}, 1, nil)
	assert(not attacked and env.state.attack_target == nil)
	env.fight.largo_active = no
	fn({hero = "h", player = "p", focus = {npc = "u"}}, 1, nil)
	assert(attacked and env.state.attack_target == "u", "control")
end)

check("manual combo yields to the player and to ship", function()
	local body = text("function combo.OnUpdate()", "\nend\n")
	assert(body:find("shared.player_driving(hero)", 1, true), "player_driving")
	assert(body:find("not fight.kk_ship_pending(hero, TAG) and try_items(ctx, true)", 1, true), "early items")
	assert(body:find("if fight.kk_ship_pending(hero, TAG) then return end\n		if try_items(ctx, false)", 1, true), "late items")
end)

check("autocasts wait for dodges and respect allow_fn", function()
	local touched
	local env = {hb = {last_ac_t = -99, valid_ab = yes, ab_beh = function() return 16 end, SKIP_AUTOCAST = {}}, has = function() return true end, B_AUTOCAST = 16,
		SILENCED = 1, log = function() end,
		Entities = {Contains = function() touched = true return true end}, Entity = {IsAlive = yes}, GameRules = {GetGameTime = function() return 10 end},
		NPC = {HasState = no, GetAbilityByIndex = function(_, i) return i == 0 and "ab" or nil end},
		Ability = {GetAutoCastState = no, ToggleMod = function() touched = "toggled" end, GetLevel = function() return 1 end, IsHidden = no,
			IsActivated = yes, GetName = id}}
	env.fight = {}
	fragment("function fight.ensure_autocasts(", "function fight.check_channel_stop(", env)
	local ea = env.fight.ensure_autocasts
	assert(ea("h", {dodge_only = true, mana = 1}) == false and touched == nil, "dodge_only")
	assert(ea("h", {dodge_pending = true, mana = 1}) == false and touched == nil, "dodge_pending")
	env.hb.last_ac_t = -99
	assert(ea("h", {mana = 1}, function() return false end) == false and touched == true, "allow_fn veto")
	env.hb.last_ac_t = -99
	assert(ea("h", {mana = 1}) == true and touched == "toggled", "control")
end)

check("hero brain clears rejection and runs autocasts before dispatch", function()
	local auto = 0
	local env = {hb = {DISPATCH = {}}, SILENCED = 1, fight = {ensure_autocasts = function() auto = auto + 1 end},
		Entities = {Contains = yes}, Entity = {IsAlive = yes}, NPC = {HasState = no, GetUnitName = function() return "npc_dota_hero_axe" end}}
	fragment("function fight.hero_brain_step(", "\nend\n", env, "\nend")
	local ctx = {units = {1}, rejected = {x = true}, cast_name = "old"}
	env.fight.hero_brain_step("h", ctx)
	assert(auto == 1 and ctx.rejected == nil and ctx.cast_name == nil)
end)

local function early_env(items, o)
	o = o or {}
	local used, books = {}, {}
	local specs = {item_blade_mail = {role = "buff"}, item_veil_of_discord = {role = "aoe"}, item_meteor_hammer = {role = "ground", meteor = true},
		item_necronomicon = {role = "buff", when = "necronomicon"}, item_satanic = {role = "heal"}, item_shivas_guard = {role = "aoe"}}
	local env = {hero = "h", hkl = o.hkl or "legion_commander", TAG = "dc_selfplay", allowed_item = no, on_the_move = o.on_the_move or false,
		is_arc = false, is_invoker = false, spell_user_enabled = yes, is_lc = o.is_lc ~= false, ship = false, opts = {}, run = o.run or {}, shared = o.shared or {}, spot = {}, ctx = o.ctx or {},
		phase_left = function() return 30 end, now = function() return 10 end, log = function() end,
		ext = {book_order = function(n) books[#books + 1] = n end},
		ui = {items = toggle(true)},
		fight = {items_in_order = function() return items end, item_spec = function(it) return specs[it], it end,
			aw_item_managed = no, lc_item_managed = function(it) return it == "item_blade_mail" end, kk_ship_pending = no,
			legion_items = no, i3_ctx = no, arc_warden_burst_items = no,
			use_item = function(it, ctx) if ctx.meteor_block and specs[it].meteor then return false end used[#used + 1] = it return true end}}
	return env, used, books
end

check("fight_step early items keep their roles", function()
	local env, used = early_env({"item_blade_mail", "item_veil_of_discord"})
	local r = fragment("	local ship = fight.kk_ship_pending(hero, TAG)\n", "	if is_bex and fight.bex_step then", env, "\nreturn 'fell'\nend", HEAD)()
	assert(r == true and used[1] == "item_veil_of_discord" and #used == 1, "lc skip + veil early")
	local run = {in_airlock = true}
	env, used = early_env({"item_meteor_hammer"}, {run = run, is_lc = false})
	r = fragment("	local ship = fight.kk_ship_pending(hero, TAG)\n", "	if is_bex and fight.bex_step then", env, "\nreturn 'fell'\nend", HEAD)()
	assert(r == "fell" and env.ctx.meteor_block == true and #used == 0, "meteor blocked")
	env, used = early_env({"item_meteor_hammer"}, {is_lc = false})
	r = fragment("	local ship = fight.kk_ship_pending(hero, TAG)\n", "	if is_bex and fight.bex_step then", env, "\nreturn 'fell'\nend", HEAD)()
	assert(r == true and used[1] == "item_meteor_hammer" and not env.ctx.meteor_block and env.run.next_order == 10.22, "meteor cast")
	local books
	env, used, books = early_env({"item_necronomicon"}, {is_lc = false})
	r = fragment("	local ship = fight.kk_ship_pending(hero, TAG)\n", "	if is_bex and fight.bex_step then", env, "\nreturn 'fell'\nend", HEAD)()
	assert(r == true and books[1] == "item_necronomicon", "book order")
	env, used = early_env({"item_satanic", "item_veil_of_discord"}, {is_lc = false, shared = {dc_dodger_native_active = true}})
	r = fragment("	local ship = fight.kk_ship_pending(hero, TAG)\n", "	if is_bex and fight.bex_step then", env, "\nreturn 'fell'\nend", HEAD)()
	assert(r == "fell" and #used == 1, "native dodger break")
end)

local LATE = "	if ui.items:Get() then\n		for _, item in ipairs(fight.items_in_order(hero, allowed_item)) do\n			local spec, iname = fight.item_spec(item)\n			local role = spec and spec.role\n			local is_instant_aoe"
check("fight_step late items break and skip meteor", function()
	local env, used = early_env({"item_meteor_hammer"}, {is_lc = false})
	local r = fragment(LATE, "	if not largo_in_song and focus and not on_the_move and not no_attack then", env, "\nreturn 'fell'\nend", HEAD)()
	assert(r == "fell" and #used == 0, "meteor excluded")
	local books
	env, used, books = early_env({"item_necronomicon"}, {is_lc = false})
	r = fragment(LATE, "	if not largo_in_song and focus and not on_the_move and not no_attack then", env, "\nreturn 'fell'\nend", HEAD)()
	assert(r == true and books[1] == "item_necronomicon", "book order")
	env, used = early_env({"item_shivas_guard"}, {is_lc = false, on_the_move = true})
	r = fragment(LATE, "	if not largo_in_song and focus and not on_the_move and not no_attack then", env, "\nreturn 'fell'\nend", HEAD)()
	assert(r == "fell" and used[1] == "item_shivas_guard", "break not return")
	env, used = early_env({"item_blade_mail"})
	r = fragment(LATE, "	if not largo_in_song and focus and not on_the_move and not no_attack then", env, "\nreturn 'fell'\nend", HEAD)()
	assert(r == "fell" and #used == 0, "lc managed")
end)

check("formation skips tactical spells", function()
	local env = {fight = {}}
	fragment("fight.tactical_spells = {", "\n}\n", env, "\n}")
	local t = env.fight.tactical_spells
	assert(t.axe_culling_blade and t.venomancer_snakekiss and t.crystal_maiden_brilliance_aura and not t.lina_laguna_blade)
	local body = text("	for _, ab in ipairs(ctx.mind and PILOT.model_first(hero, ctx, fight.combo_order(hero)) or fight.combo_order(hero)) do\n		if ctx.snap_in_range then break end", "			local cp = fight.cast_delay(ab, 0)")
	assert(body:find("ctx.formation and fight.tactical_spells[", 1, true) and body:find("arc_warden_", 1, true) and body:find("run.kisses_at = now()", 1, true))
end)

check("brain casts stamp Snapfire timers", function()
	local env = {hb_fired = true, hb_cp = 0.2, hb_inst = false, hkl = "snapfire", units = {}, opts = {}, ctx = {}, on_the_move = false, is_arc = false,
		hero = "h", run = {}, now = function() return 7 end, log = function() end, fight = {last_cast_nm = "snapfire_lil_shredder_dc"},
		ext = {pt_on_cast = function() end}}
	fragment('	if hb_fired then\n		log("brain", hkl', "	for _, ab in ipairs(ctx.mind and PILOT.model_first(hero, ctx, fight.combo_order(hero)) or fight.combo_order(hero)) do", env, "\nreturn false")
	assert(env.run.snap_shred_t == 7 and env.run.kisses_at == nil)
	env.run, env.fight.last_cast_nm = {}, "snapfire_mortimer_kisses_dc"
	fragment('	if hb_fired then\n		log("brain", hkl', "	for _, ab in ipairs(ctx.mind and PILOT.model_first(hero, ctx, fight.combo_order(hero)) or fight.combo_order(hero)) do", env, "\nreturn false")
	assert(env.run.kisses_at == 7)
end)

check("CM auto cycle gate", function()
	local function cyc(o)
		local env = {run = o.run, ui = {items = toggle(o.items ~= false), exp_tactics = toggle(false)}, ctx = o.ctx or {}, hkl = "crystal_maiden",
			hero = "h", fight = {has_relic = no}}
		return fragment("	ctx.auto_cycle = ", "\n", env, "\nreturn ctx.auto_cycle\nend", HEAD)()
	end
	assert(cyc({run = {_is_cm = true}}) == true, "on without exp tactics")
	assert(not cyc({run = {_is_cm = true, minigame = true}}), "minigame")
	assert(not cyc({run = {_is_cm = true}, ctx = {skip_solar = true}}), "skip_solar")
end)

check("dodge items heal or buff only, no fast casts", function()
	local used = {}
	local specs = {a = {role = "self"}, b = {role = "heal"}, item_shivas_guard = {role = "aoe"}}
	local env = {allowed_item = no, log = function() end, has_flag = no, NO_TARGET = 1, IMMEDIATE = 2, spell_user_enabled = yes,
		PILOT = {combat_spell_ok = yes}, ui = {items = toggle(true)},
		fight = {items_in_order = function() return {"a", "item_shivas_guard", "b"} end, item_spec = function(it) return specs[it], it end,
			use_item = function(it) used[#used + 1] = it return true end, hero_spells = function() return {} end}}
	fragment("function fight.defensive_pass(hero, ctx)", "function PILOT.cog_hit(hero, t)", env)
	assert(env.fight.defensive_pass("h", {}) == true and used[1] == "b" and #used == 1)
	local body = text("local function dodge_cast(hero)", "\nfunction sustain(hero)")
	assert(not body:find("next_fast_dodge_cast", 1, true) and not body:find("ui.fight:Get() and fight.check_channel_stop", 1, true))
	assert(body:find("fight.check_channel_stop(hero, TAG", 1, true))
end)

check("channel stop runs while dodging without the fight toggle", function()
	local stopped
	local env = {hero = "h", TAG = "t", spell_user_enabled = yes, ui = {fight = toggle(false)}, shared = {},
		ext = {enabled = no}, Entity = {GetAbsOrigin = function() return {x = 0, y = 0} end},
		NPC = {IsChannellingAbility = yes},
		fight = {cm_field_active = no, enemies = function() return {} end, kotl_check_release = no,
			check_channel_stop = function() stopped = true return true end}}
	local r = fragment("	if NPC.IsChannellingAbility(hero) or fight.cm_field_active(hero) then", "	if fight.busy(hero) then return end", env, "\nreturn 'pass'\nend", HEAD)()
	assert(stopped and r == nil)
end)

check("sustain largo minigame gate and arc heal", function()
	local idle
	local function sus(hkl, run, heal)
		idle = nil
		local env = {hkl = hkl, hero = "h", TAG = "t", run = run, shared = {}, spot = {}, now = function() return 10 end, spell_user_enabled = yes,
			ext = {enabled = no}, ui = {fight = toggle(true)}, PILOT = {combat_spell_ok = yes}, hero_restricted = no,
			NPC = {IsStunned = no},
			fight = {largo_between_rounds = no, busy = no, largo_active = no, largo_idle = function() idle = true return true end,
				context = function() return {} end, aw_heal = function() return heal, 0.2 end}}
		return fragment('	if hkl:find("largo", 1, true) ~= nil then', "	local t_sup = now()", env, "\nreturn 'fell'\nend", HEAD)()
	end
	assert(sus("largo", {minigame = true, encounter = "x"}) == "fell" and not idle, "largo minigame")
	assert(sus("largo", {minigame = true, encounter = "bonus_player_battle"}) == true and idle, "largo bonus")
	local run = {}
	assert(sus("arc_warden", run, true) == true and math.abs(run.next_order - 10.3) < 1e-9, "arc heal")
	assert(sus("arc_warden", {minigame = true}, true) == "fell", "arc minigame")
end)

check("meteor cast respects meteor_block", function()
	local env = {GameRules = {GetGameTime = function() return 1 end}, fight = {meteor_wait = no, busy = no, largo_active = no, cm_field_active = no}}
	fragment("function fight.meteor_cast(item, ctx, range)", '	local channel = special(item, {"max_duration"})', env, "	return 'pass'\nend")
	assert(env.fight.meteor_cast("m", {hero = "h"}, 900) == "pass")
	assert(env.fight.meteor_cast("m", {hero = "h", meteor_block = true}, 900) == false)
	assert(env.fight.meteor_cast("m", {hero = "h", dodge_pending = true}, 900) == false)
	assert(env.fight.meteor_cast("m", {hero = "h", skip_solar = true}, 900) == false)
end)

check("magnetic field routes to the arc main field", function()
	local got
	local env = {hb = {aw_find_clones = function() return {"clone"} end, aw_main_field = function(h, c, u, ab) got = {h, c, ab} return true end},
		GameRules = {GetGameTime = function() return 3 end}, fight = {}}
	fragment("function fight.aw_field_cast(", "\nend\n", env, "\nend")
	assert(env.fight.aw_field_cast("h", {}, "mf", {}) == true and got[2] == "clone" and got[3] == "mf")
	assert(text('		if ab_nm:find("magnetic_field", 1, true) then', "\n"):find("fight.aw_field_cast", 1, true))
end)

check("necronomicon book lock", function()
	local env = {run = {}, now = function() return 10 end, NPC = {GetItem = function() return "book" end}, Ability = {GetCooldown = function() return 0 end}, ext = {}, Heroes = {GetLocal = function() end}}
	fragment("function ext.book_order(name)", "function fight.defensive_pass(hero, ctx)", env)
	env.ext.book_order("item_necronomicon")
	assert(env.ext.book_pending("h", 10.1) == true)
	assert(env.ext.book_pending("h", 10.3) == false and env.run.book_order)
	assert(env.ext.book_pending("h", 10.5) == false and env.run.book_order == nil)
	assert(src:find("if ext.book_pending(hero, t) or t < run.next_order then return end", 1, true))
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r420c heroes OK")
