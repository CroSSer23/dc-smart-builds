do
	local golem = hb.golem
	hb.summon_target = {}

	function fight.book_units(hero, previous)
		local player = Players.GetLocal()
		local pid = player and Player.GetPlayerID and Player.GetPlayerID(player)
		local ids, count = {}, 0
		for _, npc in ipairs(fight.world()) do
			if npc ~= hero and (NPC.GetUnitName(npc) or ""):find("necronomicon", 1, true)
				and fight.is_my_summon(hero, npc, pid) then
				local id = Entity.GetIndex(npc)
				ids[id] = true
				if not previous or not previous[id] then count = count + 1 end
			end
		end
		return ids, count
	end

	function fight.spear_order(hero, npc, t, interval)
		if fight.has_relic(hero, "juxtapose") then
			hb.spear = {hero = hero, npc = npc, t = t, expires = t + math.max(0.82, math.min(1.8, interval + 0.32))}
		else
			hb.spear = nil
		end
	end

	function fight.spear_focus(hero, t)
		local s = hb.spear
		if not s or s.hero ~= hero or t < s.t or t > s.expires or not fight.has_relic(hero, "juxtapose") then return nil end
		return s.npc
	end

	local function spear_victim(hero, t, units)
		local target = fight.spear_focus(hero, t)
		if not target then return end
		for _, u in ipairs(units) do
			if u.npc == target and fight.i3_attackable(u) then return u end
		end
	end

	function fight.micro_summons(hero, ctx)
		if not hero or not ctx then return false end
		local hname = (NPC.GetUnitName(hero) or ""):lower()
		if hname:find("arc_warden", 1, true) and hb.arc_warden_micro_clone then
			hb.arc_warden_micro_clone(hero, ctx)
		end
		if not fight.summon_ui.enable:Get() then golem.reset() return false end
		local t = GameRules.GetGameTime()
		if t < hb.summon_micro_t then hb.summon_micro_t = -99 end
		if t - hb.summon_micro_t < 0.35 then return false end
		hb.summon_micro_t = t
		local player = ctx.player or Players.GetLocal()
		if not player then return false end
		local pid = Player.GetPlayerID and Player.GetPlayerID(player) or nil
		local base_units = ctx.attack_units or ctx.units or {}
		local base_focus = ctx.focus
		local mode = fight.summon_ui.focus:Get()
		local spear = mode == 0 and spear_victim(hero, t, base_units)
		local focus = fight.summon_focus
		if mode == 2 and focus and t >= focus.time and t - focus.time <= 4 then base_focus = focus end
		local roster
		for _, npc in ipairs(fight.world()) do
			if fight.is_my_summon(hero, npc, pid) then
				if golem.is(NPC.GetUnitName(npc)) then
					roster = roster or {}
					roster[#roster + 1] = npc
				else
					local sx, sy = origin(npc)
					local s_units = base_units
					if #s_units == 0 then
						s_units = fight.enemies(hero, Entity.GetAbsOrigin(npc), 1600)
					end
					if fight.nothl and fight.nothl.soul == npc then
						local near = fight.enemies(hero, Entity.GetAbsOrigin(npc), (NPC.GetAttackRange(npc) or 0) + (NPC.GetAttackRangeBonus(npc) or 0) + 50)
						if fight.pick_summon_focus(sx, sy, near, base_focus, mode) then s_units = near end
					end
					local tgt = fight.pick_summon_focus(sx, sy, s_units, base_focus, mode)
					local mirror = spear and NPC.IsIllusion(npc) and NPC.GetUnitName(npc) == NPC.GetUnitName(hero)
						and dist(sx, sy, spear.x, spear.y) <= 1250 and (not tgt or not tgt.prio_destroy)
					if mirror then tgt = spear end
					local nearby_book
					if #base_units > 0 and (not tgt or dist(sx, sy, tgt.x, tgt.y) > 1250)
						and (NPC.GetUnitName(npc) or ""):find("necronomicon", 1, true) and mode ~= 2 then
						local nearby = fight.enemies(hero, Entity.GetAbsOrigin(npc), 1000)
						nearby_book = fight.pick_summon_focus(sx, sy, nearby, nil, mode)
						tgt = nearby_book or tgt
					end
					if tgt and tgt.npc then
						local nidx = Entity.GetIndex(npc)
						local tidx = Entity.GetIndex(tgt.npc)
						local prev = hb.summon_target[nidx]
						if (not NPC.IsAttacking(npc)) or (prev ~= tidx and (mode ~= 0 or mirror or nearby_book or tgt.prio_destroy or tgt.big)) then
							local ok, sent = pcall(Player.AttackTarget, player, npc, tgt.npc, false, false, true, ctx.tag)
							if ok and sent ~= false then hb.summon_target[nidx] = tidx end
						end
					end
				end
			end
		end
		golem.refresh(hero, ctx, t, player, roster, mode, base_focus, base_units)
		return false
	end

	function fight.micro_summons_tick(hero, tag, push, danger_fn, items_enabled, run, allow_spell, allow_item)
		if not hero then return false end
		if fight.nothl and fight.nothl_save(hero, tag, push, allow_spell) then return false end
		local t = GameRules.GetGameTime()
		local hname = (NPC.GetUnitName(hero) or ""):lower()
		local is_aw = hname:find("arc_warden", 1, true) ~= nil
		if not fight.summon_ui.enable:Get() then
			if golem.units then golem.reset() end
			if not is_aw then return false end
		end
		local min_dt = is_aw and 0.06 or 0.35
		if t < (hb._tick_micro_t or -99) then hb._tick_micro_t = -99 end
		if golem.units and (t - (hb._tick_micro_t or -99) < min_dt or t - hb.summon_micro_t < 0.35) then
			golem.pulse(hero, t, run)
		end
		if t - (hb._tick_micro_t or -99) < min_dt then return false end
		hb._tick_micro_t = t
		local pos = Entity.GetAbsOrigin(hero)
		local units = pos and fight.enemies(hero, pos, 1800) or {}
		local focus = nil
		if #units > 0 and pos then
			focus = fight.pick_summon_focus(pos.x, pos.y, units, nil)
		end
		local ctx = {
			hero = hero,
			player = Players.GetLocal(),
			units = units,
			focus = focus,
			big = (focus and (focus.big or focus.hero)) or #units >= 4,
			hp = Entity.IsAlive(hero) and (Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))) or 0,
			mana = Entity.IsAlive(hero) and (NPC.GetMana(hero) / math.max(1, NPC.GetMaxMana(hero))) or 0,
			tag = tag or "dc_micro",
			items_enabled = items_enabled,
			golem_run = run,
			push = push == true,
			danger_fn = danger_fn,
			allow_spell = allow_spell,
			allow_item = allow_item,
			dodge_pending = rd.shared.dc_dodger_pending and true or false,
		}
		if is_aw and run and not (run.in_airlock or run.minigame or run.survive_boss or run.backstage_event)
			and not (run.objectives and run.objectives.Survive == false) then
			fight.set_combo_boss(ctx, nil, run.objectives and run.objectives.DefeatBoss == false, run.encounter)
		end
		return fight.micro_summons(hero, ctx)
	end
end
