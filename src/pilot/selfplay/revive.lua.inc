local REVIVE_RINGS = {0, 260, 560, 950, 1450, 2100, 2900, 3600}
local function revive_goal(hero)
	if run.arrow and backstage_open() then return run.arrow, true end
	local exit = exit_spot(hero)
	if exit then
		if backstage_open() then return exit, true end
		return run.hold and run.hold.pos or hold_spot(exit) or exit, false
	end
	if run.hold and run.hold.pos then return run.hold.pos, false end
	local hint = hint_spot(hero)
	if hint then return hint, false end
	if spot.active and spot.best then return spot.best, false end
	return nil, false
end

local function revive_spot(hero, center, rings, goal, goal_w, units)
	units = units or fight.enemies(hero, center, 4500)
	local gate = not backstage_open() and exit_spot(hero)
	local best, best_c
	local z = center.z or Entity.GetAbsOrigin(hero).z
	for _, r in ipairs(rings) do
		for _, a in ipairs(r == 0 and {0} or RING) do
			local x, y = center.x + math.cos(a) * r, center.y + math.sin(a) * r
			if GridNav.IsTraversable(Vector(x, y, z)) and not shared.blocked_at(x, y) then
				local c = closed_cost(x, y, z)
				if shared.danger_at then c = c + (shared.danger_at(x, y) or 0) * 5 end
				for _, u in ipairs(units) do
					local d = fight.dist(x, y, u.x, u.y)
					if d < 950 then c = c + (u.weight or 1) * (950 - d) / 340 end
				end
				if goal then c = c + fight.dist(x, y, goal.x, goal.y) / (goal_w or 120) end
				if gate and math.max(math.abs(x - gate.x), math.abs(y - gate.y)) < 650 then c = c + 100 end
				if not best_c or c < best_c then best, best_c = Vector(x, y, z), c end
			end
		end
	end
	return best, best_c
end

function ext.revive_pending(t, fell)
	if not run.revive_cast then return false end
	local age = t - (run.revive_at or t)
	if age < 0 then return false end
	local v = run.revive_target
	if v and fell and (fell - v.from):Length2D() > 85 and (fell - v.to):Length2D() < 135 then v.moved = true end
	if run.revive_cast == "done" or (v and v.moved) then
		local since = run.revive_done_at or run.revive_at or t
		return age < 7.5 and t - since < 6.2
	end
	return age < 1.75
end

local function pick_revive(hero)
	local ab = NPC.GetAbility(hero, "dark_carnival_respawn")
	if not ab or Ability.IsHidden(ab) or Ability.GetCooldown(ab) > 0 then return end
	local t = now()
	local fell = Entity.GetAbsOrigin(hero)
	if ext.revive_pending(t, fell) then return end
	local goal, gate_open = revive_goal(hero)
	local is_survive_wave = wants("Survive") and not wants("DefeatBoss")
	local boss_mode = (not gate_open) and (not is_survive_wave)
		and (wants("DefeatBoss") or run.had_boss_obj or (spot.boss ~= nil and spot.is_stage_boss(spot.boss)))
	local boss_mid = boss_mode and spot.arena_center(hero, fell) or nil
	if boss_mid then
		goal = boss_mid
		log("revive: boss stage -> anchoring to arena center", string.format("%.0f,%.0f", boss_mid.x, boss_mid.y))
	end
	local step = (run.revive_step or 0) + 1
	if step > 6 then step = 1 end
	run.revive_step = step

	local team = Entity.GetTeamNum(hero)
	local fwd_ally, fwd_score = nil, math.huge
	for _, u in ipairs(fight.heroes()) do
		if u ~= hero and Entity.IsAlive(u) and Entity.GetTeamNum(u) == team and NPC.IsHero(u) and not NPC.IsIllusion(u) then
			local up = Entity.GetAbsOrigin(u)
			local sc = goal and (up - goal):Length2D() or -(up - fell):Length2D()
			if sc < fwd_score then fwd_ally, fwd_score = up, sc end
		end
	end

	local best, best_c, tag_name
	local function try_step(s)
		if s == 1 and goal then
			if boss_mid then
				local b, bc = revive_spot(hero, goal, {0, 220, 440, 680, 950}, goal, 85)
				return b, bc, "arena"
			end
			local anchor = goal
			if not gate_open and (goal - fell):Length2D() > 350 then
				local d = (fell - goal):Length2D()
				anchor = Vector(goal.x + (fell.x - goal.x) / d * 240, goal.y + (fell.y - goal.y) / d * 240, goal.z)
			end
			local rings = gate_open and {0, 140, 280, 460, 680, 950} or {160, 340, 560, 820, 1150}
			local b, bc = revive_spot(hero, anchor, rings, goal, gate_open and 65 or 95)
			return b, bc, "exit"
		elseif s == 2 and goal and (goal - fell):Length2D() > 900 then
			local d = (fell - goal):Length2D()
			local inset = math.min(1150, d * 0.35)
			local mid = Vector(goal.x + (fell.x - goal.x) / d * inset, goal.y + (fell.y - goal.y) / d * inset, goal.z)
			local b, bc = revive_spot(hero, mid, {0, 240, 520, 850, 1250}, goal, 95)
			return b, bc, "exit_near"
		elseif s == 3 and fwd_ally then
			local b, bc = revive_spot(hero, fwd_ally, {180, 380, 650, 980}, goal or fwd_ally, 110)
			return b, bc, "ally_fwd"
		elseif s == 4 and goal and (goal - fell):Length2D() > 1200 then
			local half = Vector((fell.x + goal.x) * 0.5, (fell.y + goal.y) * 0.5, fell.z)
			local b, bc = revive_spot(hero, half, {0, 280, 600, 1000, 1450}, goal, 105)
			return b, bc, "half_exit"
		elseif s == 5 then
			local b, bc = revive_spot(hero, fell, REVIVE_RINGS, goal, 100)
			return b, bc, "far_to_exit"
		else
			local b, bc = revive_spot(hero, fell, {0, 220, 460, 760}, goal, 140)
			return b, bc, "near"
		end
	end

	for off = 0, 5 do
		local s = ((step - 1 + off) % 6) + 1
		best, best_c, tag_name = try_step(s)
		if best then
			run.revive_step = s
			break
		end
	end
	if not best then return end
	if order(ORDER.DOTA_UNIT_ORDER_CAST_POSITION, nil, best, ab) == false then return end
	run.revive_cast, run.revive_at, run.revive_done_at = tag_name, t, nil
	run.revive_target = {from = fell, to = best}
	local goal_lbl = boss_mid and "arena" or "exit"
	local dex = goal and string.format(", %.0f from %s", (best - goal):Length2D(), goal_lbl) or ""
	log("revive spot", string.format("[%s] %.0f,%.0f (%.0f from body%s, cost %.1f)",
		tag_name, best.x, best.y, (best - fell):Length2D(), dex, best_c))
