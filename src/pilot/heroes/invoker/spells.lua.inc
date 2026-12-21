local invoker_mem = {
	hero = 0, want = nil, presses = nil, idx = 1, next_at = 0, invoked_at = nil,
	orbs_done_at = nil, retries = 0, pending_since = 0, last_seen = 0,
	meteor_at = -99, tornado_at = -99, last_invoke_ok = -99, last_orb_at = -99,
	wex_burst_until = 0, wall_turn_until = 0, forge_micro_at = 0, dumped = false,
	cast_at = {}, cd_until = {}, fail_until = {}, cast_broken = {}, ab_cache = nil, ab_cache_t = 0, ab_cache_h = 0,
	scepter_done = false, scepter_tries = 0, scepter_next_t = 0, shard_done = false, shard_tries = 0, shard_next_t = 0,
}

local INVOKER_DEFAULT_CD = {
	invoker_chaos_meteor    = 45,
	invoker_deafening_blast = 36,
	invoker_tornado         = 27,
	invoker_emp             = 27,
	invoker_sun_strike      = 24,
	invoker_ice_wall        = 23,
	invoker_cold_snap       = 18,
	invoker_alacrity        = 15,
	invoker_forge_spirit    = 27,
	invoker_ghost_walk      = 32,
}

local INVOKER_ORBS = { Q = "invoker_quas", W = "invoker_wex", E = "invoker_exort" }
local INVOKER_ORB_MODS = {
	Q = "modifier_invoker_quas_instance",
	W = "modifier_invoker_wex_instance",
	E = "modifier_invoker_exort_instance",
}
local INVOKER_SPELLS = {
	invoker_chaos_meteor    = { "E", "E", "W" },
	invoker_deafening_blast = { "Q", "W", "E" },
	invoker_tornado         = { "W", "W", "Q" },
	invoker_emp             = { "W", "W", "W" },
	invoker_sun_strike      = { "E", "E", "E" },
	invoker_ice_wall        = { "Q", "Q", "E" },
	invoker_cold_snap       = { "Q", "Q", "Q" },
	invoker_alacrity        = { "W", "W", "E" },
	invoker_forge_spirit    = { "E", "E", "Q" },
	invoker_ghost_walk      = { "Q", "Q", "W" },
}
fight.INVOKER_ALL_SPELLS = {
	"invoker_chaos_meteor", "invoker_deafening_blast", "invoker_tornado", "invoker_emp",
	"invoker_sun_strike", "invoker_ice_wall", "invoker_cold_snap", "invoker_alacrity",
	"invoker_forge_spirit", "invoker_ghost_walk",
}
fight.INVOKER_ESCAPE_PLAN = { "invoker_ghost_walk" }
fight.INVOKER_PACK_PLAN = {
	"invoker_ghost_walk", "invoker_tornado", "invoker_chaos_meteor", "invoker_emp",
	"invoker_deafening_blast", "invoker_ice_wall", "invoker_alacrity", "invoker_forge_spirit",
	"invoker_cold_snap", "invoker_sun_strike",
}
fight.INVOKER_SMALL_PLAN = { "invoker_ghost_walk", "invoker_alacrity", "invoker_forge_spirit", "invoker_cold_snap", "invoker_sun_strike" }

function fight.invoker_plan(ctx)
	if ctx.dodge_only or ctx.free_window then return fight.INVOKER_ESCAPE_PLAN end
	if ctx.boss_fight and not fight.boss_available(ctx.boss_u) then return fight.INVOKER_ESCAPE_PLAN end
	if ctx.boss_fight or fight.brawl or ctx.kiting or ctx.trapped or (ctx.hp or 1) < 0.55 then
		return fight.INVOKER_ALL_SPELLS
	end
	local n, major = 0, false
	for _, u in ipairs(ctx.units or {}) do
		if u.visible ~= false and not u.decoy and not u.attack_only and not u.prio_destroy and (u.hp or 1) > 0 then
			n = n + 1
			if n >= 3 then return fight.INVOKER_PACK_PLAN end
			if fight.elite(u) then major = true end
		end
	end
	if major then return fight.INVOKER_ALL_SPELLS end
	return fight.INVOKER_SMALL_PLAN
