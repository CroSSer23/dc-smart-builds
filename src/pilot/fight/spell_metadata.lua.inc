local RADIUS_KEYS = {"radius", "aoe_radius", "area_of_effect", "impact_radius", "blast_radius", "explosion_radius",
	"damage_radius", "active_radius", "debuff_radius", "light_strike_array_aoe", "hit_radius", "trap_radius",
	"whirling_radius", "starfall_radius", "shock_radius", "torrent_radius", "slow_radius", "burn_radius", "aoe", "radius_tooltip",
	"leap_radius", "freezing_field_radius", "freezing_field_aoe", "freezing_field_damage_radius", "freezing_field_radius_slows"}
local WIDTH_KEYS = {"width", "end_radius", "collision_radius", "start_radius", "arrow_width", "wave_width", "dragon_slave_width_end",
	"spear_width", "blast_width_end", "ghostship_width", "radius_end", "width_end", "hook_width"}
local LENGTH_KEYS = {"distance", "length", "range", "dash_range", "arrow_range", "dragon_slave_distance", "spear_range",
	"travel_distance", "ghostship_distance", "blast_range", "max_distance"}
local SPEED_KEYS = {"speed", "projectile_speed", "arrow_speed", "wave_speed", "dragon_slave_speed", "spear_speed", "travel_speed"}

local SKIP = {"_stop$", "_release$", "_end$", "_cancel$", "^kunkka_return", "^kunkka_x_marks_the_spot", "return_chakram", "return_twisted_chakram", "^invoker_quas", "^invoker_wex",
	"^invoker_exort", "^invoker_invoke", "ghost_walk", "^mirana_invis", "switch_weapons", "timber_chain", "minefield_sign",
	"companion_run", "crystal_clone", "^hoodwink_sharpshooter", "switch_stance", "^mirana_leap", "^dark_carnival_respawn$",
	"keeper_of_the_light_recall", "largo_song", "amphibian_rhapsody", "bullbelly", "hotfeet", "island_elixir", "good_vibrations", "kez_shodo_sai", "mars_bulwark", "suicide_launch", "tree_dance", "primal_spring", "dawnbreaker_converge"}
local SAVES = {
	shallow_grave = true, false_promise = true, frost_shield = true, press_the_attack = true, dark_seer_surge = true,
	marci_bodyguard = true, shadow_wave = true, cold_embrace = true, solar_guardian = true, time_lapse = true,
	blade_fury = true, voodoo_restoration = true, shadow_dance = true, windrunner_windrun = true,
	resonant_pulse = true, reactive_tazer = true, enrage = true, blur = true, snakekiss = true,
}

function fight.skipped(name)
	local cache = fight._skip_cache
	if not cache then cache = {}; fight._skip_cache = cache end
	local hit = cache[name]
	if hit ~= nil then return hit end
	local base = name:gsub("_dc$", "")
	for _, pattern in ipairs(SKIP) do
		if base:find(pattern) then
			cache[name] = true
			return true
		end
	end
	cache[name] = false
	return false
end

local function is_save(name)
	local base = name:gsub("_dc$", "")
	for key in pairs(SAVES) do
		if base:find(key, 1, true) then return true end
	end
	return false
end

local B_HIDDEN, B_PASSIVE, B_NO_TARGET, B_UNIT, B_POINT, B_AOE = 1, 2, 4, 8, 16, 32
local B_TOGGLE, B_DIRECTIONAL, B_ATTACK = 512, 1024, 131072
local TEAM_ENEMY_BIT = 2

local function has(flags, bit)
	return flags % (bit * 2) >= bit
end

local function special(ability, keys)
	local level = math.max(1, Ability.GetLevel(ability))
	for _, key in ipairs(keys) do
		local v = Ability.GetLevelSpecialValueFor(ability, key, level)
		if v and v > 0 then return v end
	end
	return 0
end

