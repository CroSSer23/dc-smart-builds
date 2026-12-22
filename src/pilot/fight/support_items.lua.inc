local function cast_friendly_item(item, beh, ctx, prefer_ally)
	local hero = ctx.hero
	if has(beh, B_NO_TARGET) then
		if fight.item_buff_active(hero, item) then return false end
		if Ability.CastNoTarget(item, false, ctx.push == true, true, ctx.tag) == false then return false end
		mark(item)
		return true
	elseif has(beh, B_UNIT) then
		local tgt = hero
		if prefer_ally then
			local ahp, _, au = ally_stats(ctx)
			if au and ahp < ctx.hp - 0.15 and ahp < 0.68 then
				local hx, hy = origin(hero)
				local ax, ay = origin(au)
				local rng = Ability.GetCastRange(item) + NPC.GetCastRangeBonus(hero)
				if rng <= 0 or dist(hx, hy, ax, ay) <= rng + 60 then tgt = au end
			end
		end
		if tgt ~= hero and fight.item_buff_active(tgt, item) then
			if ctx.hp >= 0.78 then return false end
			tgt = hero
		end
		if fight.item_buff_active(tgt, item) or not fight.cast_route_ok(ctx.tag, item, Entity.GetAbsOrigin(tgt))
			or fight.target_order(ctx, item, tgt) == false then return false end
		mark(item)
		return true
	elseif has(beh, B_POINT) then
		local hx, hy = origin(hero)
		return cast_point(item, hx, hy, ctx)
	end
	return false
end


