__loaders["assets.dc_shared"] = function()
local shared = {}
local clock_last, clock_shift = 0, 0
function shared.now()
	local t = (GameRules.GetGameTime() or 0) + clock_shift
	if t < clock_last - 0.5 then
		clock_shift = clock_shift + (clock_last - t)
		t = clock_last
	end
	clock_last = t
	return t
end
local level_name, level_until = "", 0
function shared.level()
	local t = os.clock()
	if t >= level_until or t < level_until - 0.25 then
		level_name = Engine.GetLevelNameShort() or ""
		level_until = t + 0.25
	end
	return level_name
end
local spell_memo = {}
function shared.hero_spell(hero, name, deep)
	local ab = NPC.GetAbility(hero, name)
	if ab then return ab end
	local t = shared.now()
	local memo = spell_memo[name]
	if memo and memo.hero == hero then
		if memo.ab then
			local ok, nm = pcall(Ability.GetName, memo.ab)
			if ok and nm == name then return memo.ab end
		elseif t < memo.until_t then
			return nil
		end
	end
	local found
	for i = 0, 47 do
		local ok, a = pcall(NPC.GetAbilityByIndex, hero, i)
		if ok and a and Ability.GetName(a) == name then
			found = a
			break
		end
	end
	if not found and deep and Abilities and Abilities.GetAll then
		for _, a in ipairs(Abilities.GetAll() or {}) do
			if Ability.GetName(a) == name and Ability.GetOwner(a) == hero then
				found = a
				break
			end
		end
	end
	spell_memo[name] = {hero = hero, ab = found, until_t = t + 2}
	return found
end
return shared
end

