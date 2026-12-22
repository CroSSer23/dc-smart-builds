hb.SUPPORT = {
	keeper_of_the_light = function(hero, ctx, allow_fn) return hb.kotl_chakra_idle(hero, ctx, allow_fn) end,
}
function fight.support_idle(hero, ctx, allow_fn)
	if #ctx.units > 0 or ctx.dodge_pending or ctx.dodge_only or ctx.exit_rush or fight.brawl or not Entity.IsAlive(hero) or NPC.HasState(hero, SILENCED) or NPC.IsStunned(hero)
		or NPC.IsChannellingAbility(hero) then return false end
	ctx.idle_support = true
	local key = (NPC.GetUnitName(hero) or ""):lower():gsub("^npc_dota_hero_", ""):gsub("_dc$", "")
	local fn = hb.SUPPORT[key]
	if not fn then return false end
	return fn(hero, ctx, allow_fn)
end
function fight.aw_hold(hero, units, t)
	return hb.aw_hold(hero, units, t)
end
function hb.unsafe(ctx, x, y)
	local f = ctx.danger_fn or rd.shared.danger_at
	return f ~= nil and (f(x, y) or 0) > 0
end
function hb.protected(a)
	return hb.has_mod(a, "modifier_dazzle_shallow_grave") or hb.has_mod(a, "modifier_dazzle_shallow_grave_dc")
		or hb.has_mod(a, "modifier_oracle_false_promise") or hb.has_mod(a, "modifier_oracle_false_promise_dc")
		or hb.has_mod(a, "modifier_oracle_false_promise_timer") or hb.has_mod(a, "modifier_oracle_false_promise_timer_dc")
end
function hb.lethal(a, ctx)
	if fight.brawl then return false end
	local f, idx = cur_frame(), Entity.GetIndex(a)
	local lc = hb.lethal_c
	if not lc or lc.f ~= f then
		lc = {f = f}
		hb.lethal_c = lc
	end
	local r = lc[idx]
	if r == nil then
		local d = __require("assets.dc_dodger")
		r = d ~= nil and d.oracle_lethal ~= nil and d.oracle_lethal(a, ctx.diff) == true
		lc[idx] = r
	end
	return r
end
function fight.has_relic(hero, key)
	if not hero or not key then return false end
	local stem = "dark_carnival_relic_" .. key
	return NPC.HasModifier(hero, "modifier_item_" .. stem) or NPC.HasModifier(hero, "modifier_" .. stem)
		or NPC.GetItem(hero, "item_" .. stem, true) ~= nil
end
function fight.combat_health(hero, hp)
	if not fight.has_relic(hero, "gorgons_gem") then return hp end
	local cap = NPC.GetMaxMana(hero) or 0
	if cap <= 0 then return hp end
	local maxhp = math.max(1, Entity.GetMaxHealth(hero) or 1)
	local mana = math.max(0, NPC.GetMana(hero) or 0)
	return math.min(hp, (maxhp * hp + mana) / (maxhp + cap)), mana, cap
end
function hb.relic_item(hero, key)
	local name = "item_dark_carnival_relic_" .. key
	local mod = NPC.GetModifier and NPC.GetModifier(hero, "modifier_" .. name)
	local item = mod and Modifier and Modifier.GetAbility and Modifier.GetAbility(mod)
	if not hb.valid_ab(item) then item = NPC.GetItem(hero, name, true) end
	return hb.valid_ab(item) and item or nil
end
function hb.kv(ab, key, base)
	local v = ab and special(ab, {key}) or 0
	return v > 0 and v or base
end
