local function mark(ability)
	local idx, t = Entity.GetIndex(ability), GameRules.GetGameTime()
	local last = sent[idx]
	if last and t >= last and t - last < 1.2 and (Ability.GetCooldown(ability) or 0) <= 0 and (Ability.GetCooldownLength(ability) or 0) > 1.2 then
		fight.ab_block = fight.ab_block or {}
		fight.ab_block[idx] = t + 3
	end
	sent[idx] = t
	fight.last_cast_nm = Ability.GetName(ability)
	fight.last_cast_at = t
	local ok_o, owner = pcall(Entity.GetOwner, ability)
	if ok_o and owner and Entity.IsNPC(owner) then
		local f = cur_frame()
		local om = fight._om
		if not om or om.f ~= f or om.owner ~= owner then
			om = {f = f, owner = owner, left = NPC.GetMana(owner) or 0}
			fight._om = om
		end
		om.left = math.max(0, math.min(om.left, NPC.GetMana(owner) or 0) - math.max(0, Ability.GetManaCost(ability) or 0))
	end
	if ok_o and owner and (fight.last_cast_nm or ""):find("nothl_projection", 1, true) and not fight.last_cast_nm:find("_end", 1, true) then
		fight.nothl = {idx = Entity.GetIndex(owner), at = t, ab = ability}
	end
end

function fight.nothl_recent(hero)
	local s = fight.nothl
	if not s or not hero or s.idx ~= Entity.GetIndex(hero) then return false end
	local dt = GameRules.GetGameTime() - s.at
	if dt < 0 or dt > 13 or not Entities.Contains(s.ab) then return false end
	return Ability.IsHidden(s.ab) or (Ability.GetCooldown(s.ab) or 0) > 0
end

function fight.nothl_on(hero)
	if not fight.nothl_recent(hero) then return false end
	local s = fight.nothl
	local f = cur_frame()
	if s.f == f then return s.v end
	local v = false
	for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
		local name = Modifier.GetName(m) or ""
		if name:find("nothl", 1, true) and not name:find("nothl_sigil", 1, true) then v = true break end
	end
	if not v then
		local e = NPC.GetAbility(hero, "dazzle_nothl_projection_end_dc") or NPC.GetAbility(hero, "dazzle_nothl_projection_end")
		v = e ~= nil and not Ability.IsHidden(e)
	end
	s.f, s.v = f, v
	return v
end

local SINGLE_OK = {"plague_ward", "land_mines", "sticky_bomb", "the_calling", "frogstomp", "shrapnel", "ion_shell", "counter_helix"}

local function single_ok_spell(ability)
	local name = Ability.GetName(ability) or ""
	for _, kw in ipairs(SINGLE_OK) do
		if name:find(kw, 1, true) then return true end
	end
	return false
end

function fight.channel_unsafe(hero)
	local f = cur_frame()
	local c = fight.chan_c
	if not c then c = {}; fight.chan_c = c end
	if c.f == f and c.h == hero then return c.v end
	local v = false
	if not fight.brawl and fight.opt_on("dc_channel_guard_ui") then
		local H = __require("assets.dc_hazard")
		local t = GameRules.GetGameTime()
		v = H ~= nil and H.finale_channel_unsafe ~= nil and (H.finale_channel_unsafe(hero, t) or H.wheel_unresolved(hero, t)) or false
	end
	c.f, c.h, c.v = f, hero, v
	return v
end

function fight.spell_silenced(hero)
	return NPC.HasState(hero, SILENCED) or NPC.HasModifier(hero, "modifier_item_mask_of_madness_berserk")
end

local function ready(hero, ability, ctx)
	if not ability or Ability.GetLevel(ability) <= 0 or Ability.IsHidden(ability) or fight.nothl_on(hero) then return false end
	if not (Ability.GetName(ability) or ""):find("^item_") and fight.spell_silenced(hero) then return false end
	if fight.channel_unsafe(hero) and has(Ability.GetBehavior(ability) or 0, 128) then return false end
	if not Ability.IsCastable(ability, fight.order_mana(hero, ctx)) then return false end

	local idx = Entity.GetIndex(ability)
	local last = sent[idx]
	if last then
		local dt = GameRules.GetGameTime() - last
		if dt < 0 then
			sent[idx] = nil
		elseif dt < (((Ability.GetName(ability) or ""):find("counter_helix", 1, true) and fight.has_relic(hero, "raging_rotor")) and 0.14 or 0.32 + fight.cast_delay(ability, 0)) then
			return false
		end
	end
	return not Ability.IsActivated or Ability.IsActivated(ability) ~= false
