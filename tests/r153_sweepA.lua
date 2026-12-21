local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function fragment(first, last, env, optional)
	local i = src:find(first, 1, true)
	if optional and not i then return false end
	assert(i, first)
	local j = assert(src:find(last, i + #first, true), last)
	assert(load(src:sub(i, j - 1), "sweepA", "t", setmetatable(env, {__index = _G})))()
	return true
end
local function yes() return true end
local function no() return false end
local function zero() return 0 end
local function has(flags, bit) return flags % (bit * 2) >= bit end
local function dist(ax, ay, bx, by) return math.sqrt((ax - bx) ^ 2 + (ay - by) ^ 2) end
local B_UNIT, B_NO_TARGET, B_POINT = 8, 4, 32

do
	local casts = 0
	local hb = {find_ab = function() return {name = "chakra"} end, ready_ok = yes, ab_beh = function() return B_NO_TARGET end}
	local fight = {cast_spell = function() casts = casts + 1 return true end}
	fragment("function hb.kotl_chakra(hero, ctx, allow_fn)", "function hb.kotl(hero, ctx, allow_fn)",
		{hb = hb, fight = fight, has = has, B_UNIT = B_UNIT, special = zero})
	local ok = hb.kotl_chakra({}, {units = {}}, nil)
	assert(not ok and casts == 0, "kotl chakra without a unit target must not cast")
end

do
	local probed = false
	local hb = {ready_ok = function() probed = true return false end}
	local fight = {}
	fragment("function fight.solar_guardian(hero, ab, ctx, rescue)", "function hb.db_pulse(",
		{hb = hb, fight = fight, NPC = {IsChannellingAbility = no}})
	fight.solar_guardian({}, {}, {hp = 0.9, trapped = true})
	assert(probed, "solar guardian must stay available while trapped")
end

do
	local hero = {idx = 1, x = 0, y = 0, hp = 0.9}
	local ally = {idx = 2, x = 1120, y = 0, hp = 0.3}
	local hb = {team_obs = nil, enemies_in = zero}
	local fight = {brawl = false, heroes = function() return {hero, ally} end, solar_guardian = no}
	local cast = {}
	local env = {
		hb = hb, fight = fight, has = has, dist = dist, special = zero, B_NO_TARGET = B_NO_TARGET,
		origin = function(u) return u.x, u.y end,
		rd = {ROOTED = 64}, OUT_OF_GAME = 128, HEXED = 256, SILENCED = 512,
		Entities = {Contains = yes},
		Entity = {IsAlive = yes, IsDormant = no, GetTeamNum = function() return 2 end,
			GetHealth = function(u) return u.hp * 100 end, GetMaxHealth = function() return 100 end,
			GetIndex = function(u) return u.idx end},
		NPC = {IsIllusion = no, HasState = no, IsStunned = no, GetAbility = no,
			GetAttackRange = function() return 150 end, GetAttackRangeBonus = zero},
		Ability = {GetLevel = function() return 1 end},
	}
	fragment("function hb.aid_target(hero, ctx, rng", "function hb.urgent_save(", env)
	fragment("function hb.aw_aid_target(", "function hb.aw_cast_flux(", env)
	fragment("function hb.dawnbreaker(hero, ctx, allow_fn)", "function hb.sb_charging(hero)", env)
	local abs = {
		dawnbreaker_solar_guardian = {name = "sg"}, dawnbreaker_celestial_hammer = {name = "ch"},
		dawnbreaker_luminosity_dc = {name = "lum"}, dawnbreaker_fire_wreath = false,
	}
	hb.find_ab = function(_, names) return abs[names[1]] or nil end
	hb.valid_ab, hb.ready_ok = yes, yes
	hb.rlc = function(_, nm) return nm == "gleaming_hammer" end
	hb.db_pulse = function() return 500, 0 end
	hb.ab_range = function(_, _, r) return r end
	hb.ab_beh = function() return B_NO_TARGET end
	hb.contact = function() return 1, false end
	hb.cast_pos = function(ab) cast[#cast + 1] = ab.name return true end
	hb.cast_nt = function(ab) cast[#cast + 1] = ab.name return true end
	hb.dawnbreaker(hero, {hp = 0.9, units = {}, kiting = false}, nil)
	assert(cast[1] == "lum", "hammer rescue must use the exact cast range, got " .. tostring(cast[1]))
end

do
	local clone, hero = {name = "clone", idx = 9}, {name = "hero", idx = 1}
	local slots = {[0] = {name = "item_mjollnir"}, [1] = {name = "item_slippers_of_the_abyss"}}
	local used, orders = {}, {}
	local hb = {
		valid_ab = yes, AW_CLONE_TOGGLE_ITEMS = {}, AW_CLONE_ALLY_ORDER = {}, AW_CLONE_SELF_ITEMS = {},
		AW_CLONE_POINT_ITEMS = {}, AW_CLONE_TARGET_ITEMS = {}, AW_CLONE_ALLY_MODS = {}, AW_DEBUFF_MODS = {},
		aw_item_ready = no, ab_range = function(_, _, r) return r end,
		aw_clone_order = function(_, who, ord, tgt, _, it) orders[#orders + 1] = {who = who, ord = ord, tgt = tgt, it = it.name} return true end,
	}
	local fight = {
		nearest = no,
		use_item = function(it, ictx)
			used[#used + 1] = it.name
			assert(ictx.hero == clone and ictx.double_order, "clone items must run through the shared item rules")
			return ictx.double_order(it, it.name == "item_mjollnir" and hero or nil)
		end,
	}
	fragment("function hb.aw_clone_use_items(", "function hb.aw_clone_nearby_rune(", {
		hb = hb, fight = fight, dist = dist, MUTED = 1, ready = yes,
		origin = function() return 0, 0 end,
		GameRules = {GetGameTime = function() return 10 end},
		Entity = {GetAbsOrigin = function() return {x = 0, y = 0, z = 0} end, GetHealth = function() return 50 end,
			GetMaxHealth = function() return 100 end, IsDormant = no},
		NPC = {GetMana = function() return 500 end, HasState = no, HasModifier = no,
			GetItemByIndex = function(_, i) return slots[i] end},
		Ability = {GetName = function(it) return it.name end, GetManaCost = zero, IsCastable = yes},
		Enum = {UnitOrder = {DOTA_UNIT_ORDER_CAST_TARGET = 6, DOTA_UNIT_ORDER_CAST_NO_TARGET = 8,
			DOTA_UNIT_ORDER_CAST_TOGGLE = 10, DOTA_UNIT_ORDER_CAST_POSITION = 5}},
		Vector = function(x, y, z) return {x = x, y = y, z = z} end,
	})
	local foe = {npc = {}, x = 300, y = 0, hp = 500}
	local fired = hb.aw_clone_use_items({}, clone, hero, true, {foe}, foe, {allow_item = yes, tag = "dc_selfplay", push = false}, false)
	assert(used[1] == "item_mjollnir" and used[2] == "item_slippers_of_the_abyss", "clone must use Mjollnir and Slippers through fight.use_item")
	assert(fired == 2 and orders[1].tgt == hero and orders[1].ord == 6 and orders[2].ord == 8 and orders[2].it == "item_slippers_of_the_abyss")
end

do
	local hero, foe = {}, {}
	local fight = {busy = no}
	local spot = {}
	local env = {
		fight = fight, spot = spot, ui = {fight = {Get = yes}},
		run = {on = true, next_order = 0, hazard_hold = 0, manual_until = 0},
		shared = {dodge_resume_at = 9.9, dodge_until = 0},
		attack_interval = function() return 1 end,
		Entity = {IsEntity = yes, IsAlive = yes}, NPC = {HasModifier = no},
	}
	fragment("function fight.lc_duel_live(", "fight.legion_items, fight.legion_rescue = ", env, true)
	fragment("function spot.resume_window(hero, t)", "function spot.hold_in_range(hero, t, frontline)", env)
	fight.lc_duel = {owner = hero, npc = foe, at = 0, until_t = 5}
	assert(spot.resume_window(hero, 10), "an expired Duel must not block the dodge resume window")
	assert(fight.lc_duel == nil, "an expired Duel must be cleared")
	fight.lc_duel = {owner = hero, npc = foe, at = 9.8, until_t = 15}
	assert(not spot.resume_window(hero, 10), "a live Duel must still hold the resume window")
end
print("r153 sweepA ok")
