function fight.items_in_order(hero, allowed)
	local list = {}
	for _, slot in ipairs({0, 1, 2, 3, 4, 5, 16}) do
		local item = NPC.GetItemByIndex(hero, slot)
		if item then
			local spec, name = fight.item_spec(item)
			if spec and name and allowed(name, spec) then
				list[#list + 1] = {item = item, rank = ROLE_RANK[spec.role] or 5, slot = slot}
			end
		end
	end
	table.sort(list, function(a, b)
		if a.rank ~= b.rank then return a.rank < b.rank end
		return a.slot < b.slot
	end)
	local out = {}
	for i, e in ipairs(list) do out[i] = e.item end
	return out
end

fight.COMBO_DEBUFFS = {
	"maledict", "ancient_seal", "vacuum", "hunters_boomerang", "venomous_gale", "noxious_plague", "gladiators_unite",
	"berserkers_call", "lil_shredder", "solar_flare", "the_calling", "spectral_blast", "amplify_damage", "decrepify",
	"radiant_bind", "cosmic_horrors",
}

local function live_spells(c, idx, tc)
	if not c or c.idx ~= idx or tc >= c.until_t then return false end
	for _, ab in ipairs(c.out) do
		if not fight.is_ab(ab) then return false end
	end
	return true
end

function fight.combo_order(hero)

	local idx = Entity.GetIndex(hero)
	local tc = os.clock()
	local c = fight._combo_order
	if live_spells(c, idx, tc) then return c.out end
	local raw = fight.hero_spells(hero)
	local scored = {}
	for i, ab in ipairs(raw) do
		local summon = clone_spell(ab)
		local info = fight.spell_info(ab)
		local kind = info and info.kind or nil
		local ab_nm = (Ability.GetName(ab) or ""):lower()
		local is_debuff = false
		for _, key in ipairs(fight.COMBO_DEBUFFS) do
			if ab_nm:find(key, 1, true) then is_debuff = true break end
		end
		local phase
		if summon then
			phase = 2
		elseif kind == "save" or kind == "self" or kind == "buff" or kind == "shell" or kind == "toggle" or kind == "chakra" then
			phase = 3
		elseif is_debuff then
			phase = 4
		elseif kind == "unit" or kind == "edict" or kind == "flames" then
			phase = 5
		elseif kind == "around" or kind == "ground" or kind == "line" then
			phase = 6
		else
			phase = 5
		end
		if Ability.IsUltimate(ab) and not summon and kind ~= "buff" and not is_debuff then phase = phase + 2 end
		scored[#scored + 1] = {ab = ab, phase = phase, i = i}
	end
	table.sort(scored, function(a, b)
		if a.phase ~= b.phase then return a.phase < b.phase end
		return a.i < b.i
	end)
	local flat = {}
	for _, e in ipairs(scored) do flat[#flat + 1] = e.ab end
	fight._combo_order = {idx = idx, until_t = tc + 0.5, out = flat}
	return flat
end

function fight.hero_spells(hero)
	local idx = Entity.GetIndex(hero)
	local tc = os.clock()
	local c = fight._hspells
	if live_spells(c, idx, tc) then return c.out end
	local out = {}
	for i = 0, 23 do
		local ab = NPC.GetAbilityByIndex(hero, i)
		if ab and fight.is_ab(ab) then
			local ok_n, name = pcall(Ability.GetName, ab)
			if ok_n and type(name) == "string" and not name:find("^special_bonus") and not name:find("^seasonal_") and not Ability.IsAttributes(ab) and not fight.skipped(name)
				and not (Ability.IsInnate(ab) and Ability.IsHidden(ab)) then
				local dflags = Ability.GetBehavior(ab, false) or Ability.GetBehavior(ab) or 0
				local has_active = has(dflags, B_NO_TARGET) or has(dflags, B_POINT) or has(dflags, B_UNIT) or has(dflags, B_TOGGLE)
				local is_pass = Ability.IsPassive(ab, false) and not has_active
				if not is_pass and (not has(dflags, B_HIDDEN) or not Ability.IsHidden(ab)) then
					out[#out + 1] = ab
				end
			end
		end
	end
	fight._hspells = {idx = idx, until_t = tc + 0.2, out = out}
	return out
end


function fight.busy(hero)
	if __hero_channel_like(hero) then return true end
	if NPC.HasModifier(hero, "modifier_spirit_breaker_charge_of_darkness")
		or NPC.HasModifier(hero, "modifier_spirit_breaker_charge_of_darkness_dc") then return true end
	for i = 0, 15 do
		local ab = NPC.GetAbilityByIndex(hero, i)
		if ab and fight.is_ab(ab) and Ability.IsInAbilityPhase(ab) then return true end
	end
	return false
end

fight.dist = dist
fight.origin = origin
fight.motion = motion

local rd = {
	shared = __require("assets.dc_shared"),
	ROOTED = Enum.ModifierState.MODIFIER_STATE_ROOTED,
	DISARMED = Enum.ModifierState.MODIFIER_STATE_DISARMED,
	WINDOW = 0.45,
	CAP = 32,
	MIN_DT = 0.032,
	last_t = -99,
	airlock_t = -99,
	armlet_toggle_t = -99,
	hist = {},
	spell_c = nil,
}

rd.DISPEL_SPELLS = {"press_the_attack", "aphotic_shield", "fortunes_end"}
rd.SELF_SAVE_SPELLS = {
	"shallow_grave", "false_promise", "time_lapse", "enrage",
	"shadow_dance", "fates_edict", "press_the_attack", "frost_shield",
	"shadow_wave", "snakekiss", "reactive_tazer", "windrun",
	"resonant_pulse", "blade_fury", "blur", "guardian_angel", "cold_embrace",
}
rd.TEAM_SAVE_SPELLS = {
	"shallow_grave", "false_promise", "fates_edict", "frost_shield",
	"press_the_attack", "shadow_wave", "snakekiss", "reactive_tazer",
	"battle_hunger", "cold_embrace", "guardian_angel", "bodyguard",
	"voodoo_restoration", "solar_guardian",
}

function rd.reset()
	rd.last_t = -99
	rd.airlock_t = -99
	rd.cast_hero, rd.cast_at, rd.cast_until = nil, nil, 0
	rd.armlet_toggle_t = -99
	rd.next_cycle, rd.rearm, rd.guard_hero = 0, nil, nil
	rd.hist = {}
	rd.spell_c = nil
	rd.wind_owner, rd.wind_at, rd.wind_next = nil, nil, nil
	if rd.shared then rd.shared.ally_cyclone_until = nil end
	rd.box = {samples = {}}
end

function rd.ext_armlet_active(iname, t)
	local sh = rd.shared
	local last = sh and sh.ext_toggle_at and sh.ext_toggle_at[iname]
	return last ~= nil and t >= last and t - last < 1.5
end

function fight.ext_armlet_active(iname)
	return rd.ext_armlet_active(iname, GameRules.GetGameTime()) or rd.rearm ~= nil
end