end

function ext.marci_follow(hero, t)
	if not ui.fight:Get() or run.in_airlock or run.dialog or spot.active or backstage_open()
		or not NPC.HasModifier(hero, "modifier_marci_grapple_dc_holding") then return false end
	local ab = NPC.GetAbility(hero, "marci_grapple_throw_dc")
	if not ab or Ability.IsHidden(ab) or (Ability.GetLevel(ab) or 0) <= 0 or not Ability.IsCastable(ab, NPC.GetMana(hero)) then return false end
	local pos = Entity.GetAbsOrigin(hero)
	if #fight.enemies(hero, pos, 1350) > 0 then return false end
	if t < (run.marci_throw_at or 0) then return true end
	local fx, fy = 1, 0
	local ok_r, rot = pcall(Entity.GetRotation, hero)
	if ok_r and rot then
		local fw = rot:GetForward()
		if fw and (fw.x ~= 0 or fw.y ~= 0) then fx, fy = fw.x, fw.y end
	end
	local dest = pos
	for _, dd in ipairs({435, 245}) do
		local p = Vector(pos.x + fx * dd, pos.y + fy * dd, pos.z)
		if GridNav.IsTraversable(p) then
			dest = p
			break
		end
	end
	run.marci_throw_at = t + 0.42
	Ability.CastPosition(ab, dest, false, ext.enabled(), true, TAG)
	log("marci: throw without visible units")
	set_task("fight", "marci throw")
	return true
end

function ext.ship_followup(hero)
	if not ui.fight:Get() or run.in_airlock or run.dialog or spot.active or shared.dc_spotlight_active or shared.dc_dodger_pending
		or backstage_open() or hero_restricted(hero) or __hero_channel_like(hero) then return false end
	local units = fight.enemies(hero, Entity.GetAbsOrigin(hero), 3400)
	if #units == 0 then return false end
	size_up(units, hero)
	if not fight_step(hero, units, false, true, {no_dash = true}) then return false end
	set_task("fight")
	return true
end

