fight._reset_brains = function()
	fight.meteor, fight.meteor_watch = nil, nil
	fight._receipts, fight.sh_saws = {}, {}
	local shared = __require("assets.dc_shared")
	shared.static_watch, shared.static_hits = nil, nil
	inv_reset_mem(0)
	bex_mem.last_seen, bex_mem.engorge_spit_at, bex_mem.shriek_t, bex_mem.shriek_dx, bex_mem.shriek_dy, bex_mem.shriek_mass = 0, 0, 0, 0, 0, false
	shell_mem.self_at, shell_mem.ally, shell_mem.last_seen = -99, {}, 0
end

function fight.refresh_followup(ctx, ab)
	if not ctx then return true end
	if ctx.enabled and not ctx.enabled(ab) then return false end
	if ctx.boss_fight and not fight.boss_available(ctx.boss_u) then return false end
	if not ctx.refresh_boss then return true end
	if ctx.free_window then return false end
	return not (ctx.kiting or ctx.exit_rush or ctx.spotlight or ctx.dodge_only or ctx.dodge_pending)
		and ctx.refresh_boss(ctx, ab)
end

local function refresh_worth(hero, item, ctx)
	local left = fight.order_mana(hero, ctx) - (item and Ability.GetManaCost(item) or 0)
	for i = 0, 5 do
		local ab = NPC.GetAbilityByIndex(hero, i)
		if ab and Entities.Contains(ab) and fight.is_ab(ab) and Ability.IsUltimate(ab) and Ability.GetLevel(ab) > 0
			and not Ability.IsHidden(ab) and (not Ability.IsActivated or Ability.IsActivated(ab) ~= false)
			and Ability.GetCooldown(ab) > 10 and left >= (Ability.GetManaCost(ab) or 0)
			and fight.refresh_followup(ctx, ab) then return true end
	end
	return false
end

local PANIC_DMG_KEYS = {"damage", "total_damage", "blast_damage", "impact_damage", "stun_damage", "base_damage", "wave_damage", "explosion_damage", "nova_damage", "damage_min"}

local function panic_damage(ab)
	local ok, v = pcall(Ability.GetDamage, ab)
	local d = (ok and type(v) == "number") and v or 0
	if d <= 0 then d = special(ab, PANIC_DMG_KEYS) end
	return d
end

local function panic_mult(dtype, npc)
	if dtype == 4 then return 1 end
	if dtype == 1 then return NPC.GetArmorDamageMultiplier(npc) or 1 end
	return NPC.GetMagicalArmorDamageMultiplier(npc) or 1
end

local function seg_dist(px, py, ax, ay, bx, by)
	local vx, vy = bx - ax, by - ay
	local l2 = vx * vx + vy * vy
	if l2 < 1 then return dist(px, py, ax, ay) end
	local k = ((px - ax) * vx + (py - ay) * vy) / l2
	k = k < 0 and 0 or (k > 1 and 1 or k)
	return dist(px, py, ax + vx * k, ay + vy * k)
end
fight.seg_dist = seg_dist

local function panic_eval(units, hit, dmg, dtype, hx, hy, ex, ey, delay)
	local t_lead = math.min(delay or 0, 1.2)
	local kills, hits, lane, lane_kills, victims = 0, 0, 0, 0, nil
	for i = 1, #units do
		local u = units[i]
		local px, py = u.x + (u.vx or 0) * t_lead, u.y + (u.vy or 0) * t_lead
		if hit(px, py, u) then
			hits = hits + 1
			local in_lane = ex ~= nil and seg_dist(u.x, u.y, hx, hy, ex, ey) < 280
			if in_lane then lane = lane + 1 end
			local shielded = u.immune and dtype ~= 1 and dtype ~= 4
			if dmg > 0 and not shielded and (u.hp or math.huge) <= dmg * panic_mult(dtype, u.npc) then
				kills = kills + 1
				victims = victims or {}
				victims[u.npc] = true
				if in_lane then lane_kills = lane_kills + 1 end
			end
		end
	end
	return lane_kills * 5 + kills * 3 + lane * 1.2 + hits * 0.6, kills, hits, victims
end

