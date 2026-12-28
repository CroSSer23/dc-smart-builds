function ext.dodge_step(t, issued)
	run.recent_dispatch, run.redirect_move, run.largo_walk, run.breakout = nil, nil, nil, nil
	shared.dodge_resume_at = nil
	if issued and run.anim and t < run.anim.t + run.anim.point then run.anim, run.last_shot = nil, nil end
	run.last_move, run.swing = nil, nil
	run.next_order = t + 0.06
	shared.dodge_until, ext.reason = t + 0.06, nil
end

function ext.resume_after_dodge(t)
	shared.dodge_resume_at = not run.in_airlock and t or nil
	run._was_dc_dodge = false
	run.next_order, run.next_think = 0, 0
	run.spot, run.mv, run.flee_lock, run.wd, run.path, run.progress, run.walk_detour, run.walk_direct = nil, nil, nil, nil, nil, nil, nil, nil
	run.breakout, run.body_jam, run.goal_stuck, run.nav_stick = nil, nil, nil, nil
	shared.goal = nil
	if (shared.dodge_until or 0) <= t + 0.06 then shared.dodge_until = t end
end

function ext.release_dodge()
	ext.custom_live = false
	local dd = run._dodger
	if dd and dd.running then dd.reset() end
	if run._was_dc_dodge then ext.resume_after_dodge(now()) end
end

function ext.on_order(src, data)
	if not data or not in_mode() then return end
	local id = type(data.identifier) == "string" and data.identifier or ""
	local hero = Heroes.GetLocal()
	if not hero or not Entity.IsAlive(hero) then return end
	if data.npc and data.npc ~= hero then return end
	local lp = Players.GetLocal()
	if data.player and lp and data.player ~= lp then return end
	if src == "prep" and id ~= TAG and id ~= "dc_combo" and not ext.dodge_ids[id] and data.ability then fight.manual_chakram(data.ability) end

	local ord = data.order
	local t = now()
	if src == "prep" and id ~= TAG and not data.queue and (ext.block_orders[ord] or ext.yield_orders[ord])
		and not ((ord == ORDER.DOTA_UNIT_ORDER_CAST_NO_TARGET or ord == ORDER.DOTA_UNIT_ORDER_CAST_TOGGLE) and id ~= "" and not ext.dodge_ids[id]) then ext.foreign_t = t end
	local cmd = ext.last_cmd
	if data.npc ~= hero or (id ~= TAG and id ~= "dc_combo") or not ext.block_orders[ord] or data.queue then
		ext.last_cmd = nil
	elseif src == "prep" then
		local pos = data.position
		ext.last_cmd = {hero = hero, id = id, kind = ord, t = t, target = data.target,
			pos = pos and Vector(pos.x, pos.y, pos.z or 0), owned = false}
	elseif cmd and cmd.hero == hero and cmd.id == id and cmd.kind == ord
		and ((ord == ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET and cmd.target and cmd.target == data.target)
			or (ord ~= ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET and cmd.pos and data.position
				and cmd.pos.x == data.position.x and cmd.pos.y == data.position.y)) then
		cmd.owned = true
	else
		ext.last_cmd = nil
	end
	local move = ord == ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION or ord == ORDER.DOTA_UNIT_ORDER_MOVE_TO_TARGET
		or ord == ORDER.DOTA_UNIT_ORDER_ATTACK_MOVE
	local attack = ord == ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET
	if id == "" and data.queue ~= true and (src ~= "added" or Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE2))
		and (move or (attack and ui.yield_manual:Get()) or ord == ORDER.DOTA_UNIT_ORDER_STOP or ord == ORDER.DOTA_UNIT_ORDER_HOLD_POSITION) then
		local hold = (move or attack) and 0.55 or 1.0
		if ui.yield_manual:Get() and (run.in_airlock or (run.dialog and run.dialog.npc == SHOPKEEPER)
			or run.task == "plate_go" or run.task == "plate") then hold = 2.6 end
		run.hand = {hero = hero, at = t, move = move, until_t = t + hold}
		if run.on then
			run.manual_until = run.hand.until_t
			run.path, run.last_move, run.walk_direct = nil, nil, nil
			run.recent_dispatch, run.swing, run.mv, run.spot, run.breakout = nil, nil, nil, nil, nil
		end
		if not ui.enable:Get() and ext.custom() and ui.manual_dodge:Get() then
			local ctx = run._manual_dctx or {}
			run._manual_dctx = ctx
			ctx.input_at, ctx.input_move, ctx.input_hero = t, move, hero
		end
	end
	if id == TAG and src == "added" then
		ext.own_added_seen = true
		ext.sent_confirmed = true
		ext.sent_pending = false
		return
	end
	if ext.own_tags[id] then return end
	local is_manual = false
	if id == "" then
		local xp = type(XHelpers) == "table" and XHelpers.XPlayer
		local clicking = Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE1) or Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE2)
			or (type(xp) == "table" and type(xp.IsPlayerOrder) == "function" and select(2, pcall(xp.IsPlayerOrder, xp, data)) == true)
		if clicking or (src == "added" and t - ext.last_manual_prep < 0.09 and ord == ext.last_manual_order) then
			if src == "prep" then
				ext.last_manual_prep = t
				ext.last_manual_order = ord
			end
			if not (ui.enable:Get() and run.on and ui.yield_manual:Get()) then return end
			if not ext.yield_orders[ord] and ord ~= ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET then return end
			if t - (ext.manual_last or -10) > 0.35 then ext.manual_since = t end
			ext.manual_last = t
			local stream = t - (ext.manual_since or t)
			if stream > 3.0 then return end
			if stream > 0.4 and Entity.GetHealth(hero) < 0.4 * math.max(1, Entity.GetMaxHealth(hero))
				and #fight.enemies(hero, Entity.GetAbsOrigin(hero), 900) > 0 then return end
			is_manual = true
			if data.target and (attack or ord == ORDER.DOTA_UNIT_ORDER_CAST_TARGET) then run.hand_target = {npc = data.target, t = t} end
		else
			if not ext.yield_orders[ord] or src == "added" and (ord == ORDER.DOTA_UNIT_ORDER_CAST_NO_TARGET or ord == ORDER.DOTA_UNIT_ORDER_CAST_TOGGLE) then return end
		end
	else
		if not ext.yield_orders[ord] then return end
		if ext.move_orders[ord] then
			ext.dodge_ids[id] = true
		elseif (ord == ORDER.DOTA_UNIT_ORDER_CAST_NO_TARGET or ord == ORDER.DOTA_UNIT_ORDER_CAST_TOGGLE) and not ext.dodge_ids[id]
			and not id:lower():find("dodg", 1, true) then
			return
		end
	end

	if not is_manual and ext.safe_no_dodge(t) then return end

	local tpos
	if (ord == ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION or ord == ORDER.DOTA_UNIT_ORDER_ATTACK_MOVE) and data.position then
		if data.position.x ~= 0 or data.position.y ~= 0 then tpos = data.position end
	elseif ord == ORDER.DOTA_UNIT_ORDER_MOVE_TO_TARGET and data.target and Entity.IsEntity(data.target) then
		tpos = Entity.GetAbsOrigin(data.target)
	end

	if not is_manual and (id ~= "" or ext.move_orders[ord]) then
		ext.cb_hits = ext.cb_hits + 1
	end
	local dur = ext.yield_s()
	if is_manual then
		dur = math.max(0.55, dur)
		if run.in_airlock or (run.dialog and run.dialog.npc == SHOPKEEPER) or run.task == "plate_go" or run.task == "plate" then
			run.manual_until = t + 2.6
			run.path, run.last_move, run.walk_direct = nil, nil, nil
		else
			run.manual_until = math.max(run.manual_until or 0, t + 0.55)
		end
	end
	ext.trigger(src, t, ord, tpos, dur, is_manual, id, hero)