end

local CHAKRAMS = {{"shredder_chakram", "shredder_return_chakram"}, {"shredder_chakram_2", "shredder_return_chakram_2"}, {"shredder_twisted_chakram", "shredder_return_twisted_chakram"}}

function fight.note_blink(hero, x, y)
	fight.last_blink = {hero = hero, x = x, y = y, at = GameRules.GetGameTime()}
end

local function cast_point(ability, x, y, ctx)
	local pos = Vector(x, y, Entity.GetAbsOrigin(ctx.hero).z)
	if not fight.cast_route_ok(ctx.tag, ability, pos) then return false end
	if Ability.CastPosition(ability, pos, false, ctx.push == true, true, ctx.tag) == false then return false end
	mark(ability)
	local name = Ability.GetName(ability)
	if name:find("^shredder_chakram") or name == "shredder_twisted_chakram" then
		chakram_spot[name] = Vector(x, y, Entity.GetAbsOrigin(ctx.hero).z)
	end
	return true
end

local function attack_damage(hero)
	return (NPC.GetMinDamage(hero) or 0) + (NPC.GetBonusDamage(hero) or 0)
end

local SUMMON_KEYS = {"tempest_double", "phantasm", "summon", "golem", "serpent_ward", "exorcism",
	"call_of_the_wild", "spirit_bear", "broodmother_spider", "familiar", "hound", "warlock_golem", "clone",
	"forge_spirit", "fury_swipes"}
local function clone_spell(ability)
	local n = ability and (Ability.GetName(ability) or ""):lower() or ""
	for _, k in ipairs(SUMMON_KEYS) do
		if n:find(k, 1, true) then return true end
	end
	return false
end

local function hp_in(units, hits_of, hero)
	local total = 0
	for _, u in ipairs(units) do
		if hits_of(u) then total = total + (u.big and math.huge or u.hp) end
	end
	return total - attack_damage(hero) * 1.2
end

DC_COMBAT = {careful = function() return false end}

local function precious(ability)
	if clone_spell(ability) then return false end
	if Ability.IsUltimate(ability) then return true end
	return (Ability.GetCooldownLength(ability) or 0) >= 30
end

local function precious_ok(ctx)
	local careful = DC_COMBAT.careful() == true
	local heavy = 0
	for _, u in ipairs(ctx.units or {}) do
		if u.big or u.hero then return true end
		if (u.hits_to_kill or 99) > (careful and 2.6 or 2.0) then heavy = heavy + 1 end
	end
	return heavy >= (careful and 6 or 3) or (not careful and #(ctx.units or {}) >= 5)
end

local function worth(score, hits, ctx, ability)
	if ability and clone_spell(ability) then return #ctx.units >= 1 end
	if hits <= 0 then return false end
	if ability and ctx.lead == ability then return not precious(ability) or hits >= 2 or score >= 2.5 end
	if ability and precious(ability) then
		if not precious_ok(ctx) then return false end
		local careful = DC_COMBAT.careful() == true
		if hits == 1 then
			return score >= 3.0
		end
		if hits == 2 then
			return score >= 3.5
		end
		return hits >= (careful and 4 or 3)
	end
	local cd = (ability and Ability.GetCooldownLength(ability)) or 0
	if cd > 14 then
		return hits >= 2 or score >= 2.8
	end
	if score >= 3 then return true end
	if hits >= ctx.min_hits then return true end
	if ability and not Ability.IsUltimate(ability) then
		if single_ok_spell(ability) and (ctx.mana >= 0.18 or (Ability.GetManaCost(ability) or 0) <= 0) then return true end
		if cd <= 14 and (ctx.mana >= 0.35 or (ctx.kiting and ctx.mana >= 0.25)) and score >= 1 then
			return true
		end
	end
	return false
end