end

local function inv_reset_mem(hidx)
	invoker_mem.hero = hidx or 0
	invoker_mem.want, invoker_mem.presses, invoker_mem.idx = nil, nil, 1
	invoker_mem.next_at, invoker_mem.invoked_at, invoker_mem.orbs_done_at = 0, nil, nil
	invoker_mem.retries, invoker_mem.pending_since = 0, 0
	invoker_mem.meteor_at, invoker_mem.tornado_at = -99, -99
	invoker_mem.last_invoke_ok, invoker_mem.last_orb_at = -99, -99
	invoker_mem.wex_burst_until, invoker_mem.wall_turn_until, invoker_mem.forge_micro_at = 0, 0, 0
	invoker_mem.cast_at = {}
	invoker_mem.cd_until = {}
	invoker_mem.fail_until = {}
	invoker_mem.cast_broken = {}
	invoker_mem.dumped = false
	invoker_mem.ab_cache, invoker_mem.ab_cache_t, invoker_mem.ab_cache_h = nil, 0, 0
	invoker_mem.scepter_done, invoker_mem.scepter_tries, invoker_mem.scepter_next_t = false, 0, 0
	invoker_mem.shard_done, invoker_mem.shard_tries, invoker_mem.shard_next_t = false, 0, 0
	invoker_mem.shard_item, invoker_mem.shard_casts, invoker_mem.shard_retry = nil, 0, 0
	invoker_mem.plan, invoker_mem.plan_t = nil, -99
end

local function inv_touch(hidx, t)
	if invoker_mem.last_seen > t + 30 or invoker_mem.hero ~= hidx then
		inv_reset_mem(hidx)
	end
	invoker_mem.last_seen = t
end

local function inv_ab_name(ab)
	if not ab then return nil end
	local ok, nm = pcall(Ability.GetName, ab)
	if ok and type(nm) == "string" and nm ~= "" then return nm end
	if Entity.GetUnitName then
		local ok2, nm2 = pcall(Entity.GetUnitName, ab)
		if ok2 and type(nm2) == "string" and nm2 ~= "" then return nm2 end
	end
	if Entity.GetClassName then
		local ok3, nm3 = pcall(Entity.GetClassName, ab)
		if ok3 and type(nm3) == "string" and nm3 ~= "" then return nm3 end
	end
	return nil
end

local function inv_safe_cast_pos(hero, ab, pos, push, tag)
	if not fight.cast_route_ok(tag, ab, pos) then return false end
	local ok, acc = pcall(Ability.CastPosition, ab, pos, false, push, true, tag)
	if ok then return acc ~= false end
	local player = Players.GetLocal()
	if not player then return false end
	local ok2, acc2 = pcall(Player.PrepareUnitOrders, player, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_POSITION, nil, pos, ab,
		Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, hero, false, false, push, true, tag)
	return ok2 and acc2 ~= false
end

local function inv_safe_cast_target(hero, ab, target, push, tag)
	if fight.reflecting(hero, target) then return false end
	if not fight.cast_route_ok(tag, ab, Entity.GetAbsOrigin(target)) then return false end
	local ok, acc = pcall(Ability.CastTarget, ab, target, false, push, true, tag)
	if ok then return acc ~= false end
	local player = Players.GetLocal()
	if not player then return false end
	local ok2, acc2 = pcall(Player.PrepareUnitOrders, player, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_TARGET, target, Vector(0, 0, 0), ab,
		Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, hero, false, false, push, true, tag)
	return ok2 and acc2 ~= false
end


local function inv_valid_ab(ab)
	if not ab then return false end
	if Entity.IsAbility then
		local ok, res = pcall(Entity.IsAbility, ab)
		if not (ok and res) then return false end
	end
	local ok_c = pcall(Ability.GetCooldown, ab)
	return ok_c
end