end

local function ext_clear_line(from, ux, uy, z)
	local px, py = -uy, ux
	for _, step_d in ipairs({60, 120, 180}) do
		local x, y = from.x + ux * step_d, from.y + uy * step_d
		if not GridNav.IsTraversable(Vector(x, y, z)) or (shared.blocked_at and shared.blocked_at(x, y)) then
			return false
		end
		if step_d <= 120 then
			for _, side in ipairs({-32, 32}) do
				local sx, sy = x + px * side, y + py * side
				if not GridNav.IsTraversable(Vector(sx, sy, z)) or (shared.blocked_at and shared.blocked_at(sx, sy)) then
					return false
				end
			end
		end
	end
	return true
end

function ext.post_dodge(hero, t, locked)
	local r = ext.wr_post
	if run.task == "paused" or run.dialog or ext.reason == "manual" or not Entity.IsAlive(hero) then
		ext.wr_post = nil
		return
	end
	if locked then
		if not r or not r.locked or t < r.at then
			if r and not r.locked and t >= r.start then
				run.jl("j_post_dodge", 0, string.format("idle %.3f cmd %.3f elapsed %.3f", r.idle, r.cmd or -1, t-r.start), "interrupted", run.task or "?")
			end
			r = {at=t, locked=true}
			ext.wr_post = r
		end
		if t < (shared.cog_until or 0) then r.wheel = true end
		return
	end
	if not r then return end
	local pos = Entity.GetAbsOrigin(hero)
	if not pos then ext.wr_post = nil return end
	if r.locked then
		ext.wr_released = t
		r.locked, r.start, r.prev, r.idle, r.x, r.y = false, t, t, 0, pos.x, pos.y
		r.tail = ext.last_trigger and ext.last_trigger >= r.at - 0.15 and t - ext.last_trigger or -1
		return
	end
	local dt = t - r.prev
	if dt < 0 or dt > 0.35 then ext.wr_post = nil return end
	if dt < 0.03 then return end
	local elapsed = t - r.start
	local moved = (pos.x-r.x)^2 + (pos.y-r.y)^2 >= 25
	local cast = (fight.last_cast_at or -99) >= r.start
	local busy = hero_restricted(hero)
	local active = moved or NPC.IsAttacking(hero) or cast or busy
	if not active then r.idle = r.idle + dt end
	r.prev = t
	if not r.cmd and (run.last_order_t or -99) >= r.start then r.cmd = run.last_order_t - r.start end
	if active or elapsed >= 5 then
		local why = moved and "move" or cast and "cast" or busy and "control" or active and "attack" or "timeout"
		run.jl("j_post_dodge", 0, string.format("hold %.3f tail %.3f idle %.3f cmd %.3f elapsed %.3f", r.start-r.at, r.tail, r.idle, r.cmd or -1, elapsed), why, run.task or "?", r.wheel and "wheel" or "normal")
		ext.wr_post = nil
	end
