function spot.party_allies(hero, center, radius)
	local out = {}
	local team = Entity.GetTeamNum(hero)
	for _, h in ipairs(fight.heroes()) do
		if h and Entity.IsEntity(h) and Entity.IsAlive(h) and not Entity.IsDormant(h)
			and Entity.GetTeamNum(h) == team and not NPC.IsIllusion(h) then
			local hp_pos = Entity.GetAbsOrigin(h)
			if not center or not radius or (hp_pos - center):Length2D() <= radius then
				local mx = math.max(1, Entity.GetMaxHealth(h) or 1)
				local cur = Entity.GetHealth(h) or 0
				out[#out + 1] = {
					hero = h,
					id = Entity.GetIndex(h),
					pos = hp_pos,
					hp = cur / mx,
					max_hp = mx,
					melee = (NPC.GetAttackRange(h) or 150) <= 260,
					is_me = (h == hero),
				}
			end
		end
	end
	table.sort(out, function(a, b) return a.id < b.id end)
	return out
end

function spot.assign_pads(hero, pads, lock_r, max_team_r)
	if #pads == 0 then return nil, {} end
	local plist = {}
	local cx, cy = 0, 0
	for _, p in ipairs(pads) do
		local po = Entity.GetAbsOrigin(p)
		cx, cy = cx + po.x, cy + po.y
		plist[#plist + 1] = {npc = p, id = Entity.GetIndex(p), pos = po}
	end
	cx, cy = cx / #plist, cy / #plist
	table.sort(plist, function(a, b)
		if math.abs(a.pos.x - b.pos.x) > 8 then return a.pos.x < b.pos.x end
		if math.abs(a.pos.y - b.pos.y) > 8 then return a.pos.y < b.pos.y end
		return a.id < b.id
	end)
	local allies = spot.party_allies(hero, Vector(cx, cy, Entity.GetAbsOrigin(hero).z), max_team_r or 2800)
	local taken_pad, taken_hero = {}, {}
	local assigned = {}
	local lr = lock_r or 120
	for _, pe in ipairs(plist) do
		local best_a, best_d = nil, math.huge
		for _, ae in ipairs(allies) do
			if not taken_hero[ae.id] then
				local d = (ae.pos - pe.pos):Length2D()
				if d <= lr and (d < best_d - 4 or (math.abs(d - best_d) <= 4 and (not best_a or ae.id < best_a.id))) then
					best_a, best_d = ae, d
				end
			end
		end
		if best_a then
			taken_pad[pe.id] = true
			taken_hero[best_a.id] = true
			assigned[pe.npc] = best_a
		end
	end
	local pairs_cand = {}
	for _, pe in ipairs(plist) do
		if not taken_pad[pe.id] then
			for _, ae in ipairs(allies) do
				if not taken_hero[ae.id] then
					local d = (ae.pos - pe.pos):Length2D()
					local sc = d + (ae.hp < 0.35 and 950 or 0)
					pairs_cand[#pairs_cand + 1] = {pe = pe, ae = ae, sc = sc}
				end
			end
		end
	end
	table.sort(pairs_cand, function(a, b)
		if math.abs(a.sc - b.sc) > 8 then return a.sc < b.sc end
		if a.pe.id ~= b.pe.id then return a.pe.id < b.pe.id end
		return a.ae.id < b.ae.id
	end)
	for _, pr in ipairs(pairs_cand) do
		if not taken_pad[pr.pe.id] and not taken_hero[pr.ae.id] then
			taken_pad[pr.pe.id] = true
			taken_hero[pr.ae.id] = true
			assigned[pr.pe.npc] = pr.ae
		end
	end
	local my_id = Entity.GetIndex(hero)
	for npc, ae in pairs(assigned) do
		if ae.id == my_id then return npc, assigned end
	end
	return nil, assigned
end

function spot.ring_role(hero, center, hold_r)
	local pos = Entity.GetAbsOrigin(hero)
	local hp = hp_frac(hero)
	local t = now()
	local close_e = ui.fight:Get() and #fight.enemies(hero, pos, 275) or 0
	local ring_e = ui.fight:Get() and #fight.enemies(hero, pos, 430) or 0
	local overwhelmed = hp < 0.44
		or (close_e >= 4 and hp < 0.72)
		or (ring_e >= 7 and hp < 0.62)
		or (close_e >= 3 and hp < 0.56)
	if overwhelmed then
		run.cap_peel_until = t + 2.2
	end
	local party_on = not ui.party_roles or ui.party_roles:Get()
	if not party_on then
		if t < (run.cap_peel_until or 0) and (hp < 0.58 or close_e >= 4) then
			return "peel"
		end
		return "capture"
	end
	local allies = spot.party_allies(hero, center, 1900)
	if #allies <= 2 then
		if t < (run.cap_peel_until or 0) and (hp < 0.56 or close_e >= 4) then
			return "peel"
		end
		return "capture"
	end
	local my_id = Entity.GetIndex(hero)
	local scored = {}
	local healthy_in_ring = 0
	for _, ae in ipairs(allies) do
		local da = (ae.pos - center):Length2D()
		local ae_close = #fight.enemies(hero, ae.pos, 275)
		local ae_bad = ae.hp < 0.44 or (ae_close >= 4 and ae.hp < 0.70)
		local in_ring = da <= hold_r + 45
		if in_ring and not ae_bad then healthy_in_ring = healthy_in_ring + 1 end
		local sc = (in_ring and 1400 or 0)
			- (ae_bad and 2200 or 0)
			+ (ae.melee and 180 or 0)
			+ math.min(400, ae.max_hp * 0.08)
			+ ae.hp * 320
			- da * 0.55
		scored[#scored + 1] = {ae = ae, sc = sc, bad = ae_bad, in_ring = in_ring}
	end
	table.sort(scored, function(a, b)
		if math.abs(a.sc - b.sc) > 18 then return a.sc > b.sc end
		return a.ae.id < b.ae.id
	end)
	local want_cap = math.min(2, #scored)
	local my_is_cap = false
	for i = 1, want_cap do
		if scored[i].ae.id == my_id then my_is_cap = true; break end
	end
	if t < (run.cap_peel_until or 0) and (hp < 0.58 or close_e >= 3) then
		return "peel"
	end
	if my_is_cap then return "capture" end
	if healthy_in_ring < 2 and hp >= 0.52 and scored[want_cap + 1] and scored[want_cap + 1].ae.id == my_id
		and (scored[1].bad or (scored[2] and scored[2].bad)) then
		return "capture"
	end
	return "guard"
end

function spot.guard_perimeter(hero, center, inner_r, outer_r, detail_tag)
	local pos = Entity.GetAbsOrigin(hero)
	local d_c = (center - pos):Length2D()
	local enemies = ui.fight:Get() and fight.enemies(hero, center, outer_r + 280) or {}
	if #enemies > 0 then
		local best_u, best_d = nil, math.huge
		for _, u in ipairs(enemies) do
			if u.visible ~= false then
				local du = fight.dist(center.x, center.y, u.x, u.y)
				if du < best_d then best_u, best_d = u, du end
			end
		end
		if best_u then
			local local_e = fight.enemies(hero, pos, 950)
			if #local_e > 0 then
				local tgt_v = Vector(best_u.x, best_u.y, pos.z)
				local pull_pt = d_c > outer_r + 180 and center or tgt_v
				combat_step(hero, local_e, pull_pt, d_c > outer_r + 180 and 3.0 or 1.4)
				set_task("optional", detail_tag or "guard")
				return true
			end
			walk_to(Vector(best_u.x, best_u.y, pos.z), false)
			set_task("optional", detail_tag or "guard")
			return true
		end
	end
	local ring_d = (inner_r + outer_r) * 0.5
	local ang = ((Entity.GetIndex(hero) * 1.91) % (math.pi * 2))
	local guard_pt = spot.snap_walkable and spot.snap_walkable(
		Vector(center.x + math.cos(ang) * ring_d, center.y + math.sin(ang) * ring_d, pos.z), 180)
		or Vector(center.x + math.cos(ang) * ring_d, center.y + math.sin(ang) * ring_d, pos.z)
	if (guard_pt - pos):Length2D() > 110 then
		walk_to(guard_pt, false)
	end
	set_task("optional", detail_tag or "guard")
	return true
end

local function outpost_chan_guard(hero)
	local op = run.op_target
	if not op or not __hero_channel_like(hero) then
		run.op_hp = nil
		return false
	end
	if not (Entities.Contains(op) and Entity.IsAlive(op)) or outpost_done(op) then
		run.op_target, run.op_hp = nil, nil
		__reset_pchan(1.0)
		return false
	end
	local pos = Entity.GetAbsOrigin(hero)
	local opos = Entity.GetAbsOrigin(op)
	if (opos - pos):Length2D() > 450 then return false end
	if run.channel_wait and run.channel_wait.npc == op and not optional_safe(hero) then
		run.channel_wait, run.op_hp, run.op_target = nil, nil, nil
		__reset_pchan()
		order(ORDER.DOTA_UNIT_ORDER_STOP)
		return true
	end
	if not ui.fight:Get() then return false end
	local hp, t = hp_frac(hero), now()
	local oh = run.op_hp
	if not oh or t - oh.t > 1.5 then
		oh = {hp = hp, t = t}
		run.op_hp = oh
	end
	local foes = fight.enemies(hero, opos, 650)
	if #foes == 0 then return false end
	local close, big = 0, false
	for _, f in ipairs(foes) do
		local d = fight.dist(pos.x, pos.y, f.x, f.y)
		if d <= 350 then close = close + 1 end
		if f.big and d <= 500 then big = true end
	end
	if hp >= 0.45 and close < 3 and not big and oh.hp - hp < 0.12 then return false end
	log("outpost: channel danger, clearing", string.format("hp=%.2f close=%d big=%s", hp, close, tostring(big)))
	__reset_pchan()
	run.channel_wait, run.op_hp, run.op_clear = nil, nil, nil
	combat_step(hero, foes, nil, 1.2, opos)
	set_task("optional", "outpost_clear")
	return true
end