local function inv_record_cast(canon, ab, t)
	invoker_mem.cast_at[canon] = t
	local cd_len = INVOKER_DEFAULT_CD[canon] or 20
	if inv_valid_ab(ab) then
		local ok, v = pcall(Ability.GetCooldownLength, ab)
		if ok and type(v) == "number" and v > 0 then cd_len = v end
	end
	invoker_mem.cd_until[canon] = t + math.max(1.5, cd_len * 0.72)
end

local function inv_get_invoke(hero)
	for _, n in ipairs({ "invoker_invoke", "invoker_invoke_dc" }) do
		local ab = NPC.GetAbility(hero, n)
		if inv_valid_ab(ab) and not Ability.IsHidden(ab) and (Ability.GetLevel(ab) or 0) > 0
			and (not Ability.IsActivated or Ability.IsActivated(ab) ~= false) then return ab end
	end
	local ab = NPC.GetAbilityByIndex(hero, 5)
	if inv_valid_ab(ab) then
		local nm = (Ability.GetName(ab) or ""):lower()
		if (nm == "invoker_invoke" or nm == "invoker_invoke_dc") and not Ability.IsHidden(ab)
			and (not Ability.IsActivated or Ability.IsActivated(ab) ~= false) then return ab end
	end
	return nil
end

local function inv_canon(name)
	if not name or name == "" then return nil end
	return name:lower():gsub("_dc$", "")
end

local function inv_latency()
	if NetChannel and NetChannel.GetAvgLatency then
		local ok, v = pcall(NetChannel.GetAvgLatency)
		if ok and type(v) == "number" and v >= 0 and v < 0.6 then return v end
	end
	return 0.045
end

