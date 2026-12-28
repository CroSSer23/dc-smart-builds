fight._reset_brains = function()
	fight.meteor, fight.meteor_watch = nil, nil
	fight._receipts, fight.sh_saws = {}, {}
	local shared = __require("assets.dc_shared")
	shared.static_watch, shared.static_hits = nil, nil
	inv_reset_mem(0)
	bex_mem.last_seen, bex_mem.shriek_t, bex_mem.shriek_dx, bex_mem.shriek_dy, bex_mem.shriek_mass = 0, 0, 0, 0, false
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
	if fight.invoker_refresh and (NPC.GetUnitName(hero) or ""):find("invoker", 1, true) then
		return not (item and Ability.GetName(item) == "item_ex_machina") and fight.invoker_refresh(hero, ctx, left)
	end
	for i = 0, 5 do
		local ab = NPC.GetAbilityByIndex(hero, i)
		if ab and Entities.Contains(ab) and fight.is_ab(ab) and Ability.IsUltimate(ab) and Ability.GetLevel(ab) > 0
			and not Ability.IsHidden(ab) and (not Ability.IsActivated or Ability.IsActivated(ab) ~= false)
			and Ability.GetCooldown(ab) > 10 and left >= (Ability.GetManaCost(ab) or 0)
			and fight.refresh_followup(ctx, ab) then return true end
	end
	return false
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

