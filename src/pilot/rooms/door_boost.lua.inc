function plates.blink_safe(dest, t)
	if shared.dc_dodger_pending or shared.dc_spotlight_active or t < (run.hazard_hold or 0) then return false end
	if not plates.grid_ok(dest.x, dest.y, dest.z) or (shared.blocked_at and shared.blocked_at(dest.x, dest.y, t)) then return false end
	local hz = __require("assets.dc_hazard")
	local function imminent(h, time)
		return h.sh ~= "tracking" and time <= 0.60
	end
	for _, dt in ipairs({0.12, 0.22}) do
		local q = hz.query(dest.x, dest.y, t + dt, imminent, 36)
		if q.outside_safe or q.danger > 0 then return false end
	end
	return true
end

function plates.door_boost(hero, pos, goal, dist, t)
	if not (hero and Entity.IsAlive(hero) and not NPC.IsStunned(hero)) or shared.dc_dodger_pending
		or shared.dc_spotlight_active or t < (shared.dodge_until or 0) then return false end
	local through_pt = plates.door_through_pt(hero, goal, run.exit_route and run.exit_route.step or 0)
	local is_stalled = stalled(pos, goal, 1.2)
	local mana = NPC.GetMana(hero) or 0
	local cb = ext.enabled()
	if ui.items:Get() and not NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_MUTED) then
		if dist >= 320 and through_pt and (through_pt - pos):Length2D() <= 1150 then
			for _, nm in ipairs({"item_blink", "item_overwhelming_blink", "item_swift_blink", "item_arcane_blink"}) do
				local ab = NPC.GetItem(hero, nm, true)
				if ab and Ability.IsCastable(ab, mana) and (Ability.GetCooldown(ab) or 0) <= 0.05
					and spot.landing_safe(hero, through_pt.x, through_pt.y, 0.12, false, true)
					and Ability.CastPosition(ab, through_pt, false, cb, true, TAG) ~= false then
					fight.note_blink(hero, through_pt.x, through_pt.y)
					log("door mobility", nm)
					return true
				end
			end
		end
		if dist > 120 or is_stalled then
			if dist >= 280 and (is_stalled or dist >= 500) then
				local fb = NPC.GetItem(hero, "item_dc_force_boots", true) or NPC.GetItem(hero, "item_force_boots", true)
				if fb and Ability.IsCastable(fb, mana) then
					local ok_r, rot = pcall(Entity.GetRotation, hero)
					local fwd = ok_r and rot and rot.GetForward and rot:GetForward() or nil
					if fwd and through_pt then
						local dx, dy = through_pt.x - pos.x, through_pt.y - pos.y
						local dl = math.max(1, math.sqrt(dx * dx + dy * dy))
						local fl = math.max(0.001, math.sqrt(fwd.x * fwd.x + fwd.y * fwd.y))
						local dc = Ability.GetName(fb) == "item_dc_force_boots"
						local lvl = math.max(1, Ability.GetLevel(fb) or 1)
						local len = Ability.GetLevelSpecialValueFor(fb, "push_length", lvl) or 0
						if len <= 0 then len = Ability.GetLevelSpecialValueFor(fb, "push_distance", lvl) or 0 end
						local duration = Ability.GetLevelSpecialValueFor(fb, "push_duration", lvl) or 0
						if len <= 0 then len = dc and 750 or 600 end
						if duration <= 0 then duration = dc and 0.50 or 0.40 end
						if (dx * fwd.x + dy * fwd.y) / (dl * fl) >= 0.82
							and spot.landing_safe(hero, pos.x + fwd.x * len / fl, pos.y + fwd.y * len / fl, duration) then
							local flags = Ability.GetBehavior(fb, false) or 0
							local sent
							if flags % 16 >= 8 then
								sent = Ability.CastTarget(fb, hero, false, cb, true, TAG) ~= false
							elseif flags % 8 >= 4 then
								sent = Ability.CastNoTarget(fb, false, cb, true, TAG) ~= false
							end
							if sent then
								log("door mobility", Ability.GetName(fb), is_stalled and "stalled" or string.format("d=%.0f", dist))
								return true
							end
						end
					end
				end
			end
			for _, nm in ipairs({"item_phase_boots", "item_dc_boots_of_bearing", "item_boots_of_bearing", "item_ancient_janggo", "item_dc_mistwoods_striders", "item_spider_legs"}) do
				local sb = NPC.GetItem(hero, nm, true)
				if sb and not Ability.IsPassive(sb) and Ability.IsCastable(sb, mana) and not fight.item_buff_active(hero, sb) then
					if Ability.CastNoTarget(sb, false, cb, true, TAG) ~= false then return false end
				end
			end
			if fight.shukuchi(hero, TAG, cb) then return false end
		end
	end
	if ui.fight:Get() and not NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_SILENCED) and (dist > 200 or is_stalled) then
		for _, nm in ipairs({"windrunner_windrun_dc", "windrunner_windrun", "hoodwink_scurry", "spirit_breaker_bulldoze", "dark_seer_surge_dc", "dark_seer_surge"}) do
			local ab = NPC.GetAbility(hero, nm)
			if nm == "hoodwink_scurry" and NPC.HasModifier(hero, "modifier_hoodwink_scurry_active") then ab = nil end
			if ab and (Ability.GetLevel(ab) or 0) > 0 and not Ability.IsHidden(ab) and spell_user_enabled(ab)
				and Ability.IsCastable(ab, mana) and not fight.nether_ward(hero, hero, ab) then
				if nm:find("surge", 1, true) then Ability.CastTarget(ab, hero, false, cb, true, TAG)
				else Ability.CastNoTarget(ab, false, cb, true, TAG) end
				break
			end
		end
	end
	return false
end

