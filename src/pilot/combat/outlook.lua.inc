function PILOT.risk(hp, life, crowd, n, near, htk)
	local z = -0.898 - 3.7315 * hp - 0.2825 * life / 1000 + 0.0767 * crowd + 0.0052 * math.min(n, 60)
		- 1.5815 * math.min(near, 2000) / 1000 + 0.1088 * htk
	return 1 / (1 + math.exp(-z))
end

function PILOT.foes(hero, tm, units, focus, hx, hy, t)
	local volley, spent = fight.spell_volley(hero, units, focus)
	local foes, magic = {}, 0
	for _, u in ipairs(units) do
		local d = fight.dist(hx, hy, u.x, u.y)
		if d <= 900 and u.visible ~= false and not (u.decoy or u.prio_destroy) and (u.hp or 0) > 0 then
			local s = PILOT.unit_stat(u.npc, t)
			local gap = d - (u.hull or 24) - tm.hull
			local share, support = PILOT.share(tm, u, s, gap - s.rng)
			local swing = tm.hit * math.max(0.1, NPC.GetArmorDamageMultiplier(u.npc) or 1)
			local burst = math.min(u.hp, volley[u.npc] or 0)
			local left = u.hp - burst
			local need = math.ceil(left / swing) / tm.aps / (1 + math.min(1, support / (tm.hit * tm.aps)))
			if not fight.live_target(hero, u.npc) then need, burst = math.huge, 0 end
			local leech = (u.big or u.hero) and 1 or 0.2
			magic = magic + burst * leech
			foes[#foes + 1] = {
				dps = math.min(s.dmg * s.aps * tm.arm * (s.elite and 1.35 or 1) * ((u.big or u.caster) and 1.5 or 1) * share, tm.cap),
				start = math.max(0, gap - s.rng) / s.ms, walk = math.max(0, gap - tm.rng) / (tm.ms + (u.ranged and 0 or s.ms)),
				need = need, left = left, leech = (u.big or u.hero) and 1 or 0.6, near = d, i = #foes,
			}
		end
	end
	for _, f in ipairs(foes) do f.rank = f.dps / (f.need + f.walk + 0.05) end
	table.sort(foes, function(a, b)
		if a.rank == b.rank then return a.i < b.i end
		return a.rank > b.rank
	end)
	return foes, spent, magic
end

function PILOT.forecast(foes, spent, magic, life, cap, regen, attack_leech, spell_leech)
	local now, low, taken, healed, dead = 0, life, 0, 0, nil
	local function pass(from, dt, gain)
		local loss = 0
		for i = from, #foes do loss = loss + foes[i].dps * math.max(0, now + dt - math.max(now, foes[i].start)) end
		now, taken = now + dt, taken + loss
		low = math.min(low, life - loss)
		if life - loss <= 0 and not dead then dead = now end
		gain = math.min(gain + regen * dt, math.max(0, cap - life + loss))
		healed, life = healed + gain, life - loss + gain
	end
	pass(1, spent, magic * spell_leech)
	for i, f in ipairs(foes) do
		local dt = math.min(math.max(0, f.walk - now) + f.need, 30 - now)
		pass(i, dt, f.need < math.huge and f.left * f.leech * attack_leech or 0)
		if now >= 30 or dead then break end
	end
	return {time = now, low = low / cap, left = life / cap, taken = taken, healed = healed, dead = dead}
end

function PILOT.outlook(hero, units, focus, pos, t, hp, htk, boss_on)
	local old = run.outlook
	if old and old.room == run.encounter and old.focus == (focus and focus.npc) and t >= old.at and t - old.at < 0.2 then return old end
	run.outlook = nil
	if not focus or #units > 24 or NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_DISARMED) then return end
	local tm = PILOT.team(hero, pos.x, pos.y, t)
	if not tm.hit or tm.aps <= 0 then return end
	local foes, spent, magic = PILOT.foes(hero, tm, units, focus, pos.x, pos.y, t)
	if #foes == 0 then return end
	local near = math.huge
	for _, f in ipairs(foes) do near = math.min(near, f.near) end
	local cap = math.max(1, Entity.GetMaxHealth(hero) or 1)
	local attack_leech, spell_leech = fight.lifesteal(hero)
	local o = PILOT.forecast(foes, spent, magic, cap * hp, cap, math.max(0, NPC.GetHealthRegen(hero) or 0), attack_leech, spell_leech)
	o.risk = PILOT.risk(hp, cap * hp, crowd_weight(hero, units, 650), #units, near, htk)
	o.at, o.room, o.focus = t, run.encounter, focus.npc
	local held = old and old.stand and t - old.at < 1
	o.stand = not o.dead and o.time <= (boss_on and 5 or 8) + (held and 1 or 0)
		and o.low >= (boss_on and 0.35 or 0.25) - (held and 0.05 or 0) and o.risk < (held and 0.20 or 0.15)
	o.leave = o.dead ~= nil and not boss_on and o.risk >= 0.06
	run.outlook = o
	return o
end