end

function ext.tick(hero, t)
	ext.chg_dodger(ext.charging(hero, t) or ext.custom_live or ext.custom())
	if not Entity.IsAlive(hero) then
		ext.prev_pos = nil
		ext.target_pos = nil
		ext.sent_pending = false
		ext.kin_streak = 0
		ext.stuck_pos = nil
		ext.stuck_since = 0
		return
	end
	local pos = Entity.GetAbsOrigin(hero)

	if ext.safe_no_dodge(t) and ext.reason ~= "manual" then
		ext.clear_dodge()
		ext.prev_pos = pos
		ext.prev_t = t
		return
	end

	local ds = DODGER_SLEEPS
	if type(ds) == "table" and ext.running_dodger(t) ~= false then
		local destroying_mine = false
		if type(ds.is_destroying_mine) == "function" then
			local ok_m, dm = pcall(ds.is_destroying_mine, hero)
			destroying_mine = (ok_m and dm == true)
		end
		if destroying_mine then
			ext.trigger("dodger_mine", t, nil, nil, 0.28, false, "dodger_mine", hero)
		else
			local all_t = tonumber(ds.ALL) or 0
			local ok_gt, gt = pcall(GameRules.GetGameTime)
			gt = (ok_gt and type(gt) == "number") and gt or 0
			if all_t <= gt or all_t < (ext.last_ds_all or 0) - 5 then
				ext.last_ds_all = all_t
			elseif all_t > (ext.last_ds_all or 0) + 0.01 then
				local rem = all_t - gt
				ext.last_ds_all = all_t
				if rem > 0 and not hero_restricted(hero) then
					local in_bonus = run.encounter ~= "" and run.encounter:find("^bonus_") ~= nil
					local near_threat = in_bonus or (t < (shared.dodge_until or 0))
						or (shared.danger_at and (shared.danger_at(pos.x, pos.y, true) or 0) > 0)
						or #fight.enemies(hero, pos, 1600) > 0
					if near_threat then
						ext.trigger("dodger_sleep", t, nil, nil, math.min(rem + 0.05, 2.5), false, "dodger_sleep", hero)
					end
				end
			end
		end
	end

	if ext.sent_pending and ext.own_added_seen and not ext.sent_confirmed and t - ext.sent_at >= 0.18 then
		local age = t - ext.sent_at
		local sk = ext.sent_kind
		ext.sent_pending = false
		if age < 0.45 and t >= ext.block_cd and ext.block_orders[sk] and not hero_restricted(hero) then
			local in_bonus = run.encounter ~= "" and run.encounter:find("^bonus_") ~= nil
			local near_threat = in_bonus or (shared.danger_at and (shared.danger_at(pos.x, pos.y, true) or 0) > 0)
				or #fight.enemies(hero, pos, 1500) > 0
			if near_threat then
				ext.block_cd = t + 0.30
				ext.trigger("blocked", t, sk, nil, math.min(ext.yield_s(), 0.45), false, "order_blocked", hero)
			end
		end
	elseif ext.sent_pending and t - ext.sent_at >= 0.5 then
		ext.sent_pending = false
	end

	local dodging = t < (shared.dodge_until or 0)
	if dodging and ext.target_pos then
		local d = (ext.target_pos - pos):Length2D()
		if d > 60 and NPC.IsRunning(hero) and t < ext.target_max_until then
			if not ext.prev_tpos_d or d < ext.prev_tpos_d - 6 then
				ext.stall_ticks = 0
				local next_u = math.min(ext.target_max_until, t + 0.25)
				if next_u > (shared.dodge_until or 0) then shared.dodge_until = next_u end
			else
				ext.stall_ticks = ext.stall_ticks + 1
			end
			ext.prev_tpos_d = d
		elseif (d <= 60 or not NPC.IsRunning(hero)) and t - ext.target_started >= (d <= 60 and 0.15 or 0.45) then
			shared.dodge_until = math.min(shared.dodge_until or t, t + 0.10)
			ext.target_pos = nil
			ext.prev_tpos_d = nil
		end
	elseif not dodging then
		ext.target_pos = nil
		ext.prev_tpos_d = nil
		ext.reason = nil
		ext.kin_max_until = 0
	end

	local is_phys_bonus = run.encounter ~= "" and run.encounter:find("^bonus_") ~= nil and run.encounter ~= "bonus_player_battle"
	local skip_kin = run.task == "sideshow" or is_phys_bonus or run.in_airlock
		or run.dialog ~= nil or hero_restricted(hero) or (t - ext.last_ext_cast < 0.5) or ext.custom()
	if ext.prev_pos and not skip_kin then
		local dt = t - ext.prev_t
		if dt >= 0.06 and dt <= 0.30 then
			local dx, dy = pos.x - ext.prev_pos.x, pos.y - ext.prev_pos.y
			local step = math.sqrt(dx * dx + dy * dy)
			if step > 220 then
				ext.kin_streak = 0
			elseif dodging and ext.kin_max_until > t and not ext.target_pos and NPC.IsRunning(hero) and step >= 26 then
				local ux, uy = dx / step, dy / step
				if ux * ext.kin_dir_x + uy * ext.kin_dir_y > 0.65 then
					local next_u = math.min(ext.kin_max_until, t + 0.22)
					if next_u > (shared.dodge_until or 0) then shared.dodge_until = next_u end
				end
			elseif not dodging and ext.last_cmd and ext.last_cmd.id ~= "dc_combo" and NPC.IsRunning(hero) and step >= 26 then
				local cmd = ext.last_cmd
				local age = t - cmd.t
				if age >= 0.14 and age <= 1.2 then
					local ux, uy = dx / step, dy / step
					local pstep = math.sqrt(ext.prev_dx * ext.prev_dx + ext.prev_dy * ext.prev_dy)
					local aligned = pstep < 10 or ((ux * ext.prev_dx + uy * ext.prev_dy) / pstep > 0.5)
					local suspect = nil
					if cmd.kind == ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET and cmd.target and Entity.IsEntity(cmd.target) and Entity.IsAlive(cmd.target) then
						local tp = Entity.GetAbsOrigin(cmd.target)
						local tx, ty = tp.x - ext.prev_pos.x, tp.y - ext.prev_pos.y
						local td = math.sqrt(tx * tx + ty * ty)
						local ar = (NPC.GetAttackRange(hero) or 150) + (NPC.GetHullRadius(hero) or 24) + (NPC.GetHullRadius(cmd.target) or 24)
						if td > 1 and td <= ar + 75 and (ux * tx + uy * ty) / td < 0.25 then
							suspect = "kin_atk"
						end
					elseif ext.cb_hits == 0 and step >= 34 and cmd.pos
						and (cmd.kind == ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION or cmd.kind == ORDER.DOTA_UNIT_ORDER_ATTACK_MOVE) then
						local tx, ty = cmd.pos.x - ext.prev_pos.x, cmd.pos.y - ext.prev_pos.y
						local td = math.sqrt(tx * tx + ty * ty)
						if td > 140 then
							local cux, cuy = tx / td, ty / td
							if (ux * cux + uy * cuy) < -0.087 and ext_clear_line(ext.prev_pos, cux, cuy, pos.z) then
								suspect = "kin_move"
							end
						end
					end
					if suspect and aligned then
						ext.kin_streak = ext.kin_streak + 1
						if ext.kin_streak >= 2 then
							local dur = ext.yield_s()
							ext.kin_dir_x, ext.kin_dir_y = ux, uy
							ext.kin_max_until = t + math.max(0.85, dur * 1.6)
							ext.trigger(suspect, t, "kinematic", nil, dur, false, suspect, hero)
						end
					else
						ext.kin_streak = 0
					end
				else
					ext.kin_streak = 0
				end
			else
				ext.kin_streak = 0
			end
			ext.prev_dx, ext.prev_dy = dx, dy
		else
			ext.kin_streak = 0
			ext.prev_dx, ext.prev_dy = 0, 0
		end
	else
		ext.kin_streak = 0
	end
	ext.prev_pos = Vector(pos.x, pos.y, pos.z)
	ext.prev_t = t
end

