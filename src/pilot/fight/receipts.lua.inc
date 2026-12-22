function fight.item_receipt_id(it, target)
	local name = Ability.GetName(it)
	if name == "item_mjollnir" or name == "item_dc_mjollnir" then return -1 - Entity.GetIndex(target) end
	return Entity.GetIndex(it) * 65536 + Entity.GetIndex(target)
end

local function receipt_charges(item)
	if Ability.GetCurrentCharges then
		local ok, n = pcall(Ability.GetCurrentCharges, item)
		if ok and type(n) == "number" and n > 0 then return n end
	end
	return item_charges(item)
end

function fight.item_receipt(item, target, duration)
	return {item = item, unit = target, at = GameRules.GetGameTime(), duration = duration,
		count = receipt_charges(item), cooldown = Ability.GetCooldown(item) or 0}
end

function fight.item_active_on(unit, item)
	local key = fight.item_receipt_id(item, unit)
	local row = fight._receipts[key]
	if fight.item_buff_active(unit, item) then
		if row then fight._receipts[key] = nil end
		return true
	end
	if not row or row.unit ~= unit or (key >= 0 and row.item ~= item) then return false end
	local dt = GameRules.GetGameTime() - row.at
	if dt < 0 or dt >= row.duration then fight._receipts[key] = nil return false end
	if row.spent then return true end
	if Entity.IsEntity(row.item)
		and ((Ability.GetCooldown(row.item) or 0) > row.cooldown + 0.05 or receipt_charges(row.item) < row.count) then
		row.spent = true
		return true
	end
	if dt < 0.7 then return true end
	fight._receipts[key] = nil
	return false
end

