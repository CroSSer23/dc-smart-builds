function plates.blink_safe(dest, t)
	if shared.dc_dodger_pending or shared.dc_spotlight_active or t < (run.hazard_hold or 0) then return false end
	if not plates.grid_ok(dest.x, dest.y, dest.z) or (shared.blocked_at and shared.blocked_at(dest.x, dest.y, t)) then return false end
	if shared.hazard_off then return true end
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
	if t < (run.door_boost_at or 0) or t < (run.next_order or 0) or PILOT.yielding(t) then return false end
	if dist < 320 or dist > 1600 or NPC.IsStunned(hero) or NPC.IsChannellingAbility(hero) then return false end
	run.door_boost_at = t + 0.35
	local mana = NPC.GetMana(hero) or 0
	local function used(ab)
		run.door_boost_at = t + 1
		run.next_order = t + 0.1 + fight.cast_delay(ab, 0)
		log("door mobility", Ability.GetName(ab))
		set_task("backstage")
		return true
	end
	if ui.items:Get() and not NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_MUTED) then
		local dest = plates.door_through_pt(hero, goal, run.exit_route and run.exit_route.step or 0)
		local d = (dest - pos):Length2D()
		if d < 1150 and d > 300 and #fight.enemies(hero, dest, 360) == 0
			and not (shared.danger_at and (shared.danger_at(dest.x, dest.y) or 0) > 0) and plates.blink_safe(dest, t) then
			for _, nm in ipairs({"item_blink", "item_overwhelming_blink", "item_swift_blink", "item_arcane_blink"}) do
				local ab = NPC.GetItem(hero, nm, true)
				if ab and Entities.Contains(ab) and Ability.IsCastable(ab, mana) and d <= (Ability.GetCastRange(ab) or 0)
					and Ability.CastPosition(ab, dest, false, ext.enabled(), true, TAG) ~= false then
					fight.note_blink(hero, dest.x, dest.y)
					return used(ab)
				end
			end
		end
		for _, nm in ipairs({"item_phase_boots", "item_dc_boots_of_bearing", "item_boots_of_bearing", "item_ancient_janggo", "item_dc_mistwoods_striders", "item_spider_legs"}) do
			local ab = NPC.GetItem(hero, nm, true)
			if ab and Entities.Contains(ab) and not Ability.IsPassive(ab) and Ability.IsCastable(ab, mana) then
				Ability.CastNoTarget(ab, false, ext.enabled(), true, TAG)
				return used(ab)
			end
		end
	end
	if ui.fight:Get() and dist > 550 and not NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_SILENCED) then
		for _, nm in ipairs({"weaver_shukuchi", "windrunner_windrun", "dark_seer_surge"}) do
			local ab = NPC.GetAbility(hero, nm)
			if ab and Entities.Contains(ab) and not Ability.IsHidden(ab) and spell_user_enabled(ab) and Ability.IsCastable(ab, mana)
				and not fight.nether_ward(hero, hero, ab) then
				if nm == "dark_seer_surge" then Ability.CastTarget(ab, hero, false, ext.enabled(), true, TAG)
				else Ability.CastNoTarget(ab, false, ext.enabled(), true, TAG) end
				return used(ab)
			end
		end
	end
	return false
end

function plates.escort_live(hero)
	if carrying_crystal(hero) then return true end
	local v = run.escort_vip
	if not v or not Entities.Contains(v) or not Entity.IsAlive(v) then return false end
	if now() - (run.escort_since or 0) >= 90 then return false end
	return (Entity.GetAbsOrigin(v) - Entity.GetAbsOrigin(hero)):Length2D() <= 900
end