function ext.supernova_wait(hero, t)
	local ms = Enum.ModifierState
	local egg = NPC.HasModifier(hero, "modifier_item_dark_carnival_relic_supernova_egg")
	local removed = not egg and ms and ((ms.MODIFIER_STATE_OUT_OF_GAME and NPC.HasState(hero, ms.MODIFIER_STATE_OUT_OF_GAME))
		or (ms.MODIFIER_STATE_INVULNERABLE and NPC.HasState(hero, ms.MODIFIER_STATE_INVULNERABLE)
			and ms.MODIFIER_STATE_COMMAND_RESTRICTED and NPC.HasState(hero, ms.MODIFIER_STATE_COMMAND_RESTRICTED)))
	local enc = run.encounter or ""
	local expected = not (run.in_airlock or run.in_vestibule or (run.dialog and run.dialog.npc == SHOPKEEPER)
		or enc:find("^bonus_") or enc:find("^sideshow_") or enc:find("^minigame_"))
		and (egg or (removed and fight.has_relic(hero, "supernova"))) and Entity.IsAlive(hero)
	local gate = run.supernova_gate
	if not expected then
		run.supernova_gate = nil
	elseif not gate or gate.hero ~= hero or t < gate.at or (egg and not gate.confirmed) then
		gate = {hero = hero, at = t, confirmed = egg}
		run.supernova_gate = gate
	end
	if expected and t - gate.at <= 6.5 then
		if run.supernova ~= hero then
			ext.release_dodge()
			run.supernova, run.last_move, run.path, run.progress = hero, nil, nil, nil
			set_task("hold", egg and "Supernova egg" or "Supernova state")
		end
		return true
	end
	if run.supernova then
		run.supernova, run.next_think, run.last_move, run.progress, run.path = nil, 0, nil, nil, nil
	end
	return false
end

function shared.native_minigame()
	return run.on and run.minigame and run.native_kind and ui.enable:Get()
		and ui.sideshows:Get() and ui.native_games:Get()
end

function side.uni_note(data)
	if not (data and data.identifier == "dark_carnival_unicycle" and run.on and run._ui_en and ui.sideshows:Get() and not ui.native_games:Get()
		and data.order == ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION and (not data.npc or data.npc == Heroes.GetLocal())) then return end
	local t = now()
	local w = side.uni_watch
	if not w or t < w.last or t - w.last > 1.4 then
		w = {orders = 0, last = t}
		side.uni_watch = w
	end
	w.last, w.orders = t, w.orders + 1
	local p = data.position
	if p and (p.x ~= 0 or p.y ~= 0) then w.target = Vector(p.x, p.y, p.z or 0) end
end

function side.uni_block(data)
	local w = side.uni_watch
	local t = now()
	return w ~= nil and w.goal ~= nil and w.tick ~= nil and t >= w.tick and t - w.tick < 0.3
		and run.on and ui.sideshows:Get() and not ui.native_games:Get() and (not ui.uni_unstick or ui.uni_unstick:Get()) and data ~= nil
		and data.identifier == "dark_carnival_unicycle" and data.order == ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION
		and t < w.until_t and not combo_held()
		and not Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE1) and not Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE2)
end

function side.uni_unyield(t)
	local y = ext.uni_yield
	if y and shared.dodge_until == y and t < y and t >= (ext.other_yield or 0) then
		shared.dodge_until = t
	end
end

function side.uni_unstick(hero, t)
	if ui.native_games:Get() then side.uni_watch = nil return false end
	local w = side.uni_watch
	if not w then return false end
	if t < w.last or t - w.last > 1.4 or run.in_airlock or side.uni_done
		or not ui.sideshows:Get() or (ui.uni_unstick and not ui.uni_unstick:Get())
		or not Entity.IsAlive(hero) or hero_restricted(hero)
		or Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE1) or Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE2) then
		side.uni_watch = nil
		return false
	end
	local pos = Entity.GetAbsOrigin(hero)
	if w.goal and t < w.until_t then
		side.uni_unyield(t)
		local drive = (pos - w.goal):Length2D() > 65 and t >= (shared.dodge_until or 0) and t >= (shared.cog_until or 0)
		w.tick = drive and t or nil
		if drive and t >= w.next then
			w.next = t + 0.18
			run.last_move = nil
			move_to(w.goal, false)
		end
		return true
	end
	if w.goal or not w.base or (pos - w.base):Length2D() > 155 then
		w.base, w.since, w.goal, w.orders = pos, t, nil, 0
		return false
	end
	if t - w.since < 3.2 or w.orders < 6 then return false end
	w.since, w.orders = t, 0
	local dest = w.target
	if not dest or (dest - pos):Length2D() < 60 then dest = exit_spot(hero) end
	if not dest then return false end
	local a = math.atan(dest.y - pos.y, dest.x - pos.x)
	w.sign = -(w.sign or -1)
	for _, angle in ipairs({1.35, -1.35, 1.95, -1.95, 2.6, -2.6}) do
		local dir = a + angle * w.sign
		local x, y = pos.x + 320 * math.cos(dir), pos.y + 320 * math.sin(dir)
		if walkable(x, y, pos.z, pos.x, pos.y, t)
			and (not shared.danger_at or (shared.danger_at(x, y) or 0) <= 0) then
			w.goal, w.until_t, w.next, w.tick = Vector(x, y, pos.z), t + 0.9, t + 0.18, t
			run.last_move = nil
			side.uni_unyield(t)
			log("unicycle: wall detour", math.floor(x), math.floor(y))
			move_to(w.goal, false)
			return true
		end
	end
	return false