function fight.spell_info(ability)
	local flags = Ability.GetBehavior(ability, false) or Ability.GetBehavior(ability) or 0
	local idx = Entity.GetIndex(ability)
	local lvl = Ability.GetLevel(ability) or 0
	local now_c = os.clock()
	local sc = fight._sinfo
	if sc then
		local hit = sc[idx]
		if hit and hit.lvl == lvl and hit.flags == flags and now_c < hit.until_t and fight._sinfo_ab[idx] == ability then
			return hit.info or nil
		end
	else
		sc = {}
		fight._sinfo = sc
		fight._sinfo_ab = {}
	end
	fight._sinfo_ab[idx] = ability
	local function remember(value)
		sc[idx] = {lvl = lvl, flags = flags, until_t = now_c + 0.45, info = value}
		return value or nil
	end
	local ability_name = (Ability.GetName(ability) or ""):lower()
	local has_active = has(flags, B_NO_TARGET) or has(flags, B_POINT) or has(flags, B_UNIT) or has(flags, B_TOGGLE)
	if (has(flags, B_PASSIVE) or has(flags, B_ATTACK)) and not has_active then
		return remember(false)
	end
	local info = {
		radius = special(ability, RADIUS_KEYS),
		width = 0, length = 0,
		speed = special(ability, SPEED_KEYS),
		delay = fight.cast_delay(ability, 0),
		range = Ability.GetCastRange(ability) or 0,
	}
	if ability_name:find("counter_helix", 1, true) and info.radius <= 0 then
		info.radius = 275
	end
	local is_self_transform_ult = ability_name:find("spirit_form", 1, true)
		or ability_name:find("ursa_enrage", 1, true)
		or ability_name:find("gods_strength", 1, true)
		or ability_name:find("chemical_rage", 1, true)
		or ability_name:find("howling_mass", 1, true)
		or ability_name:find("battle_trance", 1, true)
		or ability_name:find("stone_gaze", 1, true)
		or ability_name:find("flak_cannon", 1, true)
	if is_self_transform_ult and has(flags, B_NO_TARGET) then
		info.kind = "buff"
		info.range = ability_name:find("spirit_form", 1, true) and 1150 or 750
		return remember(info)
	end
	if ability_name:find("chakra_magic", 1, true) then
		info.kind = "chakra"
		if info.range <= 0 then info.range = 900 end
		return remember(info)
	elseif ability_name:find("illuminate", 1, true) and not ability_name:find("_end$", 1) then
		info.kind = "line"
		info.width = math.max(info.width, 375)
		info.length = math.max(info.length, info.range, 1550)
		info.speed = math.max(info.speed, 900)
		info.delay = math.max(info.delay, 0.75)
		return remember(info)
	elseif ability_name:find("blinding_light", 1, true) then
		info.kind = "ground"
		info.radius = math.max(info.radius, 600)
		if info.range <= 0 then info.range = 600 end
		return remember(info)
	elseif ability_name:find("will_o_wisp", 1, true) then
		info.kind = "ground"
		info.radius = math.max(info.radius, 650)
		if info.range <= 0 then info.range = 900 end
		return remember(info)
	elseif ability_name == "bex_shriek" or ability_name == "bex_shriek_dc" then
		if has(flags, B_NO_TARGET) and not has(flags, B_POINT) then
			info.kind = "around"
			info.radius = math.max(info.radius, 550)
		else
			info.kind = "line"
			info.width = math.max(info.width, 280)
			info.length = math.max(info.length, info.range, 800)
		end
		return remember(info)
	elseif ability_name:find("fates_edict", 1, true) then
		info.kind = "edict"
		if info.range <= 0 then info.range = 850 end
		return remember(info)
	elseif ability_name:find("brilliance_aura", 1, true) and has(flags, B_UNIT) then
		info.kind = "chakra"
		if info.range <= 0 then info.range = 800 end
		return remember(info)
	elseif (ability_name:find("magnetic_field", 1, true) or ability_name:find("summon_runes", 1, true)
		or ability_name:find("tempest_double", 1, true) or ability_name:find("nothl_projection", 1, true)) and has(flags, B_POINT) then
		info.kind = "self_point"
		info.self_offset = ability_name:find("magnetic_field", 1, true) and 0 or (ability_name:find("summon_runes", 1, true) and 110 or 160)
		if info.range <= 0 then info.range = 700 end
		return remember(info)
	elseif ability_name:find("marci_grapple", 1, true) and not ability_name:find("throw", 1, true) then
		info.kind = "unit"
		if info.range <= 0 then info.range = 175 end
		return remember(info)
	elseif ability_name:find("^shredder_chakram") or ability_name == "shredder_twisted_chakram" then
		info.kind = "ground"
		info.radius = math.max(info.radius, 200)
		if info.range <= 0 then info.range = 1200 end
		return remember(info)
	elseif ability_name:find("sniper_headshot", 1, true) and has(flags, B_POINT) then
		info.kind = "line"
		info.width = math.max(info.width, 300)
		info.length = math.max(info.length, info.range, 600)
		return remember(info)
	elseif ability_name:find("sniper_take_aim", 1, true) then
		info.kind = "take_aim"
		return remember(info)
	elseif ability_name:find("focusfire", 1, true) and not ability_name:find("cancel", 1, true) then
		info.kind = "focusfire"
		if info.range <= 0 then info.range = 600 end
		return remember(info)
	elseif ability_name:find("freezing_field", 1, true) and has(flags, B_POINT) then
		info.kind = "ground"
		info.radius = math.max(info.radius, 650)
		if info.range <= 0 then info.range = 900 end
		return remember(info)
	elseif ability_name:find("starfall", 1, true) and has(flags, B_POINT) then
		info.kind = "ground"
		info.radius = math.max(info.radius, 450)
		if info.range <= 0 then info.range = 900 end
		return remember(info)
	elseif ability_name:find("dawnbreaker_luminosity", 1, true) and has(flags, B_NO_TARGET) then
		info.kind = "buff"
		info.range = 650
		return remember(info)
	elseif ability_name:find("purifying_flames", 1, true) then
		info.kind = "flames"
		if info.range <= 0 then info.range = 850 end
		return remember(info)
	end
	local b_vector = (Enum and Enum.AbilityBehavior and Enum.AbilityBehavior.DOTA_ABILITY_BEHAVIOR_VECTOR_TARGETING) or 1073741824
	if has(flags, b_vector) and not has(flags, B_UNIT) then
		info.kind = "vector"
		if info.range <= 0 then info.range = 900 end
		if info.radius <= 0 then info.radius = 280 end
		return remember(info)
	end
	if info.radius <= 0 and Ability.IsUltimate(ability) then
		info.radius = 750
		log("ult radius fallback:", ability_name, "=> 750")
	end
	local enemy_unit = has(flags, B_UNIT) and has(Ability.GetTargetTeam(ability) or 0, TEAM_ENEMY_BIT)
	if ability_name:find("ion_shell", 1, true) or ability_name:find("bristling_shield", 1, true)
		or ability_name:find("eldritch_grasp", 1, true) then
		info.kind = "shell"
		info.shell_cd = ability_name:find("eldritch_grasp", 1, true) and 9 or 18
		return remember(info)
	end
	if is_save(ability_name) then
		info.kind = "save"
	elseif has(flags, B_TOGGLE) then
		info.kind = "toggle"
	elseif enemy_unit and has(flags, B_POINT) then
		info.width = special(ability, WIDTH_KEYS)
		if info.width > 0 or (info.speed > 0 and info.radius > 0 and info.radius <= 200) then
			info.kind = "line"
			info.width = math.max(info.width, info.radius * 2)
			info.length = math.max(special(ability, LENGTH_KEYS), info.range)
		elseif info.radius > 0 then
			info.kind = "ground"
		else
			info.kind = "unit"
		end
	elseif enemy_unit then
		info.kind = "unit"
	elseif has(flags, B_UNIT) and not has(flags, B_POINT) then
		info.kind = "self"
	elseif has(flags, B_POINT) then
		info.width = special(ability, WIDTH_KEYS)
		local projectile = info.speed > 0 and info.radius > 0 and info.radius <= 200
		if projectile then info.width = math.max(info.width, info.radius * 2) end
		if has(flags, B_DIRECTIONAL) or projectile or (info.width > 0 and not has(flags, B_AOE)) then
			info.kind = "line"
			info.length = math.max(special(ability, LENGTH_KEYS), info.range)
			if info.width <= 0 then info.width = 150 end
		else
			info.kind = "ground"
		end
	elseif has(flags, B_NO_TARGET) then
		info.kind = info.radius > 0 and "around" or "buff"
	else
		return remember(false)
	end
	return remember(info)
end

