local function inv_can_prepare(invoke, spell, mana, canon)
	local ok1, a = pcall(Ability.GetManaCost, invoke)
	if not spell then return canon == "invoker_sun_strike" and ok1 and type(a) == "number" and mana >= a + 100 end
	local ok2, b = pcall(Ability.GetManaCost, spell)
	return ok1 and ok2 and type(a) == "number" and type(b) == "number" and mana >= a + b
end

function fight.invoker_auto_orbs(hero, tag, push, allow_fn, plan)
	if not hero or not Entity.IsAlive(hero) then return false end
	local hname = (NPC.GetUnitName(hero) or ""):lower()
	if not hname:find("invoker", 1, true) then return false end
	inv_touch(Entity.GetIndex(hero), GameRules.GetGameTime())
	if invoker_mem.want or __hero_channel_like(hero) or NPC.HasState(hero, SILENCED) then return false end
	local t = GameRules.GetGameTime()
	if t - (invoker_mem.last_invoke_ok or -99) < 0.45 then return false end
	local orbs, lv = inv_orb_info(hero)
	local d_c, f_c, d_ab, f_ab = inv_slots(hero)
	local d_need = (not d_c) or d_c:find("empty", 1, true) ~= nil or (d_ab and inv_spell_cd(d_c, d_ab, t) > 2.0)
	local f_need = (not f_c) or f_c:find("empty", 1, true) ~= nil or (f_ab and inv_spell_cd(f_c, f_ab, t) > 2.0)
	if (d_need or f_need) and not inv_is_invis(hero) then
		local invoke_ab = inv_get_invoke(hero)
		if invoke_ab then
			local ok_cd, icd = pcall(Ability.GetCooldown, invoke_ab)
			local ok_ca, ica = pcall(Ability.IsCastable, invoke_ab, NPC.GetMana(hero) or 0)
			if ok_cd and (icd or 0) <= 0.05 and ok_ca and ica and not Ability.IsHidden(invoke_ab) then
				local PRE_ORDER = plan or { "invoker_chaos_meteor", "invoker_deafening_blast", "invoker_alacrity", "invoker_forge_spirit", "invoker_ice_wall", "invoker_cold_snap", "invoker_tornado", "invoker_emp", "invoker_sun_strike" }
				local mana = NPC.GetMana(hero) or 0
				for i = 1, #PRE_ORDER do
					local cand = PRE_ORDER[i]
					local cand_ab = inv_find_ability(hero, cand, d_c, f_c, d_ab, f_ab)
					if cand ~= "invoker_ghost_walk" and cand ~= d_c and cand ~= f_c
						and (cand_ab or cand == "invoker_sun_strike") and not invoker_mem.cast_broken[cand]
						and (not allow_fn or allow_fn(cand_ab and Ability.GetName(cand_ab) or cand .. "_dc") ~= false)
						and inv_can_prepare(invoke_ab, cand_ab, mana, cand)
						and inv_spell_cd(cand, cand_ab, t) <= 0.15
						and t >= (invoker_mem.fail_until[cand] or 0)
						and inv_recipe_learned(INVOKER_SPELLS[cand], lv) and inv_spell_allowed(cand, allow_fn) then
						inv_begin_invoke(hero, cand, t)
						fight.invoker_fast_tick(hero, tag, false)
						return true
					end
				end
			end
		end
	end
	if t - (invoker_mem.last_orb_at or -99) < 0.07 then return false end
	local desired
	local hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
	if t < (invoker_mem.wex_burst_until or 0) and lv.W > 0 then
		desired = "W"
	elseif inv_is_invis(hero) then
		if lv.W > 0 then desired = "W" end
	elseif NPC.IsAttacking(hero) and lv.E > 0 then
		desired = "E"
	elseif hp < 0.65 and lv.Q > 0 then
		desired = "Q"
	elseif NPC.IsRunning(hero) and lv.W > 0 then
		desired = "W"
	elseif lv.E > 0 then
		desired = "E"
	elseif lv.W > 0 then
		desired = "W"
	elseif lv.Q > 0 then
		desired = "Q"
	end
	if not desired or not orbs[desired] then return false end
	local cur = invoker_bar(hero)
	local same = 0
	for i = 1, #cur do if cur[i] == desired then same = same + 1 end end
	if same >= 3 then return false end
	if Ability.IsCastable(orbs[desired], NPC.GetMana(hero)) then
		if Ability.CastNoTarget(orbs[desired], false, false, true, tag or "dc_inv_orb") == false then return false end
		invoker_mem.last_orb_at = t
		return true
	end
	return false