end

function ext.invoker_upgrade(hero, t)
	if not ui.fight:Get() or not ui.items:Get() or run.dialog
		or spot.active or shared.dc_spotlight_active or shared.dc_dodger_pending or t < (shared.dodge_until or 0)
		or (run.swing and t < (run.swing.release or 0)) or t < (run.next_order or 0) or hero_restricted(hero) then return false end
	local ok, _, delay = pcall(fight.invoker_pick_aghanim, hero, TAG)
	if not ok or not delay then return false end
	run.next_order, run.last_move = t + delay, nil
	return true
end

local function think(hero)
	if not Entity.IsAlive(hero) then
		set_task("dead")
		run.was_dead = true
		if ui.fight:Get() or ui.objectives:Get() then pick_revive(hero) end
		return
	end
	if run.was_dead then
		run.was_dead, run.revived, run.revive_cast, run.revive_step, run.revive_done_at, run.revive_target = false, now(), nil, 0, nil, nil
	end
	if fight.kk_ship_pending(hero, TAG) and (fight.busy(hero) or ext.ship_followup(hero)) then return end
	if ui.level:Get() and level_up(hero) then return end
	if outpost_chan_guard(hero) then return end
	if fight.busy(hero) then return end
	if run._is_invoker and ext.invoker_upgrade(hero, now()) then return end
	if fight.marci_pending(hero, now()) and ui.fight:Get() and not run.in_airlock and not run.dialog and not spot.active
		and not backstage_open() and not shared.dc_dodger_pending then
		local mctx = fight.context(hero, fight.enemies(hero, Entity.GetAbsOrigin(hero), 1350), nil, TAG, ext.enabled())
		local thrown, mcp = fight.marci_throw(hero, mctx, PILOT.spell_ok)
		if thrown then
			ext.pt_on_cast(hero, mcp or 0)
			run.next_order, run.last_move = now() + (mcp or 0) + 0.1, nil
			set_task("fight", "marci throw")
			return
		end
	end
	if ui.exp_tactics:Get() and ext.marci_follow(hero, now()) then return end
	if ui.fight:Get() and hero_key(hero):lower():find("legion_commander", 1, true) and not run.in_airlock and not run.dialog
		and not spot.active and not backstage_open() and not __hero_channel_like(hero) and not run.swing
		and not NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_SILENCED) and not NPC.IsStunned(hero) then
		local saved, lcp = fight.legion_rescue(hero, fight.context(hero, {}, nil, TAG, ext.enabled()), PILOT.spell_ok)
		if saved then
			ext.pt_on_cast(hero, lcp or 0)
			run.next_order, run.last_move = now() + (lcp or 0) + 0.1, nil
			return
		end
	end
	if ui.fight:Get() and fight.recall_chakram(hero, TAG, ext.enabled()) then
		log("recall chakram")
		return
	end
	if handle_dialog(hero) then return end
	if spot.final_quiet(hero, now()) then
		run.cog_chase, run.boss_path = nil, nil
		set_task("hold", "final result")
		return
	end
	if Entity.IsAlive(hero) and not run.in_airlock and not run.in_vestibule and not run.backstage_since and not run.boss_killed and not backstage_open()
		and ui.fight:Get() and not run.survive_boss
		and (wants("DefeatBoss") or next(run.objectives or {}) == nil or (shared.round_num or 0) >= 13)
		and now() - (run.last_order_t or 0) > 2 and not side.detect_kind(hero) and not sready.has_ready_mod(hero)
		and not spot.active and not shared.dc_spotlight_active and not spot.transition_wait(hero, now())
		and #fight.enemies(hero, Entity.GetAbsOrigin(hero), 3400) == 0 then
		local pos_w = Entity.GetAbsOrigin(hero)
		local step_w = spot.arena_center(hero, pos_w) or hint_spot(hero)
		if step_w and (step_w - pos_w):Length2D() > 120 then
			log("anti-afk watchdog: 2s without orders on a quiet boss room, stepping in")
			set_task("approach")
			walk_to(step_w, false)
			return
		end
	end
	if run.in_airlock then
		run.safe, run.hold = nil, nil
		if hero_key(hero):lower():find("largo", 1, true) ~= nil and ui.fight:Get() then
			fight.largo_rest(hero, TAG)
		end
		if not airlock_step(hero) then set_task("idle") end
	else
		stage_step(hero)
	end
end