function fight.panic_plan(ability, ctx, ex, ey)
	local hero = ctx.hero
	if NPC.HasState(hero, SILENCED) or not ready(hero, ability) then return nil end
	local info = fight.spell_info(ability)
	if not info then return nil end
	local kind = info.kind
	if kind ~= "around" and kind ~= "ground" and kind ~= "line" then return nil end
	local units = ctx.units
	if #units == 0 then return nil end
	local hx, hy = origin(hero)
	local dmg = panic_damage(ability)
	local ok_t, dtype = pcall(Ability.GetDamageType, ability)
	dtype = (ok_t and type(dtype) == "number") and dtype or 2
	local delay = info.delay or 0
	local best
	local mhp0 = Entity.GetMaxHealth(hero) or 0
	local low = mhp0 > 0 and (Entity.GetHealth(hero) or 0) / mhp0 < 0.3
	local function try(score, kills, hits, victims, x, y)
		if hits > 0 and not (low and (kills or 0) < 1) and (not best or score > best.score) then
			best = {score = score, kills = kills, hits = hits, victims = victims, x = x, y = y, kind = kind, ab = ability}
		end
	end
	if kind == "around" then
		local r = math.max(info.radius or 0, 150)
		local s, k, h, victims = panic_eval(units, function(px, py, u) return dist(px, py, hx, hy) <= r + (u.hull or 24) * 0.5 end, dmg, dtype, hx, hy, ex, ey, delay)
		try(s, k, h, victims, hx, hy)
	elseif kind == "ground" then
		local r = math.max(info.radius or 0, 150)
		local rng = math.max((info.range or 0) + (NPC.GetCastRangeBonus(hero) or 0), 200)
		local cands = {}
		local bx, by = fight.best_circle(hx, hy, units, r, rng, delay, ctx.focus)
		if bx then cands[#cands + 1] = {bx, by} end
		for i = 1, math.min(#units, 24) do
			local u = units[i]
			local d = dist(hx, hy, u.x, u.y)
			if d <= rng + r and d > 1 then
				local k = d > rng and rng / d or 1
				cands[#cands + 1] = {hx + (u.x - hx) * k, hy + (u.y - hy) * k}
			end
		end
		if ex then
			local d = dist(hx, hy, ex, ey)
			if d > 1 then
				local k = math.min(rng, d, r + 120) / d
				cands[#cands + 1] = {hx + (ex - hx) * k, hy + (ey - hy) * k}
			end
		end
		for _, c in ipairs(cands) do
			local cx, cy = c[1], c[2]
			local s, k, h, victims = panic_eval(units, function(px, py, u) return dist(px, py, cx, cy) <= r + (u.hull or 24) * 0.5 end, dmg, dtype, hx, hy, ex, ey, delay)
			try(s, k, h, victims, cx, cy)
		end
	else
		local w = math.max(info.width or 0, 100)
		local len = math.max(info.length or 0, info.range or 0, 400)
		local cr = math.max((info.range or 0) + (NPC.GetCastRangeBonus(hero) or 0), 200)
		local dirs = {}
		for i = 1, math.min(#units, 24) do
			local u = units[i]
			if dist(hx, hy, u.x, u.y) <= len + 100 then dirs[#dirs + 1] = math.atan(u.y - hy, u.x - hx) end
		end
		if ex then dirs[#dirs + 1] = math.atan(ey - hy, ex - hx) end
		for _, ang in ipairs(dirs) do
			local ca, sa = math.cos(ang), math.sin(ang)
			local tx, ty = hx + ca * len, hy + sa * len
			local s, k, h, victims = panic_eval(units, function(px, py, u) return seg_dist(px, py, hx, hy, tx, ty) <= w * 0.5 + (u.hull or 24) * 0.5 end, dmg, dtype, hx, hy, ex, ey, delay)
			local reach = math.min(cr, len)
			try(s, k, h, victims, hx + ca * reach, hy + sa * reach)
		end
	end
	return best
end

function fight.panic_fire(plan, ctx)
	local ab = plan.ab
	if plan.kind == "around" then
		Ability.CastNoTarget(ab, false, ctx.push == true, true, ctx.tag)
		mark(ab)
		return true
	end
	return cast_point(ab, plan.x, plan.y, ctx)
end

function fight.boss_item(ctx, name)
	if type(name) ~= "string" or not (name == "item_bloodthorn" or name == "item_dagon" or name:match("^item_dagon_%d+$")) then return nil end
	if ctx.boss_fight ~= true then return nil end
	local best = ctx.boss_u
	if not best then
		for _, u in ipairs(ctx.units) do
			local un = u.name
			if u.big and not u.hero and not u.prio_destroy and not u.attack_only and un
				and (un:find("_automaton$") or un:find("cogliacci", 1, true) or un:find("^npc_dota_boss_") or fight.DC_BOSS_NAMES[un])
				and (not best or (u.hp or 0) > (best.hp or 0)) then best = u end
		end
	end
	return best or false
end

fight._receipts = fight._receipts or {}