function fight.item_sprint(item, beh, ctx)
	local hero = ctx.hero
	if not has(beh, B_NO_TARGET) or has(beh, B_UNIT) or has(beh, B_POINT) or has(beh, B_TOGGLE)
		or (not has(beh, 2048) and (Ability.GetCastPoint and Ability.GetCastPoint(item) or 0) > 0)
		or ctx.in_airlock or ctx.minigame or NPC.IsStunned(hero)
		or (not ctx.sprint_move and #ctx.units == 0 and not NPC.IsRunning(hero) and not NPC.IsAttacking(hero))
		or fight.item_active_on(hero, item) or fight.busy(hero) then return false end
	local duration = special(item, {"sprint_duration", "duration", "active_duration"})
	local row = fight.item_receipt(item, hero, duration > 0 and duration or 4)
	if ctx.double_order then
		if not ctx.double_order(item) then return false end
	elseif Ability.CastNoTarget(item, false, ctx.push == true, true, ctx.tag) == false then return false end
	fight._receipts[fight.item_receipt_id(item, hero)] = row
	mark(item)
	return true
end

function fight.static_charge(item, beh, ctx)
	if not has(beh, B_UNIT) or ctx.dodge_only or ctx.dodge_pending or ctx.exit_rush or ctx.spotlight then return false end
	local hero, t = ctx.hero, GameRules.GetGameTime()
	local hx, hy = origin(hero)
	local range = Ability.GetCastRange(item) or 0
	range = (range > 0 and range or 800) + (NPC.GetCastRangeBonus(hero) or 0)
	local team = Entity.GetTeamNum(hero)
	local cands, by_id = {}, {}
	local function consider(a)
		if not (a and Entity.IsEntity(a) and Entity.IsAlive(a)) or Entity.IsDormant(a) or Entity.GetTeamNum(a) ~= team
			or NPC.IsIllusion(a) or NPC.HasState(a, INVULNERABLE) or NPC.HasState(a, OUT_OF_GAME) then return end
		local id = Entity.GetIndex(a)
		if by_id[id] then return end
		local x, y = origin(a)
		local c = {npc = a, x = x, y = y, blocked = dist(hx, hy, x, y) > range or fight.item_active_on(a, item), score = 0}
		cands[#cands + 1] = c
		by_id[id] = c
	end
	consider(hero)
	for _, a in ipairs(fight.heroes()) do
		if a ~= hero then consider(a) end
	end
	local confirmed = __require("assets.dc_shared").static_hits
	if confirmed then
		for id, hit in pairs(confirmed) do
			if t < hit.at or t - hit.at > 0.9 then
				confirmed[id] = nil
			else
				local c = by_id[hit.target_id]
				if c and c.npc == hit.unit then c.score = c.score + 13 end
			end
		end
	end
	for _, u in ipairs(ctx.units) do
		local e = u.npc
		local hit = e and confirmed and confirmed[Entity.GetIndex(e)]
		if e and Entity.IsEntity(e) and Entity.IsAlive(e) and not Entity.IsDormant(e)
			and Entity.GetTeamNum(e) ~= team and u.x and u.y and not (hit and hit.source == e) then
			local attacking = NPC.IsAttacking(e)
			local reach = math.min(1200, math.max(145, u.reach or NPC.GetAttackRange(e) or 0)) + 72
			local fx, fy
			if attacking then
				local ok, rot = pcall(Entity.GetRotation, e)
				if ok and rot and rot.GetForward then
					local okf, f = pcall(rot.GetForward, rot)
					if okf and f then fx, fy = f.x, f.y end
				end
			end
			local victim, conf, value
			for _, a in ipairs(cands) do
				local dx, dy = a.x - u.x, a.y - u.y
				local d = math.sqrt(dx * dx + dy * dy)
				if d <= reach + 80 then
					local dot = (not fx or d < 5) and 1 or (dx * fx + dy * fy) / d
					local closing = (u.vx or 0) * dx + (u.vy or 0) * dy > 65 * d
					local strength
					if attacking and d <= reach and dot >= 0.76 then
						strength = 10
					elseif not attacking and (d <= math.min(335, reach) or closing) then
						strength = 2.8
					end
					if strength then
						local w = strength + dot * 3 - d / reach + (closing and 0.3 or 0)
						if not conf or w > conf then victim, conf, value = a, w, strength end
					end
				end
			end
			if victim then victim.score = victim.score + value * ((u.big or u.caster_boss or u.hero) and 1.65 or 1) end
		end
	end
	local pick, high
	for _, a in ipairs(cands) do
		local s = a.score + math.max(0, 1 - Entity.GetHealth(a.npc) / math.max(1, Entity.GetMaxHealth(a.npc))) * 1.5
		if not a.blocked and a.score >= 2.5 and (not high or s > high)
			and fight.cast_route_ok(ctx.tag, item, Entity.GetAbsOrigin(a.npc)) then pick, high = a.npc, s end
	end
	if not pick then return false end
	local duration = special(item, {"static_duration", "static_charge_duration", "duration"})
	local row = fight.item_receipt(item, pick, duration > 0 and duration or 12)
	if ctx.double_order then
		if not ctx.double_order(item, pick) then return false end
	elseif fight.target_order(ctx, item, pick) == false then return false end
	fight._receipts[fight.item_receipt_id(item, pick)] = row
	mark(item)
	return true
end

function fight.meteor_wait(hero, t)
	local a = fight.meteor
	if not a or a.hero ~= hero then return false end
	if t >= a.at and t < a.until_t and Entity.IsAlive(hero) then
		if NPC.IsChannellingAbility(hero) then
			a.active = true
			return true
		end
		if not a.active and t - a.at < 0.24 then return true end
	end
	fight.meteor = nil
	return false
end

function fight.observe_meteor(hero, t, report)
	local a = fight.meteor_watch
	if not a then return end
	local age = t - a.at
	local function finish(msg)
		fight.meteor_watch = nil
		if report and msg then report("ITEM", "meteor_result:" .. a.name, a.name .. " | " .. msg, 0) end
	end
	if a.hero ~= hero or age < 0 or age > a.channel + a.fall + 1.5 then return finish() end
	local active = NPC.IsChannellingAbility(hero)
	if not a.start then
		if not active then
			if age > 0.38 then return finish("channel not confirmed") end
			return
		end
		if age > 0.45 then return finish() end
		a.start = t
	end
	if not a.impact then
		if active and Entity.IsAlive(hero) then return end
		local elapsed = t - a.start
		if elapsed < a.channel - 0.18 then
			return finish(string.format("channel broken after %.2f s", elapsed))
		end
		a.impact = math.min(t, a.start + a.channel) + a.fall
	end
	local left = a.impact - t
	if left > 0.12 then return end
	if left <= 0 then return finish("no frame before impact") end
	local n, hp = 0, 0
	for _, u in ipairs(fight.enemies(hero, a, a.radius)) do
		if u.visible ~= false and not (u.decoy or u.attack_only or u.immune) and u.hp > 0 then
			n, hp = n + 1, hp + u.hp
		end
	end
	return finish(string.format("%.0f ms before impact %d alive in circle, ~%.0f HP, forecast %d", left * 1000, n, hp, a.hits))
end

function fight.meteor_cast(item, ctx, range)
	local hero = ctx.hero
	local t = GameRules.GetGameTime()
	if ctx.dodge_only or ctx.dodge_pending or ctx.trapped or ctx.kiting or ctx.exit_rush or ctx.skip_solar
		or ctx.meteor_block or (ctx.hp or 1) < 0.43 or fight.meteor_wait(hero, t) or fight.busy(hero)
		or (fight.cm_field_active and fight.cm_field_active(hero)) or fight.largo_active(hero) then return false end
	local channel = special(item, {"max_duration"})
	if channel <= 0 or channel > 4 then channel = 2 end
	if ctx.max_cast_point and ctx.max_cast_point < channel then return false end
	local land = special(item, {"land_time"})
	local delay = channel + (land > 0 and land or 0.5)
	local radius = special(item, {"impact_radius", "area_of_effect"})
	if radius <= 0 then radius = 400 end
	local hx, hy = origin(hero)
	local danger = ctx.danger_fn or __require("assets.dc_shared").danger_at
	if danger and (danger(hx, hy) or 0) > 0.05 then return false end
	local reach = math.max(0, range - 14)
	if reach < 100 then return false end
	local pool = {}
	local atk = attack_damage(hero)
	for _, u in ipairs(ctx.units) do
		local n = u.npc
		if u.visible ~= false and not (u.decoy or u.attack_only) and (u.hp or 1) > 0 and n and Entity.IsEntity(n)
			and Entity.IsAlive(n) and not Entity.IsDormant(n) and NPC.IsVisible(n) then
			local p = Entity.GetAbsOrigin(n)
			local rooted = disabled(n) or NPC.HasState(n, Enum.ModifierState.MODIFIER_STATE_ROOTED)
			local vx, vy = rooted and 0 or (u.vx or 0), rooted and 0 or (u.vy or 0)
			local dx, dy = p.x - hx, p.y - hy
			local speed2 = vx * vx + vy * vy
			local near = math.max(0, math.min(channel, -(dx * vx + dy * vy) / math.max(1, speed2)))
			local ar = NPC.GetAttackRange(n) or 150
			local contact = ar > 400 and 175 or math.max(225, math.min(340, ar + 78))
			if not rooted and (dx + near * vx) ^ 2 + (dy + near * vy) ^ 2 < contact * contact then return false end
			local hp = Entity.GetHealth(n)
			local after = (fight.expected_health and fight.expected_health(u, hp, t, delay)) or hp
			local heavy = u.big or u.hero or u.elite
			local track = u.track
			local observed = not track or not track.hp_observed
				or (track.npc == n and t - track.hp_observed >= 0.18 and t - (track.hp_t or -99) <= 0.38)
			local turning = not rooted and track and track.raw_x and track.raw_y
				and ((track.raw_x - vx) ^ 2 + (track.raw_y - vy) ^ 2) * delay ^ 2 > (radius * 0.6) ^ 2
			local enough = observed and not turning and after > math.max(120, atk * (heavy and 1.3 or 1.65))
				and (heavy or after > Entity.GetMaxHealth(n) * 0.20)
			if enough and not u.immune and not NPC.HasState(n, INVULNERABLE) and speed2 <= (radius * 0.68) ^ 2
				and (dx + vx * delay) ^ 2 + (dy + vy * delay) ^ 2 <= (reach + radius - 25) ^ 2 then
				pool[#pool + 1] = {npc = n, x = p.x, y = p.y, vx = vx, vy = vy, hull = u.hull or 24, weight = heavy and 4 or 1, strong = heavy, after = after}
			end
		end
	end
	if #pool == 0 then return false end
	local x, y = fight.best_circle(hx, hy, pool, math.max(80, radius - 45), reach, delay, nil, false, delay)
	if not x or dist(hx, hy, x, y) > reach + 1 then return false end
	local hits, heavy, total = 0, false, 0
	for _, u in ipairs(pool) do
		if dist(x, y, u.x + u.vx * delay, u.y + u.vy * delay) <= radius - 20 then
			hits, heavy, total = hits + 1, heavy or u.strong, total + u.after
		end
	end
	if not heavy and hits < 3 then return false end
	if ctx.tag == "dc_selfplay" then
		local haz = __require("assets.dc_hazard")
		local q = haz and haz.query and haz.query(hx, hy, t)
		if q and (q.outside_safe or (q.danger > 0 and q.min_tti <= channel + 0.25)) then return false end
		if haz and haz.finale_channel_unsafe and haz.finale_channel_unsafe(hero, t) then return false end
		if haz and haz.wheel_unresolved and haz.wheel_unresolved(hero, t) then return false end
	end
	if not cast_point(item, x, y, ctx) then return false end
	fight.meteor = {hero = hero, at = t, until_t = t + channel + 0.55}
	if ctx.tag == "dc_selfplay" then
		local _, mname = fight.item_spec(item)
		fight.meteor_watch = {hero = hero, name = mname, at = t, channel = channel, fall = delay - channel,
			x = x, y = y, radius = radius, hits = hits}
	end
	ctx.meteor_hits, ctx.meteor_delay, ctx.meteor_hp, ctx.meteor_x, ctx.meteor_y = hits, delay, total, x, y
	return true

end

function fight.use_item(item, ctx)
	if fight.lc_item_managed and fight.lc_item_managed(item, ctx) then return false end
	local hero = ctx.hero
	if ctx.free_window and not fight.fits_before_dodge(hero, item, ctx.free_window) then return false end
	local spec, name = fight.item_spec(item)
	if spec and spec.when == "static_charge" then __require("assets.dc_shared").static_watch = GameRules.GetGameTime() + 2 end
	if not spec or fight.nothl_on(hero) or NPC.HasState(hero, MUTED) or not Ability.IsCastable(item, fight.order_mana(hero, ctx)) then return false end
	if spec.guard and ctx.tag == "dc_selfplay" then return false end
	local active, beh = item_is_active(item)
	if not active or (ctx.dodge_only and not fight.safe_moving_item(item, name, spec, beh)) then return false end
	if name == "item_blade_mail" and fight.save_axe_call and fight.save_axe_call(hero, item, ctx) then return false end
	if (name == "item_mask_of_madness" or name == "item_dc_mask_of_madness") and not fight.can_berserk(hero, ctx) then return false end
	local idx = Entity.GetIndex(item)
	local last = sent[idx]
	if last then
		local dt = GameRules.GetGameTime() - last
		if dt < 0 then sent[idx] = nil elseif dt < 0.5 then return false end
	end
	if spec.when == "sprint" then return fight.item_sprint(item, beh, ctx) end
	if spec.when == "static_charge" then return fight.static_charge(item, beh, ctx) end
	if spec.role == "heal" then
		if not gate(spec, ctx, nil, item) then return false end
		return cast_friendly_item(item, beh, ctx, spec.when == "sustain_hp" or spec.when == "team_hurt")
	end
	if #ctx.units == 0 then return false end
	local hx, hy = origin(hero)
	local target = ctx.focus or fight.best_unit(hx, hy, ctx.units, 99999, 0, nil, false)
	local boss_u = fight.boss_item(ctx, name)
	if boss_u ~= nil then
		if not boss_u or not fight.boss_available(boss_u) then return false end
		target = boss_u
	end
	if not gate(spec, ctx, target, item) then return false end
	local role = spec.role
	local range = (Ability.GetCastRange(item) or 0) + (NPC.GetCastRangeBonus(hero) or 0)

	if role == "blink" then
		local escape_mode = ctx.kiting == true or ctx.trapped == true or (ctx.hp or 1) <= 0.30
		if not escape_mode then return false end
		local sx, sy, sc = 0, 0, 0
		for _, u in ipairs(ctx.units) do
			local d2 = dist(hx, hy, u.x, u.y)
			if d2 < 950 then sx, sy, sc = sx + u.x, sy + u.y, sc + 1 end
		end
		if sc == 0 then return false end
		local cx, cy = sx / sc, sy / sc
		local away = math.atan(hy - cy, hx - cx)
		local blink_range = math.max(Ability.GetLevelSpecialValueFor(item, "blink_range", 1), 1200)
		local hop = math.min(blink_range, 1150)
		local x, y = hx + math.cos(away) * hop, hy + math.sin(away) * hop
		local contested = 0
		for _, u in ipairs(ctx.units) do
			if dist(x, y, u.x, u.y) < 550 then contested = contested + 1 end
		end
		if contested >= 2 then return false end
		if not cast_point(item, x, y, ctx) then return false end
		fight.note_blink(hero, x, y)
		return true
	elseif role == "toggle" then
		if Ability.GetToggleState(item) then return false end
		local iname = Ability.GetName(item) or ""
		if iname == "item_armlet" or iname == "item_berserkers_sabatons" then
			if (fight.ext_armlet_active and fight.ext_armlet_active(iname)) or (ctx.hp or 1) < 0.22 then return false end
			if not target or dist(hx, hy, target.x, target.y) > math.max(fighting_range(ctx), 750) then return false end
		elseif iname == "item_revenants_brooch" and (ctx.mana or 1) < 0.22 then
			return false
		end
		if Ability.Toggle(item, false, ctx.push == true, true, ctx.tag) == false then return false end
		mark(item)
		return true
	elseif spec.when == "necronomicon" then
		return cast_friendly_item(item, beh, ctx, false)
	elseif role == "buff" or role == "self" then
		local max_d = (spec.when == "hurt" or ctx.hp < 0.65) and 1200 or math.max(fighting_range(ctx), 950)
		if not target or dist(hx, hy, target.x, target.y) > max_d then return false end
		return cast_friendly_item(item, beh, ctx, role == "self" and (spec.when == "hurt" or spec.when == "danger"))
	elseif role == "aoe" then
		local radius = spec.key and Ability.GetLevelSpecialValueFor(item, spec.key, 1) or 0
		if radius <= 0 then radius = 500 end
		local score, hits = circle_score(ctx.units, hx, hy, radius, 0)
		if not worth(score, hits, ctx) then return false end
		if has(beh, B_POINT) and not has(beh, B_NO_TARGET) then
			local x, y = fight.best_circle(hx, hy, ctx.units, math.max(radius, 180), math.max(range, 250), 0, ctx.focus)
			return x ~= nil and cast_point(item, x, y, ctx)
		end
		if Ability.CastNoTarget(item, false, ctx.push == true, true, ctx.tag) == false then return false end
		mark(item)
		return true
	elseif role == "ground" then
		if spec.meteor then return fight.meteor_cast(item, ctx, range) end
		local radius = math.max((spec.key and Ability.GetLevelSpecialValueFor(item, spec.key, 1)) or special(item, {"radius", "area_of_effect", "impact_radius"}), 180)
		local x, y, score, hits = fight.best_circle(hx, hy, ctx.units, radius, math.max(range, 250), 0, ctx.focus)
		if not x or not worth(score, hits, ctx) then return false end
		return cast_point(item, x, y, ctx)
	elseif role == "midas" then
		local best_u, best_hp = nil, -1
		local lim = range > 0 and range or 550
		for _, c in ipairs(ctx.units) do
			if not c.big and not c.hero and fight.volley_target(c) and not fight.reflecting(hero, c.npc) and dist(hx, hy, c.x, c.y) <= lim and (c.hp or 0) > best_hp then
				best_u, best_hp = c, c.hp or 0
			end
		end
		if not best_u or not fight.cast_route_ok(ctx.tag, item, Entity.GetAbsOrigin(best_u.npc))
			or fight.target_order(ctx, item, best_u.npc) == false then return false end
		mark(item)
		return true
	elseif role == "disable" or role == "nuke" or role == "pull" then
		if has(beh, B_NO_TARGET) and not has(beh, B_UNIT) then
			if not target or dist(hx, hy, target.x, target.y) > math.max(fighting_range(ctx), 950) then return false end
			if Ability.CastNoTarget(item, false, ctx.push == true, true, ctx.tag) == false then return false end
			mark(item)
			return true
		end
		if role == "pull" and (ctx.dodge_pending or ctx.no_dash or ctx.exit_rush or ctx.kiting or ctx.spotlight) then return false end
		local function eligible(c)
			if not c or c.visible == false or c.decoy or c.immune or c.attack_only or c.prio_destroy or (c.hp or 0) <= 0
				or (role ~= "nuke" and not (c.big or c.hero or c.elite)) or (spec.when == "hero" and not c.hero)
				or not fight.live_target(hero, c.npc) then return false end
			local x, y = origin(c.npc)
			local d = dist(hx, hy, x, y)
			if d > range then return false end
			if role == "disable" then return not disabled(c.npc) and not (c.hero and fight.bex_is_mad and fight.bex_is_mad(c.npc)) end
			if role == "pull" then return d > fighting_range(ctx) and fight.safe_dash(ctx, x, y) end
			return c.big or c.hp > attack_damage(hero) * 1.2
		end
		local u = target
		if not eligible(u) then
			if boss_u then return false end
			u = nil
			for _, c in ipairs(ctx.units) do
				if c ~= target and (not u or (c.weight or 1) > (u.weight or 1)) and eligible(c) then u = c end
			end
		end
		if not u or not fight.cast_route_ok(ctx.tag, item, Entity.GetAbsOrigin(u.npc))
			or fight.target_order(ctx, item, u.npc) == false then return false end
		mark(item)
		return true
	elseif role == "refresh" then
		if not ctx.big or not refresh_worth(hero, item, ctx) then return false end
		if Ability.CastNoTarget(item, false, ctx.push == true, true, ctx.tag) == false then return false end
		mark(item)
		return true
	end
	return false
end

