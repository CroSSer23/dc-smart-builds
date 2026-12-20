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

function fight.combo_order(hero)
	local idx = Entity.GetIndex(hero)
	local tc = os.clock()
	local c = fight._combo_order
	if c and c.idx == idx and tc < c.until_t then return c.out end
	local raw = fight.hero_spells(hero)
	local scored = {}
	for i, ab in ipairs(raw) do
		local summon = clone_spell(ab)
		local info = fight.spell_info(ab)
		local kind = info and info.kind or nil
		local phase
		if summon then
			phase = 2
		elseif kind == "save" or kind == "self" or kind == "buff" or kind == "shell" or kind == "toggle" or kind == "chakra" then
			phase = 3
		elseif kind == "unit" or kind == "edict" or kind == "flames" then
			phase = 5
		elseif kind == "around" or kind == "ground" or kind == "line" then
			phase = 6
		else
			phase = 4
		end
		local ab_nm = (Ability.GetName(ab) or ""):lower()
		if Ability.IsUltimate(ab) and not summon and kind ~= "buff" then phase = phase + 2 end
		if ab_nm:find("radiant_bind", 1, true) or ab_nm:find("cosmic_horrors", 1, true) then phase = 4 end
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
	if c and c.idx == idx and tc < c.until_t then return c.out end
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


function fight.recall_chakram(hero, tag, push)
	for _, pair in ipairs(CHAKRAMS) do
		local spot = chakram_spot[pair[1]]
		local back = spot and NPC.GetAbility(hero, pair[2])
		if back and not Ability.IsHidden(back) and ready(hero, back) then
			local hx, hy = origin(hero)
			local t_now = GameRules.GetGameTime()
			local thr = NPC.GetAbility(hero, pair[1])
			local thrown = thr and sent[Entity.GetIndex(thr)]
			fight._ch_empty = fight._ch_empty or {}
			local e_since = fight._ch_empty[pair[1]]
			if #fight.enemies(hero, spot, 300) > 0 or (e_since and t_now < e_since) then
				e_since = nil
			elseif not e_since then
				e_since = t_now
			end
			fight._ch_empty[pair[1]] = e_since
			local landed = not thrown or t_now < thrown or t_now - thrown >= 1.6
			local empty = e_since ~= nil and t_now - e_since >= 1.0 and landed
			local far = dist(hx, hy, spot.x, spot.y) > 1600
			local tch = NPC.GetAbility(hero, "shredder_timber_chain_dc") or NPC.GetAbility(hero, "shredder_timber_chain")
			local dry = NPC.GetMana(hero) < math.max(NPC.GetMaxMana(hero) * 0.15, (tch and (Ability.GetManaCost(tch) or 0) or 0) + 10)
			if empty or far or dry then
				Ability.CastNoTarget(back, false, push == true, true, tag)
				mark(back)
				chakram_spot[pair[1]] = nil
				fight._ch_empty[pair[1]] = nil
				return true
			end
		elseif back and Ability.IsHidden(back) then
			local throw = NPC.GetAbility(hero, pair[1])
			local thrown = throw and sent[Entity.GetIndex(throw)]
			local t_now = GameRules.GetGameTime()
			if not thrown or t_now < thrown or t_now - thrown > 3 then chakram_spot[pair[1]] = nil end
		end
	end
	return false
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
	STUNNED = Enum.ModifierState.MODIFIER_STATE_STUNNED,
	ATTACK_IMMUNE = Enum.ModifierState.MODIFIER_STATE_ATTACK_IMMUNE,
	WINDOW = 0.45,
	CAP = 32,
	MIN_DT = 0.032,
	last_t = -99,
	airlock_t = -99,
	armlet_toggle_t = -99,
	ext_armlet_next = 0,
	ext_armlet_cb = false,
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
	rd.ext_armlet_next = 0
	rd.ext_armlet_cb = false
	rd.next_cycle, rd.rearm, rd.guard_t = 0, nil, -99
	rd.hist = {}
	rd.spell_c = nil
end

function rd.ext_armlet_active(iname, t)
	local sh = rd.shared
	if sh and sh.ext_toggle_at and sh.ext_toggle_at[iname] then return true end
	if iname ~= "item_armlet" then return false end
	if t >= rd.ext_armlet_next then
		rd.ext_armlet_next = t + 3.0
		local found = false
		local cm = CallbacksManager
		if type(cm) == "table" and type(cm.callbacks_identifiers) == "table" then
			local ok, res = pcall(function()
				for _, slot in pairs(cm.callbacks_identifiers) do
					if type(slot) == "table" then
						for k in pairs(slot) do
							if type(k) == "string" and k:lower():find("armlet", 1, true) then
								return true
							end
						end
					end
				end
				return false
			end)
			if ok and res == true then found = true end
		end
		rd.ext_armlet_cb = found
	end
	return rd.ext_armlet_cb
end

function fight.ext_armlet_active(iname)
	return rd.ext_armlet_active(iname, GameRules.GetGameTime()) or rd.rearm ~= nil
end

