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
function shared.in_camp(cache)
	local t = os.clock()
	if cache._in_mode_t and t < cache._in_mode_t then return cache._in_mode_v end
	local v = Engine.IsInGame() and Engine.GetLevelNameShort() == "camp"
	cache._in_mode_v, cache._in_mode_t = v, t + 0.25
	return v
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
local CYR = {[0xA5] = 0x490, [0xA8] = 0x401, [0xAA] = 0x404, [0xAF] = 0x407, [0xB2] = 0x406, [0xB3] = 0x456,
	[0xB4] = 0x491, [0xB8] = 0x451, [0xBA] = 0x454, [0xBF] = 0x457}
function shared.utf8(s)
	if utf8.len(s) then return s end
	return (s:gsub("[\128-\255]", function(c)
		local b = c:byte()
		local code = b >= 0xC0 and b + 0x350 or CYR[b]
		return code and utf8.char(code) or ""
	end))
end
function shared.hash32(s)
	local byte, h, n, i = string.byte, 2166136261, #s, 1
	while i + 7 <= n do
		local a, b, c, d, e, f, g, k = byte(s, i, i + 7)
		h = ((h ~ a) * 16777619) & 0xffffffff
		h = ((h ~ b) * 16777619) & 0xffffffff
		h = ((h ~ c) * 16777619) & 0xffffffff
		h = ((h ~ d) * 16777619) & 0xffffffff
		h = ((h ~ e) * 16777619) & 0xffffffff
		h = ((h ~ f) * 16777619) & 0xffffffff
		h = ((h ~ g) * 16777619) & 0xffffffff
		h = ((h ~ k) * 16777619) & 0xffffffff
		i = i + 8
	end
	for j = i, n do h = ((h ~ byte(s, j)) * 16777619) & 0xffffffff end
	return h
end
return shared
end

