function fight.sf_ok(u)
	local n = u.npc
	return n ~= nil and u.visible ~= false and not (u.decoy or u.immune or u.attack_only or u.prio_destroy)
		and Entities.Contains(n) and Entity.IsAlive(n) and not Entity.IsDormant(n) and (Entity.GetHealth(n) or 0) > 0
		and not NPC.HasState(n, Enum.ModifierState.MODIFIER_STATE_INVULNERABLE)
end
function fight.kisses_aim(hero, units, ult, active, need)
	local hx, hy = origin(hero)
	local range = hb.ab_range(hero, ult, 2400)
	local radius = special(ult, {"impact_radius", "radius"})
	if radius <= 0 then radius = 300 end
	local atk = math.max(1, attack_damage(hero))
	local pack, boss = {}, nil
	for _, u in ipairs(units) do
		if fight.sf_ok(u) then
			local hp = math.min(u.hp or math.huge, Entity.GetHealth(u.npc))
			local x, y = origin(u.npc)
			local d = dist(hx, hy, x, y)
			local lead = math.min(1.05, 0.35 + d / 2600)
			x, y = x + (u.vx or 0) * lead, y + (u.vy or 0) * lead
			local ahead = dist(hx, hy, x, y)
			local closing = active and 0 or math.max(0, (d - ahead) / lead)
			if d - closing * 1.8 >= 620 and hp > ((active or #units >= 14) and 0 or atk) and d >= 620 and ahead >= 620 and ahead <= range then
				local p = {x = x, y = y, vx = 0, vy = 0, hull = u.hull or 24, weight = u.weight or 1}
				pack[#pack + 1] = p
				if u.big and hp > atk * 4 and (fight.is_dc_boss_name(u.name or "") or NPC.IsBoss(u.npc)) then boss = p end
			end
		end
	end
	local minimum = active and 2 or need or 5
	if #pack >= minimum then
		local x, y, _, hits = fight.best_circle(hx, hy, pack, radius, range, 0, nil, true)
		if x and hits >= minimum and dist(hx, hy, x, y) >= 620 then return x, y end
	end
	if boss then return boss.x, boss.y end
end
function hb.kisses(hero, ctx, units, allow_fn)
	local ult = hb.find_ab(hero, {"snapfire_mortimer_kisses", "snapfire_mortimer_kisses_dc"}, allow_fn)
	if not ult or ctx.hp < 0.48 or ctx.exit_rush or ctx.last_hit then return false end
	local kiting, cap = ctx.kiting, ctx.max_cast_point
	local hx, hy = origin(hero)
	if hb.enemies_in(ctx.units, hx, hy, kiting and 600 or 330) > ((not kiting and ctx.hp >= 0.75) and 2 or 0) then return false end
	ctx.kiting = false
	local ok = hb.can_channel(ctx) and not hb.unsafe(ctx, hx, hy)
	if ok then
		ctx.max_cast_point = nil
		ok = hb.ready_ok(hero, ult, ctx)
	end
	ctx.kiting, ctx.max_cast_point = kiting, cap
	if not ok then return false end
	local worthy = precious_ok(ctx) or hb.rlc(hero, "autocannon")
	units = fight.enemies(hero, Entity.GetAbsOrigin(hero), 2000)
	local x, y = fight.kisses_aim(hero, units, ult, false, (kiting or ctx.snap_in_range or not worthy) and 5 or 3)
	if x then return hb.cast_pos(ult, x, y, ctx) end
	return false
end
function hb.sf_hop(hero, ctx, units, allow_fn)
	if not (ctx.kiting or ctx.trapped) or ctx.hp > 0.70 or ctx.no_dash or ctx.dodge_only or ctx.dodge_pending
		or NPC.IsChannellingAbility(hero) then return false end
	local hx, hy = origin(hero)
	local crowd = hb.enemies_in(units, hx, hy, 340)
	if crowd < 3 then return false end
	local cook = hb.find_ab(hero, {"snapfire_firesnap_cookie", "snapfire_firesnap_cookie_dc"}, allow_fn)
	if not cook or not hb.ready_ok(hero, cook, ctx) then return false end
	local fx, fy = hb.hero_forward(hero)
	if not fx then return false end
	local function kv(name, def)
		local v = special(cook, {name})
		return v > 0 and v or def
	end
	local jump = kv("jump_horizontal_distance", kv("jump_distance", 420))
	local eta = fight.cast_delay(cook, 0.2) + kv("self_cast_delay", 0.3) + special(cook, {"pre_hop_duration"}) + kv("jump_duration", 0.484)
	local x, y = hx + fx * jump, hy + fy * jump
	local after = 0
	for _, u in ipairs(ctx.units) do
		if u.visible ~= false and not u.decoy and (u.hp or 1) > 0 then
			local d = math.min(dist(x, y, u.x, u.y), dist(x, y, u.x + (u.vx or 0) * eta, u.y + (u.vy or 0) * eta))
			if d < 470 and fight.elite(u) then return false end
			if d < 340 then after = after + 1 end
		end
	end
	if after > 1 or not hb.dashok(ctx, x, y, true) or not fight.safe_dash(ctx, x, y, true, eta) then return false end
	local ok, cp, inst = hb.cast_tgt(cook, hero, ctx)
	if ok then ctx.aim_log = string.format(" hop out crowd=%d landing=%d", crowd, after) end
	return ok, cp, inst
end
function hb.snapfire(hero, ctx, allow_fn)
	fight.i3_ctx(ctx)
	local hx, hy = origin(hero)
	local t = GameRules.GetGameTime()
	local volley = ctx.snap_volley
	if volley == nil then
		local last = hb.sf_shred
		volley = not fight.brawl and ((last and last.hero == hero and t >= last.t and t - last.t < 1.20)
			or hb.has_mod(hero, "modifier_snapfire_lil_shredder_buff") or hb.has_mod(hero, "modifier_snapfire_lil_shredder_buff_dc")
			or hb.has_mod(hero, "modifier_snapfire_lil_shredder"))
	end
	local units = {}
	for _, u in ipairs(ctx.units) do
		if fight.sf_ok(u) then
			local x, y = origin(u.npc)
			local live = u
			if x ~= u.x or y ~= u.y then
				live = {}
				for k, v in pairs(u) do live[k] = v end
				live.x, live.y, live.hp = x, y, Entity.GetHealth(u.npc)
				if (x - u.x) ^ 2 + (y - u.y) ^ 2 > 62500 then live.vx, live.vy = 0, 0 end
			end
			units[#units + 1] = live
		end
	end
	if #units == 0 then return false end
	local out, out_cp, out_inst = hb.sf_hop(hero, ctx, units, allow_fn)
	if out then return out, out_cp, out_inst end
	if not volley then
		local ok, cp, inst = hb.kisses(hero, ctx, units, allow_fn)
		if ok then return ok, cp, inst end
	end
	local shred = hb.find_ab(hero, {"snapfire_lil_shredder", "snapfire_lil_shredder_dc"}, allow_fn)
	if shred and hb.ready_ok(hero, shred, ctx) and not ctx.kiting and not volley then
		local spread = hb.rlc(hero, "spread_shooter")
		local reach = fighting_range(ctx) - ((ctx.snap_shot or spread) and 0 or 100)
		local n = hb.future_hits(units, hx, hy, reach, 0.12)
		local useful = not spread or n >= 2
		if spread and n == 1 then
			local atk = attack_damage(hero) * 2
			for _, u in ipairs(units) do
				if dist(u.x, u.y, hx, hy) <= reach and (fight.elite(u) or (u.hp or 0) > atk) then
					useful = true
					break
				end
			end
		end
		if n >= 1 and useful and not ctx.last_hit then
			local ok, cp, inst = hb.cast_nt(shred, ctx)
			if ok then hb.sf_shred = {hero = hero, t = t} end
			return ok, cp, inst
		end
	end
	if ctx.snap_shot or volley or hb.has_mod(hero, "modifier_snapfire_lil_shredder_buff")
		or hb.has_mod(hero, "modifier_snapfire_lil_shredder_buff_dc") then return false end
	local blast = hb.find_ab(hero, {"snapfire_scatterblast", "snapfire_scatterblast_dc"}, allow_fn)
	if blast and hb.ready_ok(hero, blast, ctx) then
		local function kv(name, def)
			local v = special(blast, {name})
			return v > 0 and v or def
		end
		local x, y, hits = hb.blast_cone(ctx, hx, hy, units, hb.ab_range(hero, blast, 800), kv("blast_width_initial", 100),
			kv("blast_width_end", 300), kv("blast_speed", 3000), kv("point_blank_range", 450), fight.cast_delay(blast, 0.2))
		if x then
			local dragon = hb.rlc(hero, "dragon_shells")
			local last = dragon and hb.shell
			local hold = false
			if last and last.hero == hero and t >= last.t and t - last.t < 1.10 and not (ctx.kiting or ctx.trapped) then
				local sx, sy = x - hx, y - hy
				hold = hits <= last.n and sx * last.dx + sy * last.dy > 0.86 * math.sqrt(sx * sx + sy * sy)
					and hb.future_hits(units, hx, hy, 270, 0.12) == 0
			end
			if not hold then
				local ok, cp, inst = hb.cast_pos(blast, x, y, ctx)
				if ok and dragon then
					local d = math.max(1, dist(x, y, hx, hy))
					hb.shell = {hero = hero, t = t, n = hits, dx = (x - hx) / d, dy = (y - hy) / d}
				end
				return ok, cp, inst
			end
		end
	end
	local cook = hb.find_ab(hero, {"snapfire_firesnap_cookie", "snapfire_firesnap_cookie_dc"}, allow_fn)
	if cook and hb.ready_ok(hero, cook, ctx) then
		local rng = hb.ab_range(hero, cook, 700)
		local sugar = hb.rlc(hero, "sugarsnaps")
		if sugar and ctx.hp < 0.58 then
			local fx, fy = hb.hero_forward(hero)
			if fx and hb.enemies_in(units, hx + fx * 420, hy + fy * 420, 280) <= 1 and hb.dashok(ctx, hx + fx * 420, hy + fy * 420, true) and fight.safe_dash(ctx, hx + fx * 420, hy + fy * 420, true) then
				return hb.cast_tgt(cook, hero, ctx)
			end
		end
		local ally = hb.best_ally(hero, rng, sugar and "hurt" or "frontline", units)
		if ally then
			local ax, ay = origin(ally)
			local fx, fy = hb.hero_forward(ally)
			local jump = special(cook, {"jump_horizontal_distance", "jump_distance"})
			if jump <= 0 then jump = 420 end
			if fx then
				local x, y = ax + fx * jump, ay + fy * jump
				local n, score = hb.future_hits(units, x, y, 300, 0.5)
				if Entity.GetHealth(ally) >= Entity.GetMaxHealth(ally) * 0.45 and (n >= 2 or score >= 2.8) and not hb.unsafe(ctx, x, y) then
					return hb.cast_tgt(cook, ally, ctx)
				end
			end
		end
	end
	return false
end
