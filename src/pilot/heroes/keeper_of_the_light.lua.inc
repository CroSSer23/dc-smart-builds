function hb.kotl_chakra_idle(hero, ctx, allow_fn)
	local ch = hb.find_ab(hero, {"keeper_of_the_light_chakra_magic", "keeper_of_the_light_chakra_magic_dc"}, allow_fn)
	if not ch or not has(hb.ab_beh(ch), B_UNIT) then return false end
	return hb.kotl_chakra(hero, ctx, allow_fn)
end

function hb.kotl_chakra(hero, ctx, allow_fn)
	local ch = hb.find_ab(hero, {"keeper_of_the_light_chakra_magic", "keeper_of_the_light_chakra_magic_dc"}, allow_fn)
	if not ch or not hb.ready_ok(hero, ch, ctx) then return false end
	if not has(hb.ab_beh(ch), B_UNIT) then return false end
	local range = hb.ab_range(hero, ch, 900)
	local amount = special(ch, {"mana_restore"})
	if amount <= 0 then amount = 125 end
	local reduction = special(ch, {"cooldown_reduction"})
	if reduction <= 0 then reduction = 2.5 end
	local beads = hb.rlc(hero, "prayer_beads")
	local best, rank, targets = nil, nil, 0
	for _, a in ipairs(hb.support_rows(hero, ctx)) do
		local u = a.unit
		local mana, cap = NPC.GetMana(u) or 0, NPC.GetMaxMana(u) or 0
		if a.d <= range and cap > 0 then
			local restored = math.max(0, math.min(1, (cap - mana) / amount))
			local missing = 1 - mana / cap
			local cdr = 0
			if #ctx.units > 0 then
				for slot = 0, 2 do
					local spell = NPC.GetAbilityByIndex(u, slot)
					if spell and spell ~= ch and hb.valid_ab(spell) and (Ability.GetLevel(spell) or 0) > 0 and not Ability.IsHidden(spell) then
						cdr = cdr + math.min(1, math.max(0, Ability.GetCooldown(spell) or 0) / reduction)
					end
				end
			end
			if restored >= 0.35 or missing > 0.60 or cdr >= 1.5 then
				targets = targets + 1
				local sc = restored * 0.52 + missing + math.min(2, cdr) * 0.20 + (mana / cap <= 0.2 and 0.45 or 0)
				if not rank or sc > rank then best, rank = u, sc end
			end
		end
	end
	if best and rank >= ((beads and targets >= 2) and 0.25 or 0.53) then return hb.cast_tgt(ch, best, ctx) end
	return false
end
function hb.kotl_peel(hero, ctx, bl)
	local hx, hy = origin(hero)
	local range = hb.ab_range(hero, bl, 600)
	local limit = math.min(370, hb.radius(bl, 550) - 25)
	local rows = hb.support_rows(hero, ctx)
	if hb.rlc(hero, "sanctified_shroud") then
		for _, a in ipairs(rows) do
			if a.hp < 0.65 and a.d <= range then return false end
		end
	end
	local function around(x, y)
		local n, touch = 0, false
		for _, u in ipairs(ctx.units) do
			local d = dist(x, y, u.x, u.y)
			if d <= limit and fight.volley_target(u) then n, touch = n + 1, touch or d <= 240 end
		end
		return n, touch
	end
	local n, touch = around(hx, hy)
	if n >= 2 or (touch and (ctx.trapped or ctx.kiting or ctx.hp < 0.53)) then return hb.cast_pos(bl, hx, hy, ctx) end
	local pick
	for _, a in ipairs(rows) do
		if a.unit ~= hero and a.hp < 0.6 and a.d <= range and (not pick or a.hp < pick.hp) then
			n, touch = around(a.x, a.y)
			if n >= 2 or (touch and a.hp < 0.4) then pick = a end
		end
	end
	if pick then return hb.cast_pos(bl, pick.x, pick.y, ctx) end
	return false