end

function fight.invoker_drop_want()
	invoker_mem.want, invoker_mem.presses, invoker_mem.idx, invoker_mem.invoked_at, invoker_mem.orbs_done_at = nil, nil, 1, nil, nil
	invoker_mem.retries = 0
end

function fight.invoker_fast_tick(hero, tag, push)
	if not hero or not Entity.IsAlive(hero) then return false end
	local hname = (NPC.GetUnitName(hero) or ""):lower()
	if not hname:find("invoker", 1, true) then return false end
	local t = GameRules.GetGameTime()
	inv_touch(Entity.GetIndex(hero), t)
	local want = invoker_mem.want
	if not want then return false end
	local function fail_want(reason)
		local d_c, f_c = inv_slots(hero)
		local iab = inv_get_invoke(hero)
		local inm = iab and Ability.GetName(iab) or "nil"
		local ok_cd, icd = false, -1
		local ok_ca, ica = false, false
		if iab then
			ok_cd, icd = pcall(Ability.GetCooldown, iab)
			ok_ca, ica = pcall(Ability.IsCastable, iab, NPC.GetMana(hero) or 0)
		end
		local bar_s = table.concat(invoker_bar(hero), "")
		log("invoker invoke FAIL:", want:gsub("^invoker_", ""), "why=" .. tostring(reason),
			"d=" .. tostring(d_c), "f=" .. tostring(f_c), "inv=" .. tostring(inm),
			"cd=" .. string.format("%.1f", ok_cd and (icd or 0) or -1), "cast=" .. tostring(ok_ca and ica), "bar=" .. bar_s)
		if want ~= "invoker_sun_strike" and reason == "slot_timeout" and ok_cd and (icd or 0) > 0.5 and d_c == nil then
			invoker_mem.cast_broken[want] = true
		end
		invoker_mem.fail_until[want] = t + 6.0
		fight.invoker_drop_want()
		return false
	end
	if NPC.HasState(hero, SILENCED) or NPC.IsStunned(hero) or NPC.HasState(hero, HEXED) then
		fight.invoker_drop_want()
		return false
	end
	local d_c, f_c = inv_slots(hero)
	if d_c == want or f_c == want then
		fight.invoker_drop_want()
		invoker_mem.fail_until[want] = nil
		invoker_mem.last_invoke_ok = t
		return false
	end
	if t - (invoker_mem.pending_since or 0) > 1.45 then
		return fail_want("deadline")
	end
	if t < (invoker_mem.next_at or 0) then return true end
	local orbs, lv = inv_orb_info(hero)
	local recipe = INVOKER_SPELLS[want]
	if not recipe or not inv_recipe_learned(recipe, lv) then
		fight.invoker_drop_want()
		return false
	end
	local lat = inv_latency()
	if not invoker_mem.invoked_at then
		if invoker_mem.presses and invoker_mem.idx <= #invoker_mem.presses then
			local letter = invoker_mem.presses[invoker_mem.idx]
			local orb = orbs[letter]
			if orb and Ability.IsCastable(orb, NPC.GetMana(hero)) then
				if Ability.CastNoTarget(orb, false, false, true, tag or "dc_inv_orb") == false then
					invoker_mem.next_at = t + 0.04
					return true
				end
				invoker_mem.last_orb_at = t
				local is_last = (invoker_mem.idx == #invoker_mem.presses)
				local same_next = (not is_last) and (invoker_mem.presses[invoker_mem.idx + 1] == letter)
				invoker_mem.idx = invoker_mem.idx + 1
				invoker_mem.next_at = t + (is_last and 0.025 or (same_next and 0.036 or 0.018))
			else
				invoker_mem.next_at = t + 0.04
			end
			return true
		end
		if not invoker_bar_matches(invoker_bar(hero), recipe) then
			if not invoker_mem.orbs_done_at then
				invoker_mem.orbs_done_at = t
			end
			if t < invoker_mem.orbs_done_at + math.max(0.085, lat + 0.055) then
				return true
			end
			if (invoker_mem.retries or 0) < 2 then
				invoker_mem.retries = (invoker_mem.retries or 0) + 1
				invoker_mem.presses = invoker_presses_full(recipe)
				invoker_mem.idx = 1
				invoker_mem.orbs_done_at = nil
				invoker_mem.next_at = t
				return true
			end
			return fail_want("bar_mismatch")
		end
		local invoke_ab = inv_get_invoke(hero)
		local ok_cd, icd = false, 99
		local ok_ca, ica = false, false
		if invoke_ab then
			ok_cd, icd = pcall(Ability.GetCooldown, invoke_ab)
			ok_ca, ica = pcall(Ability.IsCastable, invoke_ab, NPC.GetMana(hero) or 0)
		end
		if not invoke_ab or not ok_cd or (icd or 0) > 0.05 or not (ok_ca and ica) then
			return fail_want("inv_uncastable")
		end
		if Ability.CastNoTarget(invoke_ab, false, false, true, tag or "dc_inv") == false then
			invoker_mem.next_at = t + 0.04
			return true
		end
		mark(invoke_ab)
		invoker_mem.invoked_at = t
		invoker_mem.next_at = t + math.max(0.08, lat + 0.05)
		return true
	end
	if t >= invoker_mem.invoked_at + math.max(0.32, lat * 2.5 + 0.18) then
		return fail_want("slot_timeout")
	end
	return true
end

fight.INVOKER_REFRESH = {"invoker_chaos_meteor", "invoker_deafening_blast", "invoker_emp", "invoker_tornado", "invoker_sun_strike", "invoker_ice_wall", "invoker_cold_snap"}

function fight.invoker_refresh(hero, ctx, mana)
	local t = GameRules.GetGameTime()
	local _, lv = inv_orb_info(hero)
	local spent, cost, follow = 0, 0, false
	for _, canon in ipairs(fight.INVOKER_REFRESH) do
		local ab = inv_find_ability(hero, canon)
		if ab and inv_recipe_learned(INVOKER_SPELLS[canon], lv) and not invoker_mem.cast_broken[canon] and inv_spell_allowed(canon)
			and inv_spell_cd(canon, ab, t) > 6 then
			spent = spent + 1
			if spent <= 2 then cost = cost + (Ability.GetManaCost(ab) or 0) end
			follow = follow or fight.refresh_followup(ctx, ab)
		end
	end
	return spent >= 3 and mana >= cost and follow
end

function fight.invoker_step(hero, ctx, allow_fn)
	local hname = (NPC.GetUnitName(hero) or ""):lower()
	if not hname:find("invoker", 1, true) then return false end
	if NPC.HasState(hero, SILENCED) or NPC.IsStunned(hero) or NPC.HasState(hero, HEXED) then return false end
	local t = GameRules.GetGameTime()
	inv_touch(Entity.GetIndex(hero), t)
	if ctx.tag == "dc_selfplay" then
		fight.i3_ctx(ctx)
		fight.i3_unit_intent(ctx)
	end

	local candidates = fight.invoker_plan(ctx)
	local escape = candidates == fight.INVOKER_ESCAPE_PLAN
	local quick = candidates == fight.INVOKER_PACK_PLAN and #(ctx.units or {}) < 6
	local want = invoker_mem.want
	if want then
		local keep = false
		for _, canon in ipairs(candidates) do
			if canon == want and inv_spell_allowed(canon, allow_fn) then
				local ab = inv_find_ability(hero, canon)
				keep = (ab ~= nil or canon == "invoker_sun_strike") and (not allow_fn or allow_fn(ab and Ability.GetName(ab) or canon .. "_dc") ~= false)
				break
			end
		end
		if not keep then
			fight.invoker_drop_want()
		end
	end
	if invoker_mem.want then
		if fight.invoker_fast_tick(hero, ctx.tag, ctx.push) then
			return "invoke", 0.03
		end
	end

	local _, lv = inv_orb_info(hero)
	local invoke_ab = inv_get_invoke(hero)
	local mana = NPC.GetMana(hero) or 0
	local inv_ready = false
	if invoke_ab then
		local ok_cd, icd = pcall(Ability.GetCooldown, invoke_ab)
		local ok_ca, ica = pcall(Ability.IsCastable, invoke_ab, mana)
		inv_ready = ok_cd and (icd or 0) <= 0.05 and ok_ca and ica and not Ability.IsHidden(invoke_ab)
	end

	local d_c, f_c, d_ab, f_ab = inv_slots(hero)
	local eval_ctx = ctx
	if ctx.boss_fight and not escape then
		eval_ctx = setmetatable({ units = { ctx.boss_u }, focus = ctx.boss_u }, { __index = ctx })
	end
	local best_canon, best_ab, best_in_slot, best_score = nil, nil, false, -1

	for i = 1, #candidates do
		local canon = candidates[i]
		local recipe = INVOKER_SPELLS[canon]
		if recipe and not invoker_mem.cast_broken[canon] and inv_recipe_learned(recipe, lv) and inv_spell_allowed(canon, allow_fn) then
			if t >= (invoker_mem.fail_until[canon] or 0) and t - (invoker_mem.cast_at[canon] or -99) >= 0.45 then
				local ab, in_slot = inv_find_ability(hero, canon, d_c, f_c, d_ab, f_ab)
				local can_use = false
				if in_slot and ab then
					local ok_r, rdy = pcall(ready, hero, ab)
					if ok_r then
						can_use = rdy == true
					else
						can_use = t >= (invoker_mem.cd_until[canon] or 0) and mana >= 100
					end
				elseif inv_ready then
					can_use = inv_spell_cd(canon, ab, t) <= 0.15 and inv_can_prepare(invoke_ab, ab, mana, canon)
				end
				if can_use and (not allow_fn or allow_fn(ab and Ability.GetName(ab) or canon .. "_dc") ~= false)
					and (not ab or fight.cast_window(ab, ctx)) then
					local ok_eval, sc = inv_eval_cast(hero, canon, ab, canon == "invoker_ghost_walk" and ctx or eval_ctx, false)
					if ok_eval and sc > 0 then
						local total = sc + (in_slot and 38 or 0)
						if quick and canon == "invoker_deafening_blast" then total = total + 22 end
						if total > best_score then
							best_canon, best_ab, best_in_slot, best_score = canon, ab, in_slot, total
						end
					end
				end
			end
		end
	end

	if not best_canon then
		if not escape then
			fight.invoker_auto_orbs(hero, ctx.tag, ctx.push, allow_fn, candidates)
		end
		return false
	end

	if best_in_slot and best_ab then
		local fired, cp = inv_eval_cast(hero, best_canon, best_ab, best_canon == "invoker_ghost_walk" and ctx or eval_ctx, true)
		if fired then
			if invoker_mem.cast_at[best_canon] == t then
				cp = math.max(cp or 0.05, Ability.GetCastPoint(best_ab, false) or Ability.GetCastPoint(best_ab, true) or 0)
			end
			log("invoker cast:", (best_canon:gsub("^invoker_", "")))
			return "cast", cp or 0.05
		end
		return false
	end

	local presses = inv_begin_invoke(hero, best_canon, t)
	log("invoker invoke:", best_canon:gsub("^invoker_", ""), "orbs=" .. tostring(#presses))
	fight.invoker_fast_tick(hero, ctx.tag, ctx.push)
	return "invoke", 0.03
end

