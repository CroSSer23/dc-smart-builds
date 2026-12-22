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
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "manual", "t", setmetatable(env, {__index = _G})))()
end
local function between(first, last)
	local i, j = span(first, last)
	return src:sub(i + #first, j - 1)
end
local function run_code(code, env)
	return assert(load(code, "code", "t", setmetatable(env, {__index = _G})))()
end
local function expr(code, env)
	return run_code("return " .. code, env)
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local function noop() end
local function d2(ax, ay, bx, by) return math.sqrt((ax - bx) ^ 2 + (ay - by) ^ 2) end
local function toggle(v) return {Get = function() return v end} end

check("menu adds Dodge Without Autoplay and Manual Dodge Items, both off", function()
	local made = {}
	local env = {ui = {}, S = {}, compat_g = {}, language_code = "en",
		switch = function(_, name, def) made[name] = def return {name = name, def = def} end}
	fragment('\tui.yield_manual = switch(compat_g, "Yield to Manual Clicks"', '\tui.dodge_yield = compat_g:Find("Dodge Yield")', env)
	assert(made["Yield to Manual Clicks"] == true, "control switch missing")
	assert(env.ui.manual_dodge and env.ui.manual_dodge.name == "Dodge Without Autoplay", "no Dodge Without Autoplay")
	assert(made["Dodge Without Autoplay"] == false, "manual dodge default")
	assert(env.ui.manual_saves and made["Manual Dodge Items"] == false, "manual items default")
end)

local function update_body(enable, mode, custom)
	local calls = {}
	local function rec(name) return function(...) calls[#calls + 1] = {name, ...} end end
	local env = {
		fight = {largo_results = noop}, run = {}, shared = {}, set_task = noop, plates = {interact = {cancel = noop}},
		ui = {enable = toggle(enable), manual_dodge = toggle(mode)},
		ext = {custom = function() return custom end, release_manual = rec("release_manual"), release_dodge = rec("release_dodge"),
			chg_dodger = rec("chg_dodger"), manual_dodge = rec("manual_dodge")},
	}
	local body = fragment("local function selfplay_on_update_body()\n", "\trun._ui_en = true\n", env, "end\nreturn selfplay_on_update_body")
	body()
	local seen = {}
	for _, c in ipairs(calls) do seen[c[1]] = (seen[c[1]] or 0) + 1 end
	return seen, calls
end

check("Self-Play off with manual dodge runs the manual dodger and keeps its state", function()
	local seen = update_body(false, true, true)
	assert(seen.manual_dodge == 1, "manual dodger not run")
	assert(not seen.release_dodge and not seen.release_manual, "manual dodger reset every frame")
end)

check("without the switch or the custom dodger the off branch releases", function()
	local seen, calls = update_body(false, false, true)
	assert(not seen.manual_dodge and seen.release_dodge == 1 and seen.release_manual == 1, "switch off")
	local off = false
	for _, c in ipairs(calls) do if c[1] == "chg_dodger" and c[2] == false then off = true end end
	assert(off, "Umbrella dodger not restored")
	seen = update_body(false, true, false)
	assert(not seen.manual_dodge and seen.release_dodge == 1, "Umbrella mode")
end)

check("Self-Play on never starts the manual dodger", function()
	local seen = update_body(true, true, true)
	assert(not seen.manual_dodge and seen.release_manual == 1, "second movement owner")
end)

local function manual_env(classes, opt)
	opt = opt or {}
	local log = {ticks = {}, resets = 0, chg = {}}
	local dodger = {running = opt.running or false}
	dodger.tick = function(_, ctx) log.ticks[#log.ticks + 1] = {manual = ctx.manual_play, items = ctx.items, enc = ctx.encounter, diff = ctx.diff, range = ctx.attack_range} dodger.running = true end
	dodger.reset = function() log.resets = log.resets + 1 dodger.running = false end
	local hud = classes and {
		HasClass = function(_, c) for _, n in ipairs(classes) do if n == c then return true end end return false end,
		GetClassList = function() return classes end,
	}
	local env = {
		run = {_dodger = dodger, _manual_dctx = opt.ctx, _was_dc_dodge = true}, shared = {}, ui = {manual_saves = toggle(opt.items or false)},
		ext = {chg_dodger = function(v) log.chg[#log.chg + 1] = v end},
		in_mode = yes, combo_held = function() return opt.combo or false end,
		Heroes = {GetLocal = function() return "hero" end}, Entity = {IsAlive = yes},
		GameRules = {GetGameState = function() return 5 end}, Enum = {GameState = {DOTA_GAMERULES_STATE_GAME_IN_PROGRESS = 5}},
		hud_panel = function(id) assert(id == "DarkCarnivalGameHUD") return hud end,
		STATS = {read_difficulty = function() return 4 end},
		NPC = {GetAttackRange = function() return 600 end, GetAttackRangeBonus = function() return 50 end},
		__require = function() return dodger end,
	}
	run_code(between("\tif spent > (run.think_ms or 0) then run.think_ms = spent end\nend\n", "function plates.cm_cycle(hero, t)"), env)
	return env, log
end

check("manual dodger ticks in a combat room with manual context", function()
	local env, log = manual_env({"combat_3_frogs"}, {ctx = {}})
	env.ext.manual_dodge()
	local t = log.ticks[1]
	assert(#log.ticks == 1 and t.manual == true and t.items == false and t.enc == "combat_3_frogs", "no manual tick")
	assert(t.diff == 4 and t.range == 650, "context")
	assert(env.shared.run_stage == "combat_3_frogs" and env.shared.in_airlock == false, "shared stage")
	assert(log.chg[#log.chg] == true and env.ext.custom_live == true, "Umbrella dodger left on")
	env, log = manual_env({"bonus_player_battle"}, {ctx = {}, items = true})
	env.ext.manual_dodge()
	assert(#log.ticks == 1 and log.ticks[1].items == true, "player battle")
end)

check("manual dodger stays out of airlocks and minigames", function()
	local env, log = manual_env({"Airlock", "combat_3_frogs"}, {ctx = {}, running = true})
	env.ext.manual_dodge()
	assert(#log.ticks == 0 and log.resets == 1 and log.chg[#log.chg] == false, "airlock")
	env, log = manual_env({"bonus_balloon_pop"}, {ctx = {}})
	env.ext.manual_dodge()
	assert(#log.ticks == 0, "minigame")
	env, log = manual_env(nil, {ctx = {}})
	env.ext.manual_dodge()
	assert(#log.ticks == 0 and env.shared.in_airlock == true, "no HUD")
end)

check("manual dodger takes over from autoplay and releases on combo", function()
	local env, log = manual_env({"combat_3_frogs"}, {running = true})
	env.ext.manual_dodge()
	assert(log.resets == 1 and env.run._was_dc_dodge == false and #log.ticks == 1, "autoplay dodger kept")
	env, log = manual_env({"combat_3_frogs"}, {ctx = {}, running = true, combo = true})
	env.shared.run_stage = "combat_3_frogs"
	env.ext.manual_dodge()
	assert(#log.ticks == 0 and log.resets == 1 and env.run._manual_dctx == nil and env.shared.run_stage == nil, "combo release")
	assert(log.chg[#log.chg] == false, "Umbrella not restored on release")
end)

check("player orders stamp the manual context only in manual mode", function()
	local code = "return function()\n" .. between("\t\t\trun.recent_dispatch, run.swing, run.mv, run.spot, run.breakout = nil, nil, nil, nil, nil\n\t\tend\n",
		"\tend\n\tif id == TAG and src == \"added\" then") .. "\nend"
	local function stamp(enable)
		local env = {run = {}, t = 12.5, move = true, hero = "hero", ui = {enable = toggle(enable), manual_dodge = toggle(true)}, ext = {custom = yes}}
		run_code(code, env)()
		return env.run._manual_dctx
	end
	local ctx = stamp(false)
	assert(ctx and ctx.input_at == 12.5 and ctx.input_move == true and ctx.input_hero == "hero", "order not stamped")
	assert(stamp(true) == nil, "stamped while Self-Play is on")
end)

local function load_dodger(list)
	local env = {
		D = {}, HAZ = {active_list = function() return list or {} end}, shared = {player_driving = no},
		Input = {IsKeyDown = no}, Enum = {ButtonCode = {KEY_MOUSE2 = 2}}, NPC = {IsRunning = no}, Log = {Write = noop},
		stall_streak = {n = 3, yield_until = 9, yield_hazard = {}}, stall_dirs = {{}}, detour_side = 1, detour_until = 9,
	}
	local i, j = span("function D.manual_roshan(ctx, hx, hy, t)", "function D.grapple_exit(")
	run_code(src:sub(i, j - 1), env)
	return env
end

check("dodger yields to a fresh player order in manual play", function()
	local env = load_dodger()
	local D = env.D
	D.commit = {x = 1, y = 1}
	local ctx = {manual_play = true, input_at = 10.2, input_hero = "hero", input_move = false}
	assert(D.yield_manual("hero", ctx, {gt = 10.4}) == true, "fresh order ignored")
	assert(D.commit == nil and D.last_reason == "manual_input" and env.stall_streak.n == 0 and #env.stall_dirs == 0, "step kept")
	assert(D.yield_manual("hero", ctx, {gt = 11.2}) == false, "old stop order still yields")
	ctx.input_move = true
	env.NPC.IsRunning = yes
	assert(D.yield_manual("hero", ctx, {gt = 11.2}) == true, "running player move ignored")
	assert(D.yield_manual("hero", ctx, {gt = 13.0}) == false and ctx.input_at == nil, "stale order kept")
	env.shared.player_driving = yes
	assert(D.yield_manual("hero", {manual_play = true}, {gt = 20, manual_roshan = {}}) == true and D.last_reason == "manual_roshan")
	assert(D.yield_manual("hero", {input_at = 19.9, input_hero = "hero"}, {gt = 20}) == false, "autoplay ctx yielded")
end)

local function tick_wire(ctx, list, commit)
	local env = load_dodger(list)
	local cancelled = 0
	env.D.commit = commit
	env.ctx, env.hero, env.hx, env.hy = ctx, "hero", 700, 0
	env.def = {gt = 30, ms = 300, hull = 24}
	env.__require = function(name) assert(name == "assets.dc_grapple") return {cancel = function() cancelled = cancelled + 1 end, busy = function() return false end} end
	local r = run_code("return function()\n" .. between("\t\t\tc.obs_x,c.obs_y,c.obs_gt=hx,hy,def.gt\n\t\tend\n\tend\n", "\tlocal diff = (ctx and ctx.diff) or 3") .. "\nreturn 'go'\nend", env)()
	return r, env, cancelled
end

check("D.tick sets the Roshan constraint and yields in manual play", function()
	local rosh = {roshan = true, x = 0, y = 0, r = 540}
	local r, env, cancelled = tick_wire({manual_play = true, input_at = 29.9, input_hero = "hero"}, {rosh}, {x = 100, y = 0})
	assert(r == false and cancelled == 1 and env.D.commit == nil, "manual order not yielded")
	r, env = tick_wire({manual_play = true}, {rosh}, {x = 100, y = 0})
	assert(r == "go" and env.def.manual_roshan == rosh and env.D.commit == nil, "step into Roshan kept")
	r, env = tick_wire({manual_play = true}, {rosh}, {x = 1100, y = 0})
	assert(r == "go" and env.D.commit ~= nil, "outward step dropped")
	r, env = tick_wire({}, {rosh}, {x = 100, y = 0})
	assert(r == "go" and env.def.manual_roshan == nil and env.D.commit ~= nil, "autoplay got the manual constraint")
end)

check("escape search adds outward steps and rejects paths through Roshan", function()
	local env = load_dodger()
	local rosh = {x = 0, y = 0, r = 540}
	local def = {manual_roshan = rosh, hull = 24, ms = 300}
	local cands = {}
	run_code("\tif def.manual_roshan then\n" .. between("\tif def.manual_roshan then\n", "\tlocal best, best_sc, best_t_reach"), {def = def, hx = 600, hy = 0, cands = cands})
	assert(#cands == 5, "outward candidates " .. #cands)
	for _, c in ipairs(cands) do assert(d2(c.x, c.y, 0, 0) > 600 and c.bonus == 250, "candidate toward Roshan") end
	local leash = "local in_leash" .. between("\t\tlocal in_leash", "\n") .. "\nreturn in_leash, roshan_bonus or 0"
	local ok = run_code(leash, {D = env.D, def = def, hx = 600, hy = 0, cx = 100, cy = 0})
	assert(ok == false, "path through Roshan accepted")
	local out, bonus = run_code(leash, {D = env.D, def = def, hx = 600, hy = 0, cx = 900, cy = 0})
	assert(out == true and bonus > 0, "outward path rejected")
	assert(expr("100" .. between("\t\t\tlocal sc = bonus", " - t_reach*reach_w"), {roshan_bonus = 40}) == 140, "Roshan gap not scored")
	local pull = between("\tlocal pull, pull_in = HAZ.lich_pull(t)\n\tif ", " then pull = nil end")
	assert(expr(pull, {ctx = {manual_play = true}}) == true and not expr(pull, {ctx = {}}), "Lich pull in manual play")
end)

check("moves, waits and Lich steps respect Roshan in manual play", function()
	local env = load_dodger()
	local guard = "return function(hero, pt, hx, hy, why, hold, def)\n" .. between("local function issue_dodge_move(hero, pt, hx, hy, why, hold, def, filter_fn, forecast, ctx)\n",
		"\tlocal player = Players and Players.GetLocal") .. "\nreturn 'sent'\nend"
	local issue = run_code(guard, {D = env.D})
	local def = {manual_roshan = {x = 0, y = 0, r = 540}, hull = 24, ms = 300}
	env.D.commit = {}
	assert(issue("hero", {x = 100, y = 0}, 600, 0, "x", false, def) == false and env.D.commit == nil, "step into Roshan sent")
	assert(issue("hero", {x = 600, y = 0}, 600, 0, "x", true, def) == false, "hold beside Roshan sent")
	assert(issue("hero", {x = 1000, y = 0}, 600, 0, "x", false, def) == "sent", "outward step blocked")
	assert(issue("hero", {x = 100, y = 0}, 600, 0, "x", false, {hull = 24, ms = 300}) == "sent", "autoplay step blocked")
	local wait = between("\t\t\tif route then best_pt,t_reach=route,route.t_reach end\n\t\tend\n\tend\n\n\tif ", " then\n\t\tlocal stay = HAZ.eval_segment(")
	local wenv = {predictive_intercept = true, q = {primary = {landing = "smash", t = 1}}, spotlight_drift = false, TIER_HEAVY = 2, def = def}
	assert(not expr(wait, wenv), "manual play waits beside Roshan")
	wenv.def = {}
	assert(expr(wait, wenv), "autoplay wait lost")
	local drop = between('\t\tD.state, D.commit, D.last_preview = "clear", nil, nil\n\t\treturn false\n\tend\n',
		"\tif q.danger > 0 and not finishing_commit and not predictive_intercept then")
	local denv = {D = env.D, def = def, hx = 600, hy = 0, best_pt = {x = 100, y = 0}, t_reach = 0.5}
	run_code(drop, denv)
	assert(denv.best_pt == nil and denv.t_reach == 99, "best step through Roshan kept")
	denv.def, denv.best_pt, denv.t_reach = {}, {x = 100, y = 0}, 0.5
	run_code(drop, denv)
	assert(denv.best_pt ~= nil, "autoplay step dropped")
	local lich = between("function D.lich_step(hero, p, def, ctx, filter)\n\tlocal src, left = HAZ.lich_pull(def.gt)\n\tif ", " then return false end")
	local lenv = {src = {}, left = 1, def = {tethered = false, bkb_rem = 0}, ctx = {manual_play = true}}
	assert(expr(lich, lenv) == true, "Lich step in manual play")
	lenv.ctx = {}
	assert(not expr(lich, lenv), "autoplay Lich step lost")
end)

check("game end and reload release the manual context", function()
	local calls = {}
	local ext = {release_manual = function() calls[#calls + 1] = "manual" end, release_dodge = function() calls[#calls + 1] = "dodge" end}
	run_code(between('\tsready.reset("")\n', "\text.reset()\n"), {ext = ext})
	assert(calls[1] == "manual" and calls[2] == "dodge", "game end")
	calls = {}
	run_code(between("function selfplay.OnPreReload()\n", "\tpcall(ext.chg_dodger, false)"), {ext = ext})
	assert(calls[1] == "manual" and calls[2] == "dodge", "reload")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r153b manual OK")