end
function hb.kotl(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local bl = hb.find_ab(hero, {"keeper_of_the_light_blinding_light"}, allow_fn)
	if bl and not ctx.dodge_only and hb.ready_ok(hero, bl, ctx) then
		local sent, cp, inst = hb.kotl_peel(hero, ctx, bl)
		if sent then return sent, cp, inst end
	end
	local sf = hb.find_ab(hero, {"keeper_of_the_light_spirit_form", "keeper_of_the_light_spirit_form_dc"}, allow_fn)
	if sf and not hb.has_mod(hero, "modifier_keeper_of_the_light_spirit_form") and hb.ready_ok(hero, sf, ctx)
		and (precious_ok(ctx) or #units >= (hb.rlc(hero, "wizards_staff") and 2 or 3)) then
		return hb.cast_nt(sf, ctx)
	end
	local okc, cpc, instc = hb.kotl_chakra(hero, ctx, allow_fn)
	if okc then return okc, cpc, instc end
	local rb = hb.find_ab(hero, {"keeper_of_the_light_radiant_bind_dc", "keeper_of_the_light_radiant_bind"}, allow_fn)
	if rb and hb.ready_ok(hero, rb, ctx) then
		local rng = hb.ab_range(hero, rb, 750)
		local beh = hb.ab_beh(rb)
		if has(beh, B_POINT) then
			local x, y, sc, hits = fight.best_circle(hx, hy, units, hb.radius(rb, 300), rng, 0.2, ctx.focus)
			if x and (hits >= 2 or sc >= 2.2) then
				return hb.cast_pos(rb, x, y, ctx)
			end
		elseif has(beh, B_UNIT) then
			local u = fight.kite_unit(ctx, rb, hx, hy, rng, 0)
			if u then return hb.cast_tgt(rb, u.npc, ctx) end
		end
	end
	local wisp = hb.find_ab(hero, {"keeper_of_the_light_will_o_wisp"}, allow_fn)
	if wisp and hb.ready_ok(hero, wisp, ctx) and precious_ok(ctx) then
		local rng = hb.ab_range(hero, wisp, 900)
		local x, y, sc, hits = fight.best_circle(hx, hy, units, 650, rng, 0.4, ctx.focus)
		if x and (hits >= 4 or sc >= 3.5) then
			return hb.cast_pos(wisp, x, y, ctx)
		end
	end
	if bl and hb.ready_ok(hero, bl, ctx) then
		local rng = hb.ab_range(hero, bl, 600)
		local brad = hb.radius(bl, 550)
		if hb.rlc(hero, "sanctified_shroud") then
			local pick, top
			for _, a in ipairs(hb.trows(hero, ctx)) do
				if a.d <= rng and a.hp < 0.65 then
					local s = 1 - a.hp + (a.hp < 0.25 and 1.5 or 0) + math.min(hb.enemies_in(units, a.x, a.y, 420), 3) * 0.045
					if not top or s > top then pick, top = a, s end
				end
			end
			if pick and hb.future_hits(units, pick.x, pick.y, brad, 0.2) >= 1 then
				return hb.cast_pos(bl, pick.x, pick.y, ctx)
			end
		end
		local x, y, sc, hits = fight.best_circle(hx, hy, units, brad, rng, 0.2, ctx.focus)
		if x and (hits >= 2 or sc >= 2.2 or hb.enemies_in(units, hx, hy, 350) >= 1) then
			return hb.cast_pos(bl, x, y, ctx)
		end
	end
	local ill_sf = hb.find_ab(hero, {"keeper_of_the_light_spirit_form_illuminate", "keeper_of_the_light_spirit_form_illuminate_dc"}, allow_fn)
	local ill = ill_sf or hb.find_ab(hero, {"keeper_of_the_light_illuminate", "keeper_of_the_light_illuminate_dc"}, allow_fn)
	if ill and hb.ready_ok(hero, ill, ctx) then
		local is_sf = (ill == ill_sf) or hb.has_mod(hero, "modifier_keeper_of_the_light_spirit_form")
		if is_sf or (ctx.hp >= 0.48 and hb.chanok(ctx, 320) and hb.can_channel(ctx)) then
			local x, y, sc, hits = fight.best_line(hx, hy, units, hb.radius(ill, 400), 1550, 900, 0.65, ctx.focus)
			if x and (hits >= 2 or sc >= 2.0 or (is_sf and ctx.focus and fight.elite(ctx.focus) and hb.rlc(hero, "celestial_saddle"))) then
				return hb.cast_pos(ill, x, y, ctx)
			end
		end
	end
	return false
end