local function invoker_bar(hero)
	local mods = NPC.GetModifiers(hero) or {}
	local entries = {}
	for i = 1, #mods do
		local m = mods[i]
		local mn = ((Modifier.GetName(m) or ""):lower():gsub("_dc_instance$", "_instance"):gsub("_instance_dc$", "_instance"))
		local letter
		if mn == INVOKER_ORB_MODS.Q then letter = "Q"
		elseif mn == INVOKER_ORB_MODS.W then letter = "W"
		elseif mn == INVOKER_ORB_MODS.E then letter = "E" end
		if letter then
			local ok_ct, ct = pcall(Modifier.GetCreationTime, m)
			entries[#entries + 1] = { l = letter, ct = (ok_ct and type(ct) == "number") and ct or i, idx = i }
		end
	end
	if #entries > 1 then
		table.sort(entries, function(a, b)
			if a.ct ~= b.ct then return a.ct < b.ct end
			return a.idx < b.idx
		end)
	end
	local list = {}
	local start_i = math.max(1, #entries - 2)
	for i = start_i, #entries do
		list[#list + 1] = entries[i].l
	end
	return list
end

local function invoker_bar_matches(bar, recipe)
	if not bar or #bar < 3 or not recipe then return false end
	local c = { Q = 0, W = 0, E = 0 }
	for i = #bar - 2, #bar do
		local o = bar[i]
		if o and c[o] ~= nil then c[o] = c[o] + 1 end
	end
	local r = { Q = 0, W = 0, E = 0 }
	for i = 1, 3 do r[recipe[i]] = r[recipe[i]] + 1 end
	return c.Q == r.Q and c.W == r.W and c.E == r.E
end

local function invoker_presses_full(recipe)
	local a, b, c = recipe[1], recipe[2], recipe[3]
	if a == b and b ~= c then return { a, c, b } end
	if b == c and a ~= b then return { b, a, c } end
	return { a, b, c }
end

local function invoker_minimal_orbs(cur, recipe)
	local need = { Q = 0, W = 0, E = 0 }
	for i = 1, 3 do need[recipe[i]] = need[recipe[i]] + 1 end
	local match_tail = 0
	for k = 3, 1, -1 do
		if k <= #cur then
			local tc = { Q = 0, W = 0, E = 0 }
			local ok = true
			for i = #cur - k + 1, #cur do
				local o = cur[i]
				if not o or not tc[o] then ok = false; break end
				tc[o] = tc[o] + 1
				if tc[o] > need[o] then ok = false; break end
			end
			if ok then match_tail = k; break end
		end
	end
	if match_tail == 0 then return invoker_presses_full(recipe) end
	local rem = { Q = need.Q, W = need.W, E = need.E }
	for i = #cur - match_tail + 1, #cur do
		local o = cur[i]
		rem[o] = rem[o] - 1
	end
	local presses = {}
	for i = 1, 3 do
		local o = recipe[i]
		if rem[o] > 0 then
			presses[#presses + 1] = o
			rem[o] = rem[o] - 1
		end
	end
	return presses
end

local function inv_begin_invoke(hero, canon, t)
	local presses = invoker_minimal_orbs(invoker_bar(hero), INVOKER_SPELLS[canon])
	invoker_mem.want = canon
	invoker_mem.presses = presses
	invoker_mem.idx = 1
	invoker_mem.invoked_at = nil
	invoker_mem.orbs_done_at = nil
	invoker_mem.retries = 0
	invoker_mem.pending_since = t
	invoker_mem.next_at = t
	return presses
end

local function inv_orb_info(hero)
	local orbs, lv = {}, { Q = 0, W = 0, E = 0 }
	for letter, aname in pairs(INVOKER_ORBS) do
		local ab = NPC.GetAbility(hero, aname) or NPC.GetAbility(hero, aname .. "_dc")
		if inv_valid_ab(ab) then
			orbs[letter] = ab
			lv[letter] = Ability.GetLevel(ab) or 0
		end
	end
	return orbs, lv
end

local function inv_recipe_learned(recipe, lv)
	for i = 1, 3 do
		if (lv[recipe[i]] or 0) <= 0 then return false end
	end
	return true
end

local function inv_slots(hero)
	local function slot(ab)
		if not ab then return nil end
		local ok, hidden = pcall(Ability.IsHidden, ab)
		if ok and hidden then return nil end
		return inv_canon(inv_ab_name(ab))
	end
	local d_ab, f_ab = NPC.GetAbilityByIndex(hero, 3), NPC.GetAbilityByIndex(hero, 4)
	local d_c = slot(d_ab)
	local f_c = slot(f_ab)
	if not (d_c and INVOKER_SPELLS[d_c]) or not (f_c and INVOKER_SPELLS[f_c]) then
		for i = 0, 23 do
			if i ~= 3 and i ~= 4 then
				local a = NPC.GetAbilityByIndex(hero, i)
				if a then
					local ok_h, hid = pcall(Ability.IsHidden, a)
					if not (ok_h and hid) then
						local c = inv_canon(inv_ab_name(a))
						if c and INVOKER_SPELLS[c] and c ~= d_c and c ~= f_c then
							if not (d_c and INVOKER_SPELLS[d_c]) then
								d_c, d_ab = c, a
							elseif not (f_c and INVOKER_SPELLS[f_c]) then
								f_c, f_ab = c, a
							end
						end
					end
				end
			end
		end
	end
	return d_c, f_c, d_ab, f_ab
end

local function inv_find_ability(hero, canon, d_c, f_c, d_ab, f_ab)
	if d_c == nil and d_ab == nil then d_c, f_c, d_ab, f_ab = inv_slots(hero) end
	if d_c == canon and d_ab then return d_ab, true, 3 end
	if f_c == canon and f_ab then return f_ab, true, 4 end
	local ab = NPC.GetAbility(hero, canon) or NPC.GetAbility(hero, canon .. "_dc")
	if inv_valid_ab(ab) then return ab, false, nil end
	local hidx = Entity.GetIndex(hero)
	local tc = os.clock()
	if invoker_mem.ab_cache_h ~= hidx or tc >= invoker_mem.ab_cache_t then
		local map = {}
		for i = 0, 23 do
			local a = NPC.GetAbilityByIndex(hero, i)
			if inv_valid_ab(a) then
				local c = inv_canon(Ability.GetName(a))
				if c and INVOKER_SPELLS[c] then map[c] = a end
			end
		end
		if Abilities and Abilities.GetAll then
			local ok_all, all_abs = pcall(Abilities.GetAll)
			if ok_all and type(all_abs) == "table" then
				for i = 1, #all_abs do
					local a = all_abs[i]
					if a and Entity.GetOwner(a) == hero and inv_valid_ab(a) then
						local c = inv_canon(inv_ab_name(a))
						if c and INVOKER_SPELLS[c] and not map[c] then
							map[c] = a
						end
					end
				end
			end
		end
		invoker_mem.ab_cache, invoker_mem.ab_cache_t, invoker_mem.ab_cache_h = map, tc + 1.5, hidx
	end
	local cached = invoker_mem.ab_cache and invoker_mem.ab_cache[canon] or nil
	if inv_valid_ab(cached) then return cached, false, nil end
	return nil, false, nil
end

local function inv_spell_cd(canon, ab, t)
	if ab and inv_valid_ab(ab) then
		local ok, cd = pcall(Ability.GetCooldown, ab)
		if ok and type(cd) == "number" then
			if cd > 0.15 then
				invoker_mem.cd_until[canon] = t + cd
			elseif cd <= 0.05 and t - (invoker_mem.cast_at[canon] or -99) > 1.0 then
				invoker_mem.cd_until[canon] = 0
			end
			return cd
		end
	end
	return math.max(0, (invoker_mem.cd_until[canon] or 0) - t)
end

local function inv_spell_allowed(canon, allow_fn)
	if allow_fn then
		if allow_fn(canon) == false then return false end
		return true
	end
	return fight.spell_on(canon) and fight.spell_on(canon .. "_dc")
end

local function inv_is_invis(hero)
	return NPC.HasModifier(hero, "modifier_invoker_ghost_walk_self")
		or NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_INVISIBLE)
end

local function inv_has_quas_scepter(hero, iw_ab)
	if not hero or not NPC.HasScepter(hero) then return false end
	if iw_ab then
		local vcr = Ability.GetLevelSpecialValueFor(iw_ab, "vector_cast_range", 1) or 0
		if vcr > 0 then return true end
		local ok_b, beh = pcall(Ability.GetBehavior, iw_ab, false)
		local vb = Enum and Enum.AbilityBehavior and Enum.AbilityBehavior.DOTA_ABILITY_BEHAVIOR_VECTOR_TARGETING
		if ok_b and type(beh) == "number" and type(vb) == "number" and vb > 0 and has(beh, vb) then
			return true
		end
	end
	return false
end

local function inv_has_cataclysm(hero, ss_ab)
	if not hero or not NPC.HasScepter(hero) or not ss_ab then return false end
	if (Ability.GetLevelSpecialValueFor(ss_ab, "cataclysm_count", 1) or 0) > 0 then return true end
	local beh = Ability.GetBehavior(ss_ab, false) or Ability.GetBehavior(ss_ab) or 0
	return has(beh, B_UNIT)
end

local function inv_hero_forward(hero)
	local ok, rot = pcall(Entity.GetRotation, hero)
	if ok and rot and rot.GetForward then
		local ok_f, fwd = pcall(rot.GetForward, rot)
		if ok_f and fwd then
			local len = math.sqrt(fwd.x * fwd.x + fwd.y * fwd.y)
			if len > 0.001 then return fwd.x / len, fwd.y / len end
		end
	end
	return nil, nil
end

local function inv_clamp_pos(hx, hy, tx, ty, max_r, z)
	local dx, dy = tx - hx, ty - hy
	local d = math.sqrt(dx * dx + dy * dy)
	if max_r > 0 and d > max_r and d > 1 then
		return Vector(hx + dx / d * max_r, hy + dy / d * max_r, z)
	end
	return Vector(tx, ty, z)
end

local function inv_count_forged(hero)
	local team = Entity.GetTeamNum(hero)
	local player = Players.GetLocal()
	local pid = player and Player.GetPlayerID and Player.GetPlayerID(player)
	local list = {}
	for _, npc in ipairs(fight.world()) do
		if npc ~= hero and Entity.IsAlive(npc) and Entity.GetTeamNum(npc) == team then
			local nm = (NPC.GetUnitName(npc) or ""):lower()
			if nm:find("forged_spirit", 1, true) and fight.is_my_summon(hero, npc, pid) then
				list[#list + 1] = npc
			end
		end
	end
	return list
end

