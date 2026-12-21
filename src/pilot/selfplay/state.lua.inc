local run = {
	on = false,
	task = "off", detail = nil,
	next_think = 0, next_order = 0, last_move = nil,
	arrow = nil, hints = {}, dialog = nil,
	talked = {}, visits = {}, train_blocked = {}, plate_try = 0, plate_spot = nil, plate_since = 0, airlock = nil,
	old_npcs = {}, old_airlocks = {}, old_npc_pts = {}, old_al_pts = {}, old_plate_pts = {},
	bad_airlocks = {}, entry_airlocks = {}, bad_airlock_npcs = {}, cur_airlock_seen = {npcs = {}, als = {}},
	objectives = {}, in_airlock = false, encounter = "",
}
shared.run = run
shared.task_names = S.state

local function now()
	return GameRules.GetGameTime()
end

local function in_mode()
	local tc = os.clock()
	if run._in_mode_t and tc < run._in_mode_t then return run._in_mode_v end
	local v = Engine.IsInGame() and Engine.GetLevelNameShort() == "camp"
	run._in_mode_v = v
	run._in_mode_t = tc + 0.25
	return v
end

local function log(...)
	local parts = {"[SelfPlay]", string.format("%.1f", GameRules.GetGameTime())}
	for i = 1, select("#", ...) do parts[#parts + 1] = tostring((select(i, ...))) end
	local line = table.concat(parts, " ")
	local ring = shared.dbg_ring
	if not ring then
		ring = {n = 0}
		shared.dbg_ring = ring
	end
	ring.n = ring.n + 1
	ring[(ring.n - 1) % 2000 + 1] = line
	if ui.debug:Get() then print(line) end
	local tc = os.clock()
	if tc >= (ring.flush_at or 0) then
		ring.flush_at = tc + 3
		local from = math.max((ring.flushed or 0) + 1, ring.n - 1999)
		local ok_d, dir = pcall(Engine.GetCheatDirectory)
		if ok_d and dir and from <= ring.n then
			local ok_w, werr = pcall(function()
			local path = dir .. "\\dc_selfplay_trace.log"
			local fh, ferr = io.open(path, "ab")
			if not fh and not ring.err_logged then
				ring.err_logged = true
				Log.Write("[SelfPlay] trace write failed: " .. tostring(ferr) .. " " .. path)
			end
			if fh then
				if (fh:seek("end") or 0) > 8000000 then
					fh:close()
					fh = io.open(path, "wb")
					from = math.max(1, ring.n - 1999)
				end
			end
			if fh then
				local buf = {}
				for i = from, ring.n do buf[#buf + 1] = ring[(i - 1) % 2000 + 1] end
				buf[#buf + 1] = ""
				fh:write(table.concat(buf, "\n"))
				fh:close()
				ring.flushed = ring.n
			end
			end)
			if not ok_w and not ring.err_logged then
				ring.err_logged = true
				Log.Write("[SelfPlay] trace write failed: " .. tostring(werr))
			end
		end
	end
end

local function set_task(task, detail)
	shared.cur_task, shared.cur_detail, shared.run_stage, shared.cur_objectives = task, detail, run.encounter, run.objectives
	shared.stage_boss_killed = run.boss_killed == true
	if task ~= run.task or detail ~= run.detail then
		local t_now = now()
		if task ~= run.task then
			local jr = run.jr
			if jr then
				jr.tt[run.task] = (jr.tt[run.task] or 0) + (t_now - (jr.task_at or t_now))
				jr.task_at = t_now
			end
			if run.task == "dodge_ext" and run.j_dodge_at then
				run.jl("j_yield_end", 0, string.format("%.2fs", t_now - run.j_dodge_at), "->", task, detail or "")
				run.j_dodge_at = nil
			end
			if task == "dodge_ext" then run.j_dodge_at = t_now end
		end
		local is_combat_flip = (task == "fight" or task == "approach" or task == "evade" or task == "kite")
			and (run.task == "fight" or run.task == "approach" or run.task == "evade" or run.task == "kite")
		if not is_combat_flip or (t_now - (run.last_cflip_log or 0)) >= 0.85 then
			log("task", task, detail or "")
			if is_combat_flip then run.last_cflip_log = t_now end
		end
	end
	run.task, run.detail = task, detail
end

run.jgate = {}

function run.jl(cat, gap, ...)
	if shared.journal == false then return end
	if gap > 0 then
		local tc = os.clock()
		if tc < (run.jgate[cat] or 0) then return end
		run.jgate[cat] = tc + gap
	end
	log(cat, ...)
end

shared.jlog = log

function run.jr_gold()
	local ok, g = pcall(function() return Player.GetTotalGold(Players.GetLocal()) end)
	return ok and g or nil
end

function run.jr_room(prev, cur)
	local t = now()
	local jr = run.jr
	if jr and prev ~= "" and shared.journal ~= false then
		jr.tt[run.task] = (jr.tt[run.task] or 0) + (t - (jr.task_at or t))
		local tt, src = {}, {}
		for k, v in pairs(jr.tt) do
			if v >= 0.5 then tt[#tt + 1] = {k, v} end
		end
		for k, v in pairs(jr.src) do src[#src + 1] = {k, v} end
		table.sort(tt, function(a, b) return a[2] > b[2] end)
		table.sort(src, function(a, b) return a[2] > b[2] end)
		local tp, sp = {}, {}
		for i = 1, math.min(8, #tt) do tp[i] = string.format("%s %.0fs", tostring(tt[i][1]), tt[i][2]) end
		for i = 1, math.min(5, #src) do sp[i] = string.format("%s %.0f", tostring(src[i][1]), src[i][2]) end
		local it, ip = {}, {}
		for k, v in pairs(jr.it or {}) do if v >= 0.5 then it[#it + 1] = {k, v} end end
		table.sort(it, function(a, b) return a[2] > b[2] end)
		for i = 1, math.min(3, #it) do ip[i] = string.format("%s %.0fs", tostring(it[i][1]), it[i][2]) end
		if jr.combat then log("j_uptime", prev, string.format("combat %.1fs after_cast %.1fs no_attack %.1fs", jr.combat, jr.casting or 0, jr.quiet or 0)) end
		log("j_room", prev, "round", tostring(shared.round_num or "?"),
			string.format("dur %.0fs idle %.0fs dmg %.0f deaths %d gold %s -> %s", t - jr.t0, jr.idle, jr.dmg, jr.deaths, tostring(jr.g0), tostring(run.jr_gold())),
			"| tasks:", table.concat(tp, ", "), "| idle_by:", table.concat(ip, ", "), "| hurt:", table.concat(sp, ", "),
			(jr.zero or 0) > 0 and ("| blocked " .. tostring(jr.zero)) or "")
	end
	run.jr = nil
	if cur ~= "" and shared.journal ~= false then
		run.jr = {t0 = t, task_at = t, tt = {}, src = {}, dmg = 0, idle = 0, deaths = 0, g0 = run.jr_gold()}
		pcall(function()
			local hero = Heroes.GetLocal()
			if not (hero and Entities.Contains(hero)) then return end
			local cds = {}
			for i = 0, 23 do
				local ab = NPC.GetAbilityByIndex(hero, i)
				if ab and Ability.GetLevel(ab) > 0 and Ability.GetCooldown(ab) > 0 then cds[#cds + 1] = string.format("%s %.0f", Ability.GetName(ab), Ability.GetCooldown(ab)) end
			end
			for i = 0, 5 do
				local it = NPC.GetItemByIndex(hero, i)
				if it and Ability.GetCooldown(it) > 0 then cds[#cds + 1] = string.format("%s %.0f", Ability.GetName(it), Ability.GetCooldown(it)) end
			end
			log("j_enter", cur, "round", tostring(shared.round_num or "?"),
				string.format("hp %.2f mana %.2f", Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero)), NPC.GetMana(hero) / math.max(1, NPC.GetMaxMana(hero))),
				"| cd:", table.concat(cds, ", "))
		end)
	end
end

local ext = {
	own_tags = {dc_selfplay = true, dc_combo = true, dc_sniper = true, dc_dodger = true, dc_helper = true, dark_carnival_tightrope = true,
		dc_build = true, dc_minions = true, dc_chan = true, dc_inv_orb = true, dc_inv = true, dc_kotl = true, dc_bex = true, dc_ac = true},
	yield_orders = {},
	move_orders = {},
	block_orders = {},
	cast_orders = {},
	ctrl_states = {},
	seen_logs = {},
	cb_hits = 0,
	own_added_seen = false,
	sent_pending = false,
	sent_confirmed = false,
	sent_at = 0,
	sent_kind = nil,
	block_cd = 0,
	reason = nil,
	target_pos = nil,
	target_started = 0,
	target_dist0 = 0,
	target_max_until = 0,
	prev_tpos_d = nil,
	stall_ticks = 0,
	last_trigger = -10,
	last_ext_cast = -10,
	last_manual_prep = -10,
	last_manual_order = nil,
	last_cmd = nil,
	prev_pos = nil,
	prev_t = -10,
	prev_dx = 0,
	prev_dy = 0,
	kin_streak = 0,
	kin_dir_x = 0,
	kin_dir_y = 0,
	kin_max_until = 0,
	umb_main = nil,
	umb_dodge = nil,
	umb_next_poll = 0,
	umb_warn_cached = false,
	umb_warn_logged = false,
	cb_dodger_next = 0,
	cb_dodger_state = nil,
	last_ds_all = 0,
	ds_mine_logged = false,
	ignore_until = 0,
	stuck_pos = nil,
	stuck_since = 0,
	leave_seen_allies = {},
	leave_dc_since = {},
	leave_start_t = nil,
	leave_countdown_at = nil,
	leave_next_poll = 0,
	leave_dash_until = 0,
	leave_dash_started = 0,
	leave_dash_next = 0,
	leave_dash_gc_sent = false,
	leave_dash_safe_gc = false,
	sess_safe = false,
	sess_safe_reason = nil,
	sess_want_leave = false,
	sess_was_dc = false,
	sess_next_tick = 0,
	sess_next_leave = 0,
	sess_next_press = 0,
	sess_next_reconn = 0,
	sess_reconn_tries = 0,
	sess_leave_since = nil,
	sess_idle_since = nil,
	sess_status = nil,
	dodge_ids = {},
}

do
	local function add_orders(dst, names)
		for _, k in ipairs(names) do
			local v = ORDER[k]
			if v ~= nil then dst[v] = true end
		end
	end
	add_orders(ext.yield_orders, {
		"DOTA_UNIT_ORDER_MOVE_TO_POSITION", "DOTA_UNIT_ORDER_MOVE_TO_TARGET",
		"DOTA_UNIT_ORDER_MOVE_TO_DIRECTION", "DOTA_UNIT_ORDER_ATTACK_MOVE",
		"DOTA_UNIT_ORDER_HOLD_POSITION", "DOTA_UNIT_ORDER_STOP",
		"DOTA_UNIT_ORDER_CAST_POSITION", "DOTA_UNIT_ORDER_CAST_TARGET",
		"DOTA_UNIT_ORDER_CAST_NO_TARGET", "DOTA_UNIT_ORDER_CAST_TOGGLE",
	})
	add_orders(ext.move_orders, {
		"DOTA_UNIT_ORDER_MOVE_TO_POSITION", "DOTA_UNIT_ORDER_MOVE_TO_TARGET",
		"DOTA_UNIT_ORDER_MOVE_TO_DIRECTION", "DOTA_UNIT_ORDER_HOLD_POSITION",
		"DOTA_UNIT_ORDER_STOP",
	})
	add_orders(ext.block_orders, {
		"DOTA_UNIT_ORDER_MOVE_TO_POSITION",
		"DOTA_UNIT_ORDER_ATTACK_MOVE", "DOTA_UNIT_ORDER_ATTACK_TARGET",
	})
	add_orders(ext.cast_orders, {
		"DOTA_UNIT_ORDER_CAST_POSITION", "DOTA_UNIT_ORDER_CAST_TARGET",
		"DOTA_UNIT_ORDER_CAST_NO_TARGET", "DOTA_UNIT_ORDER_CAST_TOGGLE",
	})
	local ms = Enum.ModifierState
	if ms then
		for _, k in ipairs({
			"MODIFIER_STATE_HEXED", "MODIFIER_STATE_ROOTED",
			"MODIFIER_STATE_COMMAND_RESTRICTED", "MODIFIER_STATE_FEARED",
			"MODIFIER_STATE_TAUNTED", "MODIFIER_STATE_OUT_OF_GAME",
			"MODIFIER_STATE_INVULNERABLE",
		}) do
			local v = ms[k]
			if v ~= nil then ext.ctrl_states[#ext.ctrl_states + 1] = v end
		end
	end
end

function ext.mode()
	return 0
end

function ext.enabled()
	return true
end

function ext.yield_s()
	local ms = tonumber(ui.dodge_yield:Get()) or 550
	if ms < 200 then ms = 200 elseif ms > 1500 then ms = 1500 end
	return ms / 1000
end

function ext.log_once(key, msg)
	if ext.seen_logs[key] then return end
	ext.seen_logs[key] = true
	if Log and Log.Write then Log.Write("[SelfPlay] " .. msg) else print("[SelfPlay] " .. msg) end
end

function shared.player_driving(hero, t)
	if not hero then return false end
	if Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE2) then return true end
	local hand = run.hand
	if not hand then return false end
	t = t or now()
	if hand.hero ~= hero or t < hand.at or t - hand.at > 2.6 then
		run.hand = nil
		return false
	end
	if t < hand.until_t then return true end
	if hand.move and t - hand.at < 2.5 and NPC.IsRunning(hero) then return true end
	run.hand = nil
	return false
end

local function hero_restricted(hero)
	if NPC.IsStunned(hero) or __hero_channel_like(hero) or ext.charging(hero, now()) then return true end
	for _, st in ipairs(ext.ctrl_states) do
		if NPC.HasState(hero, st) then return true end
	end
	return false
end

