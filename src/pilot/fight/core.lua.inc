__loaders["assets.dc_fight"] = function()
local fight = {}

local _dbg_w
local function log(...)
	if (...) == "reactive" then
		local sh = __require("assets.dc_shared")
		if sh and sh.jlog then pcall(sh.jlog, ...) end
	end
	if not (Log and Log.Write) then return end
	if _dbg_w == nil and Menu and Menu.Find then
		_dbg_w = Menu.Find("Miscellaneous", "Other", "Dark Carnival", "Leave & Service", "Compatibility", "Debug Log")
			or Menu.Find("Miscellaneous", "Other", "Dark Carnival", "Выход и сервис", "Compatibility", "Debug Log")
			or false
	end
	if not _dbg_w or not _dbg_w:Get() then return end
	local parts = {"[DC-Fight]"}
	for i = 1, select("#", ...) do parts[#parts + 1] = tostring((select(i, ...))) end
	Log.Write(table.concat(parts, " "))
end

fight.ITEMS = {
	item_blink = {role = "blink"},
	item_arcane_blink = {role = "blink"},
	item_swift_blink = {role = "blink"},
	item_overwhelming_blink = {role = "blink", key = "radius"},

	item_black_king_bar = {role = "buff", when = "big", dodge = true},
	item_manta = {role = "buff", when = "big", dodge = true},
	item_ghost = {role = "buff", when = "hurt", dodge = true},
	item_book_of_shadows = {role = "self", when = "hurt", dodge = true},
	item_dc_force_boots = {role = "buff", when = "chase", dodge = true},
	item_force_boots = {role = "buff", when = "chase", dodge = true},

	item_crimson_guard = {role = "buff", when = "danger", guard = "attack"},
	item_dc_vermillion_robe = {role = "buff", when = "danger", guard = "attack"},
	item_pipe = {role = "buff", when = "danger", guard = "magic"},
	item_dc_arcanists_armor = {role = "buff", when = "danger", guard = "pure"},
	item_blade_mail = {role = "buff", when = "close_danger"},
	item_glimmerdark_shield = {role = "buff", when = "danger"},
	item_eternal_shroud = {role = "buff", when = "danger"},
	item_oblivions_locket = {role = "buff", when = "hurt"},
	item_disperser = {role = "self", when = "danger"},
	item_lotus_orb = {role = "self", when = "danger"},
	item_pavise = {role = "self", when = "danger"},
	item_medallion_of_courage = {role = "self", when = "danger"},
	item_glimmer_cape = {role = "self", when = "hurt"},
	item_dc_trickster_cloak = {role = "buff", when = "hurt"},
	item_trickster_cloak = {role = "buff", when = "hurt"},
	item_flicker = {role = "buff", when = "hurt"},
	item_mask_of_madness = {role = "buff"},
	item_satanic = {role = "buff", when = "hurt"},
	item_necronomicon = {role = "buff", when = "necronomicon"},
	item_necronomicon_2 = {role = "buff", when = "necronomicon"},
	item_necronomicon_3 = {role = "buff", when = "necronomicon"},
	item_necronomicon_4 = {role = "buff", when = "necronomicon"},
	item_pocket_roshan = {role = "buff", when = "big"},
	item_ancient_janggo = {role = "buff", when = "danger"},
	item_boots_of_bearing = {role = "buff", when = "danger"},
	item_dc_boots_of_bearing = {role = "buff", when = "danger"},
	item_phase_boots = {role = "buff", when = "chase"},
	item_spider_legs = {role = "buff", when = "chase"},
	item_dc_mistwoods_striders = {role = "buff", when = "chase"},
	item_slippers_of_the_abyss = {role = "buff", when = "sprint"},
	item_dc_slippers_of_the_abyss = {role = "buff", when = "sprint"},
	item_silver_edge = {role = "buff", when = "big"},
	item_invis_sword = {role = "buff", when = "big"},
	item_bloodstone = {role = "buff", when = "bloodstone", skip_mod = "modifier_item_bloodstone_active"},
	item_minotaur_horn = {role = "buff", when = "danger"},
	item_conjurers_catalyst = {role = "buff", when = "big"},
	item_dc_conjurers_catalyst = {role = "buff", when = "big"},
	item_dc_bronze_legion_gauntlets = {role = "buff", when = "danger"},
	item_dc_crusaders_sabatons = {role = "buff", when = "danger"},
	item_dc_demolitionists_boots = {role = "buff", when = "danger"},
	item_dc_tesla_coil = {role = "buff", when = "danger"},
	item_dc_explosive_spring = {role = "buff", when = "danger"},
	item_dc_ofrenda = {role = "buff", when = "big"},
	item_caduceus = {role = "buff", when = "team_hurt"},
	item_bloodslinger = {role = "buff", when = "danger"},
	item_treads_of_ermacor = {role = "buff", when = "danger", min_cd = 3},
	item_wraith_pact = {role = "self", when = "danger"},
	item_mjollnir = {role = "self", when = "static_charge"},
	item_dc_mjollnir = {role = "self", when = "static_charge"},
	item_solar_crest = {role = "self", when = "danger"},

	item_armlet = {role = "toggle"},
	item_berserkers_sabatons = {role = "toggle"},
	item_revenants_brooch = {role = "toggle"},

	item_shivas_guard = {role = "aoe", key = "blast_radius"},
	item_crellas_crozier = {role = "aoe", key = "active_radius"},
	item_veil_of_discord = {role = "aoe", key = "debuff_radius"},
	item_dc_havoc_hammer = {role = "aoe", key = "range"},
	item_havoc_hammer = {role = "aoe", key = "range"},
	item_dc_ogre_seal_totem = {role = "aoe", key = "radius"},
	item_ogre_seal_totem = {role = "aoe", key = "radius"},
	item_dc_pyrebrand = {role = "aoe", key = "radius"},
	item_watchers_gaze = {role = "aoe", key = "radius"},
	item_gungir = {role = "ground", key = "radius"},
	item_dc_cluster_bomb = {role = "ground", key = "radius"},
	item_blood_grenade = {role = "ground", key = "radius"},
	item_fallen_sky = {role = "ground", key = "impact_radius"},
	item_starforge = {role = "ground", key = "impact_radius", meteor = true},
	item_meteor_hammer = {role = "ground", key = "impact_radius", meteor = true},

	item_rod_of_atos = {role = "disable", when = "big"},
	item_orchid = {role = "disable", when = "big"},
	item_bloodthorn = {role = "disable", when = "big"},
	item_sheepstick = {role = "disable", when = "big"},
	item_abyssal_blade = {role = "disable", when = "big"},
	item_heavens_halberd = {role = "disable", when = "big"},
	item_skypiercer = {role = "disable", when = "big"},
	item_nullifier = {role = "disable", when = "big"},
	item_diffusal_blade = {role = "disable", when = "big"},
	item_dc_minotaur_horn = {role = "disable", when = "danger"},
	item_cyclone = {role = "disable", when = "hero", dodge = true},
	item_wind_waker = {role = "disable", when = "hero", dodge = true},
	item_harpoon = {role = "pull", when = "big"},

	item_dagon = {role = "nuke"},
	item_dagon_2 = {role = "nuke"},
	item_dagon_3 = {role = "nuke"},
	item_dagon_4 = {role = "nuke"},
	item_dagon_5 = {role = "nuke"},
	item_dc_devils_will = {role = "nuke"},
	item_dc_bandits_arbalest = {role = "nuke"},
	item_ethereal_blade = {role = "nuke", when = "big"},
	item_hand_of_midas = {role = "midas"},

	item_refresher = {role = "refresh"},
	item_refresher_shard = {role = "refresh"},
	item_ex_machina = {role = "refresh"},

	item_mekansm = {role = "heal", when = "team_hurt"},
	item_guardian_greaves = {role = "heal", when = "team_hurt"},
	item_dc_tranquil_boots = {role = "heal", when = "sustain_hp"},
	item_tranquil_boots = {role = "heal", when = "sustain_hp"},
	item_dark_carnival_health_potion = {role = "heal", when = "hurt"},
	item_magic_wand = {role = "heal", when = "wand", charges = 6},
	item_magic_stick = {role = "heal", when = "wand", charges = 4},
	item_holy_locket = {role = "heal", when = "wand", charges = 5},
	item_faerie_fire = {role = "heal", when = "low_hp"},
	item_greater_faerie_fire = {role = "heal", when = "low_hp"},
	item_cheese = {role = "heal", when = "low_hp"},
	item_royale_with_cheese = {role = "heal", when = "low_hp"},
	item_bottle = {role = "heal", when = "hurt", charges = 1, skip_mod = "modifier_bottle_regeneration"},
	item_flask = {role = "heal", when = "ooc_hurt", skip_mod = "modifier_flask_healing"},
	item_clarity = {role = "heal", when = "ooc_mana", skip_mod = "modifier_clarity_potion"},
	item_enchanted_mango = {role = "heal", when = "mana"},
	item_dark_carnival_goblins_greed_bag_of_gold = {role = "heal", when = "always"},
	item_wand_of_the_brine = {role = "self", when = "hurt"},
	item_urn_of_shadows = {role = "heal", when = "hurt", charges = 1, skip_mod = "modifier_item_urn_heal"},
	item_spirit_vessel = {role = "heal", when = "hurt", charges = 1, skip_mod = "modifier_item_spirit_vessel_heal"},
	item_essence_distiller = {role = "heal", when = "hurt", charges = 1},
	item_soul_ring = {role = "heal", when = "soul_mana"},
	item_arcane_boots = {role = "heal", when = "team_mana"},
	item_dark_carnival_mana_potion = {role = "heal", when = "mana"},
}

fight.COMBO_ITEMS = {
	"item_sheepstick", "item_abyssal_blade", "item_rod_of_atos", "item_orchid", "item_bloodthorn",
	"item_heavens_halberd", "item_skypiercer", "item_nullifier", "item_diffusal_blade", "item_dc_minotaur_horn", "item_harpoon",
	"item_dagon_5", "item_dagon_4", "item_dagon_3", "item_dagon_2", "item_dagon",
	"item_dc_devils_will", "item_ethereal_blade", "item_gungir", "item_starforge", "item_shivas_guard",
	"item_crellas_crozier", "item_veil_of_discord", "item_dc_havoc_hammer", "item_dc_ogre_seal_totem", "item_watchers_gaze",
	"item_refresher", "item_refresher_shard", "item_hand_of_midas",
	"item_crimson_guard", "item_pipe", "item_blade_mail", "item_lotus_orb", "item_pavise", "item_glimmer_cape",
	"item_dc_trickster_cloak", "item_disperser", "item_wraith_pact", "item_caduceus", "item_bloodslinger", "item_dc_ofrenda",
	"item_mask_of_madness", "item_armlet", "item_berserkers_sabatons", "item_revenants_brooch", "item_satanic", "item_mjollnir", "item_solar_crest",
	"item_bloodstone", "item_silver_edge", "item_invis_sword", "item_necronomicon", "item_necronomicon_2", "item_necronomicon_3", "item_necronomicon_4",
	"item_ancient_janggo", "item_boots_of_bearing", "item_dc_boots_of_bearing", "item_phase_boots", "item_slippers_of_the_abyss",
	"item_black_king_bar", "item_manta", "item_ghost", "item_dc_force_boots", "item_cyclone", "item_wind_waker",
}

local ROLE_RANK = {heal = 0, blink = 1, toggle = 2, buff = 3, self = 3, disable = 4, pull = 4, ground = 5, aoe = 5, nuke = 6, midas = 7, refresh = 9}

local ITEM_TEXTURE = {
	item_dc_boots_of_bearing = "boots_of_bearing", item_dc_tranquil_boots = "tranquil_boots", item_dc_force_boots = "force_boots",
	item_dc_minotaur_horn = "minotaur_horn", item_dc_havoc_hammer = "havoc_hammer", item_necronomicon_4 = "demonicon",
	item_dc_trickster_cloak = "trickster_cloak", item_dc_ogre_seal_totem = "ogre_seal_totem", item_dc_ofrenda = "ofrenda",
	item_dc_devils_will = "dark_carnival_game_mode/devils_will",
	item_dark_carnival_health_potion = "dark_carnival_game_mode/dark_carnival_health_potion",
	item_dark_carnival_mana_potion = "dark_carnival_game_mode/dark_carnival_mana_potion",
}

function fight.item_icon_path(name)
	return "panorama/images/items/" .. (ITEM_TEXTURE[name] or name:sub(6)) .. "_png.vtex_c"
end

function fight.spell_icon_path(name)
	return "panorama/images/spellicons/" .. name:gsub("_dc$", "") .. "_png.vtex_c"
end

local INVULNERABLE = Enum.ModifierState.MODIFIER_STATE_INVULNERABLE
local UNTARGETABLE = Enum.ModifierState.MODIFIER_STATE_UNTARGETABLE
local OUT_OF_GAME = Enum.ModifierState.MODIFIER_STATE_OUT_OF_GAME
local MAGIC_IMMUNE = Enum.ModifierState.MODIFIER_STATE_MAGIC_IMMUNE
local SILENCED = Enum.ModifierState.MODIFIER_STATE_SILENCED
local MUTED = Enum.ModifierState.MODIFIER_STATE_MUTED
local HEXED = Enum.ModifierState.MODIFIER_STATE_HEXED

local function disabled(npc)
	return NPC.IsStunned(npc) or NPC.HasState(npc, HEXED)
end

local seen = {}
local seen_n = 0
local sent, chakram_spot = {}, {}
local largo_mem
local _wc = {}

local function cur_frame()
	return GlobalVars.GetFrameCount()
end

function fight.invalidate_world(entity)
	if entity ~= nil then
		_wc.ef = nil
		if not Entity.IsNPC(entity) then return end
	end
	_wc.wf, _wc.ef, _wc.hf, _wc.pf, _wc.enemy_f = nil, nil, nil, nil, nil
end

function fight.world()
	local f = cur_frame()
	if _wc.wf ~= f or not _wc.w then
		_wc.wf = f
		_wc.w = NPCs.GetAll() or {}
	end
	return _wc.w
end

function fight.entities()
	local f = cur_frame()
	if _wc.ef ~= f or not _wc.e then
		_wc.ef = f
		_wc.e = Entities.GetAll() or {}
	end
	return _wc.e
end

function fight.heroes()
	local f = cur_frame()
	if _wc.hf ~= f or not _wc.h then
		_wc.hf = f
		_wc.h = Heroes.GetAll() or {}
	end
	return _wc.h
end

function fight.physical_items()
	local f = cur_frame()
	if _wc.pf ~= f or not _wc.p then
		_wc.pf = f
		_wc.p = (PhysicalItems and PhysicalItems.GetAll and PhysicalItems.GetAll()) or {}
	end
	return _wc.p
end

local function motion(npc, pos, now_t)
	pos = pos or Entity.GetAbsOrigin(npc)
	local now = now_t or GameRules.GetGameTime()
	local key = Entity.GetIndex(npc)
	local s = seen[key]
	if not s or s.npc ~= npc or now < s.t then
		if seen_n > 320 then
			local kept = 0
			for k, v in pairs(seen) do
				if now - v.t > 8.0 then
					seen[k] = nil
				else
					kept = kept + 1
				end
			end
			seen_n = kept
		end
		seen[key] = {npc = npc, x = pos.x, y = pos.y, t = now, vx = 0, vy = 0}
		seen_n = seen_n + 1
		return pos.x, pos.y, 0, 0, pos.z, seen[key]
	end
	local dt = now - s.t
	local jump = dt < 0.6 and (pos.x - s.x) ^ 2 + (pos.y - s.y) ^ 2 > math.max(480, dt * 1600) ^ 2
		and fight.stage_name(NPC.GetUnitName(npc))
	if jump or dt > 0.05 then
		if jump then
			s.vx, s.vy, s.settle_until = 0, 0, now + 0.18
		elseif dt < 0.6 then
			s.vx = s.vx * 0.4 + (pos.x - s.x) / dt * 0.6
			s.vy = s.vy * 0.4 + (pos.y - s.y) / dt * 0.6
		else
			s.vx, s.vy = 0, 0
		end
		s.x, s.y, s.t = pos.x, pos.y, now
	end
	return pos.x, pos.y, s.vx, s.vy, pos.z, s
end

function fight.forget()
	seen, seen_n = {}, 0
	fight.invalidate_world()
	fight._ecache = nil
	fight._sinfo = nil
	fight._ispec = nil
	fight._skip_cache = nil
	fight._hspells = nil
	fight._combo_order = nil
	sent, chakram_spot = {}, {}
	if largo_mem then largo_mem.in_fight_until, largo_mem.last_hit_fx_t, largo_mem.last_seen = nil, 0, math.huge end
	if fight._reset_brains then fight._reset_brains() end
end

function fight.is_ab(ab)
	if not Entity.IsAbility then return true end
	local ok, r = pcall(Entity.IsAbility, ab)
	return ok and r == true
end

function fight.cast_delay(ab, fallback)
	if not ab or not Ability.GetCastPoint then return fallback end
	local ok, cp = pcall(Ability.GetCastPoint, ab, true)
	if not (ok and type(cp) == "number" and cp >= 0 and cp < 30) then ok, cp = pcall(Ability.GetCastPoint, ab, false) end
	if ok and type(cp) == "number" and cp >= 0 and cp < 30 then return cp end
	return fallback
end

function fight.spell_on(nm)
	local now = os.clock()
	local c = fight._spell_on_c
	if not c or now < c.t or now - c.t > 1 then
		c = {t = now}
		fight._spell_on_c = c
	end
	local v = c[nm]
	if v == nil then
		local ok, r = pcall(Config.ReadInt, "dc_combo", "spell:" .. nm, 1)
		v = not (ok and r == 0)
		c[nm] = v
	end
	return v
end

function fight.ward_lethal(ab, ctx)
	local n = ctx and ctx.ward_n
	if not n or not ab then return false end
	local cost = Ability.GetManaCost(ab) or 0
	if cost <= 0 or (Ability.GetName(ab) or ""):find("^item_") then return false end
	local mr = NPC.GetMagicalArmorValue and select(2, pcall(NPC.GetMagicalArmorValue, ctx.hero))
	if type(mr) ~= "number" or mr > 1 or mr < -1 then mr = 0.25 end
	return math.min(2, n) * (123 + cost) * (1 - mr) >= (Entity.GetHealth(ctx.hero) or 0)
end

fight.IGNORE_UNITS = {
	npc_dota_thinker = true, npc_dota_crate = true, npc_dota_vase = true,
	npc_dota_cogliacci_impalement_dagger = true, npc_dota_cogliacci_bounce_ball = true, npc_dota_cogliacci_howling_mass = true,
	npc_dota_dark_carnival_morphling_mars_soldier = true, npc_dota_dark_carnival_gaoler_lamp = true, npc_dota_boss_aghanim_spear = true,
}
fight.DC_BOSS_NAMES = {
	npc_dota_creature_primal_beast = true, npc_dota_sandstinger = true, npc_dota_dark_carnival_bashy = true,
	npc_dota_dark_carnival_smashy = true, npc_dota_dark_carnival_gaoler = true, npc_dota_dark_carnival_undying_clown = true,
	npc_dota_dark_carnival_broodmother = true, npc_dota_dark_carnival_faceless_void = true,
	npc_dota_giga_melee_clown = true, npc_dota_giga_melee_frog = true,
}

function fight.spire_blocked(hero, npc, now_t)
	if not (NPC.HasModifier(npc, "modifier_lich_frost_shield")
		or NPC.HasModifier(npc, "modifier_dark_carnival_lich_automaton_lich_frost_shield")) then return false end
	if not NPC.IsRanged(hero) then return true end
	local hull = NPC.GetHullRadius(hero) or 24
	local reach = (NPC.GetAttackRange(hero) or 0) + (NPC.GetAttackRangeBonus(hero) or 0) + hull + math.min(32, NPC.GetHullRadius(npc) or 24) - 9
	local p = Entity.GetAbsOrigin(hero)
	local x, y, vx, vy = motion(npc, nil, now_t)
	local dx, dy = x - p.x, y - p.y
	local d = math.sqrt(dx * dx + dy * dy)
	local lt = math.max(0, math.min(0.46, -(dx * vx + dy * vy) / math.max(1, vx * vx + vy * vy)))
	local pad = 400 + hull + 26
	return d > reach or d < pad + 34.5 or (dx + vx * lt) ^ 2 + (dy + vy * lt) ^ 2 < pad * pad
end

function fight.hittable(npc)
	return Entity.IsAlive(npc) and not Entity.IsDormant(npc) and not NPC.IsWaitingToSpawn(npc)
		and not NPC.HasState(npc, INVULNERABLE) and not NPC.HasState(npc, UNTARGETABLE) and not NPC.HasState(npc, OUT_OF_GAME)
end

fight.brawl = false

local PRIO_DESTROY_SPECS = {
	{"ice_spire", 1400, true},
	{"homing_missile", 1390, true},
	{"nether_ward", 1380, true},
	{"tidehunter_anchor", 1370, true},
	{"weak_man_tonic_vessel", 1360, false},
	{"boss_aghanim_crystal", 1350, true},
	{"undying_clown_tombstone", 1340, true},
	{"broodmother_egg", 1280, false},
	{"plague_ward", 1260, false},
	{"jester_jack_in_the_box", 1220, false},
	{"warcry_orbit_shield", 1180, true},
	{"zealot_mound", 1150, false},
}

local function match_prio_destroy(lname)
	for i = 1, #PRIO_DESTROY_SPECS do
		local sp = PRIO_DESTROY_SPECS[i]
		if lname:find(sp[1], 1, true) then return sp[2], sp[3] end
	end
	return nil, false
end

function fight.enemies(hero, center, radius)
	local f = cur_frame()
	local cx, cy = center.x, center.y
	local all = _wc.enemy_all
	if _wc.enemy_f ~= f or _wc.enemy_hero ~= hero or _wc.enemy_brawl ~= fight.brawl or not all then
		all = {}
		local team = Entity.GetTeamNum(hero)
		local brawl = fight.brawl
		local now_t = GameRules.GetGameTime()
		local world = fight.world()
		for i = 1, #world do
			local npc = world[i]
			if npc ~= hero then
				local nteam = Entity.GetTeamNum(npc)
				local is_foe = nteam ~= team
				local is_hero = false
				if not is_foe and brawl then
					is_hero = NPC.IsHero(npc)
					if is_hero and not NPC.IsIllusion(npc) then is_foe = true end
				end
				if is_foe and fight.hittable(npc) then
					local name = NPC.GetUnitName(npc)
					if not fight.IGNORE_UNITS[name] and not (not brawl and name:find("ice_spire", 1, true) and fight.spire_blocked(hero, npc, now_t)) then
						local x, y, vx, vy, oz, track = motion(npc, nil, now_t)
						if not is_hero then is_hero = NPC.IsHero(npc) end
						local prio_d, atk_only
						if not brawl then prio_d, atk_only = match_prio_destroy(name:lower()) end
						atk_only = atk_only == true
						local big = not prio_d and (is_hero or NPC.IsBoss(npc) or NPC.IsAncient(npc) or name:find("_automaton$") ~= nil
							or name:find("cogliacci", 1, true) ~= nil or fight.DC_BOSS_NAMES[name] == true)
						local hp, max = Entity.GetHealth(npc), math.max(1, Entity.GetMaxHealth(npc))
						local weight = is_hero and 4 or big and 3 or (prio_d and not atk_only and 2.6 or 1)
						weight = weight + (1 - hp / max) * 0.5
						all[#all + 1] = {npc = npc, name = name, x = x, y = y, z = oz, vx = vx, vy = vy, hero = is_hero, big = big, hp = hp,
							weight = weight, hull = NPC.GetHullRadius(npc) or 24, immune = NPC.HasState(npc, MAGIC_IMMUNE) or atk_only,
							visible = NPC.IsVisible(npc), prio_destroy = prio_d, attack_only = atk_only,
							cs = NPC.HasModifier(npc, "modifier_dark_carnival_elite_shell_counterspell"),
							track = track, settle_until = track.settle_until, max_hp = max, elite = NPC.HasModifier(npc, "modifier_dark_carnival_elite")}
						fight.sample_health(track, hp, max, now_t)
					end
				end
			end
		end
		_wc.enemy_f, _wc.enemy_hero, _wc.enemy_brawl, _wc.enemy_all = f, hero, brawl, all
	end
	local out = {}
	local r2 = radius * radius
	for i = 1, #all do
		local u = all[i]
		local ux, uy = u.x - cx, u.y - cy
		if ux * ux + uy * uy <= r2 and not (u.big and fight.transforming(u.npc, u.name, u.hp)) then out[#out + 1] = u end
	end
	return out
end

local function origin(hero)
	local p = Entity.GetAbsOrigin(hero)
	return p.x, p.y
end

local function dist(ax, ay, bx, by)
	local dx, dy = ax - bx, ay - by
	return math.sqrt(dx * dx + dy * dy)
end

local RADIUS_KEYS = {"radius", "aoe_radius", "area_of_effect", "impact_radius", "blast_radius", "explosion_radius",
	"damage_radius", "active_radius", "debuff_radius", "light_strike_array_aoe", "hit_radius", "trap_radius",
	"whirling_radius", "starfall_radius", "shock_radius", "torrent_radius", "slow_radius", "burn_radius", "aoe", "radius_tooltip",
	"leap_radius", "freezing_field_radius", "freezing_field_aoe", "freezing_field_damage_radius", "freezing_field_radius_slows"}
local WIDTH_KEYS = {"width", "end_radius", "collision_radius", "start_radius", "arrow_width", "wave_width", "dragon_slave_width_end",
	"spear_width", "blast_width_end", "ghostship_width", "radius_end", "width_end", "hook_width"}
local LENGTH_KEYS = {"distance", "length", "range", "dash_range", "arrow_range", "dragon_slave_distance", "spear_range",
	"travel_distance", "ghostship_distance", "blast_range", "max_distance"}
local SPEED_KEYS = {"speed", "projectile_speed", "arrow_speed", "wave_speed", "dragon_slave_speed", "spear_speed", "travel_speed"}

local SKIP = {"_stop$", "_release$", "_end$", "_cancel$", "^kunkka_return", "return_chakram", "return_twisted_chakram", "^invoker_quas", "^invoker_wex",
	"^invoker_exort", "^invoker_invoke", "ghost_walk", "^mirana_invis", "switch_weapons", "timber_chain", "minefield_sign",
	"companion_run", "crystal_clone", "^hoodwink_sharpshooter", "switch_stance", "^mirana_leap", "^dark_carnival_respawn$",
	"keeper_of_the_light_recall", "largo_song", "amphibian_rhapsody", "bullbelly", "hotfeet", "island_elixir", "good_vibrations"}
local SAVES = {
	shallow_grave = true, false_promise = true, frost_shield = true, press_the_attack = true, dark_seer_surge = true,
	marci_bodyguard = true, shadow_wave = true, cold_embrace = true, solar_guardian = true, time_lapse = true,
	blade_fury = true, voodoo_restoration = true, shadow_dance = true, windrunner_windrun = true,
	resonant_pulse = true, reactive_tazer = true,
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
	elseif ability_name:find("sniper_headshot", 1, true) and has(flags, B_POINT) then
		info.kind = "line"
		info.width = math.max(info.width, 300)
		info.length = math.max(info.length, info.range, 600)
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

local function lead(u, fx, fy, delay, speed)
	local t = delay
	if speed and speed > 0 then t = t + dist(fx, fy, u.x, u.y) / speed end
	t = math.min(t, 1.2)
	return u.x + u.vx * t, u.y + u.vy * t
end

local function circle_score(units, cx, cy, radius, delay)
	local score, hits = 0, 0
	local t_lead = delay and (delay > 1.2 and 1.2 or delay) or 0
	for i = 1, #units do
		local u = units[i]
		local px = u.x + u.vx * t_lead
		local py = u.y + u.vy * t_lead
		local dx, dy = px - cx, py - cy
		local lim = radius + u.hull * 0.5
		if dx * dx + dy * dy <= lim * lim then
			score, hits = score + u.weight, hits + 1
		end
	end
	return score, hits
end

function fight.best_circle(hx, hy, units, radius, range, delay, focus)
	local n_all = #units
	if n_all == 0 then return nil, nil, -1, 0 end
	local t_lead = delay and (delay > 1.2 and 1.2 or delay) or 0
	local reach_lim = range + radius + 64
	local reach_lim2 = reach_lim * reach_lim
	local pxs, pys, ws, lim2s = {}, {}, {}, {}
	local m = 0
	for i = 1, n_all do
		local u = units[i]
		local px = u.x + u.vx * t_lead
		local py = u.y + u.vy * t_lead
		local dx, dy = px - hx, py - hy
		if not u.attack_only and dx * dx + dy * dy <= reach_lim2 then
			m = m + 1
			pxs[m], pys[m], ws[m] = px, py, u.weight
			local lim = radius + u.hull * 0.5
			lim2s[m] = lim * lim
		end
	end
	if m == 0 then return nil, nil, -1, 0 end

	local cxs, cys = {}, {}
	local nc = 0
	local step = math.max(36, math.floor(radius * 0.22))
	local seen_c = {}
	local function add_cand(x, y)
		local k = math.floor(x / step) * 65536 + math.floor(y / step)
		if seen_c[k] then return end
		seen_c[k] = true
		nc = nc + 1
		cxs[nc], cys[nc] = x, y
	end

	local r2_pair = (radius * 2) * (radius * 2)
	if m <= 18 then
		for i = 1, m do
			local ax, ay = pxs[i], pys[i]
			add_cand(ax, ay)
			local sx, sy, cnt = 0, 0, 0
			for j = 1, m do
				local bx, by = pxs[j], pys[j]
				local dx, dy = ax - bx, ay - by
				if dx * dx + dy * dy <= r2_pair then
					sx, sy, cnt = sx + bx, sy + by, cnt + 1
					if j > i then add_cand((ax + bx) * 0.5, (ay + by) * 0.5) end
				end
			end
			if cnt > 1 then add_cand(sx / cnt, sy / cnt) end
		end
	else
		local cell = math.max(96, math.floor(radius * 0.55))
		local bmap = {}
		local bxs, bys, bws = {}, {}, {}
		local nb = 0
		for i = 1, m do
			local ax, ay, aw = pxs[i], pys[i], ws[i]
			local bk = math.floor(ax / cell) * 65536 + math.floor(ay / cell)
			local bi = bmap[bk]
			if not bi then
				nb = nb + 1
				bmap[bk] = nb
				bxs[nb], bys[nb], bws[nb] = ax * aw, ay * aw, aw
			else
				bxs[bi], bys[bi], bws[bi] = bxs[bi] + ax * aw, bys[bi] + ay * aw, bws[bi] + aw
			end
			if aw >= 2.5 then add_cand(ax, ay) end
		end
		for i = 1, nb do
			local inv = 1 / bws[i]
			bxs[i], bys[i] = bxs[i] * inv, bys[i] * inv
		end
		for i = 1, nb do
			local ax, ay = bxs[i], bys[i]
			add_cand(ax, ay)
			local sx, sy, sw = 0, 0, 0
			for j = 1, nb do
				local bx, by = bxs[j], bys[j]
				local dx, dy = ax - bx, ay - by
				if dx * dx + dy * dy <= r2_pair then
					local bw = bws[j]
					sx, sy, sw = sx + bx * bw, sy + by * bw, sw + bw
					if j > i then add_cand((ax + bx) * 0.5, (ay + by) * 0.5) end
				end
			end
			if sw > bws[i] then add_cand(sx / sw, sy / sw) end
		end
		if focus then add_cand(focus.x + focus.vx * t_lead, focus.y + focus.vy * t_lead) end
	end

	local best, bx, by, bhits = -1, nil, nil, 0
	local range2 = range * range
	local fr2 = radius * radius
	local fmul = focus and (focus.hero and 0.55 or (focus.big and 0.78 or 0.94)) or 1
	local fx, fy = focus and (focus.x + (focus.vx or 0) * t_lead) or 0, focus and (focus.y + (focus.vy or 0) * t_lead) or 0
	for k = 1, nc do
		local cx, cy = cxs[k], cys[k]
		local hdx, hdy = cx - hx, cy - hy
		local d2 = hdx * hdx + hdy * hdy
		local d = math.sqrt(d2)
		if d2 > range2 and d > 0 then
			local inv = range / d
			cx, cy = hx + hdx * inv, hy + hdy * inv
		end
		local score, hits = 0, 0
		for i = 1, m do
			local dx, dy = pxs[i] - cx, pys[i] - cy
			if dx * dx + dy * dy <= lim2s[i] then
				score, hits = score + ws[i], hits + 1
			end
		end
		if focus then
			local fdx, fdy = fx - cx, fy - cy
			if fdx * fdx + fdy * fdy > fr2 then
				score = score * fmul
			end
		end
		score = score - d * 0.0001
		if score > best then best, bx, by, bhits = score, cx, cy, hits end
	end
	return bx, by, best, bhits
end

function fight.best_line(hx, hy, units, width, length, speed, delay, focus, stop_at_contact, first_only)
	local n_all = #units
	if n_all == 0 then return nil, nil, -1, 0 end
	local half_w = width * 0.5
	local max_u_r = length + half_w + 120
	local max_u_r2 = max_u_r * max_u_r
	local has_spd = speed and speed > 0
	local base_d = delay or 0
	local pxs, pys, ws, hws, is_f = {}, {}, {}, {}, {}
	local m = 0
	for i = 1, n_all do
		local u = units[i]
		local ux, uy = u.x - hx, u.y - hy
		local d2 = ux * ux + uy * uy
		if d2 <= max_u_r2 and not u.attack_only then
			local t = base_d
			if has_spd then t = t + math.sqrt(d2) / speed end
			local vx, vy = u.vx or 0, u.vy or 0
			local v2 = vx * vx + vy * vy
			local cross = ux * vy - uy * vx
			if has_spd and speed >= 600 and v2 > 100 and v2 < speed * speed * 0.65
				and cross * cross > d2 * v2 * 0.60 and base_d <= 0.65 then
				local px, py = ux + vx * base_d, uy + vy * base_d
				local dot = px * vx + py * vy
				local scale = speed * speed - v2
				local flight = (dot + math.sqrt(dot * dot + scale * (px * px + py * py))) / scale
				t = math.min(2.2, base_d + flight)
			elseif t > 1.2 then
				t = 1.2
			end
			if stop_at_contact and d2 > 1 then
				local closing = -(ux * (u.vx or 0) + uy * (u.vy or 0))
				if closing > 0 then
					local d = math.sqrt(d2)
					t = math.min(t, math.max(0, d - 110) * d / closing)
				end
			end
			m = m + 1
			pxs[m] = u.x + u.vx * t
			pys[m] = u.y + u.vy * t
			ws[m] = u.weight
			hws[m] = half_w + u.hull * 0.5
			is_f[m] = (focus ~= nil and u.npc == focus.npc)
		end
	end
	if m == 0 then return nil, nil, -1, 0 end

	local best, tx, ty, bhits, rank = -1, nil, nil, 0, -1
	local aim_max = length + 100
	local fmul = focus and (focus.hero and 0.78 or (focus.big and 0.88 or 0.95)) or 1
	local important = focus ~= nil and (focus.hero or focus.big)
	local seen_bin = {}
	local function consider(dx, dy, ax, ay)
		local score, hits, hit_focus = 0, 0, false
		local coverage, aligned, nearest = 0, false, math.huge
		for j = 1, m do
			local rx, ry = pxs[j] - hx, pys[j] - hy
			local along = rx * dx + ry * dy
			if along >= 0 and along <= length then
				local side = rx * dy - ry * dx
				if side < 0 then side = -side end
				if side <= hws[j] then
					if first_only then
						coverage = coverage + ws[j]
						aligned = aligned or is_f[j]
						local entry = along - math.sqrt(math.max(0, hws[j] * hws[j] - side * side))
						if entry < nearest then
							nearest, score, hits, hit_focus = entry, ws[j], 1, is_f[j]
						end
					else
						score, hits = score + ws[j], hits + 1
						if is_f[j] then hit_focus = true end
					end
				end
			end
		end
		if focus and not hit_focus then
			score = score * fmul
		end
		local quality = score
		if first_only then
			quality = coverage * (aligned and 1 or fmul)
			if important and hit_focus then
				quality = quality + math.min(2, score)
			elseif important and aligned and score < 2 then
				quality = score
			end
		end
		if hits > 0 and quality > rank then rank, best, tx, ty, bhits = quality, score, ax, ay, hits end
		return hit_focus
	end
	for i = 1, m do
		local ax, ay = pxs[i], pys[i]
		local rdx, rdy = ax - hx, ay - hy
		local d = math.sqrt(rdx * rdx + rdy * rdy)
		if d > 1 and d <= aim_max then
			local bin = math.floor(math.atan(rdy, rdx) * 16)
			if is_f[i] or not seen_bin[bin] then
				seen_bin[bin] = true
				local dx, dy = rdx / d, rdy / d
				local clean = consider(dx, dy, ax, ay)
				if first_only and important and is_f[i] and not clean and d > hws[i] then
					local sn = 0.78 * hws[i] / d
					local cs = math.sqrt(1 - sn * sn)
					for sign = -1, 1, 2 do
						local ex, ey = dx * cs - dy * sn * sign, dy * cs + dx * sn * sign
						if consider(ex, ey, hx + ex * d, hy + ey * d) then break end
					end
				end
			end
		end
	end
	return tx, ty, best, bhits
end

function fight.nearest(x, y, units)
	local best2, pick = math.huge, nil
	for i = 1, #units do
		local u = units[i]
		local dx, dy = x - u.x, y - u.y
		local d2 = dx * dx + dy * dy
		if d2 < best2 then best2, pick = d2, u end
	end
	return pick
end

function fight.best_unit(hx, hy, units, range, radius, focus, magic, strict_range, any_cs)
	local reach = strict_range and range or range + 150
	local reach2 = reach * reach
	if focus and focus.visible ~= false and not focus.attack_only and not (focus.cs and not any_cs) and not (magic and focus.immune) then
		local fdx, fdy = hx - focus.x, hy - focus.y
		if fdx * fdx + fdy * fdy <= reach2 then return focus end
	end
	local best, pick = -1, nil
	local has_rad = radius and radius > 0
	for i = 1, #units do
		local u = units[i]
		if not (magic and u.immune) and not u.attack_only and not (u.cs and not any_cs) and u.visible ~= false and not (strict_range and (hx - u.x) ^ 2 + (hy - u.y) ^ 2 > reach2) then
			local dx, dy = hx - u.x, hy - u.y
			local d2 = dx * dx + dy * dy
			local d = math.sqrt(d2)
			local score = has_rad and circle_score(units, u.x, u.y, radius, 0) or u.weight
			if d2 > reach2 then score = score * 0.3 end
			if score - d * 0.0002 > best then
				if disabled(u.npc) then score = score * 0.7 end
				score = score - d * 0.0002
				if score > best then best, pick = score, u end
			end
		end
	end
	return pick
end


function fight.target_ready(ctx, ab, target)
	if not fight.live_target(ctx.hero, target) then return false end
	local hero = ctx.hero
	if hero and ab and target ~= hero and ctx.tag == "dc_selfplay" and ctx.kiting == true
		and Entity.GetTeamNum(hero) ~= Entity.GetTeamNum(target) then
		local r = Ability.GetCastRange(ab) or 0
		if r > 0 then
			r = r + (NPC.GetCastRangeBonus(hero) or 0)
			local hx, hy = origin(hero)
			local tx, ty = origin(target)
			if (hx - tx) ^ 2 + (hy - ty) ^ 2 > r * r then return false end
		end
	end
	return true
end

function fight.kite_unit(ctx, ab, hx, hy, range, radius)
	local strict = ctx.tag == "dc_selfplay" and ctx.kiting == true and not ctx.dodge_only
	local u = fight.best_unit(hx, hy, ctx.units, range, radius, ctx.focus, true, strict)
	if strict and not u then
		ctx._kite_miss = ctx._kite_miss or {}
		ctx._kite_miss[ab] = true
	elseif ctx._kite_miss then
		ctx._kite_miss[ab] = nil
	end
	return u
end

fight.engage_radius = {
	axe = 420, legion_commander = 500, mars = 550, dawnbreaker = 500, spirit_breaker = 800, kunkka = 750,
	oracle = 850, dazzle = 800, keeper_of_the_light = 1050, crystal_maiden = 700, dark_seer = 600,
	venomancer = 850, gyrocopter = 800, sniper = 1100, lina = 850, windrunner = 850, mirana = 1050,
	kez = 450, marci = 550, void_spirit = 500, ursa = 400, troll_warlord = 450,
	shredder = 520, muerta = 900, hoodwink = 900, snapfire = 900, techies = 600,
	arc_warden = 850, invoker = 1100, largo = 800, bex = 750,
}

fight.HOLD_DAMAGE = {
	lina_dragon_slave = true, lina_light_strike_array = true, kunkka_torrent = true, kez_echo_slash = true,
	ursa_earthshock = true, void_spirit_resonant_pulse = true, troll_warlord_whirling_axes_melee = true,
	troll_warlord_whirling_axes_ranged = true, gyrocopter_homing_missile = true, gyrocopter_rocket_barrage = true, mirana_starfall = true,
	snapfire_scatterblast = true, hoodwink_acorn_shot = true, techies_sticky_bomb = true,
	sniper_headshot = true, arc_warden_spark_wraith = true, windrunner_shackleshot = true,
}

fight.MANAGED = {
	ursa_earthshock = true, ursa_fury_swipes = true, ursa_enrage = true, ursa_overpower = true,
	oracle_fates_edict = true, oracle_rain_of_destiny = true, oracle_false_promise = true, oracle_purifying_flames = true, oracle_fortunes_end = true,
	dazzle_shadow_wave = true, dazzle_nothl_projection = true, dazzle_shallow_grave = true,
	keeper_of_the_light_chakra_magic = true, keeper_of_the_light_spirit_form_illuminate = true,
	keeper_of_the_light_blinding_light = true, keeper_of_the_light_illuminate = true,
	lina_light_strike_array = true, lina_dragon_slave = true, lina_laguna_blade = true,
	gyrocopter_call_down = true, gyrocopter_rocket_barrage = true, gyrocopter_homing_missile = true, gyrocopter_flak_cannon = true,
	mars_arena_of_blood = true, legion_commander_gladiators_unite = true, legion_commander_overwhelming_odds = true,
	kunkka_torrent_storm = true, kunkka_tidal_wave = true, kunkka_x_marks_the_spot = true, kunkka_ghostship = true, kunkka_torrent = true,
	snapfire_scatterblast = true, snapfire_lil_shredder = true, snapfire_firesnap_cookie = true, snapfire_mortimer_kisses = true,
	arc_warden_magnetic_field = true, arc_warden_summon_runes = true, arc_warden_flux = true, arc_warden_spark_wraith = true,
	arc_warden_tempest_double = true,
	muerta_the_calling = true, muerta_dead_shot = true, muerta_spectral_blast = true, muerta_pierce_the_veil = true,
	void_spirit_dissimilate = true, void_spirit_resonant_pulse = true, void_spirit_astral_step = true,
	kez_switch_weapons = true, kez_falcon_rush = true, kez_grappling_claw = true, kez_raptor_dance = true,
	hoodwink_acorn_shot = true, hoodwink_bushwhack = true, hoodwink_sharpshooter = true, hoodwink_scurry = true,
	hoodwink_hunters_boomerang = true, hoodwink_decoy = true,
	mirana_starfall = true, mirana_arrow = true, mirana_leap = true, mirana_solar_flare = true,
	crystal_maiden_frostbite = true, crystal_maiden_crystal_nova = true,
	venomancer_snakekiss = true, venomancer_venomous_gale = true, venomancer_plague_ward = true, venomancer_noxious_plague = true,
	spirit_breaker_nether_strike = true, spirit_breaker_charge_of_darkness = true,
	windrunner_shackleshot = true, windrunner_powershot = true, windrunner_focusfire = true,
	techies_land_mines = true, techies_sticky_bomb = true, techies_reactive_tazer = true, techies_suicide = true,
	dark_seer_wall_of_replica = true, dark_seer_vacuum = true, dark_seer_ion_shell = true, dark_seer_surge = true,
	sniper_shrapnel = true, sniper_headshot = true, sniper_assassinate = true, sniper_concussive_grenade = true, sniper_take_aim = true,
	axe_counter_helix = true, axe_battle_hunger = true, axe_culling_blade = true, axe_berserkers_call = true,
	marci_grapple = true, marci_grapple_throw = true, marci_bodyguard = true, marci_special_delivery = true, marci_unleash = true,
	troll_warlord_battle_trance = true, troll_warlord_whirling_axes_melee = true, troll_warlord_whirling_axes_ranged = true,
	dawnbreaker_solar_guardian = true, dawnbreaker_celestial_hammer = true, dawnbreaker_fire_wreath = true, dawnbreaker_luminosity = true,
	shredder_timber_chain = true, shredder_reactive_armor = true,
}

fight.BOSS_OFFENSIVE = {
	axe_culling_blade = true, gyrocopter_call_down = true, kunkka_ghostship = true,
	venomancer_noxious_plague = true, lina_laguna_blade = true,
	windrunner_focusfire = true, windranger_focusfire = true, windrunner_focus_fire = true,
	windranger_focus_fire = true, spirit_breaker_nether_strike = true,
	lina_dragon_slave = true, mirana_starfall = true,
}

function fight.sample_health(track, hp, cap, t)
	if not track then return end
	local prev = track.hp_t
	if not prev or t < prev or t - prev > 1.25 or track.hp_cap ~= cap then
		track.hp_rate = 0
	elseif hp - track.hp_seen >= math.max(60, cap * 0.08) then
		track.hp_rate = 0
	elseif t > prev or hp < track.hp_seen then
		local dt = t - prev
		track.hp_rate = math.max(0, (track.hp_rate or 0) / (1 + dt / 0.8) + (track.hp_seen - hp) / 0.8)
	end
	track.hp_seen, track.hp_t, track.hp_cap = hp, t, cap
end

function fight.expected_health(u, hp, t, delay)
	if not u then return hp or 0 end
	hp = hp or (u.npc and Entity.GetHealth(u.npc)) or u.hp or 0
	t = t or GameRules.GetGameTime()
	local track = u.track
	if not track or not track.hp_t or track.npc ~= u.npc or t < track.hp_t or t - track.hp_t > 1.25 then return hp end
	local recent = (track.hp_rate or 0) / (1 + (t - track.hp_t) / 0.8)
	local fresh = math.max(0, (track.hp_seen or hp) - hp)
	return math.max(0, hp - (delay or 0) * (recent + fresh / 0.8))
end

function fight.stage_name(name)
	if type(name) ~= "string" or name == "" then return false end
	local n = name:lower()
	if n == "npc_dota_boss_aghanim_crystal" or n == "npc_dota_boss_aghanim_spear" then return false end
	return n == "npc_dota_practice_cogliacci" or n:find("_automaton$") ~= nil or n:find("^npc_dota_boss_") ~= nil
		or n:find("dark_carnival_boss", 1, true) ~= nil or n:find("puppet_king", 1, true) ~= nil
		or n:find("showstopper", 1, true) ~= nil or n:find("boss_aghanim", 1, true) ~= nil
		or fight.DC_BOSS_NAMES[n] == true
end

function fight.room_boss(name, room)
	if not room or room == "" then return true end
	if room == "combat_15_cogliacci" or room == "combat_16_cogliacci_transformed" or room:find("ringmaster", 1, true) then
		return name == "npc_dota_boss_cogliacci" or name == "npc_dota_practice_cogliacci"
	end
	if room == "combat_15_aghanim" then return name == "npc_dota_boss_aghanim" end
	local key = room:match("^combat_%d+_(.+_automaton)$")
	return not key or name == "npc_dota_" .. key
end

function fight.transforming(npc, name, hp)
	if not npc then return false end
	local stage = __require("assets.dc_shared").run_stage
	if stage ~= "combat_15_cogliacci" then return false end
	if not name then
		if not Entity.IsNPC(npc) then return false end
		name = NPC.GetUnitName(npc)
	end
	if name ~= "npc_dota_boss_cogliacci" and name ~= "npc_dota_practice_cogliacci" then return false end
	if NPC.HasModifier(npc, "modifier_dark_carnival_cogliacci_borrowed_time_fx") then return true end
	local seen = fight.cog_one or {}
	fight.cog_one = seen
	if hp ~= 1 and Entity.GetHealth(npc) ~= 1 then
		seen[npc] = nil
		return false
	end
	if NPC.HasState(npc, INVULNERABLE) or NPC.HasModifier(npc, "modifier_dark_carnival_boss_cinematic_actor") then return true end
	local t = GameRules.GetGameTime()
	local at = seen[npc]
	if not at or t < at then
		at = t
		seen[npc] = t
	end
	return t - at < 1.5
end

function fight.elite(u)
	if not u or u.decoy or u.prio_destroy or u.visible == false then return false end
	return u.elite or u.hero or u.big or (u.name and u.name:find("captain", 1, true) ~= nil)
		or (u.npc ~= nil and NPC.IsConsideredHero ~= nil and NPC.IsConsideredHero(u.npc) == true)
end

function fight.boss_available(u)
	if not u or u.hero or u.decoy or u.prio_destroy or u.attack_only or u.visible == false
		or (u.hp or 1) <= 0 or not u.npc or not u.x or not u.y then return false end
	local n = u.npc
	if not Entities.Contains(n) or not Entity.IsAlive(n) or Entity.IsDormant(n) or (Entity.GetHealth(n) or 0) <= 0
		or NPC.IsWaitingToSpawn(n) or not NPC.IsVisible(n) then return false end
	if NPC.HasState(n, INVULNERABLE) or NPC.HasState(n, OUT_OF_GAME) or NPC.HasState(n, UNTARGETABLE)
		or fight.transforming(n, u.name) then return false end
	local deadline = (u.track and u.track.settle_until) or u.settle_until
	if deadline and GameRules.GetGameTime() < deadline then return false end
	local pos = Entity.GetAbsOrigin(n)
	return pos ~= nil and (pos.x - u.x) ^ 2 + (pos.y - u.y) ^ 2 < 320 * 320
end

function fight.set_combo_boss(ctx, cached, objective, room)
	ctx.boss_fight, ctx.boss_u, ctx.final_boss, ctx.boss_room, ctx.boss_uptime = false, nil, false, room, false
	if fight.brawl then return end
	local rank = -1
	local in_final = room == "combat_15_cogliacci" or room == "combat_16_cogliacci_transformed"
	local stage = objective or in_final or room == "combat_15_aghanim" or (room ~= nil and room:find("_automaton$") ~= nil)
	if not stage and (not room or room == "") and cached and Entities.Contains(cached) and Entity.IsAlive(cached) then
		stage = fight.stage_name(NPC.GetUnitName(cached))
	end
	for _, u in ipairs(ctx.units) do
		if (stage or u.big or u.npc == cached) and not u.hero and not u.decoy and not u.prio_destroy
			and fight.stage_name(u.name) and fight.room_boss(u.name, room) then
			stage = true
			if u.name == "npc_dota_boss_cogliacci" or u.name == "npc_dota_practice_cogliacci" then in_final = true end
			if fight.boss_available(u) then
				local priority = (ctx.focus and ctx.focus.npc == u.npc and 2 or 0) + (cached == u.npc and 1 or 0)
				if priority > rank then rank, ctx.boss_u = priority, u end
			end
		end
	end
	ctx.boss_fight, ctx.final_boss = stage == true, in_final
	ctx.boss_uptime = ctx.boss_fight and ctx.boss_u ~= nil and #ctx.units == 1
end

function fight.boss_direct_damage(hero, ab, name, cp)
	if name == "lina_dragon_slave" then
		if fight.has_relic(hero, "dancing_dragon") or fight.has_relic(hero, "smoldering_soul") then return nil end
		local soul = NPC.GetAbility(hero, "lina_fiery_soul_dc") or NPC.GetAbility(hero, "lina_fiery_soul")
		if soul and fight.is_ab(soul) and (Ability.GetLevel(soul) or 0) > 0 then
			local cap = special(soul, {"fiery_soul_max_stacks"})
			local buff = NPC.GetModifier and (NPC.GetModifier(hero, "modifier_lina_fiery_soul") or NPC.GetModifier(hero, "modifier_lina_fiery_soul_dc"))
			if cap == 0 or not buff or not Modifier or not Modifier.GetStackCount or not Modifier.GetDieTime
				or (Modifier.GetStackCount(buff) or 0) < cap
				or (Modifier.GetDieTime(buff) or 0) < GameRules.GetGameTime() + cp + 2 then return nil end
		end
		return special(ab, {"dragon_slave_damage", "damage"})
	elseif name == "mirana_starfall" then
		if has(Ability.GetBehavior(ab, false) or 0, B_POINT) or fight.has_relic(hero, "starcallers_sight") then return nil end
		return 2 * special(ab, {"damage", "starfall_damage"})
	end
	return nil
end

function fight.attack_preferred(ctx, ab, name, cp)
	if not ctx.boss_uptime or ctx.caster ~= false or #ctx.units ~= 1 or cp <= 0.15 or (ctx.hp or 0) < 0.55
		or ctx.kiting or ctx.trapped or ctx.dodge_only or ctx.dodge_pending or ctx.free_window or ctx.exit_rush or ctx.spotlight then return false end
	local hero, boss = ctx.hero, ctx.boss_u
	local lost_time = cp + 0.10 - (ctx.next_attack_in or 0)
	if lost_time <= 0 or ctx.focus ~= boss or (NPC.GetCurrentLevel(hero) or 0) < 18
		or not fight.volley_target(boss, true) or not NPC.GetArmorDamageMultiplier
		or NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_DISARMED) then return false end
	local hp, bp = Entity.GetAbsOrigin(hero), Entity.GetAbsOrigin(boss.npc)
	local reach = (NPC.GetAttackRange(hero) or 0) + (NPC.GetAttackRangeBonus(hero) or 0) - 8
	if not hp or not bp or reach <= 0 or (hp.x - bp.x) ^ 2 + (hp.y - bp.y) ^ 2 > reach * reach then return false end
	local interval = NPC.GetSecondsPerAttack and NPC.GetSecondsPerAttack(hero, false)
	if not interval or interval <= 0 then return false end
	local ok, armor = pcall(NPC.GetArmorDamageMultiplier, boss.npc)
	if not ok or type(armor) ~= "number" or armor <= 0 then return false end
	local damage = fight.boss_direct_damage(hero, ab, name, cp)
	if not damage or damage <= 0 then return false end
	local amp = NPC.GetBaseSpellAmp and NPC.GetBaseSpellAmp(hero) or 0
	if amp > 1 then amp = amp / 100 end
	local ceiling = damage * (1 + math.max(0, amp)) * 1.5
	local swing = (NPC.GetMinDamage(hero) or 0) + (NPC.GetBonusDamage(hero) or 0)
	local lost = swing * math.min(1, armor) * lost_time / interval
	if lost <= ceiling or math.min(boss.hp or math.huge, Entity.GetHealth(boss.npc) or 0) <= ceiling then return false end
	return true
end

function fight.boss_spell_ok(ctx, ab, cp)
	if not ctx or not ctx.boss_fight or fight.brawl or not ab then return true end
	local key = (Ability.GetName(ab) or ""):gsub("_dc$", "")
	if not fight.BOSS_OFFENSIVE[key] then return true end
	local boss = ctx.boss_u
	local wave = key == "lina_dragon_slave" or key == "mirana_starfall"
	if not fight.boss_available(boss) then
		if not wave then return false end
		local count = 0
		for _, u in ipairs(ctx.units) do
			if not u.hero and not fight.stage_name(u.name) and fight.volley_target(u) then
				count = count + 1
				if count >= 3 then return true end
			end
		end
		return false
	end
	if not wave then return true end
	if #ctx.units == 1 and boss.immune then return false end
	return not fight.attack_preferred(ctx, ab, key, cp or 0)
end

function fight.volley_target(u, physical)
	if not (u and u.npc and u.visible ~= false and (u.hp or 1) > 0)
		or u.decoy or u.attack_only or u.prio_destroy or (not physical and u.immune)
		or not Entities.Contains(u.npc) or not Entity.IsAlive(u.npc) or Entity.IsDormant(u.npc)
		or (Entity.GetHealth(u.npc) or 0) <= 0 or fight.transforming(u.npc, u.name) then return false end
	local st = Enum.ModifierState
	return not (NPC.HasState(u.npc, INVULNERABLE) or NPC.HasState(u.npc, OUT_OF_GAME)
		or (physical and st.MODIFIER_STATE_ATTACK_IMMUNE and NPC.HasState(u.npc, st.MODIFIER_STATE_ATTACK_IMMUNE)))
end

function fight.can_strike(hero, u, delay)
	if not u or u.los_me == false or u.no_basic_attack then return false end
	local reach = (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus(hero) or 0)
	if (u.no_melee and reach <= 325) or NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_DISARMED) then return false end
	reach = reach + (NPC.GetHullRadius(hero) or 24) + (u.hull or 24)
	local x, y = origin(hero)
	local dx, dy = u.x - x, u.y - y
	local dt = delay or 0
	return dx * dx + dy * dy <= reach * reach and (dx + dt * (u.vx or 0)) ^ 2 + (dy + dt * (u.vy or 0)) ^ 2 <= reach * reach
		and fight.volley_target(u, true)
end

function fight.can_drain(hero, units)
	for _, u in ipairs(units or {}) do
		if fight.can_strike(hero, u, 0.15) then return true end
	end
	return false
end

function fight.safe_dash(ctx, x, y, escape, eta)
	if not ctx or ctx.no_dash then return false end
	if ctx.landing_safe and not ctx.landing_safe(ctx.hero, x, y, eta or 0.35, escape) then return false end
	local danger = ctx.danger_fn or __require("assets.dc_shared").danger_at
	if not danger then return true end
	if (danger(x, y) or 0) > 0.25 then return false end
	local hx, hy = origin(ctx.hero)
	local steps = math.ceil(dist(hx, hy, x, y) / 100)
	local leaving = escape and (danger(hx, hy) or 0) > 0.25
	for i = 1, steps - 1 do
		local f = i / steps
		local unsafe = (danger(hx + (x - hx) * f, hy + (y - hy) * f) or 0) > 0.25
		if unsafe and not leaving then return false end
		if not unsafe then leaving = false end
	end
	return true
end

function fight.hold_damage(ab, ctx)
	if not (ab and ctx and ctx.last_hit) or ctx.kiting or ctx.trapped or ctx.dodge_only then return false end
	return fight.HOLD_DAMAGE[(Ability.GetName(ab) or ""):gsub("_dc$", "")] == true
end

function fight.opt_on(key)
	local w = __require("assets.dc_shared")[key]
	return w == nil or w:Get() ~= false
end

function fight.managed_spell(name)
	return type(name) == "string" and fight.MANAGED[(name:gsub("_dc$", ""))] == true
end

function fight.reflecting(hero, target)
	return target ~= nil and target ~= hero and hero ~= nil and Entity.GetTeamNum(hero) ~= Entity.GetTeamNum(target)
		and NPC.HasModifier(target, "modifier_dark_carnival_elite_shell_counterspell")
end

function fight.live_target(hero, target)
	if not target or not Entities.Contains(target) or not Entity.IsAlive(target) or Entity.IsDormant(target) then return false end
	if not Entity.IsNPC(target) then return true end
	if NPC.HasState(target, OUT_OF_GAME) then return false end
	if hero and Entity.GetTeamNum(hero) ~= Entity.GetTeamNum(target) then
		local st = Enum.ModifierState
		if (Entity.GetHealth(target) or 0) <= 0 or fight.transforming(target) or NPC.HasState(target, INVULNERABLE)
			or NPC.HasState(target, UNTARGETABLE)
			or (st.MODIFIER_STATE_UNTARGETABLE_ENEMY and NPC.HasState(target, st.MODIFIER_STATE_UNTARGETABLE_ENEMY))
			or fight.reflecting(hero, target) then return false end
	end
	return true
end

function fight.order_mana(hero)
	local live = NPC.GetMana(hero) or 0
	local om = fight._om
	if om and om.f == cur_frame() and om.owner == hero then return math.min(live, om.left) end
	return live
end

function fight.lethal_eta(a, diff)
	if fight.brawl or not a then return nil end
	local f, idx = cur_frame(), Entity.GetIndex(a)
	local lc = fight._lethal_c
	if not lc or lc.f ~= f then
		lc = {f = f}
		fight._lethal_c = lc
	end
	local r = lc[idx]
	if r == nil then
		local d = __require("assets.dc_dodger")
		r = false
		if d and d.oracle_lethal then
			local ok, lethal, eta = pcall(d.oracle_lethal, a, diff)
			if ok and lethal == true then r = type(eta) == "number" and eta or 0 end
		end
		lc[idx] = r
	end
	return r or nil
end

function fight.save_protected(a)
	return a ~= nil and (NPC.HasModifier(a, "modifier_dazzle_shallow_grave") or NPC.HasModifier(a, "modifier_dazzle_shallow_grave_dc")
		or NPC.HasModifier(a, "modifier_oracle_false_promise") or NPC.HasModifier(a, "modifier_oracle_false_promise_dc")
		or NPC.HasModifier(a, "modifier_oracle_false_promise_timer") or NPC.HasModifier(a, "modifier_oracle_false_promise_timer_dc"))
end

function fight.engagement(ctx)
	local hero, units = ctx.hero, ctx.units
	local key = (NPC.GetUnitName(hero) or ""):lower():gsub("^npc_dota_hero_", ""):gsub("_dc$", "")
	local reach = fight.engage_radius[key] or 700
	local hx, hy = origin(hero)
	local near, major, valid = 0, false, 0
	for _, u in ipairs(units) do
		if u.visible ~= false and not u.decoy and not u.attack_only and (u.hp or 1) > 0 then
			valid = valid + 1
			local dx, dy = u.x - hx, u.y - hy
			local px, py = dx + (u.vx or 0) * 0.25, dy + (u.vy or 0) * 0.25
			if dx * dx + dy * dy <= reach * reach and px * px + py * py <= (reach + 60) ^ 2 then
				near = near + 1
				if u.big or u.hero then major = true end
			end
		end
	end
	ctx.big_any, ctx.engage_reach, ctx.near_count = ctx.big, reach, near
	if fight.opt_on("dc_engage_gate_ui") then ctx.big = major or near >= 4 end
	local fu = ctx.focus
	ctx.last_hit = false
	if valid == 1 and fu and ctx.hp >= 0.55 and not fu.prio_destroy and not fight.elite(fu) then
		local swing = (NPC.GetMinDamage(hero) or 0) + (NPC.GetBonusDamage(hero) or 0)
		if (fu.hp or math.huge) <= swing * 0.65 and not NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_DISARMED) then
			local reach_now = (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus(hero) or 0)
			ctx.last_hit = dist(hx, hy, fu.x, fu.y) <= reach_now
				and dist(hx, hy, fu.x + (fu.vx or 0) * 0.3, fu.y + (fu.vy or 0) * 0.3) <= reach_now
		end
	end
end

function fight.context(hero, units, focus, tag, push)
	local big, heroes = false, 0
	for _, u in ipairs(units) do
		if u.big then big = true end
		if u.hero then heroes = heroes + 1 end
	end
	if #units >= 4 then big = true end
	local wn, hp0 = 0, Entity.GetAbsOrigin(hero)
	local pool = (_wc.enemy_hero == hero and _wc.enemy_f == cur_frame() and _wc.enemy_all) or units
	for i = 1, #pool do
		local u = pool[i]
		if u.name == "npc_dota_pugna_nether_ward" and (u.x - hp0.x) ^ 2 + (u.y - hp0.y) ^ 2 <= 1960000 then wn = wn + 1 end
	end
	local ctx = {
		hero = hero, player = Players.GetLocal(), units = units, focus = focus, big = big, heroes = heroes, ward_n = wn > 0 and wn or nil,
		hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero)),
		mana = NPC.GetMana(hero) / math.max(1, NPC.GetMaxMana(hero)),
		tag = tag, push = push == true, min_hits = 2,
	}
	if tag == "dc_selfplay" then
		fight.engagement(ctx)
		fight.set_combo_boss(ctx, nil, nil, __require("assets.dc_shared").run_stage)
	end
	return ctx
end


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
		v = H ~= nil and H.finale_channel_unsafe ~= nil and (H.finale_channel_unsafe(hero, t) or H.lich_channel_unsafe(hero, t)) or false
	end
	c.f, c.h, c.v = f, hero, v
	return v
end

function fight.spell_silenced(hero)
	return NPC.HasState(hero, SILENCED) or NPC.HasModifier(hero, "modifier_item_mask_of_madness_berserk")
end

local function ready(hero, ability)
	if not ability or Ability.GetLevel(ability) <= 0 or Ability.IsHidden(ability) then return false end
	if not (Ability.GetName(ability) or ""):find("^item_") and fight.spell_silenced(hero) then return false end
	if fight.channel_unsafe(hero) and has(Ability.GetBehavior(ability) or 0, 128) then return false end
	if not Ability.IsCastable(ability, fight.order_mana(hero)) then return false end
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
	if Ability.CastPosition(ability, Vector(x, y, Entity.GetAbsOrigin(ctx.hero).z), false, ctx.push == true, true, ctx.tag) == false then return false end
	mark(ability)
	local name = Ability.GetName(ability)
	if name:find("^shredder_chakram") or name == "shredder_twisted_chakram" then
		chakram_spot[name] = Vector(x, y, Entity.GetAbsOrigin(ctx.hero).z)
		if fight._ch_empty then fight._ch_empty[name] = nil end
	end
	return true
end

local function attack_damage(hero)
	return (NPC.GetMinDamage(hero) or 0) + (NPC.GetBonusDamage(hero) or 0)
end

local SUMMON_KEYS = {"tempest_double", "phantasm", "summon", "golem", "serpent_ward", "exorcism",
	"call_of_the_wild", "spirit_bear", "broodmother_spider", "familiar", "hound", "warlock_golem", "clone",
	"forge_spirit"}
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


local function leaves_ult_mana(hero, ability, ctx)
	if not ctx.big then return true end
	for i = 0, 15 do
		local ult = NPC.GetAbilityByIndex(hero, i)
		if ult and ult ~= ability and fight.is_ab(ult)
			and Ability.IsUltimate(ult) and Ability.GetLevel(ult) > 0 and Ability.GetCooldown(ult) < 3 and not Ability.IsHidden(ult)
			and fight.spell_on(Ability.GetName(ult) or "") then
			if fight.order_mana(hero) - (Ability.GetManaCost(ability) or 0) < (Ability.GetManaCost(ult) or 0) then return false end
		end
	end
	return true
end

local function fighting_range(ctx)
	return NPC.GetAttackRange(ctx.hero) + NPC.GetAttackRangeBonus(ctx.hero) + 250
end

local function spell_worth(ability, ctx, score, burn)
	if clone_spell(ability) then return true end
	if precious(ability) and not precious_ok(ctx) then return false end
	if burn <= 0 then return false end
	return leaves_ult_mana(ctx.hero, ability, ctx)
end

function fight.is_double(u)
	return NPC.HasModifier(u, "modifier_arc_warden_tempest_double") or NPC.HasModifier(u, "modifier_arc_warden_tempest_double_dc")
end

local function ally_stats(ctx)
	if ctx._ally_done then return ctx._ally_hp, ctx._ally_mana, ctx._ally_unit end
	ctx._ally_done = true
	local hero = ctx.hero
	local hx, hy = origin(hero)
	local min_hp, min_mp, hurt_u = 1, 1, nil
	local team = Entity.GetTeamNum(hero)
	local near = Heroes.InRadius(Vector(hx, hy, 0), 1150, team, Enum.TeamType.TEAM_FRIEND, true, true)
	for _, u in ipairs(near or {}) do
		if u ~= hero and Entity.IsAlive(u) and not NPC.IsIllusion(u) and not fight.is_double(u) then
			local uhp = Entity.GetHealth(u) / math.max(1, Entity.GetMaxHealth(u))
			if uhp < min_hp then min_hp, hurt_u = uhp, u end
			local mxm = NPC.GetMaxMana(u)
			if mxm and mxm > 0 then
				local ump = NPC.GetMana(u) / mxm
				if ump < min_mp then min_mp = ump end
			end
		end
	end
	ctx._ally_hp, ctx._ally_mana, ctx._ally_unit = min_hp, min_mp, hurt_u
	return min_hp, min_mp, hurt_u
end

local shell_mem = {self_at = -99, ally = {}, last_seen = 0}

function fight.cast_spell(ability, ctx)
	if ctx._kite_miss and ctx._kite_miss[ability] and ctx.tag == "dc_selfplay"
		and ctx.kiting == true and not ctx.dodge_only then return false end
	local hero = ctx.hero
	if not ready(hero, ability) or NPC.HasState(hero, SILENCED) or #ctx.units == 0 or fight.ward_lethal(ability, ctx) then return false end
	if ctx.tag == "dc_selfplay" and ((ctx._brain_declined and fight.managed_spell(Ability.GetName(ability) or "") and fight.opt_on("dc_brain_only_ui")) or fight.hold_damage(ability, ctx)) then return false end
	if ctx.boss_fight and not fight.boss_spell_ok(ctx, ability, fight.cast_delay(ability, 0)) then return false end
	local info = fight.spell_info(ability)
	if not info and Ability.IsUltimate(ability) then
		local b = (Ability.GetBehavior and (Ability.GetBehavior(ability, true) or Ability.GetBehavior(ability, false))) or 0
		local team = (Ability.GetTargetTeam and Ability.GetTargetTeam(ability)) or 0
		local base = {radius = 300, width = 0, length = 0, speed = 0,
			delay = fight.cast_delay(ability, 0),
			range = (Ability.GetCastRange and Ability.GetCastRange(ability)) or 0}
		if has(b, B_UNIT) then
			base.kind = has(team, TEAM_ENEMY_BIT) and "unit" or "self"
		elseif has(b, B_NO_TARGET) then
			base.kind = "around"
		elseif has(b, B_POINT) then
			base.kind = "ground"
		end
		if base.kind then
			log("ult fallback:", Ability.GetName(ability), "=>", base.kind)
			info = base
		end
	end
	if not info then return false end
	local keep_nm = Ability.GetName(ability) or ""
	if (keep_nm:find("ursa_enrage", 1, true) or keep_nm:find("battle_trance", 1, true)) and ctx.hp >= 0.54 and not ctx.big then return false end
	if ctx.max_cast_point and (info.delay or 0) > ctx.max_cast_point then return false end
	local hx, hy = origin(hero)
	local range = info.range + NPC.GetCastRangeBonus(hero)
	local strict_unit = ctx.strict_unit_range == true and ctx.tag == "dc_selfplay" and ctx.kiting == true and info.range > 0
	local units = ctx.units

	if info.kind == "save" then
		local ab_nm = (Ability.GetName(ability) or ""):lower()
		local beh = Ability.GetBehavior(ability, false) or Ability.GetBehavior(ability) or 0
		local near = fight.nearest(hx, hy, units)
		local near_d = near and dist(hx, hy, near.x, near.y) or 99999
		local ahp, _, au = ally_stats(ctx)
		if has(beh, B_TOGGLE) then
			local is_on = Ability.GetToggleState(ability)
			if (not is_on and ctx.mana >= 0.12 and (ctx.hp < 0.72 or (au and ahp < 0.72)))
				or (is_on and ((ctx.hp > 0.92 and ahp > 0.90) or ctx.mana < 0.08)) then
				if Ability.Toggle(ability, false, ctx.push == true, true, ctx.tag) == false then return false end
				mark(ability)
				return true
			end
			return false
		elseif has(beh, B_NO_TARGET) and not has(beh, B_UNIT) then
			local ok_cast
			if ab_nm:find("time_lapse", 1, true) then
				ok_cast = ctx.hp <= 0.36 and near_d <= 950
			elseif ab_nm:find("shadow_dance", 1, true) then
				ok_cast = near_d <= 950 and (ctx.hp <= 0.45 or (ctx.big and ctx.hp <= 0.60 and near_d <= 450))
			elseif ab_nm:find("windrun", 1, true) then
				ok_cast = near_d <= 950 and (ctx.hp <= 0.68 or ctx.kiting or near_d <= 380)
			elseif ab_nm:find("resonant_pulse", 1, true) then
				ok_cast = near_d <= 520 and (ctx.hp <= 0.78 or #units >= 2 or ctx.big)
			elseif ab_nm:find("blade_fury", 1, true) then
				ok_cast = not NPC.HasState(hero, MAGIC_IMMUNE)
					and ((ctx.hp <= 0.45 and near_d <= 950) or (near_d <= 280 and (#units >= 3 or ctx.big)))
				if not ok_cast and info.radius > 0 then
					local bf_score, bf_hits = circle_score(units, hx, hy, info.radius, info.delay)
					ok_cast = worth(bf_score, bf_hits, ctx, ability)
						and spell_worth(ability, ctx, bf_score, hp_in(units, function(u) return dist(hx, hy, u.x, u.y) <= info.radius end, hero))
				end
			else
				ok_cast = near_d <= 950 and (ctx.hp <= 0.48 or (ctx.big and near_d <= 650))
			end
			if not ok_cast or Ability.CastNoTarget(ability, false, ctx.push == true, true, ctx.tag) == false then return false end
			mark(ability)
			return true
		elseif has(beh, B_POINT) and not has(beh, B_UNIT) then
			if ctx.dodge_only or ctx.kiting then return false end
			if ctx.hp <= 0.58 and near_d <= 950 then return cast_point(ability, hx, hy, ctx) end
			if au and ahp <= 0.55 then
				local ap = Entity.GetAbsOrigin(au)
				if range <= 0 or dist(hx, hy, ap.x, ap.y) <= range + 60 then return cast_point(ability, ap.x, ap.y, ctx) end
			end
			return false
		end
		local hard_save = ab_nm:find("shallow_grave", 1, true) or ab_nm:find("false_promise", 1, true)
		local cold = ab_nm:find("cold_embrace", 1, true) ~= nil
		if hard_save and ctx.tag == "dc_selfplay" and not ctx.dodge_only then return false end
		local strong = hard_save or cold
		local wave = ab_nm:find("shadow_wave", 1, true) ~= nil
		local self_thr = strong and 0.32 or (wave and 0.68 or 0.62)
		local ally_thr = strong and 0.32 or (wave and 0.65 or 0.58)
		if hard_save and au and fight.save_protected(au) then au = nil end
		local function send(tgt)
			if not fight.live_target(hero, tgt) or Ability.CastTarget(ability, tgt, false, ctx.push == true, true, ctx.tag) == false then return false end
			mark(ability)
			return true
		end
		if ab_nm:find("bodyguard", 1, true) then
			if au then
				local ap = Entity.GetAbsOrigin(au)
				if (range <= 0 or dist(hx, hy, ap.x, ap.y) <= range + 60) and (ahp <= 0.78 or ctx.big) then return send(au) end
			end
			if ctx.hp <= self_thr and near_d <= 950 then return send(hero) end
			return false
		end
		if (ctx.hp <= self_thr or (ab_nm:find("surge", 1, true) and ctx.kiting)) and near_d <= 950
			and not (hard_save and fight.save_protected(hero)) then
			return send(hero)
		end
		if au and ahp <= ally_thr then
			local ap = Entity.GetAbsOrigin(au)
			if range <= 0 or dist(hx, hy, ap.x, ap.y) <= range + 80 then return send(au) end
		end
		return false
	elseif info.kind == "chakra" then
		local self_need = ctx.mana < 0.78
		if not self_need and keep_nm:find("chakra_magic", 1, true) then
			for i = 0, 5 do
				local oab = NPC.GetAbilityByIndex(hero, i)
				if oab and oab ~= ability and Ability.GetLevel(oab) > 0 and not Ability.IsHidden(oab) then
					local ocd = Ability.GetCooldown(oab) or 0
					if ocd > 1.5 and not Ability.IsUltimate(oab) then self_need = true; break end
				end
			end
		end
		local tgt = self_need and hero or nil
		if not tgt then
			local team = Entity.GetTeamNum(hero)
			local ok_r, allies = pcall(Heroes.InRadius, Vector(hx, hy, 0), math.max(range, 900) + 60, team, Enum.TeamType.TEAM_FRIEND, true, true)
			local best_mp = 0.55
			if ok_r and type(allies) == "table" then
				for _, a in ipairs(allies) do
					if a ~= hero and Entity.IsAlive(a) and not NPC.IsIllusion(a) and not fight.is_double(a) then
						local mx = NPC.GetMaxMana(a) or 0
						if mx > 0 then
							local mp = (NPC.GetMana(a) or 0) / mx
							if mp < best_mp then best_mp, tgt = mp, a end
						end
					end
				end
			end
		end
		if not tgt then return false end
		Ability.CastTarget(ability, tgt, false, ctx.push == true, true, ctx.tag)
		mark(ability)
		return true
	elseif info.kind == "edict" then
		local tteam = (Ability.GetTargetTeam and Ability.GetTargetTeam(ability)) or 0
		if has(tteam, 1) and not has(tteam, TEAM_ENEMY_BIT) then
			local ahp, _, au = ally_stats(ctx)
			local near = fight.nearest(hx, hy, units)
			local near_d = near and dist(hx, hy, near.x, near.y) or 99999
			local tgt
			if au and ahp < 0.72 and ahp <= ctx.hp + 0.08 then
				local ap = Entity.GetAbsOrigin(au)
				if range <= 0 or dist(hx, hy, ap.x, ap.y) <= range + 60 then tgt = au end
			end
			if not tgt and (ctx.hp < 0.74 or (near_d <= 480 and (ctx.big or #units >= 2))) then tgt = hero end
			if not tgt or not fight.live_target(hero, tgt) then return false end
			if Ability.CastTarget(ability, tgt, false, ctx.push == true, true, ctx.tag) == false then return false end
			mark(ability)
			return true
		end
		local u = fight.best_unit(hx, hy, units, strict_unit and range or math.max(range, 850), 0, ctx.focus, true, strict_unit)
		if not u or not (u.big or u.hero or u.hp > 600) or not fight.target_ready(ctx, ability, u.npc) then return false end
		Ability.CastTarget(ability, u.npc, false, ctx.push == true, true, ctx.tag)
		mark(ability)
		return true
	elseif info.kind == "flames" then
		local team = Entity.GetTeamNum(hero)
		local ok_r, allies = pcall(Heroes.InRadius, Vector(hx, hy, 0), math.max(range, 850) + 60, team, Enum.TeamType.TEAM_FRIEND, true, true)
		local heal_t, heal_p = nil, 0.45
		if ok_r and type(allies) == "table" then
			for _, a in ipairs(allies) do
				if Entity.IsAlive(a) and not NPC.IsIllusion(a) and not fight.is_double(a) then
					local ahp = Entity.GetHealth(a) / math.max(1, Entity.GetMaxHealth(a))
					if NPC.HasModifier(a, "modifier_oracle_false_promise") or NPC.HasModifier(a, "modifier_oracle_false_promise_timer") or NPC.HasModifier(a, "modifier_oracle_false_promise_dc") or NPC.HasModifier(a, "modifier_oracle_false_promise_timer_dc") then
						heal_t = a; break
					elseif ahp < heal_p and (NPC.HasModifier(a, "modifier_oracle_fates_edict")
						or NPC.HasModifier(a, "modifier_oracle_fates_edict_dc")
						or Entity.GetHealth(a) > 2 * special(ability, {"damage"})) then
						heal_p, heal_t = ahp, a
					end
				end
			end
		end
		if heal_t then
			Ability.CastTarget(ability, heal_t, false, ctx.push == true, true, ctx.tag)
			mark(ability)
			return true
		end
		local u = fight.best_unit(hx, hy, units, strict_unit and range or math.max(range, 850), 0, ctx.focus, true, strict_unit)
		if not u or not fight.target_ready(ctx, ability, u.npc) then return false end
		Ability.CastTarget(ability, u.npc, false, ctx.push == true, true, ctx.tag)
		mark(ability)
		return true
	elseif info.kind == "shell" then
		local t = GameRules.GetGameTime()
		if (shell_mem.last_seen or 0) > t + 30 then shell_mem.self_at, shell_mem.ally = -99, {} end
		shell_mem.last_seen = t
		local shell_cd = info.shell_cd or 18
		local function enemies_around(px, py)
			local n = 0
			for _, u in ipairs(units) do
				if dist(px, py, u.x, u.y) <= 340 then n = n + 1 end
			end
			return n
		end
		local best, best_n = nil, -1
		if (t - (shell_mem.self_at or -99)) >= shell_cd then
			best, best_n = hero, enemies_around(hx, hy)
		end
		local team = Entity.GetTeamNum(hero)
		local ok_r, allies = pcall(Heroes.InRadius, Vector(hx, hy, 0), math.max(range, 820), team, Enum.TeamType.TEAM_FRIEND, true, true)
		if ok_r and type(allies) == "table" then
			for _, a in ipairs(allies) do
				if a ~= hero and Entity.IsAlive(a) and not NPC.IsIllusion(a) then
					local ai = Entity.GetIndex(a)
					if (t - (shell_mem.ally[ai] or -99)) >= shell_cd then
						local ap = Entity.GetAbsOrigin(a)
						local n = enemies_around(ap.x, ap.y)
						if n > best_n then best, best_n = a, n end
					end
				end
			end
		end
		if not best or (shell_cd <= 10 and best_n <= 0 and not ctx.big) then return false end
		Ability.CastTarget(ability, best, false, ctx.push == true, true, ctx.tag)
		mark(ability)
		if best == hero then
			shell_mem.self_at = t
		else
			shell_mem.ally[Entity.GetIndex(best)] = t
			for k, v in pairs(shell_mem.ally) do if t - v > 30 then shell_mem.ally[k] = nil end end
		end
		return true
	elseif info.kind == "toggle" then
		if Ability.GetToggleState(ability) then return false end
		Ability.Toggle(ability, false, ctx.push == true, true, ctx.tag)
		mark(ability)
		return true
	elseif info.kind == "buff" or info.kind == "self" then
		local near = fight.nearest(hx, hy, units)
		local reach = math.max(fighting_range(ctx), range, (ctx.kiting or ctx.caster) and 920 or 650)
		if not near or dist(hx, hy, near.x, near.y) > reach then return false end
		local burn = hp_in(units, function(u) return dist(hx, hy, u.x, u.y) <= math.max(920, reach) end, hero)
		local need_n = (clone_spell(ability) or ctx.kiting or ctx.hp < 0.65 or (ctx.caster and ctx.mana >= 0.4)) and 1 or 2
		if not (ctx.big or #units >= need_n) or not spell_worth(ability, ctx, near.weight, burn) then return false end
		if info.kind == "self" then
			local tgt = hero
			local ahp, _, au = ally_stats(ctx)
			local kiss = (Ability.GetName(ability) or ""):find("snakekiss", 1, true) ~= nil
			if au then
				local ap = Entity.GetAbsOrigin(au)
				local d = dist(hx, hy, ap.x, ap.y)
				if ((ahp < 0.60 and ctx.hp > ahp + 0.25) or (kiss and ahp < ctx.hp and ahp < 0.65)) and (range <= 0 or d <= range + 80) then tgt = au end
			end
			if kiss then
				local thp = tgt == hero and ctx.hp or ahp
				if thp >= 0.65 or (tgt == hero and thp >= 0.30 and NPC.HasModifier(hero, "modifier_item_bloodstone_active")) then return false end
			end
			Ability.CastTarget(ability, tgt, false, ctx.push == true, true, ctx.tag)
			mark(ability)
		else
			Ability.CastNoTarget(ability, false, ctx.push == true, true, ctx.tag)
			mark(ability)
		end
		return true
	elseif info.kind == "around" then
		local ab_nm = (Ability.GetName(ability) or ""):lower()
		if ab_nm:find("freezing_field", 1, true) and ctx.hp < 0.34 and not NPC.HasState(hero, MAGIC_IMMUNE) then
			return false
		end
		local score, hits = circle_score(units, hx, hy, info.radius, info.delay)
		local burn = hp_in(units, function(u) return dist(hx, hy, u.x, u.y) <= info.radius end, hero)
		if not worth(score, hits, ctx, ability) or not spell_worth(ability, ctx, score, burn) then return false end
		Ability.CastNoTarget(ability, false, ctx.push == true, true, ctx.tag)
		mark(ability)
		return true
	elseif info.kind == "unit" then
		local u = fight.best_unit(hx, hy, units, strict_unit and range or math.max(range, 150), info.radius, not (precious(ability) and info.radius > 0) and ctx.focus or nil, true, strict_unit)
		local bu = ctx.boss_fight and precious(ability) and ctx.boss_u
		if bu and not bu.immune and not bu.cs and fight.boss_available(bu) and dist(hx, hy, bu.x, bu.y) <= math.max(range, 150) + 50 then u = bu end
		if not u or not fight.target_ready(ctx, ability, u.npc) then return false end
		if dist(hx, hy, u.x, u.y) > math.max(range, 150) + 150 then return false end
		local area_score, area_hits = 0, 0
		if info.radius > 0 then area_score, area_hits = circle_score(units, u.x, u.y, info.radius, 0) end
		if precious(ability) and not u.big and not u.hero and (area_hits or 0) < 4 and (u.hp or 0) < attack_damage(hero) * 2.5 then
			return false
		end
		local score, burn = u.weight, hp_in({u}, function() return true end, hero)
		if info.radius > 0 then
			score = area_score
			burn = hp_in(units, function(o) return dist(u.x, u.y, o.x, o.y) <= info.radius end, hero)
		end
		if not spell_worth(ability, ctx, score, burn) then return false end
		Ability.CastTarget(ability, u.npc, false, ctx.push == true, true, ctx.tag)
		mark(ability)
		return true
	elseif info.kind == "ground" then
		local radius = math.max(info.radius, 150)
		local x, y, score, hits = fight.best_circle(hx, hy, units, radius, math.max(range, 200), info.delay, ctx.focus)
		if not x or not worth(score, hits, ctx, ability) then return false end
		local burn = hp_in(units, function(u) return dist(x, y, u.x, u.y) <= radius end, hero)
		if not single_ok_spell(ability) and not spell_worth(ability, ctx, score, burn) then return false end
		if single_ok_spell(ability) and not leaves_ult_mana(hero, ability, ctx) then return false end
		return cast_point(ability, x, y, ctx)
	elseif info.kind == "line" then
		local x, y, score, hits = fight.best_line(hx, hy, units, info.width, info.length, info.speed, info.delay, ctx.focus)
		if not x or not worth(score, hits, ctx, ability) then return false end
		if not spell_worth(ability, ctx, score, math.huge) then return false end
		return cast_point(ability, x, y, ctx)
	elseif info.kind == "self_point" then
		local near = fight.nearest(hx, hy, units)
		if not near or dist(hx, hy, near.x, near.y) > math.max(fighting_range(ctx), 950) then return false end
		local ab_nm = (Ability.GetName(ability) or ""):lower()
		if ab_nm:find("nothl_projection", 1, true) and not (ctx.big or #units >= 3 or ctx.hp < 0.55) then return false end
		local off, px, py = info.self_offset or 0, hx, hy
		if off > 0 then
			local dx, dy = near.x - hx, near.y - hy
			local dl = math.sqrt(dx * dx + dy * dy)
			if dl > 1 then
				local dir = ab_nm:find("tempest_double", 1, true) and -1 or 1
				px, py = hx + dx / dl * off * dir, hy + dy / dl * off * dir
			end
		end
		return cast_point(ability, px, py, ctx)
	elseif info.kind == "focusfire" then
		local can_whirl = has(Ability.GetTargetTeam(ability) or 0, 1) or NPC.HasModifier(hero, "modifier_item_dark_carnival_relic_scattering_prism")
		if can_whirl and #units >= 3 then
			local near = fight.nearest(hx, hy, units)
			if near and dist(hx, hy, near.x, near.y) <= fighting_range(ctx) + 120 then
				if Ability.CastTarget(ability, hero, false, ctx.push == true, true, ctx.tag) == false then return false end
				mark(ability)
				return true
			end
		end
		local u = fight.best_unit(hx, hy, units, strict_unit and range or math.max(range, 600), 0, ctx.focus, false, strict_unit)
		if not u or (not u.big and not u.hero and (u.hp or 0) < attack_damage(hero) * 3.0) or not fight.target_ready(ctx, ability, u.npc) then return false end
		if Ability.CastTarget(ability, u.npc, false, ctx.push == true, true, ctx.tag) == false then return false end
		mark(ability)
		return true
	elseif info.kind == "vector" and fight.cast_vector then
		local ab_nm = (Ability.GetName(ability) or ""):lower()
		local x, y, score, hits = fight.best_circle(hx, hy, units, math.max(info.radius, 260), math.max(range, 700), info.delay, ctx.focus)
		if not x or not worth(score, hits, ctx, ability) or not spell_worth(ability, ctx, score, math.huge) then return false end
		local dx, dy = x - hx, y - hy
		local dl = math.sqrt(dx * dx + dy * dy)
		if dl < 1 then dx, dy, dl = 1, 0, 1 end
		local nx, ny = dx / dl, dy / dl
		local sx, sy, ex, ey = x, y, x + nx * 400, y + ny * 400
		if ab_nm:find("wall_of_replica", 1, true) then
			ex, ey = x - ny * 450, y + nx * 450
		elseif ab_nm:find("aether_remnant", 1, true) then
			sx, sy, ex, ey = x - nx * 130, y - ny * 130, x + nx * 350, y + ny * 350
		elseif ab_nm:find("gale_force", 1, true) then
			ex, ey = x + nx * 500, y + ny * 500
		end
		return fight.cast_vector(ability, sx, sy, ex, ey, ctx)
	end
	return false
end

local AUTO_ITEM_SKIP = {
	item_tpscroll = true, item_travel_boots = true, item_travel_boots_2 = true,
	item_power_treads = true, item_vambrace = true, item_dc_vambrace = true,
	item_quelling_blade = true, item_bfury = true, item_branches = true, item_ironwood_tree = true, item_dc_ironwood_tree = true,
	item_ward_observer = true, item_ward_sentry = true, item_ward_dispenser = true,
	item_smoke_of_deceit = true, item_dust = true, item_gem = true, item_rapier = true, item_aegis = true,
	item_tango = true, item_tango_single = true, item_shadow_amulet = true, item_radiance = true,
	item_force_staff = true, item_hurricane_pike = true, item_sphere = true,
	item_moon_shard = true, item_ultimate_scepter = true, item_ultimate_scepter_roshan = true, item_aghanims_shard = true, item_aghanims_shard_roshan = true,
	item_courier = true, item_flying_courier = true, item_tome_of_knowledge = true,
	item_helm_of_the_dominator = true, item_helm_of_the_overlord = true,
	item_ofrenda_shovel = true, item_ofrenda_pledge = true, item_dc_unknown_antique = true,
	item_dark_carnival_souvenir_activator = true,
}

local function item_charges(item)
	local ok, v = pcall(Entity.GetField, item, "m_iCurrentCharges")
	if ok and type(v) == "number" then return v end
	return 0
end

local function item_cd_len(item)
	if Ability.GetCooldownLength then
		local ok, v = pcall(Ability.GetCooldownLength, item)
		if ok and type(v) == "number" and v > 0 then return v end
	end
	return Ability.GetLevelSpecialValueFor(item, "AbilityCooldown", 1) or 0
end

local function item_is_active(item)
	if not item then return false end
	if Ability.IsPassive and Ability.IsPassive(item) then return false end
	if Ability.IsHidden and Ability.IsHidden(item) then return false end
	if Ability.IsActivated and not Ability.IsActivated(item) then return false end
	local beh = Ability.GetBehavior(item, true) or 0
	if has(beh, B_PASSIVE) or has(beh, B_HIDDEN) then return false end
	return true, beh
end

function fight.item_spec(item)
	if not item then return nil end
	local name = Ability.GetName(item)
	if not name or name == "" then return nil end
	local spec = fight.ITEMS[name]
	if spec then return spec, name end
	local idx = Entity.GetIndex(item)
	local now_c = os.clock()
	local ic = fight._ispec
	if ic then
		local hit = ic[idx]
		if hit and hit.name == name and now_c < hit.until_t then
			return hit.spec or nil, name
		end
	else
		ic = {}
		fight._ispec = ic
	end
	if AUTO_ITEM_SKIP[name] or name:find("^item_recipe_") or name:find("^item_dark_carnival_affix_")
		or name:find("^item_dark_carnival_relic_") or name:find("_tome$") then
		ic[idx] = {name = name, until_t = now_c + 2.0, spec = false}
		return nil, name
	end
	local active, beh = item_is_active(item)
	if not active or has(beh, B_TOGGLE) then
		ic[idx] = {name = name, until_t = now_c + 0.5, spec = false}
		return nil, name
	end
	if item_cd_len(item) < 3 then
		ic[idx] = {name = name, until_t = now_c + 0.5, spec = false}
		return nil, name
	end
	local res = false
	if has(beh, B_NO_TARGET) then
		res = {role = "buff", when = "danger", auto = true}
	elseif has(beh, B_POINT) and has(beh, B_AOE) then
		res = {role = "ground", when = "big", auto = true}
	end
	ic[idx] = {name = name, until_t = now_c + 0.5, spec = res}
	return res or nil, name
end

fight.ITEM_ACTIVE_ALIAS = {
	item_boots_of_bearing = {"modifier_item_boots_of_bearing_active", "modifier_item_ancient_janggo_active", "modifier_item_dc_boots_of_bearing_active"},
	item_bloodstone = {"modifier_item_bloodstone_active", "modifier_item_bloodstone_bloodpact"},
	item_pipe = {"modifier_item_pipe_barrier"},
	item_crimson_guard = {"modifier_item_crimson_guard_extra"},
	item_dc_vermillion_robe = {"modifier_item_dc_vermillion_robe_active", "modifier_item_dc_vermillion_robe_extra"},
	item_dc_arcanists_armor = {"modifier_item_dc_arcanists_armor_barrier"},
	item_satanic = {"modifier_item_satanic_unholy"},
	item_black_king_bar = {"modifier_black_king_bar_immune"},
	item_ghost = {"modifier_ghost_state"},
	item_mask_of_madness = {"modifier_item_mask_of_madness_berserk"},
	item_mjollnir = {"modifier_item_mjollnir_static", "modifier_item_mjollnir_static_charge"},
	item_slippers_of_the_abyss = {"modifier_item_slippers_of_the_abyss_berserk", "modifier_item_slippers_of_the_abyss_sprint"},
	item_blade_mail = {"modifier_item_blade_mail_reflect"},
	item_lotus_orb = {"modifier_item_lotus_orb_active"},
	item_glimmer_cape = {"modifier_item_glimmer_cape_fade"},
}
fight.ITEM_ACTIVE_ALIAS.item_dc_boots_of_bearing = fight.ITEM_ACTIVE_ALIAS.item_boots_of_bearing
fight.ITEM_ACTIVE_ALIAS.item_ancient_janggo = fight.ITEM_ACTIVE_ALIAS.item_boots_of_bearing
fight.ITEM_ACTIVE_ALIAS.item_dc_mjollnir = fight.ITEM_ACTIVE_ALIAS.item_mjollnir
fight.ITEM_ACTIVE_ALIAS.item_dc_slippers_of_the_abyss = fight.ITEM_ACTIVE_ALIAS.item_slippers_of_the_abyss

function fight.item_buff_active(owner, item)
	local name = item and Ability.GetName(item)
	if not owner or type(name) ~= "string" or not name:find("^item_") then return false end
	local spec = fight.ITEMS[name]
	if spec and spec.skip_mod and NPC.HasModifier(owner, spec.skip_mod) then return true end
	local aliases = fight.ITEM_ACTIVE_ALIAS[name]
	if spec and spec.role ~= "self" and spec.role ~= "buff" and spec.role ~= "heal" and not aliases then return false end
	if NPC.HasModifier(owner, "modifier_" .. name .. "_active") then return true end
	if aliases then
		for i = 1, #aliases do
			if NPC.HasModifier(owner, aliases[i]) then return true end
		end
	end
	if not (NPC.GetModifiers and Modifier and Modifier.GetAbility and Modifier.GetDuration) then return false end
	local now = GameRules.GetGameTime()
	local buf = fight._ibuf
	if not buf or buf.t ~= now then
		buf = {t = now}
		fight._ibuf = buf
	end
	local oid = Entity.GetIndex(owner)
	local snap = buf[oid]
	if not snap then
		snap = {ids = {}}
		buf[oid] = snap
		for _, mod in ipairs(NPC.GetModifiers(owner) or {}) do
			local ok, duration = pcall(Modifier.GetDuration, mod)
			if ok and type(duration) == "number" and duration > 0 then
				local mn = Modifier.GetName(mod) or ""
				if not (mn:find("cooldown", 1, true) or mn:find("_aura", 1, true) or mn:find("_debuff", 1, true)) then
					local valid, source = pcall(Modifier.GetAbility, mod)
					if valid and source then
						local named, id = pcall(Ability.GetName, source)
						if named and id then snap.ids[id] = true end
					end
				end
			end
		end
	end
	return snap.ids[name] == true
end
__require("assets.dc_shared").item_buff_active = fight.item_buff_active

function fight.need_bloodstone(hero, units)
	local hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
	if hp <= 0 or hp > 0.60 then return false end
	local x, y = origin(hero)
	local reach = hp <= 0.35 and 750 or 520
	for _, u in ipairs(units) do
		if u.visible ~= false and not (u.immune or u.attack_only) and (u.hp or 1) > 0 and dist(x, y, u.x, u.y) <= reach
			and u.npc and Entity.IsAlive(u.npc) and not NPC.HasState(u.npc, INVULNERABLE) and not NPC.HasState(u.npc, OUT_OF_GAME) then
			return true
		end
	end
	return false
end

function fight.can_berserk(hero, ctx)
	if ctx.kiting or ctx.trapped or ctx.exit_rush or ctx.dodge_only or (ctx.hp or 0) < 0.58 or NPC.IsStunned(hero)
		or NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_DISARMED)
		or NPC.HasModifier(hero, "modifier_item_mask_of_madness_berserk") then return false end
	local unit = NPC.GetUnitName(hero) or ""
	if unit:find("venomancer", 1, true) or unit:find("snapfire", 1, true) or unit:find("largo", 1, true)
		or unit:find("crystal_maiden", 1, true) then return false end
	local hx, hy = origin(hero)
	local danger = ctx.danger_fn or __require("assets.dc_shared").danger_at
	if danger and (danger(hx, hy) or 0) > 0 then return false end
	local range = (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus(hero) or 0)
	local dmg = math.max(1, attack_damage(hero))
	local pressure, viable, heavy = 0, 0, false
	for _, u in ipairs(ctx.units) do
		if u.visible ~= false and not u.attack_only and not u.prio_destroy and (u.hp or 0) > 0 then
			local dx, dy = u.x - hx, u.y - hy
			local d2 = dx * dx + dy * dy
			if d2 < 148225 then
				pressure = pressure + 1
				if pressure >= 5 or (pressure >= 3 and ctx.hp < 0.76) then return false end
			end
			local reach = range + math.min(70, u.hull or 0)
			if d2 <= reach * reach and u.npc and Entity.IsAlive(u.npc) then
				viable = viable + 1
				if u.hp / dmg >= 3 then heavy = true end
			end
		end
	end
	if not heavy and viable < 2 then return false end
	if unit:find("spirit_breaker", 1, true) then
		if NPC.HasModifier(hero, "modifier_spirit_breaker_charge_of_darkness")
			or NPC.HasModifier(hero, "modifier_spirit_breaker_charge_of_darkness_dc") then return false end
		for _, key in ipairs({"spirit_breaker_bulldoze", "spirit_breaker_nether_strike"}) do
			local ab = NPC.GetAbility(hero, key .. "_dc") or NPC.GetAbility(hero, key)
			if ab and Ability.GetLevel(ab) > 0 and (Ability.GetCooldown(ab) or 0) < 5.9
				and (NPC.GetMana(hero) or 0) >= (Ability.GetManaCost(ab) or 0) then return false end
		end
	end
	return true
end

function fight.safe_moving_item(item, name, spec, beh)
	if not has(beh, B_NO_TARGET) or has(beh, B_UNIT) or has(beh, B_POINT) or has(beh, 128) then return false end
	if not has(beh, 2048) and (Ability.GetCastPoint and Ability.GetCastPoint(item) or 0) > 0 then return false end
	if spec.role == "heal" or spec.when == "sprint" or spec.role == "aoe" then return true end
	if name == "item_mask_of_madness" or name == "item_dc_mask_of_madness" or name == "item_satanic" or name == "item_dc_satanic"
		or name == "item_mjollnir" or name == "item_dc_mjollnir"
		or name == "item_flicker" or name == "item_dc_explosive_spring" then return false end
	if spec.role ~= "buff" then return false end
	return spec.when == "team_hurt" or spec.when == "hurt" or spec.when == "bloodstone"
		or spec.when == "chase" or spec.when == "danger" or spec.when == "close_danger"
end

local function gate(spec, ctx, target, item)
	if spec.skip_mod and NPC.HasModifier(ctx.hero, spec.skip_mod) then return false end
	local drain_nm = item and Ability.GetName(item)
	if (drain_nm == "item_satanic" or drain_nm == "item_dc_satanic" or drain_nm == "item_mask_of_madness" or drain_nm == "item_dc_mask_of_madness")
		and not fight.can_drain(ctx.hero, ctx.units) then return false end
	if spec.min_cd and item and item_cd_len(item) < spec.min_cd then return false end
	local ch = spec.charges and item and item_charges(item) or nil
	local when = spec.when
	if when == "bloodstone" then return fight.need_bloodstone(ctx.hero, ctx.units) end
	if when == "necronomicon" then
		local hx, hy = origin(ctx.hero)
		local count = 0
		for _, u in ipairs(ctx.units) do
			local d = dist(hx, hy, u.x, u.y)
			if u.visible ~= false and not u.attack_only and not u.prio_destroy and d <= 1050 then
				if u.big or u.hero or (ctx.hp < 0.55 and d <= 550) then return true end
				count = count + 1
				if count >= 2 then return true end
			end
		end
		return false
	end
	if when == "always" then return true end
	if when == "wand" then
		if not ch or ch <= 0 then return false end
		if ctx.hp < 0.38 and ch >= 2 then return true end
		return ch >= spec.charges and (ctx.hp < 0.70 or ctx.mana < 0.38)
	end
	if ch ~= nil and ch < spec.charges then return false end
	if when == "big" then return ctx.big end
	if when == "danger" then
		if ctx.big or ctx.hp < 0.78 then return true end
		local ahp = ally_stats(ctx)
		if ahp < 0.74 then return true end
		local hx, hy = origin(ctx.hero)
		local cnt = 0
		for _, u in ipairs(ctx.units) do
			if dist(hx, hy, u.x, u.y) <= 880 then
				cnt = cnt + 1
				if cnt >= 2 then return true end
			end
		end
		return false
	end
	if when == "close_danger" then
		local hx, hy = origin(ctx.hero)
		local cnt = 0
		for _, u in ipairs(ctx.units) do
			local ud = dist(hx, hy, u.x, u.y)
			if ud <= 560 then
				if u.big or u.hero or ctx.hp < 0.78 then return true end
				cnt = cnt + 1
				if cnt >= 2 then return true end
			end
		end
		return false
	end
	if when == "sustain_hp" then
		if ctx.hp < ((#ctx.units > 0) and 0.85 or 0.80) then return true end
		local ahp = ally_stats(ctx)
		return ahp < 0.72
	end
	if when == "team_hurt" then
		if ctx.hp < 0.72 then return true end
		local ahp = ally_stats(ctx)
		return ahp < 0.68
	end
	if when == "team_mana" then
		if ctx.mana < 0.62 then return true end
		local _, amp = ally_stats(ctx)
		return amp < 0.50
	end
	if when == "soul_mana" then
		return ctx.mana < 0.52 and ctx.hp > 0.38
	end
	if when == "hurt" then return ctx.hp < 0.62 end
	if when == "low_hp" then return ctx.hp < 0.36 end
	if when == "ooc_hurt" then return ctx.hp < 0.60 and #ctx.units == 0 end
	if when == "ooc_mana" then return ctx.mana < 0.48 and #ctx.units == 0 end
	if when == "mana" then return ctx.mana < 0.48 end
	if when == "hero" then return target ~= nil and target.hero end
	if when == "chase" then
		local hx, hy = origin(ctx.hero)
		return target ~= nil and dist(hx, hy, target.x, target.y) > fighting_range(ctx)
	end
	return true
end

local function cast_friendly_item(item, beh, ctx, prefer_ally)
	local hero = ctx.hero
	if has(beh, B_NO_TARGET) then
		if fight.item_buff_active(hero, item) then return false end
		Ability.CastNoTarget(item, false, ctx.push == true, true, ctx.tag)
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
		if fight.item_buff_active(tgt, item) then return false end
		Ability.CastTarget(item, tgt, false, ctx.push == true, true, ctx.tag)
		mark(item)
		return true
	elseif has(beh, B_POINT) then
		local hx, hy = origin(hero)
		return cast_point(item, hx, hy, ctx)
	end
	return false
end


largo_mem = {
	next_beat = 0, on = false, leave_at = nil, last_seen = 0,
	toggled_on_at = 0, last_toggle = 0, song_since = nil,
	ult_mode = nil, pending_toggle = nil,
	beat_t0 = nil, last_beat_idx = 0, last_prev_tick = 0, last_strum_at = 0, last_hit_fx_t = 0, using_pt = false,
	phase_off = -0.05, phase_locked = false, phase_seq_idx = 1,
	phase_seq = {-0.05, 0.00, -0.10, 0.05, -0.15, 0.11, -0.20, 0.18, 0.30, 0.44, 0.58, 0.72},
	last_groovin_stacks = 0, last_groovin_die = 0, check_hit_at = 0, miss_streak = 0,
}

local function largo_kit(hero)
	local tc = os.clock()
	local kc = largo_mem._kit
	if kc and kc.h == hero and tc < kc.t then
		return kc[1], kc[2], kc[3], kc[4], kc[5], kc[6], kc[7]
	end
	local ult, blitz, hustle, elixir, frog, lick, croak
	for i = 0, 25 do
		local ab = NPC.GetAbilityByIndex(hero, i)
		if ab then
			local n = (Ability.GetName(ab) or ""):lower()
			if n ~= "" and not n:find("^special_bonus") then
				if not ult and (n:find("amphibian", 1, true) or n:find("rhapsody", 1, true)) then
					ult = ab
				elseif not blitz and (n:find("bullbelly", 1, true) or n:find("blitz", 1, true) or n:find("fight_song", 1, true) or (n:find("largo", 1, true) and n:find("song_1", 1, true))) then
					blitz = ab
				elseif not hustle and (n:find("hotfeet", 1, true) or n:find("hustle", 1, true) or n:find("speed_song", 1, true) or n:find("double_time", 1, true) or (n:find("largo", 1, true) and n:find("song_2", 1, true))) then
					hustle = ab
				elseif not elixir and (n:find("island", 1, true) or n:find("elixir", 1, true) or n:find("good_vibrations", 1, true) or n:find("vibrat", 1, true) or n:find("healing_song", 1, true) or n:find("heal_song", 1, true) or (n:find("largo", 1, true) and n:find("song_3", 1, true))) then
					elixir = ab
				elseif not frog and n:find("frogstomp", 1, true) then
					frog = ab
				elseif not lick and (n:find("catchy_lick", 1, true) or (n:find("largo", 1, true) and n:find("lick", 1, true))) then
					lick = ab
				elseif not croak and (n:find("croak_of_genius", 1, true) or (n:find("largo", 1, true) and n:find("croak", 1, true))) then
					croak = ab
				end
			end
		end
	end
	if not blitz or not hustle or not elixir then
		local q, w, e = NPC.GetAbilityByIndex(hero, 0), NPC.GetAbilityByIndex(hero, 1), NPC.GetAbilityByIndex(hero, 2)
		local function is_song_slot(ab)
			if not ab or Ability.IsHidden(ab) then return false end
			local n = (Ability.GetName(ab) or ""):lower()
			return n:find("song", 1, true) ~= nil or (n:find("largo", 1, true) ~= nil
				and not n:find("frogstomp", 1, true) and not n:find("lick", 1, true)
				and not n:find("croak", 1, true) and not n:find("amphibian", 1, true) and not n:find("rhapsody", 1, true))
		end
		if not blitz and is_song_slot(q) then blitz = q end
		if not hustle and is_song_slot(w) then hustle = w end
		if not elixir and is_song_slot(e) then elixir = e end
	end
	if ult and not blitz and not hustle and not elixir and not largo_mem.diag and Log and Log.Write then
		largo_mem.diag = true
		for i = 0, 25 do
			local ab = NPC.GetAbilityByIndex(hero, i)
			if ab then
				local n = Ability.GetName(ab) or "?"
				if n:lower():find("largo", 1, true) then Log.Write("[DC-Largo] способность: " .. n) end
			end
		end
	end
	largo_mem._kit = {ult, blitz, hustle, elixir, frog, lick, croak, h = hero, t = tc + 0.1}
	return ult, blitz, hustle, elixir, frog, lick, croak
end

local function largo_log(fmt, ...)
	if Log and Log.Write then Log.Write("[DC-Largo] " .. string.format(fmt, ...)) end
end

local function largo_rhapsody_mod(hero, since_t)
	local best, best_ct = nil, -1
	for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
		local mn = (Modifier.GetName(m) or ""):lower()
		if (mn:find("amphibian_rhapsody", 1, true) or mn:find("largo_rhapsody", 1, true))
			and not mn:find("cooldown", 1, true) and not mn:find("groovin", 1, true)
			and not mn:find("passive", 1, true)
			and not mn:find("intrinsic", 1, true) and not mn:find("aura", 1, true) then
			local ct = Modifier.GetCreationTime(m) or 0
			if (not since_t or since_t <= 0 or ct >= since_t - 2.0) and ct > best_ct then
				best, best_ct = m, ct
			end
		end
	end
	return best
end

local function largo_groovin_state(hero)
	local stacks, die, applied = 0, 0, 0
	for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
		local mn = (Modifier.GetName(m) or ""):lower()
		if mn:find("groovin", 1, true) or mn:find("fight_song", 1, true) or mn:find("bullbelly", 1, true)
			or mn:find("healing_song", 1, true) or mn:find("island_elixir", 1, true)
			or mn:find("good_vibrations", 1, true) or mn:find("vibrat", 1, true)
			or mn:find("double_time", 1, true) or mn:find("hotfeet", 1, true) then
			local sc = Modifier.GetStackCount(m) or 0
			local dt = Modifier.GetDieTime(m) or 0
			local ap = (Modifier.GetLastAppliedTime and Modifier.GetLastAppliedTime(m)) or 0
			if sc > stacks then stacks = sc end
			if dt > die then die = dt end
			if ap > applied then applied = ap end
		end
	end
	return stacks, die, applied
end

local function largo_is_singing(hero, ult, blitz, hustle, elixir, t, frog, lick, croak)
	if (blitz and not Ability.IsHidden(blitz)) or (hustle and not Ability.IsHidden(hustle)) or (elixir and not Ability.IsHidden(elixir)) then
		return true
	end
	if ult then
		local ok_ts, tv = pcall(Ability.GetToggleState, ult)
		if ok_ts and tv == true then return true end
	end
	if (frog and not Ability.IsHidden(frog)) or (lick and not Ability.IsHidden(lick)) or (croak and not Ability.IsHidden(croak)) then
		return false
	end
	if largo_mem.toggled_on_at and (t - largo_mem.toggled_on_at) < 0.35 then
		return true
	end
	return false
end

local function largo_beat_interval(hero, ult, rmod)
	if rmod and Modifier.GetThinkInterval then
		local ok_ti, ti = pcall(Modifier.GetThinkInterval, rmod)
		if ok_ti and type(ti) == "number" and ti >= 0.45 and ti <= 2.0 then
			return ti
		end
	end
	if ult then
		local lvl = Ability.GetLevel(ult)
		if lvl and lvl > 0 then
			for _, k in ipairs({"rhythm_interval", "beat_interval", "song_interval", "beat_period", "rhythm_period", "interval", "tempo"}) do
				local ok, v = pcall(Ability.GetLevelSpecialValueFor, ult, k)
				if ok and type(v) == "number" and v >= 0.45 and v <= 2.0 then
					return v
				end
			end
		end
	end
	return 1.00
end

local function largo_switch_ult(hero, ult, push, tag, want_on, t)
	local target_ab = ult
	if not want_on then
		for i = 0, 25 do
			local ab = NPC.GetAbilityByIndex(hero, i)
			if ab and ab ~= ult and not Ability.IsHidden(ab) and Ability.IsActivated(ab) then
				local n = (Ability.GetName(ab) or ""):lower()
				if (n:find("rhapsody", 1, true) or n:find("amphibian", 1, true))
					and (n:find("end", 1, true) or n:find("stop", 1, true) or n:find("cancel", 1, true) or n:find("off", 1, true)) then
					target_ab = ab
					break
				end
			end
		end
	end
	local uflags = Ability.GetBehavior(target_ab, false) or Ability.GetBehavior(target_ab, true) or 0
	if not largo_mem.ult_mode then
		largo_mem.ult_mode = has(uflags, B_TOGGLE) and "toggle" or "cast"
	end
	local mode = (target_ab ~= ult) and "cast" or largo_mem.ult_mode
	local ok_c, err_c
	if mode == "toggle" then
		ok_c, err_c = pcall(Ability.Toggle, target_ab, false, false, true, tag)
	else
		ok_c, err_c = pcall(Ability.CastNoTarget, target_ab, false, false, true, tag)
	end
	if not ok_c then
		largo_log("ошибка переключения ульта (%s): %s", mode, tostring(err_c))
	end
	mark(target_ab)
	largo_mem.last_toggle = t
	local sh = __require("assets.dc_shared") or {}
	largo_mem.pending_toggle = {want = want_on, at = t, mode = mode, uflags = uflags, name = Ability.GetName(target_ab) or "?",
		clean = not (NPC.IsStunned(hero) or NPC.HasState(hero, SILENCED) or NPC.HasState(hero, HEXED) or t < (sh.dodge_until or 0) or t < (sh.cog_until or 0))}
	if want_on then largo_mem.last_on_mode, largo_mem.last_on_at = mode, t end
end

local function largo_note_ready(hero, s)
	if not s or Ability.IsHidden(s) then return false end
	local idx = Entity.GetIndex(s)
	local last = sent[idx]
	if last then
		local dt = GameRules.GetGameTime() - last
		if dt < 0 then sent[idx] = nil elseif dt < 0.22 then return false end
	end
	local mana = NPC.GetMana(hero) or 0
	if Ability.IsCastable(s, mana) then return true end
	if Ability.IsActivated(s) and (Ability.GetCooldown(s) or 0) <= 0.05 and mana >= (Ability.GetManaCost(s) or 0) then
		return true
	end
	return false
end

local function largo_has_buff(hero, pats)
	for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
		local mn = (Modifier.GetName(m) or ""):lower()
		for _, p in ipairs(pats) do
			if mn:find(p, 1, true) then return true end
		end
	end
	return false
end

function fight.largo_on_particle(data)
	if not data or not data.name then return end
	local nm = data.name:lower()
	if not (nm:find("largo", 1, true) or nm:find("rhapsody", 1, true)) then return end
	local hero = Heroes.GetLocal()
	if not hero or not Entity.IsAlive(hero) then return end
	if data.entity and data.entity ~= hero and data.entityForModifiers and data.entityForModifiers ~= hero then return end
	if largo_mem.on then
		local t = GameRules.GetGameTime()
		if nm:find("aoe", 1, true) or nm:find("buff_caster", 1, true) or nm:find("fightsong", 1, true)
			or nm:find("double_time", 1, true) or nm:find("good_vibrations", 1, true)
			or nm:find("vibrat", 1, true) or nm:find("heal", 1, true) or nm:find("speed", 1, true) then
			largo_mem.last_hit_fx_t = t
		end
		if nm:find("beat", 1, true) or nm:find("rhythm", 1, true) or nm:find("pulse", 1, true) or nm:find("tempo", 1, true) or nm:find("ring", 1, true) then
			if largo_mem.last_beat_fx and (t - largo_mem.last_beat_fx) >= 0.45 and (t - largo_mem.last_beat_fx) <= 2.0 then
				largo_mem.fx_beat_interval = t - largo_mem.last_beat_fx
			end
			largo_mem.last_beat_fx = t
		end
		largo_mem.fx_seen = largo_mem.fx_seen or {}
		if not largo_mem.fx_seen[nm] and (largo_mem.fx_seen_n or 0) < 4 then
			largo_mem.fx_seen[nm] = true
			largo_mem.fx_seen_n = (largo_mem.fx_seen_n or 0) + 1
			largo_log("fx: %s (dt=%.2f)", nm, t - (largo_mem.beat_t0 or t))
		end
	end
end

function largo_mem.heal_need(hero, elixir)
	local heal_r = 780
	if elixir and Ability.GetSpecialValueFor then
		for _, k in ipairs({"radius", "aoe_radius", "song_radius", "aura_radius"}) do
			local ok_v, v = pcall(Ability.GetSpecialValueFor, elixir, k)
			if ok_v and type(v) == "number" and v >= 450 and v <= 1050 then
				heal_r = v
				break
			end
		end
	end
	local hx, hy = origin(hero)
	local near = Heroes.InRadius(Vector(hx, hy, 0), heal_r, Entity.GetTeamNum(hero), Enum.TeamType.TEAM_FRIEND, true, true)
	local min_hp = 1.0
	for _, u in ipairs(near or {}) do
		if u ~= hero and Entity.IsAlive(u) and not Entity.IsDormant(u) and not NPC.IsIllusion(u) then
			local is_td = false
			if NPC.IsTempestDouble then
				local ok_td, v_td = pcall(NPC.IsTempestDouble, u)
				is_td = ok_td and v_td == true
			end
			if not is_td and (NPC.HasModifier(u, "modifier_arc_warden_tempest_double") or NPC.HasModifier(u, "modifier_arc_warden_tempest_double_dc")) then is_td = true end
			if not is_td then
				local uhp = Entity.GetHealth(u) / math.max(1, Entity.GetMaxHealth(u))
				if uhp < min_hp then min_hp = uhp end
			end
		end
	end
	return min_hp
end

local function largo_strum_on_beat(hero, ult, blitz, hustle, elixir, ctx, t)
	if NPC.IsStunned(hero) or NPC.HasState(hero, SILENCED) or NPC.HasState(hero, HEXED) then return false end
	local rmod = largo_rhapsody_mod(hero, largo_mem.song_since or t)
	local beat = largo_mem.fx_beat_interval or largo_beat_interval(hero, ult, rmod)

	if largo_mem.check_hit_at and largo_mem.check_hit_at > 0 and t >= largo_mem.check_hit_at then
		largo_mem.check_hit_at = 0
		local st_now, die_now, app_now = largo_groovin_state(hero)
		local prev_st = largo_mem.last_groovin_stacks or 0
		local prev_die = largo_mem.last_groovin_die or 0
		local prev_app = largo_mem.last_groovin_app or 0
		local lost_stack = prev_st > 0 and st_now < prev_st
		local fx_hit = (largo_mem.last_hit_fx_t or 0) >= (largo_mem.last_strum_at or 0) - 0.02
		local hit = (st_now > prev_st)
			or fx_hit
			or (die_now > prev_die + 0.10)
			or (app_now > prev_app + 0.10)
			or (not lost_stack and prev_st >= 3 and st_now >= prev_st)
		if (largo_mem.strum_logs or 0) < 8 then
			largo_mem.strum_logs = (largo_mem.strum_logs or 0) + 1
			largo_log("нота %s #%d -> %s (st=%d->%d die=%.2f->%.2f fx=%s off=%.2f)",
				tostring(largo_mem.last_note_name or "?"), largo_mem.last_beat_idx or 0,
				hit and "HIT" or "MISS", prev_st, st_now, prev_die, die_now, tostring(fx_hit), largo_mem.phase_off or 0)
		end
		if hit then
			largo_mem.phase_locked = true
			largo_mem.miss_streak = 0
		else
			largo_mem.miss_streak = (largo_mem.miss_streak or 0) + 1
			local real_miss = lost_stack or (st_now == 0)
			if (not largo_mem.phase_locked and largo_mem.miss_streak >= 1)
				or (real_miss and largo_mem.miss_streak >= 2) then
				largo_mem.miss_streak = 0
				largo_mem.phase_locked = false
				local seq = largo_mem.phase_seq
				largo_mem.phase_seq_idx = ((largo_mem.phase_seq_idx or 1) % #seq) + 1
				largo_mem.phase_off = seq[largo_mem.phase_seq_idx]
				largo_mem.last_beat_idx = math.max(0, math.floor(((t - (largo_mem.beat_t0 or t) - largo_mem.phase_off) - 0.12) / beat))
			end
		end
	end

	local server_pt = 0
	if rmod and Modifier.GetPreviousTick and Modifier.GetThinkInterval then
		local ok_ti, ti = pcall(Modifier.GetThinkInterval, rmod)
		if ok_ti and type(ti) == "number" and ti >= 0.45 and ti <= 2.0 then
			local ok_pt, pt = pcall(Modifier.GetPreviousTick, rmod)
			if ok_pt and type(pt) == "number" and pt > 0 and (t - pt) >= -0.05 and (t - pt) <= beat * 1.5 then
				server_pt = pt
			end
		end
	end
	local fallback_t0 = (rmod and Modifier.GetCreationTime(rmod))
		or largo_mem.beat_t0
		or ((largo_mem.song_since and largo_mem.song_since > 0) and largo_mem.song_since or nil)
		or t
	local t0 = largo_mem.using_pt and (largo_mem.beat_t0 or fallback_t0) or fallback_t0
	if server_pt > 0 and math.abs(server_pt - (largo_mem.last_prev_tick or 0)) > 0.25 then
		local cur_t0 = largo_mem.beat_t0 or fallback_t0
		local k = math.max(0, math.floor((server_pt - cur_t0) / beat + 0.5))
		t0 = server_pt - k * beat
		largo_mem.last_prev_tick = server_pt
		largo_mem.using_pt = true
	end
	local off = largo_mem.phase_off or -0.05
	if not largo_mem.beat_t0 or math.abs(t0 - largo_mem.beat_t0) > 0.02 then
		largo_mem.beat_t0 = t0
		largo_mem.last_beat_idx = math.max(0, math.floor((t - t0 - off - 0.14) / beat))
	end
	local elapsed = t - largo_mem.beat_t0 - off
	if elapsed < beat * 0.72 then return false end
	local beat_idx = math.floor((elapsed + 0.05) / beat)
	if beat_idx < 1 or beat_idx <= (largo_mem.last_beat_idx or 0) then return false end
	local beat_t = largo_mem.beat_t0 + off + beat_idx * beat
	if t < beat_t - 0.015 then return false end
	if t > beat_t + 0.22 then
		largo_mem.last_beat_idx = beat_idx
		return false
	end

	local min_hp = math.min(ctx.hp or 1, largo_mem.heal_need(hero, elixir))
	local hx, hy = origin(hero)
	local close_press = largo_mem.last_close_press == true
	if ctx.units and #ctx.units > 0 then
		close_press = false
		for _, u in ipairs(ctx.units) do
			if dist(hx, hy, u.x, u.y) <= 360 then close_press = true; break end
		end
	end
	local want_kite = ctx.kiting == true or largo_mem.last_kiting == true
	local need_speed_buff = hustle ~= nil and not largo_has_buff(hero, {"hotfeet", "hustle", "speed_song", "double_time"})
	local last_kind = largo_mem.last_song_kind
	local hstreak = largo_mem.heal_streak or 0
	local pref
	if min_hp < 0.46 then
		if hstreak >= 3 and min_hp >= 0.30 then
			pref = (want_kite or close_press) and {hustle, blitz, elixir} or {blitz, hustle, elixir}
		else
			pref = {elixir, hustle, blitz}
		end
	elseif min_hp < 0.72 then
		if last_kind == "elixir" then
			pref = (want_kite or close_press or need_speed_buff) and {hustle, blitz, elixir} or {blitz, hustle, elixir}
		else
			pref = {elixir, blitz, hustle}
		end
	elseif want_kite or (ctx.hp < 0.66 and close_press) or (need_speed_buff and (beat_idx % 3 == 2)) then
		pref = {hustle, blitz, elixir}
	else
		pref = {blitz, hustle, elixir}
	end
	local note = nil
	for i = 1, 3 do
		local s = pref[i]
		if largo_note_ready(hero, s) then note = s; break end
	end
	if not note then
		return false
	end

	largo_mem.last_groovin_stacks, largo_mem.last_groovin_die, largo_mem.last_groovin_app = largo_groovin_state(hero)
	largo_mem.last_note_name = Ability.GetName(note) or "?"
	largo_mem.last_song_kind = (note == elixir and "elixir") or (note == hustle and "hustle") or "blitz"
	largo_mem.heal_streak = (note == elixir) and (hstreak + 1) or 0
	local function cast_song_ab(ab)
		local flags = Ability.GetBehavior(ab, false) or Ability.GetBehavior(ab, true) or 0
		if has(flags, B_NO_TARGET) then
			Ability.CastNoTarget(ab, false, false, true, ctx.tag)
		elseif has(flags, B_POINT) then
			Ability.CastPosition(ab, Vector(hx, hy, Entity.GetAbsOrigin(hero).z), false, false, true, ctx.tag)
		elseif has(flags, B_UNIT) then
			Ability.CastTarget(ab, hero, false, false, true, ctx.tag)
		else
			Ability.CastNoTarget(ab, false, false, true, ctx.tag)
		end
		mark(ab)
	end
	cast_song_ab(note)
	local has_scepter = (NPC.HasScepter and NPC.HasScepter(hero))
		or NPC.HasModifier(hero, "modifier_item_ultimate_scepter_consumed")
	if has_scepter then
		for i = 1, 3 do
			local s2 = pref[i]
			if s2 and s2 ~= note and largo_note_ready(hero, s2) then
				cast_song_ab(s2)
				break
			end
		end
	end
	largo_mem.last_beat_idx = beat_idx
	largo_mem.last_strum_at = t
	largo_mem.check_hit_at = t + math.min(0.38, beat * 0.45)
	return true
end

local function largo_song_visible(ult, blitz, hustle, elixir)
	local singing = ((blitz and not Ability.IsHidden(blitz)) or (hustle and not Ability.IsHidden(hustle)) or (elixir and not Ability.IsHidden(elixir))) == true
	if not singing and ult then
		local ok_ts, tv = pcall(Ability.GetToggleState, ult)
		if ok_ts and tv == true then singing = true end
	end
	return singing
end

local function largo_song_begin(hero, t)
	largo_mem.song_since = t
	local rmod = largo_rhapsody_mod(hero, t)
	largo_mem.beat_t0 = (rmod and Modifier.GetCreationTime(rmod)) or t
	largo_mem.last_beat_idx = 0
	largo_mem.last_prev_tick = 0
	largo_mem.using_pt = false
	largo_mem.check_hit_at = 0
	largo_mem.miss_streak = 0
end

function fight.largo_step(hero, ctx)
	local ult, blitz, hustle, elixir, frog, lick, croak = largo_kit(hero)
	if not ult and not frog and not lick and not croak then return nil end
	local t = GameRules.GetGameTime()
	if (largo_mem.last_seen or 0) > t + 30 then
		largo_mem.next_beat, largo_mem.on, largo_mem.leave_at, largo_mem.diag = 0, false, nil, false
		largo_mem.toggled_on_at, largo_mem.last_toggle, largo_mem.song_since = 0, 0, nil
		largo_mem.ult_mode, largo_mem.pending_toggle, largo_mem.ult_mode_ok, largo_mem.toggle_fail, largo_mem.last_on_at = nil, nil, false, 0, nil
		largo_mem.beat_t0, largo_mem.last_beat_idx, largo_mem.last_prev_tick, largo_mem.last_strum_at, largo_mem.using_pt = nil, 0, 0, 0, false
		largo_mem.phase_off, largo_mem.phase_locked, largo_mem.phase_seq_idx = -0.05, false, 1
		largo_mem.check_hit_at, largo_mem.miss_streak = 0, 0
	end
	largo_mem.last_seen = t

	local in_song = largo_is_singing(hero, ult, blitz, hustle, elixir, t, frog, lick, croak)
	if largo_mem.pending_toggle and (t - largo_mem.pending_toggle.at) >= 0.45 then
		if in_song ~= largo_mem.pending_toggle.want and largo_mem.pending_toggle.clean then
			largo_mem.toggle_fail = (largo_mem.toggle_fail or 0) + 1
		elseif in_song == largo_mem.pending_toggle.want then
			largo_mem.toggle_fail = 0
			if in_song and largo_mem.pending_toggle.mode == largo_mem.ult_mode then largo_mem.ult_mode_ok = true end
		end
		if in_song ~= largo_mem.pending_toggle.want and not largo_mem.ult_mode_ok and (largo_mem.toggle_fail or 0) >= 2 then
			largo_mem.toggle_fail = 0
			largo_mem.ult_mode = (largo_mem.pending_toggle.mode == "toggle") and "cast" or "toggle"
			local ok_ts, tv = pcall(Ability.GetToggleState, ult)
			largo_log("переключили режим ульта -> %s (ab=%s fl=%s ts=%s want=%s in=%s)",
				largo_mem.ult_mode, tostring(largo_mem.pending_toggle.name),
				tostring(largo_mem.pending_toggle.uflags), tostring(ok_ts and tv or "?"),
				tostring(largo_mem.pending_toggle.want), tostring(in_song))
		end
		largo_mem.pending_toggle = nil
	end
	local server_singing = largo_song_visible(ult, blitz, hustle, elixir)
	if server_singing and not largo_mem.on then
		if largo_mem.last_on_at and t - largo_mem.last_on_at >= 0 and t - largo_mem.last_on_at < 1.5 then
			largo_mem.ult_mode, largo_mem.ult_mode_ok, largo_mem.toggle_fail = largo_mem.last_on_mode or largo_mem.ult_mode, true, 0
		end
		largo_song_begin(hero, t)
	elseif not in_song then
		largo_mem.song_since = nil
		largo_mem.leave_at = nil
		largo_mem.beat_t0 = nil
		largo_mem.last_beat_idx = 0
		largo_mem.last_prev_tick = 0
		largo_mem.using_pt = false
		largo_mem.check_hit_at = 0
		largo_mem.miss_streak = 0
	end
	largo_mem.on = server_singing

	local bossish, heavy = false, 0
	local hx, hy = origin(hero)
	local close_p = false
	for _, u in ipairs(ctx.units) do
		if u.big or u.hero then
			bossish = true
		elseif (u.hits_to_kill or 99) > 1.4 then
			heavy = heavy + 1
		end
		if dist(hx, hy, u.x, u.y) <= 360 then close_p = true end
	end
	largo_mem.last_kiting = ctx.kiting == true
	largo_mem.last_close_press = close_p
	largo_mem.in_fight_until = (#ctx.units > 0) and (t + 2.0) or largo_mem.in_fight_until
	local ahp = largo_mem.heal_need(hero, elixir)
	local hurt_team = ctx.hp < 0.72 or ahp < 0.72
	local urgent_heal = ctx.hp < 0.48 or ahp < 0.48
	local has_songs = (blitz or hustle or elixir) ~= nil
	local silenced = NPC.HasState(hero, SILENCED)
	local cr_bonus = NPC.GetCastRangeBonus(hero) or 0
	local TEAM_FRIEND = Enum.TargetTeam.DOTA_UNIT_TARGET_TEAM_FRIENDLY

	local function spell_range(ab, fallback)
		local r = (Ability.GetCastRange(ab) or 0)
		if r <= 0 then return fallback or 900 end
		return r + cr_bonus
	end

	local function best_enemy_for(ab, fallback_r)
		local rng = spell_range(ab, fallback_r)
		local best_u, best_w = nil, -1
		for _, u in ipairs(ctx.units) do
			if not u.immune and u.visible ~= false and not (u.attack_only or u.decoy or u.prio_destroy) then
				local d = dist(hx, hy, u.x, u.y)
				if d <= rng + (u.hull or 24) + 25 then
					local w = (u.weight or 1) + (u.hero and 20 or u.big and 10 or 0) - d * 0.001
					if ctx.focus and u.npc == ctx.focus.npc then w = w + 1.5 end
					if w > best_w then best_u, best_w = u, w end
				end
			end
		end
		return best_u
	end

	local function has_croak_buff(unit)
		for _, m in ipairs(NPC.GetModifiers(unit) or {}) do
			local mn = (Modifier.GetName(m) or ""):lower()
			if mn:find("croak", 1, true) then return true end
		end
		return false
	end

	if not in_song then
		if not ctx.dodge_only and not silenced and #ctx.units > 0 and not (urgent_heal and has_songs and ult and ready(hero, ult) and ctx.mana >= 0.22 and (t - (largo_mem.last_toggle or 0)) >= 1.8) then
			if croak and ready(hero, croak) then
				local cflags = Ability.GetBehavior(croak, false) or Ability.GetBehavior(croak, true) or 0
				local cteam = Ability.GetTargetTeam(croak, false) or Ability.GetTargetTeam(croak, true) or 0
				local cp = fight.cast_delay(croak, 0.2)
				local c_enemy_only = has(cteam, TEAM_ENEMY_BIT) and not has(cteam, TEAM_FRIEND)
				if has(cflags, B_NO_TARGET) then
					Ability.CastNoTarget(croak, false, ctx.push == true, true, ctx.tag)
					mark(croak)
					return "basic", cp
				elseif has(cflags, B_UNIT) and not c_enemy_only then
					local rng = spell_range(croak, 800)
					local ally_tgt = nil
					if not has_croak_buff(hero) then
						ally_tgt = hero
					else
						local team = Entity.GetTeamNum(hero)
						local best_ad = math.huge
						for _, a in ipairs(Heroes.InRadius(Entity.GetAbsOrigin(hero), rng + 40, team, Enum.TeamType.TEAM_FRIEND, true, true) or {}) do
							if a ~= hero and Entity.IsAlive(a) and not NPC.IsIllusion(a) and not has_croak_buff(a) then
								local ax, ay = origin(a)
								local ad = dist(hx, hy, ax, ay)
								if ad < best_ad then ally_tgt, best_ad = a, ad end
							end
						end
					end
					if ally_tgt then
						Ability.CastTarget(croak, ally_tgt, false, ctx.push == true, true, ctx.tag)
						mark(croak)
						return "basic", cp
					end
				elseif has(cflags, B_UNIT) and c_enemy_only then
					local et = best_enemy_for(croak, 900)
					if et then
						Ability.CastTarget(croak, et.npc, false, ctx.push == true, true, ctx.tag)
						mark(croak)
						return "basic", cp
					end
				elseif has(cflags, B_POINT) then
					local et = best_enemy_for(croak, 900)
					if et then
						cast_point(croak, et.x, et.y, ctx)
						return "basic", cp
					end
				end
			end

			if frog and ready(hero, frog) then
				local fflags = Ability.GetBehavior(frog, false) or Ability.GetBehavior(frog, true) or 0
				local cp = fight.cast_delay(frog, 0.25)
				local radius = special(frog, RADIUS_KEYS) or 0
				if radius <= 0 then radius = 260 end
				if has(fflags, B_POINT) then
					local range = spell_range(frog, 950)
					local bx, by, score, hits = fight.best_circle(hx, hy, ctx.units, radius, range, cp, ctx.focus)
					if bx and hits >= 1 then
						cast_point(frog, bx, by, ctx)
						return "basic", cp
					end
					local ft = best_enemy_for(frog, 950)
					if ft then
						cast_point(frog, ft.x, ft.y, ctx)
						return "basic", cp
					end
				elseif has(fflags, B_NO_TARGET) then
					local near_f = 0
					for _, u in ipairs(ctx.units) do
						if not u.immune and dist(hx, hy, u.x, u.y) <= radius + (u.hull or 24) + 80 then
							near_f = near_f + 1
						end
					end
					if near_f >= 1 then
						Ability.CastNoTarget(frog, false, ctx.push == true, true, ctx.tag)
						mark(frog)
						return "basic", cp
					end
				elseif has(fflags, B_UNIT) then
					local ft = best_enemy_for(frog, 950)
					if ft then
						Ability.CastTarget(frog, ft.npc, false, ctx.push == true, true, ctx.tag)
						mark(frog)
						return "basic", cp
					end
				end
			end

			if lick and ready(hero, lick) then
				local lflags = Ability.GetBehavior(lick, false) or Ability.GetBehavior(lick, true) or 0
				local cp = fight.cast_delay(lick, 0.25)
				local lt = best_enemy_for(lick, 750)
				if lt then
					if has(lflags, B_UNIT) then
						Ability.CastTarget(lick, lt.npc, false, ctx.push == true, true, ctx.tag)
					elseif has(lflags, B_POINT) then
						cast_point(lick, lt.x, lt.y, ctx)
					else
						Ability.CastNoTarget(lick, false, ctx.push == true, true, ctx.tag)
					end
					mark(lick)
					return "basic", cp
				end
			end
		end

		local want_song = ((not ctx.dodge_only and (bossish or hurt_team or (#ctx.units >= 3 and heavy >= 2)))
			or (ctx.dodge_only and urgent_heal)) and ctx.mana >= (urgent_heal and 0.22 or 0.30)
		if want_song and has_songs and ult and Ability.GetLevel(ult) > 0 and ready(hero, ult)
			and (t - (largo_mem.last_toggle or 0)) >= 1.8 then
			largo_switch_ult(hero, ult, ctx.push, ctx.tag, true, t)
			largo_mem.toggled_on_at = t
			largo_mem.leave_at = nil
			largo_log("врубили ноты [r5] (boss=%s hp=%.2f ahp=%.2f)", tostring(bossish), ctx.hp, ahp)
			return "song"
		end
		return nil
	end

	local can_toggle_off = ult and Ability.GetLevel(ult) > 0 and not Ability.IsHidden(ult)
		and (Ability.GetCooldown(ult) or 0) <= 0 and (t - (largo_mem.last_toggle or 0)) >= 1.8
	if #ctx.units == 0 and ctx.hp > 0.78 and ahp > 0.78 then
		largo_mem.leave_at = largo_mem.leave_at or t
		if t - largo_mem.leave_at >= 1.2 and can_toggle_off then
			largo_switch_ult(hero, ult, ctx.push, ctx.tag, false, t)
			largo_mem.toggled_on_at = 0
			largo_mem.leave_at = nil
			largo_mem.check_hit_at = 0
			largo_mem.miss_streak = 0
			largo_log("ноты выключены (бой закончен)")
			return "song"
		end
		return "songmode"
	end
	largo_mem.leave_at = nil

	if not server_singing then
		return "songmode"
	end

	if largo_strum_on_beat(hero, ult, blitz, hustle, elixir, ctx, t) then
		return "song"
	end

	local basic_back = ((frog and Ability.GetLevel(frog) > 0 and (Ability.GetCooldown(frog) or 99) <= 0.1)
		or (croak and Ability.GetLevel(croak) > 0 and (Ability.GetCooldown(croak) or 99) <= 0.1 and frog and (Ability.GetCooldown(frog) or 99) <= 1.5))
	local since_strum = t - (largo_mem.last_strum_at or 0)
	local clean_exit_win = (since_strum >= 0.08 and since_strum <= 0.45) or since_strum > 2.5
	local cycle_out = basic_back and #ctx.units > 0 and not hurt_team and clean_exit_win
		and (t - (largo_mem.song_since or t)) >= 12.0 and ctx.mana >= 0.22
	if can_toggle_off and (ctx.mana < 0.15 or cycle_out) then
		largo_switch_ult(hero, ult, ctx.push, ctx.tag, false, t)
		largo_mem.toggled_on_at = 0
		largo_mem.check_hit_at = 0
		largo_mem.miss_streak = 0
		largo_log(ctx.mana < 0.15 and "ноты выключены (мало маны)" or "выход из нот под Frogstomp/Croak")
		return "song"
	end
	return "songmode"
end

function fight.largo_beat_tick(hero, tag, push)
	if not hero or not Entity.IsAlive(hero) then return false end
	local ult, blitz, hustle, elixir, frog, lick, croak = largo_kit(hero)
	if not ult or not (blitz or hustle or elixir) then return false end
	local t = GameRules.GetGameTime()
	if (largo_mem.last_seen or 0) > t + 30 then
		largo_mem.on, largo_mem.song_since, largo_mem.beat_t0, largo_mem.last_beat_idx = false, nil, nil, 0
		largo_mem.last_prev_tick, largo_mem.last_strum_at, largo_mem.check_hit_at, largo_mem.miss_streak, largo_mem.using_pt = 0, 0, 0, 0, false
		largo_mem.phase_off, largo_mem.phase_locked, largo_mem.phase_seq_idx, largo_mem.diag_song = -0.05, false, 1, false
		largo_mem.ult_mode_ok, largo_mem.toggle_fail, largo_mem.last_on_at = false, 0, nil
		largo_mem.next_beat, largo_mem.leave_at, largo_mem.diag, largo_mem.toggled_on_at, largo_mem.last_toggle = 0, nil, false, 0, 0
		largo_mem.ult_mode, largo_mem.pending_toggle = nil, nil
	end
	largo_mem.last_seen = t
	local in_song = largo_song_visible(ult, blitz, hustle, elixir)
	if in_song and not largo_mem.on then
		largo_mem.on = true
		largo_song_begin(hero, t)
	elseif not in_song then
		if largo_mem.on then
			largo_mem.on, largo_mem.song_since, largo_mem.beat_t0, largo_mem.last_beat_idx = false, nil, nil, 0
			largo_mem.last_prev_tick, largo_mem.check_hit_at, largo_mem.miss_streak, largo_mem.using_pt = 0, 0, 0, false
		end
		return false
	end
	local in_fight = largo_mem.in_fight_until and t <= largo_mem.in_fight_until
	local units = {}
	if not in_fight and os.clock() >= (largo_mem.quiet_until or 0) then
		largo_mem.quiet_until = os.clock() + 0.1
		units = fight.enemies(hero, Entity.GetAbsOrigin(hero), 1100)
		if #units > 0 then
			largo_mem.in_fight_until = t + 2.0
			in_fight = true
		end
	end
	local ctx = fight.context(hero, units, nil, tag, push)
	local ahp = largo_mem.heal_need(hero, elixir)
	if not in_fight and ctx.hp >= 0.78 and ahp >= 0.78 then return false end
	return largo_strum_on_beat(hero, ult, blitz, hustle, elixir, ctx, t)
end

function fight.largo_idle(hero, tag, push)
	local ult, blitz, hustle, elixir, frog, lick, croak = largo_kit(hero)
	if not ult then return false end
	local t = GameRules.GetGameTime()
	if not largo_is_singing(hero, ult, blitz, hustle, elixir, t, frog, lick, croak) then
		largo_mem.on = false
		return false
	end
	if largo_mem.in_fight_until and t <= largo_mem.in_fight_until then
		return false
	end
	if #fight.enemies(hero, Entity.GetAbsOrigin(hero), 1200) > 0 then
		largo_mem.in_fight_until = t + 2.0
		return false
	end
	local ctx = fight.context(hero, {}, nil, tag, push)
	return fight.largo_step(hero, ctx) == "song"
end

local invoker_mem = {
	hero = 0, want = nil, presses = nil, idx = 1, next_at = 0, invoked_at = nil,
	orbs_done_at = nil, retries = 0, pending_since = 0, last_seen = 0,
	meteor_at = -99, tornado_at = -99, last_invoke_ok = -99, last_orb_at = -99,
	wex_burst_until = 0, wall_turn_until = 0, forge_micro_at = 0, dumped = false,
	cast_at = {}, cd_until = {}, fail_until = {}, cast_broken = {}, ab_cache = nil, ab_cache_t = 0, ab_cache_h = 0,
	scepter_done = false, scepter_tries = 0, scepter_next_t = 0, shard_done = false, shard_tries = 0, shard_next_t = 0,
}

local INVOKER_DEFAULT_CD = {
	invoker_chaos_meteor    = 45,
	invoker_deafening_blast = 36,
	invoker_tornado         = 27,
	invoker_emp             = 27,
	invoker_sun_strike      = 24,
	invoker_ice_wall        = 23,
	invoker_cold_snap       = 18,
	invoker_alacrity        = 15,
	invoker_forge_spirit    = 27,
	invoker_ghost_walk      = 32,
}

local INVOKER_ORBS = { Q = "invoker_quas", W = "invoker_wex", E = "invoker_exort" }
local INVOKER_ORB_MODS = {
	Q = "modifier_invoker_quas_instance",
	W = "modifier_invoker_wex_instance",
	E = "modifier_invoker_exort_instance",
}
local INVOKER_SPELLS = {
	invoker_chaos_meteor    = { "E", "E", "W" },
	invoker_deafening_blast = { "Q", "W", "E" },
	invoker_tornado         = { "W", "W", "Q" },
	invoker_emp             = { "W", "W", "W" },
	invoker_sun_strike      = { "E", "E", "E" },
	invoker_ice_wall        = { "Q", "Q", "E" },
	invoker_cold_snap       = { "Q", "Q", "Q" },
	invoker_alacrity        = { "W", "W", "E" },
	invoker_forge_spirit    = { "E", "E", "Q" },
	invoker_ghost_walk      = { "Q", "Q", "W" },
}
fight.INVOKER_ALL_SPELLS = {
	"invoker_chaos_meteor", "invoker_deafening_blast", "invoker_tornado", "invoker_emp",
	"invoker_sun_strike", "invoker_ice_wall", "invoker_cold_snap", "invoker_alacrity",
	"invoker_forge_spirit", "invoker_ghost_walk",
}

local function inv_reset_mem(hidx)
	invoker_mem.hero = hidx or 0
	invoker_mem.want, invoker_mem.presses, invoker_mem.idx = nil, nil, 1
	invoker_mem.next_at, invoker_mem.invoked_at, invoker_mem.orbs_done_at = 0, nil, nil
	invoker_mem.retries, invoker_mem.pending_since = 0, 0
	invoker_mem.meteor_at, invoker_mem.tornado_at = -99, -99
	invoker_mem.last_invoke_ok, invoker_mem.last_orb_at = -99, -99
	invoker_mem.wex_burst_until, invoker_mem.wall_turn_until, invoker_mem.forge_micro_at = 0, 0, 0
	invoker_mem.cast_at = {}
	invoker_mem.cd_until = {}
	invoker_mem.fail_until = {}
	invoker_mem.cast_broken = {}
	invoker_mem.dumped = false
	invoker_mem.ab_cache, invoker_mem.ab_cache_t, invoker_mem.ab_cache_h = nil, 0, 0
	invoker_mem.scepter_done, invoker_mem.scepter_tries, invoker_mem.scepter_next_t = false, 0, 0
	invoker_mem.shard_done, invoker_mem.shard_tries, invoker_mem.shard_next_t = false, 0, 0
	invoker_mem.shard_item, invoker_mem.shard_casts, invoker_mem.shard_retry = nil, 0, 0
end

local function inv_touch(hidx, t)
	if invoker_mem.last_seen > t + 30 or invoker_mem.hero ~= hidx then
		inv_reset_mem(hidx)
	end
	invoker_mem.last_seen = t
end

local function inv_ab_name(ab)
	if not ab then return nil end
	local ok, nm = pcall(Ability.GetName, ab)
	if ok and type(nm) == "string" and nm ~= "" then return nm end
	if Entity.GetUnitName then
		local ok2, nm2 = pcall(Entity.GetUnitName, ab)
		if ok2 and type(nm2) == "string" and nm2 ~= "" then return nm2 end
	end
	if Entity.GetClassName then
		local ok3, nm3 = pcall(Entity.GetClassName, ab)
		if ok3 and type(nm3) == "string" and nm3 ~= "" then return nm3 end
	end
	return nil
end

local function inv_safe_cast_pos(hero, ab, pos, push, tag)
	local ok = pcall(Ability.CastPosition, ab, pos, false, push, true, tag)
	if ok then return true end
	local player = Players.GetLocal()
	if not player then return false end
	return pcall(Player.PrepareUnitOrders, player, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_POSITION, nil, pos, ab,
		Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, hero, false, false, push, true, tag)
end

local function inv_safe_cast_target(hero, ab, target, push, tag)
	local ok = pcall(Ability.CastTarget, ab, target, false, push, true, tag)
	if ok then return true end
	local player = Players.GetLocal()
	if not player then return false end
	return pcall(Player.PrepareUnitOrders, player, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_TARGET, target, Vector(0, 0, 0), ab,
		Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, hero, false, false, push, true, tag)
end


local function inv_valid_ab(ab)
	if not ab then return false end
	if Entity.IsAbility then
		local ok, res = pcall(Entity.IsAbility, ab)
		if not (ok and res) then return false end
	end
	local ok_c = pcall(Ability.GetCooldown, ab)
	return ok_c
end

local function inv_record_cast(canon, ab, t)
	invoker_mem.cast_at[canon] = t
	local cd_len = INVOKER_DEFAULT_CD[canon] or 20
	if inv_valid_ab(ab) then
		local ok, v = pcall(Ability.GetCooldownLength, ab)
		if ok and type(v) == "number" and v > 0 then cd_len = v end
	end
	invoker_mem.cd_until[canon] = t + math.max(1.5, cd_len * 0.72)
end

local function inv_get_invoke(hero)
	local ab = NPC.GetAbility(hero, "invoker_invoke") or NPC.GetAbility(hero, "invoker_invoke_dc")
	if inv_valid_ab(ab) then return ab end
	ab = NPC.GetAbilityByIndex(hero, 5)
	if inv_valid_ab(ab) then
		local nm = (Ability.GetName(ab) or ""):lower()
		if nm:find("invoke", 1, true) then return ab end
	end
	return nil
end

local function inv_canon(name)
	if not name or name == "" then return nil end
	return name:lower():gsub("_dc$", "")
end

local function inv_latency()
	if NetChannel and NetChannel.GetAvgLatency then
		local ok, v = pcall(NetChannel.GetAvgLatency)
		if ok and type(v) == "number" and v >= 0 and v < 0.6 then return v end
	end
	return 0.045
end

local function invoker_bar(hero)
	local mods = NPC.GetModifiers(hero) or {}
	local entries = {}
	for i = 1, #mods do
		local m = mods[i]
		local mn = (Modifier.GetName(m) or ""):lower()
		local letter
		if mn == INVOKER_ORB_MODS.Q then letter = "Q"
		elseif mn == INVOKER_ORB_MODS.W then letter = "W"
		elseif mn == INVOKER_ORB_MODS.E then letter = "E" end
		if letter then
			local ok_ct, ct = pcall(Modifier.GetCreationTime, m)
			entries[#entries + 1] = { l = letter, ct = (ok_ct and type(ct) == "number") and ct or i, idx = i }
		end
	end
	if #entries > 1 then
		table.sort(entries, function(a, b)
			if a.ct ~= b.ct then return a.ct < b.ct end
			return a.idx < b.idx
		end)
	end
	local list = {}
	local start_i = math.max(1, #entries - 2)
	for i = start_i, #entries do
		list[#list + 1] = entries[i].l
	end
	return list
end

local function invoker_bar_matches(bar, recipe)
	if not bar or #bar < 3 or not recipe then return false end
	local c = { Q = 0, W = 0, E = 0 }
	for i = #bar - 2, #bar do
		local o = bar[i]
		if o and c[o] ~= nil then c[o] = c[o] + 1 end
	end
	local r = { Q = 0, W = 0, E = 0 }
	for i = 1, 3 do r[recipe[i]] = r[recipe[i]] + 1 end
	return c.Q == r.Q and c.W == r.W and c.E == r.E
end

local function invoker_presses_full(recipe)
	local a, b, c = recipe[1], recipe[2], recipe[3]
	if a == b and b ~= c then return { a, c, b } end
	if b == c and a ~= b then return { b, a, c } end
	return { a, b, c }
end

local function invoker_minimal_orbs(cur, recipe)
	local need = { Q = 0, W = 0, E = 0 }
	for i = 1, 3 do need[recipe[i]] = need[recipe[i]] + 1 end
	local match_tail = 0
	for k = 3, 1, -1 do
		if k <= #cur then
			local tc = { Q = 0, W = 0, E = 0 }
			local ok = true
			for i = #cur - k + 1, #cur do
				local o = cur[i]
				if not o or not tc[o] then ok = false; break end
				tc[o] = tc[o] + 1
				if tc[o] > need[o] then ok = false; break end
			end
			if ok then match_tail = k; break end
		end
	end
	if match_tail == 0 then return invoker_presses_full(recipe) end
	local rem = { Q = need.Q, W = need.W, E = need.E }
	for i = #cur - match_tail + 1, #cur do
		local o = cur[i]
		rem[o] = rem[o] - 1
	end
	local presses = {}
	for i = 1, 3 do
		local o = recipe[i]
		if rem[o] > 0 then
			presses[#presses + 1] = o
			rem[o] = rem[o] - 1
		end
	end
	return presses
end

local function inv_begin_invoke(hero, canon, t)
	local presses = invoker_minimal_orbs(invoker_bar(hero), INVOKER_SPELLS[canon])
	invoker_mem.want = canon
	invoker_mem.presses = presses
	invoker_mem.idx = 1
	invoker_mem.invoked_at = nil
	invoker_mem.orbs_done_at = nil
	invoker_mem.retries = 0
	invoker_mem.pending_since = t
	invoker_mem.next_at = t
	return presses
end

local function inv_orb_info(hero)
	local orbs, lv = {}, { Q = 0, W = 0, E = 0 }
	for letter, aname in pairs(INVOKER_ORBS) do
		local ab = NPC.GetAbility(hero, aname) or NPC.GetAbility(hero, aname .. "_dc")
		if inv_valid_ab(ab) then
			orbs[letter] = ab
			lv[letter] = Ability.GetLevel(ab) or 0
		end
	end
	return orbs, lv
end

local function inv_recipe_learned(recipe, lv)
	for i = 1, 3 do
		if (lv[recipe[i]] or 0) <= 0 then return false end
	end
	return true
end

local function inv_slots(hero)
	local d_ab, f_ab = NPC.GetAbilityByIndex(hero, 3), NPC.GetAbilityByIndex(hero, 4)
	local d_c = d_ab and inv_canon(inv_ab_name(d_ab)) or nil
	local f_c = f_ab and inv_canon(inv_ab_name(f_ab)) or nil
	if not (d_c and INVOKER_SPELLS[d_c]) or not (f_c and INVOKER_SPELLS[f_c]) then
		for i = 0, 23 do
			if i ~= 3 and i ~= 4 then
				local a = NPC.GetAbilityByIndex(hero, i)
				if a then
					local ok_h, hid = pcall(Ability.IsHidden, a)
					if not (ok_h and hid) then
						local c = inv_canon(inv_ab_name(a))
						if c and INVOKER_SPELLS[c] and c ~= d_c and c ~= f_c then
							if not (d_c and INVOKER_SPELLS[d_c]) then
								d_c, d_ab = c, a
							elseif not (f_c and INVOKER_SPELLS[f_c]) then
								f_c, f_ab = c, a
							end
						end
					end
				end
			end
		end
	end
	return d_c, f_c, d_ab, f_ab
end

local function inv_find_ability(hero, canon)
	local d_c, f_c, d_ab, f_ab = inv_slots(hero)
	if d_c == canon and d_ab then return d_ab, true, 3 end
	if f_c == canon and f_ab then return f_ab, true, 4 end
	local ab = NPC.GetAbility(hero, canon) or NPC.GetAbility(hero, canon .. "_dc")
	if inv_valid_ab(ab) then return ab, false, nil end
	local hidx = Entity.GetIndex(hero)
	local tc = os.clock()
	if invoker_mem.ab_cache_h ~= hidx or tc >= invoker_mem.ab_cache_t then
		local map = {}
		for i = 0, 23 do
			local a = NPC.GetAbilityByIndex(hero, i)
			if inv_valid_ab(a) then
				local c = inv_canon(Ability.GetName(a))
				if c and INVOKER_SPELLS[c] then map[c] = a end
			end
		end
		if Abilities and Abilities.GetAll then
			local ok_all, all_abs = pcall(Abilities.GetAll)
			if ok_all and type(all_abs) == "table" then
				for i = 1, #all_abs do
					local a = all_abs[i]
					if a and Entity.GetOwner(a) == hero and inv_valid_ab(a) then
						local c = inv_canon(inv_ab_name(a))
						if c and INVOKER_SPELLS[c] and not map[c] then
							map[c] = a
						end
					end
				end
			end
		end
		invoker_mem.ab_cache, invoker_mem.ab_cache_t, invoker_mem.ab_cache_h = map, tc + 1.5, hidx
	end
	local cached = invoker_mem.ab_cache and invoker_mem.ab_cache[canon] or nil
	if inv_valid_ab(cached) then return cached, false, nil end
	return nil, false, nil
end

local function inv_spell_cd(canon, ab, t)
	if ab and inv_valid_ab(ab) then
		local ok, cd = pcall(Ability.GetCooldown, ab)
		if ok and type(cd) == "number" then
			if cd > 0.15 then
				invoker_mem.cd_until[canon] = t + cd
			elseif cd <= 0.05 and t - (invoker_mem.cast_at[canon] or -99) > 1.0 then
				invoker_mem.cd_until[canon] = 0
			end
			return cd
		end
	end
	return math.max(0, (invoker_mem.cd_until[canon] or 0) - t)
end

local function inv_spell_allowed(canon, allow_fn)
	if allow_fn then
		if allow_fn(canon) == false then return false end
		return true
	end
	return fight.spell_on(canon) and fight.spell_on(canon .. "_dc")
end

local function inv_is_invis(hero)
	return NPC.HasModifier(hero, "modifier_invoker_ghost_walk_self")
		or NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_INVISIBLE)
end

local function inv_has_quas_scepter(hero, iw_ab)
	if not hero or not NPC.HasScepter(hero) then return false end
	if iw_ab then
		local vcr = Ability.GetLevelSpecialValueFor(iw_ab, "vector_cast_range", 1) or 0
		if vcr > 0 then return true end
		local ok_b, beh = pcall(Ability.GetBehavior, iw_ab, false)
		local vb = Enum and Enum.AbilityBehavior and Enum.AbilityBehavior.DOTA_ABILITY_BEHAVIOR_VECTOR_TARGETING
		if ok_b and type(beh) == "number" and type(vb) == "number" and vb > 0 and has(beh, vb) then
			return true
		end
	end
	return false
end

local function inv_has_cataclysm(hero, ss_ab)
	if not hero or not NPC.HasScepter(hero) or not ss_ab then return false end
	if (Ability.GetLevelSpecialValueFor(ss_ab, "cataclysm_count", 1) or 0) > 0 then return true end
	local beh = Ability.GetBehavior(ss_ab, false) or Ability.GetBehavior(ss_ab) or 0
	return has(beh, B_UNIT)
end

local function inv_hero_forward(hero)
	local ok, rot = pcall(Entity.GetRotation, hero)
	if ok and rot and rot.GetForward then
		local ok_f, fwd = pcall(rot.GetForward, rot)
		if ok_f and fwd then
			local len = math.sqrt(fwd.x * fwd.x + fwd.y * fwd.y)
			if len > 0.001 then return fwd.x / len, fwd.y / len end
		end
	end
	return nil, nil
end

local function inv_clamp_pos(hx, hy, tx, ty, max_r, z)
	local dx, dy = tx - hx, ty - hy
	local d = math.sqrt(dx * dx + dy * dy)
	if max_r > 0 and d > max_r and d > 1 then
		return Vector(hx + dx / d * max_r, hy + dy / d * max_r, z)
	end
	return Vector(tx, ty, z)
end

local function inv_count_forged(hero)
	local team = Entity.GetTeamNum(hero)
	local list = {}
	for _, npc in ipairs(fight.world()) do
		if npc ~= hero and Entity.IsAlive(npc) and Entity.GetTeamNum(npc) == team then
			local nm = (NPC.GetUnitName(npc) or ""):lower()
			if nm:find("forged_spirit", 1, true) then
				list[#list + 1] = npc
			end
		end
	end
	return list
end

local function inv_micro_forges(hero, ctx, t)
	if not ctx.focus or t < (invoker_mem.forge_micro_at or 0) then return end
	invoker_mem.forge_micro_at = t + 0.55
	local forges = inv_count_forged(hero)
	if #forges == 0 then return end
	local player = ctx.player or Players.GetLocal()
	if not player then return end
	local tgt = ctx.focus.npc
	for i = 1, #forges do
		local f = forges[i]
		if not NPC.IsAttacking(f) then
			pcall(Player.AttackTarget, player, f, tgt, false, false, true, ctx.tag)
		end
	end
end

local function inv_eval_cast(hero, canon, ab, ctx, do_cast)
	local t = GameRules.GetGameTime()
	local hx, hy = origin(hero)
	local hz = Entity.GetAbsOrigin(hero).z
	local units = ctx.units or {}
	local bonus = NPC.GetCastRangeBonus(hero) or 0
	local push = ctx.push == true

	if canon == "invoker_ghost_walk" then
		if inv_is_invis(hero) then return false, 0 end
		local near = fight.nearest(hx, hy, units)
		if (ctx.hp or 1) > 0.30 or not near or dist(hx, hy, near.x, near.y) > 580 then return false, 0 end
		if do_cast and ab then
			Ability.CastNoTarget(ab, false, push, true, ctx.tag)
			mark(ab)
			inv_record_cast(canon, ab, t)
			invoker_mem.wex_burst_until = t + 0.95
			return true, 0.05
		end
		return true, 1000
	end

	if #units == 0 then return false, 0 end
	local near = fight.nearest(hx, hy, units)
	local near_d = near and dist(hx, hy, near.x, near.y) or 9999

	if canon == "invoker_forge_spirit" then
		if near_d > 1600 then return false, 0 end
		local forges = inv_count_forged(hero)
		local _, lv = inv_orb_info(hero)
		local cap = (lv.Q >= 4 and lv.E >= 4) and 2 or 1
		if #forges >= cap then return false, 0 end
		if do_cast and ab then
			Ability.CastNoTarget(ab, false, push, true, ctx.tag)
			mark(ab)
			inv_record_cast(canon, ab, t)
			return true, 0.05
		end
		return true, (#forges == 0 and 92 or 66)
	elseif canon == "invoker_alacrity" then
		if near_d > 1600 then return false, 0 end
		local tgt = nil
		if not NPC.HasModifier(hero, "modifier_invoker_alacrity") then
			tgt = hero
		else
			local team = Entity.GetTeamNum(hero)
			local ok_a, allies = pcall(Heroes.InRadius, Vector(hx, hy, hz), 650 + bonus, team, Enum.TeamType.TEAM_FRIEND, true, true)
			if ok_a and type(allies) == "table" then
				for i = 1, #allies do
					local a = allies[i]
					if a ~= hero and Entity.IsAlive(a) and not NPC.IsIllusion(a) and not NPC.HasModifier(a, "modifier_invoker_alacrity") then
						tgt = a; break
					end
				end
			end
		end
		if not tgt then return false, 0 end
		if do_cast and ab then
			Ability.CastTarget(ab, tgt, false, push, true, ctx.tag)
			mark(ab)
			inv_record_cast(canon, ab, t)
			return true, 0.05
		end
		return true, (tgt == hero and 94 or 74)
	elseif canon == "invoker_chaos_meteor" then
		local range = math.max(ab and Ability.GetCastRange(ab) or 700, 700) + bonus
		local x, y, score, hits = fight.best_line(hx, hy, units, 275, math.min(range + 500, 1250), 300, 1.15, ctx.focus)
		if not x or hits <= 0 then
			x, y, score, hits = fight.best_circle(hx, hy, units, 275, range, 1.15, ctx.focus)
		end
		if not x or hits <= 0 then return false, 0 end
		if hits < 2 and score < 2.0 and not ctx.big and (ctx.mana or 1) < 0.25 then return false, 0 end
		if do_cast and ab then
			local cp = inv_clamp_pos(hx, hy, x, y, math.max(300, range - 25), hz)
			Ability.CastPosition(ab, cp, false, push, true, ctx.tag)
			mark(ab)
			inv_record_cast(canon, ab, t)
			invoker_mem.meteor_at = t
			return true, 0.05
		end
		local prio = 88 + math.min(18, hits * 3) + ((t - (invoker_mem.tornado_at or -99) <= 2.3) and 14 or 0)
		return true, prio
	elseif canon == "invoker_deafening_blast" then
		local range = math.max(ab and Ability.GetCastRange(ab) or 1000, 950) + bonus
		local x, y, score, hits = fight.best_line(hx, hy, units, 250, math.min(range, 1100), 1100, 0.15, ctx.focus)
		if not x or hits <= 0 then return false, 0 end
		local post_meteor = (t - (invoker_mem.meteor_at or -99)) <= 2.4
		local close_n = 0
		for i = 1, #units do
			if dist(hx, hy, units[i].x, units[i].y) <= 460 then close_n = close_n + 1 end
		end
		local peel = close_n >= 2 or ((ctx.hp or 1) < 0.55 and close_n >= 1)
		if not post_meteor and not peel and hits < 2 and score < 2.0 and not ctx.big and (ctx.mana or 1) < 0.25 then return false, 0 end
		if do_cast and ab then
			local cp = inv_clamp_pos(hx, hy, x, y, math.max(300, range - 25), hz)
			Ability.CastPosition(ab, cp, false, push, true, ctx.tag)
			mark(ab)
			inv_record_cast(canon, ab, t)
			return true, 0.05
		end
		local prio = post_meteor and 112 or (peel and 85 or (70 + math.min(14, hits * 2)))
		return true, prio
	elseif canon == "invoker_emp" then
		local ok_r, cr = false, 0
		if ab then ok_r, cr = pcall(Ability.GetCastRange, ab) end
		local range = math.max((ok_r and cr) or 950, 950) + bonus
		local x, y, score, hits = fight.best_circle(hx, hy, units, 600, range, 1.35, ctx.focus)
		if not x or hits <= 0 then return false, 0 end
		local post_torn = (t - (invoker_mem.tornado_at or -99)) <= 2.2
		if not post_torn and hits < 2 and score < 2.2 and (ctx.mana or 1) > 0.72 and not ctx.big then return false, 0 end
		if do_cast and ab then
			local cp = inv_clamp_pos(hx, hy, x, y, math.max(400, range - 20), hz)
			if inv_safe_cast_pos(hero, ab, cp, push, ctx.tag) then
				pcall(mark, ab)
				inv_record_cast(canon, ab, t)
				return true, 0.05
			end
			invoker_mem.fail_until[canon] = t + 0.25
			return false, 0
		end
		local prio = post_torn and 98 or (74 + math.min(16, hits * 2) + ((ctx.mana or 1) < 0.55 and 12 or 0))
		return true, prio
	elseif canon == "invoker_tornado" then
		local meteor_hot = (t - (invoker_mem.meteor_at or -99)) < 2.2
		if meteor_hot and (ctx.hp or 1) > 0.38 then return false, 0 end
		local ok_r, cr = false, 0
		if ab then ok_r, cr = pcall(Ability.GetCastRange, ab) end
		local range = math.max((ok_r and cr) or 1400, 1200) + bonus
		local eff_len = math.min(2000, range)
		local x, y, score, hits = fight.best_line(hx, hy, units, 200, eff_len, 1000, 0.15, ctx.focus)
		if not x or (hits < 2 and score < 2.2 and not ctx.big and (ctx.hp or 1) > 0.45) then return false, 0 end
		if do_cast and ab then
			local cp = inv_clamp_pos(hx, hy, x, y, math.max(400, eff_len - 80), hz)
			if inv_safe_cast_pos(hero, ab, cp, push, ctx.tag) then
				pcall(mark, ab)
				inv_record_cast(canon, ab, t)
				invoker_mem.tornado_at = t
				return true, 0.05
			end
			invoker_mem.fail_until[canon] = t + 0.25
			return false, 0
		end
		local prio = ((ctx.hp or 1) < 0.45 and near_d < 420) and 92 or (72 + math.min(14, hits * 2))
		return true, prio
	elseif canon == "invoker_sun_strike" then
		local is_cata = ab and inv_has_cataclysm(hero, ab) and (ctx.heroes or 0) >= 1
		if is_cata then
			if do_cast and ab then
				Ability.CastTarget(ab, hero, false, push, true, ctx.tag)
				mark(ab)
				inv_record_cast(canon, ab, t)
				return true, 0.05
			end
			return true, 96
		end
		local best_u, best_sc = nil, -1
		for i = 1, #units do
			local u = units[i]
			local spd = math.sqrt((u.vx or 0) ^ 2 + (u.vy or 0) ^ 2)
			local sc = u.weight + (u.big and 3 or 0) + (spd < 85 and 2.2 or 0)
			if disabled(u.npc) or NPC.HasModifier(u.npc, "modifier_invoker_tornado") or NPC.HasModifier(u.npc, "modifier_invoker_ice_wall_slow_debuff") then
				sc = sc + 4.5
			end
			if sc > best_sc then best_sc, best_u = sc, u end
		end
		local x, y, score, hits = fight.best_circle(hx, hy, units, 180, 2000, 1.35, best_u or ctx.focus)
		if not x or hits <= 0 then return false, 0 end
		if not ctx.big and hits < 2 and score < 1.8 and (ctx.mana or 1) < 0.45 then return false, 0 end
		if do_cast and ab then
			if inv_safe_cast_pos(hero, ab, Vector(x, y, hz), push, ctx.tag) then
				pcall(mark, ab)
				inv_record_cast(canon, ab, t)
				return true, 0.05
			end
			invoker_mem.fail_until[canon] = t + 0.25
			return false, 0
		end
		local post_torn = (t - (invoker_mem.tornado_at or -99)) <= 2.3
		return true, (post_torn and 88 or (68 + (ctx.big and 10 or 0)))
	elseif canon == "invoker_ice_wall" then
		if ab and inv_has_quas_scepter(hero, ab) then
			local vcr = math.max(Ability.GetLevelSpecialValueFor(ab, "vector_cast_range", 1) or 900, 700) + bonus
			local x, y, score, hits = fight.best_circle(hx, hy, units, 260, vcr, 0.25, ctx.focus)
			if not x or (hits < 2 and score < 2.5 and not ctx.big) then return false, 0 end
			if do_cast then
				local player = ctx.player or Players.GetLocal()
				if not player then return false, 0 end
				local sp = inv_clamp_pos(hx, hy, x, y, vcr - 30, hz)
				local dx, dy = sp.x - hx, sp.y - hy
				local dl = math.sqrt(dx * dx + dy * dy)
				if dl < 1 then dx, dy, dl = 1, 0, 1 end
				local ep = Vector(sp.x + dx / dl * 550, sp.y + dy / dl * 550, hz)
				Player.PrepareUnitOrders(player, Enum.UnitOrder.DOTA_UNIT_ORDER_VECTOR_TARGET_POSITION, nil, ep, ab,
					Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, hero, false, false, push, true, ctx.tag)
				Player.PrepareUnitOrders(player, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_POSITION, nil, sp, ab,
					Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, hero, false, false, push, true, ctx.tag)
				mark(ab)
				inv_record_cast(canon, ab, t)
				return true, 0.05
			end
			return true, 76
		end
		local close_n, cx, cy, tw = 0, 0, 0, 0
		for i = 1, #units do
			local u = units[i]
			local d = dist(hx, hy, u.x, u.y)
			if d <= 520 then
				close_n = close_n + 1
				cx, cy = cx + u.x * u.weight, cy + u.y * u.weight
				tw = tw + u.weight
			end
		end
		if close_n == 0 then return false, 0 end
		cx, cy = cx / math.max(0.01, tw), cy / math.max(0.01, tw)
		if not do_cast then
			return true, (84 + math.min(18, close_n * 3))
		end
		if not ab then return false, 0 end
		local fx, fy = inv_hero_forward(hero)
		local dx, dy = cx - hx, cy - hy
		local dl = math.sqrt(dx * dx + dy * dy)
		local facing_ok = true
		if fx and dl > 10 then
			facing_ok = (fx * (dx / dl) + fy * (dy / dl)) >= 0.45
		end
		if not facing_ok and not ctx.kiting and t >= (invoker_mem.wall_turn_until or 0) then
			local player = ctx.player or Players.GetLocal()
			if player then
				local step_p = Vector(hx + dx / dl * 55, hy + dy / dl * 55, hz)
				Player.PrepareUnitOrders(player, Enum.UnitOrder.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, step_p, nil,
					Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, hero, false, false, push, true, ctx.tag)
				invoker_mem.wall_turn_until = t + 0.16
				return true, 0.09
			end
		end
		Ability.CastNoTarget(ab, false, push, true, ctx.tag)
		mark(ab)
		inv_record_cast(canon, ab, t)
		return true, 0.05
	elseif canon == "invoker_cold_snap" then
		local ok_r, cr = false, 0
		if ab then ok_r, cr = pcall(Ability.GetCastRange, ab) end
		local strict = ctx.tag == "dc_selfplay" and ctx.kiting == true and not ctx.dodge_only
		local range = (strict and ok_r and cr and cr > 0 and cr or math.max((ok_r and cr) or 1000, 950)) + bonus
		local u = fight.best_unit(hx, hy, units, range, 0, ctx.focus, true, strict)
		if not u or (not u.big and not u.hero and u.hp < attack_damage(hero) * 1.2) or not fight.target_ready(ctx, ab, u.npc) then return false, 0 end
		if do_cast and ab then
			if inv_safe_cast_target(hero, ab, u.npc, push, ctx.tag) then
				pcall(mark, ab)
				inv_record_cast(canon, ab, t)
				return true, 0.05
			end
			invoker_mem.fail_until[canon] = t + 0.25
			return false, 0
		end
		return true, ((u.big or u.hero) and 90 or 76)
	end
	return false, 0
end

function fight.invoker_auto_orbs(hero, tag, push)
	if not hero or not Entity.IsAlive(hero) then return false end
	local hname = (NPC.GetUnitName(hero) or ""):lower()
	if not hname:find("invoker", 1, true) then return false end
	if invoker_mem.want or __hero_channel_like(hero) or NPC.HasState(hero, SILENCED) then return false end
	local t = GameRules.GetGameTime()
	if t - (invoker_mem.last_invoke_ok or -99) < 0.45 then return false end
	local orbs, lv = inv_orb_info(hero)
	local d_c, f_c, d_ab, f_ab = inv_slots(hero)
	local d_need = (not d_c) or d_c:find("empty", 1, true) ~= nil or (d_ab and inv_spell_cd(d_c, d_ab, t) > 2.0)
	local f_need = (not f_c) or f_c:find("empty", 1, true) ~= nil or (f_ab and inv_spell_cd(f_c, f_ab, t) > 2.0)
	if (d_need or f_need) and not inv_is_invis(hero) then
		local invoke_ab = inv_get_invoke(hero)
		if invoke_ab then
			local ok_cd, icd = pcall(Ability.GetCooldown, invoke_ab)
			local ok_ca, ica = pcall(Ability.IsCastable, invoke_ab, NPC.GetMana(hero) or 0)
			if ok_cd and (icd or 0) <= 0.05 and ok_ca and ica and not Ability.IsHidden(invoke_ab) then
				local PRE_ORDER = { "invoker_chaos_meteor", "invoker_deafening_blast", "invoker_alacrity", "invoker_forge_spirit", "invoker_ice_wall", "invoker_cold_snap", "invoker_tornado", "invoker_emp", "invoker_sun_strike" }
				for i = 1, #PRE_ORDER do
					local cand = PRE_ORDER[i]
					local cand_ab = inv_find_ability(hero, cand)
					if cand ~= d_c and cand ~= f_c and cand_ab and not invoker_mem.cast_broken[cand]
						and inv_spell_cd(cand, cand_ab, t) <= 0.15
						and t >= (invoker_mem.fail_until[cand] or 0)
						and inv_recipe_learned(INVOKER_SPELLS[cand], lv) and inv_spell_allowed(cand, nil) then
						inv_begin_invoke(hero, cand, t)
						fight.invoker_fast_tick(hero, tag, false)
						return true
					end
				end
			end
		end
	end
	if t - (invoker_mem.last_orb_at or -99) < 0.07 then return false end
	local desired
	local hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
	if t < (invoker_mem.wex_burst_until or 0) and lv.W > 0 then
		desired = "W"
	elseif inv_is_invis(hero) then
		if lv.W > 0 then desired = "W" end
	elseif NPC.IsAttacking(hero) and lv.E > 0 then
		desired = "E"
	elseif hp < 0.65 and lv.Q > 0 then
		desired = "Q"
	elseif NPC.IsRunning(hero) and lv.W > 0 then
		desired = "W"
	elseif lv.E > 0 then
		desired = "E"
	elseif lv.W > 0 then
		desired = "W"
	elseif lv.Q > 0 then
		desired = "Q"
	end
	if not desired or not orbs[desired] then return false end
	local cur = invoker_bar(hero)
	local same = 0
	for i = 1, #cur do if cur[i] == desired then same = same + 1 end end
	if same >= 3 then return false end
	if Ability.IsCastable(orbs[desired], NPC.GetMana(hero)) then
		Ability.CastNoTarget(orbs[desired], false, false, true, tag or "dc_inv_orb")
		invoker_mem.last_orb_at = t
		return true
	end
	return false
end

function fight.invoker_fast_tick(hero, tag, push)
	if not hero or not Entity.IsAlive(hero) then return false end
	local hname = (NPC.GetUnitName(hero) or ""):lower()
	if not hname:find("invoker", 1, true) then return false end
	local t = GameRules.GetGameTime()
	inv_touch(Entity.GetIndex(hero), t)
	local want = invoker_mem.want
	if not want then return false end
	local function fail_want(reason)
		local d_c, f_c = inv_slots(hero)
		local iab = inv_get_invoke(hero)
		local inm = iab and Ability.GetName(iab) or "nil"
		local ok_cd, icd = false, -1
		local ok_ca, ica = false, false
		if iab then
			ok_cd, icd = pcall(Ability.GetCooldown, iab)
			ok_ca, ica = pcall(Ability.IsCastable, iab, NPC.GetMana(hero) or 0)
		end
		local bar_s = table.concat(invoker_bar(hero), "")
		log("invoker invoke FAIL:", want:gsub("^invoker_", ""), "why=" .. tostring(reason),
			"d=" .. tostring(d_c), "f=" .. tostring(f_c), "inv=" .. tostring(inm),
			"cd=" .. string.format("%.1f", ok_cd and (icd or 0) or -1), "cast=" .. tostring(ok_ca and ica), "bar=" .. bar_s)
		invoker_mem.fail_until[want] = t + ((reason == "deadline" and not invoker_mem.invoked_at) and 0.35 or 6.0)
		invoker_mem.want, invoker_mem.presses, invoker_mem.idx, invoker_mem.invoked_at, invoker_mem.orbs_done_at = nil, nil, 1, nil, nil
		invoker_mem.retries = 0
		return false
	end
	if NPC.HasState(hero, SILENCED) or NPC.IsStunned(hero) or NPC.HasState(hero, HEXED) then
		invoker_mem.want = nil
		return false
	end
	local d_c, f_c = inv_slots(hero)
	if d_c == want or f_c == want then
		invoker_mem.want, invoker_mem.presses, invoker_mem.idx, invoker_mem.invoked_at, invoker_mem.orbs_done_at = nil, nil, 1, nil, nil
		invoker_mem.retries = 0
		invoker_mem.fail_until[want] = nil
		invoker_mem.last_invoke_ok = t
		return false
	end
	if t - (invoker_mem.pending_since or 0) > 1.45 then
		return fail_want("deadline")
	end
	if t < (invoker_mem.next_at or 0) then return true end
	local orbs, lv = inv_orb_info(hero)
	local recipe = INVOKER_SPELLS[want]
	if not recipe or not inv_recipe_learned(recipe, lv) then
		invoker_mem.want = nil
		return false
	end
	local lat = inv_latency()
	if not invoker_mem.invoked_at then
		if invoker_mem.presses and invoker_mem.idx <= #invoker_mem.presses then
			local letter = invoker_mem.presses[invoker_mem.idx]
			local orb = orbs[letter]
			if orb and Ability.IsCastable(orb, NPC.GetMana(hero)) then
				Ability.CastNoTarget(orb, false, false, true, tag or "dc_inv_orb")
				invoker_mem.last_orb_at = t
				local is_last = (invoker_mem.idx == #invoker_mem.presses)
				local same_next = (not is_last) and (invoker_mem.presses[invoker_mem.idx + 1] == letter)
				invoker_mem.idx = invoker_mem.idx + 1
				invoker_mem.next_at = t + (is_last and 0.025 or (same_next and 0.036 or 0.018))
			else
				invoker_mem.next_at = t + 0.04
			end
			return true
		end
		if not invoker_bar_matches(invoker_bar(hero), recipe) then
			if not invoker_mem.orbs_done_at then
				invoker_mem.orbs_done_at = t
			end
			if t < invoker_mem.orbs_done_at + math.max(0.085, lat + 0.055) then
				return true
			end
			if (invoker_mem.retries or 0) < 2 then
				invoker_mem.retries = (invoker_mem.retries or 0) + 1
				invoker_mem.presses = invoker_presses_full(recipe)
				invoker_mem.idx = 1
				invoker_mem.orbs_done_at = nil
				invoker_mem.next_at = t
				return true
			end
			return fail_want("bar_mismatch")
		end
		local invoke_ab = inv_get_invoke(hero)
		local ok_cd, icd = false, 99
		local ok_ca, ica = false, false
		if invoke_ab then
			ok_cd, icd = pcall(Ability.GetCooldown, invoke_ab)
			ok_ca, ica = pcall(Ability.IsCastable, invoke_ab, NPC.GetMana(hero) or 0)
		end
		if not invoke_ab or not ok_cd or (icd or 0) > 0.05 or not (ok_ca and ica) then
			return fail_want("inv_uncastable")
		end
		Ability.CastNoTarget(invoke_ab, false, false, true, tag or "dc_inv")
		mark(invoke_ab)
		invoker_mem.invoked_at = t
		invoker_mem.next_at = t + math.max(0.08, lat + 0.05)
		return true
	end
	if t >= invoker_mem.invoked_at + math.max(0.32, lat * 2.5 + 0.18) then
		return fail_want("slot_timeout")
	end
	return true
end

function fight.invoker_step(hero, ctx, allow_fn)
	local hname = (NPC.GetUnitName(hero) or ""):lower()
	if not hname:find("invoker", 1, true) then return false end
	if NPC.HasState(hero, SILENCED) or NPC.IsStunned(hero) or NPC.HasState(hero, HEXED) then return false end
	local t = GameRules.GetGameTime()
	inv_touch(Entity.GetIndex(hero), t)

	if invoker_mem.want and ctx.dodge_only and ctx.hp < 0.40 and invoker_mem.want ~= "invoker_ghost_walk" then
		invoker_mem.want, invoker_mem.presses, invoker_mem.idx, invoker_mem.invoked_at, invoker_mem.orbs_done_at = nil, nil, 1, nil, nil
	end
	if invoker_mem.want then
		if fight.invoker_fast_tick(hero, ctx.tag, ctx.push) then
			return "invoke", 0.03
		end
	end

	if not ctx.dodge_only then
		inv_micro_forges(hero, ctx, t)
	end

	local _, lv = inv_orb_info(hero)
	local invoke_ab = inv_get_invoke(hero)
	local mana = NPC.GetMana(hero) or 0
	local inv_ready = false
	local inv_mana = 0
	if invoke_ab then
		local ok_cd, icd = pcall(Ability.GetCooldown, invoke_ab)
		local ok_mc, imc = pcall(Ability.GetManaCost, invoke_ab)
		local ok_ca, ica = pcall(Ability.IsCastable, invoke_ab, mana)
		inv_ready = ok_cd and (icd or 0) <= 0.05 and ok_ca and ica and not Ability.IsHidden(invoke_ab)
		inv_mana = (ok_mc and imc) or 0
	end

	local candidates = ctx.dodge_only and { "invoker_ghost_walk" } or fight.INVOKER_ALL_SPELLS
	local best_canon, best_ab, best_in_slot, best_score = nil, nil, false, -1

	for i = 1, #candidates do
		local canon = candidates[i]
		local recipe = INVOKER_SPELLS[canon]
		if recipe and not invoker_mem.cast_broken[canon] and inv_recipe_learned(recipe, lv) and inv_spell_allowed(canon, allow_fn) then
			if t >= (invoker_mem.fail_until[canon] or 0) and t - (invoker_mem.cast_at[canon] or -99) >= 0.45 then
				local ab, in_slot = inv_find_ability(hero, canon)
				local can_use = false
				if in_slot and ab then
					local ok_r, rdy = pcall(ready, hero, ab)
					if ok_r then
						can_use = rdy == true
					else
						can_use = t >= (invoker_mem.cd_until[canon] or 0) and mana >= 100
					end
				elseif inv_ready and t >= (invoker_mem.fail_until[canon] or 0) then
					if ab then
						local cd = inv_spell_cd(canon, ab, t)
						local ok_mc, mc = pcall(Ability.GetManaCost, ab)
						can_use = cd <= 0.15 and mana >= (((ok_mc and mc) or 0) + inv_mana)
					else
						can_use = false
					end
				end
				if can_use then
					local ok_eval, sc = inv_eval_cast(hero, canon, ab, ctx, false)
					if ok_eval and sc > 0 then
						local total = sc + (in_slot and 38 or 0)
						if total > best_score then
							best_canon, best_ab, best_in_slot, best_score = canon, ab, in_slot, total
						end
					end
				end
			end
		end
	end

	if not best_canon then
		if not ctx.dodge_only then
			fight.invoker_auto_orbs(hero, ctx.tag, ctx.push)
		end
		return false
	end

	if best_in_slot and best_ab then
		local fired, cp = inv_eval_cast(hero, best_canon, best_ab, ctx, true)
		if fired then
			log("invoker cast:", (best_canon:gsub("^invoker_", "")))
			return "cast", cp or 0.05
		end
		return false
	end

	local presses = inv_begin_invoke(hero, best_canon, t)
	log("invoker invoke:", best_canon:gsub("^invoker_", ""), "orbs=" .. tostring(#presses))
	fight.invoker_fast_tick(hero, ctx.tag, ctx.push)
	return "invoke", 0.03
end

function fight.invoker_pick_aghanim(hero, tag)
	if not hero or not Entity.IsAlive(hero) then return false end
	if not (NPC.GetUnitName(hero) or ""):lower():find("invoker", 1, true) then return false end
	local t = GameRules.GetGameTime()
	local hidx = Entity.GetIndex(hero)
	if invoker_mem.hero ~= hidx then inv_reset_mem(hidx) end

	local function send_choice(is_scepter, want_id, attempt)
		local s_bool = is_scepter and "true" or "false"
		local kind = is_scepter and "scepter" or "shard"
		if attempt % 3 == 1 and NetChannel and NetChannel.SendNetMessage then
			local payload = string.format('{"aghanim_id":%d,"scepter":%s,"target_entindex":%d}', want_id, s_bool, hidx)
			local ok_s, sent_s = pcall(NetChannel.SendNetMessage, "CDOTAClientMsg_ChooseAghanimUpgrade", payload)
			if ok_s and sent_s ~= false then
				log("invoker: sent ChooseAghanimUpgrade", kind, "id=" .. tostring(want_id))
				return true
			end
		elseif attempt % 3 == 2 and NetChannel and NetChannel.SendNetMessage then
			local payload = string.format('{"aghanim_id":%d,"scepter":%s}', want_id, s_bool)
			local ok_s, sent_s = pcall(NetChannel.SendNetMessage, "CDOTAClientMsg_ChooseAghanimUpgrade", payload)
			if ok_s and sent_s ~= false then
				log("invoker: sent ChooseAghanimUpgrade (default ent)", kind, "id=" .. tostring(want_id))
				return true
			end
		end
		if Panorama and Panorama.GetPanelByName and Engine and Engine.RunScript then
			local ok_h, hud = pcall(Panorama.GetPanelByName, "DotaHud", false)
			if ok_h and hud then
				local js = string.format([[
(function(){
	var hud = $.GetContextPanel();
	while (hud && hud.GetParent && hud.GetParent()) hud = hud.GetParent();
	if (!hud) return;
	function findByType(p, t) {
		if (!p) return null;
		if (p.paneltype === t) return p;
		var n = p.GetChildCount ? p.GetChildCount() : 0;
		for (var i = 0; i < n; i++) {
			var r = findByType(p.GetChild(i), t);
			if (r) return r;
		}
		return null;
	}
	function findClickable(p, d) {
		if (!p || d > 4) return null;
		if (p.paneltype === "Button" || p.paneltype === "RadioButton") return p;
		var n = p.GetChildCount ? p.GetChildCount() : 0;
		for (var i = 0; i < n; i++) {
			var r = findClickable(p.GetChild(i), d + 1);
			if (r) return r;
		}
		return null;
	}
	var picker = findByType(hud, "DOTAAghanimUpgradePicker");
	if (!picker) return;
	var c1 = "%s", c2 = "%s", showId = %d, want = %d;
	function selectAndConfirm() {
		if (!picker || !picker.IsValid || !picker.IsValid()) return;
		var list = picker.FindChildTraverse("UpgradeList");
		if (list && list.GetChildCount() > 0) {
			var idx = want;
			if (idx < 0 || idx >= list.GetChildCount()) idx = 0;
			var opt = list.GetChild(idx);
			if (opt) {
				$.DispatchEvent("Activated", opt, "mouse");
				var inner = findClickable(opt, 0);
				if (inner && inner !== opt) $.DispatchEvent("Activated", inner, "mouse");
			}
		}
		$.Schedule(0.12, function(){
			if (!picker || !picker.IsValid || !picker.IsValid()) return;
			var confirm = picker.FindChildTraverse("ConfirmButton");
			if (confirm && confirm.enabled !== false) {
				$.DispatchEvent("Activated", confirm, "mouse");
			}
			$.DispatchEvent("DOTAAghanimConfirmUpgrade", picker);
		});
	}
	if (!picker.BHasClass("ShowPicker")) {
		var aghs = findByType(hud, "DOTAAghsStatusDisplay");
		var btn = aghs && (aghs.FindChildTraverse(c1) || aghs.FindChildTraverse(c2));
		if (btn) $.DispatchEvent("Activated", btn, "mouse");
		else $.DispatchEvent("DOTAAghanimShowUpgradePicker", picker, showId);
		$.Schedule(0.16, selectAndConfirm);
	} else {
		selectAndConfirm();
	}
})();]],
					is_scepter and "AghsStatusScepterContainer" or "AghsStatusShardContainer",
					is_scepter and "ScepterContainer" or "ShardContainer",
					is_scepter and 1 or 0,
					want_id - 1
				)
				if pcall(Engine.RunScript, js, hud) then
					log("invoker: triggered DOTAAghanimUpgradePicker UI", kind, "id=" .. tostring(want_id))
					return true
				end
			end
		end
		return false
	end

	local function field_set(name)
		local ok_f, uid = pcall(Entity.GetField, hero, name)
		local has_field = ok_f and type(uid) == "number"
		return has_field and uid > 0, has_field
	end

	local function shard_step()
		local m = invoker_mem
		if m.shard_done or t < m.shard_next_t then return false end
		m.shard_next_t = t + 0.35
		local shard, slot
		for i = 0, 5 do
			local item = NPC.GetItemByIndex(hero, i)
			local name = item and Ability.GetName(item)
			if name == "item_aghanims_shard" or name == "item_aghanims_shard_roshan" then
				shard, slot = item, i
				break
			end
		end
		local consumed = NPC.HasModifier(hero, "modifier_item_aghanims_shard_consumed")
		if not shard and not consumed and not (NPC.HasShard and NPC.HasShard(hero))
			and not NPC.HasModifier(hero, "modifier_item_aghanims_shard") then return false end
		local already, known = field_set("m_nShardUpgradeID")
		if already then
			m.shard_done = true
			if m.shard_tries > 0 or m.shard_casts > 0 then log("invoker: shard upgrade confirmed") end
			return false
		end
		if shard and not consumed then
			local idx = Entity.GetIndex(shard)
			if m.shard_item ~= idx then
				m.shard_item, m.shard_casts, m.shard_retry, m.shard_tries = idx, 0, 0, 0
			end
			local beh = Ability.GetBehavior(shard, false) or Ability.GetBehavior(shard) or 0
			local kind
			if not has(beh, B_PASSIVE) then
				kind = has(beh, B_UNIT) and "unit" or (has(beh, B_NO_TARGET) and "none" or nil)
			end
			if kind and t >= m.shard_retry then
				if Ability.IsHidden(shard) or (Ability.IsActivated and not Ability.IsActivated(shard)) or Ability.IsInAbilityPhase(shard)
					or not Ability.IsCastable(shard, NPC.GetMana(hero)) then return false end
				local delay = math.max(0.12, (Ability.GetCastPoint(shard) or 0) + 0.08)
				local sent, result
				if kind == "unit" then
					sent, result = pcall(Ability.CastTarget, shard, hero, false, false, true, tag)
				else
					sent, result = pcall(Ability.CastNoTarget, shard, false, false, true, tag)
				end
				m.shard_casts = m.shard_casts + 1
				m.shard_retry = t + (m.shard_casts < 3 and 2.5 or 12)
				local accepted = sent and result ~= false
				log("invoker: shard", "slot=" .. slot, kind, accepted and "requested" or "rejected")
				if accepted then
					m.shard_next_t = t + math.max(0.6, delay)
					return true, delay
				end
				m.shard_next_t = m.shard_retry
				return false
			end
			if kind then return false end
		end
		if not known and m.shard_tries >= 6 then return false end
		m.shard_tries = m.shard_tries + 1
		m.shard_next_t = t + (m.shard_tries <= 6 and 1.1 or 8)
		return send_choice(false, 2, m.shard_tries)
	end

	if invoker_mem.want or NPC.HasState(hero, HEXED) or NPC.HasState(hero, MUTED) then return false end
	local requested, delay = shard_step()
	if requested then return true, delay end

	if not invoker_mem.scepter_done then
		local has_scepter = NPC.HasScepter(hero)
			or NPC.GetItem(hero, "item_ultimate_scepter", true) ~= nil
			or NPC.GetItem(hero, "item_ultimate_scepter_2", true) ~= nil
			or NPC.HasModifier(hero, "modifier_item_ultimate_scepter")
			or NPC.HasModifier(hero, "modifier_item_ultimate_scepter_consumed")
			or NPC.HasModifier(hero, "modifier_item_ultimate_scepter_roshan")
		if has_scepter then
			local already, has_field = field_set("m_nScepterUpgradeID")
			if already then
				invoker_mem.scepter_done = true
				if (invoker_mem.scepter_tries or 0) > 0 then log("invoker: scepter upgrade confirmed") end
			elseif not has_field and (invoker_mem.scepter_tries or 0) >= 6 then
				invoker_mem.scepter_done = true
			elseif t >= (invoker_mem.scepter_next_t or 0) then
				invoker_mem.scepter_tries = (invoker_mem.scepter_tries or 0) + 1
				invoker_mem.scepter_next_t = t + (invoker_mem.scepter_tries <= 6 and 1.1 or 8.0)
				send_choice(true, NPC.HasModifier(hero, "modifier_item_dark_carnival_relic_solar_mirror") and 3 or 2, invoker_mem.scepter_tries)
				return true
			end
		else
			invoker_mem.scepter_tries, invoker_mem.scepter_next_t = 0, 0
		end
	end

	return false
end

function fight.kotl_check_release(hero, units, tag, push, danger_fn)
	if not hero or not Entity.IsAlive(hero) then return false end
	local hname = (NPC.GetUnitName(hero) or ""):lower()
	if not hname:find("keeper_of_the_light", 1, true) then return false end
	if not NPC.IsChannellingAbility(hero) then return false end
	local rel = NPC.GetAbility(hero, "keeper_of_the_light_illuminate_end")
	if not rel or Ability.IsHidden(rel) then
		rel = NPC.GetAbility(hero, "keeper_of_the_light_spirit_form_illuminate_end")
	end
	if not rel or Ability.IsHidden(rel) or not ready(hero, rel) then return false end
	local hx, hy = origin(hero)
	local hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
	local in_hazard = danger_fn and (danger_fn(hx, hy) or 0) > 0
	local swarmed = false
	if hp < 0.58 and units then
		for i = 1, #units do
			if dist(hx, hy, units[i].x, units[i].y) <= 270 then swarmed = true; break end
		end
	end
	if in_hazard or swarmed then
		if Ability.CastNoTarget(rel, false, push == true, true, tag or "dc_kotl") == false then return false end
		mark(rel)
		return true
	end
	return false
end

local bex_mem = { last_seen = 0, engorge_spit_at = 0, shriek_t = 0, shriek_dx = 0, shriek_dy = 0, shriek_mass = false }

local function bex_is_boss(u)
	if not u then return false end
	if u.hero then return true end
	if NPC.IsBoss and NPC.IsBoss(u.npc) then return true end
	local un = u.name
	if un and (un:find("_automaton$") or un:find("cogliacci", 1, true) or un:find("_boss_", 1, true)) then
		return true
	end
	return false
end

local function bex_unit_hp(u)
	local uhp = u.hp or 0
	local upct = uhp / math.max(1, Entity.GetMaxHealth(u.npc) or 1)
	return uhp, upct, bex_is_boss(u)
end

local function bex_get_ab(hero, base)
	return NPC.GetAbility(hero, base) or NPC.GetAbility(hero, base .. "_dc")
end

local function bex_in_mass(hero)
	local eng = bex_get_ab(hero, "bex_engorge")
	if eng and (Ability.GetLevel(eng) or 0) > 0 and not Ability.IsHidden(eng) then
		return true
	end
	for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
		local mn = (Modifier.GetName(m) or ""):lower()
		if mn:find("howling", 1, true) then return true end
	end
	return false
end

local function bex_is_mad(npc)
	return NPC.HasModifier(npc, "modifier_bex_madness_mad")
		or NPC.HasModifier(npc, "modifier_bex_mad")
		or NPC.HasModifier(npc, "modifier_bex_mouth_of_madness_mad")
end

local function bex_allowed(ab, base, allow_fn)
	local nm = ab and Ability.GetName(ab) or base
	if allow_fn then
		if allow_fn(nm) == false or allow_fn(base) == false then return false end
		return true
	end
	return fight.spell_on(nm) and (nm == base or fight.spell_on(base))
end

local function bex_width(along)
	local f = math.max(0, math.min(1, along / (bex_mem.range or 1100)))
	return (bex_mem.w0 or 80) * (1 - f) + (bex_mem.w1 or 300) * f
end

function fight.bex_check_shriek_stop(hero, units, tag, push, danger_fn)
	if not hero or not Entity.IsAlive(hero) then return false end
	local hname = (NPC.GetUnitName(hero) or ""):lower()
	if not hname:find("bex", 1, true) then return false end
	if not NPC.IsChannellingAbility(hero) then return false end
	local stop = bex_get_ab(hero, "bex_shriek_stop")
	if not stop or Ability.IsHidden(stop) or not ready(hero, stop) then return false end
	local hx, hy = origin(hero)
	local hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
	local in_hazard = danger_fn and (danger_fn(hx, hy) or 0) > 0
	if hp <= 0.26 or in_hazard then
		Ability.CastNoTarget(stop, false, push == true, true, tag or "dc_bex")
		mark(stop)
		log("bex: shriek_stop (danger/low hp=" .. string.format("%.0f%%", hp * 100) .. ")")
		return true
	end
	local dt = GameRules.GetGameTime() - (bex_mem.shriek_t or 0)
	if dt >= 0 and dt < 0.35 then return false end
	local mass_now = bex_in_mass(hero) or bex_mem.shriek_mass
	local cnt = 0
	if units then
		if mass_now then
			for i = 1, #units do
				local u = units[i]
				if not u.immune and dist(hx, hy, u.x, u.y) <= 570 then cnt = cnt + 1 end
			end
		else
			local fdx, fdy = 0, 0
			local ok_r, rot = pcall(Entity.GetRotation, hero)
			if ok_r and rot and rot.GetForward then
				local ok_f, fwd = pcall(rot.GetForward, rot)
				if ok_f and fwd then
					local fl = math.sqrt((fwd.x or 0) * (fwd.x or 0) + (fwd.y or 0) * (fwd.y or 0))
					if fl > 0.01 then fdx, fdy = fwd.x / fl, fwd.y / fl end
				end
			end
			if fdx == 0 and fdy == 0 then
				fdx, fdy = bex_mem.shriek_dx or 0, bex_mem.shriek_dy or 0
			end
			local has_dir = (fdx ~= 0 or fdy ~= 0)
			for i = 1, #units do
				local u = units[i]
				if not u.immune then
					local rx, ry = u.x - hx, u.y - hy
					local d = math.sqrt(rx * rx + ry * ry)
					if d <= (bex_mem.range or 1100) + 32 then
						if not has_dir or d <= 85 then
							cnt = cnt + 1
						else
							local along = rx * fdx + ry * fdy
							local side = math.abs(rx * fdy - ry * fdx)
							if along >= 0 and side <= bex_width(along) + (u.hull or 24) * 0.5 then
								cnt = cnt + 1
							end
						end
					end
				end
			end
		end
	end
	if cnt == 0 then
		Ability.CastNoTarget(stop, false, push == true, true, tag or "dc_bex")
		mark(stop)
		log("bex: shriek_stop (cnt=0 hp=" .. string.format("%.0f%%", hp * 100) .. ")")
		return true
	end
	return false
end

function fight.bex_step(hero, ctx, allow_fn)
	local hname = (NPC.GetUnitName(hero) or ""):lower()
	if not hname:find("bex", 1, true) then return false end
	if ctx.dodge_only or not ctx.units or #ctx.units == 0 then return false end
	if NPC.HasState(hero, SILENCED) or NPC.IsStunned(hero) or NPC.HasState(hero, HEXED) then return false end
	local t = GameRules.GetGameTime()
	if bex_mem.last_seen > t + 30 then
		bex_mem.engorge_spit_at, bex_mem.shriek_t, bex_mem.shriek_dx, bex_mem.shriek_dy, bex_mem.shriek_mass = 0, 0, 0, 0, false
	end
	bex_mem.last_seen = t

	local hx, hy = origin(hero)
	local hz = Entity.GetAbsOrigin(hero).z
	local units = ctx.units
	local bonus = NPC.GetCastRangeBonus(hero) or 0
	local push = ctx.push == true
	local mass = bex_in_mass(hero)
	local cp_cap = ctx.max_cast_point
	local ready = function(h, ab)
		return ready(h, ab) and not (cp_cap and fight.cast_delay(ab, 0) > cp_cap)
	end

	local function count_in(px, py, rad)
		local n, score = 0, 0
		for i = 1, #units do
			if dist(px, py, units[i].x, units[i].y) <= rad then
				n = n + 1
				score = score + (units[i].weight or 1)
			end
		end
		return n, score
	end

	local grasp = bex_get_ab(hero, "bex_eldritch_grasp")
	if grasp and bex_allowed(grasp, "bex_eldritch_grasp", allow_fn) and ready(hero, grasp) then
		local glvl = math.max(1, math.min(4, Ability.GetLevel(grasp) or 1))
		local grab_r = ({425, 475, 525, 575})[glvl] or 575
		local cr = math.max(Ability.GetCastRange(grasp) or 700, 700) + bonus
		local anchor, best_n, best_sc = hero, count_in(hx, hy, grab_r)
		local team = Entity.GetTeamNum(hero)
		local ok_r, allies = pcall(Heroes.InRadius, Vector(hx, hy, hz), cr + 25, team, Enum.TeamType.TEAM_FRIEND, true, true)
		if ok_r and type(allies) == "table" then
			for i = 1, #allies do
				local a = allies[i]
				if a ~= hero and Entity.IsAlive(a) and not NPC.IsIllusion(a) then
					local ap = Entity.GetAbsOrigin(a)
					if dist(hx, hy, ap.x, ap.y) <= cr + 25 then
						local n, sc = count_in(ap.x, ap.y, grab_r)
						if sc > best_sc then anchor, best_n, best_sc = a, n, sc end
					end
				end
			end
		end
		if best_n >= 2 or best_sc >= 2.5 or (best_n >= 1 and ctx.big) then
			Ability.CastTarget(grasp, anchor, false, push, true, ctx.tag)
			mark(grasp)
			return "cast", fight.cast_delay(grasp, 0.2)
		end
	end

	local tendril = bex_get_ab(hero, "bex_tendril")
	if tendril and bex_allowed(tendril, "bex_tendril", allow_fn) and ready(hero, tendril) then
		local tr = math.max(Ability.GetCastRange(tendril) or 900, 900) + bonus
		local b = Ability.GetBehavior(tendril, false) or Ability.GetBehavior(tendril) or 0
		local u = fight.best_unit(hx, hy, units, tr, 0, ctx.focus, true, nil, has(b, B_POINT) and not has(b, B_NO_TARGET))
		if u and dist(hx, hy, u.x, u.y) <= tr + 40 then
			if has(b, B_POINT) and not has(b, B_NO_TARGET) then
				Ability.CastPosition(tendril, Vector(u.x, u.y, u.z or hz), false, push, true, ctx.tag)
			elseif has(b, B_UNIT) and not has(b, B_NO_TARGET) then
				Ability.CastTarget(tendril, u.npc, false, push, true, ctx.tag)
			else
				Ability.CastNoTarget(tendril, false, push, true, ctx.tag)
			end
			mark(tendril)
			return "cast", fight.cast_delay(tendril, 0.2)
		end
	end

	local horrors = bex_get_ab(hero, "bex_cosmic_horrors")
	if horrors and bex_allowed(horrors, "bex_cosmic_horrors", allow_fn) and ready(hero, horrors) then
		local hr = math.max(Ability.GetCastRange(horrors) or 800, 750) + bonus
		local x, y, sc, hits = fight.best_circle(hx, hy, units, 275, hr, fight.cast_delay(horrors, 0.2), ctx.focus)
		if x and (hits >= 2 or sc >= 2.2 or (hits >= 1 and (ctx.big or ctx.mana >= 0.35))) then
			Ability.CastPosition(horrors, Vector(x, y, hz), false, push, true, ctx.tag)
			mark(horrors)
			return "cast", fight.cast_delay(horrors, 0.2)
		end
	end

	if not mass then
		local ult = bex_get_ab(hero, "bex_howling_mass")
		if ult and bex_allowed(ult, "bex_howling_mass", allow_fn) and ready(hero, ult) then
			local r_ult = special(ult, {"damage_radius", "radius", "area_of_effect"})
			local n_ult, sc_ult = count_in(hx, hy, r_ult > 0 and r_ult or 250)
			if (n_ult >= 3 or (n_ult >= 1 and (ctx.heroes or 0) >= 1) or (n_ult >= 1 and sc_ult >= 3.0)) and precious_ok(ctx) then
				Ability.CastNoTarget(ult, false, push, true, ctx.tag)
				mark(ult)
				return "cast", fight.cast_delay(ult, 0.2) + 0.45
			end
		end
	end

	local shriek = bex_get_ab(hero, "bex_shriek")
	if shriek and bex_allowed(shriek, "bex_shriek", allow_fn) and ready(hero, shriek) then
		local b = Ability.GetBehavior(shriek, false) or Ability.GetBehavior(shriek) or 0
		if mass or (has(b, B_NO_TARGET) and not has(b, B_POINT)) then
			local cnt, solid, bosses, elites, max_elite_hp = 0, 0, 0, 0, 0
			for i = 1, #units do
				local u = units[i]
				if not u.immune and dist(hx, hy, u.x, u.y) <= 540 then
					local uhp, upct, is_b = bex_unit_hp(u)
					cnt = cnt + 1
					if is_b or uhp >= 220 or upct >= 0.35 then solid = solid + 1 end
					if is_b and (uhp >= 350 or upct >= 0.15) then
						bosses = bosses + 1
					elseif u.big and not is_b and (uhp >= 450 or upct >= 0.25) then
						elites = elites + 1
						if uhp > max_elite_hp then max_elite_hp = uhp end
					end
				end
			end
			local ok_mass = bosses >= 1
				or (cnt >= 3 and solid >= 2)
				or (elites >= 1 and (cnt >= 2 or max_elite_hp >= 1200))
			if ok_mass then
				bex_mem.shriek_t = t
				bex_mem.shriek_dx, bex_mem.shriek_dy = 0, 0
				bex_mem.shriek_mass = true
				Ability.CastNoTarget(shriek, false, push, true, ctx.tag)
				mark(shriek)
				return "cast", fight.cast_delay(shriek, 0.2)
			end
		else
			local my_hp = ctx.hp or 1
			if my_hp > 0.28 and (my_hp > 0.36 or not ctx.kiting) then
				local sr = Ability.GetCastRange(shriek) or 0
				if sr <= 0 then sr = 1100 end
				local eff_len = sr
				local w0, w1 = special(shriek, {"projectile_width_start"}), special(shriek, {"projectile_width_end"})
				bex_mem.range, bex_mem.w0, bex_mem.w1 = sr, w0 > 0 and w0 or 80, w1 > 0 and w1 or 300
				local half_w = 0
				local speed = special(shriek, {"projectile_speed"})
				local cp = fight.cast_delay(shriek, 0.3)
				local max_r2 = (eff_len + 100) * (eff_len + 100)
				local pxs, pys, hws, u_solid, u_boss, u_elite, u_locked = {}, {}, {}, {}, {}, {}, {}
				local m, cx, cy = 0, 0, 0
				for i = 1, #units do
					local u = units[i]
					if not u.immune then
						local ux, uy = u.x - hx, u.y - hy
						if (ux * ux + uy * uy) <= max_r2 then
							local lead = math.min(0.85, cp + math.sqrt(ux * ux + uy * uy) / (speed > 0 and speed or 1500))
							local px = u.x + (u.vx or 0) * lead
							local py = u.y + (u.vy or 0) * lead
							local uhp, upct, is_b = bex_unit_hp(u)
							m = m + 1
							pxs[m], pys[m] = px, py
							hws[m] = half_w + (u.hull or 24) * 0.5
							u_solid[m] = is_b or uhp >= 220 or upct >= 0.35
							u_boss[m] = is_b and (uhp >= 350 or upct >= 0.15)
							u_elite[m] = (not is_b) and u.big and (uhp >= 450 or upct >= 0.25)
							u_locked[m] = disabled(u.npc) or bex_is_mad(u.npc)
							cx, cy = cx + px, cy + py
						end
					end
				end
				if m > 0 then
					local cands = m
					if m >= 2 then
						cands = m + 1
						pxs[cands], pys[cands] = cx / m, cy / m
					end
					local best_sc, best_dx, best_dy = -1, 0, 0
					local best_hits, best_solid, best_bosses, best_elites = 0, 0, 0, 0
					local seen_bin = {}
					for i = 1, cands do
						local rdx, rdy = pxs[i] - hx, pys[i] - hy
						local d = math.sqrt(rdx * rdx + rdy * rdy)
						if d > 1 and d <= sr then
							local bin = math.floor(math.atan(rdy, rdx) * 18)
							if i == cands or not seen_bin[bin] then
								seen_bin[bin] = true
								local dx, dy = rdx / d, rdy / d
								local sc, hits, solid, bosses, elites = 0, 0, 0, 0, 0
								for j = 1, m do
									local rx, ry = pxs[j] - hx, pys[j] - hy
									local along = rx * dx + ry * dy
									if along >= 0 and along <= eff_len then
										local side = math.abs(rx * dy - ry * dx)
										local hw = bex_width(along) + hws[j]
										if side <= hw then
											hits = hits + 1
											local w = u_solid[j] and 2.0 or 0.4
											if u_solid[j] then solid = solid + 1 end
											if u_boss[j] then
												bosses = bosses + 1
												w = w + 5.0
											elseif u_elite[j] then
												elites = elites + 1
												w = w + 2.0
											end
											w = w + (1 - side / hw) * 0.45
											if along <= eff_len * 0.82 then w = w + 0.35 end
											if u_locked[j] then w = w + 0.6 end
											sc = sc + w
										end
									end
								end
								if sc > best_sc then
									best_sc, best_dx, best_dy = sc, dx, dy
									best_hits, best_solid, best_bosses, best_elites = hits, solid, bosses, elites
								end
							end
						end
					end
					local ok_beam = best_bosses >= 1
						or (best_hits >= 4 and best_solid >= 2)
						or (best_hits >= 3 and best_solid >= 3)
						or (best_elites >= 1 and best_hits >= 2 and best_solid >= 2)
					if ok_beam and best_sc > 0 then
						local aim_d = math.min(500, eff_len)
						bex_mem.shriek_t = t
						bex_mem.shriek_dx, bex_mem.shriek_dy = best_dx, best_dy
						bex_mem.shriek_mass = false
						Ability.CastPosition(shriek, Vector(hx + best_dx * aim_d, hy + best_dy * aim_d, hz), false, push, true, ctx.tag)
						mark(shriek)
						return "cast", fight.cast_delay(shriek, 0.2)
					end
				end
			end
		end
	end

	if mass then
		local eng = bex_get_ab(hero, "bex_engorge")
		if eng and bex_allowed(eng, "bex_engorge", allow_fn) and ready(hero, eng) then
			local near_e = {}
			for i = 1, #units do
				if dist(hx, hy, units[i].x, units[i].y) <= 360 then
					near_e[#near_e + 1] = units[i]
				end
			end
			local ok_eat = #near_e >= 2
			if #near_e == 1 then
				local u = near_e[1]
				local uhp_pct = (u.hp or 0) / math.max(1, Entity.GetMaxHealth(u.npc) or 1)
				ok_eat = (u.hero or u.big) and uhp_pct > 0.22
			end
			if ok_eat then
				Ability.CastNoTarget(eng, false, push, true, ctx.tag)
				mark(eng)
				return "cast", fight.cast_delay(eng, 0.15)
			end
		end
	end

	return false
end

fight.bex_is_mad = bex_is_mad

fight._reset_brains = function()
	inv_reset_mem(0)
	bex_mem.last_seen, bex_mem.engorge_spit_at, bex_mem.shriek_t, bex_mem.shriek_dx, bex_mem.shriek_dy, bex_mem.shriek_mass = 0, 0, 0, 0, 0, false
	shell_mem.self_at, shell_mem.ally, shell_mem.last_seen = -99, {}, 0
end

function fight.refresh_followup(ctx, ab)
	if not ctx then return true end
	if type(ctx.enabled) == "function" and not ctx.enabled(ab) then return false end
	if ctx.boss_fight and ctx.boss_u and fight.boss_available and not fight.boss_available(ctx.boss_u) then return false end
	return not (ctx.kiting or ctx.exit_rush or ctx.dodge_only)
end

local function refresh_worth(hero, item, ctx)
	local left = (NPC.GetMana(hero) or 0) - (item and Ability.GetManaCost(item) or 0)
	for i = 0, 5 do
		local ab = NPC.GetAbilityByIndex(hero, i)
		if ab and Ability.IsUltimate(ab) and Ability.GetLevel(ab) > 0 and not Ability.IsHidden(ab) and Ability.GetCooldown(ab) > 10
			and left >= (Ability.GetManaCost(ab) or 0) and fight.refresh_followup(ctx, ab) then return true end
	end
	return false
end

local PANIC_DMG_KEYS = {"damage", "total_damage", "blast_damage", "impact_damage", "stun_damage", "base_damage", "wave_damage", "explosion_damage", "nova_damage", "damage_min"}

local function panic_damage(ab)
	local ok, v = pcall(Ability.GetDamage, ab)
	local d = (ok and type(v) == "number") and v or 0
	if d <= 0 then d = special(ab, PANIC_DMG_KEYS) end
	return d
end

local function panic_mult(dtype, npc)
	if dtype == 4 then return 1 end
	if dtype == 1 then return NPC.GetArmorDamageMultiplier(npc) or 1 end
	return NPC.GetMagicalArmorDamageMultiplier(npc) or 1
end

local function seg_dist(px, py, ax, ay, bx, by)
	local vx, vy = bx - ax, by - ay
	local l2 = vx * vx + vy * vy
	if l2 < 1 then return dist(px, py, ax, ay) end
	local k = ((px - ax) * vx + (py - ay) * vy) / l2
	k = k < 0 and 0 or (k > 1 and 1 or k)
	return dist(px, py, ax + vx * k, ay + vy * k)
end
fight.seg_dist = seg_dist

local function panic_eval(units, hit, dmg, dtype, hx, hy, ex, ey, delay)
	local t_lead = math.min(delay or 0, 1.2)
	local kills, hits, lane, lane_kills, victims = 0, 0, 0, 0, nil
	for i = 1, #units do
		local u = units[i]
		local px, py = u.x + (u.vx or 0) * t_lead, u.y + (u.vy or 0) * t_lead
		if hit(px, py, u) then
			hits = hits + 1
			local in_lane = ex ~= nil and seg_dist(u.x, u.y, hx, hy, ex, ey) < 280
			if in_lane then lane = lane + 1 end
			local shielded = u.immune and dtype ~= 1 and dtype ~= 4
			if dmg > 0 and not shielded and (u.hp or math.huge) <= dmg * panic_mult(dtype, u.npc) then
				kills = kills + 1
				victims = victims or {}
				victims[u.npc] = true
				if in_lane then lane_kills = lane_kills + 1 end
			end
		end
	end
	return lane_kills * 5 + kills * 3 + lane * 1.2 + hits * 0.6, kills, hits, victims
end

function fight.panic_plan(ability, ctx, ex, ey)
	local hero = ctx.hero
	if NPC.HasState(hero, SILENCED) or not ready(hero, ability) then return nil end
	local info = fight.spell_info(ability)
	if not info then return nil end
	local kind = info.kind
	if kind ~= "around" and kind ~= "ground" and kind ~= "line" then return nil end
	local units = ctx.units
	if #units == 0 then return nil end
	local hx, hy = origin(hero)
	local dmg = panic_damage(ability)
	local ok_t, dtype = pcall(Ability.GetDamageType, ability)
	dtype = (ok_t and type(dtype) == "number") and dtype or 2
	local delay = info.delay or 0
	local best
	local mhp0 = Entity.GetMaxHealth(hero) or 0
	local low = mhp0 > 0 and (Entity.GetHealth(hero) or 0) / mhp0 < 0.3
	local function try(score, kills, hits, victims, x, y)
		if hits > 0 and not (low and (kills or 0) < 1) and (not best or score > best.score) then
			best = {score = score, kills = kills, hits = hits, victims = victims, x = x, y = y, kind = kind, ab = ability}
		end
	end
	if kind == "around" then
		local r = math.max(info.radius or 0, 150)
		local s, k, h, victims = panic_eval(units, function(px, py, u) return dist(px, py, hx, hy) <= r + (u.hull or 24) * 0.5 end, dmg, dtype, hx, hy, ex, ey, delay)
		try(s, k, h, victims, hx, hy)
	elseif kind == "ground" then
		local r = math.max(info.radius or 0, 150)
		local rng = math.max((info.range or 0) + (NPC.GetCastRangeBonus(hero) or 0), 200)
		local cands = {}
		local bx, by = fight.best_circle(hx, hy, units, r, rng, delay, ctx.focus)
		if bx then cands[#cands + 1] = {bx, by} end
		for i = 1, math.min(#units, 24) do
			local u = units[i]
			local d = dist(hx, hy, u.x, u.y)
			if d <= rng + r and d > 1 then
				local k = d > rng and rng / d or 1
				cands[#cands + 1] = {hx + (u.x - hx) * k, hy + (u.y - hy) * k}
			end
		end
		if ex then
			local d = dist(hx, hy, ex, ey)
			if d > 1 then
				local k = math.min(rng, d, r + 120) / d
				cands[#cands + 1] = {hx + (ex - hx) * k, hy + (ey - hy) * k}
			end
		end
		for _, c in ipairs(cands) do
			local cx, cy = c[1], c[2]
			local s, k, h, victims = panic_eval(units, function(px, py, u) return dist(px, py, cx, cy) <= r + (u.hull or 24) * 0.5 end, dmg, dtype, hx, hy, ex, ey, delay)
			try(s, k, h, victims, cx, cy)
		end
	else
		local w = math.max(info.width or 0, 100)
		local len = math.max(info.length or 0, info.range or 0, 400)
		local cr = math.max((info.range or 0) + (NPC.GetCastRangeBonus(hero) or 0), 200)
		local dirs = {}
		for i = 1, math.min(#units, 24) do
			local u = units[i]
			if dist(hx, hy, u.x, u.y) <= len + 100 then dirs[#dirs + 1] = math.atan(u.y - hy, u.x - hx) end
		end
		if ex then dirs[#dirs + 1] = math.atan(ey - hy, ex - hx) end
		for _, ang in ipairs(dirs) do
			local ca, sa = math.cos(ang), math.sin(ang)
			local tx, ty = hx + ca * len, hy + sa * len
			local s, k, h, victims = panic_eval(units, function(px, py, u) return seg_dist(px, py, hx, hy, tx, ty) <= w * 0.5 + (u.hull or 24) * 0.5 end, dmg, dtype, hx, hy, ex, ey, delay)
			local reach = math.min(cr, len)
			try(s, k, h, victims, hx + ca * reach, hy + sa * reach)
		end
	end
	return best
end

function fight.panic_fire(plan, ctx)
	local ab = plan.ab
	if plan.kind == "around" then
		Ability.CastNoTarget(ab, false, ctx.push == true, true, ctx.tag)
		mark(ab)
		return true
	end
	return cast_point(ab, plan.x, plan.y, ctx)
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
	return best
end

fight._receipts = fight._receipts or {}

function fight.item_receipt_id(it, target)
	local name = Ability.GetName(it)
	if name == "item_mjollnir" or name == "item_dc_mjollnir" then return -1 - Entity.GetIndex(target) end
	return Entity.GetIndex(it) * 65536 + Entity.GetIndex(target)
end

function fight.item_receipt(item, target, duration)
	return {item = item, unit = target, at = GameRules.GetGameTime(), duration = duration,
		count = item_charges(item), cooldown = Ability.GetCooldown(item) or 0}
end

function fight.item_active_on(unit, item)
	local key = fight.item_receipt_id(item, unit)
	local row = fight._receipts[key]
	if fight.item_buff_active(unit, item) then
		if row then fight._receipts[key] = nil end
		return true
	end
	if not row or row.unit ~= unit or (key >= 0 and row.item ~= item) then return false end
	local dt = GameRules.GetGameTime() - row.at
	if dt < 0 or dt >= row.duration then fight._receipts[key] = nil return false end
	if row.spent then return true end
	if Entity.IsEntity(row.item)
		and ((Ability.GetCooldown(row.item) or 0) > row.cooldown + 0.05 or item_charges(row.item) < row.count) then
		row.spent = true
		return true
	end
	if dt < 0.7 then return true end
	fight._receipts[key] = nil
	return false
end

function fight.item_sprint(item, beh, ctx)
	local hero = ctx.hero
	if not has(beh, B_NO_TARGET) or has(beh, B_UNIT) or has(beh, B_POINT) or has(beh, B_TOGGLE)
		or (not has(beh, 2048) and (Ability.GetCastPoint and Ability.GetCastPoint(item) or 0) > 0)
		or ctx.in_airlock or NPC.IsStunned(hero)
		or (not ctx.sprint_move and #ctx.units == 0 and not NPC.IsRunning(hero) and not NPC.IsAttacking(hero))
		or fight.item_active_on(hero, item) or fight.busy(hero) then return false end
	local duration = special(item, {"sprint_duration", "duration", "active_duration"})
	local row = fight.item_receipt(item, hero, duration > 0 and duration or 4)
	if Ability.CastNoTarget(item, false, ctx.push == true, true, ctx.tag) == false then return false end
	fight._receipts[fight.item_receipt_id(item, hero)] = row
	mark(item)
	return true
end

function fight.static_charge(item, beh, ctx)
	if not has(beh, B_UNIT) or ctx.dodge_only or ctx.exit_rush then return false end
	local hero, t = ctx.hero, GameRules.GetGameTime()
	local hx, hy = origin(hero)
	local range = Ability.GetCastRange(item) or 0
	range = (range > 0 and range or 800) + (NPC.GetCastRangeBonus(hero) or 0)
	local team = Entity.GetTeamNum(hero)
	local cands, by_id = {}, {}
	local function consider(a)
		if not (a and Entity.IsEntity(a) and Entity.IsAlive(a)) or Entity.IsDormant(a) or Entity.GetTeamNum(a) ~= team
			or NPC.IsIllusion(a) or NPC.HasState(a, INVULNERABLE) or NPC.HasState(a, OUT_OF_GAME) then return end
		local id = Entity.GetIndex(a)
		if by_id[id] then return end
		local x, y = origin(a)
		local c = {npc = a, x = x, y = y, blocked = dist(hx, hy, x, y) > range or fight.item_active_on(a, item), score = 0}
		cands[#cands + 1] = c
		by_id[id] = c
	end
	consider(hero)
	for _, a in ipairs(fight.heroes()) do
		if a ~= hero then consider(a) end
	end
	local sh = __require("assets.dc_shared")
	sh.static_watch = t + 2
	local confirmed = sh.static_hits
	if confirmed then
		for id, hit in pairs(confirmed) do
			if t < hit.at or t - hit.at > 0.9 then
				confirmed[id] = nil
			else
				local c = by_id[hit.target_id]
				if c and c.npc == hit.unit then c.score = c.score + 13 end
			end
		end
	end
	for _, u in ipairs(ctx.units) do
		local e = u.npc
		local hit = e and confirmed and confirmed[Entity.GetIndex(e)]
		if e and Entity.IsEntity(e) and Entity.IsAlive(e) and not Entity.IsDormant(e) and u.x and u.y and not (hit and hit.source == e) then
			local attacking = NPC.IsAttacking(e)
			local reach = math.min(1200, math.max(145, NPC.GetAttackRange(e) or 0)) + 72
			local fx, fy
			if attacking then
				local ok, rot = pcall(Entity.GetRotation, e)
				if ok and rot and rot.GetForward then
					local okf, f = pcall(rot.GetForward, rot)
					if okf and f then fx, fy = f.x, f.y end
				end
			end
			local victim, conf, value
			for _, a in ipairs(cands) do
				local dx, dy = a.x - u.x, a.y - u.y
				local d = math.sqrt(dx * dx + dy * dy)
				if d <= reach + 80 then
					local dot = (not fx or d < 5) and 1 or (dx * fx + dy * fy) / d
					local closing = (u.vx or 0) * dx + (u.vy or 0) * dy > 65 * d
					local strength
					if attacking and d <= reach and dot >= 0.76 then
						strength = 10
					elseif not attacking and (d <= math.min(335, reach) or closing) then
						strength = 2.8
					end
					if strength then
						local w = strength + dot * 3 - d / reach + (closing and 0.3 or 0)
						if not conf or w > conf then victim, conf, value = a, w, strength end
					end
				end
			end
			if victim then victim.score = victim.score + value * ((u.big or u.hero) and 1.65 or 1) end
		end
	end
	local pick, high
	for _, a in ipairs(cands) do
		local s = a.score + math.max(0, 1 - Entity.GetHealth(a.npc) / math.max(1, Entity.GetMaxHealth(a.npc))) * 1.5
		if not a.blocked and a.score >= 2.5 and (not high or s > high) then pick, high = a.npc, s end
	end
	if not pick then return false end
	local duration = special(item, {"static_duration", "static_charge_duration", "duration"})
	local row = fight.item_receipt(item, pick, duration > 0 and duration or 12)
	if Ability.CastTarget(item, pick, false, ctx.push == true, true, ctx.tag) == false then return false end
	fight._receipts[fight.item_receipt_id(item, pick)] = row
	mark(item)
	return true
end

function fight.meteor_wait(hero, t)
	local a = fight.meteor
	if not a or a.hero ~= hero then return false end
	if t >= a.at and t < a.until_t and Entity.IsAlive(hero) then
		if NPC.IsChannellingAbility(hero) then
			a.active = true
			return true
		end
		if not a.active and t - a.at < 0.24 then return true end
	end
	fight.meteor = nil
	return false
end

function fight.meteor_cast(item, ctx, range)
	local hero = ctx.hero
	local t = GameRules.GetGameTime()
	if ctx.dodge_only or ctx.kiting or ctx.trapped or ctx.exit_rush or (ctx.hp or 1) < 0.43
		or fight.meteor_wait(hero, t) or fight.busy(hero) then return false end
	local channel = special(item, {"max_duration"})
	if channel <= 0 or channel > 4 then channel = 2 end
	if ctx.max_cast_point and ctx.max_cast_point < channel then return false end
	local land = special(item, {"land_time"})
	local delay = channel + (land > 0 and land or 0.5)
	local radius = special(item, {"impact_radius", "area_of_effect"})
	if radius <= 0 then radius = 400 end
	local hx, hy = origin(hero)
	local danger = ctx.danger_fn or __require("assets.dc_shared").danger_at
	if danger and (danger(hx, hy) or 0) > 0.05 then return false end
	local reach = math.max(0, range - 14)
	if reach < 100 then return false end
	local pool = {}
	local atk = attack_damage(hero)
	for _, u in ipairs(ctx.units) do
		local n = u.npc
		if u.visible ~= false and not u.attack_only and (u.hp or 1) > 0 and n and Entity.IsEntity(n)
			and Entity.IsAlive(n) and not Entity.IsDormant(n) and NPC.IsVisible(n) then
			local p = Entity.GetAbsOrigin(n)
			local rooted = disabled(n) or NPC.HasState(n, Enum.ModifierState.MODIFIER_STATE_ROOTED)
			local vx, vy = rooted and 0 or (u.vx or 0), rooted and 0 or (u.vy or 0)
			local dx, dy = p.x - hx, p.y - hy
			local speed2 = vx * vx + vy * vy
			local near = math.max(0, math.min(channel, -(dx * vx + dy * vy) / math.max(1, speed2)))
			local ar = NPC.GetAttackRange(n) or 150
			local contact = ar > 400 and 175 or math.max(225, math.min(340, ar + 78))
			if not rooted and (dx + near * vx) ^ 2 + (dy + near * vy) ^ 2 < contact * contact then return false end
			local hp = Entity.GetHealth(n)
			local after = (fight.expected_health and fight.expected_health(u, hp, t, delay)) or hp
			local heavy = u.big or u.hero
			local enough = after > math.max(120, atk * (heavy and 1.3 or 1.65)) and (heavy or after > Entity.GetMaxHealth(n) * 0.20)
			if enough and not u.immune and not NPC.HasState(n, INVULNERABLE) and speed2 <= (radius * 0.68) ^ 2
				and (dx + vx * delay) ^ 2 + (dy + vy * delay) ^ 2 <= (reach + radius - 25) ^ 2 then
				pool[#pool + 1] = {npc = n, x = p.x, y = p.y, vx = vx, vy = vy, hull = u.hull or 24, weight = heavy and 4 or 1, strong = heavy}
			end
		end
	end
	if #pool == 0 then return false end
	local x, y = fight.best_circle(hx, hy, pool, math.max(80, radius - 45), reach, delay, nil)
	if not x or dist(hx, hy, x, y) > reach + 1 then return false end
	local hits, heavy = 0, false
	for _, u in ipairs(pool) do
		if dist(x, y, u.x + u.vx * delay, u.y + u.vy * delay) <= radius - 20 then
			hits, heavy = hits + 1, heavy or u.strong
		end
	end
	if not heavy and hits < 3 then return false end
	if ctx.tag == "dc_selfplay" then
		local haz = __require("assets.dc_hazard")
		local q = haz and haz.query and haz.query(hx, hy, t)
		if q and (q.outside_safe or (q.danger > 0 and q.min_tti <= channel + 0.25)) then return false end
		if haz and haz.finale_channel_unsafe and haz.finale_channel_unsafe(hero, t) then return false end
		if haz and haz.lich_channel_unsafe and haz.lich_channel_unsafe(hero, t) then return false end
		if not fight.brawl and __require("assets.dc_shared").dc_spotlight_active then return false end
	end
	if not cast_point(item, x, y, ctx) then return false end
	fight.meteor = {hero = hero, at = t, until_t = t + channel + 0.55}
	return true
end

function fight.use_item(item, ctx)
	if fight.lc_item_managed and fight.lc_item_managed(item, ctx) then return false end
	local hero = ctx.hero
	local spec, name = fight.item_spec(item)
	if not spec or NPC.HasState(hero, MUTED) or not Ability.IsCastable(item, fight.order_mana(hero)) then return false end
	if spec.guard and ctx.tag == "dc_selfplay" then return false end
	local active, beh = item_is_active(item)
	if not active or (ctx.dodge_only and not fight.safe_moving_item(item, name, spec, beh)) then return false end
	if (name == "item_mask_of_madness" or name == "item_dc_mask_of_madness") and not fight.can_berserk(hero, ctx) then return false end
	local idx = Entity.GetIndex(item)
	local last = sent[idx]
	if last then
		local dt = GameRules.GetGameTime() - last
		if dt < 0 then sent[idx] = nil elseif dt < 0.5 then return false end
	end
	if spec.when == "sprint" then return fight.item_sprint(item, beh, ctx) end
	if spec.when == "static_charge" then return fight.static_charge(item, beh, ctx) end
	if spec.role == "heal" then
		if not gate(spec, ctx, nil, item) then return false end
		return cast_friendly_item(item, beh, ctx, spec.when == "sustain_hp" or spec.when == "team_hurt")
	end
	if #ctx.units == 0 then return false end
	local hx, hy = origin(hero)
	local target = ctx.focus or fight.best_unit(hx, hy, ctx.units, 99999, 0, nil, false)
	local boss_u = fight.boss_item(ctx, name)
	if boss_u then
		if not fight.boss_available(boss_u) then return false end
		target = boss_u
	end
	if not gate(spec, ctx, target, item) then return false end
	local role = spec.role
	local range = Ability.GetCastRange(item) + NPC.GetCastRangeBonus(hero)

	if role == "blink" then
		local escape_mode = (ctx.kiting == true) or (ctx.hp or 1) <= 0.30
		if not escape_mode then return false end
		local sx, sy, sc = 0, 0, 0
		for _, u in ipairs(ctx.units) do
			local d2 = dist(hx, hy, u.x, u.y)
			if d2 < 950 then sx, sy, sc = sx + u.x, sy + u.y, sc + 1 end
		end
		if sc == 0 then return false end
		local cx, cy = sx / sc, sy / sc
		local away = math.atan(hy - cy, hx - cx)
		local blink_range = math.max(Ability.GetLevelSpecialValueFor(item, "blink_range", 1), 1200)
		local hop = math.min(blink_range, 1150)
		local x, y = hx + math.cos(away) * hop, hy + math.sin(away) * hop
		local contested = 0
		for _, u in ipairs(ctx.units) do
			if dist(x, y, u.x, u.y) < 550 then contested = contested + 1 end
		end
		if contested >= 2 then return false end
		fight.note_blink(hero, x, y)
		return cast_point(item, x, y, ctx)
	elseif role == "toggle" then
		if Ability.GetToggleState(item) then return false end
		local iname = Ability.GetName(item) or ""
		if iname == "item_armlet" or iname == "item_berserkers_sabatons" then
			if (fight.ext_armlet_active and fight.ext_armlet_active(iname)) or (ctx.hp or 1) < 0.22 then return false end
			if #fight.enemies(hero, Entity.GetAbsOrigin(hero), 1150) == 0 then return false end
		elseif iname == "item_revenants_brooch" and (ctx.mana or 1) < 0.22 then
			return false
		end
		Ability.Toggle(item, false, ctx.push == true, true, ctx.tag)
		mark(item)
		return true
	elseif spec.when == "necronomicon" then
		return cast_friendly_item(item, beh, ctx, false)
	elseif role == "buff" or role == "self" then
		local max_d = (spec.when == "hurt" or ctx.hp < 0.65) and 1200 or math.max(fighting_range(ctx), 950)
		if not target or dist(hx, hy, target.x, target.y) > max_d then return false end
		return cast_friendly_item(item, beh, ctx, role == "self" and (spec.when == "hurt" or spec.when == "danger"))
	elseif role == "aoe" then
		local radius = spec.key and Ability.GetLevelSpecialValueFor(item, spec.key, 1) or 0
		if radius <= 0 then radius = 500 end
		local score, hits = circle_score(ctx.units, hx, hy, radius, 0)
		if not worth(score, hits, ctx) then return false end
		if has(beh, B_POINT) and not has(beh, B_NO_TARGET) then
			local x, y = fight.best_circle(hx, hy, ctx.units, math.max(radius, 180), math.max(range, 250), 0, ctx.focus)
			return x ~= nil and cast_point(item, x, y, ctx)
		end
		Ability.CastNoTarget(item, false, ctx.push == true, true, ctx.tag)
		mark(item)
		return true
	elseif role == "ground" then
		if spec.meteor then return fight.meteor_cast(item, ctx, range) end
		local radius = math.max((spec.key and Ability.GetLevelSpecialValueFor(item, spec.key, 1)) or special(item, {"radius", "area_of_effect", "impact_radius"}), 180)
		local x, y, score, hits = fight.best_circle(hx, hy, ctx.units, radius, math.max(range, 250), 0, ctx.focus)
		if not x or not worth(score, hits, ctx) then return false end
		return cast_point(item, x, y, ctx)
	elseif role == "midas" then
		local best_u, best_hp = nil, -1
		local lim = math.max(range, 550) + 120
		for _, c in ipairs(ctx.units) do
			if not c.big and not c.hero and not c.immune and dist(hx, hy, c.x, c.y) <= lim and (c.hp or 0) > best_hp then
				best_u, best_hp = c, c.hp or 0
			end
		end
		if not best_u then return false end
		Ability.CastTarget(item, best_u.npc, false, ctx.push == true, true, ctx.tag)
		mark(item)
		return true
	elseif role == "disable" or role == "nuke" or role == "pull" then
		if has(beh, B_NO_TARGET) and not has(beh, B_UNIT) then
			if not target or dist(hx, hy, target.x, target.y) > math.max(fighting_range(ctx), 950) then return false end
			Ability.CastNoTarget(item, false, ctx.push == true, true, ctx.tag)
			mark(item)
			return true
		end
		local u = target
		if boss_u and role ~= "nuke" and not (u and not u.immune and dist(hx, hy, u.x, u.y) <= range + 150 and not disabled(u.npc)) then return false end
		if role ~= "nuke" and not (u and (u.big or u.hero) and not u.immune and dist(hx, hy, u.x, u.y) <= range + 150 and not (role == "disable" and disabled(u.npc))) then
			u = nil
			for _, c in ipairs(ctx.units) do
				if c.big and not c.immune and dist(hx, hy, c.x, c.y) <= range + 150 and not (role == "disable" and disabled(c.npc)) and (not u or c.weight > u.weight) then u = c end
			end
		end
		if not u or u.immune or dist(hx, hy, u.x, u.y) > range + 150 then return false end
		if role == "disable" and (disabled(u.npc) or (u.hero and bex_is_mad(u.npc))) then return false end
		if role == "nuke" and not u.big and u.hp <= attack_damage(hero) * 1.2 then return false end
		if role == "pull" and dist(hx, hy, u.x, u.y) <= fighting_range(ctx) then return false end
		Ability.CastTarget(item, u.npc, false, ctx.push == true, true, ctx.tag)
		mark(item)
		return true
	elseif role == "refresh" then
		if not ctx.big or not refresh_worth(hero, item, ctx) then return false end
		Ability.CastNoTarget(item, false, ctx.push == true, true, ctx.tag)
		mark(item)
		return true
	end
	return false
end

function fight.items_in_order(hero, allowed)
	local list = {}
	for _, slot in ipairs({0, 1, 2, 3, 4, 5, 16}) do
		local item = NPC.GetItemByIndex(hero, slot)
		if item then
			local spec, name = fight.item_spec(item)
			if spec and name and allowed(name, spec) then
				list[#list + 1] = {item = item, rank = ROLE_RANK[spec.role] or 5, slot = slot}
			end
		end
	end
	table.sort(list, function(a, b)
		if a.rank ~= b.rank then return a.rank < b.rank end
		return a.slot < b.slot
	end)
	local out = {}
	for i, e in ipairs(list) do out[i] = e.item end
	return out
end

function fight.combo_order(hero)
	local idx = Entity.GetIndex(hero)
	local tc = os.clock()
	local c = fight._combo_order
	if c and c.idx == idx and tc < c.until_t then return c.out end
	local raw = fight.hero_spells(hero)
	local scored = {}
	for i, ab in ipairs(raw) do
		local summon = clone_spell(ab)
		local info = fight.spell_info(ab)
		local kind = info and info.kind or nil
		local phase
		if summon then
			phase = 2
		elseif kind == "save" or kind == "self" or kind == "buff" or kind == "shell" or kind == "toggle" or kind == "chakra" then
			phase = 3
		elseif kind == "unit" or kind == "edict" or kind == "flames" then
			phase = 5
		elseif kind == "around" or kind == "ground" or kind == "line" then
			phase = 6
		else
			phase = 4
		end
		local ab_nm = (Ability.GetName(ab) or ""):lower()
		if Ability.IsUltimate(ab) and not summon and kind ~= "buff" then phase = phase + 2 end
		if ab_nm:find("radiant_bind", 1, true) or ab_nm:find("cosmic_horrors", 1, true) then phase = 4 end
		scored[#scored + 1] = {ab = ab, phase = phase, i = i}
	end
	table.sort(scored, function(a, b)
		if a.phase ~= b.phase then return a.phase < b.phase end
		return a.i < b.i
	end)
	local flat = {}
	for _, e in ipairs(scored) do flat[#flat + 1] = e.ab end
	fight._combo_order = {idx = idx, until_t = tc + 0.5, out = flat}
	return flat
end

function fight.hero_spells(hero)
	local idx = Entity.GetIndex(hero)
	local tc = os.clock()
	local c = fight._hspells
	if c and c.idx == idx and tc < c.until_t then return c.out end
	local out = {}
	for i = 0, 23 do
		local ab = NPC.GetAbilityByIndex(hero, i)
		if ab and fight.is_ab(ab) then
			local ok_n, name = pcall(Ability.GetName, ab)
			if ok_n and type(name) == "string" and not name:find("^special_bonus") and not name:find("^seasonal_") and not Ability.IsAttributes(ab) and not fight.skipped(name)
				and not (Ability.IsInnate(ab) and Ability.IsHidden(ab)) then
				local dflags = Ability.GetBehavior(ab, false) or Ability.GetBehavior(ab) or 0
				local has_active = has(dflags, B_NO_TARGET) or has(dflags, B_POINT) or has(dflags, B_UNIT) or has(dflags, B_TOGGLE)
				local is_pass = Ability.IsPassive(ab, false) and not has_active
				if not is_pass and (not has(dflags, B_HIDDEN) or not Ability.IsHidden(ab)) then
					out[#out + 1] = ab
				end
			end
		end
	end
	fight._hspells = {idx = idx, until_t = tc + 0.2, out = out}
	return out
end


function fight.recall_chakram(hero, tag, push)
	for _, pair in ipairs(CHAKRAMS) do
		local spot = chakram_spot[pair[1]]
		local back = spot and NPC.GetAbility(hero, pair[2])
		if back and not Ability.IsHidden(back) and ready(hero, back) then
			local hx, hy = origin(hero)
			local t_now = GameRules.GetGameTime()
			local thr = NPC.GetAbility(hero, pair[1])
			local thrown = thr and sent[Entity.GetIndex(thr)]
			fight._ch_empty = fight._ch_empty or {}
			local e_since = fight._ch_empty[pair[1]]
			if #fight.enemies(hero, spot, 300) > 0 or (e_since and t_now < e_since) then
				e_since = nil
			elseif not e_since then
				e_since = t_now
			end
			fight._ch_empty[pair[1]] = e_since
			local landed = not thrown or t_now < thrown or t_now - thrown >= 1.6
			local empty = e_since ~= nil and t_now - e_since >= 1.0 and landed
			local far = dist(hx, hy, spot.x, spot.y) > 1600
			local tch = NPC.GetAbility(hero, "shredder_timber_chain_dc") or NPC.GetAbility(hero, "shredder_timber_chain")
			local dry = NPC.GetMana(hero) < math.max(NPC.GetMaxMana(hero) * 0.15, (tch and (Ability.GetManaCost(tch) or 0) or 0) + 10)
			if empty or far or dry then
				Ability.CastNoTarget(back, false, push == true, true, tag)
				mark(back)
				chakram_spot[pair[1]] = nil
				fight._ch_empty[pair[1]] = nil
				return true
			end
		elseif back and Ability.IsHidden(back) then
			local throw = NPC.GetAbility(hero, pair[1])
			local thrown = throw and sent[Entity.GetIndex(throw)]
			local t_now = GameRules.GetGameTime()
			if not thrown or t_now < thrown or t_now - thrown > 3 then chakram_spot[pair[1]] = nil end
		end
	end
	return false
end

function fight.busy(hero)
	if __hero_channel_like(hero) then return true end
	if NPC.HasModifier(hero, "modifier_spirit_breaker_charge_of_darkness")
		or NPC.HasModifier(hero, "modifier_spirit_breaker_charge_of_darkness_dc") then return true end
	for i = 0, 15 do
		local ab = NPC.GetAbilityByIndex(hero, i)
		if ab and fight.is_ab(ab) and Ability.IsInAbilityPhase(ab) then return true end
	end
	return false
end

fight.dist = dist
fight.origin = origin
fight.motion = motion

local rd = {
	shared = __require("assets.dc_shared"),
	ROOTED = Enum.ModifierState.MODIFIER_STATE_ROOTED,
	DISARMED = Enum.ModifierState.MODIFIER_STATE_DISARMED,
	STUNNED = Enum.ModifierState.MODIFIER_STATE_STUNNED,
	ATTACK_IMMUNE = Enum.ModifierState.MODIFIER_STATE_ATTACK_IMMUNE,
	WINDOW = 0.45,
	CAP = 32,
	MIN_DT = 0.032,
	last_t = -99,
	airlock_t = -99,
	armlet_toggle_t = -99,
	ext_armlet_next = 0,
	ext_armlet_cb = false,
	hist = {},
	spell_c = nil,
}

rd.DISPEL_SPELLS = {"press_the_attack", "aphotic_shield", "fortunes_end"}
rd.SELF_SAVE_SPELLS = {
	"shallow_grave", "false_promise", "time_lapse", "enrage",
	"shadow_dance", "fates_edict", "press_the_attack", "frost_shield",
	"shadow_wave", "snakekiss", "reactive_tazer", "windrun",
	"resonant_pulse", "blade_fury", "blur", "guardian_angel", "cold_embrace",
}
rd.TEAM_SAVE_SPELLS = {
	"shallow_grave", "false_promise", "fates_edict", "frost_shield",
	"press_the_attack", "shadow_wave", "snakekiss", "reactive_tazer",
	"battle_hunger", "cold_embrace", "guardian_angel", "bodyguard",
	"voodoo_restoration", "solar_guardian",
}

function rd.reset()
	rd.last_t = -99
	rd.airlock_t = -99
	rd.cast_hero, rd.cast_at, rd.cast_until = nil, nil, 0
	rd.armlet_toggle_t = -99
	rd.ext_armlet_next = 0
	rd.ext_armlet_cb = false
	rd.next_cycle, rd.rearm, rd.guard_t = 0, nil, -99
	rd.hist = {}
	rd.spell_c = nil
end

function rd.ext_armlet_active(iname, t)
	local sh = rd.shared
	if sh and sh.ext_toggle_at and sh.ext_toggle_at[iname] then return true end
	if iname ~= "item_armlet" then return false end
	if t >= rd.ext_armlet_next then
		rd.ext_armlet_next = t + 3.0
		local found = false
		local cm = CallbacksManager
		if type(cm) == "table" and type(cm.callbacks_identifiers) == "table" then
			local ok, res = pcall(function()
				for _, slot in pairs(cm.callbacks_identifiers) do
					if type(slot) == "table" then
						for k in pairs(slot) do
							if type(k) == "string" and k:lower():find("armlet", 1, true) then
								return true
							end
						end
					end
				end
				return false
			end)
			if ok and res == true then found = true end
		end
		rd.ext_armlet_cb = found
	end
	return rd.ext_armlet_cb
end

function fight.ext_armlet_active(iname)
	return rd.ext_armlet_active(iname, GameRules.GetGameTime()) or rd.rearm ~= nil
end

function rd.armlet_toggle(arm, t, push, tag)
	if Ability.Toggle(arm, false, push, true, tag) == false then return false end
	mark(arm)
	rd.armlet_toggle_t = t
	return true
end

function rd.restore(hero, t, push, tag)
	local p = rd.rearm
	if not p then return false end
	if p.hero ~= hero or t < p.start or t - p.start > 1 or NPC.GetItem(hero, p.name, true) ~= p.item then
		rd.rearm = nil
		return false
	end
	if t < p.due then return false end
	if Ability.GetToggleState(p.item) then
		if p.sent or t - p.start > 0.22 then rd.rearm = nil end
		return false
	end
	if NPC.IsStunned(hero) or NPC.HasState(hero, MUTED) or NPC.HasState(hero, HEXED)
		or (Ability.GetCooldown(p.item) or 0) > 0 then return false end
	if rd.armlet_toggle(p.item, t, push, tag) then
		p.sent, p.due = true, t + 0.12
		return true
	end
	p.due = t + 0.05
	return false
end

function rd.armlet(hero, arm, t, hp, near, melee, burst, invuln, nunits, push, tag)
	local name = Ability.GetName(arm) or ""
	if rd.rearm or invuln or t - rd.armlet_toggle_t < 0.6 or (Ability.GetCooldown(arm) or 0) > 0 then return false end
	local on = Ability.GetToggleState(arm)
	if rd.ext_armlet_active(name, t) then
		local last_ext = (rd.shared and rd.shared.ext_toggle_at and rd.shared.ext_toggle_at[name]) or -99
		if on and nunits == 0 and hp < 0.85 and t - last_ext >= 2.5 then return rd.armlet_toggle(arm, t, push, tag) end
		return false
	end
	if __hero_channel_like(hero) then return false end
	if not on then
		if near > 0 and (hp < 0.30 or melee > 0 or name == "item_berserkers_sabatons")
			and Ability.IsCastable(arm, NPC.GetMana(hero)) then return rd.armlet_toggle(arm, t, push, tag) end
		return false
	end
	local sh = rd.shared
	local pos = Entity.GetAbsOrigin(hero)
	local unsafe = sh and (sh.dc_dodger_pending or (sh.dodge_until or 0) > t
		or (sh.danger_at and (sh.danger_at(pos.x, pos.y) or 0) > 0))
	local drain = special(arm, {"unholy_health_drain_per_second"})
	if unsafe or burst * Entity.GetMaxHealth(hero) > math.max(45, drain) * rd.WINDOW + 3 or melee > 1 then return false end
	if near == 0 then
		if nunits == 0 and hp < 0.92 then return rd.armlet_toggle(arm, t, push, tag) end
		return false
	end
	local str = special(arm, {"unholy_bonus_strength"})
	if str <= 0 then str = name == "item_armlet" and 25 or 30 end
	if hp > 0.32 or Entity.GetHealth(hero) > str * 22 * 0.88 or t < (rd.next_cycle or 0) then return false end
	local cd = special(arm, {"toggle_cooldown"})
	if cd > 0.12 then return false end
	if rd.armlet_toggle(arm, t, push, tag) then
		rd.rearm = {hero = hero, item = arm, name = name, start = t, due = t + math.max(cd, 0.04)}
		rd.next_cycle = t + 1.4
		log("reactive", "armlet_cycle", name, string.format("hp=%.2f", hp))
		return true
	end
	return false
end

function rd.guard_covered(a, it, kind)
	if kind == "attack" then
		return NPC.HasModifier(a, "modifier_item_crimson_guard_extra") or NPC.HasModifier(a, "modifier_item_dc_vermillion_robe_active")
			or NPC.HasModifier(a, "modifier_item_dc_vermillion_robe_extra")
	elseif kind == "pure" then
		return NPC.HasModifier(a, "modifier_item_dc_arcanists_armor_barrier")
	end
	return fight.item_buff_active(a, it)
end

function rd.guard_need(a, kind, units, t)
	local p = Entity.GetAbsOrigin(a)
	local hp = Entity.GetHealth(a) / math.max(1, Entity.GetMaxHealth(a))
	if kind ~= "attack" then
		if kind == "magic" and NPC.HasState(a, MAGIC_IMMUNE) then return false end
		local ok, H = pcall(__require, "assets.dc_hazard")
		if not ok or type(H) ~= "table" or not H.query or not H.active_list then return false end
		if #H.active_list() == 0 and (kind ~= "magic" or #H.safe_zones() == 0) then return false end
		local q = H.query(p.x, p.y, t, function(h, tti)
			return h.dt == kind and tti <= 0.9 and not h.precaution and not h.predicted and ((h.t or 0) >= 2 or h.cc or hp < 0.5)
		end)
		return q.count > 0 or (kind == "magic" and q.outside_safe == true)
	end
	local swings, closing, big = 0, 0, false
	local hull = NPC.GetHullRadius(a) or 24
	for _, u in ipairs(units) do
		local e = u.npc
		if e and u.visible ~= false and not (u.attack_only or u.prio_destroy) then
			local dx, dy = p.x - u.x, p.y - u.y
			local reach = math.min(1200, NPC.GetAttackRange(e) or 0) + (u.hull or 24) + hull + 36
			local d2 = dx * dx + dy * dy
			if d2 <= reach * reach and not NPC.IsStunned(e) and not NPC.HasState(e, rd.DISARMED) then
				local d = math.sqrt(d2)
				if NPC.IsAttacking(e) then
					local fx, fy
					local okr, rot = pcall(Entity.GetRotation, e)
					if okr and rot and rot.GetForward then
						local okf, f = pcall(rot.GetForward, rot)
						if okf and f then fx, fy = f.x, f.y end
					end
					if not fx or d < 5 or dx * fx + dy * fy >= 0.76 * d then
						swings = swings + 1
						big = big or u.big or (NPC.GetMinDamage(e) or 0) >= Entity.GetMaxHealth(a) * 0.08
					end
				elseif (u.vx or 0) * dx + (u.vy or 0) * dy > 65 * d then
					closing = closing + 1
				end
			end
		end
	end
	return (swings > 0 and (big or swings + closing >= 2 or hp < 0.75)) or closing >= 3
end

function rd.guard_step(hero, inv, units, t, push, tag)
	if t - (rd.guard_t or -99) < 0.065 or t < (rd.guard_t or -99) or __hero_channel_like(hero) then return false end
	rd.guard_t = t
	local team = Entity.GetTeamNum(hero)
	local hx, hy = origin(hero)
	for name, it in pairs(inv) do
		local spec = fight.ITEMS[name]
		local kind = spec and spec.guard
		if kind and (kind ~= "attack" or #units > 0) and not Ability.IsHidden(it)
			and (not Ability.IsActivated or Ability.IsActivated(it) ~= false)
			and has(Ability.GetBehavior(it, true) or 0, B_NO_TARGET) and Ability.IsCastable(it, NPC.GetMana(hero)) then
			local last = sent[Entity.GetIndex(it)]
			if not last or t < last or t - last >= 0.7 then
				local need = not rd.guard_covered(hero, it, kind) and rd.guard_need(hero, kind, units, t)
				if not need then
					for _, a in ipairs(fight.heroes()) do
						if a ~= hero and Entity.IsAlive(a) and not Entity.IsDormant(a) and Entity.GetTeamNum(a) == team
							and not NPC.IsIllusion(a) and not NPC.HasState(a, INVULNERABLE) then
							local ax, ay = origin(a)
							if dist(hx, hy, ax, ay) <= 900 and not rd.guard_covered(a, it, kind) and rd.guard_need(a, kind, units, t) then
								need = true
								break
							end
						end
					end
				end
				if need and Ability.CastNoTarget(it, false, push, true, tag) ~= false then
					mark(it)
					log("reactive", "guard", name, kind)
					return true
				end
			end
		end
	end
	return false
end

function rd.sample(idx, t, hp_frac, ignore_burst)
	local b = rd.hist[idx]
	if not b then
		b = {t = {}, hp = {}, head = 0, count = 0}
		rd.hist[idx] = b
	end
	local head = (b.head % rd.CAP) + 1
	b.head = head
	b.t[head] = t
	b.hp[head] = hp_frac
	if b.count < rd.CAP then b.count = b.count + 1 end
	if ignore_burst then return 0, 99.0 end

	local peak_hp, peak_t = hp_frac, t
	local n = b.count
	for i = 1, n do
		local st = b.t[i]
		local dt = t - st
		if dt >= 0.005 and dt <= rd.WINDOW then
			local shp = b.hp[i]
			if shp > peak_hp + 0.0001 or (shp >= peak_hp - 0.0001 and st < peak_t) then
				peak_hp, peak_t = shp, st
			end
		end
	end
	local burst = peak_hp - hp_frac
	if burst <= 0.001 then return 0, 99.0 end
	local dt_drop = math.max(0.05, t - peak_t)
	local dps = burst / dt_drop
	local ttk = (dps > 0.02) and (hp_frac / dps) or 99.0
	return burst, ttk
end

function rd.scan_inv(hero)
	local inv = {}
	for slot = 0, 5 do
		local it = NPC.GetItemByIndex(hero, slot)
		if it and Entities.Contains(it) then
			local ok_n, name = pcall(Ability.GetName, it)
			if ok_n and type(name) == "string" and name ~= "" and not inv[name] and (not fight.brain_item_enabled or fight.brain_item_enabled(name)) and not (fight.ITEMS[name] and fight.ITEMS[name].dodge) then
				inv[name] = it
			end
		end
	end
	local neut = NPC.GetItemByIndex(hero, 16)
	if neut and Entities.Contains(neut) then
		local ok_n, name = pcall(Ability.GetName, neut)
		if ok_n and type(name) == "string" and name ~= "" and not inv[name] and (not fight.brain_item_enabled or fight.brain_item_enabled(name)) and not (fight.ITEMS[name] and fight.ITEMS[name].dodge) then
			inv[name] = neut
		end
	end
	return inv
end

function rd.get_spells(hero)
	local idx = Entity.GetIndex(hero)
	local tc = os.clock()
	local sc = rd.spell_c
	if sc and sc.idx == idx and tc < sc.until_t then return sc.list end
	local list = {}
	for i = 0, 15 do
		local ab = NPC.GetAbilityByIndex(hero, i)
		if ab and Entities.Contains(ab) and fight.is_ab(ab) then
			local ok_n, name = pcall(Ability.GetName, ab)
			if ok_n and type(name) == "string" and name ~= "" and not name:find("^special_bonus") then
				list[#list + 1] = {ab = ab, name = name:lower()}
			end
		end
	end
	rd.spell_c = {idx = idx, until_t = tc + 0.45, list = list}
	return list
end

function rd.find_spell(spells, kw)
	for i = 1, #spells do
		local e = spells[i]
		if e.name:find(kw, 1, true) then
			local ab = e.ab
			if ab and Entities.Contains(ab) and fight.is_ab(ab) and (not rd.allow_spell or rd.allow_spell(ab)) then
				return ab, e.name
			end
		end
	end
	return nil, nil
end

function rd.item_ready(hero, it, t, mana, min_charges)
	if not it or not Entities.Contains(it) then return false end
	local ok_e = fight.is_ab(it)
	if not ok_e then return false end
	local idx = Entity.GetIndex(it)
	local last = sent[idx]
	if last then
		local dt = t - last
		if dt < 0 then sent[idx] = nil elseif dt < 0.35 then return false end
	end
	local active, beh = item_is_active(it)
	if not active then return false end
	if not Ability.IsCastable(it, mana) then return false end
	if min_charges and item_charges(it) < min_charges then return false end
	return true, beh
end

function rd.cast_item(hero, it, beh, target, tag, push)
	if target and target ~= hero then
		if has(beh, B_UNIT) then
			if Ability.CastTarget(it, target, false, push, true, tag) == false then return false end
			mark(it)
			return true
		end
		return false
	end
	if has(beh, B_NO_TARGET) then
		if Ability.CastNoTarget(it, false, push, true, tag) == false then return false end
		mark(it)
		return true
	elseif has(beh, B_UNIT) then
		if Ability.CastTarget(it, hero, false, push, true, tag) == false then return false end
		mark(it)
		return true
	elseif has(beh, B_POINT) then
		if Ability.CastPosition(it, Entity.GetAbsOrigin(hero), false, push, true, tag) == false then return false end
		mark(it)
		return true
	end
	return false
end

function fight.reactive_cast_until(hero, t)
	if rd.cast_hero == hero and rd.cast_at and t >= rd.cast_at and t < rd.cast_until then return rd.cast_until end
	return 0
end

function rd.save_sent(hero, ab)
	mark(ab)
	local cp = fight.cast_delay(ab, 0)
	if cp > 0.03 then
		local t = GameRules.GetGameTime()
		rd.cast_hero, rd.cast_at, rd.cast_until = hero, t, t + cp
	end
end

function rd.cast_spell_on(hero, ab, target, max_dist, cur_dist, tag, push)
	if not ready(hero, ab) then return false end
	local beh = Ability.GetBehavior(ab, false) or Ability.GetBehavior(ab) or 0
	if has(beh, B_TOGGLE) then return false end
	local at_unit = has(beh, B_UNIT)
	if has(beh, B_NO_TARGET) and not at_unit then
		if max_dist and cur_dist and cur_dist > max_dist then return false end
		if Ability.CastNoTarget(ab, false, push, true, tag) == false then return false end
		rd.save_sent(hero, ab)
		return true
	end
	if not at_unit and not has(beh, B_POINT) then return false end
	local base_rng = Ability.GetCastRange(ab) or 0
	local rng = base_rng > 0 and (base_rng + (NPC.GetCastRangeBonus(hero) or 0)) or 0
	if target ~= hero and rng > 0 and cur_dist and cur_dist > rng then return false end
	local issued
	if at_unit then
		issued = Ability.CastTarget(ab, target, false, push, true, tag)
	else
		issued = Ability.CastPosition(ab, Entity.GetAbsOrigin(target), false, push, true, tag)
	end
	if issued == false then return false end
	rd.save_sent(hero, ab)
	return true
end

function rd.try_item_self(hero, inv, name, t, mana, tag, push, reason, min_charges)
	local it = inv[name]
	if not it or not Entities.Contains(it) then return false end
	local ok, beh = rd.item_ready(hero, it, t, mana, min_charges)
	if not ok then return false end
	if rd.cast_item(hero, it, beh, hero, tag, push) then
		log("reactive", reason, name)
		if rd.shared and rd.shared.think_log then
			rd.shared.think_log("SAVE", "self:" .. name, string.format("60Hz Сейв %s | %s", name:gsub("^item_", ""), tostring(reason)), 1.0)
		end
		return true
	end
	return false
end

function rd.try_item_ally(hero, inv, name, ally, t, mana, tag, push, reason)
	local it = inv[name]
	if not it or not Entities.Contains(it) then return false end
	local ok, beh = rd.item_ready(hero, it, t, mana)
	if not ok or not has(beh, B_UNIT) then return false end
	local base_rng = Ability.GetCastRange(it) or 0
	local rng = base_rng > 0 and (base_rng + (NPC.GetCastRangeBonus(hero) or 0)) or 0
	if rng > 0 and ally.d > rng then return false end
	if rd.cast_item(hero, it, beh, ally.npc, tag, push) then
		log("reactive", reason, name, string.format("ally_hp=%.2f", ally.hp))
		if rd.shared and rd.shared.think_log then
			rd.shared.think_log("SAVE", "ally:" .. name, string.format("60Hz Сейв союзника (hp=%d%%) -> %s", math.floor(ally.hp * 100), name:gsub("^item_", "")), 1.0)
		end
		return true
	end
	return false
end

function fight.wind_ally(hero, t, tag, push)
	local sh = rd.shared
	local wn, cy = rd.wind_next or 0, sh.ally_cyclone_until or 0
	if sh.in_airlock or sh.dc_spotlight_active or (t < wn and wn - t < 1) or (t < cy and cy - t < 2) then return false end
	rd.wind_next = t + 0.12
	local item = NPC.GetItem(hero, "item_wind_waker", false)
	if not item then return false end
	local slotted = false
	for i = 0, 5 do
		if NPC.GetItemByIndex(hero, i) == item then slotted = true break end
	end
	if not slotted then return false end
	local ok, beh = rd.item_ready(hero, item, t, NPC.GetMana(hero))
	if not ok or not has(beh, B_UNIT) or NPC.IsStunned(hero) or NPC.HasState(hero, MUTED) or NPC.HasState(hero, HEXED)
		or Entity.GetHealth(hero) < 0.35 * Entity.GetMaxHealth(hero) or fight.busy(hero) then return false end
	local range = Ability.GetCastRange(item) or 0
	if range <= 0 then return false end
	range = range + (NPC.GetCastRangeBonus(hero) or 0) - 12
	local H = __require("assets.dc_hazard")
	if not (H and H.query) then return false end
	local p, team = Entity.GetAbsOrigin(hero), Entity.GetTeamNum(hero)
	local cp = math.max(0, fight.cast_delay(item, 0) or 0)
	local lead = math.max(0.12, math.min(0.35, cp + 0.12))
	local function wheel_q(x, y, unit, horizon)
		local q = H.query(x, y, t, function(hz, tti) return hz.wheel == true and hz.sh == "capsule" and tti <= horizon end, nil, unit, NPC.GetHullRadius(unit) or 24)
		if q.count > 0 and q.primary and q.primary.wheel then return q.min_tti, q.primary end
	end
	if wheel_q(p.x, p.y, hero, 0.85) then return false end
	local best, score, hit, turn
	for _, a in ipairs(fight.heroes()) do
		if a ~= hero and Entity.IsAlive(a) and not Entity.IsDormant(a) and Entity.GetTeamNum(a) == team and not NPC.IsIllusion(a)
			and not NPC.HasState(a, INVULNERABLE) and not NPC.HasState(a, OUT_OF_GAME) and not NPC.IsChannellingAbility(a)
			and not NPC.HasModifier(a, "modifier_eul_cyclone") and not NPC.HasModifier(a, "modifier_wind_waker_cyclone")
			and not NPC.HasModifier(a, "modifier_dark_carnival_mystery_box_in_box") then
			local ap = Entity.GetAbsOrigin(a)
			local d = dist(p.x, p.y, ap.x, ap.y)
			if d <= range then
				local face = 0
				if NPC.GetTimeToFacePosition then
					local okf, ft = pcall(NPC.GetTimeToFacePosition, hero, ap)
					if okf and type(ft) == "number" then face = math.max(0, math.min(0.36, ft)) end
				end
				local eta, lane = wheel_q(ap.x, ap.y, a, lead + face)
				if eta and lane.ux and lane.uy then
					local stuck = NPC.IsStunned(a) or NPC.HasState(a, rd.ROOTED)
					local ms = stuck and 0 or (NPC.GetMoveSpeed(a) or 0)
					local lateral = math.abs((ap.x - lane.x) * lane.uy - (ap.y - lane.y) * lane.ux)
					local hull = NPC.GetHullRadius(a) or 24
					if (stuck or lateral + ms * eta < (lane.w or 70) + hull) and eta > face + cp
						and d + face * (NPC.IsRunning(a) and ms or 0) <= range then
						local hp = Entity.GetHealth(a) / math.max(1, Entity.GetMaxHealth(a))
						local value = 2 + (1 - hp) - eta
						if not score or value > score then best, score, hit, turn = a, value, eta, face end
					end
				end
			end
		end
	end
	if not best then return false end
	if not rd.cast_item(hero, item, beh, best, tag, push) then
		rd.wind_next = t + 0.09
		return false
	end
	sh.ally_cyclone_until = t + turn + math.max(0.15, lead)
	log("reactive", "wind_ally", "wheel", string.format("target=%d eta=%.3f", Entity.GetIndex(best), hit))
	return true
end

function fight.reactive_defense_tick(hero, tag, push, opts)
	if not hero or not Entities.Contains(hero) or not Entity.IsAlive(hero) or Entity.IsDormant(hero) then return false end
	local t = GameRules.GetGameTime()
	if t < rd.last_t then rd.reset() end
	if t - rd.last_t < rd.MIN_DT then return false end
	rd.last_t = t

	if NPC.HasModifier(hero, "modifier_dark_carnival_mystery_box_in_box") then return false end
	push = push == true
	rd.allow_spell = opts and opts.allow_spell
	local allow_items = (opts == nil or opts.items ~= false)
	local in_airlock = (opts ~= nil and opts.in_airlock == true)
	local self_only = (opts ~= nil and opts.self_only == true)
	if not allow_items or in_airlock then
		rd.rearm = nil
	elseif rd.restore(hero, t, push, tag) then
		return true
	end
	if in_airlock then
		if t - (rd.airlock_t or -99) < 0.45 then return false end
		rd.airlock_t = t
		if allow_items and not NPC.IsStunned(hero) and not NPC.HasState(hero, HEXED) and not NPC.HasState(hero, MUTED) then
			local inv_al = rd.scan_inv(hero)
			local arm_al = inv_al.item_armlet or inv_al.item_berserkers_sabatons
			if arm_al and Ability.GetToggleState(arm_al) and not rd.ext_armlet_active(Ability.GetName(arm_al), t) then
				local hp_al = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
				if hp_al < 0.90 then
					Ability.Toggle(arm_al, false, push, true, tag)
					rd.armlet_toggle_t = t
					return true
				end
			end
		end
		return false
	end

	if opts and opts.ally_wind and allow_items and not self_only and fight.wind_ally(hero, t, tag, push) then return true end
	local hidx = Entity.GetIndex(hero)
	local self_hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
	local mana = NPC.GetMana(hero) or 0
	local mana_frac = mana / math.max(1, NPC.GetMaxMana(hero) or 1)
	local ext_arm_t = (rd.shared and rd.shared.ext_armlet_t) or -99
	local self_burst, self_ttk = rd.sample(hidx, t, self_hp,
		(t - rd.armlet_toggle_t) < 0.18 or (t - ext_arm_t) < 0.25)

	local pos = Entity.GetAbsOrigin(hero)
	local hx, hy = pos.x, pos.y
	local team = Entity.GetTeamNum(hero)

	local allies = {}
	local min_ally_hp = 1.0
	local any_ally_panic, any_ally_cc = false, false
	local all_heroes = fight.heroes()
	for i = 1, #all_heroes do
		local a = all_heroes[i]
		if a ~= hero and Entities.Contains(a) and Entity.IsAlive(a) and not Entity.IsDormant(a) and not NPC.IsIllusion(a)
			and Entity.GetTeamNum(a) == team then
			local ap = Entity.GetAbsOrigin(a)
			local d = dist(hx, hy, ap.x, ap.y)
			if d <= 1150 then
				local aidx = Entity.GetIndex(a)
				local ahp = Entity.GetHealth(a) / math.max(1, Entity.GetMaxHealth(a))
				local aburst, attk = rd.sample(aidx, t, ahp, false)
				if ahp < min_ally_hp then min_ally_hp = ahp end
				local astun = NPC.IsStunned(a)
				local ahex = NPC.HasState(a, HEXED)
				local aroot = NPC.HasState(a, rd.ROOTED)
				local asil = NPC.HasState(a, SILENCED)
				if ahp < 0.80 and not fight.save_protected(a) and fight.lethal_eta(a, opts and opts.diff) then aburst = math.max(aburst, 0.5) end
				local apanic = (ahp < 0.34 or aburst >= 0.22)
				local acc = (d <= 950) and (astun or ahex or aroot or asil)
				if apanic then any_ally_panic = true end
				if acc then any_ally_cc = true end
				allies[#allies + 1] = {
					npc = a, idx = aidx, d = d, hp = ahp, burst = aburst, ttk = attk,
					stunned = astun, hexed = ahex, rooted = aroot, silenced = asil,
					panic = apanic, cc = acc,
				}
			end
		end
	end

	local units = fight.enemies(hero, pos, 1150)
	local enemies_950, adj_threat, melee_hitting = 0, 0, 0
	for i = 1, #units do
		local u = units[i]
		local d = dist(hx, hy, u.x, u.y)
		if d <= 950 then
			enemies_950 = enemies_950 + 1
			if d <= 320 then melee_hitting = melee_hitting + 1 end
			if d <= 420 or (u.big and d <= 650) then
				adj_threat = adj_threat + (u.big and 2 or 1)
			end
		end
	end

	local self_stun = NPC.IsStunned(hero)
	local self_hex = NPC.HasState(hero, HEXED)
	local self_sil = NPC.HasState(hero, SILENCED)
	local self_muted = NPC.HasState(hero, MUTED)
	local self_invuln = NPC.HasState(hero, INVULNERABLE) or NPC.HasState(hero, OUT_OF_GAME)
	local cast_end = fight.reactive_cast_until(hero, t)
	if cast_end > t and not self_stun and not self_hex and self_ttk > cast_end - t then return false end

	local inv = nil
	if allow_items and not self_muted and not self_stun and not self_hex then
		inv = rd.scan_inv(hero)
		local arm = inv["item_berserkers_sabatons"] or inv["item_armlet"]
		if arm and rd.armlet(hero, arm, t, self_hp, enemies_950, melee_hitting, self_burst, self_invuln, #units, push, tag) then
			return true
		end
		local brooch = inv["item_revenants_brooch"]
		if brooch and Ability.GetToggleState(brooch) and (#units == 0 or mana_frac < 0.12) then
			local last_b = sent[Entity.GetIndex(brooch)]
			if not last_b or t - last_b >= 0.5 then
				Ability.Toggle(brooch, false, push, true, tag)
				mark(brooch)
				return true
			end
		end
	end
	if not self_stun and not self_hex and not self_sil and ((#units == 0 and self_hp > 0.92 and min_ally_hp > 0.90) or mana_frac < 0.08) then
		local spells_v = rd.get_spells(hero)
		local voodoo = rd.find_spell(spells_v, "voodoo_restoration")
		if voodoo and Ability.GetLevel(voodoo) > 0 and Ability.GetToggleState(voodoo) then
			local last_v = sent[Entity.GetIndex(voodoo)]
			if not last_v or t - last_v >= 0.5 then
				Ability.Toggle(voodoo, false, push, true, tag)
				mark(voodoo)
				return true
			end
		end
	end

	if in_airlock then return false end

	local self_root = NPC.HasState(hero, rd.ROOTED)
	local self_disarm = NPC.HasState(hero, rd.DISARMED)
	local self_cc = (enemies_950 >= 1) and (self_root or self_sil or (self_disarm and (self_hp < 0.72 or adj_threat >= 2)))
	local in_fight = (enemies_950 > 0) or (self_burst >= 0.14)
	local self_panic = in_fight and not self_invuln and (
		(self_hp < 0.42 and (self_burst >= 0.18 or self_ttk < 1.8 or adj_threat >= 2))
		or self_hp < 0.28
		or (self_hp < 0.55 and (self_burst >= 0.30 or self_ttk < 0.9))
		or (opts and opts.burst_guard and self_hp < 0.66 and self_burst >= 0.18 and self_ttk <= 1.5)
	)
	local ally_need_save = any_ally_panic and not self_only
	local ally_need_cc = any_ally_cc and (enemies_950 >= 1) and not self_only

	if inv and not self_invuln and rd.guard_step(hero, inv, units, t, push, tag) then return true end
	if not self_cc and not self_panic and not ally_need_save and not ally_need_cc then
		return false
	end

	local spells = rd.get_spells(hero)
	if allow_items and not inv and not self_muted then inv = rd.scan_inv(hero) end

	if self_stun or self_hex then
		if self_panic and not self_sil and NPC.HasScepter(hero) then
			local enr = rd.find_spell(spells, "enrage")
			if enr and rd.cast_spell_on(hero, enr, hero, nil, 0, tag, push) then
				log("reactive", "stun_enrage", string.format("hp=%.2f burst=%.2f", self_hp, self_burst))
				return true
			end
		end
		return false
	end

	local channeling = __hero_channel_like(hero)
	local magic_imm = NPC.HasState(hero, MAGIC_IMMUNE)
	local atk_imm = NPC.HasState(hero, rd.ATTACK_IMMUNE)
	local untarget = NPC.HasState(hero, UNTARGETABLE)

	if self_cc then
		if not self_sil and not channeling then
			for i = 1, #rd.DISPEL_SPELLS do
				local ab = rd.find_spell(spells, rd.DISPEL_SPELLS[i])
				if ab and rd.cast_spell_on(hero, ab, hero, nil, 0, tag, push) then
					log("reactive", "self_dispel_spell", Ability.GetName(ab))
					return true
				end
			end
		end
		if allow_items and inv and not self_muted then
			if rd.try_item_self(hero, inv, "item_lotus_orb", t, mana, tag, push, "self_dispel") then return true end
			if rd.try_item_self(hero, inv, "item_disperser", t, mana, tag, push, "self_dispel") then return true end
			if rd.try_item_self(hero, inv, "item_guardian_greaves", t, mana, tag, push, "self_dispel") then return true end
			if rd.try_item_self(hero, inv, "item_manta", t, mana, tag, push, "self_dispel") then return true end
			if not self_only and rd.try_item_self(hero, inv, "item_dc_force_boots", t, mana, tag, push, "self_dispel") then return true end
			if not self_only and rd.try_item_self(hero, inv, "item_force_boots", t, mana, tag, push, "self_dispel") then return true end
			if not magic_imm and (self_hp < 0.58 or adj_threat >= 2 or self_burst >= 0.15) then
				if rd.try_item_self(hero, inv, "item_black_king_bar", t, mana, tag, push, "self_dispel_bkb") then return true end
			end
		end
	end

	if ally_need_cc then
		table.sort(allies, function(a, b) return a.hp < b.hp end)
		for _, a in ipairs(allies) do
			if a.cc then
				if not self_sil and not channeling then
					for i = 1, #rd.DISPEL_SPELLS do
						local ab = rd.find_spell(spells, rd.DISPEL_SPELLS[i])
						if ab and rd.cast_spell_on(hero, ab, a.npc, nil, a.d, tag, push) then
							log("reactive", "ally_dispel_spell", Ability.GetName(ab), string.format("d=%.0f", a.d))
							return true
						end
					end
				end
				if allow_items and inv and not self_muted then
					if rd.try_item_ally(hero, inv, "item_lotus_orb", a, t, mana, tag, push, "ally_dispel") then return true end
					if rd.try_item_ally(hero, inv, "item_disperser", a, t, mana, tag, push, "ally_dispel") then return true end
				end
			end
		end
	end

	if self_panic then
		local reason = string.format("self_panic hp=%.2f b=%.2f ttk=%.1f adj=%d", self_hp, self_burst, self_ttk, adj_threat)
		if allow_items and inv and not self_muted then
			if rd.try_item_self(hero, inv, "item_faerie_fire", t, mana, tag, push, reason) then return true end
			if rd.try_item_self(hero, inv, "item_greater_faerie_fire", t, mana, tag, push, reason) then return true end
			local wand_min = (self_hp < 0.22) and 3 or 5
			if rd.try_item_self(hero, inv, "item_magic_wand", t, mana, tag, push, reason, wand_min) then return true end
			if rd.try_item_self(hero, inv, "item_holy_locket", t, mana, tag, push, reason, wand_min) then return true end
			if rd.try_item_self(hero, inv, "item_magic_stick", t, mana, tag, push, reason, wand_min) then return true end
			if rd.try_item_self(hero, inv, "item_dark_carnival_health_potion", t, mana, tag, push, reason) then return true end
			if self_hp < 0.32 or self_ttk < 1.2 then
				if rd.try_item_self(hero, inv, "item_cheese", t, mana, tag, push, reason) then return true end
				if rd.try_item_self(hero, inv, "item_royale_with_cheese", t, mana, tag, push, reason) then return true end
			end
			if enemies_950 > 0 and not self_disarm and not NPC.HasModifier(hero, "modifier_item_satanic_unholy") then
				if rd.try_item_self(hero, inv, "item_satanic", t, mana, tag, push, reason) then return true end
			end
			if enemies_950 > 0 and not NPC.HasModifier(hero, "modifier_item_bloodstone_active") then
				if rd.try_item_self(hero, inv, "item_bloodstone", t, mana, tag, push, reason) then return true end
			end
			if not magic_imm and (self_hp < 0.40 or self_burst >= 0.20 or self_ttk < 1.5) then
				if rd.try_item_self(hero, inv, "item_black_king_bar", t, mana, tag, push, reason) then return true end
			end
		end
		if not self_sil then
			for i = 1, #rd.SELF_SAVE_SPELLS do
				local kw = rd.SELF_SAVE_SPELLS[i]
				local ok_kw = true
				if kw == "blade_fury" and magic_imm then ok_kw = false
				elseif kw == "cold_embrace" and not (self_hp < 0.28 or self_ttk < 0.9) then ok_kw = false
				elseif kw == "snakekiss" and self_hp >= 0.30 and NPC.HasModifier(hero, "modifier_item_bloodstone_active") then ok_kw = false end
				if ok_kw then
					local ab = rd.find_spell(spells, kw)
					if ab and rd.cast_spell_on(hero, ab, hero, nil, 0, tag, push) then
						local anm = Ability.GetName(ab)
						log("reactive", reason, anm)
						if rd.shared and rd.shared.think_log then
							rd.shared.think_log("SAVE", "sp:" .. anm, string.format("60Hz Сейв-скилл %s | %s", anm, tostring(reason)), 1.0)
						end
						return true
					end
				end
			end
			if mana_frac >= 0.12 then
				local voodoo = rd.find_spell(spells, "voodoo_restoration")
				if voodoo and Ability.GetLevel(voodoo) > 0 and not Ability.GetToggleState(voodoo) then
					local last_v = sent[Entity.GetIndex(voodoo)]
					if not last_v or t - last_v >= 0.5 then
						Ability.Toggle(voodoo, false, push, true, tag)
						mark(voodoo)
						log("reactive", reason, Ability.GetName(voodoo))
						return true
					end
				end
			end
		end
		if allow_items and inv and not self_muted then
			if rd.try_item_self(hero, inv, "item_crimson_guard", t, mana, tag, push, reason) then return true end
			if rd.try_item_self(hero, inv, "item_pipe", t, mana, tag, push, reason) then return true end
			if rd.try_item_self(hero, inv, "item_guardian_greaves", t, mana, tag, push, reason) then return true end
			if rd.try_item_self(hero, inv, "item_mekansm", t, mana, tag, push, reason) then return true end
			if rd.try_item_self(hero, inv, "item_caduceus", t, mana, tag, push, reason) then return true end
			if self_hp < 0.34 or self_ttk < 1.2 or self_burst >= 0.22 then
				if not self_only and NPC.HasModifier(hero, "modifier_item_dark_carnival_relic_shukuchi")
					and not NPC.HasModifier(hero, "modifier_item_dark_carnival_relic_unicycle") then
					if rd.try_item_self(hero, inv, "item_dark_carnival_souvenir_activator", t, mana, tag, push, reason .. " shukuchi") then return true end
				end
				if not self_only and rd.try_item_self(hero, inv, "item_dc_force_boots", t, mana, tag, push, reason) then return true end
				if not self_only and rd.try_item_self(hero, inv, "item_force_boots", t, mana, tag, push, reason) then return true end
				if not magic_imm and not atk_imm then
					if rd.try_item_self(hero, inv, "item_ghost", t, mana, tag, push, reason) then return true end
				end
				if not untarget then
					if rd.try_item_self(hero, inv, "item_book_of_shadows", t, mana, tag, push, reason) then return true end
				end
				if not self_only and (self_hp < 0.30 or self_ttk < 1.0) then
					if rd.try_item_self(hero, inv, "item_wind_waker", t, mana, tag, push, reason) then return true end
				end
			end
		end
	end

	if ally_need_save then
		table.sort(allies, function(a, b) return (a.hp - a.burst * 0.5) < (b.hp - b.burst * 0.5) end)
		local top_a = nil
		for i = 1, #allies do
			if allies[i].panic and (enemies_950 > 0 or allies[i].burst >= 0.22) then
				top_a = allies[i]
				break
			end
		end
		if top_a then
			local treason = string.format("team_save ally_hp=%.2f b=%.2f d=%.0f", top_a.hp, top_a.burst, top_a.d)
			if allow_items and inv and not self_muted then
				if rd.try_item_self(hero, inv, "item_crimson_guard", t, mana, tag, push, treason) then return true end
				if rd.try_item_self(hero, inv, "item_pipe", t, mana, tag, push, treason) then return true end
				if rd.try_item_self(hero, inv, "item_guardian_greaves", t, mana, tag, push, treason) then return true end
				if rd.try_item_self(hero, inv, "item_mekansm", t, mana, tag, push, treason) then return true end
				if top_a.d <= 1000 and rd.try_item_self(hero, inv, "item_caduceus", t, mana, tag, push, treason) then return true end
			end
			if not self_sil then
				for _, a in ipairs(allies) do
					if a.panic and (enemies_950 > 0 or a.burst >= 0.22) then
						for i = 1, #rd.TEAM_SAVE_SPELLS do
							local kw = rd.TEAM_SAVE_SPELLS[i]
							local ab = rd.find_spell(spells, kw)
							if ab then
								if kw == "voodoo_restoration" then
									if a.d <= 650 and mana_frac >= 0.12 and Ability.GetLevel(ab) > 0 and not Ability.GetToggleState(ab) then
										local last_v = sent[Entity.GetIndex(ab)]
										if not last_v or t - last_v >= 0.5 then
											Ability.Toggle(ab, false, push, true, tag)
											mark(ab)
											log("reactive", treason, Ability.GetName(ab))
											return true
										end
									end
								elseif kw == "solar_guardian" then
									if not channeling and a.hp < 0.30 and self_hp > 0.50 and rd.cast_spell_on(hero, ab, a.npc, nil, a.d, tag, push) then
										log("reactive", treason, Ability.GetName(ab))
										return true
									end
								elseif kw == "cold_embrace" then
									if (a.hp < 0.32 or a.burst >= 0.26) and rd.cast_spell_on(hero, ab, a.npc, nil, a.d, tag, push) then
										log("reactive", treason, Ability.GetName(ab))
										return true
									end
								elseif kw == "guardian_angel" then
									if rd.cast_spell_on(hero, ab, a.npc, 1150, a.d, tag, push) then
										log("reactive", treason, Ability.GetName(ab))
										return true
									end
								elseif not ((kw == "shallow_grave" or kw == "false_promise") and fight.save_protected(a.npc)) then
									if rd.cast_spell_on(hero, ab, a.npc, nil, a.d, tag, push) then
										log("reactive", treason, Ability.GetName(ab))
										return true
									end
								end
							end
						end
					end
				end
			end
			if allow_items and inv and not self_muted then
				for _, a in ipairs(allies) do
					if a.panic and (enemies_950 > 0 or a.burst >= 0.22) then
						if a.hp < 0.26 and not NPC.HasState(a.npc, UNTARGETABLE) then
							if rd.try_item_ally(hero, inv, "item_book_of_shadows", a, t, mana, tag, push, treason) then return true end
						end
						if rd.try_item_ally(hero, inv, "item_glimmer_cape", a, t, mana, tag, push, treason) then return true end
						if rd.try_item_ally(hero, inv, "item_pavise", a, t, mana, tag, push, treason) then return true end
						if rd.try_item_ally(hero, inv, "item_solar_crest", a, t, mana, tag, push, treason) then return true end
					end
				end
			end
		end
	end

	return false
end

do
	local prev_reset = fight._reset_brains
	fight._reset_brains = function()
		if prev_reset then prev_reset() end
		rd.reset()
	end
end

do
local B_VECTOR = (Enum and Enum.AbilityBehavior and Enum.AbilityBehavior.DOTA_ABILITY_BEHAVIOR_VECTOR_TARGETING) or 1073741824
local B_AUTOCAST = (Enum and Enum.AbilityBehavior and Enum.AbilityBehavior.DOTA_ABILITY_BEHAVIOR_AUTOCAST) or 4096
local TEAM_FRIENDLY_BIT = 1
local function cast_vector(ability, sx, sy, ex, ey, ctx)
	local player = ctx.player or Players.GetLocal()
	if not player then return false end
	local hz = Entity.GetAbsOrigin(ctx.hero).z
	local sp, ep = Vector(sx, sy, hz), Vector(ex, ey, hz)
	local push = ctx.push == true
	local v_ord = (Enum and Enum.UnitOrder and Enum.UnitOrder.DOTA_UNIT_ORDER_VECTOR_TARGET_POSITION) or 30
	local ok1, r1 = pcall(Player.PrepareUnitOrders, player, v_ord, nil, ep, ability,
		Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, ctx.hero, false, false, push, true, ctx.tag)
	if not ok1 or r1 == false then return false end
	local ok2, r2 = pcall(Player.PrepareUnitOrders, player, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_POSITION, nil, sp, ability,
		Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, ctx.hero, false, false, push, true, ctx.tag)
	if not ok2 or r2 == false then return false end
	mark(ability)
	return true
end
local hb = {
	DISPATCH = {},
	vac_x = nil, vac_y = nil, vac_t = -99,
	acorn_x = nil, acorn_y = nil, acorn_t = -99,
	ward_x = nil, ward_y = nil, ward_t = -99,
	shrap_zones = {},
	mine_x = nil, mine_y = nil, mine_t = -99,
	stance_t = -99,
	last_ac_t = -99,
	last_cane_t = -99,
	chan_stop_t = -99,
	arctic_ff_t = -99,
	clone_micro_t = -99,
	clone_atk_t = -99,
	summon_micro_t = -99,
}
function hb.reset()
	hb.vac_x, hb.vac_y, hb.vac_t = nil, nil, -99
	hb.acorn_x, hb.acorn_y, hb.acorn_t = nil, nil, -99
	hb.ward_x, hb.ward_y, hb.ward_t = nil, nil, -99
	hb.shrap_zones = {}
	hb.mine_x, hb.mine_y, hb.mine_t = nil, nil, -99
	hb.stance_t = -99
	hb.last_ac_t = -99
	hb.last_cane_t = -99
	hb.chan_stop_t = -99
	hb.arctic_ff_t = -99
	hb.clone_micro_t = -99
	fight.clone_micro_t = -99
	hb.clone_atk_t = -99
	hb.summon_micro_t = -99
	hb.ship, hb.kk_pending, hb.marci_lift, hb.shell, hb.void_pull, hb.tmad, hb.tazer_buff = nil, nil, nil, nil, nil, nil, nil
	hb.medic_windup_t, hb.leap_t, hb.zones, hb.gyro_mis, hb.gyro_flak, hb.oracle_edict = nil, nil, nil, nil, nil, nil
	hb.sb_ward_check, hb.sb_ward_at, hb.axe_rotor, hb.axe_drum, hb.tide_hit = nil, nil, nil, nil, nil
	hb.tc_next, hb.tc_esc, hb.aw_field, hb.aw_tick_t, hb.bul_t = nil, nil, nil, nil, nil
end
function hb.valid_ab(ab)
	if not ab or not Entities.Contains(ab) then return false end
	if Entity.IsAbility then
		local ok, is_a = pcall(Entity.IsAbility, ab)
		if not (ok and is_a) then return false end
	end
	return true
end
function hb.find_ab(hero, names, allow_fn)
	local seen = false
	for pass = 1, 2 do
		for i = 1, #names do
			local n = names[i]
			if pass == 2 then
				local base = fight.managed_spell(n) and n:gsub("_dc$", "") or nil
				n = base and (base == n and n .. "_dc" or base)
			end
			local ab = n and NPC.GetAbility(hero, n)
			if hb.valid_ab(ab) and not Ability.IsHidden(ab) then
				seen = true
				if (Ability.GetLevel(ab) or 0) > 0
					and (i == #names or not Ability.IsActivated or Ability.IsActivated(ab) ~= false) then
					if allow_fn and allow_fn(ab) == false then return nil end
					return ab
				end
			end
		end
		if seen then return nil end
	end
	return nil
end
function hb.ready_ok(hero, ab, ctx)
	if not ab or not ready(hero, ab) or fight.ward_lethal(ab, ctx) or fight.hold_damage(ab, ctx) then return false end
	local blk = fight.ab_block and fight.ab_block[Entity.GetIndex(ab)]
	local bleft = blk and (blk - GameRules.GetGameTime())
	if bleft and bleft > 0 and bleft <= 3 then return false end
	local cp = fight.cast_delay(ab, 0)
	if ctx and ctx.max_cast_point and cp > ctx.max_cast_point then return false end
	if ctx and ctx.boss_fight and not fight.boss_spell_ok(ctx, ab, cp) then return false end
	return true, cp
end
function hb.ab_beh(ab)
	return Ability.GetBehavior(ab, false) or Ability.GetBehavior(ab) or 0
end
function hb.ab_range(hero, ab, fallback)
	local base = Ability.GetCastRange(ab) or 0
	if base <= 0 then base = fallback or 0 end
	return base > 0 and (base + (NPC.GetCastRangeBonus(hero) or 0)) or 0
end
function hb.has_mod(hero, mod_name)
	if NPC.HasModifier(hero, mod_name) then return true end
	local key = type(mod_name) == "string" and mod_name:match("^modifier_item_dark_carnival_relic_(.+)$")
	return key ~= nil and fight.has_relic ~= nil and fight.has_relic(hero, key)
end
function hb.enemies_in(units, px, py, r)
	local n, score = 0, 0
	local r2 = r * r
	for i = 1, #units do
		local u = units[i]
		local dx, dy = u.x - px, u.y - py
		if dx * dx + dy * dy <= r2 then
			n = n + 1
			score = score + (u.weight or 1)
		end
	end
	return n, score
end
function hb.best_ally(hero, rng, mode, units, cap, fr)
	local hx, hy = origin(hero)
	local team = Entity.GetTeamNum(hero)
	local all_h = fight.heroes()
	local best, best_v = nil, -99999
	for i = 1, #all_h do
		local a = all_h[i]
		if a ~= hero and Entities.Contains(a) and Entity.IsAlive(a) and not Entity.IsDormant(a) and not NPC.IsIllusion(a)
			and Entity.GetTeamNum(a) == team then
			local ax, ay = origin(a)
			local d = dist(hx, hy, ax, ay)
			if rng <= 0 or d <= rng + 40 then
				local ahp = Entity.GetHealth(a) / math.max(1, Entity.GetMaxHealth(a))
				if mode == "hurt" then
					local sc = (1.0 - ahp) * 100 - d * 0.01
					if sc > best_v and ahp < (cap or 2) then best_v, best = sc, a end
				elseif mode == "mana" then
					local mxm = NPC.GetMaxMana(a) or 0
					if mxm > 0 then
						local amp = (NPC.GetMana(a) or 0) / mxm
						local sc = (1.0 - amp) * 100 - d * 0.01
						if sc > best_v then best_v, best = sc, a end
					end
				elseif mode == "frontline" then
					local near_n = units and hb.enemies_in(units, ax, ay, fr or 420) or 0
					local sc = near_n * 10 + (1.0 - ahp) * 5 - d * 0.005
					if sc > best_v then best_v, best = sc, a end
				end
			end
		end
	end
	return best
end
function hb.hero_forward(hero)
	local ok_r, rot = pcall(Entity.GetRotation, hero)
	if not (ok_r and rot and rot.GetForward) then return nil, nil end
	local ok_f, fwd = pcall(rot.GetForward, rot)
	if not (ok_f and fwd) then return nil, nil end
	local fl = math.sqrt(fwd.x * fwd.x + fwd.y * fwd.y)
	if fl < 0.001 then return nil, nil end
	return fwd.x / fl, fwd.y / fl
end
function hb.cast_nt(ab, ctx)
	local cp = fight.cast_delay(ab, 0)
	local flags = hb.ab_beh(ab)
	if Ability.CastNoTarget(ab, false, ctx.push == true, true, ctx.tag) == false then return false end
	mark(ab)
	return true, cp, (cp <= 0.03 and has(flags, B_NO_TARGET))
end
function hb.cast_tgt(ab, tgt, ctx)
	if not (tgt and Entities.Contains(tgt)) or not fight.target_ready(ctx, ab, tgt) then return false end
	if ctx.hero and tgt ~= ctx.hero and Entity.GetTeamNum(tgt) ~= Entity.GetTeamNum(ctx.hero) then
		if Entity.IsNPC(tgt) and (NPC.HasModifier(tgt, "modifier_dark_carnival_elite_shell_counterspell") or not fight.hittable(tgt)) then return false end
		local r = hb.ab_range(ctx.hero, ab, 0)
		if r > 0 then
			local hx, hy = origin(ctx.hero)
			local tx, ty = origin(tgt)
			if dist(hx, hy, tx, ty) > math.max(r, 150) + 150 then return false end
		end
	end
	local cp = fight.cast_delay(ab, 0)
	if Ability.CastTarget(ab, tgt, false, ctx.push == true, true, ctx.tag) == false then return false end
	mark(ab)
	return true, cp, false
end
function hb.promised(a)
	return hb.has_mod(a, "modifier_oracle_false_promise_timer_dc") or hb.has_mod(a, "modifier_oracle_false_promise_timer")
		or hb.has_mod(a, "modifier_oracle_false_promise_dc") or hb.has_mod(a, "modifier_oracle_false_promise")
end
function hb.graved(a)
	return hb.has_mod(a, "modifier_dazzle_shallow_grave") or hb.has_mod(a, "modifier_dazzle_shallow_grave_dc")
end
function hb.observe_support(hero, t, key)
	local state = hb[key]
	if not state or state.owner ~= hero or t < state.t then
		state = {owner = hero, t = t, rows = {}}
		hb[key] = state
	elseif t - state.t < 0.09 then
		return state.rows
	end
	local rows = state.rows
	local team = Entity.GetTeamNum(hero)
	state.t = t
	local function observe(u)
		if not Entities.Contains(u) or not Entity.IsAlive(u) or Entity.IsDormant(u) or Entity.GetTeamNum(u) ~= team or NPC.IsIllusion(u)
			or NPC.HasState(u, Enum.ModifierState.MODIFIER_STATE_OUT_OF_GAME) then return end
		local x, y = origin(u)
		local hp, maxhp = Entity.GetHealth(u), math.max(1, Entity.GetMaxHealth(u))
		local id = Entity.GetIndex(u)
		local a = rows[id]
		if not a or a.unit ~= u or t - a.t > 0.85 then
			a = {unit = u, vx = 0, vy = 0}
			rows[id] = a
		elseif t > a.t then
			local dt = t - a.t
			local dx, dy = (x - a.x) / dt, (y - a.y) / dt
			if dx * dx + dy * dy > 800 * 800 then dx, dy = 0, 0 end
			a.vx, a.vy = dx * 0.68 + a.vx * 0.32, dy * 0.68 + a.vy * 0.32
			local loss = a.hp / a.cap - hp / maxhp
			if loss >= 0.008 and a.cap == maxhp then
				a.damage = math.min(0.65, loss + ((a.hit and t - a.hit < 0.50) and a.damage * 0.75 or 0))
				a.hit = t
			end
		end
		a.x, a.y, a.t, a.hp, a.cap = x, y, t, hp, maxhp
	end
	observe(hero)
	if not fight.brawl then
		for _, u in ipairs(fight.heroes()) do
			if u ~= hero then observe(u) end
		end
	end
	for id, a in pairs(rows) do
		if a.t ~= t then rows[id] = nil end
	end
	return rows
end
function hb.support_rows(hero, ctx)
	if ctx.support_rows then return ctx.support_rows end
	local t = GameRules.GetGameTime()
	local hx, hy = origin(hero)
	local rows = {}
	for _, a in pairs(hb.observe_support(hero, t, "support_samples")) do
		local u = a.unit
		if Entities.Contains(u) and Entity.IsAlive(u) and not Entity.IsDormant(u) and not NPC.IsIllusion(u)
			and not hb.has_mod(u, "modifier_arc_warden_tempest_double") and not hb.has_mod(u, "modifier_arc_warden_tempest_double_dc")
			and Entity.GetTeamNum(u) == Entity.GetTeamNum(hero) then
			local x, y = origin(u)
			local hp, cap = Entity.GetHealth(u), math.max(1, Entity.GetMaxHealth(u))
			local drop = a.hit and t - a.hit <= 0.48 and cap == a.cap and a.damage or 0
			rows[#rows + 1] = {unit = u, x = x, y = y, d = dist(hx, hy, x, y), hp = hp / cap, missing = cap - hp, drop = drop,
				near = hb.enemies_in(ctx.units, x, y, 480), id = Entity.GetIndex(u)}
		end
	end
	ctx.support_rows = rows
	return rows
end
function hb.urgent_lethal(hero, ctx, rng, cloak, spell)
	local pick, best, deadline
	for _, a in ipairs(hb.support_rows(hero, ctx)) do
		if a.d <= rng and not hb.graved(a.unit) and not hb.promised(a.unit) then
			local tti = spell and fight.lethal_eta(a.unit, ctx.diff)
			if tti then
				if not deadline then
					local lag = 0.045
					if NetChannel and NetChannel.GetAvgLatency then
						local ok, v = pcall(NetChannel.GetAvgLatency, 0)
						if ok and type(v) == "number" and v >= 0 and v < 1 then lag = v end
					end
					deadline = fight.cast_delay(spell, 0.30) + lag
				end
				if tti >= deadline and (not best or 4 - tti > best) then pick, best = a.unit, 4 - tti end
			end
			local stunned = NPC.IsStunned(a.unit)
			local danger = a.near > 0 or a.drop >= 0.02 or (#ctx.units > 0 and stunned)
			local risk = a.hp - math.min(0.19, a.drop * 0.70)
			if (danger or (a.hp < 0.20 and #ctx.units > 0)) and (a.hp < 0.34 or risk < 0.27 or (cloak and a.near >= 3 and a.hp < 0.39)) then
				local sc = 1 - risk + math.min(3, a.near) * 0.04 + (stunned and 0.1 or 0)
				if not best or sc > best then pick, best = a.unit, sc end
			end
		end
	end
	return pick
end
function hb.future_hits(units, x, y, radius, delay)
	local n, score = 0, 0
	for _, u in ipairs(units) do
		if u.visible ~= false and not u.decoy and not u.attack_only and (u.hp or 1) > 0 then
			local dx, dy = u.x - x + (u.vx or 0) * delay, u.y - y + (u.vy or 0) * delay
			if dx * dx + dy * dy <= radius * radius then
				n, score = n + 1, score + (u.weight or 1)
			end
		end
	end
	return n, score
end
function hb.intercept(u, hx, hy, prep, speed, range)
	if not speed or speed <= 0 or not range or range <= 0 then return nil end
	return hb.icept(u, hx, hy, prep, speed, range)
end
function hb.magic_hit(hero, u, raw)
	local mr = NPC.GetMagicalArmorValue and NPC.GetMagicalArmorValue(u.npc)
	if type(mr) ~= "number" or mr > 1 or mr < -1 then mr = 0.25 end
	local amp = NPC.GetBaseSpellAmp and NPC.GetBaseSpellAmp(hero) or 0
	if math.abs(amp) > 1 then amp = amp / 100 end
	return math.floor(raw * math.max(0, 1 + amp) * (1 - mr))
end
function hb.magic_finish(hero, u, raw, eta)
	local hp = u and u.npc and Entity.GetHealth(u.npc)
	if not hp or hp <= 0 or raw <= 0 or fight.expected_health(u, hp, GameRules.GetGameTime(), eta) <= 0 then return false end
	local need = math.max(hp, u.hp or 0) + math.max(0, NPC.GetHealthRegen and NPC.GetHealthRegen(u.npc) or 0) * eta
	local dealt = hb.magic_hit(hero, u, raw)
	if need > dealt then return false end
	if NPC.GetBarriers then
		local ok, bar = pcall(NPC.GetBarriers, u.npc)
		if not ok then return false end
		if type(bar) == "table" then
			need = need + (bar.magic and tonumber(bar.magic.current) or 0) + (bar.all and tonumber(bar.all.current) or 0)
		end
	end
	return need <= dealt
end
function hb.cone_aim(targets)
	local best, n, score = nil, 0, 0
	local function aim(a)
		local hits, total, priority = 0, 0, false
		for _, p in ipairs(targets) do
			local delta = math.abs((p.a - a + math.pi) % (2 * math.pi) - math.pi)
			if delta <= p.half + 1e-6 then
				hits, total = hits + 1, total + p.weight - 0.18 * delta / p.half
				priority = priority or p.elite
			end
		end
		if (hits >= 2 or priority) and (hits > n or (hits == n and total > score)) then
			best, n, score = a, hits, total
		end
	end
	for _, p in ipairs(targets) do
		aim(p.a)
		aim(p.a - p.half)
		aim(p.a + p.half)
	end
	return best, n
end
function hb.blast_cone(ctx, hx, hy, units, range, narrow, wide, speed, near, delay)
	local targets = {}
	for _, u in ipairs(units) do
		if u.visible ~= false and not (u.decoy or u.immune or u.attack_only or u.prio_destroy) and (u.hp or 1) > 0 then
			local x, y = u.x - hx, u.y - hy
			local t = delay + math.sqrt(x * x + y * y) / speed
			x, y = x + (u.vx or 0) * t, y + (u.vy or 0) * t
			local d = math.sqrt(x * x + y * y)
			if d > 0 and d <= range then
				local width = narrow + (wide - narrow) * d / range
				local elite = fight.elite(u)
				targets[#targets + 1] = {a = math.atan(y, x), half = math.atan(width / d), elite = elite,
					weight = 1 + (elite and 2 or 0) + (d <= near and 0.6 or 0) + (ctx.focus and u.npc == ctx.focus.npc and 0.2 or 0)}
			end
		end
	end
	local best, n = hb.cone_aim(targets)
	if best then return hx + math.cos(best) * (range - 1), hy + math.sin(best) * (range - 1), n end
	return nil
end
function hb.radius(ab, default)
	local r = special(ab, {"radius", "aoe_radius", "damage_radius", "leap_radius"})
	return (r >= 80 and r <= 1600) and r or default
end
function hb.can_channel(ctx, clearance)
	if ctx.dodge_pending or ctx.dodge_only or ctx.kiting or ctx.trapped or ctx.spotlight or ctx.finale_volley then return false end
	if ctx.tag == "dc_selfplay" and not fight.brawl and rd.shared and rd.shared.dc_spotlight_active then return false end
	local x, y = origin(ctx.hero)
	local danger = ctx.danger_fn or (rd.shared and rd.shared.danger_at)
	if danger and (danger(x, y) or 0) > 0.25 then return false end
	clearance = clearance or 0
	for _, u in ipairs(ctx.units) do
		if dist(x, y, u.x, u.y) < clearance or dist(x, y, u.x + (u.vx or 0) * 0.45, u.y + (u.vy or 0) * 0.45) < clearance then
			return false
		end
	end
	return true
end
function hb.contact(ctx, radius, delay)
	local x, y = origin(ctx.hero)
	local n, elite = 0, false
	for _, u in ipairs(ctx.units) do
		if u.visible ~= false and not u.decoy and not u.attack_only and (u.hp or 1) > 0 then
			local r = radius + math.min(48, (u.hull or 0) * 0.5)
			if dist(x, y, u.x + (u.vx or 0) * delay, u.y + (u.vy or 0) * delay) <= r then
				n = n + 1
				if fight.elite(u) then elite = true end
			end
		end
	end
	return n, elite
end
function fight.contact_targets(ab, units, hx, hy, fallback)
	local r = special(ab, {"radius", "whirling_radius", "rebuke_radius"})
	if r < 100 or r > 1000 then r = fallback end
	local limit = (r - 18) ^ 2
	local lead = math.min(0.55, fight.cast_delay(ab, 0) + 0.06)
	local hits, score = {}, 0
	for _, u in ipairs(units) do
		if u.visible ~= false and not u.decoy and not u.attack_only then
			local dx, dy = u.x - hx, u.y - hy
			local px, py = dx + (u.vx or 0) * lead, dy + (u.vy or 0) * lead
			if dx * dx + dy * dy <= limit and px * px + py * py <= limit then
				hits[#hits + 1] = u
				score = score + (u.weight or 1)
			end
		end
	end
	return #hits, score, hits
end
function hb.active_zones(key, hero, t)
	hb.zones = hb.zones or {}
	local list = hb.zones[key]
	if not list or list.owner ~= hero then
		list = {owner = hero}
		hb.zones[key] = list
	end
	for i = #list, 1, -1 do
		if t < list[i].at or t >= list[i].expires then table.remove(list, i) end
	end
	return list
end
function hb.new_zone(key, ctx, radius, range, delay, spacing, minimum, weight, most_hits)
	local hx, hy = origin(ctx.hero)
	local list = hb.active_zones(key, ctx.hero, GameRules.GetGameTime())
	local function free(x, y)
		for _, p in ipairs(list) do
			if dist(x, y, p.x, p.y) < spacing then return false end
		end
		return true
	end
	local x, y, score, hits = fight.best_circle(hx, hy, ctx.units, radius, range, delay, ctx.focus)
	if not x or (hits < minimum and score < weight) then return nil end
	if free(x, y) then return x, y end
	local other = {}
	for _, u in ipairs(ctx.units) do
		if free(u.x + (u.vx or 0) * delay, u.y + (u.vy or 0) * delay) then other[#other + 1] = u end
	end
	if #other == 0 then return nil end
	x, y, score, hits = fight.best_circle(hx, hy, other, radius, range, delay, nil)
	if x and free(x, y) and (hits >= minimum or score >= weight) then return x, y end
	return nil
end
function hb.place(key, ab, x, y, ctx, duration, radius)
	local ok, cp, inst = hb.cast_pos(ab, x, y, ctx)
	if ok then
		local t = GameRules.GetGameTime()
		hb[key .. "_x"], hb[key .. "_y"], hb[key .. "_t"] = x, y, t
		if duration then
			local list = hb.active_zones(key, ctx.hero, t)
			if #list >= 8 then table.remove(list, 1) end
			list[#list + 1] = {x = x, y = y, at = t, expires = t + duration, radius = radius}
		end
	end
	return ok, cp, inst
end
function hb.line_hits(ctx, x, y, width, delay, speed)
	local hx, hy = origin(ctx.hero)
	local length = dist(hx, hy, x, y)
	if length < 1 then return 0 end
	local nx, ny = (x - hx) / length, (y - hy) / length
	local count, first, closest = 0, nil, math.huge
	for _, u in ipairs(ctx.units) do
		local dx, dy = u.x - hx, u.y - hy
		local sp = speed or 0
		local lead_t = math.min(1.5, delay + (sp > 0 and math.max(0, dx * nx + dy * ny) / sp or 0))
		dx, dy = dx + (u.vx or 0) * lead_t, dy + (u.vy or 0) * lead_t
		local along = dx * nx + dy * ny
		local radius = width + (u.hull or 0) * 0.5
		if along > 0 and along <= length + radius and math.abs(dx * ny - dy * nx) <= radius then
			count = count + 1
			if along < closest then first, closest = u, along end
		end
	end
	return count, first
end
function hb.cast_pos(ab, x, y, ctx)
	local cp = fight.cast_delay(ab, 0)
	if not cast_point(ab, x, y, ctx) then return false end
	return true, cp, false
end
function hb.cast_vec(ab, sx, sy, ex, ey, ctx)
	local cp = fight.cast_delay(ab, 0)
	if cast_vector(ab, sx, sy, ex, ey, ctx) then
		return true, cp, false
	end
	return false
end
fight.cast_vector = cast_vector
function hb.cast_vec_tgt(ab, tgt, ex, ey, ctx)
	local player = ctx.player or Players.GetLocal()
	if not player or not (tgt and Entities.Contains(tgt)) then return false end
	local cp = fight.cast_delay(ab, 0)
	local ep = Vector(ex, ey, Entity.GetAbsOrigin(ctx.hero).z)
	local push = ctx.push == true
	local v_ord = (Enum and Enum.UnitOrder and Enum.UnitOrder.DOTA_UNIT_ORDER_VECTOR_TARGET_POSITION) or 30
	local ok1, r1 = pcall(Player.PrepareUnitOrders, player, v_ord, nil, ep, ab,
		Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, ctx.hero, false, false, push, true, ctx.tag)
	if not ok1 or r1 == false then return false end
	local ok2, r2 = pcall(Player.PrepareUnitOrders, player, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_TARGET, tgt, Vector(0, 0, 0), ab,
		Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, ctx.hero, false, false, push, true, ctx.tag)
	if not ok2 or r2 == false then return false end
	mark(ab)
	return true, cp, false
end
fight.cast_vec_tgt = hb.cast_vec_tgt
hb.SKIP_AUTOCAST = {
	lina_dragon_slave = "off", hoodwink_acorn_shot = true, snapfire_firesnap_cookie = true, axe_culling_blade = true,
	marci_grapple = true, marci_grapple_throw = true, mars_spear = true, shredder_timber_chain = true,
	dawnbreaker_celestial_hammer = true, marci_rebound = true, marci_companion_run = true,
	techies_suicide = true, techies_suicide_launch = true,
}
function fight.ensure_autocasts(hero, ctx, allow_fn)
	if not hero or not Entities.Contains(hero) or not Entity.IsAlive(hero) or NPC.HasState(hero, SILENCED) then return false end
	local t = GameRules.GetGameTime()
	if t < hb.last_ac_t then hb.last_ac_t = -99 end
	if t - hb.last_ac_t < 1.0 then return false end
	if (ctx and ctx.mana or 1) < 0.12 then return false end
	hb.last_ac_t = t
	if not Ability.GetAutoCastState or not Ability.ToggleMod then return false end
	for i = 0, 9 do
		local ab = NPC.GetAbilityByIndex(hero, i)
		if hb.valid_ab(ab) and (Ability.GetLevel(ab) or 0) > 0 and not Ability.IsHidden(ab) then
			local beh = hb.ab_beh(ab)
			if type(B_AUTOCAST) == "number" and B_AUTOCAST > 0 and has(beh, B_AUTOCAST) then
				local ok_n, an = pcall(Ability.GetName, ab)
				local skip = ok_n and type(an) == "string" and hb.SKIP_AUTOCAST[(an:lower():gsub("_dc$", ""))]
				local ok_s, st = pcall(Ability.GetAutoCastState, ab)
				if skip then
					if skip == "off" and ok_s and st then
						pcall(Ability.ToggleMod, ab, false, ctx and ctx.push == true or false, true, (ctx and ctx.tag) or "dc_ac")
						log("autocast off", an)
						return true
					end
				elseif ok_s and not st and (not allow_fn or allow_fn(ab)) then
					pcall(Ability.ToggleMod, ab, false, ctx and ctx.push == true or false, true, (ctx and ctx.tag) or "dc_ac")
					return true
				end
			end
		end
	end
	return false
end
hb.channels = {
	crystal_maiden = "crystal_maiden_freezing_field",
	hoodwink = "hoodwink_sharpshooter",
	mirana = "mirana_starfall",
	snapfire = "snapfire_mortimer_kisses",
	windrunner = "windrunner_powershot",
	oracle = "oracle_fortunes_end",
}
function fight.check_channel_stop(hero, tag, push, danger_fn, allow_fn)
	if not hero or not Entities.Contains(hero) or not Entity.IsAlive(hero) then return false end
	if not NPC.IsChannellingAbility(hero) then return false end
	local key = (NPC.GetUnitName(hero) or ""):lower():gsub("^npc_dota_hero_", ""):gsub("_dc$", "")
	local name = hb.channels[key]
	if not name then return false end
	if allow_fn then
		local cab = NPC.GetAbility(hero, name .. "_dc")
		if not hb.valid_ab(cab) then cab = NPC.GetAbility(hero, name) end
		if hb.valid_ab(cab) and allow_fn(cab) == false then return false end
	end
	local t = GameRules.GetGameTime()
	if t < hb.chan_stop_t then hb.chan_stop_t = -99 end
	if t - hb.chan_stop_t < 0.12 then return false end
	local pos = Entity.GetAbsOrigin(hero)
	local hx, hy = pos.x, pos.y
	local hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
	local in_hazard = danger_fn and (danger_fn(hx, hy) or 0) > 0
	local magic_imm = NPC.HasState(hero, MAGIC_IMMUNE)
	local hname = (NPC.GetUnitName(hero) or ""):lower()
	if hname:find("crystal_maiden", 1, true) then
		local stop_ab = NPC.GetAbility(hero, "crystal_maiden_freezing_field_stop_dc")
			or NPC.GetAbility(hero, "crystal_maiden_freezing_field_stop")
		if hb.valid_ab(stop_ab) and (not allow_fn or allow_fn(stop_ab)) and not Ability.IsHidden(stop_ab) and ready(hero, stop_ab) then
			local arctic = (t - (hb.arctic_ff_t or -99)) < 11.0 or hb.has_mod(hero, "modifier_item_dark_carnival_relic_arctic_coat")
			local units = fight.enemies(hero, pos, arctic and 1400 or 950)
			if in_hazard or (hp < 0.30 and not magic_imm) or (#units == 0) then
				Ability.CastNoTarget(stop_ab, false, push == true, true, tag or "dc_chan")
				mark(stop_ab)
				hb.chan_stop_t = t
				local why_cm = in_hazard and "опасность под ногами" or (#units == 0 and "нет врагов рядом" or "критически мало HP")
				log("chan_stop: CM freezing_field", why_cm)
				return true
			end
		end
		return false
	end
	if hname:find("hoodwink", 1, true) then
		local rel = NPC.GetAbility(hero, "hoodwink_sharpshooter_release")
		if hb.valid_ab(rel) and (not allow_fn or allow_fn(rel)) and not Ability.IsHidden(rel) and ready(hero, rel) then
			local units = fight.enemies(hero, pos, 340)
			local wm = NPC.GetModifier and NPC.GetModifier(hero, "modifier_hoodwink_sharpshooter_windup")
			local full = wm ~= nil and t - (Modifier.GetCreationTime(wm) or t) >= 3.0
			if in_hazard or hp < 0.34 or #units > 0 or full then
				Ability.CastNoTarget(rel, false, push == true, true, tag or "dc_chan")
				mark(rel)
				hb.chan_stop_t = t
				log("chan_stop: Hoodwink sharpshooter_release")
				return true
			end
		end
		return false
	end
	if hname:find("snapfire", 1, true) or hname:find("mirana", 1, true)
		or hname:find("windrunner", 1, true) or hname:find("oracle", 1, true) then
		local units = fight.enemies(hero, pos, 290)
		if in_hazard or (hp < 0.30 and not magic_imm) or (#units > 0 and hp < 0.50) then
			local player = Players.GetLocal()
			if player then
				Player.PrepareUnitOrders(player, Enum.UnitOrder.DOTA_UNIT_ORDER_STOP, nil, Vector(0, 0, 0), nil,
					Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, hero, false, false, push == true, true, tag or "dc_chan")
				hb.chan_stop_t = t
				log("chan_stop:", hname)
				return true
			end
		end
	end
	return false
end
function fight.micro_summons(hero, ctx)
	if fight.minions_enabled and not fight.minions_enabled() then return false end
	if not hero or not Entities.Contains(hero) or not Entity.IsAlive(hero) or not ctx or not ctx.units or #ctx.units == 0 then return false end
	local hname = (NPC.GetUnitName(hero) or ""):lower()
	if hname:find("arc_warden", 1, true) and hb.arc_warden_micro_clone then
		hb.arc_warden_micro_clone(hero, ctx)
	end
	return false
end
function fight.hero_brain_step(hero, ctx, allow_fn)
	if not hero or not Entities.Contains(hero) or not Entity.IsAlive(hero) or NPC.HasState(hero, SILENCED) or #ctx.units == 0 then
		return false, 0, false
	end
	local hname = (NPC.GetUnitName(hero) or ""):lower()
	local key = hname:gsub("^npc_dota_hero_", ""):gsub("_dc$", "")
	local fn = hb.DISPATCH[key]
	if not fn then return false, 0, false end
	fight.ensure_autocasts(hero, ctx, allow_fn)
	ctx._brain_declined = nil
	local fired, cp, inst = fn(hero, ctx, allow_fn)
	ctx._brain_declined = not fired
	if fired then
		return true, cp or 0.15, inst == true
	end
	return false, 0, false
end
do
	local prev_reset = fight._reset_brains
	fight._reset_brains = function()
		if prev_reset then prev_reset() end
		hb.reset()
	end
end
function hb.aw_is_my_double(hero, npc)
	if not npc or npc == hero or not Entities.Contains(npc) or not Entity.IsAlive(npc) or Entity.IsDormant(npc) then return false end
	if Entity.GetTeamNum(npc) ~= Entity.GetTeamNum(hero) then return false end
	local un = (NPC.GetUnitName(npc) or ""):lower()
	if not un:find("arc_warden", 1, true) then return false end
	if NPC.HasModifier(npc, "modifier_arc_warden_tempest_double")
		or NPC.HasModifier(npc, "modifier_item_dark_carnival_relic_riftshadow_crystal") then
		local own = Entity.GetOwner(npc)
		if own == hero then return true end
		if Entity.OwnedBy and Entity.OwnedBy(npc, hero) then return true end
		local lp = Players.GetLocal()
		if lp and Entity.IsControllableByPlayer and pcall(Entity.IsControllableByPlayer, npc, Player.GetPlayerID(lp)) then
			local ok_c, ctrl = pcall(Entity.IsControllableByPlayer, npc, Player.GetPlayerID(lp))
			if ok_c and ctrl then return true end
		end
		return lp and NPC.IsControllableByPlayer(npc, Player.GetPlayerID(lp)) or false
	end
	return false
end
fight.is_tempest_double = hb.aw_is_my_double
function hb.aw_clone_order(player, clone, ord, target, pos, ab, ctx)
	local push = ctx.push == true
	local ok = pcall(Player.PrepareUnitOrders, player, ord, target, pos or Vector(0, 0, 0), ab,
		Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, clone, false, false, push, true, ctx.tag)
	if ok and ab then
		mark(ab)
		hb.aw_clone_mark_cast(clone, ab)
	end
	return ok
end
function hb.aw_clone_mark_cast(clone, ab)
	hb.clone_busy_until = hb.clone_busy_until or {}
	local cp = fight.cast_delay(ab, 0.25)
	if cp < 0.05 then cp = 0.05 end
	hb.clone_busy_until[Entity.GetIndex(clone)] = GameRules.GetGameTime() + cp + 0.06
	hb.clone_atk_t = -99
end
function hb.aw_clone_in_cast_phase(clone, t)
	local bu = hb.clone_busy_until and hb.clone_busy_until[Entity.GetIndex(clone)]
	if bu and t < bu then return true end
	if Ability.IsInAbilityPhase then
		for i = 0, 5 do
			local a = NPC.GetAbilityByIndex(clone, i)
			if a and hb.valid_ab(a) then
				local ok_p, in_p = pcall(Ability.IsInAbilityPhase, a)
				if ok_p and in_p then return true end
			end
		end
	end
	return false
end
hb.AW_CLONE_SELF_ITEMS = {
	"item_black_king_bar", "item_satanic", "item_crimson_guard", "item_pipe",
	"item_guardian_greaves", "item_mekansm", "item_manta", "item_shivas_guard",
	"item_blade_mail", "item_bloodstone", "item_phase_boots", "item_buckler",
}
hb.AW_CLONE_TARGET_ITEMS = {
	"item_bloodthorn", "item_orchid", "item_sheepstick", "item_nullifier",
	"item_ethereal_blade", "item_dagon_5", "item_dagon_4", "item_dagon_3", "item_dagon_2", "item_dagon",
	"item_rod_of_atos", "item_diffusal_blade", "item_disperser",
}
hb.AW_CLONE_POINT_ITEMS = {
	"item_gungir", "item_veil_of_discord", "item_crellas_crozier",
}
function hb.aw_clone_use_items(player, clone, hero, units, focus, ctx)
	if NPC.HasState(clone, MUTED) then return false end
	local cx, cy = origin(clone)
	local cz = Entity.GetAbsOrigin(clone).z
	local chp = Entity.GetHealth(clone) / math.max(1, Entity.GetMaxHealth(clone))
	local cmana = NPC.GetMana(clone) or 0
	local inv = {}
	for slot = 0, 5 do
		local it = NPC.GetItemByIndex(clone, slot)
		if it and hb.valid_ab(it) then
			local ok_n, nm = pcall(Ability.GetName, it)
			if ok_n and nm and nm ~= "" and ctx.allow_item and ctx.allow_item(it) then inv[nm] = it end
		end
	end
	local mj = inv["item_mjollnir"]
	if mj and ready(clone, mj) and Ability.IsCastable(mj, cmana) then
		local tgt = (Entity.IsAlive(hero) and not NPC.HasModifier(hero, "modifier_item_mjollnir_static")) and hero or clone
		if not NPC.HasModifier(tgt, "modifier_item_mjollnir_static") then
			return hb.aw_clone_order(player, clone, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_TARGET, tgt, nil, mj, ctx)
		end
	end
	for i = 1, #hb.AW_CLONE_SELF_ITEMS do
		local nm = hb.AW_CLONE_SELF_ITEMS[i]
		local it = inv[nm]
		if it and ready(clone, it) and Ability.IsCastable(it, cmana) then
			local ok_use = true
			if nm == "item_satanic" then ok_use = chp < 0.72
			elseif nm == "item_black_king_bar" then ok_use = chp < 0.55 or ctx.big
			elseif nm == "item_shivas_guard" then ok_use = hb.enemies_in(units, cx, cy, 850) >= 2
			elseif nm == "item_blade_mail" then ok_use = hb.enemies_in(units, cx, cy, 400) >= 2 end
			if ok_use then
				return hb.aw_clone_order(player, clone, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_NO_TARGET, nil, nil, it, ctx)
			end
		end
	end
	for i = 1, #hb.AW_CLONE_POINT_ITEMS do
		local nm = hb.AW_CLONE_POINT_ITEMS[i]
		local it = inv[nm]
		if it and ready(clone, it) and Ability.IsCastable(it, cmana) then
			local rng = hb.ab_range(clone, it, 950)
			local x, y, sc, hits = fight.best_circle(cx, cy, units, 420, rng, 0.2, focus)
			if x and (hits >= 2 or sc >= 2.2) then
				return hb.aw_clone_order(player, clone, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_POSITION, nil, Vector(x, y, cz), it, ctx)
			end
		end
	end
	for i = 1, #hb.AW_CLONE_TARGET_ITEMS do
		local nm = hb.AW_CLONE_TARGET_ITEMS[i]
		local it = inv[nm]
		if it and ready(clone, it) and Ability.IsCastable(it, cmana) then
			local rng = hb.ab_range(clone, it, 850)
			local u = fight.best_unit(cx, cy, units, rng, 0, focus, true)
			if u and (u.big or u.hero or #units >= 2) then
				return hb.aw_clone_order(player, clone, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_TARGET, u.npc, nil, it, ctx)
			end
		end
	end
	local midas = inv["item_hand_of_midas"]
	if midas and ready(clone, midas) and Ability.IsCastable(midas, cmana) then
		local rng = hb.ab_range(clone, midas, 600)
		for i = 1, #units do
			local u = units[i]
			if not u.big and not u.hero and dist(cx, cy, u.x, u.y) <= rng then
				return hb.aw_clone_order(player, clone, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_TARGET, u.npc, nil, midas, ctx)
			end
		end
	end
	return false
end
function hb.arc_warden_micro_clone(hero, ctx)
	local t = GameRules.GetGameTime()
	if t < hb.clone_micro_t then hb.clone_micro_t, hb.clone_atk_t, hb.clone_busy_until = -99, -99, {} end
	if t - hb.clone_micro_t < 0.06 then return false end
	hb.clone_micro_t = t
	fight.clone_micro_t = t
	local player = ctx.player or Players.GetLocal()
	if not player then return false end
	local units = ctx.units
	if not units or #units == 0 then return false end
	local focus = ctx.focus
	local hx, hy = origin(hero)
	local hz = Entity.GetAbsOrigin(hero).z
	local h_alive = Entity.IsAlive(hero)
	local all_h = fight.heroes()
	local clones = {}
	for i = 1, #all_h do
		if hb.aw_is_my_double(hero, all_h[i]) then clones[#clones + 1] = all_h[i] end
	end
	if #clones == 0 then
		for _, npc in ipairs(fight.world()) do
			if hb.aw_is_my_double(hero, npc) then clones[#clones + 1] = npc end
		end
	end
	if #clones == 0 then return false end
	for ci = 1, #clones do
		local clone = clones[ci]
		if not NPC.IsStunned(clone) and not NPC.HasState(clone, HEXED) and not __hero_channel_like(clone)
			and not hb.aw_clone_in_cast_phase(clone, t) then
			local cx, cy = origin(clone)
			local cz = Entity.GetAbsOrigin(clone).z
			local cmana = NPC.GetMana(clone) or 0
			local acted = false
			if hb.aw_clone_use_items(player, clone, hero, units, focus, ctx) then
				acted = true
			end
			if not acted and not NPC.HasState(clone, SILENCED) then
				local mf = hb.find_ab(clone, {"arc_warden_magnetic_field_dc", "arc_warden_magnetic_field"}, ctx.allow_spell)
				if mf and ready(clone, mf) and Ability.IsCastable(mf, cmana) then
					local dbl = hb.has_mod(clone, "modifier_item_dark_carnival_relic_double_bubble")
						or hb.has_mod(hero, "modifier_item_dark_carnival_relic_double_bubble")
					local rng = hb.ab_range(clone, mf, 900)
					local main_has = hb.has_mod(hero, "modifier_arc_warden_magnetic_field_attack_speed")
					local clone_has = hb.has_mod(clone, "modifier_arc_warden_magnetic_field_attack_speed")
					if h_alive and (not main_has or dbl) and dist(cx, cy, hx, hy) <= rng then
						acted = hb.aw_clone_order(player, clone, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_POSITION, nil, Vector(hx, hy, hz), mf, ctx)
					elseif not clone_has or dbl then
						acted = hb.aw_clone_order(player, clone, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_POSITION, nil, Vector(cx, cy, cz), mf, ctx)
					end
				end
				if not acted then
					local sr = hb.find_ab(clone, {"arc_warden_summon_runes_dc"}, ctx.allow_spell)
					if sr and ready(clone, sr) and Ability.IsCastable(sr, cmana) then
						local rng = hb.ab_range(clone, sr, 1000)
						local rx, ry, rz = cx, cy, cz
						if h_alive and dist(cx, cy, hx, hy) <= rng - 40 then rx, ry, rz = hx, hy, hz end
						acted = hb.aw_clone_order(player, clone, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_POSITION, nil, Vector(rx, ry, rz), sr, ctx)
					end
				end
				if not acted then
					local flx = hb.find_ab(clone, {"arc_warden_flux_dc", "arc_warden_flux"}, ctx.allow_spell)
					if flx and ready(clone, flx) and Ability.IsCastable(flx, cmana) then
						local rng = hb.ab_range(clone, flx, 700)
						local u = fight.best_unit(cx, cy, units, rng, 0, focus, true)
						if u then
							acted = hb.aw_clone_order(player, clone, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_TARGET, u.npc, nil, flx, ctx)
						end
					end
				end
				if not acted then
					local sw = hb.find_ab(clone, {"arc_warden_spark_wraith_dc", "arc_warden_spark_wraith"}, ctx.allow_spell)
					if sw and ready(clone, sw) and Ability.IsCastable(sw, cmana) and has(hb.ab_beh(sw), B_POINT) then
						local rng = hb.ab_range(clone, sw, 1800)
						local x, y, _, hits = fight.best_circle(cx, cy, units, 350, rng, 0.9, focus)
						if x and hits >= 1 then
							acted = hb.aw_clone_order(player, clone, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_POSITION, nil, Vector(x, y, cz), sw, ctx)
						end
					end
				end
			end
			if not acted and (t - (hb.clone_atk_t or -99)) >= 0.35 then
				hb.clone_atk_t = t
				local chp = Entity.GetHealth(clone) / math.max(1, Entity.GetMaxHealth(clone))
				local near = fight.nearest(cx, cy, units)
				if chp < 0.42 and near and dist(cx, cy, near.x, near.y) < 300 then
					local dx, dy = cx - near.x, cy - near.y
					local dl = math.max(1, math.sqrt(dx * dx + dy * dy))
					hb.aw_clone_order(player, clone, Enum.UnitOrder.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil,
						Vector(cx + dx / dl * 320, cy + dy / dl * 320, cz), nil, ctx)
				elseif focus and not NPC.IsAttacking(clone) then
					pcall(Player.AttackTarget, player, clone, focus.npc, false, false, true, ctx.tag)
				end
			end
		end
	end
	return true
end
function fight.aw_clone_tick(hero, tag, push, allow_spell, allow_item)
	if not hero or not Entities.Contains(hero) then return false end
	if fight.minions_enabled and not fight.minions_enabled() then return false end
	local t = GameRules.GetGameTime()
	if t >= hb.clone_micro_t and t - hb.clone_micro_t < 0.06 then return false end
	if t >= (hb.aw_tick_t or -99) and t - (hb.aw_tick_t or -99) < 0.06 then return false end
	hb.aw_tick_t = t
	if not (NPC.GetUnitName(hero) or ""):lower():find("arc_warden", 1, true) then return false end
	local clone
	local all_h = fight.heroes()
	for i = 1, #all_h do
		if hb.aw_is_my_double(hero, all_h[i]) then clone = all_h[i]; break end
	end
	if not clone then
		local w = fight.world()
		for i = 1, #w do
			if hb.aw_is_my_double(hero, w[i]) then clone = w[i]; break end
		end
	end
	if not clone then return false end
	local cp = Entity.GetAbsOrigin(clone)
	local units = fight.enemies(hero, cp, 1800)
	if #units == 0 then return false end
	local focus
	for i = 1, #units do
		local u = units[i]
		if u.hero and (not focus or dist(cp.x, cp.y, u.x, u.y) < dist(cp.x, cp.y, focus.x, focus.y)) then focus = u end
	end
	focus = focus or fight.nearest(cp.x, cp.y, units)
	local ctx = fight.context(hero, units, focus, tag, push)
	ctx.allow_spell, ctx.allow_item = allow_spell, allow_item
	return hb.arc_warden_micro_clone(hero, ctx)
end
function hb.arc_warden(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local near = fight.nearest(hx, hy, units)
	if not near then return false end
	local near_d = dist(hx, hy, near.x, near.y)
	local td = hb.find_ab(hero, {"arc_warden_tempest_double_dc", "arc_warden_tempest_double"}, allow_fn)
	if td and hb.ready_ok(hero, td, ctx) and near_d <= 1200 then
		local dx, dy = hx - near.x, hy - near.y
		local dl = math.max(1, math.sqrt(dx * dx + dy * dy))
		return hb.cast_pos(td, hx + dx / dl * 140, hy + dy / dl * 140, ctx)
	end
	local mf = hb.find_ab(hero, {"arc_warden_magnetic_field_dc", "arc_warden_magnetic_field"}, allow_fn)
	if mf and hb.ready_ok(hero, mf, ctx) and near_d <= fighting_range(ctx) + 250 then
		local has_bubble = hb.has_mod(hero, "modifier_arc_warden_magnetic_field_attack_speed")
		local double_b = hb.has_mod(hero, "modifier_item_dark_carnival_relic_double_bubble")
		if not has_bubble or (double_b and (ctx.big or #units >= 3)) then
			local ok_mf, cp_mf, in_mf = hb.cast_pos(mf, hx, hy, ctx)
			if ok_mf then
				local fr = special(mf, {"radius"})
				local fd = special(mf, {"duration"})
				hb.aw_field = {x = hx, y = hy, t = GameRules.GetGameTime(), r = fr > 0 and fr or 300, dur = fd > 0 and fd or 3.5}
			end
			return ok_mf, cp_mf, in_mf
		end
	end
	local sr = hb.find_ab(hero, {"arc_warden_summon_runes_dc"}, allow_fn)
	if sr and hb.ready_ok(hero, sr, ctx) and near_d <= 1200 then
		local fx, fy = hb.hero_forward(hero)
		local rx = hx + (fx or 0) * 85
		local ry = hy + (fy or 0) * 85
		return hb.cast_pos(sr, rx, ry, ctx)
	end
	local flx = hb.find_ab(hero, {"arc_warden_flux_dc", "arc_warden_flux"}, allow_fn)
	local fx_team = flx and ((Ability.GetTargetTeam and Ability.GetTargetTeam(flx)) or 0) or 0
	if flx and hb.ready_ok(hero, flx, ctx) and (has(fx_team, TEAM_FRIENDLY_BIT) or (fx_team == 0 and Ability.GetName(flx) == "arc_warden_flux_dc"))
		and ctx.hp <= (ctx.kiting and 0.80 or 0.72) and not hb.has_mod(hero, "modifier_arc_warden_flux") and not hb.has_mod(hero, "modifier_arc_warden_flux_dc")
		and not hb.unsafe(ctx, hx, hy) then
		local ok_fx, cp_fx, in_fx = hb.cast_tgt(flx, hero, ctx)
		if ok_fx then return ok_fx, cp_fx, in_fx end
	end
	if flx and hb.ready_ok(hero, flx, ctx) then
		local rng = hb.ab_range(hero, flx, 700)
		local u = fight.kite_unit(ctx, flx, hx, hy, rng, 0)
		if u then
			return hb.cast_tgt(flx, u.npc, ctx)
		end
	end
	local sw = hb.find_ab(hero, {"arc_warden_spark_wraith_dc", "arc_warden_spark_wraith"}, allow_fn)
	if sw and hb.ready_ok(hero, sw, ctx) and has(hb.ab_beh(sw), B_POINT) then
		local rng = hb.ab_range(hero, sw, 1800)
		local x, y, sc, hits = fight.best_circle(hx, hy, units, 350, rng, 0.9, ctx.focus)
		if x and (hits >= 2 or sc >= 1.8 or ctx.mana >= 0.30) then
			return hb.cast_pos(sw, x, y, ctx)
		end
	end
	return false
end
hb.DISPATCH.arc_warden = hb.arc_warden
function hb.observe_team(hero)
	local t = GameRules.GetGameTime()
	local obs = hb.team_obs or {}
	hb.team_obs = obs
	local team = Entity.GetTeamNum(hero)
	for _, a in ipairs(fight.heroes()) do
		if Entities.Contains(a) and Entity.IsAlive(a) and not NPC.IsIllusion(a) and Entity.GetTeamNum(a) == team then
			local idx = Entity.GetIndex(a)
			local hp = Entity.GetHealth(a) / math.max(1, Entity.GetMaxHealth(a))
			local o = obs[idx]
			if not o or t < o.t or t - o.t > 1.5 then
				o = {hp = hp, t = t, hit_t = -99, burst = 0}
				obs[idx] = o
			end
			local drop = o.hp - hp
			o.burst = math.min(0.65, o.burst * math.max(0, 1 - (t - o.t)) + math.max(0, drop))
			if drop >= 0.008 then o.hit_t = t end
			o.hp, o.t = hp, t
		end
	end
	return obs
end
function hb.cc_rank(a, strong)
	if strong and (NPC.IsStunned(a) or NPC.HasState(a, HEXED)) then return 4 end
	if NPC.HasState(a, SILENCED) or NPC.HasState(a, rd.ROOTED) then return 3 end
	if NPC.HasState(a, rd.DISARMED) then return 2 end
	return 0
end
function hb.aid_target(hero, ctx, rng, limit, dispel, with_self)
	local hx, hy = origin(hero)
	local team = Entity.GetTeamNum(hero)
	local obs = hb.team_obs
	local strong = dispel ~= nil and special(dispel, {"strong_dispel"}) > 0
	local best, best_s = nil, 0
	for _, a in ipairs(fight.heroes()) do
		if (a ~= hero or with_self) and Entities.Contains(a) and Entity.IsAlive(a) and not Entity.IsDormant(a) and not NPC.IsIllusion(a)
			and Entity.GetTeamNum(a) == team then
			local ax, ay = origin(a)
			if a == hero or dist(hx, hy, ax, ay) <= rng + 40 then
				local hp = Entity.GetHealth(a) / math.max(1, Entity.GetMaxHealth(a))
				local cc = dispel ~= nil and hb.cc_rank(a, strong) or 0
				if hp < limit or cc > 0 then
					local o = obs and obs[Entity.GetIndex(a)]
					local press = hb.enemies_in(ctx.units, ax, ay, 480) + (o and o.burst or 0) * 10
					local s = (cc > 0 and 1 + cc * 0.1 or 0) + (hp < 0.25 and 1.5 or 0) + 1 - hp + math.min(press, 3) * 0.045
					if s > best_s then best, best_s = a, s end
				end
			end
		end
	end
	return best
end
function hb.urgent_save(hero, ctx, rng)
	local doomed = hb.lethal_ally(hero, rng, ctx, true) 
	if doomed then return doomed end
	local a = hb.aid_target(hero, ctx, rng, 0.25, nil, true)
	local o = a and hb.team_obs and hb.team_obs[Entity.GetIndex(a)]
	if o and not hb.protected(a) and GameRules.GetGameTime() - o.hit_t <= 0.48 then return a end
	return nil
end
function hb.tree_near(x, y, z, r)
	local p = Vector(x, y, z)
	if TempTrees and TempTrees.InRadius then
		local ok, list = pcall(TempTrees.InRadius, p, r)
		if ok and type(list) == "table" and next(list) ~= nil then return true end
	end
	if Trees and Trees.InRadius then
		local ok, list = pcall(Trees.InRadius, p, r, true)
		return ok and type(list) == "table" and next(list) ~= nil
	end
	return false
end
function hb.tazer_note(tz, tgt, t, ok, cp, inst)
	if ok then
		local lvl = math.min(4, math.max(1, Ability.GetLevel(tz) or 1))
		local dmg = special(tz, {"damage"})
		local rad = special(tz, {"radius", "detonation_radius"})
		local dur = special(tz, {"duration"})
		hb.tazer_buff = {t = t, tgt = tgt, r = rad > 0 and rad or 350, dur = dur > 0 and dur or 6, dmg = dmg > 0 and dmg or 10 + 50 * lvl}
	end
	return ok, cp, inst
end
function hb.mana_pick(hero, rng, self_cap, ally_cap, amount)
	local hx, hy = origin(hero)
	local team = Entity.GetTeamNum(hero)
	local best, best_s = nil, 0
	for _, a in ipairs(fight.heroes()) do
		if Entities.Contains(a) and Entity.IsAlive(a) and not Entity.IsDormant(a) and not NPC.IsIllusion(a) and Entity.GetTeamNum(a) == team then
			local ax, ay = origin(a)
			local mx = NPC.GetMaxMana(a) or 0
			if mx > 0 and (a == hero or dist(hx, hy, ax, ay) <= rng + 40) then
				local mp = NPC.GetMana(a) or 0
				local s = (1 - mp / mx) * 100 + 20 * math.min(1, (mx - mp) / math.max(1, amount)) + (a ~= hero and 4 or 0)
				if mp / mx < (a == hero and self_cap or ally_cap) and s > best_s then best, best_s = a, s end
			end
		end
	end
	return best
end
function hb.cm_mana(hero, ctx, allow_fn)
	local aura = hb.find_ab(hero, {"crystal_maiden_brilliance_aura_dc"}, allow_fn)
	if not (aura and hb.ready_ok(hero, aura, ctx) and has(hb.ab_beh(aura), B_UNIT)) then return false end
	local a = hb.mana_pick(hero, hb.ab_range(hero, aura, 800), 0.72, 0.55, special(aura, {"mana_restore", "bonus_mana", "mana"}))
	if a then return hb.cast_tgt(aura, a, ctx) end
	return false
end
hb.SUPPORT = {
	dazzle = function(hero, ctx, allow_fn)
		local sg = hb.find_ab(hero, {"dazzle_shallow_grave_dc", "dazzle_shallow_grave"}, allow_fn)
		if sg and hb.ready_ok(hero, sg, ctx) then
			local a = hb.urgent_save(hero, ctx, hb.ab_range(hero, sg, 900))
			if a then return hb.cast_tgt(sg, a, ctx) end
		end
		local sw = hb.find_ab(hero, {"dazzle_shadow_wave_dc", "dazzle_shadow_wave"}, allow_fn)
		if sw and hb.ready_ok(hero, sw, ctx) then
			local a = hb.aid_target(hero, ctx, hb.ab_range(hero, sw, 800), 0.80, nil, true)
			if a then return hb.cast_tgt(sw, a, ctx) end
		end
		return false
	end,
	oracle = function(hero, ctx, allow_fn)
		local fp = hb.find_ab(hero, {"oracle_false_promise_dc", "oracle_false_promise"}, allow_fn)
		if fp and hb.ready_ok(hero, fp, ctx) then
			local a = hb.urgent_save(hero, ctx, hb.ab_range(hero, fp, 850))
			if a then return hb.cast_tgt(fp, a, ctx) end
		end
		local pf = hb.find_ab(hero, {"oracle_purifying_flames_dc", "oracle_purifying_flames"}, allow_fn)
		if pf and hb.ready_ok(hero, pf, ctx) then
			local a = hb.aid_target(hero, ctx, hb.ab_range(hero, pf, 850), 0.83, nil, true)
			if a and (hb.protected(a) or hb.has_mod(a, "modifier_oracle_fates_edict") or hb.has_mod(a, "modifier_oracle_fates_edict_dc")) then
				return hb.cast_tgt(pf, a, ctx)
			end
			local fe = a and hb.find_ab(hero, {"oracle_fates_edict_dc"}, allow_fn)
			if fe and hb.ready_ok(hero, fe, ctx) then return hb.cast_tgt(fe, a, ctx) end
		end
		return false
	end,
	keeper_of_the_light = function(hero, ctx, allow_fn) return hb.kotl_chakra_idle(hero, ctx, allow_fn) end,
	crystal_maiden = function(hero, ctx, allow_fn) return hb.cm_mana(hero, ctx, allow_fn) end,
}
function fight.support_idle(hero, ctx, allow_fn)
	if #ctx.units > 0 or fight.brawl or not Entity.IsAlive(hero) or NPC.HasState(hero, SILENCED) or NPC.IsStunned(hero)
		or NPC.IsChannellingAbility(hero) then return false end
	local key = (NPC.GetUnitName(hero) or ""):lower():gsub("^npc_dota_hero_", ""):gsub("_dc$", "")
	local fn = hb.SUPPORT[key]
	if not fn or #fight.enemies(hero, Entity.GetAbsOrigin(hero), 1300) > 0 then return false end
	hb.observe_team(hero)
	return fn(hero, ctx, allow_fn)
end
function fight.aw_hold(hero, units)
	local f = hb.aw_field
	local t = GameRules.GetGameTime()
	if not f or t < f.t or t - f.t > f.dur then return false end
	if not (hb.has_mod(hero, "modifier_arc_warden_magnetic_field_attack_speed") or hb.has_mod(hero, "modifier_arc_warden_magnetic_field_dc_attack_speed")) then return false end
	local hx, hy = origin(hero)
	if dist(hx, hy, f.x, f.y) > f.r - 40 then return false end
	local atk = (NPC.GetAttackRange(hero) or 600) + 40
	local tgt = false
	for _, u in ipairs(units) do
		if dist(f.x, f.y, u.x, u.y) <= f.r + 10 then return false end
		if dist(hx, hy, u.x, u.y) <= atk then tgt = true end
	end
	return tgt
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
function hb.lethal_ally(hero, rng, ctx, with_self, spell)
	local deadline = spell and fight.cast_delay(spell, 0.30) + 0.045 or 0
	local best, best_eta
	local function consider(a)
		local eta = fight.lethal_eta(a, ctx.diff)
		if eta and eta >= deadline and (not best_eta or eta < best_eta) then best, best_eta = a, eta end
	end
	if with_self and not hb.protected(hero) then consider(hero) end
	local hx, hy = origin(hero)
	local team = Entity.GetTeamNum(hero)
	for _, a in ipairs(fight.heroes()) do
		if a ~= hero and Entities.Contains(a) and Entity.IsAlive(a) and not Entity.IsDormant(a) and not NPC.IsIllusion(a)
			and Entity.GetTeamNum(a) == team and not hb.protected(a) then
			local ax, ay = origin(a)
			if dist(hx, hy, ax, ay) <= rng + 40 then consider(a) end
		end
	end
	return best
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
function hb.h1_major(u)
	return u.big or u.hero or (u.name or ""):find("captain", 1, true) ~= nil
end
function hb.h1_future(units, x, y, r, lead)
	local n, score, major = 0, 0, false
	for i = 1, #units do
		local u = units[i]
		if u.visible ~= false and not u.attack_only and (u.hp or 1) > 0 then
			local px, py = u.x + (u.vx or 0) * lead, u.y + (u.vy or 0) * lead
			local lim = r + (u.hull or 24) * 0.5
			if (px - x) * (px - x) + (py - y) * (py - y) <= lim * lim then
				n, score = n + 1, score + (u.weight or 1)
				if hb.h1_major(u) then major = true end
			end
		end
	end
	return n, score, major
end
function hb.h1_contact(units, hx, hy, reach, lead)
	local n, _, major = hb.h1_future(units, hx, hy, reach, lead)
	return n, major
end
function hb.h1_line_hits(units, ax, ay, bx, by, width, speed)
	local n = 0
	for i = 1, #units do
		local u = units[i]
		if u.visible ~= false and not u.attack_only and (u.hp or 1) > 0 then
			local lt = math.min(1.2, 0.1 + dist(ax, ay, u.x, u.y) / math.max(1, speed))
			local px, py = u.x + (u.vx or 0) * lt, u.y + (u.vy or 0) * lt
			if fight.seg_dist(px, py, ax, ay, bx, by) <= width + (u.hull or 24) * 0.5 then n = n + 1 end
		end
	end
	return n
end
function hb.h1_safe(ctx, x, y)
	if fight.safe_dash then
		local ok, r = pcall(fight.safe_dash, ctx, x, y)
		if ok then return r ~= false end
	end
	return not hb.unsafe(ctx, x, y)
end
function hb.h1_trapped(ctx, hx, hy)
	return ctx.trapped == true or (ctx.kiting == true and hb.h1_contact(ctx.units, hx, hy, 300, 0.2) >= 3)
end
hb.AXE_DRUM_MOD = "modifier_item_dark_carnival_relic_red_mist_war_drum_call"
hb.AXE_RAGE_MOD = "modifier_item_dark_carnival_relic_raging_rotor_frenzy"
function hb.axe_drum_running(hero, call, t)
	local s = hb.axe_drum
	if NPC.HasModifier(hero, hb.AXE_DRUM_MOD) then
		hb.axe_drum = {hero = hero, t = t, observed = true}
		return true
	end
	if not s or s.hero ~= hero or t < s.t then return false end
	if s.observed or t > s.expires then
		hb.axe_drum = nil
		return false
	end
	if not s.active and ((Ability.GetCooldown(call) or 0) > 0 or NPC.HasModifier(hero, "modifier_axe_berserkers_call_armor")
		or (t - s.t <= 1.1 and NPC.GetMana(hero) < s.mana - 45)) then s.active = true end
	if not s.active and t >= s.t + 0.65 then
		hb.axe_drum = nil
		return false
	end
	return true
end
function hb.axe_observe(hero, t)
	local r = hb.axe_rotor
	if r and (r.hero ~= hero or t < r.start or not fight.has_relic(hero, "raging_rotor")) then
		hb.axe_rotor, r = nil, nil
	end
	if NPC.HasModifier(hero, hb.AXE_RAGE_MOD) then
		if not (r and r.frenzy) then hb.axe_rotor = {hero = hero, start = t, frenzy = true} end
		return hb.axe_rotor
	end
	if not r then return nil end
	if r.frenzy or (r.until_t and t >= r.until_t) then
		hb.axe_rotor = nil
		return nil
	end
	if r.until_t then return r end
	local sent = r.pending
	if sent then
		local spent = r.mana - NPC.GetMana(hero)
		local m = NPC.GetModifier and NPC.GetModifier(hero, "modifier_item_dark_carnival_relic_raging_rotor")
		local stacks = m and Modifier and Modifier.GetStackCount and Modifier.GetStackCount(m)
		if (stacks and stacks == r.count + 1 and stacks ~= r.prev_stacks) or (spent >= r.cost * 0.68 and spent <= r.cost * 1.12) then
			r.count = r.count + 1
			r.pending = nil
			if r.count >= r.goal and sent - r.start < r.window then
				r.until_t = sent + r.duration
				return r
			end
		elseif t - sent >= 0.32 then
			r.pending = nil
		end
	end
	if t - r.start >= r.window and not r.pending then
		hb.axe_rotor = nil
		return nil
	end
	return r
end
function hb.axe_call(hero, call, ctx, drum)
	local bm = NPC.GetItem(hero, "item_blade_mail", true)
	if bm and ctx.allow_item and ctx.allow_item(bm) and ready(hero, bm) and not NPC.HasState(hero, MUTED)
		and not hb.has_mod(hero, "modifier_item_blade_mail_reflect")
		and Ability.CastNoTarget(bm, false, ctx.push == true, true, ctx.tag) ~= false then
		mark(bm)
	end
	local mana = NPC.GetMana(hero)
	local ok, cp, inst = hb.cast_nt(call, ctx)
	if ok and drum then
		local t = GameRules.GetGameTime()
		hb.axe_drum = {hero = hero, t = t, mana = mana,
			expires = t + (cp or 0.3) + hb.kv(hb.relic_item(hero, "red_mist_war_drum"), "active_duration", 7)}
	end
	return ok, cp, inst
end
function hb.axe_hunger_target(hero, ctx, ab, stew)
	local hx, hy = origin(hero)
	local rng = hb.ab_range(hero, ab, 600)
	local src = stew and hb.relic_item(hero, "bloody_stew")
	local radius = stew and hb.kv(src, "ally_heal_radius", 600) or 0
	local share = stew and hb.kv(src, "ally_heal_pct", 50) * 0.01 or 0
	local base = math.max(1, hb.kv(ab, "heal_per_second", 16) * hb.kv(ab, "duration", 9))
	local team = Entity.GetTeamNum(hero)
	local cands = {}
	local function add(a)
		if not Entity.IsAlive(a) or Entity.IsDormant(a) or NPC.IsIllusion(a) or Entity.GetTeamNum(a) ~= team
			or NPC.HasState(a, OUT_OF_GAME) then return end
		local x, y = origin(a)
		local d = dist(hx, hy, x, y)
		if d > rng + radius then return end
		local cap, hp = math.max(1, Entity.GetMaxHealth(a)), Entity.GetHealth(a)
		if hp <= 0 then return end
		cands[#cands + 1] = {a = a, x = x, y = y, hp = hp / cap, loss = math.max(0, cap - hp), d = d}
	end
	local function gain(b, fraction)
		if b.loss <= 0 then return 0 end
		return math.min(b.loss / base, fraction) * 0.19 + (1 - b.hp) * fraction
	end
	add(hero)
	if not fight.brawl then
		for _, a in ipairs(fight.heroes()) do
			if a ~= hero and Entities.Contains(a) then add(a) end
		end
	end
	local best, rank, covered
	for _, a in ipairs(cands) do
		if a.d <= rng and not NPC.HasModifier(a.a, "modifier_axe_battle_hunger_dc") then
			local near = hb.enemies_in(ctx.units, a.x, a.y, 590)
			local front = near > 0 and ((NPC.IsAttacking and NPC.IsAttacking(a.a)) or (a.a == hero and
				(near >= 2 or NPC.HasModifier(hero, hb.AXE_RAGE_MOD) or NPC.HasModifier(hero, hb.AXE_DRUM_MOD))))
			local score = gain(a, 1) + math.min(3, near) * 0.043
			if a.hp < 0.33 then score = score + 4 end
			if a.a == hero and a.hp < 0.75 and ctx.kiting and near >= 2 then score = score + 0.54 end
			local shared, n = 0, 0
			if stew then
				for _, b in ipairs(cands) do
					if a ~= b and b.loss > 0 and dist(a.x, a.y, b.x, b.y) <= radius then
						shared = shared + gain(b, share) + (b.hp < 0.33 and 1 or 0)
						n = n + 1
					end
				end
				score = score + shared + (front and 0.1 or 0)
			end
			if (a.hp < 0.65 or (stew and shared >= 0.26 and (near > 0 or a.loss > 0 or shared >= 1))
				or (a.a == hero and near > 0 and (a.hp < 0.88 or ctx.big or (a.hp < 0.96 and near >= 3))))
				and (not rank or score > rank) then best, rank, covered = a.a, score, n end
		end
	end
	return best, covered
end
function hb.axe_reserve(hero, allow_fn, ctx)
	local function soon(name, fallback)
		local ab = hb.find_ab(hero, {name}, allow_fn)
		if not ab or (Ability.GetCooldown(ab) or 0) > 2 then return 0 end
		local cost = Ability.GetManaCost(ab) or 0
		return cost > 0 and cost or fallback
	end
	local reserve = 0
	if not NPC.HasModifier(hero, "modifier_axe_battle_hunger_dc") and (ctx.hp < 0.85 or fight.has_relic(hero, "bloody_stew")) then
		reserve = soon("axe_battle_hunger_dc", 80)
	end
	return reserve + soon("axe_culling_blade_dc", 50)
end
function hb.axe_spin(hero, ctx, allow_fn, continuation)
	local t = GameRules.GetGameTime()
	local r = hb.axe_observe(hero, t)
	if r and (r.frenzy or r.until_t or r.pending) then return false end
	local started = r ~= nil and r.count > 0
	if not started and (continuation or ctx.dodge_only) then return false end
	if not fight.has_relic(hero, "raging_rotor") then return false end
	local e = hb.find_ab(hero, {"axe_counter_helix_dc", "axe_counter_helix"}, allow_fn)
	if not e or not hb.ready_ok(hero, e, ctx) then return false end
	local flags = hb.ab_beh(e)
	if not has(flags, B_NO_TARGET) or has(flags, B_PASSIVE) or has(flags, 128) or fight.cast_delay(e, 0) > 0.03 then return false end
	local hx, hy = origin(hero)
	local reach = hb.kv(e, "radius", 275) - 18
	local n, major = hb.h1_contact(ctx.units, hx, hy, reach, 0.06)
	local trapped = ctx.trapped == true or (ctx.kiting == true and n >= 3)
	if not started and ctx.kiting and not trapped then return false end
	if n == 0 or (not started and not (major or n >= 4 or (trapped and n >= 3))) then return false end
	local mp = NPC.GetMana(hero)
	if not started then
		local src = hb.relic_item(hero, "raging_rotor")
		r = {hero = hero, start = t, count = 0, goal = hb.kv(src, "trigger_casts", 5), window = hb.kv(src, "trigger_window", 2),
			duration = hb.kv(src, "frenzy_duration", 3), reserve = hb.axe_reserve(hero, allow_fn, ctx)}
		r.cost = Ability.GetManaCost(e) or 0
		if r.cost <= 0 then r.cost = hb.kv(src, "mana_cost", 60) end
	end
	if mp < (r.goal - r.count) * r.cost + r.reserve or t - r.start >= r.window then return false end
	local m = NPC.GetModifier and NPC.GetModifier(hero, "modifier_item_dark_carnival_relic_raging_rotor")
	local stacks = m and Modifier and Modifier.GetStackCount and Modifier.GetStackCount(m)
	local sent, cp, inst = hb.cast_nt(e, ctx)
	if sent then
		r.pending, r.mana, r.prev_stacks, r.reach = t, mp, stacks, reach
		hb.axe_rotor = r
		return true, cp, inst
	end
	return false
end
function hb.axe(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local t = GameRules.GetGameTime()
	local rotor = hb.axe_observe(hero, t)
	if rotor and not rotor.frenzy and not rotor.until_t and (rotor.pending or rotor.count > 0) and t - rotor.start < rotor.window then
		local sent, cp, inst = hb.axe_spin(hero, ctx, allow_fn, true)
		if sent then return true, cp, inst end
		if rotor.pending or hb.h1_contact(units, hx, hy, rotor.reach or 257, 0.10) > 0 then return false end
	end
	if ctx.dodge_only then return false end
	local call = hb.find_ab(hero, {"axe_berserkers_call_dc", "axe_berserkers_call"}, allow_fn)
	local boss_room = false
	for i = 1, #units do
		if units[i].npc and NPC.IsBoss(units[i].npc) then boss_room = true; break end
	end
	local drum = call ~= nil and fight.has_relic(hero, "red_mist_war_drum")
	if call and (ctx.hp > 0.5 or not boss_room) and not (drum and hb.axe_drum_running(hero, call, t)) and hb.ready_ok(hero, call, ctx) then
		local rad = hb.radius(call, 315)
		local n_call, sc_call = fight.contact_targets(call, units, hx, hy, rad)
		local early = false
		if drum and not ctx.kiting then
			local approaching, big = hb.h1_contact(units, hx, hy, rad - 20, 0.58)
			early = approaching >= 2 or big
		end
		if early or n_call >= 3 or sc_call >= 3.0 or (n_call >= 1 and ctx.hp < 0.60) then
			return hb.axe_call(hero, call, ctx, drum)
		end
	end
	local hunger = hb.find_ab(hero, {"axe_battle_hunger_dc"}, allow_fn)
	if hunger and hb.ready_ok(hero, hunger, ctx) then
		local target = hb.axe_hunger_target(hero, ctx, hunger, fight.has_relic(hero, "bloody_stew"))
		if target then return hb.cast_tgt(hunger, target, ctx) end
	end
	if fight.has_relic(hero, "raging_rotor") then
		local sent, cp, inst = hb.axe_spin(hero, ctx, allow_fn, false)
		if sent then return true, cp, inst end
	else
		local helix = hb.find_ab(hero, {"axe_counter_helix_dc", "axe_counter_helix"}, allow_fn)
		if helix and hb.ready_ok(hero, helix, ctx) then
			local beh = hb.ab_beh(helix)
			if has(beh, B_NO_TARGET) and not has(beh, B_PASSIVE) then
				local n, major = hb.h1_contact(units, hx, hy, hb.kv(helix, "radius", 275) - 18, 0.06)
				local trapped = ctx.trapped == true or (ctx.kiting == true and n >= 3)
				if ctx.mana >= ((trapped or ctx.hp < 0.45) and 0.16 or 0.30)
					and (n >= 5 or (major and ctx.mana >= 0.35) or (trapped and n >= 3) or (ctx.hp < 0.5 and n >= 4)) then
					return hb.cast_nt(helix, ctx)
				end
			end
		end
	end
	local cull = hb.find_ab(hero, {"axe_culling_blade_dc", "axe_culling_blade"}, allow_fn)
	if cull and hb.ready_ok(hero, cull, ctx) and (fight.combat_health(hero, ctx.hp)) >= 0.38 then
		local rng = hb.ab_range(hero, cull, 550)
		local thresh = special(cull, {"kill_threshold", "damage"})
		if thresh <= 0 then thresh = 350 end
		for i = 1, #units do
			local u = units[i]
			if (u.big or u.hero) and u.hp <= thresh and dist(hx, hy, u.x, u.y) <= rng and not hb.unsafe(ctx, u.x, u.y) and fight.safe_dash(ctx, u.x, u.y) then
				return hb.cast_pos(cull, u.x, u.y, ctx)
			end
		end
		if not ctx.kiting then
			local x, y, sc, hits = fight.best_circle(hx, hy, units, 240, rng, 0.25, ctx.focus)
			if x and (hits >= 3 or (ctx.big and sc >= 3.0)) and not hb.unsafe(ctx, x, y) and fight.safe_dash(ctx, x, y) then
				return hb.cast_pos(cull, x, y, ctx)
			end
		end
	end
	return false
end
function fight.lc_item_managed(item, ctx)
	if not (ctx and ctx.tag == "dc_selfplay" and ctx.hero) then return false end
	local ok, nm = pcall(Ability.GetName, item)
	if not ok or nm ~= "item_mask_of_madness" then return false end
	return (NPC.GetUnitName(ctx.hero) or ""):find("legion_commander", 1, true) ~= nil
end
function hb.legion_items(hero, ctx, allow_fn)
	if not ctx.allow_item or ctx.dodge_only or NPC.IsStunned(hero) or NPC.HasState(hero, MUTED) then return 0 end
	local hx, hy = origin(hero)
	local units = ctx.units
	local focus = ctx.focus or fight.nearest(hx, hy, units)
	local d_foc = focus and dist(hx, hy, focus.x, focus.y) or 9999
	local n350 = hb.enemies_in(units, hx, hy, 350)
	local n600 = hb.enemies_in(units, hx, hy, 600)
	if hb.enemies_in(units, hx, hy, 950) == 0 and d_foc > 1150 then return 0 end
	local hp = ctx.hp or 1
	local trapped = hb.h1_trapped(ctx, hx, hy)
	local fired = 0
	local function usable(iname)
		local it = NPC.GetItem(hero, iname, true)
		if not it or not ctx.allow_item(it) or not ready(hero, it) or (Ability.IsPassive and Ability.IsPassive(it)) then return nil end
		return it
	end
	local function fire_nt(iname)
		if fired >= 3 then return false end
		local it = usable(iname)
		if not it or Ability.CastNoTarget(it, false, ctx.push == true, true, ctx.tag) == false then return false end
		mark(it)
		fired = fired + 1
		return true
	end
	local reach = (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus(hero) or 0) + 60
	if hp <= 0.58 and hb.enemies_in(units, hx, hy, reach) >= 1 then fire_nt("item_satanic") end
	local immune = NPC.HasState(hero, MAGIC_IMMUNE)
	if not immune and ((trapped and hp < 0.72) or (hp < 0.44 and n600 >= 3) or (ctx.big and hp < 0.55 and d_foc <= 600)) then
		immune = fire_nt("item_black_king_bar")
	end
	local root = Enum.ModifierState.MODIFIER_STATE_ROOTED
	if not immune and ((root and NPC.HasState(hero, root)) or (trapped and hp < 0.55)) then fire_nt("item_manta") end
	if (d_foc >= 220 and d_foc <= 1150) or n350 >= 2 or ctx.kiting or hp < 0.78 then fire_nt("item_phase_boots") end
	if n350 >= 2 or trapped or (n350 >= 1 and (hp < 0.74 or ctx.big)) then fire_nt("item_blade_mail") end
	if n600 >= 2 or trapped or ctx.big or (n600 >= 1 and hp < 0.78) then
		fire_nt("item_ristuls_devotion")
		fire_nt("item_crimson_guard")
		fire_nt("item_pipe")
	end
	if n600 >= 2 or (ctx.big and d_foc <= 650) or trapped then
		fire_nt("item_shivas_guard")
		fire_nt("item_watchers_gaze")
	end
	if fired < 3 and focus and not ctx.kiting and hp >= 0.40 and d_foc >= 270 and d_foc <= 720
		and focus.visible ~= false and not focus.attack_only and hb.h1_safe(ctx, focus.x, focus.y) then
		local harp = usable("item_harpoon")
		if harp and d_foc <= hb.ab_range(hero, harp, 720) and Ability.CastTarget(harp, focus.npc, false, ctx.push == true, true, ctx.tag) ~= false then
			mark(harp)
			fired = fired + 1
			return fired, fight.cast_delay(harp, 0.3)
		end
	end
	if fired < 3 and not ctx.kiting and not trapped and (n350 >= 1 or d_foc <= 320) and hp >= 0.48 then
		local pta = hb.find_ab(hero, {"legion_commander_press_the_attack_dc", "legion_commander_press_the_attack"}, allow_fn)
		local oo = hb.find_ab(hero, {"legion_commander_overwhelming_odds_dc", "legion_commander_overwhelming_odds"}, allow_fn)
		local ult = hb.find_ab(hero, {"legion_commander_gladiators_unite", "legion_commander_gladiators_unite_dc"}, allow_fn)
		if not ((pta and ready(hero, pta)) or (oo and ready(hero, oo)) or (ult and ready(hero, ult) and precious_ok(ctx))) then
			fire_nt("item_mask_of_madness")
		end
	end
	return fired
end
function hb.lc_control(unit)
	local m = Enum.ModifierState
	local function st(f) return f ~= nil and NPC.HasState(unit, f) end
	if NPC.IsStunned(unit) or st(m.MODIFIER_STATE_HEXED) or st(m.MODIFIER_STATE_FEARED) or st(m.MODIFIER_STATE_TAUNTED) then return 4 end
	if st(m.MODIFIER_STATE_SILENCED) or st(m.MODIFIER_STATE_ROOTED) then return 3 end
	if st(m.MODIFIER_STATE_DISARMED) then return 2 end
	return 0
end
function hb.legion_rescue(hero, ctx, allow_fn)
	local pta = hb.find_ab(hero, {"legion_commander_press_the_attack_dc", "legion_commander_press_the_attack"}, allow_fn)
	if not pta or not hb.ready_ok(hero, pta, ctx) then return false end
	local hx, hy = origin(hero)
	local range = hb.ab_range(hero, pta, 700)
	local team = Entity.GetTeamNum(hero)
	local units = ctx.units or {}
	local pyre = fight.has_relic(hero, "pyrebrand")
	local strong = special(pta, {"strong_dispel"}) > 0
	local best, score
	local function consider(mate)
		if not Entities.Contains(mate) or not Entity.IsAlive(mate) or Entity.IsDormant(mate) or Entity.GetTeamNum(mate) ~= team
			or NPC.IsIllusion(mate) or NPC.HasModifier(mate, "modifier_arc_warden_tempest_double")
			or NPC.HasModifier(mate, "modifier_arc_warden_tempest_double_dc") or NPC.HasState(mate, OUT_OF_GAME) then return end
		local x, y = origin(mate)
		if dist(hx, hy, x, y) > range then return end
		local hp = Entity.GetHealth(mate) / math.max(1, Entity.GetMaxHealth(mate))
		local cc = hb.lc_control(mate)
		if cc == 4 and not strong and (NPC.IsStunned(mate) or NPC.HasState(mate, HEXED)) then cc = hb.cc_rank(mate, false) end
		if cc == 0 and (hb.has_mod(mate, "modifier_legion_commander_press_the_attack")
			or hb.has_mod(mate, "modifier_legion_commander_press_the_attack_dc")) then return end
		local pressure = hb.enemies_in(units, x, y, 420)
		local burn = 0
		if pyre then
			local contact = hb.enemies_in(units, x, y, 600)
			if contact >= 2 or (contact == 1 and ctx.focus and ctx.focus.big and dist(x, y, ctx.focus.x, ctx.focus.y) <= 600) then
				local regen = math.max(0, NPC.GetHealthRegen and NPC.GetHealthRegen(mate) or 0)
				burn = (regen + 0.01 * Entity.GetMaxHealth(mate)) * math.min(6, contact)
			end
		end
		if cc == 0 and hp > 0.65 and (burn == 0 or (ctx.mana or 1) < 0.28) then return end
		local rank = cc * 2 + (hp <= 0.25 and 3 or 0) + 1 - hp + math.min(pressure, 3) * 0.04
		if hp > 0.65 and cc == 0 then rank = 0.28 * burn / (burn + 80) end
		if not best or rank > score then best, score = mate, rank end
	end
	consider(hero)
	for _, mate in ipairs(fight.heroes()) do
		if mate ~= hero then consider(mate) end
	end
	if not best then return false end
	local beh = hb.ab_beh(pta)
	if has(beh, B_POINT) and not has(beh, B_UNIT) then
		local x, y = origin(best)
		return hb.cast_pos(pta, x, y, ctx)
	end
	return hb.cast_tgt(pta, best, ctx)
end
function hb.lc_cluster(hero, units, radius, reach, delay)
	local hx, hy = origin(hero)
	local group = {}
	for _, u in ipairs(units) do
		if u.visible ~= false and not u.attack_only and not u.prio_destroy and u.npc and Entity.IsAlive(u.npc) and (u.hp or 1) > 0 then
			group[#group + 1] = {x = u.x + (u.vx or 0) * delay, y = u.y + (u.vy or 0) * delay, vx = 0, vy = 0, hull = 0, src = u,
				weight = (u.name or ""):find("captain", 1, true) and 2 or 1}
		end
	end
	if #group == 0 then return nil end
	local x, y, _, hits = fight.best_circle(hx, hy, group, radius, reach, 0, nil)
	if not x or hits == 0 then return nil end
	local sx, sy, n, boss = 0, 0, 0, false
	for _, p in ipairs(group) do
		if dist(x, y, p.x, p.y) <= radius then
			sx, sy, n = sx + p.x, sy + p.y, n + 1
			if hits == 1 then boss = p.src.npc ~= nil and (NPC.IsBoss(p.src.npc) or fight.DC_BOSS_NAMES[p.src.name or ""] == true) end
		end
	end
	if n == 0 then return x, y, hits, boss end
	local mx, my = sx / n, sy / n
	local scale = math.min(1, reach / math.max(1, dist(hx, hy, mx, my)))
	mx, my = hx + (mx - hx) * scale, hy + (my - hy) * scale
	for _, p in ipairs(group) do
		if dist(x, y, p.x, p.y) <= radius and dist(mx, my, p.x, p.y) > radius then return x, y, hits, boss end
	end
	return mx, my, hits, boss
end
function hb.legion(hero, ctx, allow_fn)
	local units = ctx.units
	local _, harp_cp = hb.legion_items(hero, ctx, allow_fn)
	if harp_cp then return true, harp_cp, false end
	local saved, scp, sinst = hb.legion_rescue(hero, ctx, allow_fn)
	if saved then return true, scp, sinst end
	if #units == 0 or ctx.dodge_only then return false end
	local hx, hy = origin(hero)
	local t = GameRules.GetGameTime()
	local arena = fight.lc_arena
	local active = arena ~= nil and arena.owner == hero and t >= arena.started and t < arena.until_t
	local ult = hb.find_ab(hero, {"legion_commander_gladiators_unite", "legion_commander_gladiators_unite_dc"}, allow_fn)
	if #units >= 4 and ult and not active and not ctx.kiting and (not ctx.wave_left or ctx.wave_left > 1.5) and precious_ok(ctx) and hb.ready_ok(hero, ult, ctx) then
		local delay = fight.cast_delay(ult, 0.3)
		local r = special(ult, {"radius", "arena_radius"})
		if r < 280 or r > 900 then r = 625 end
		local reach = math.max(0, math.min(hb.ab_range(hero, ult, 500) - 8, r - 125))
		local x, y, count = hb.lc_cluster(hero, units, r - 42, reach, delay)
		if x and count >= 4 and hb.future_hits(units, x, y, r, delay + 0.45) >= 3 then
			local duration = special(ult, {"duration"})
			if duration < 3 or duration > 25 then duration = 12 end
			local ok, cp, inst = hb.cast_pos(ult, x, y, ctx)
			if ok then
				fight.lc_arena = {owner = hero, x = x, y = y, r = r, radius = r, until_t = t + delay + duration, ability = ult, started = t}
				return true, cp, inst
			end
		end
	end
	local oo = hb.find_ab(hero, {"legion_commander_overwhelming_odds_dc", "legion_commander_overwhelming_odds"}, allow_fn)
	if oo and hb.ready_ok(hero, oo, ctx) then
		local delay = fight.cast_delay(oo, 0)
		local beh = hb.ab_beh(oo)
		local point = has(beh, B_POINT) and not has(beh, B_NO_TARGET)
		local rad = special(oo, {"radius", "aoe_radius"})
		if rad < 280 or rad > 1000 then rad = 550 end
		local x, y, count, boss = hb.lc_cluster(hero, units, rad, point and hb.ab_range(hero, oo, 900) or 0, delay)
		if x and (count >= 2 or boss or (count >= 1 and ctx.hp < 0.65)) then
			if point then return hb.cast_pos(oo, x, y, ctx) end
			return hb.cast_nt(oo, ctx)
		end
	end
	local duel = hb.find_ab(hero, {"legion_commander_duel_dc", "legion_commander_duel"}, allow_fn)
	if duel and hb.ready_ok(hero, duel, ctx) and not ctx.kiting and ctx.hp >= 0.45 and precious_ok(ctx) then
		local rng_d = hb.ab_range(hero, duel, 200) + 120
		local tgt = ctx.focus
		if not (tgt and dist(hx, hy, tgt.x, tgt.y) <= rng_d and (tgt.big or tgt.hero or (tgt.weight or 1) >= 2)) then
			tgt = nil
			for i = 1, #units do
				local u = units[i]
				if (u.big or u.hero) and dist(hx, hy, u.x, u.y) <= rng_d then tgt = u break end
			end
		end
		if tgt then
			local ok, cp, inst = hb.cast_tgt(duel, tgt.npc, ctx)
			if ok then
				local duration = special(duel, {"duration"})
				fight.lc_duel = {owner = hero, npc = tgt.npc, at = t, until_t = t + (duration > 0 and math.min(duration, 10) or 5.5)}
			end
			return ok, cp, inst
		end
	end
	return false
end
function hb.rlc(hero, key)
	local stem = "dark_carnival_relic_" .. key
	return NPC.HasModifier(hero, "modifier_item_" .. stem) or NPC.HasModifier(hero, "modifier_" .. stem)
		or NPC.GetItem(hero, "item_" .. stem, true) ~= nil
end
function hb.kvr(ab, def, keys)
	local v = special(ab, keys or {"radius"})
	if v >= 60 and v <= 1600 then return v end
	return def
end
function hb.eliteu(u)
	if not u or u.prio_destroy or u.visible == false then return false end
	if u.big or u.hero then return true end
	return (u.name or ""):find("captain", 1, true) ~= nil
end
function hb.allyok(hero, a)
	if not a or not Entities.Contains(a) or not Entity.IsAlive(a) or Entity.IsDormant(a) or NPC.IsIllusion(a)
		or Entity.GetTeamNum(a) ~= Entity.GetTeamNum(hero) then return false end
	local oog = Enum.ModifierState and Enum.ModifierState.MODIFIER_STATE_OUT_OF_GAME
	return not (oog and NPC.HasState(a, oog))
end
function hb.fhits(units, x, y, r, delay)
	local n, sc = 0, 0
	local dl = delay or 0
	for i = 1, #units do
		local u = units[i]
		if not u.attack_only and u.visible ~= false
			and dist(x, y, u.x + (u.vx or 0) * dl, u.y + (u.vy or 0) * dl) <= r + math.min(48, (u.hull or 0) * 0.5) then
			n = n + 1
			sc = sc + (u.weight or 1)
		end
	end
	return n, sc
end
function hb.touch(ctx, radius, delay)
	local x, y = origin(ctx.hero)
	local n, elite = 0, false
	for _, u in ipairs(ctx.units) do
		if u.visible ~= false and not u.attack_only
			and dist(x, y, u.x + (u.vx or 0) * delay, u.y + (u.vy or 0) * delay) <= radius + math.min(48, (u.hull or 0) * 0.5) then
			n = n + 1
			if hb.eliteu(u) then elite = true end
		end
	end
	return n, elite
end
function hb.dashok(ctx, x, y, escape)
	if hb.unsafe(ctx, x, y) then return false end
	local hx, hy = origin(ctx.hero)
	local steps = math.ceil(dist(hx, hy, x, y) / 100)
	local leaving = escape and hb.unsafe(ctx, hx, hy)
	for i = 1, steps - 1 do
		local bad = hb.unsafe(ctx, hx + (x - hx) * i / steps, hy + (y - hy) * i / steps)
		if bad and not leaving then return false end
		if not bad then leaving = false end
	end
	return true
end
function hb.chanok(ctx, clear)
	if ctx.kiting or ctx.dodge_only then return false end
	local hx, hy = origin(ctx.hero)
	if hb.unsafe(ctx, hx, hy) then return false end
	return hb.fhits(ctx.units, hx, hy, clear, 0) == 0 and hb.fhits(ctx.units, hx, hy, clear, 0.45) == 0
end
function hb.mfin(hero, u, raw, eta)
	if not u or not u.npc or u.immune or (raw or 0) <= 0 or not Entities.Contains(u.npc) then return false end
	local hp = Entity.GetHealth(u.npc) or 0
	if hp <= 0 then return false end
	local mr = NPC.GetMagicalArmorValue and select(2, pcall(NPC.GetMagicalArmorValue, u.npc))
	if type(mr) ~= "number" or mr > 1 or mr < -1 then mr = 0.25 end
	local amp = NPC.GetBaseSpellAmp and select(2, pcall(NPC.GetBaseSpellAmp, hero))
	if type(amp) ~= "number" then amp = 0 end
	if math.abs(amp) > 1 then amp = amp / 100 end
	local dealt = math.floor(raw * math.max(0, 1 + amp) * (1 - mr))
	local need = math.max(hp, u.hp or 0) + math.max(0, NPC.GetHealthRegen(u.npc) or 0) * (eta or 0)
	if need > dealt then return false end
	if NPC.GetBarriers then
		local ok, bar = pcall(NPC.GetBarriers, u.npc)
		if not ok then return false end
		if type(bar) == "table" then
			local m, a = bar.magic, bar.all
			need = need + (type(m) == "table" and tonumber(m.current) or 0) + (type(a) == "table" and tonumber(a.current) or 0)
		end
	end
	return need <= dealt
end
function hb.trows(hero, ctx)
	local f = cur_frame()
	local c = hb.trows_c
	if c and c.f == f and c.hero == hero and c.units == ctx.units then return c.rows end
	local t = GameRules.GetGameTime()
	local hx, hy = origin(hero)
	local mem = hb.trows_hp or {}
	hb.trows_hp = mem
	local list = {hero}
	if not fight.brawl then
		for _, a in ipairs(fight.heroes()) do
			if a ~= hero then list[#list + 1] = a end
		end
	end
	local rows = {}
	for _, u in ipairs(list) do
		if hb.allyok(hero, u) then
			local x, y = origin(u)
			local hp, cap = Entity.GetHealth(u), math.max(1, Entity.GetMaxHealth(u))
			local idx = Entity.GetIndex(u)
			local s = mem[idx]
			if not s or t < s.t or t - s.t > 0.48 or s.cap ~= cap then
				s = {t = t, hp = hp, cap = cap}
				mem[idx] = s
			end
			rows[#rows + 1] = {unit = u, x = x, y = y, d = dist(hx, hy, x, y), hp = hp / cap, missing = cap - hp,
				drop = math.max(0, (s.hp - hp) / cap), near = hb.enemies_in(ctx.units, x, y, 480)}
		end
	end
	hb.trows_c = {f = f, hero = hero, units = ctx.units, rows = rows}
	return rows
end
function hb.aid(hero, ctx, range, limit, dispel)
	local best, rank, best_hp, cc_best
	for _, a in ipairs(hb.trows(hero, ctx)) do
		if a.d <= range then
			local u = a.unit
			local cc = dispel and (NPC.IsStunned(u) or NPC.HasState(u, HEXED) or (rd.ROOTED and NPC.HasState(u, rd.ROOTED))
				or NPC.HasState(u, SILENCED)) or false
			if a.hp < limit or cc then
				local score = (cc and 1 or 0) + (a.hp < 0.25 and 1.5 or 0) + 1 - a.hp + math.min(a.near, 3) * 0.045
				if not rank or score > rank then best, rank, best_hp, cc_best = u, score, a.hp, cc end
			end
		end
	end
	return best, best_hp, cc_best
end
function hb.icept(u, hx, hy, prep, speed, range)
	if speed <= 0 or range <= 0 then return nil end
	local vx, vy = u.vx or 0, u.vy or 0
	local dx, dy = u.x - hx + vx * prep, u.y - hy + vy * prep
	local r2 = dx * dx + dy * dy
	local dot = dx * vx + dy * vy
	local disc = dot * dot + (speed * speed - vx * vx - vy * vy) * r2
	if disc < 0 then return nil end
	local div = math.sqrt(disc) - dot
	if div <= 0 then return nil end
	local flight = r2 / div
	if flight * speed > range then return nil end
	return dx + vx * flight, dy + vy * flight, prep + flight
end
function hb.castvt(ab, tgt, ex, ey, ctx)
	local player = ctx.player or Players.GetLocal()
	if not player or not (tgt and Entities.Contains(tgt)) then return false end
	local hz = Entity.GetAbsOrigin(ctx.hero).z
	local push = ctx.push == true
	local issuer = Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY
	local v_ord = (Enum and Enum.UnitOrder and Enum.UnitOrder.DOTA_UNIT_ORDER_VECTOR_TARGET_POSITION) or 30
	local ok1, r1 = pcall(Player.PrepareUnitOrders, player, v_ord, nil, Vector(ex, ey, hz), ab, issuer, ctx.hero, false, false, push, true, ctx.tag)
	if not ok1 or r1 == false then return false end
	local ok2, r2 = pcall(Player.PrepareUnitOrders, player, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_TARGET, tgt, Vector(0, 0, 0), ab, issuer, ctx.hero, false, false, push, true, ctx.tag)
	if not ok2 or r2 == false then return false end
	mark(ab)
	return true, fight.cast_delay(ab, 0), false
end
function hb.mars_bulwark(hero, ctx, allow_fn)
	local bul = hb.find_ab(hero, {"mars_bulwark_dc", "mars_bulwark"}, allow_fn)
	if not bul or not ready(hero, bul) or not hb.rlc(hero, "legion_standard") then return false end
	local beh = hb.ab_beh(bul)
	if not (has(beh, B_TOGGLE) or has(beh, B_POINT) or has(beh, B_NO_TARGET)) then return false end
	local hx, hy = origin(hero)
	local is_on = (Ability.GetToggleState and Ability.GetToggleState(bul)) or hb.has_mod(hero, "modifier_mars_bulwark_active")
		or hb.has_mod(hero, "modifier_mars_bulwark_active_dc")
	local want = not ctx.kiting and ctx.hp >= 0.36 and hb.enemies_in(ctx.units, hx, hy, 640) >= 1
	if (want and true or false) == (is_on and true or false) then return false end
	local now = GameRules.GetGameTime()
	if now < (hb.bul_t or -99) then hb.bul_t = nil end
	if now - (hb.bul_t or -99) < 1 then return false end
	if has(beh, B_TOGGLE) and not has(beh, B_POINT) then
		if Ability.Toggle(bul, false, ctx.push == true, true, ctx.tag) == false then return false end
		mark(bul)
		hb.bul_t = now
		return true, 0, true
	end
	local ok, cp, inst
	if has(beh, B_POINT) then
		local tgt = want and (ctx.focus or fight.nearest(hx, hy, ctx.units)) or nil
		if want and not tgt then return false end
		ok, cp, inst = hb.cast_pos(bul, tgt and tgt.x or hx, tgt and tgt.y or hy, ctx)
	else
		ok, cp, inst = hb.cast_nt(bul, ctx)
	end
	if ok then hb.bul_t = now end
	return ok, cp, inst
end
function hb.mars(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local okb, cpb, instb = hb.mars_bulwark(hero, ctx, allow_fn)
	if okb then return okb, cpb, instb end
	local arena = hb.find_ab(hero, {"mars_arena_of_blood_dc", "mars_arena_of_blood"}, allow_fn)
	if arena and not ctx.kiting and hb.ready_ok(hero, arena, ctx) and precious_ok(ctx) then
		local rng = hb.ab_range(hero, arena, 450)
		local rad = hb.radius(arena, 520)
		local x, y, sc, hits = fight.best_circle(hx, hy, units, rad, rng, 0.35, ctx.focus)
		if x and (hits >= 4 or sc >= 3.8) and hb.future_hits(units, x, y, rad, 0.65) >= math.min(3, hits) then
			return hb.cast_pos(arena, x, y, ctx)
		end
	end
	local spear = hb.find_ab(hero, {"mars_spear_dc", "mars_spear"}, allow_fn)
	if spear and hb.ready_ok(hero, spear, ctx) then
		local reach, width = special(spear, {"spear_range"}), special(spear, {"spear_width"})
		local rng = hb.ab_range(hero, spear, reach > 0 and reach or 1100)
		local x, y, sc, hits = fight.best_line(hx, hy, units, width > 0 and 2 * width or 180, rng, 1400, fight.cast_delay(spear, 0.25), ctx.focus)
		if x and hits > 0 and (hits >= 2 or sc >= 2.2 or ctx.big) then
			return hb.cast_pos(spear, x, y, ctx)
		end
	end
	local reb = hb.find_ab(hero, {"mars_gods_rebuke_dc", "mars_gods_rebuke"}, allow_fn)
	if reb and hb.ready_ok(hero, reb, ctx) then
		local total_r = hb.rlc(hero, "total_rebuke")
		if not total_r or ctx.hp >= 0.42 then
			local rng = hb.ab_range(hero, reb, 500)
			local ang = special(reb, {"angle"})
			local edge = math.cos(math.rad((ang > 0 and ang <= 360 and ang or 140) * 0.5))
			local _, _, near = fight.contact_targets(reb, units, hx, hy, rng)
			local aim, best, hits
			for _, u in ipairs(near) do
				local dx, dy = u.x - hx, u.y - hy
				local d = math.max(1, dist(hx, hy, u.x, u.y))
				local sc, n = 0, 0
				for _, v in ipairs(near) do
					if v == u or dx * (v.x - hx) + dy * (v.y - hy) >= edge * d * dist(hx, hy, v.x, v.y) then
						sc, n = sc + (v.weight or 1), n + 1
					end
				end
				if (not best or sc > best) and (not total_r or (hb.dashok(ctx, u.x, u.y) and fight.safe_dash(ctx, u.x, u.y))) then best, hits, aim = sc, n, u end
			end
			if aim and (hits >= 2 or best >= 2.0 or ctx.mana >= 0.25) then
				return hb.cast_pos(reb, aim.x, aim.y, ctx)
			end
		end
	end
	return false
end
function hb.db_solar(hero, ab, ctx)
	if ctx.hp <= 0.35 or ctx.dodge_only or NPC.IsChannellingAbility(hero) or not hb.ready_ok(hero, ab, ctx) then return false end
	local hx, hy = origin(hero)
	local radius = hb.kvr(ab, 500, {"radius"})
	local offset = special(ab, {"max_offset_distance"})
	offset = math.min(offset > 0 and offset or 350, radius * 0.65)
	local pulsar = hb.rlc(hero, "pulsar_explosion")
	local best, rank
	for _, ally in ipairs(fight.heroes()) do
		if ally ~= hero and hb.allyok(hero, ally) then
			local ax, ay = origin(ally)
			local hp = Entity.GetHealth(ally) / math.max(1, Entity.GetMaxHealth(ally))
			local d = dist(hx, hy, ax, ay)
			local urgent = hp <= 0.40
			if d <= 3200 and (urgent or not (ctx.kiting or ctx.hp < 0.48)) then
				local units = ctx.units
				if d > 800 and urgent then units = fight.enemies(hero, Entity.GetAbsOrigin(ally), radius + 300) or {} end
				local pressure, n, sx, sy, fx, fy = 0, 0, 0, 0, 0, 0
				for _, u in ipairs(units) do
					if u.visible ~= false and not u.prio_destroy and not u.attack_only then
						local r = dist(ax, ay, u.x, u.y)
						if r <= radius + 150 then pressure = pressure + 1 end
						if r <= radius + offset and (u.hits_to_kill or 2) > 1 then
							n, sx, sy = n + 1, sx + u.x, sy + u.y
							fx, fy = fx + u.x + (u.vx or 0) * 0.85, fy + u.y + (u.vy or 0) * 0.85
						end
					end
				end
				local save = urgent and pressure > 0
				if save or not (ctx.kiting or n < 6 or ctx.hp < 0.48) then
					local function score(x, y)
						if hb.unsafe(ctx, x, y) then return end
						local hits, lasting = 0, 0
						for _, u in ipairs(units) do
							if u.visible ~= false and not u.prio_destroy and not u.attack_only and (u.hits_to_kill or 2) > 1
								and dist(x, y, u.x, u.y) <= radius then
								hits = hits + 1
								if dist(x, y, u.x + (u.vx or 0) * 0.85, u.y + (u.vy or 0) * 0.85) <= radius then lasting = lasting + 1 end
							end
						end
						if not save and (hits < 6 or lasting < 5) then return end
						local value = (save and 1000 + (1 - hp) * 150 or 0) + lasting * 3 + hits - dist(ax, ay, x, y) / 100
						if pulsar and not save then value = value + hb.fhits(units, x, y, radius * 0.57, 0.85) * 1.6 end
						if not rank or value > rank then rank, best = value, {x = x, y = y} end
					end
					score(ax, ay)
					if n >= 6 and not save then
						local dx, dy = sx / n - ax, sy / n - ay
						local k = math.min(1, offset / math.max(1, math.sqrt(dx * dx + dy * dy)))
						score(ax + dx * k, ay + dy * k)
						dx, dy = (sx + fx) / (2 * n) - ax, (sy + fy) / (2 * n) - ay
						k = math.min(1, offset / math.max(1, math.sqrt(dx * dx + dy * dy)))
						score(ax + dx * k, ay + dy * k)
					end
				end
			end
		end
	end
	if not best then return false end
	return hb.cast_pos(ab, best.x, best.y, ctx)
end
function hb.db_pulse(hero, ctx, ch, sg)
	local hx, hy = origin(hero)
	local range = hb.ab_range(hero, ch, 1100)
	local radius = hb.kvr(sg, 500, {"radius"}) * 0.5
	local speed = special(ch, {"projectile_speed"})
	local cp = fight.cast_delay(ch, 0.25)
	local group = {}
	for _, u in ipairs(ctx.units) do
		if not (u.attack_only or u.prio_destroy or u.immune) and u.visible ~= false then
			local eta = math.min(1.1, cp + dist(hx, hy, u.x, u.y) / (speed > 0 and speed or 1600) + 0.24)
			group[#group + 1] = {x = u.x + (u.vx or 0) * eta, y = u.y + (u.vy or 0) * eta, vx = 0, vy = 0, hull = 0,
				weight = hb.eliteu(u) and 3.5 or (u.hits_to_kill or 2) > 1 and 1 or 0.35}
		end
	end
	for _, r in ipairs(hb.trows(hero, ctx)) do
		if r.hp <= 0.76 and (r.hp <= 0.48 or r.near > 0) then
			group[#group + 1] = {x = r.x, y = r.y, vx = 0, vy = 0, hull = 0, weight = r.hp <= 0.4 and 8 or 2.4}
		end
	end
	local x, y, score, hits = fight.best_circle(hx, hy, group, radius, range, 0)
	if x and (score >= 3 or (hits >= 2 and score >= 1.8)) then return x, y end
	return nil
end
function hb.dawnbreaker(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local sg = hb.find_ab(hero, {"dawnbreaker_solar_guardian", "dawnbreaker_solar_guardian_dc"}, allow_fn)
	if sg then
		local ok, cp, inst = hb.db_solar(hero, sg, ctx)
		if ok then return ok, cp, inst end
	end
	if ctx.dodge_only then return false end
	local ch = hb.find_ab(hero, {"dawnbreaker_celestial_hammer"}, allow_fn)
	local learned = sg or NPC.GetAbility(hero, "dawnbreaker_solar_guardian") or NPC.GetAbility(hero, "dawnbreaker_solar_guardian_dc")
	local gleam = ch and learned and hb.valid_ab(learned) and (Ability.GetLevel(learned) or 0) > 0
		and hb.ready_ok(hero, ch, ctx) and hb.rlc(hero, "gleaming_hammer")
	local chx, chy
	if gleam then
		chx, chy = hb.db_pulse(hero, ctx, ch, learned)
		if chx and (ctx.hp <= 0.48 or hb.best_ally(hero, hb.ab_range(hero, ch, 1100), "hurt", units, 0.42)) then
			return hb.cast_pos(ch, chx, chy, ctx)
		end
	end
	local lum = hb.find_ab(hero, {"dawnbreaker_luminosity_dc", "dawnbreaker_luminosity"}, allow_fn)
	if lum and hb.ready_ok(hero, lum, ctx) and has(hb.ab_beh(lum), B_NO_TARGET) and not ctx.kiting then
		local reach = math.max(170, (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus(hero) or 0)) + 42
		local n, elite = hb.contact(ctx, reach, 0.22)
		if n > 0 and (not hb.rlc(hero, "solar_battery") or n >= 2 or elite or ctx.hp < 0.7
			or (hb.rlc(hero, "sunward_armor") and hb.fhits(units, hx, hy, 315, 0.26) >= 2)) then
			return hb.cast_nt(lum, ctx)
		end
	end
	if chx then return hb.cast_pos(ch, chx, chy, ctx) end
	local sb = hb.find_ab(hero, {"dawnbreaker_fire_wreath"}, allow_fn)
	if sb and hb.ready_ok(hero, sb, ctx) and ctx.hp >= 0.35 and not ctx.kiting then
		local x, y, sc, hits = fight.best_line(hx, hy, units, 300, 380, 0, 0.24, ctx.focus)
		if x and hits > 0 and (hits >= 2 or sc >= 2.0 or ctx.big) then
			local k = math.min(1, 240 / math.max(1, dist(hx, hy, x, y)))
			if hb.dashok(ctx, hx + (x - hx) * k, hy + (y - hy) * k) then
				return hb.cast_pos(sb, x, y, ctx)
			end
		end
	end
	if ch and not gleam and hb.ready_ok(hero, ch, ctx) then
		local rng = hb.ab_range(hero, ch, 1100)
		local x, y, sc, hits = fight.best_line(hx, hy, units, 240, rng, 1500, 0.25, ctx.focus)
		if x and (hits >= 2 or sc >= 2.2) then
			return hb.cast_pos(ch, x, y, ctx)
		end
	end
	return false
end
function hb.sb_charging(hero)
	return hb.has_mod(hero, "modifier_spirit_breaker_charge_of_darkness") or hb.has_mod(hero, "modifier_spirit_breaker_charge_of_darkness_dc")
end
function hb.sb_bulldozing(hero)
	return hb.has_mod(hero, "modifier_spirit_breaker_bulldoze") or hb.has_mod(hero, "modifier_spirit_breaker_bulldoze_dc")
end
function hb.sb_valid(u)
	return u.npc ~= nil and Entity.IsAlive(u.npc) and u.visible ~= false and (u.hp or 1) > 0
		and not (u.immune or u.attack_only or u.prio_destroy) and not NPC.IsIllusion(u.npc)
end
function hb.sb_landing(units, x, y, lead, except, cap)
	local n = 0
	for i = 1, #units do
		local v = units[i]
		if v ~= except and not v.attack_only and v.visible ~= false and (v.hp or 1) > 0 then
			local dx, dy = v.x + (v.vx or 0) * lead - x, v.y + (v.vy or 0) * lead - y
			if dx * dx + dy * dy < 184900 then
				n = n + (hb.h1_major(v) and 2 or 1)
				if n > cap then return n end
			end
		end
	end
	return n
end
function hb.sb_can_return(ctx, hx, hy, x, y, delay)
	local left = ctx.wave_left
	if not left or left > 55 then return true end
	if left <= 6 then return false end
	local g = ctx.exit_goal
	if not g then return left > 10 end
	local after = dist(x, y, g.x, g.y)
	local speed = math.max(225, math.min(420, NPC.GetMoveSpeed(ctx.hero) or 300))
	if left <= 12 and after > dist(hx, hy, g.x, g.y) + 60 then return false end
	return left > delay + 4 + after * 1.35 / speed
end
function hb.sb_watch_ward(hero, t)
	local p = hb.sb_ward_check
	if not p then return end
	if t < p.at or t - p.at >= 20 then hb.sb_ward_check = nil return end
	local ns = NPC.GetAbility(hero, p.name)
	if not ns or ns ~= p.ns then hb.sb_ward_check = nil return end
	if (Ability.GetCooldown(ns) or 0) > 0 and not Ability.IsInAbilityPhase(ns) then
		hb.sb_ward_at = p.at
		hb.sb_ward_check = nil
	elseif t >= p.due and not Ability.IsInAbilityPhase(ns) then
		hb.sb_ward_check = nil
	end
end
function hb.sb_has_ward(hero, t)
	if not fight.has_relic(hero, "death_ward") then return false end
	if hb.sb_ward_check or (hb.sb_ward_at and t >= hb.sb_ward_at and t - hb.sb_ward_at < 20) then return false end
	local it = NPC.GetItem(hero, "item_dark_carnival_relic_death_ward", true)
	return not it or (Ability.GetCooldown(it) or 0) <= 0
end
function hb.sb_ward_center(hero, ctx, ns, hx, hy, rng, lead, radius)
	local damage = special(ns, {"damage"})
	if damage <= 0 then damage = 50 + 100 * Ability.GetLevel(ns) end
	local list = {}
	for _, u in ipairs(ctx.units) do
		if hb.sb_valid(u) and (u.hp or 0) > damage and (hb.h1_major(u) or (u.hits_to_kill or 3) > 1.5) then
			local px, py = u.x + (u.vx or 0) * lead, u.y + (u.vy or 0) * lead
			if (px - hx) ^ 2 + (py - hy) ^ 2 <= (rng + radius + 575) ^ 2 then list[#list + 1] = u end
		end
	end
	if #list < 2 then return nil end
	local x, y, _, hits = fight.best_circle(hx, hy, list, radius, rng, lead, ctx.focus)
	if not x or hits < 2 then return nil end
	local n, priority = 0, false
	for i, u in ipairs(list) do
		local px, py = u.x + (u.vx or 0) * lead, u.y + (u.vy or 0) * lead
		if (px - x) ^ 2 + (py - y) ^ 2 <= radius * radius then
			priority = priority or hb.h1_major(u)
			local count = 1
			for j, v in ipairs(list) do
				if i ~= j and (v.x + (v.vx or 0) * lead - px) ^ 2 + (v.y + (v.vy or 0) * lead - py) ^ 2 <= 330625 then
					count = count + 1
					if count == 7 then break end
				end
			end
			n = math.max(count, n)
			if n == 7 then break end
		end
	end
	if n < 3 and not (n >= 2 and priority) then return nil end
	if not hb.h1_safe(ctx, x, y) then return nil end
	return x, y, n
end
function hb.sb_beam(hero, hx, hy)
	if not fight.has_relic(hero, "sun_beam") or fight.has_relic(hero, "sun_beam_cooldown") or fight.has_relic(hero, "sun_beam_active") then return nil end
	local item = NPC.GetItem(hero, "item_dark_carnival_relic_sun_beam", true)
	if item and (Ability.GetCooldown(item) or 0) > 0 then return nil end
	local length = item and special(item, {"beam_length"}) or 0
	if length <= 0 then length = 1000 end
	local allies, team = {}, Entity.GetTeamNum(hero)
	for _, a in ipairs(fight.heroes()) do
		if a ~= hero and Entities.Contains(a) and Entity.IsAlive(a) and not Entity.IsDormant(a) and Entity.GetTeamNum(a) == team
			and not NPC.IsIllusion(a) and not NPC.HasState(a, OUT_OF_GAME) then
			local x, y = origin(a)
			local frac = Entity.GetHealth(a) / math.max(1, Entity.GetMaxHealth(a))
			if frac < 0.92 and dist(hx, hy, x, y) <= length then
				allies[#allies + 1] = {dx = x - hx, dy = y - hy, bonus = math.min(1.05, (1 - frac) * 1.6)}
			end
		end
	end
	return {allies = allies, length = length}
end
function hb.sb_bonus(units, beam, trail, hx, hy, x, y, speed)
	local len = dist(hx, hy, x, y)
	if len < 1 then return 0 end
	local nx, ny = (x - hx) / len, (y - hy) / len
	local bonus = 0
	if trail then
		bonus = math.min(4, math.max(0, hb.h1_line_hits(units, hx, hy, x, y, 138, speed) - 1)) * 0.20
	end
	if not beam then return bonus end
	local count = hb.h1_line_hits(units, hx, hy, hx + nx * beam.length, hy + ny * beam.length, 130, 100000)
	local heal = 0
	for _, a in ipairs(beam.allies) do
		if a.dx * nx + a.dy * ny > 0 and math.abs(a.dx * ny - a.dy * nx) <= 130 then heal = heal + a.bonus end
	end
	return bonus + math.min(count, 5) * 0.18 + math.min(heal, 1.45)
end
function hb.spirit_breaker(hero, ctx, allow_fn)
	local t = GameRules.GetGameTime()
	if hb.sb_ward_check then hb.sb_watch_ward(hero, t) end
	if hb.sb_charging(hero) or ctx.dodge_only then return false end
	local hx, hy = origin(hero)
	local units = ctx.units
	local risk = fight.combat_health(hero, ctx.hp)
	local regalia = fight.has_relic(hero, "imperators_regalia")
	local bull = hb.find_ab(hero, {"spirit_breaker_bulldoze_dc", "spirit_breaker_bulldoze"}, allow_fn)
	if bull and not hb.sb_bulldozing(hero) and hb.ready_ok(hero, bull, ctx) then
		if hb.enemies_in(units, hx, hy, regalia and 1280 or 850) >= (regalia and 1 or 2) or ctx.big or ctx.hp < 0.70 then
			return hb.cast_nt(bull, ctx)
		end
	end
	local pp = hb.find_ab(hero, {"spirit_breaker_planar_pocket"}, allow_fn)
	if pp and hb.ready_ok(hero, pp, ctx) then
		if hb.enemies_in(units, hx, hy, 700) >= 2 or ctx.big then
			return hb.cast_nt(pp, ctx)
		end
	end
	local wave_ok = not ctx.wave_left or ctx.wave_left > 6
	local ns = hb.find_ab(hero, {"spirit_breaker_nether_strike_dc", "spirit_breaker_nether_strike"}, allow_fn)
	local pshift = fight.has_relic(hero, "planeshifting_gauntlets")
	local swarmed = hb.enemies_in(units, hx, hy, 420) >= 5
	local low = ctx.kiting or ctx.trapped or risk < 0.56
	if ns and wave_ok and risk >= (pshift and 0.25 or 0.36) and not (low and swarmed and not pshift)
		and (precious_ok(ctx) or pshift) and hb.ready_ok(hero, ns, ctx) then
		local beh = hb.ab_beh(ns)
		local rng = hb.ab_range(hero, ns, 750)
		if has(beh, B_POINT) then
			local lead = fight.cast_delay(ns, 1.0)
			local radius = hb.kv(ns, "radius", 350)
			local ward = hb.sb_has_ward(hero, t)
			local x, y
			if ward and not low then x, y = hb.sb_ward_center(hero, ctx, ns, hx, hy, rng, lead, radius) end
			if not x then
				local sc, hits
				x, y, sc, hits = fight.best_circle(hx, hy, units, radius, rng, lead, ctx.focus)
				if x and ((low and not pshift and hb.enemies_in(units, x, y, 360) >= 5)
					or (hits < (pshift and 2 or 3) and sc < (pshift and 2.2 or 2.8)) or not hb.h1_safe(ctx, x, y)) then x = nil end
			end
			if x and hb.sb_can_return(ctx, hx, hy, x, y, lead) then
				local ok, cp, inst = hb.cast_pos(ns, x, y, ctx)
				if ok and ward then
					hb.sb_ward_check = {at = t, due = t + math.max(0.35, lead + 0.29), ns = ns, name = Ability.GetName(ns)}
				end
				return ok, cp, inst
			end
		elseif has(beh, B_UNIT) then
			local f_ns = ctx.focus and (ctx.focus.big or ctx.focus.hero) and ctx.focus or nil
			local u = fight.best_unit(hx, hy, units, rng, 0, f_ns, false)
			if u and (u.big or u.hero or pshift) and hb.sb_can_return(ctx, hx, hy, u.x, u.y, 1) and hb.h1_safe(ctx, u.x, u.y) then
				return hb.cast_tgt(ns, u.npc, ctx)
			end
		end
	end
	local chg = hb.find_ab(hero, {"spirit_breaker_charge_of_darkness_dc", "spirit_breaker_charge_of_darkness"}, allow_fn)
	if chg and wave_ok and not ctx.kiting and risk >= 0.46 and hb.ready_ok(hero, chg, ctx) then
		local whistle = fight.has_relic(hero, "frenzied_whistle")
		local dice = fight.has_relic(hero, "heavy_dice")
		local repeated = false
		if whistle then
			local reserve = (bull and not hb.sb_bulldozing(hero)) and (Ability.GetManaCost(bull) or 0) or 0
			local mana = NPC.GetMana(hero) or 0
			local cost = math.max(1, Ability.GetManaCost(chg) or 0)
			local extra = math.min(2, math.max(0, math.floor(mana / cost) - 1))
			if extra > 0 then
				repeated = true
				local back = ctx.exit_goal and dist(hx, hy, ctx.exit_goal.x, ctx.exit_goal.y) or 0
				local deadline = 9 + (back + extra * 2500) / math.max(225, NPC.GetMoveSpeed(hero) or 300)
				if ctx.hp < 0.7 or (ctx.wave_left and ctx.wave_left <= deadline) or (#units < 3 and not ctx.big)
					or hb.enemies_in(units, hx, hy, 550) >= 9 or mana < (1 + extra) * cost + reserve then return false end
			end
		end
		local speed = math.max(500, (NPC.GetMoveSpeed(hero) or 300) + special(chg, {"movement_speed"}))
		local width = math.max(135, hb.kv(chg, "bash_radius", 275) - 45)
		local cap = ctx.hp < 0.62 and 3 or (hb.sb_bulldozing(hero) and 7 or 5)
		local beam = hb.sb_beam(hero, hx, hy)
		local trail = fight.has_relic(hero, "spectral_prowlers")
		local best_u, best_s = nil, -math.huge
		for i = 1, #units do
			local u = units[i]
			local d = dist(hx, hy, u.x, u.y)
			if d > 420 and d <= 1600 and hb.sb_valid(u) and (u.big or u.hero or #units >= 2) then
				local lead = math.min(1.25, 0.1 + d / speed)
				local x, y = u.x + (u.vx or 0) * lead, u.y + (u.vy or 0) * lead
				local n = hb.h1_line_hits(units, hx, hy, x, y, width, speed)
				local s = (u.weight or 1) + math.min(6, n) * (dice and 1.0 or 0.78) - d / 1800
				if regalia then s = s + math.floor(d / 600) * 0.65 end
				if beam or trail then s = s + hb.sb_bonus(units, beam, trail, hx, hy, x, y, speed) end
				if repeated and not u.big and not u.hero and n < 3 then s = -math.huge end
				if (u.big or u.hero or n >= 2) and (not whistle or ctx.hp >= 0.60 or u.big) and s > best_s and dist(hx, hy, x, y) <= 1600
					and hb.sb_can_return(ctx, hx, hy, x, y, lead) and hb.sb_landing(units, x, y, lead, u, cap) <= cap
					and hb.h1_safe(ctx, u.x, u.y) and hb.h1_safe(ctx, x, y) then
					best_s, best_u = s, u
				end
			end
		end
		if best_u then
			return hb.cast_tgt(chg, best_u.npc, ctx)
		end
	end
	return false
end
function hb.kk_charges(ab)
	if not Ability.GetCurrentCharges then return 0 end
	local ok, n = pcall(Ability.GetCurrentCharges, ab)
	return ok and tonumber(n) or 0
end
function hb.kk_note(hero, ab, lead)
	local t = GameRules.GetGameTime()
	local list = hb.kk_pending
	if not list or list.hero ~= hero then
		list = {hero = hero}
		hb.kk_pending = list
	end
	for i = #list, 1, -1 do
		if t < list[i].start or t > list[i].impact + 0.2 then table.remove(list, i) end
	end
	list[#list + 1] = {ab = ab, start = t, impact = t + lead}
end
function hb.kk_wave_blocked(hero)
	local list = hb.kk_pending
	if not list or list.hero ~= hero then return false end
	local t = GameRules.GetGameTime()
	for i = 1, #list do
		local p = list[i]
		if t >= p.start and t < p.impact + 0.1 then
			if not p.confirmed and hb.valid_ab(p.ab) and (Ability.GetCooldown(p.ab) or 0) > 0 then p.confirmed = true end
			if p.confirmed or t < p.start + 0.85 then return true end
		end
	end
	return false
end
function hb.kk_ship_pending(hero, tag)
	local p = hb.ship
	if not p or p.hero ~= hero or p.tag ~= tag then return false end
	local t = GameRules.GetGameTime()
	return t >= p.start and t <= p.deadline
end
function hb.kk_forecast(u, dt, gap)
	local n = u.npc
	if not n or not Entity.IsAlive(n) or Entity.IsDormant(n) then return nil end
	local vx, vy = u.vx or 0, u.vy or 0
	local root = Enum.ModifierState.MODIFIER_STATE_ROOTED
	if NPC.IsStunned(n) or (root and NPC.HasState(n, root)) or NPC.IsChannellingAbility(n)
		or ((NPC.IsAttacking and NPC.IsAttacking(n)) and not (NPC.IsRunning and NPC.IsRunning(n))) then
		vx, vy = 0, 0
	end
	if math.sqrt(vx * vx + vy * vy) > math.max(550, (NPC.GetMoveSpeed(n) or 0) * 1.25) then return nil end
	local crash = (gap > 0 and NPC.HasModifier(n, "modifier_absolute_no_cc")) and dt + gap or dt
	return u.x + vx * dt, u.y + vy * dt, u.x + vx * crash, u.y + vy * crash
end
function hb.kk_targets(ctx, dt, gap, plan)
	local list = {}
	for _, u in ipairs(ctx.units) do
		if not u.immune and not u.attack_only and u.visible ~= false and (u.hp or 1) > 0 then
			local x, y, ex, ey = hb.kk_forecast(u, dt, gap)
			if x and (not plan or (ex - plan.x) ^ 2 + (ey - plan.y) ^ 2 <= plan.r ^ 2) then
				local weight = (u.weight or 1) + (hb.h1_major(u) and 2 or 0)
				if plan and plan.victims[u.npc] then weight = weight + 2 end
				list[#list + 1] = {x = x, y = y, ex = ex, ey = ey, vx = 0, vy = 0, hull = 0, weight = weight, unit = u}
			end
		end
	end
	return list
end
function hb.kk_center(hx, hy, list, radius, reach)
	local r = radius * 0.9
	local x, y, _, hits = fight.best_circle(hx, hy, list, r, reach, 0, nil)
	if not x then return nil end
	local sx, sy, total = 0, 0, 0
	for _, v in ipairs(list) do
		if (v.x - x) ^ 2 + (v.y - y) ^ 2 <= r * r then
			sx, sy, total = sx + v.x * v.weight, sy + v.y * v.weight, total + v.weight
		end
	end
	if total > 0 then
		local cx, cy = sx / total, sy / total
		if (cx - hx) ^ 2 + (cy - hy) ^ 2 <= reach * reach then
			for _, v in ipairs(list) do
				if (v.x - x) ^ 2 + (v.y - y) ^ 2 <= r * r and (v.x - cx) ^ 2 + (v.y - cy) ^ 2 > r * r then return x, y, hits end
			end
			x, y = cx, cy
		end
	end
	return x, y, hits
end
function hb.kk_turn(hero, x, y)
	if NPC.GetTimeToFacePosition then
		local ok, sec = pcall(NPC.GetTimeToFacePosition, hero, Vector(x, y, Entity.GetAbsOrigin(hero).z))
		if ok and type(sec) == "number" and sec > 0 then return math.min(0.45, sec) end
	end
	return 0
end
function hb.kk_torrent_delay(q)
	return fight.cast_delay(q, 0.4) + hb.kv(q, "delay", 1.6)
end
function hb.kk_aim_torrent(hero, ctx, tor, hx, hy, plan)
	local lead = hb.kk_torrent_delay(tor)
	local base = lead
	local reach, r = hb.ab_range(hero, tor, 1300), hb.radius(tor, 250)
	local now = GameRules.GetGameTime()
	for pass = 1, 2 do
		if ctx.wave_left and ctx.wave_left <= lead + 0.15 then return false end
		local gap = plan and (plan.hit - now - lead) or 0
		if plan and gap < 0.08 then return false end
		local list = hb.kk_targets(ctx, lead, gap, plan)
		local x, y, hits = hb.kk_center(hx, hy, list, r, reach)
		if not x then return false end
		local turn = pass == 1 and hb.kk_turn(hero, x, y) or 0
		if turn > 0.04 then
			lead = lead + turn
		else
			local important = false
			for _, v in ipairs(list) do
				if (v.x - x) ^ 2 + (v.y - y) ^ 2 <= r * r and (hb.h1_major(v.unit) or (plan and plan.victims[v.unit.npc])) then
					important = true
					break
				end
			end
			if not important and (hits < 1 or (hits < 2 and (plan or ctx.mana < 0.35))) then return false end
			local ok, cp, inst = hb.cast_pos(tor, x, y, ctx)
			if ok then
				hb.kk_note(hero, tor, lead)
				cp = cp + (lead - base)
			end
			return ok, cp, inst
		end
	end
	return false
end
function hb.kk_combo(hero, ctx, allow_fn, hx, hy, tor)
	local now = GameRules.GetGameTime()
	local p = hb.ship
	if p and (p.hero ~= hero or now < p.start or now > p.deadline or p.tor ~= tor or p.tag ~= ctx.tag) then
		hb.ship = nil
		p = nil
	end
	if p then
		if not hb.valid_ab(p.ab) then
			hb.ship = nil
			return false
		end
		if (Ability.GetCooldown(p.ab) or 0) > 0 then p.confirmed = true end
		if now < p.due then return false end
		if not p.confirmed then
			hb.ship = nil
			return false
		end
		if ctx.dodge_only or not hb.ready_ok(hero, tor, ctx) then return false end
		local ok, cp, inst = hb.kk_aim_torrent(hero, ctx, tor, hx, hy, p)
		if ok then hb.ship = nil end
		return ok, cp, inst
	end
	local ship = hb.find_ab(hero, {"kunkka_ghostship_dc", "kunkka_ghostship"}, allow_fn)
	if not ship or not tor or ctx.kiting or ctx.dodge_only or not hb.ready_ok(hero, ship, ctx) or not hb.ready_ok(hero, tor, ctx)
		or NPC.GetMana(hero) < (Ability.GetManaCost(ship) or 0) + (Ability.GetManaCost(tor) or 0) then return nil end
	local launch = fight.cast_delay(ship, 0.3)
	local impact = launch + hb.kv(ship, "ghostship_distance", 2000) / hb.kv(ship, "ghostship_speed", 650)
	local base = impact
	local stun = hb.kv(tor, "stun_duration", 1.4)
	local lead = hb.kk_torrent_delay(tor)
	local wait = math.max(launch + 0.12, impact - lead - math.min(0.80, stun * 0.6))
	local gap = impact - wait - lead
	if gap < 0.15 or gap >= stun then return nil end
	local qr, sr = hb.radius(tor, 250), hb.kv(ship, "ghostship_width", 425)
	local qreach, sreach = hb.ab_range(hero, tor, 1300), hb.ab_range(hero, ship, 1000)
	for pass = 1, 2 do
		if ctx.wave_left and ctx.wave_left <= impact + 0.25 then return nil end
		local group = hb.kk_targets(ctx, wait + lead, gap, nil)
		local qx, qy = hb.kk_center(hx, hy, group, qr, qreach)
		if not qx then return nil end
		local landing = {}
		for _, v in ipairs(group) do
			if (v.x - qx) ^ 2 + (v.y - qy) ^ 2 <= qr * qr then
				v.x, v.y = v.ex, v.ey
				landing[#landing + 1] = v
			end
		end
		local x, y = hb.kk_center(hx, hy, landing, sr, sreach)
		if not x then return nil end
		local turn = pass == 1 and hb.kk_turn(hero, x, y) or 0
		if turn > 0.04 then
			impact, wait = impact + turn, wait + turn
		else
			local good, important, victims = 0, false, {}
			for _, v in ipairs(landing) do
				if (v.x - x) ^ 2 + (v.y - y) ^ 2 <= (sr * 0.9) ^ 2 then
					victims[v.unit.npc] = true
					good = good + 1
					if hb.h1_major(v.unit) then important = true end
				end
			end
			if not important and (good < 3 or not precious_ok(ctx)) then return nil end
			local ok, cp, inst = hb.cast_pos(ship, x, y, ctx)
			if ok then
				hb.kk_note(hero, ship, impact)
				cp = cp + (impact - base)
				hb.ship = {hero = hero, tag = ctx.tag, ab = ship, tor = tor, start = now, due = now + wait,
					deadline = now + impact - lead - 0.08, hit = now + impact, x = x, y = y, r = sr, victims = victims}
			end
			return ok, cp, inst
		end
	end
	return nil
end
function hb.kk_cleave_score(cone, units, target, hx, hy)
	if target.attack_only or target.visible == false then return 0 end
	local lt = cone.delay
	local x, y = target.x + (target.vx or 0) * lt, target.y + (target.vy or 0) * lt
	local dx, dy = x - hx, y - hy
	local len = math.sqrt(dx * dx + dy * dy)
	if len < 1 then return 0 end
	dx, dy = dx / len, dy / len
	local count, major = 0, 0
	for _, u in ipairs(units) do
		if u ~= target and u.visible ~= false and not u.attack_only and (u.hp or 1) > 0 then
			local rx, ry = u.x + (u.vx or 0) * lt - x, u.y + (u.vy or 0) * lt - y
			local along = dx * rx + dy * ry
			if along > 0 and along <= cone.range and math.abs(dx * ry - dy * rx) <= cone.first + (cone.last - cone.first) * along / cone.range then
				count = count + 1
				if hb.h1_major(u) then major = major + 1 end
			end
		end
	end
	return count * 7 + major * 8
end
function hb.kk_tide(hero, ctx, allow_fn, hx, hy)
	if ctx.kiting or hb.kk_ship_pending(hero, ctx.tag) then return false end
	local dis = Enum.ModifierState.MODIFIER_STATE_DISARMED
	if (dis and NPC.HasState(hero, dis)) or NPC.HasState(hero, HEXED) then return false end
	local ab = hb.find_ab(hero, {"kunkka_tidebringer_dc", "kunkka_tidebringer"}, allow_fn)
	if not ab or not has(hb.ab_beh(ab), B_UNIT) or not hb.ready_ok(hero, ab, ctx) then return false end
	local t, n = GameRules.GetGameTime(), hb.kk_charges(ab)
	local last = hb.tide_hit
	if last and last.ab == ab and t >= last.t and t - last.t < 0.38 and last.n == n then return false end
	local l = math.min(4, math.max(1, Ability.GetLevel(ab)))
	local cone = {delay = 0.3, range = hb.kv(ab, "cleave_distance", 525 + 125 * l),
		first = hb.kv(ab, "cleave_starting_width", 150), last = hb.kv(ab, "cleave_ending_width", 450 + 50 * l)}
	local base = (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus(hero) or 0)
	local pick, best = nil, 6
	for _, u in ipairs(ctx.units) do
		if u.npc and u.visible ~= false and not u.attack_only and (u.hp or 1) > 0 and dist(hx, hy, u.x, u.y) <= base + (u.hull or 24) + 40 then
			local s = hb.kk_cleave_score(cone, ctx.units, u, hx, hy) + ((ctx.focus and ctx.focus.npc == u.npc) and 1 or 0)
			if s > best then pick, best = u, s end
		end
	end
	if not pick then return false end
	local ok, cp, inst = hb.cast_tgt(ab, pick.npc, ctx)
	if ok then hb.tide_hit = {ab = ab, n = n, t = t} end
	return ok, cp, inst
end
function hb.kunkka(hero, ctx, allow_fn)
	if ctx.dodge_only then return false end
	local hx, hy = origin(hero)
	local units = ctx.units
	local tor = hb.find_ab(hero, {"kunkka_torrent_dc", "kunkka_torrent"}, allow_fn)
	local fired, fcp, finst = hb.kk_combo(hero, ctx, allow_fn, hx, hy, tor)
	if fired ~= nil then return fired, fcp, finst end
	local ts = hb.find_ab(hero, {"kunkka_torrent_storm"}, allow_fn)
	if ts and (not ctx.wave_left or ctx.wave_left > 2) and hb.ready_ok(hero, ts, ctx) and precious_ok(ctx) then
		local x, y, sc, hits = fight.best_circle(hx, hy, units, 750, 1100, 0.5, ctx.focus)
		if x and (hits >= 4 or sc >= 3.8) then
			return hb.cast_pos(ts, x, y, ctx)
		end
	end
	local ship = hb.find_ab(hero, {"kunkka_ghostship_dc", "kunkka_ghostship"}, allow_fn)
	if ship and (not tor or (Ability.GetCooldown(tor) or 0) > 4) and hb.ready_ok(hero, ship, ctx) and precious_ok(ctx) then
		local x, y, sc, hits = fight.best_line(hx, hy, units, 425, 1300, 650, 0.5, ctx.focus)
		if x and (hits >= 3 or sc >= 3.2) then
			local ok, cp, inst = hb.cast_pos(ship, x, y, ctx)
			if ok then hb.kk_note(hero, ship, fight.cast_delay(ship, 0.3) + 2000 / 650) end
			return ok, cp, inst
		end
	end
	if tor and hb.ready_ok(hero, tor, ctx) then
		local ok, cp, inst = hb.kk_aim_torrent(hero, ctx, tor, hx, hy, nil)
		if ok then return ok, cp, inst end
	end
	local tw = hb.find_ab(hero, {"kunkka_tidal_wave_dc", "kunkka_tidal_wave"}, allow_fn)
	if tw and not hb.kk_ship_pending(hero, ctx.tag) and not hb.kk_wave_blocked(hero) and hb.ready_ok(hero, tw, ctx) then
		local x, y, sc, hits = fight.best_line(hx, hy, units, 550, 1100, 700, 0.2, ctx.focus)
		if x and (hits >= 2 or sc >= 2.4) then
			return hb.cast_pos(tw, x, y, ctx)
		end
	end
	local tok, tcp, tinst = hb.kk_tide(hero, ctx, allow_fn, hx, hy)
	if tok then return tok, tcp, tinst end
	local xm = hb.find_ab(hero, {"kunkka_x_marks_the_spot_dc"}, allow_fn)
	if xm and hb.ready_ok(hero, xm, ctx) and fight.has_relic(hero, "sea_legs") then
		if hb.enemies_in(units, hx, hy, 700) >= 2 then
			return hb.cast_nt(xm, ctx)
		end
	end
	return false
end
hb.DISPATCH.axe              = hb.axe
hb.DISPATCH.legion_commander = hb.legion
hb.DISPATCH.mars             = hb.mars
hb.DISPATCH.dawnbreaker      = hb.dawnbreaker
hb.DISPATCH.spirit_breaker   = hb.spirit_breaker
hb.DISPATCH.kunkka           = hb.kunkka
function hb.oracle(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local fp = hb.find_ab(hero, {"oracle_false_promise_dc", "oracle_false_promise"}, allow_fn)
	if fp and hb.ready_ok(hero, fp, ctx) then
		local rng = hb.ab_range(hero, fp, 850)
		local doomed = hb.lethal_ally(hero, rng, ctx, true)
		if doomed then return hb.cast_tgt(fp, doomed, ctx) end
		local ally = hb.best_ally(hero, rng, "hurt", units, 0.34)
		local ahp = ally and (Entity.GetHealth(ally) / math.max(1, Entity.GetMaxHealth(ally))) or 1
		if ally and ahp < 0.34 and not hb.protected(ally) then
			return hb.cast_tgt(fp, ally, ctx)
		elseif ctx.hp < 0.32 and not hb.protected(hero) and hb.enemies_in(units, hx, hy, 900) >= 1 then
			return hb.cast_tgt(fp, hero, ctx)
		end
	end
	local t = GameRules.GetGameTime()
	local pend = hb.oracle_edict
	if pend and (pend.owner ~= hero or t < pend.t or t > pend.t + 1.05) then
		hb.oracle_edict, pend = nil, nil
	end
	local pf = hb.find_ab(hero, {"oracle_purifying_flames_dc", "oracle_purifying_flames"}, allow_fn)
	local fe = hb.find_ab(hero, {"oracle_fates_edict_dc", "oracle_fates_edict"}, allow_fn)
	local heal = pf and hb.ready_ok(hero, pf, ctx)
	local protect = fe and hb.ready_ok(hero, fe, ctx)
	if heal or protect then
		local er = heal and hb.ab_range(hero, pf, 850) or 0
		local wr = protect and hb.ab_range(hero, fe, 700) or 0
		local flint = hb.rlc(hero, "pyromancers_flint")
		local reflect = protect and #units > 0 and hb.rlc(hero, "fatespinners_threads")
		local ally, best, shield, need
		for _, a in ipairs(hb.trows(hero, ctx)) do
			local u = a.unit
			local covered = hb.has_mod(u, "modifier_oracle_fates_edict") or hb.has_mod(u, "modifier_oracle_fates_edict_dc")
			local promised = hb.has_mod(u, "modifier_oracle_false_promise") or hb.has_mod(u, "modifier_oracle_false_promise_dc")
				or hb.has_mod(u, "modifier_oracle_false_promise_timer") or hb.has_mod(u, "modifier_oracle_false_promise_timer_dc")
			local score = 1 - a.hp + math.min(0.18, a.drop * 0.65) + math.min(3, a.near) * 0.035
			local recent = pend and pend.unit == u
			if heal and a.d <= er + 40 and (covered or promised) and (a.hp < 0.83 or promised or a.drop > 0.04) then
				if not (flint and recent and a.hp > 0.54 and not promised and a.drop < 0.04) then
					local sc = score + (promised and 0.8 or 0) + (a.hp < 0.27 and 0.45 or 0)
					if not best or sc > best then ally, best = u, sc end
				end
			elseif protect and not covered and not recent and not promised and a.d <= wr + 40 then
				local n = reflect and hb.enemies_in(units, a.x, a.y, 900) or 0
				local pressure = a.near > 0 or a.drop >= 0.02
				local paired = heal and a.d <= er and (NPC.GetMana(hero) or 0) >= (Ability.GetManaCost(fe) or 0) + (Ability.GetManaCost(pf) or 0)
				if (a.hp < 0.74 and (pressure or paired or flint)) or (reflect and pressure and (n >= 3 or ctx.big)) then
					local sc = score + math.min(n, 5) * 0.042 + (a.hp < 0.38 and 0.7 or 0)
					if not need or sc > need then shield, need = u, sc end
				end
			end
		end
		if ally and (not shield or best >= need) then return hb.cast_tgt(pf, ally, ctx) end
		if shield then
			local ok, cp, inst = hb.cast_tgt(fe, shield, ctx)
			if ok then hb.oracle_edict = {owner = hero, unit = shield, t = t} end
			return ok, cp, inst
		end
	end
	if #units == 0 then return false end
	pend = hb.oracle_edict
	local rod = hb.find_ab(hero, {"oracle_rain_of_destiny_dc", "oracle_rain_of_destiny"}, allow_fn)
	if rod and hb.ready_ok(hero, rod, ctx)
		and not (pend and heal and (NPC.GetMana(hero) or 0) < (Ability.GetManaCost(rod) or 0) + (Ability.GetManaCost(pf) or 0)) then
		local rng = hb.ab_range(hero, rod, 650)
		local radius = hb.kvr(rod, 450, {"radius"})
		local reach = math.max(0, radius - 75)
		local rows = hb.trows(hero, ctx)
		local bx, by, bs
		for _, a in ipairs(rows) do
			if a.hp < 0.55 and a.d <= rng + reach then
				local f = math.min(1, rng / math.max(1, a.d))
				local px, py = hx + (a.x - hx) * f, hy + (a.y - hy) * f
				local score = 1 - a.hp
				for _, b in ipairs(rows) do
					if b.hp < 0.88 and dist(px, py, b.x, b.y) <= reach then score = score + 1 - b.hp + (b.drop > 0 and 0.25 or 0) end
				end
				if not bs or score > bs then bs, bx, by = score, px, py end
			end
		end
		if bx then return hb.cast_pos(rod, bx, by, ctx) end
		local x, y, sc, hits = fight.best_circle(hx, hy, units, radius, rng, 0.2, ctx.focus)
		if x and (hits >= 2 or sc >= 2.2) then
			return hb.cast_pos(rod, x, y, ctx)
		end
	end
	local fend = hb.find_ab(hero, {"oracle_fortunes_end_dc", "oracle_fortunes_end"}, allow_fn)
	if fend and not pend and hb.ready_ok(hero, fend, ctx) and hb.chanok(ctx, 250) and hb.can_channel(ctx) then
		local rng = hb.ab_range(hero, fend, 850)
		local radius = hb.kvr(fend, 400, {"radius"})
		local u = fight.kite_unit(ctx, fend, hx, hy, rng, radius)
		if u and (hb.future_hits(units, u.x, u.y, radius, 0.35) >= (hb.rlc(hero, "wheel_of_fortune") and 2 or 3) or hb.eliteu(u)) then
			return hb.cast_tgt(fend, u.npc, ctx)
		end
	end
	if heal and not pend then
		local rng = hb.ab_range(hero, pf, 850)
		local damage = special(pf, {"damage"})
		local eta = fight.cast_delay(pf, 0.1)
		local fid = ctx.focus and ctx.focus.npc
		local pick, top
		for _, u in ipairs(units) do
			if u.npc and not u.immune and not u.attack_only and u.visible ~= false and (u.hp or 0) > 0 and u.hp <= damage * 0.65 then
				local d = dist(hx, hy, u.x, u.y)
				local rank = (u.weight or 1) + (u.npc == fid and 0.6 or 0) - d * 0.0002
				if d <= rng and (not top or rank > top) and hb.magic_finish(hero, u, damage, eta) then pick, top = u, rank end
			end
		end
		if pick then return hb.cast_tgt(pf, pick.npc, ctx) end
	end
	return false
end
function hb.dazzle(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local sg = hb.find_ab(hero, {"dazzle_shallow_grave_dc", "dazzle_shallow_grave"}, allow_fn)
	if sg and hb.ready_ok(hero, sg, ctx) then
		local rng = hb.ab_range(hero, sg, 900)
		local doomed = hb.lethal_ally(hero, rng, ctx, true) or hb.urgent_lethal(hero, ctx, rng, hb.rlc(hero, "gravediggers_cloak"), sg)
		if doomed then return hb.cast_tgt(sg, doomed, ctx) end
		local ally = hb.best_ally(hero, rng, "hurt", units, 0.34)
		local ahp = ally and (Entity.GetHealth(ally) / math.max(1, Entity.GetMaxHealth(ally))) or 1
		if ally and ahp < 0.34 and not hb.protected(ally) then
			return hb.cast_tgt(sg, ally, ctx)
		elseif ctx.hp < 0.32 and not hb.protected(hero) and hb.enemies_in(units, hx, hy, 900) >= 1 then
			return hb.cast_tgt(sg, hero, ctx)
		end
	end
	local orchid = hb.rlc(hero, "hexbloom_orchid")
	local sw = hb.find_ab(hero, {"dazzle_shadow_wave_dc", "dazzle_shadow_wave"}, allow_fn)
	local swr, srad, sbounce, target, rows = 0, 185, 475, nil, {}
	if sw and hb.ready_ok(hero, sw, ctx) then
		swr = hb.ab_range(hero, sw, 800)
		srad = hb.kvr(sw, 185, {"damage_radius"})
		sbounce = hb.kvr(sw, 475, {"bounce_radius"})
		local amount = special(sw, {"damage"})
		if amount <= 0 then amount = 100 end
		local charm = hb.rlc(hero, "dezun_charm")
		rows = hb.trows(hero, ctx)
		local rank
		for _, a in ipairs(rows) do
			if a.d <= swr + 40 then
				local urgent = a.hp < 0.49 or hb.protected(a.unit) or (a.hp < 0.70 and a.drop > 0.075)
				local hurt = a.missing >= amount * 0.78 and a.hp < 0.87
				local shield = charm and a.near > 0 and (a.drop > 0 or a.near >= 2)
				if urgent or hurt or shield then
					local sc = 1 - a.hp + math.min(0.20, a.drop) + (urgent and 2 or 0) + (shield and 0.25 or 0)
						+ math.min(3, a.near) * 0.03 + (a.unit ~= hero and 0.15 or 0)
					for _, b in ipairs(rows) do
						if a ~= b and b.missing >= amount * 0.6 and dist(a.x, a.y, b.x, b.y) <= sbounce then sc = sc + 0.12 end
					end
					if not rank or sc > rank then target, rank = a, sc end
				end
			end
		end
		if target and rank >= 2 then return hb.cast_tgt(sw, target.unit, ctx) end
	else
		sw = nil
	end
	local pt = hb.find_ab(hero, {"dazzle_poison_touch", "dazzle_poison_touch_dc"}, allow_fn)
	if pt and hb.ready_ok(hero, pt, ctx) and not (target and target.hp < 0.65) then
		local u = fight.kite_unit(ctx, pt, hx, hy, hb.ab_range(hero, pt, 700), orchid and 400 or 280)
		if u then return hb.cast_tgt(pt, u.npc, ctx) end
	end
	if sw then
		local first, rank
		if NPC.HasScepter(hero) then
			for _, u in ipairs(units) do
				if u.npc and not u.immune and not u.attack_only and u.visible ~= false and dist(hx, hy, u.x, u.y) <= swr
					and (not target or target.unit == hero or dist(target.x, target.y, u.x, u.y) <= srad - 20) then
					local n = hb.fhits(units, u.x, u.y, sbounce, 0.3)
					local poison = orchid and (hb.has_mod(u.npc, "modifier_dazzle_poison_touch") or hb.has_mod(u.npc, "modifier_dazzle_poison_touch_debuff"))
					local sc = math.min(n, 6) + (hb.eliteu(u) and 3 or 0) + (poison and 2 or 0)
					if (sc >= 2 or target) and (not rank or sc > rank) then first, rank = u.npc, sc end
				end
			end
		end
		if first or target then return hb.cast_tgt(sw, first or target.unit, ctx) end
		for _, a in ipairs(rows) do
			if a.d <= swr then
				local n, sc = hb.fhits(units, a.x, a.y, srad, 0.3)
				if (n >= 2 or sc >= 2.2) and (not rank or sc > rank) then first, rank = a.unit, sc end
			end
		end
		if first then return hb.cast_tgt(sw, first, ctx) end
	end
	local np = hb.find_ab(hero, {"dazzle_nothl_projection_dc"}, allow_fn)
	if np and hb.ready_ok(hero, np, ctx) and hb.chanok(ctx, 260) and hb.can_channel(ctx)
		and (precious_ok(ctx) or (hb.rlc(hero, "nothl_sigil") and (#units >= 2 or ctx.big))) then
		local u = fight.best_unit(hx, hy, units, 1050, 320, ctx.focus, true)
		if u then
			local d = math.max(1, dist(hx, hy, u.x, u.y))
			local r = math.min(hb.ab_range(hero, np, 450) - 15, math.max(90, d - 340)) / d
			return hb.cast_pos(np, hx + (u.x - hx) * r, hy + (u.y - hy) * r, ctx)
		end
	end
	return false
end
function hb.kotl_chakra_idle(hero, ctx, allow_fn)
	local ch = hb.find_ab(hero, {"keeper_of_the_light_chakra_magic"}, allow_fn)
	if not (ch and hb.ready_ok(hero, ch, ctx)) then return false end
	local a = hb.mana_pick(hero, hb.ab_range(hero, ch, 900), 0.53, 0.53, special(ch, {"mana_restore"}))
	if a then return hb.cast_tgt(ch, a, ctx) end
	return false
end

function hb.kotl_chakra(hero, ctx, allow_fn)
	local ch = hb.find_ab(hero, {"keeper_of_the_light_chakra_magic", "keeper_of_the_light_chakra_magic_dc"}, allow_fn)
	if not ch or not hb.ready_ok(hero, ch, ctx) then return false end
	if not has(hb.ab_beh(ch), B_UNIT) then
		if fight.cast_spell(ch, ctx) then return true, 0.25, false end
		return false
	end
	local range = hb.ab_range(hero, ch, 900)
	local amount = special(ch, {"mana_restore"})
	if amount <= 0 then amount = 125 end
	local reduction = special(ch, {"cooldown_reduction"})
	if reduction <= 0 then reduction = 2.5 end
	local beads = hb.rlc(hero, "prayer_beads")
	local best, rank, targets = nil, nil, 0
	for _, a in ipairs(hb.trows(hero, ctx)) do
		local u = a.unit
		local mana, cap = NPC.GetMana(u) or 0, NPC.GetMaxMana(u) or 0
		if a.d <= range + 40 and cap > 0 then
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
function hb.kotl(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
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
			local x, y, sc, hits = fight.best_circle(hx, hy, units, hb.kvr(rb, 300, {"radius"}), rng, 0.2, ctx.focus)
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
	local bl = hb.find_ab(hero, {"keeper_of_the_light_blinding_light"}, allow_fn)
	if bl and hb.ready_ok(hero, bl, ctx) then
		local rng = hb.ab_range(hero, bl, 600)
		local brad = hb.kvr(bl, 550, {"radius"})
		if hb.rlc(hero, "sanctified_shroud") then
			local pick, top
			for _, a in ipairs(hb.trows(hero, ctx)) do
				if a.d <= rng and a.hp < 0.65 then
					local s = 1 - a.hp + (a.hp < 0.25 and 1.5 or 0) + math.min(a.near, 3) * 0.045
					if not top or s > top then pick, top = a, s end
				end
			end
			if pick and hb.fhits(units, pick.x, pick.y, brad, 0.2) >= 1 then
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
			local x, y, sc, hits = fight.best_line(hx, hy, units, hb.kvr(ill, 375, {"radius"}), 1550, 900, 0.65, ctx.focus)
			if x and (hits >= 2 or sc >= 2.0 or (is_sf and ctx.focus and hb.eliteu(ctx.focus) and hb.rlc(hero, "celestial_saddle"))) then
				return hb.cast_pos(ill, x, y, ctx)
			end
		end
	end
	return false
end
function hb.cm(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local t = GameRules.GetGameTime()
	local cane = hb.find_ab(hero, {"dark_carnival_chilling_cane"}, allow_fn)
	if cane and (Ability.GetLevel(cane) or 0) > 0 and not Ability.IsHidden(cane) and (t - hb.last_cane_t) >= 0.8 then
		local is_on = Ability.GetToggleState(cane)
		if not is_on and ctx.mana >= 0.30 then
			Ability.Toggle(cane, false, ctx.push == true, true, ctx.tag)
			hb.last_cane_t = t
		elseif is_on and ctx.mana < 0.14 then
			Ability.Toggle(cane, false, ctx.push == true, true, ctx.tag)
			hb.last_cane_t = t
		end
	end
	local ok_m, cp_m, in_m = hb.cm_mana(hero, ctx, allow_fn)
	if ok_m then return ok_m, cp_m, in_m end
	local fb = hb.find_ab(hero, {"crystal_maiden_frostbite_dc", "crystal_maiden_frostbite"}, allow_fn)
	if fb and hb.ready_ok(hero, fb, ctx) then
		local rng = hb.ab_range(hero, fb, 600)
		local igloo = hb.has_mod(hero, "modifier_item_dark_carnival_relic_miniature_igloo")
		if igloo and ctx.hp < 0.48 then
			return hb.cast_tgt(fb, hero, ctx)
		end
		local u = fight.kite_unit(ctx, fb, hx, hy, rng, 0)
		if u and (u.big or u.hero or ctx.mana >= 0.25) then
			return hb.cast_tgt(fb, u.npc, ctx)
		end
	end
	local nova = hb.find_ab(hero, {"crystal_maiden_crystal_nova"}, allow_fn)
	if nova and hb.ready_ok(hero, nova, ctx) and hb.has_mod(hero, "modifier_item_dark_carnival_relic_frosty_locket") then
		hb.observe_team(hero)
		local nr = hb.ab_range(hero, nova, 700)
		local la = hb.aid_target(hero, ctx, math.max(nr, 1050), 0.68)
		if la then
			local lx, ly = origin(la)
			local ld = dist(hx, hy, lx, ly)
			if ld > nr then lx, ly = hx + (lx - hx) * nr / ld, hy + (ly - hy) * nr / ld end
			return hb.cast_pos(nova, lx, ly, ctx)
		end
	end
	if nova and hb.ready_ok(hero, nova, ctx) then
		local rng = hb.ab_range(hero, nova, 700)
		local rad = hb.radius(nova, 425)
		local x, y, sc, hits = fight.best_circle(hx, hy, units, rad, rng, 0.3, ctx.focus)
		local f = ctx.focus
		local kill = x and f and not f.immune and dist(x, y, f.x + (f.vx or 0) * 0.3, f.y + (f.vy or 0) * 0.3) <= rad - 30
			and hb.magic_finish(hero, f, special(nova, {"nova_damage", "damage"}), 0.3)
		if x and hits >= 1 and (hits >= 2 or sc >= 2.2 or ctx.mana >= 0.35 or kill) then
			return hb.cast_pos(nova, x, y, ctx)
		end
	end
	local ff = hb.find_ab(hero, {"crystal_maiden_freezing_field_dc", "crystal_maiden_freezing_field"}, allow_fn)
	if ff and hb.ready_ok(hero, ff, ctx) and precious_ok(ctx) then
		local beh = hb.ab_beh(ff)
		local safe = ctx.hp >= 0.50 or NPC.HasState(hero, MAGIC_IMMUNE)
			or hb.has_mod(hero, "modifier_item_glimmer_cape_fade") or hb.has_mod(hero, "modifier_item_crimson_guard_extra")
		if safe and not ctx.kiting then
			if has(beh, B_POINT) then
				local rng = hb.ab_range(hero, ff, 900)
				local x, y, sc, hits = fight.best_circle(hx, hy, units, 650, rng, 0.2, ctx.focus)
				if x and (hits >= 4 or sc >= 3.5) then
					hb.arctic_ff_t = t
					return hb.cast_pos(ff, x, y, ctx)
				end
			else
				local n_ff, sc_ff = hb.enemies_in(units, hx, hy, 720)
				if n_ff >= 4 or sc_ff >= 3.5 then
					return hb.cast_nt(ff, ctx)
				end
			end
		end
	end
	return false
end
function hb.ds_carriers(hero, range, fn)
	local hx, hy = origin(hero)
	fn(hero, hx, hy)
	if fight.brawl then return end
	for _, a in ipairs(fight.heroes()) do
		if a ~= hero and hb.allyok(hero, a) then
			local x, y = origin(a)
			if dist(hx, hy, x, y) <= range then fn(a, x, y) end
		end
	end
end
function hb.ds_buffed(a, name)
	return hb.has_mod(a, name) or hb.has_mod(a, name .. "_dc")
end
function hb.ds_surge(hero, ctx, ab)
	local belt = hb.rlc(hero, "damathryx_belt")
	local best, rank, urgent
	hb.ds_carriers(hero, hb.ab_range(hero, ab, 600), function(a, x, y)
		if hb.ds_buffed(a, "modifier_dark_seer_surge") or NPC.IsStunned(a) or NPC.HasState(a, rd.ROOTED) then return end
		local hp = Entity.GetHealth(a) / math.max(1, Entity.GetMaxHealth(a))
		local n = hb.fhits(ctx.units, x, y, 460, 0.2)
		local running = NPC.IsRunning(a)
		local escape = a == hero and (ctx.kiting or ctx.dodge_only)
		local danger = n > 0 or escape
		local rescue = hp < 0.42 and (danger or running)
		if not rescue and not (danger and (hp < 0.64 or (escape and (n > 0 or running))))
			and not (belt and hp < 0.88 and running) then return end
		local score = (rescue and 3 or 0) + 1 - hp + math.min(n, 4) * 0.07 + (escape and 0.1 or 0)
		if not rank or score > rank then best, rank, urgent = a, score, rescue end
	end)
	return best, urgent
end
function hb.ds_shell(hero, ctx, shell, precast)
	local radius = hb.kvr(shell, 275, {"radius", "aoe_radius", "damage_radius"})
	local delay = fight.cast_delay(shell, 0) + 0.15
	local best, rank
	hb.ds_carriers(hero, hb.ab_range(hero, shell, 700), function(a, x, y)
		if hb.ds_buffed(a, "modifier_dark_seer_ion_shell") then return end
		local now_n = hb.fhits(ctx.units, x, y, radius + 24, 0)
		local n, weight = hb.fhits(ctx.units, x, y, radius + 24, delay)
		if n == 0 and now_n == 0 then
			if not precast or a ~= hero or hb.fhits(ctx.units, x, y, radius + 235, delay + 0.35) == 0 then return end
		end
		local score = n + 0.45 * now_n + 0.2 * weight + (NPC.IsRanged(a) and 0 or 0.2)
		if a == hero and (now_n > 0 or n > 0) then
			if ctx.hp <= 0.6 and hb.has_mod(hero, "modifier_item_bloodstone_active") then score = score + 4 end
			if ctx.kiting and math.max(now_n, n) >= 2 then score = score + 2 end
		elseif Entity.GetHealth(a) < 0.20 * Entity.GetMaxHealth(a) then
			score = score * 0.4
		end
		if not rank or score > rank then best, rank = a, score end
	end)
	return best
end
function hb.ds_wall(hero, ctx, wall, x, y, combo)
	local hx, hy = origin(hero)
	local angle = math.atan(y - hy, x - hx) + math.pi * 0.5
	local best, dir, hits = -1, angle, 0
	local delay = fight.cast_delay(wall, 0.3)
	local length = special(wall, {"wall_length", "length"})
	local half = length >= 500 and length / 2 or 450
	for i = 0, 11 do
		local a = angle + i * math.pi / 12
		local dx, dy = math.cos(a), math.sin(a)
		local score, n = 0, 0
		for _, u in ipairs(ctx.units) do
			if u.visible ~= false and not u.attack_only then
				local rx, ry = u.x + (u.vx or 0) * delay - x, u.y + (u.vy or 0) * delay - y
				local offset = math.abs(rx * dy - ry * dx)
				if math.abs(rx * dx + ry * dy) <= half and offset <= 85 + (u.hull or 0) then
					score, n = score + (u.weight or 1) + 1 - offset * 0.003, n + 1
				end
			end
		end
		if score > best then best, dir, hits = score, a, n end
	end
	if hits == 0 or (not combo and hits < 2 and best < 3.5) then return false end
	local ok, cp, inst = hb.cast_vec(wall, x, y, x + math.cos(dir) * 450, y + math.sin(dir) * 450, ctx)
	if ok then hb.vac_x, hb.vac_y, hb.vac_t = nil, nil, -99 end
	return ok, cp, inst
end
function hb.ds_chase(hero, ctx, surge, vac, wall, wall_ready, sync, press, near, mirror, important)
	if not press or not surge or ctx.kiting or not hb.ready_ok(hero, surge, ctx)
		or hb.ds_buffed(hero, "modifier_dark_seer_surge") or NPC.HasState(hero, rd.ROOTED) or NPC.IsStunned(hero) then return false end
	local reserve = vac and (Ability.GetManaCost(vac) or 0) or 0
	if wall and (wall_ready or sync) then reserve = reserve + (Ability.GetManaCost(wall) or 0) end
	if (NPC.GetMana(hero) or 0) - (Ability.GetManaCost(surge) or 0) < reserve then return false end
	local hx, hy = origin(hero)
	if near > hb.fhits(ctx.units, hx, hy, 245, 0.15) or (mirror and (near >= 2 or important)) then
		return hb.cast_tgt(surge, hero, ctx)
	end
	return false
end
function hb.dark_seer(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units, t = ctx.units, GameRules.GetGameTime()
	local mirror = hb.rlc(hero, "pocket_mirror")
	local active = (mirror or hb.rlc(hero, "proximity_mine") or hb.rlc(hero, "wisp_spirits")) and not fight.brawl
	local near = active and hb.fhits(units, hx, hy, 850, 0.2) or 0
	local press = near > 0 and ctx.hp >= 0.55 and (ctx.mana or 0) >= 0.30 and not ctx.kiting
	local surge = hb.find_ab(hero, {"dark_seer_surge_dc", "dark_seer_surge"}, allow_fn)
	local target, urgent
	if surge and hb.ready_ok(hero, surge, ctx) then
		target, urgent = hb.ds_surge(hero, ctx, surge)
		if target and (urgent or ctx.dodge_only) then return hb.cast_tgt(surge, target, ctx) end
	end
	if ctx.dodge_only then return false end
	local wall = hb.find_ab(hero, {"dark_seer_wall_of_replica_dc", "dark_seer_wall_of_replica"}, allow_fn)
	local wall_ready = wall and hb.ready_ok(hero, wall, ctx)
	local wr = wall and hb.ab_range(hero, wall, 1000) or 0
	local wall_cd = wall and not wall_ready and (Ability.GetCooldown(wall) or 0) or 0
	local sync = wall_cd > 0 and wall_cd <= 4 and (Ability.GetLevel(wall) or 0) > 0 and precious_ok(ctx)
		and ctx.hp >= 0.68 and not ctx.kiting and hb.fhits(units, hx, hy, 350, 0.2) < 3
	if wall_ready and hb.vac_x and t >= hb.vac_t and t - hb.vac_t <= 1.2 and dist(hx, hy, hb.vac_x, hb.vac_y) <= wr then
		local pulled, score = hb.fhits(units, hb.vac_x, hb.vac_y, 330, 0.15)
		if (pulled >= 3 or score >= 3.5) and precious_ok(ctx) then
			local ok, cp, inst = hb.ds_wall(hero, ctx, wall, hb.vac_x, hb.vac_y, true)
			if ok then return ok, cp, inst end
		end
	end
	local vac = hb.find_ab(hero, {"dark_seer_vacuum_dc", "dark_seer_vacuum"}, allow_fn)
	local important = false
	if active then
		for _, u in ipairs(units) do
			if hb.eliteu(u) and not (u.immune or u.attack_only) and dist(hx, hy, u.x, u.y) <= 850 then important = true; break end
		end
	end
	local can_combo = wall_ready and (precious_ok(ctx) or (mirror and important))
	if vac and hb.ready_ok(hero, vac, ctx) then
		local rng = hb.ab_range(hero, vac, 550)
		local rad = hb.kvr(vac, 450, {"radius"})
		local delay = fight.cast_delay(vac, 0) + 0.06
		local budget = (NPC.GetMana(hero) or 0) - (Ability.GetManaCost(vac) or 0)
		local pair = can_combo and budget >= (Ability.GetManaCost(wall) or 0)
		local x, y, sc, hits = fight.best_circle(hx, hy, units, rad, pair and math.min(wr, rng) or rng, delay, ctx.focus)
		local hold = sync and x and hits <= 3 and hb.fhits(units, x, y, rad, math.min(1.2, wall_cd + delay)) >= hits
			and dist(hx, hy, x, y) <= wr and budget >= (Ability.GetManaCost(wall) or 0)
		if x and not hold and (hits >= 3 or (hits >= 2 and sc >= 2.8) or sc >= 3.5 or (press and (hits >= 2 or (important and sc >= 2.9))))
			and (not can_combo or pair or ctx.hp < 0.4) then
			return hb.place("vac", vac, x, y, ctx)
		end
	end
	if can_combo then
		local x, y, sc, hits = fight.best_circle(hx, hy, units, 320, wr, fight.cast_delay(wall, 0.3), ctx.focus)
		if x and (hits >= 4 or sc >= 3.5 or (mirror and important and sc >= 2.85)) then
			local ok, cp, inst = hb.ds_wall(hero, ctx, wall, x, y, false)
			if ok then return ok, cp, inst end
		end
	end
	if target then return hb.cast_tgt(surge, target, ctx) end
	local shell = hb.find_ab(hero, {"dark_seer_ion_shell_dc", "dark_seer_ion_shell"}, allow_fn)
	if shell and hb.ready_ok(hero, shell, ctx) then
		local beh = hb.ab_beh(shell)
		if has(beh, B_POINT) and (hb.rlc(hero, "ishkafels_kaleidoscope") or not has(beh, B_UNIT)) then
			local x, y, sc, hits = fight.best_circle(hx, hy, units, hb.kvr(shell, 260, {"radius"}), hb.ab_range(hero, shell, 700), 0.25, ctx.focus)
			if x and (hits >= 2 or sc >= 2.0) then return hb.cast_pos(shell, x, y, ctx) end
		end
		if has(beh, B_UNIT) then
			local a = hb.ds_shell(hero, ctx, shell, press)
			if a then return hb.cast_tgt(shell, a, ctx) end
		end
		if not has(beh, B_UNIT) and not has(beh, B_POINT) and fight.cast_spell(shell, ctx) then return true, 0.2, false end
	end
	return hb.ds_chase(hero, ctx, surge, vac, wall, wall_ready, sync, press, near, mirror, important)
end
hb.DISPATCH.oracle              = hb.oracle
hb.DISPATCH.dazzle              = hb.dazzle
hb.DISPATCH.keeper_of_the_light = hb.kotl
hb.DISPATCH.crystal_maiden      = hb.cm
hb.DISPATCH.dark_seer           = hb.dark_seer
function hb.vn_striker(hero, ctx, rng, locket)
	local hx, hy = origin(hero)
	local best, rank
	local function consider(a)
		if not hb.allyok(hero, a) or NPC.IsStunned(a) or NPC.HasState(a, HEXED) or NPC.HasState(a, rd.DISARMED)
			or hb.has_mod(a, "modifier_venomancer_snakekiss") or hb.has_mod(a, "modifier_venomancer_snakekiss_buff") then return end
		local x, y = origin(a)
		if dist(hx, hy, x, y) > rng then return end
		local reach = (NPC.GetAttackRange(a) or 150) + (NPC.GetAttackRangeBonus(a) or 0)
		local attacking = NPC.IsAttacking(a)
		local value = 0
		for _, u in ipairs(ctx.units) do
			local r = reach + (u.hull or 24) + 35
			if not u.attack_only and (u.hp or 1) > 0 and u.visible ~= false and dist(x, y, u.x, u.y) <= r then
				local stays = dist(x, y, u.x + (u.vx or 0) * 0.45, u.y + (u.vy or 0) * 0.45) <= r
				if attacking or stays then
					local quality = (u.big or u.hero) and 1.35 or 1
					if not stays then quality = quality * 0.55 end
					if (u.hits_to_kill or 2) <= 1 then quality = quality * 0.45 end
					value = math.max(value, quality)
				end
			end
		end
		if value == 0 or (not attacking and not locket and not ctx.big and #ctx.units < 2) then return end
		local output = attack_damage(a) * (NPC.GetAttacksPerSecond(a, false) or 0)
		if output <= 0 then return end
		local score = output * value * (attacking and 1.35 or 1) * (a == hero and 0.72 or 1)
		if not rank or score > rank then best, rank = a, score end
	end
	if not fight.brawl then
		for _, a in ipairs(fight.heroes()) do if a ~= hero then consider(a) end end
	end
	if not best and (ctx.big or locket) then consider(hero) end
	return best
end
function hb.vn_ward(hero, ctx, ward, rng, t)
	local hx, hy = origin(hero)
	local z = Entity.GetAbsOrigin(hero).z
	local radius = special(ward, {"ward_attack_range", "attack_range"})
	if radius < 200 or radius > 1600 then radius = 650 end
	local range = math.max(0, rng - 32)
	local best, bx, by
	local function test(x, y, nest)
		local dx, dy = x - hx, y - hy
		local d = math.sqrt(dx * dx + dy * dy)
		if d > range then
			if nest then return end
			x, y = hx + dx * range / d, hy + dy * range / d
		end
		local score, n = 0, 0
		for _, u in ipairs(ctx.units) do
			local near = dist(x, y, u.x + (u.vx or 0) * 0.35, u.y + (u.vy or 0) * 0.35)
			local later = dist(x, y, u.x + (u.vx or 0) * 1.0, u.y + (u.vy or 0) * 1.0)
			if near <= radius - 15 then
				n = n + 1
				local weight = (u.big and 6 or u.hero and 3 or 1) + (u == ctx.focus and 0.5 or 0)
				score = score + weight * (later <= radius - 25 and 1.5 or 0.65) - math.max(0, 200 - near) * 0.004
			end
		end
		if n == 0 then return end
		if nest then
			score = score * 1.6
		elseif hb.ward_x and t >= hb.ward_t and t - hb.ward_t < 14 then
			score = score - math.max(0, 260 - dist(x, y, hb.ward_x, hb.ward_y)) * 0.006
		end
		if best and score <= best then return end
		if GridNav and GridNav.IsTraversable and not GridNav.IsTraversable(Vector(x, y, z)) then return end
		best, bx, by = score, x, y
	end
	if hb.rlc(hero, "nesting_urn") then
		local checked = 0
		for _, npc in ipairs(fight.world()) do
			if Entity.IsAlive(npc) and not Entity.IsDormant(npc) and Entity.GetOwner(npc) == hero
				and (NPC.GetUnitName(npc) or ""):find("plague_ward", 1, true) then
				local x, y = origin(npc)
				test(x, y, true)
				checked = checked + 1
				if checked >= 8 then break end
			end
		end
	end
	local u = ctx.focus or fight.nearest(hx, hy, ctx.units)
	if not u then return end
	local x, y = u.x + (u.vx or 0) * 0.6, u.y + (u.vy or 0) * 0.6
	local d = math.max(1, dist(hx, hy, x, y))
	local nx, ny = (x - hx) / d, (y - hy) / d
	local gap = math.min(350, radius * 0.55)
	test(x - nx * gap, y - ny * gap)
	test(x - ny * gap, y + nx * gap)
	test(x + ny * gap, y - nx * gap)
	test(x + nx * gap, y + ny * gap)
	local ax, ay, n = 0, 0, 0
	for _, v in ipairs(ctx.units) do
		if dist(hx, hy, v.x, v.y) <= range + radius then
			ax, ay, n = ax + v.x + (v.vx or 0) * 0.55, ay + v.y + (v.vy or 0) * 0.55, n + 1
		end
	end
	if n > 1 then
		ax, ay = ax / n, ay / n
		test(ax, ay)
		test(ax - ny * 200, ay + nx * 200)
		test(ax + ny * 200, ay - nx * 200)
	end
	test(hx, hy)
	return bx, by
end
function hb.vn_plague(hero, ctx, ult, units)
	local hx, hy = origin(hero)
	local rng = hb.ab_range(hero, ult, 850)
	local radius = special(ult, {"spread_radius", "contagion_radius"})
	if radius < 150 or radius > 1200 then radius = 450 end
	local best, score
	for _, u in ipairs(units) do
		local boss = u.big or u.hero
		local elite = boss or hb.eliteu(u)
		if dist(hx, hy, u.x, u.y) <= rng and not hb.has_mod(u.npc, "modifier_venomancer_noxious_plague_primary") then
			local n = hb.future_hits(units, u.x + (u.vx or 0) * 0.45, u.y + (u.vy or 0) * 0.45, radius, 0.45)
			if boss or (elite and n >= 3) or n >= 4 then
				local s = (boss and 40 or elite and 8 or 0) + math.min(n, 20) + (u == ctx.focus and 1 or 0)
				if not score or s > score then best, score = u, s end
			end
		end
	end
	return best
end
function hb.venomancer(hero, ctx, allow_fn)
	if not Engine.IsInGame() or Engine.GetLevelNameShort() ~= "camp" then return false end
	if not (hero and Entities.Contains(hero) and Entity.IsAlive(hero)) or ctx.hero ~= hero then return false end
	local hx, hy = origin(hero)
	local t = GameRules.GetGameTime()
	local function skill(name)
		local ab = hb.find_ab(hero, {name, name .. "_dc"}, allow_fn)
		if ab and hb.valid_ab(ab) and hb.ready_ok(hero, ab, ctx) then return ab end
	end
	local kiss = skill("venomancer_snakekiss")
	if kiss then
		local rng = hb.ab_range(hero, kiss, 600)
		local target, hp, cleanse = hb.aid(hero, ctx, rng, 0.80, special(kiss, {"strong_dispel"}) > 0)
		if not cleanse and (not hp or hp >= 0.60) then
			if ctx.dodge_only then return false end
			local ally = hb.vn_striker(hero, ctx, rng, hb.rlc(hero, "serpent_locket"))
			if ally then target = ally end
		end
		if target then return hb.cast_tgt(kiss, target, ctx) end
	end
	if ctx.dodge_only then return false end
	local units = {}
	for _, u in ipairs(ctx.units) do
		if u.npc and not u.immune and u.visible ~= false and not u.attack_only and not u.prio_destroy
			and Entities.Contains(u.npc) and Entity.IsAlive(u.npc) and not Entity.IsDormant(u.npc) then
			units[#units + 1] = u
		end
	end
	local ult = skill("venomancer_noxious_plague")
	if ult and precious_ok(ctx) then
		local u = hb.vn_plague(hero, ctx, ult, units)
		if u then return hb.cast_tgt(ult, u.npc, ctx) end
	end
	local gale = skill("venomancer_venomous_gale")
	if gale then
		local rng = hb.ab_range(hero, gale, 850)
		local speed = special(gale, {"projectile_speed", "speed"})
		local radius = special(gale, {"strike_radius", "projectile_radius"})
		local x, y, _, hits = fight.best_line(hx, hy, units, radius > 0 and 2 * radius or 250, rng, speed > 0 and speed or 1200,
			fight.cast_delay(gale, 0.1), ctx.focus)
		local f = ctx.focus
		local elite = f and not f.immune and hb.eliteu(f) and dist(hx, hy, f.x, f.y) <= rng
		if x and (hits >= 2 or (hits == 1 and elite)) then
			return hb.cast_pos(gale, x, y, ctx)
		end
	end
	local ward = skill("venomancer_plague_ward")
	if ward and ctx.mana >= 0.15 and #units > 0 then
		local x, y = hb.vn_ward(hero, ctx, ward, hb.ab_range(hero, ward, 850), t)
		if x then
			return hb.place("ward", ward, x, y, ctx)
		end
	end
	return false
end
function hb.gyro_valid(u)
	return u.npc ~= nil and u.visible ~= false and not u.attack_only and not u.immune and (u.hp or 1) > 0
end
function hb.gyro_calldown_dir(hx, hy, sx, sy, units, focus)
	local best_dx, best_dy, best_sc = nil, nil, -1
	local function eval_dir(ux, uy)
		local sc = 0
		for i = 1, #units do
			local u = units[i]
			local rx, ry = u.x + (u.vx or 0) * 1.4 - sx, u.y + (u.vy or 0) * 1.4 - sy
			local along = rx * ux + ry * uy
			if along >= -180 and along <= 1050 and math.abs(rx * uy - ry * ux) <= 340 then
				local w = (u.weight or 1) * (u.big and 2.2 or 1.0)
				if focus and u.npc == focus.npc then w = w * 1.4 end
				if along >= 100 and along <= 850 then w = w * 1.2 end
				sc = sc + w
			end
		end
		if sc > best_sc then best_sc, best_dx, best_dy = sc, ux, uy end
	end
	if focus then
		local vx, vy = focus.vx or 0, focus.vy or 0
		local sp = math.sqrt(vx * vx + vy * vy)
		if sp >= 40 then eval_dir(vx / sp, vy / sp) end
	end
	for i = 1, #units do
		local rx, ry = units[i].x - sx, units[i].y - sy
		local rl = math.sqrt(rx * rx + ry * ry)
		if rl >= 90 and rl <= 1150 then eval_dir(rx / rl, ry / rl) end
	end
	for k = 0, 7 do
		eval_dir(math.cos(k * 0.785398), math.sin(k * 0.785398))
	end
	if not best_dx then
		local dx, dy = sx - hx, sy - hy
		local dl = math.max(1, math.sqrt(dx * dx + dy * dy))
		best_dx, best_dy = dx / dl, dy / dl
	end
	return sx + best_dx * 650, sy + best_dy * 650
end
function hb.gyro_cast_cd(cd, sx, sy, ex, ey, ctx)
	if has(hb.ab_beh(cd), B_VECTOR) then return hb.cast_vec(cd, sx, sy, ex, ey, ctx) end
	return hb.cast_pos(cd, sx, sy, ctx)
end
function hb.gyro_flak_ready(hero, ctx, allow, hx, hy)
	local trapped = hb.h1_trapped(ctx, hx, hy)
	if ctx.kiting and not trapped then return nil end
	local ab = hb.find_ab(hero, {"gyrocopter_flak_cannon_dc", "gyrocopter_flak_cannon"}, allow)
	if not ab or not hb.ready_ok(hero, ab, ctx) or hb.has_mod(hero, "modifier_gyrocopter_flak_cannon")
		or hb.has_mod(hero, "modifier_gyrocopter_flak_cannon_dc") then return nil end
	local dis = Enum.ModifierState.MODIFIER_STATE_DISARMED
	if dis and NPC.HasState(hero, dis) then return nil end
	local t = GameRules.GetGameTime()
	local last = hb.gyro_flak
	if last and last.ab == ab and t >= last.t and t - last.t < 2.5 then return nil end
	local reach = math.max(1, (NPC.GetAttackRange(hero) or 365) + (NPC.GetAttackRangeBonus(hero) or 0) - 8)
	local radius = hb.kv(ab, "radius", 1050)
	local damage = math.max(1, attack_damage(hero))
	local n, durable, in_range, front, boss = 0, 0, false, false, false
	for _, u in ipairs(ctx.units) do
		local dx, dy = u.x - hx, u.y - hy
		local d2 = dx * dx + dy * dy
		if d2 <= radius * radius and u.visible ~= false and (u.hp or 1) > 0 then
			local major = hb.h1_major(u)
			n = n + 1
			if (u.hp or 1) > damage or major then durable = durable + 1 end
			if u.big then boss = true end
			if d2 <= reach * reach and (dx + (u.vx or 0) * 0.28) ^ 2 + (dy + (u.vy or 0) * 0.28) ^ 2 <= (reach + 8) ^ 2 then
				in_range = true
				if major and (u.hp or 0) > damage then front = true end
			end
		end
	end
	if not in_range then return nil end
	local napalm = front and fight.has_relic(hero, "napalm_array")
	if boss and not trapped then
		if not ((n >= 3 and durable >= 2) or (napalm and (n >= 2 or ctx.mana >= 0.65))) then return nil end
	elseif not ((n >= 2 and (durable > 0 or n >= 3 or trapped)) or napalm) then
		return nil
	end
	local reserve = 0
	if not trapped and (boss or ctx.big or front) then
		for _, names in ipairs({{"gyrocopter_call_down_dc", "gyrocopter_call_down"}, {"gyrocopter_homing_missile_dc", "gyrocopter_homing_missile"},
			{"gyrocopter_rocket_barrage_dc", "gyrocopter_rocket_barrage"}}) do
			local nx = hb.find_ab(hero, names, allow)
			if nx and (Ability.GetCooldown(nx) or 0) <= 3 then reserve = math.max(reserve, Ability.GetManaCost(nx) or 0) end
		end
	end
	if NPC.GetMana(hero) - (Ability.GetManaCost(ab) or 0) < reserve then return nil end
	return ab
end
function hb.gyro_prime_flak(hero, ab, ctx)
	if ctx.hp < 0.72 and not NPC.HasState(hero, MUTED) then
		local sat = NPC.GetItem(hero, "item_satanic", true)
		if sat and ctx.allow_item and ctx.allow_item(sat) and ready(hero, sat) and not hb.has_mod(hero, "modifier_item_satanic_unholy") then
			Ability.CastNoTarget(sat, false, ctx.push == true, true, ctx.tag)
			mark(sat)
		end
	end
	local ok, cp, inst = hb.cast_nt(ab, ctx)
	if ok then hb.gyro_flak = {ab = ab, t = GameRules.GetGameTime()} end
	return ok, cp, inst
end
function hb.gyro_barrage(hero, ctx, allow, hx, hy, boxed)
	local ab = hb.find_ab(hero, {"gyrocopter_rocket_barrage_dc", "gyrocopter_rocket_barrage"}, allow)
	if not ab or not hb.ready_ok(hero, ab, ctx) or hb.has_mod(hero, "modifier_gyrocopter_rocket_barrage")
		or hb.has_mod(hero, "modifier_gyrocopter_rocket_barrage_dc") then return false end
	local flags = hb.ab_beh(ab)
	local area = hb.kv(ab, "radius", 400)
	local units = {}
	for _, u in ipairs(ctx.units) do
		if hb.gyro_valid(u) then units[#units + 1] = u end
	end
	if #units == 0 then return false end
	if not (has(flags, B_POINT) or has(flags, B_UNIT) or fight.has_relic(hero, "rocket_rig")) then
		local n = hb.h1_future(units, hx, hy, area, 0.3)
		if n < (boxed and 2 or 1) then return false end
		if n == 1 and not hb.h1_trapped(ctx, hx, hy) and not ctx.kiting then
			local worth = false
			local dmg = attack_damage(hero)
			for _, u in ipairs(units) do
				local x, y = u.x - hx + (u.vx or 0) * 0.30, u.y - hy + (u.vy or 0) * 0.30
				if x * x + y * y <= area * area and (hb.h1_major(u) or (u.hp or math.huge) > dmg) then
					worth = true
					break
				end
			end
			if not worth then return false end
		end
		return hb.cast_nt(ab, ctx)
	end
	local rng = hb.ab_range(hero, ab, 650)
	local best, who, tx, ty = 0, nil, nil, nil
	local function consider(x, y, ally)
		if (x - hx) ^ 2 + (y - hy) ^ 2 > rng * rng + 1 then return end
		local n, v = hb.h1_future(units, x, y, area, 0.18)
		local m, w = hb.h1_future(units, x, y, area, 0.92)
		if math.max(n, m) < 2 and (boxed or math.max(v, w) < 2) then return end
		local score = v + w * 1.1 + (ally and 0.1 or 0)
		if score > best then best, who, tx, ty = score, ally, x, y end
	end
	if has(flags, B_UNIT) then
		consider(hx, hy, hero)
		if not boxed then
			local ally = hb.best_ally(hero, rng, "frontline", units)
			if ally then
				local ax, ay = origin(ally)
				consider(ax, ay, ally)
			end
		end
	end
	if has(flags, B_POINT) then
		if boxed then
			consider(hx, hy, nil)
		else
			local x, y = fight.best_circle(hx, hy, units, area, rng, 0.55, ctx.focus)
			if x then consider(x, y, nil) end
		end
	end
	if who then return hb.cast_tgt(ab, who, ctx) end
	if tx then return hb.cast_pos(ab, tx, ty, ctx) end
	return false
end
function hb.gyro_missile(hero, ctx, allow, hx, hy)
	local ab = hb.find_ab(hero, {"gyrocopter_homing_missile_dc", "gyrocopter_homing_missile"}, allow)
	if not ab or not hb.ready_ok(hero, ab, ctx) then return false end
	local t = GameRules.GetGameTime()
	local rng = hb.ab_range(hero, ab, 1050)
	local radio = fight.has_relic(hero, "aviators_radio")
	local damage = attack_damage(hero)
	local speed, delay = special(ab, {"speed"}), special(ab, {"pre_flight_time"})
	if speed <= 0 then speed = 500 end
	if delay <= 0 then delay = 0.5 end
	local lock = hb.gyro_mis
	local pick, score, flight = nil, -math.huge, 0
	for _, u in ipairs(ctx.units) do
		local d = dist(hx, hy, u.x, u.y)
		local waiting = lock ~= nil and u.npc == lock.npc and t >= lock.sent and t < lock.until_t
		local major = hb.h1_major(u)
		if d <= rng and not waiting and hb.gyro_valid(u) and (major or (u.hp or math.huge) > damage * 1.15 or (ctx.kiting and d < 400)) then
			local eta = delay + d / speed
			local lead = math.min(eta, 1.15)
			local x, y = u.x + (u.vx or 0) * lead, u.y + (u.vy or 0) * lead
			local n = radio and hb.h1_future(ctx.units, x, y, 400, 0) or 1
			local s = (u.weight or 1) + (major and 4 or 0) + (ctx.focus == u and 0.45 or 0)
				+ math.min(5, n - 1) * 1.5 + math.min(2, (u.hp or 0) / math.max(1, damage) * 0.18) - eta * 0.25
			if s > score and (major or ctx.kiting or (ctx.mana >= 0.25 and (#ctx.units >= 2 or (u.hp or 0) > damage * 3))) then
				pick, score, flight = u, s, eta
			end
		end
	end
	if not pick then return false end
	local ok, cp, inst = hb.cast_tgt(ab, pick.npc, ctx)
	if ok then
		local stun = special(ab, {"stun_duration"})
		hb.gyro_mis = {npc = pick.npc, sent = t, until_t = t + math.min(3.2, flight + math.max(0.35, stun - 0.65))}
	end
	return ok, cp, inst
end
function hb.gyro_strike(hero, ctx, allow, hx, hy, boss)
	local cd = hb.find_ab(hero, {"gyrocopter_call_down_dc", "gyrocopter_call_down"}, allow)
	if not cd or not hb.ready_ok(hero, cd, ctx) or (ctx.wave_left and ctx.wave_left <= 1.5) then return false end
	local wing = fight.has_relic(hero, "wingmans_badge")
	local targets, focus = {}, nil
	local damage = attack_damage(hero)
	for _, u in ipairs(ctx.units) do
		if (u.hp or math.huge) > damage * 0.95 and hb.gyro_valid(u) then
			targets[#targets + 1] = u
			if u == ctx.focus then focus = u end
		end
	end
	if #targets == 0 or not (wing or precious_ok({units = targets})) then return false end
	local rng, area = hb.ab_range(hero, cd, 1000), hb.kv(cd, "radius", 425)
	local first = special(cd, {"strike_delay"})
	local delay = (first > 0 and first or 1) + fight.cast_delay(cd, 0)
	if boss and (boss.hp or 0) > damage * 2 and hb.gyro_valid(boss) then
		local vx, vy = boss.vx or 0, boss.vy or 0
		local px, py = boss.x + vx * delay, boss.y + vy * delay
		local dx, dy = px - hx, py - hy
		local d = math.max(1, math.sqrt(dx * dx + dy * dy))
		local sp = math.sqrt(vx * vx + vy * vy)
		local ux, uy = dx / d, dy / d
		if sp > 60 then ux, uy = vx / sp, vy / sp end
		local sep = special(cd, {"strike_separation"})
		local offset = math.max(0, math.min(area * 0.65, ((sep > 0 and sep or 500) - sp) * 0.5))
		local sx, sy = px - ux * offset, py - uy * offset
		local sd = math.max(1, dist(hx, hy, sx, sy))
		if sd > rng then sx, sy = hx + (sx - hx) * rng / sd, hy + (sy - hy) * rng / sd end
		if (sx - px) ^ 2 + (sy - py) ^ 2 <= (area - 35) ^ 2 then
			return hb.gyro_cast_cd(cd, sx, sy, sx + ux * 650, sy + uy * 650, ctx)
		end
	end
	local sx, sy, sc, hits = fight.best_circle(hx, hy, targets, area, rng, delay, focus)
	if sx and (hits >= 3 or sc >= 3 or (wing and hits >= 2)) then
		local ex, ey = hb.gyro_calldown_dir(hx, hy, sx, sy, targets, focus)
		return hb.gyro_cast_cd(cd, sx, sy, ex, ey, ctx)
	end
	return false
end
function hb.gyro(hero, ctx, allow_fn)
	if ctx.dodge_only or #ctx.units == 0 then return false end
	local hx, hy = origin(hero)
	local allow = allow_fn
	local boss, nearest
	for _, u in ipairs(ctx.units) do
		if u.big and hb.gyro_valid(u) then
			local d2 = (u.x - hx) ^ 2 + (u.y - hy) ^ 2
			if not nearest or d2 < nearest then boss, nearest = u, d2 end
		end
	end
	if boss then
		local ok, cp, inst = hb.gyro_strike(hero, ctx, allow, hx, hy, boss)
		if ok then return ok, cp, inst end
		local ult = hb.find_ab(hero, {"gyrocopter_call_down_dc", "gyrocopter_call_down"}, allow)
		local ucd = ult and Ability.GetCooldown(ult) or 0
		local reserve = (ult and ucd > 0 and ucd <= 3 and not hb.h1_trapped(ctx, hx, hy)) and (Ability.GetManaCost(ult) or 0) or 0
		if reserve > 0 then
			allow = function(a)
				return NPC.GetMana(hero) - (Ability.GetManaCost(a) or 0) >= reserve and (not allow_fn or allow_fn(a) ~= false)
			end
		end
		if fight.has_relic(hero, "rocket_rig") or nearest < 160000 then
			ok, cp, inst = hb.gyro_barrage(hero, ctx, allow, hx, hy, false)
			if ok then return ok, cp, inst end
		end
		ok, cp, inst = hb.gyro_missile(hero, ctx, allow, hx, hy)
		if ok then return ok, cp, inst end
	end
	local flak = hb.gyro_flak_ready(hero, ctx, allow, hx, hy)
	if flak then return hb.gyro_prime_flak(hero, flak, ctx) end
	if boss then return false end
	local ok, cp, inst = hb.gyro_missile(hero, ctx, allow, hx, hy)
	if ok then return ok, cp, inst end
	ok, cp, inst = hb.gyro_barrage(hero, ctx, allow, hx, hy, false)
	if ok then return ok, cp, inst end
	return hb.gyro_strike(hero, ctx, allow, hx, hy, nil)
end
function hb.sniper(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local t = GameRules.GetGameTime()
	local cg = hb.find_ab(hero, {"sniper_concussive_grenade"}, allow_fn)
	if cg and hb.ready_ok(hero, cg, ctx) then
		local near = fight.nearest(hx, hy, units)
		if near and dist(hx, hy, near.x, near.y) <= 380 then
			local nd = math.max(1, dist(hx, hy, near.x, near.y))
			local push = hb.kv(cg, "knockback_distance", 475)
			if fight.safe_dash(ctx, hx - (near.x - hx) / nd * push, hy - (near.y - hy) / nd * push, true, fight.cast_delay(cg, 0.1) + 0.4) then
				return hb.cast_pos(cg, (hx + near.x) * 0.5, (hy + near.y) * 0.5, ctx)
			end
		end
	end
	local hs = hb.find_ab(hero, {"sniper_headshot_dc"}, allow_fn)
	if hs and hb.ready_ok(hero, hs, ctx) and has(hb.ab_beh(hs), B_POINT) then
		local rng = hb.ab_range(hero, hs, 600)
		local x, y, sc, hits = hb.blast_cone(ctx, hx, hy, units, math.min(rng, 600), 225, 450, 3000, 225, fight.cast_delay(hs, 0.3))
		if x then hits = sc else x, y, sc, hits = fight.best_line(hx, hy, units, 300, rng, 0, 0.1, ctx.focus) end
		if x and hits >= 1 then
			return hb.cast_pos(hs, x, y, ctx)
		end
	end
	local sh = hb.find_ab(hero, {"sniper_shrapnel_dc", "sniper_shrapnel"}, allow_fn)
	if sh and hb.ready_ok(hero, sh, ctx) then
		local zones = hb.active_zones("shrap", hero, t)
		if #zones == 0 or t - zones[#zones].at >= 2.5 then
			local radius = hb.radius(sh, 450)
			local fresh, crowd = {}, {}
			for _, u in ipairs(units) do
				local covered = u.immune or u.prio_destroy
				for _, z in ipairs(zones) do
					if dist(u.x, u.y, z.x, z.y) <= z.radius then covered = true; break end
				end
				if not covered then
					crowd[#crowd + 1] = u
					if u.big or u.hero or (u.hp or 0) > attack_damage(hero) * 1.5 then fresh[#fresh + 1] = u end
				end
			end
			local rng = hb.ab_range(hero, sh, 1600)
			local x, y, sc, hits = fight.best_circle(hx, hy, fresh, radius, rng, 0.8, ctx.focus)
			local sh_need = (((Ability.GetCurrentCharges and Ability.GetCurrentCharges(sh)) or 2) <= 1 and not ctx.big) and 3 or 2
			if not (x and (hits >= sh_need or sc >= 2.2 + (sh_need - 2) * 0.8)) and #crowd >= 6 then
				local cx, cy, csc, chits = fight.best_circle(hx, hy, crowd, radius, rng, 0.8, ctx.focus)
				if cx and chits >= 6 then x, y, sc, hits = cx, cy, csc, chits end
			end
			if x and (hits >= sh_need or sc >= 2.2 + (sh_need - 2) * 0.8) then
				local overlap = false
				for _, z in ipairs(zones) do
					if dist(x, y, z.x, z.y) < math.max(radius, z.radius) then overlap = true; break end
				end
				if not overlap then
					local duration = special(sh, {"duration"})
					return hb.place("shrap", sh, x, y, ctx, duration > 0 and duration or 8, radius)
				end
			end
		end
	end
	local ta = hb.find_ab(hero, {"sniper_take_aim_dc", "sniper_take_aim"}, allow_fn)
	if ta and hb.ready_ok(hero, ta, ctx) and (not ctx.kiting or fight.cast_delay(ta, 0) <= 0.1) then
		local near = fight.nearest(hx, hy, units)
		if near then
			local nd = dist(hx, hy, near.x, near.y)
			if nd >= 420 and nd <= fighting_range(ctx) + 320 then
				return hb.cast_nt(ta, ctx)
			end
		end
	end
	local ass = hb.find_ab(hero, {"sniper_assassinate_dc", "sniper_assassinate"}, allow_fn)
	if ass and hb.ready_ok(hero, ass, ctx) and hb.can_channel(ctx, 420) then
		local rng = hb.ab_range(hero, ass, 2800)
		local u = fight.best_unit(hx, hy, units, rng, 0, ctx.focus, false)
		local reflect = false
		for _, m in ipairs(u and NPC.GetModifiers(u.npc) or {}) do
			if (Modifier.GetName(m) or ""):find("counterspell", 1, true) then reflect = true end
		end
		if u and not reflect and (u.big or u.hero or (hb.has_mod(hero, "modifier_item_dark_carnival_relic_training_scope") and #units >= 3)) then
			return hb.cast_tgt(ass, u.npc, ctx)
		end
	end
	return false
end
function hb.lina_line(ab, ctx, hx, hy, rng, dancing)
	local speed = special(ab, {"dragon_slave_speed"})
	if speed < 100 then speed = 1200 end
	local cp = fight.cast_delay(ab, 0.35)
	local far = special(ab, {"dragon_slave_width_end"})
	if far < 30 then far = 200 end
	local near = special(ab, {"dragon_slave_width_initial"})
	if near < 30 then near = 275 end
	local fid = ctx.focus and ctx.focus.npc
	local samples = {}
	for _, u in ipairs(ctx.units) do
		if #samples < 22 and not (u.attack_only or u.immune) and u.visible ~= false then
			local d = dist(hx, hy, u.x, u.y)
			if d <= rng + near then
				local dt = math.min(1.35, cp + d / speed)
				local x, y = u.x - hx + (u.vx or 0) * dt, u.y - hy + (u.vy or 0) * dt
				local len = math.sqrt(x * x + y * y)
				if len > 1 and len <= rng + far then
					samples[#samples + 1] = {x = x, y = y, len = len, w = (u.weight or 1) + (u.npc == fid and 0.4 or 0), u = u}
				end
			end
		end
	end
	local bx, by, top, n, burn, primary = nil, nil, -100, 0, 0, nil
	for _, s in ipairs(samples) do
		local dx, dy = s.x / s.len, s.y / s.len
		local hits, pillars, score = 0, 0, 0
		for _, v in ipairs(samples) do
			local f = v.x * dx + v.y * dy
			local r = math.abs(v.x * dy - v.y * dx)
			if f >= 0 and f <= rng and r <= near + (far - near) * f / rng then
				hits, score = hits + 1, score + v.w
				local node = math.max(1, math.floor(f / 250 + 0.5)) * 250
				if dancing and node <= rng and (node - f) ^ 2 + r * r <= 15625 then
					pillars, score = pillars + 1, score + v.w * 0.68
				end
			end
		end
		if hits > 0 and score > top then
			bx, by, top, n, burn, primary = hx + dx * rng, hy + dy * rng, score, hits, pillars, s.u
		end
	end
	return bx, by, top, n, burn, primary
end
function hb.lina(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local dmg = math.max(1, attack_damage(hero))
	local reach = (NPC.GetAttackRange(hero) or 600) + (NPC.GetAttackRangeBonus(hero) or 0)
	local fid = ctx.focus and ctx.focus.npc
	local lag = hb.find_ab(hero, {"lina_laguna_blade_dc", "lina_laguna_blade"}, allow_fn)
	local lag_ok = lag and hb.ready_ok(hero, lag, ctx)
	if lag_ok and not ctx.kiting then
		local delay = special(lag, {"damage_delay"})
		local eta = fight.cast_delay(lag, 0.3) + (delay > 0 and delay or 0.25)
		local raw = special(lag, {"damage"})
		if raw > 0 then
			local lrng = hb.ab_range(hero, lag, 750)
			local pick, wt
			for _, u in ipairs(units) do
				local d = dist(hx, hy, u.x, u.y)
				if u.hp and d <= lrng and (d > reach or u.hp > dmg) and hb.eliteu(u) and not u.immune then
					local s = (u.weight or 1) + (u.npc == fid and 0.6 or 0)
					if (not pick or s > wt) and hb.magic_finish(hero, u, raw, eta) then pick, wt = u, s end
				end
			end
			if pick then return hb.cast_tgt(lag, pick.npc, ctx) end
		end
	end
	local fc = hb.find_ab(hero, {"lina_flame_cloak"}, allow_fn)
	if fc and hb.ready_ok(hero, fc, ctx) and (ctx.big or #units >= 3 or ctx.hp < 0.65) then
		return hb.cast_nt(fc, ctx)
	end
	local lsa = hb.find_ab(hero, {"lina_light_strike_array_dc", "lina_light_strike_array"}, allow_fn)
	if lsa and hb.ready_ok(hero, lsa, ctx) then
		local rng = hb.ab_range(hero, lsa, 625)
		local radius = special(lsa, {"light_strike_array_aoe"})
		if radius < 50 then radius = hb.radius(lsa, 250) end
		local delay = special(lsa, {"light_strike_array_delay_time"})
		local leta = fight.cast_delay(lsa, 0.45) + (delay > 0 and delay or 0.5)
		local x, y, sc, hits = fight.best_circle(hx, hy, units, radius, rng, leta, ctx.focus)
		if x and hb.future_hits(units, x, y, radius, leta) > 0 then
			local f = ctx.focus
			local proc = f and not f.immune and ((f.hp or 0) > dmg * 2 or hb.eliteu(f)) and dist(f.x, f.y, x, y) <= radius + 110
				and hb.rlc(hero, "brightest_core")
			if (hits >= 2 or sc >= 2.0 or proc or ctx.kiting) and leaves_ult_mana(hero, lsa, ctx) then
				return hb.cast_pos(lsa, x, y, ctx)
			end
		end
	end
	local ds = hb.find_ab(hero, {"lina_dragon_slave_dc", "lina_dragon_slave"}, allow_fn)
	if ds and hb.ready_ok(hero, ds, ctx) then
		local dance = hb.rlc(hero, "dancing_dragon")
		local rng = hb.ab_range(hero, ds, 1075)
		if dance then rng = math.max(rng, 1175) end
		local x, y, score, hits, pillars, first = hb.lina_line(ds, ctx, hx, hy, rng, dance)
		if x and first then
			local single = hits == 1 and not hb.eliteu(first)
			local easy = single and (first.hp or 0) <= dmg * (hb.rlc(hero, "smoldering_soul") and 2 or 1)
				and dist(hx, hy, first.x, first.y) <= reach
			if not easy and (hits >= 2 or score >= 1.8 or (not single and pillars > 0) or ctx.mana >= 0.30)
				and leaves_ult_mana(hero, ds, ctx) then
				return hb.cast_pos(ds, x, y, ctx)
			end
		end
	end
	if lag_ok then
		local split = hb.rlc(hero, "splintered_bolt")
		if precious_ok(ctx) or split then
			local lrng = hb.ab_range(hero, lag, 750)
			local best, top
			for _, u in ipairs(units) do
				if not (u.attack_only or u.immune) and u.visible ~= false then
					local dx, dy = u.x - hx, u.y - hy
					local len = math.sqrt(dx * dx + dy * dy)
					if len <= lrng and len > 1 then
						local hp = u.hp or 0
						local imp = hb.eliteu(u)
						local s = (u.weight or 1) + (imp and 4 or 0) + (u.npc == fid and 0.6 or 0)
						local useful = hp >= dmg * 3 or (imp and hp > dmg * 0.45)
						if split then
							local extra = 0
							for _, v in ipairs(units) do
								if v ~= u and not (v.attack_only or v.immune) and v.visible ~= false then
									local vx, vy = v.x - hx + (v.vx or 0) * 0.45, v.y - hy + (v.vy or 0) * 0.45
									local d2 = vx * vx + vy * vy
									if d2 <= lrng * lrng and (dx * vx + dy * vy) > 0.84 * len * math.sqrt(d2) then
										extra = extra + 1
										s = s + math.min(2, v.weight or 1) * (hb.eliteu(v) and 1.5 or 0.65)
									end
								end
							end
							useful = useful or (extra >= 2 and hp > dmg)
						end
						if useful and (not top or s > top) then best, top = u, s end
					end
				end
			end
			if best and not (#units == 1 and (best.hp or 0) <= dmg and dist(hx, hy, best.x, best.y) <= reach) then
				return hb.cast_tgt(lag, best.npc, ctx)
			end
		end
	end
	return false
end
function hb.wr_shackle(hero, ab, ctx, hx, hy)
	local reach = hb.ab_range(hero, ab, 800)
	local speed = special(ab, {"arrow_speed"})
	local angle = special(ab, {"shackle_angle"})
	local behind = special(ab, {"shackle_distance"})
	local edge = math.cos(math.rad(angle > 0 and angle or 23))
	if behind <= 0 then behind = 575 end
	local cp = fight.cast_delay(ab, 0)
	local twine = hb.rlc(hero, "sunbreeze_twine")
	local fid = ctx.focus and ctx.focus.npc
	local function value(u)
		if not twine then return u.weight or 1 end
		return (u.weight or 1) + (hb.eliteu(u) and 4 or 0.4)
	end
	local best, rank = nil, -math.huge
	for _, u in ipairs(ctx.units) do
		local d = dist(hx, hy, u.x, u.y)
		if u.npc and not u.immune and not u.attack_only and u.visible ~= false and d <= reach then
			local t = math.min(1.2, cp + d / (speed > 0 and speed or 1650))
			local x, y = u.x + (u.vx or 0) * t, u.y + (u.vy or 0) * t
			local dx, dy = x - hx, y - hy
			local len = math.max(1, dist(hx, hy, x, y))
			local score = value(u) + (u.npc == fid and 0.3 or 0)
			for _, v in ipairs(ctx.units) do
				if v ~= u and not (v.immune or v.attack_only) and v.visible ~= false then
					local vx, vy = v.x + (v.vx or 0) * t - x, v.y + (v.vy or 0) * t - y
					local gap = vx * vx + vy * vy
					if gap > 1 and gap <= behind * behind and dx * vx + dy * vy >= edge * len * math.sqrt(gap) then
						score = score + value(v) + 0.5
					end
				end
			end
			if score > rank then best, rank = u, score end
		end
	end
	return best
end
function hb.windrunner(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local wr = hb.find_ab(hero, {"windrunner_windrun_dc", "windrunner_windrun"}, allow_fn)
	if wr and hb.ready_ok(hero, wr, ctx) then
		local global_a = hb.has_mod(hero, "modifier_item_dark_carnival_relic_bladed_fletchettes")
		if ctx.hp < 0.72 or ctx.kiting or hb.enemies_in(units, hx, hy, 400) >= 1 or (global_a and #units >= 2) then
			return hb.cast_nt(wr, ctx)
		end
	end
	local gf = hb.find_ab(hero, {"windrunner_gale_force_dc", "windrunner_gale_force"}, allow_fn)
	if gf and hb.ready_ok(hero, gf, ctx) then
		local rng = hb.ab_range(hero, gf, 1200)
		local x, y, _, hits = fight.best_circle(hx, hy, units, 450, rng, 0.2, ctx.focus)
		if x and hits > 0 and (hits >= 3 or (hb.enemies_in(units, hx, hy, 420) >= 2)) then
			local dx, dy = x - hx, y - hy
			local dl = math.max(1, math.sqrt(dx * dx + dy * dy))
			return hb.cast_vec(gf, x, y, x + (dx / dl) * 500, y + (dy / dl) * 500, ctx)
		end
	end
	local sh = hb.find_ab(hero, {"windrunner_shackleshot_dc", "windrunner_shackleshot"}, allow_fn)
	if sh and hb.ready_ok(hero, sh, ctx) then
		local u = hb.wr_shackle(hero, sh, ctx, hx, hy)
		if u then return hb.cast_tgt(sh, u.npc, ctx) end
	end
	local ffc = hb.find_ab(hero, {"windrunner_focusfire_cancel_dc", "windrunner_focusfire_cancel"}, allow_fn)
	if ffc and hb.ready_ok(hero, ffc, ctx) and hb.enemies_in(units, hx, hy, fighting_range(ctx) + 250) == 0 then
		return hb.cast_nt(ffc, ctx)
	end
	local ff = hb.find_ab(hero, {"windrunner_focusfire_dc", "windrunner_focusfire", "windranger_focusfire_dc", "windranger_focusfire",
		"windrunner_focus_fire_dc", "windrunner_focus_fire", "windranger_focus_fire_dc", "windranger_focus_fire"}, allow_fn)
	if ff and not ctx.kiting and hb.ready_ok(hero, ff, ctx) and not hb.has_mod(hero, "modifier_windrunner_focusfire") and precious_ok(ctx) then
		local rng = hb.ab_range(hero, ff, 600)
		local boss
		for _, u in ipairs(units) do
			if u.npc and not u.immune and u.visible ~= false and NPC.IsBoss and NPC.IsBoss(u.npc) and dist(hx, hy, u.x, u.y) <= rng then
				boss = u
				break
			end
		end
		local tteam = Ability.GetTargetTeam(ff) or 0
		local can_whirl = has(tteam, TEAM_FRIENDLY_BIT) or hb.rlc(hero, "scattering_prism")
		local fbig = ctx.focus and ctx.focus.big and not ctx.focus.immune
		if can_whirl and not boss and not fbig and #units >= 3 and hb.enemies_in(units, hx, hy, fighting_range(ctx) + 150) >= 2 then
			return hb.cast_tgt(ff, hero, ctx)
		end
		local u = boss or fight.best_unit(hx, hy, units, rng, 0, ctx.focus, false)
		if u and (u.big or u.hero or (u.hp or 0) >= attack_damage(hero) * 3.0) then
			return hb.cast_tgt(ff, u.npc, ctx)
		end
	end
	local ps = hb.find_ab(hero, {"windrunner_powershot_dc", "windrunner_powershot"}, allow_fn)
	if ps and hb.ready_ok(hero, ps, ctx) and ctx.hp >= 0.48 and hb.chanok(ctx, 320) and hb.can_channel(ctx) then
		local sinew = hb.rlc(hero, "behemoths_sinew")
		local speed = special(ps, {"arrow_speed"})
		if speed <= 0 then speed = 3000 end
		local range = special(ps, {"arrow_range"})
		if range <= 0 then range = 2600 end
		local radius = special(ps, {"arrow_width"})
		if radius <= 0 then radius = 125 end
		local prep = fight.cast_delay(ps, 0) + 1.0
		local targets, pref, best_hp = {}, nil, math.huge
		for _, u in ipairs(units) do
			if u.npc and not u.immune and not u.attack_only and u.visible ~= false then
				local dx, dy = hb.intercept(u, hx, hy, prep, speed, range)
				if dx then
					local p = {x = hx + dx, y = hy + dy, npc = u.npc, vx = 0, vy = 0, hull = u.hull or 24, weight = u.weight or 1}
					targets[#targets + 1] = p
					if sinew and hb.eliteu(u) and u.hp and u.hp < best_hp and u.hp <= math.max(1, Entity.GetMaxHealth(u.npc)) * 0.55 then
						pref, best_hp = p, u.hp
					end
				end
			end
		end
		if pref then return hb.cast_pos(ps, pref.x, pref.y, ctx) end
		local x, y, sc, hits = fight.best_line(hx, hy, targets, radius * 2, range, 0, 0, ctx.focus)
		if x and (hits >= 2 or sc >= 2.2 or (sinew and sc >= 1.5)) then
			return hb.cast_pos(ps, x, y, ctx)
		end
	end
	return false
end
function hb.mirana(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local flare = hb.find_ab(hero, {"mirana_solar_flare", "mirana_solar_flare_dc", "mirana_invis", "mirana_invis_dc"}, allow_fn)
	if flare and hb.ready_ok(hero, flare, ctx) and precious_ok(ctx) and not hb.has_mod(hero, "modifier_mirana_solar_flare")
		and not hb.has_mod(hero, "modifier_mirana_solar_flare_buff") then
		if hb.enemies_in(units, hx, hy, 1000) >= 3 or ctx.big then
			return hb.cast_nt(flare, ctx)
		end
	end
	local star = hb.find_ab(hero, {"mirana_starfall_dc", "mirana_starfall"}, allow_fn)
	if star and hb.ready_ok(hero, star, ctx) then
		local beh = hb.ab_beh(star)
		if has(beh, B_POINT) then
			if ctx.hp >= 0.48 and hb.can_channel(ctx, 300) then
				local rng = hb.ab_range(hero, star, 900)
				local x, y, sc, hits = fight.best_circle(hx, hy, units, 450, rng, 0.3, ctx.focus)
				if x and (hits >= 3 or sc >= 3.0) and hb.future_hits(units, x, y, 450, 1.30) > 0 then
					return hb.cast_pos(star, x, y, ctx)
				end
			end
		else
			local n_s, sc_s = hb.future_hits(units, hx, hy, hb.radius(star, 620), fight.cast_delay(star, 0))
			if n_s >= 2 or sc_s >= 2.4 or (n_s >= 1 and ctx.mana >= 0.35) then
				return hb.cast_nt(star, ctx)
			end
		end
	end
	local arr = hb.find_ab(hero, {"mirana_arrow"}, allow_fn)
	if arr and hb.ready_ok(hero, arr, ctx) then
		local aspd, araw = special(arr, {"arrow_speed"}), special(arr, {"arrow_damage", "damage", "AbilityDamage"})
		local aprep = fight.cast_delay(arr, 0.5)
		if aspd <= 0 then aspd = 900 end
		for _, u in ipairs(araw > 0 and units or {}) do
			if hb.eliteu(u) and not (u.immune or u.decoy or u.attack_only) then
				local px, py, eta = hb.intercept(u, hx, hy, aprep, aspd, 1500)
				if px and hb.magic_finish(hero, u, araw, eta) then
					local _, first = hb.line_hits(ctx, hx + px, hy + py, 115, aprep, aspd)
					if first == u then return hb.cast_pos(arr, hx + px, hy + py, ctx) end
				end
			end
		end
		local x, y, sc, hits = fight.best_line(hx, hy, units, 140, 1500, 900, fight.cast_delay(arr, 0.5), ctx.focus, true, true)
		if x and hits > 0 and (sc >= 2.0 or ctx.big or ctx.mana >= 0.35) then
			return hb.cast_pos(arr, x, y, ctx)
		end
	end
	local leap = hb.find_ab(hero, {"mirana_leap"}, allow_fn)
	if leap and hb.ready_ok(hero, leap, ctx) then
		local fx, fy = hb.hero_forward(hero)
		if fx then
			local reach = special(leap, {"leap_distance"})
			if reach <= 0 then reach = 650 end
			local lx, ly = hx + fx * reach, hy + fy * reach
			local lspd = special(leap, {"leap_speed"})
			local leta = fight.cast_delay(leap, 0) + reach / (lspd > 0 and lspd or 1300)
			local land_n = hb.enemies_in(units, lx, ly, 380)
			local close_n = hb.enemies_in(units, hx, hy, 320)
			local moon = hb.has_mod(hero, "modifier_item_dark_carnival_relic_moonstrider_saddle")
			local t_l = GameRules.GetGameTime()
			if land_n == 0 and ((close_n >= 2 and ctx.hp < 0.55) or (moon and ctx.big and close_n >= 1)) and not hb.unsafe(ctx, lx, ly) and fight.safe_dash(ctx, lx, ly, true, leta) then
				hb.leap_t = t_l
				return hb.cast_nt(leap, ctx)
			end
			local atk = (NPC.GetAttackRange(hero) or 600) + 60
			local chg = (Ability.GetCurrentCharges and Ability.GetCurrentCharges(leap)) or 0
			local lt = hb.leap_t or -99
			if chg >= 2 and not ctx.kiting and ctx.hp >= 0.50 and (t_l < lt or t_l - lt >= 2) and not hb.has_mod(hero, "modifier_mirana_leap_buff")
				and hb.enemies_in(units, lx, ly, ctx.big and 365 or 275) == 0 and hb.enemies_in(units, lx, ly, 425) < 3
				and hb.enemies_in(units, hx, hy, atk) == 0 and hb.enemies_in(units, lx, ly, atk) >= 1 and not hb.unsafe(ctx, lx, ly) and fight.safe_dash(ctx, lx, ly, false, leta) then
				local ok_l, cp_l, in_l = hb.cast_nt(leap, ctx)
				if ok_l then hb.leap_t = t_l end
				return ok_l, cp_l, in_l
			end
		end
	end
	return false
end
hb.DISPATCH.venomancer = hb.venomancer
hb.DISPATCH.gyrocopter = hb.gyro
hb.DISPATCH.sniper     = hb.sniper
hb.DISPATCH.lina       = hb.lina
hb.DISPATCH.windrunner = hb.windrunner
hb.DISPATCH.mirana     = hb.mirana
function hb.kez(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local t = GameRules.GetGameTime()
	local rdance = hb.find_ab(hero, {"kez_raptor_dance", "kez_raptor_dance_dc"}, allow_fn)
	if rdance and hb.ready_ok(hero, rdance, ctx) and precious_ok(ctx) then
		local n_rd, el_rd = hb.contact(ctx, hb.radius(rdance, 425), fight.cast_delay(rdance, 0))
		if n_rd >= 3 or (el_rd and n_rd >= 1) or (n_rd >= 1 and ctx.hp < 0.38) then
			return hb.cast_nt(rdance, ctx)
		end
	end
	local eslash = hb.find_ab(hero, {"kez_echo_slash"}, allow_fn)
	if eslash and hb.ready_ok(hero, eslash, ctx) then
		local x, y, sc, hits = fight.best_line(hx, hy, units, 240, 620, 0, 0.25, ctx.focus)
		if x and hits > 0 and (hits >= 2 or sc >= 2.0 or ctx.mana >= 0.25) then
			return hb.cast_pos(eslash, x, y, ctx)
		end
	end
	local gclaw = hb.find_ab(hero, {"kez_grappling_claw"}, allow_fn)
	if gclaw and hb.ready_ok(hero, gclaw, ctx) and ctx.hp >= 0.40 and not ctx.kiting then
		local rng = hb.ab_range(hero, gclaw, 800)
		local kraw = hb.has_mod(hero, "modifier_item_dark_carnival_relic_kraws_old_faithful")
		local u = fight.best_unit(hx, hy, units, rng, 0, ctx.focus, false)
		if u and dist(hx, hy, u.x, u.y) >= (kraw and 155 or 220) and not hb.unsafe(ctx, u.x, u.y) and hb.enemies_in(units, u.x, u.y, 350) < 4
			and fight.safe_dash(ctx, u.x, u.y, false, fight.cast_delay(gclaw, 0) + dist(hx, hy, u.x, u.y) / 1800) then
			return hb.cast_tgt(gclaw, u.npc, ctx)
		end
	end
	local kkat = hb.find_ab(hero, {"kez_kazurai_katana"}, allow_fn)
	if kkat and hb.ready_ok(hero, kkat, ctx) and has(hb.ab_beh(kkat), B_UNIT) then
		local u = fight.best_unit(hx, hy, units, 300, 0, ctx.focus, false)
		if u and (u.big or u.hero or (u.hp or 0) > attack_damage(hero) * 2.0) then
			return hb.cast_tgt(kkat, u.npc, ctx)
		end
	end
	local rveil = hb.find_ab(hero, {"kez_ravens_veil", "kez_ravens_veil_dc"}, allow_fn)
	if rveil and hb.ready_ok(hero, rveil, ctx) and (precious_ok(ctx) or ctx.hp < 0.45) then
		if hb.enemies_in(units, hx, hy, 650) >= 2 or ctx.hp < 0.45 then
			return hb.cast_nt(rveil, ctx)
		end
	end
	local frush = hb.find_ab(hero, {"kez_falcon_rush"}, allow_fn)
	if frush and hb.ready_ok(hero, frush, ctx) then
		if hb.enemies_in(units, hx, hy, 600) >= 1 then
			return hb.cast_nt(frush, ctx)
		end
	end
	local ttoss = hb.find_ab(hero, {"kez_talon_toss"}, allow_fn)
	if ttoss and hb.ready_ok(hero, ttoss, ctx) then
		local rng = hb.ab_range(hero, ttoss, 1100)
		local u = fight.best_unit(hx, hy, units, rng, 350, ctx.focus, true)
		if u then return hb.cast_tgt(ttoss, u.npc, ctx) end
	end
	local sw = hb.find_ab(hero, {"kez_switch_weapons"}, allow_fn)
	local st_t = hb.stance_t or -99
	if sw and hb.ready_ok(hero, sw, ctx) and (t < st_t or t - st_t >= 2.2) and hb.enemies_in(units, hx, hy, 750) >= 1 then
		local ok_sw, cp_sw, in_sw = hb.cast_nt(sw, ctx)
		if ok_sw then hb.stance_t = t end
		return ok_sw, cp_sw, in_sw
	end
	return false
end
function hb.mc_allies(hero)
	local out = {}
	if fight.brawl then return out end
	for _, a in ipairs(fight.heroes()) do
		if a ~= hero and hb.allyok(hero, a) then
			local x, y = origin(a)
			out[#out + 1] = {npc = a, x = x, y = y, hp = Entity.GetHealth(a) / math.max(1, Entity.GetMaxHealth(a))}
		end
	end
	return out
end
function hb.mc_open(x, y, z)
	return not (GridNav and GridNav.IsTraversable) or GridNav.IsTraversable(Vector(x, y, z))
end
function hb.mc_exposed(allies, x, y)
	for _, a in ipairs(allies) do
		if a.hp < 0.42 and (x - a.x) ^ 2 + (y - a.y) ^ 2 < 93025 then return true end
	end
	return false
end
function hb.mc_grapple(hero, ctx, ab)
	local hx, hy = origin(hero)
	local pack = hb.rlc(hero, "porters_gauntlets")
	local range = hb.ab_range(hero, ab, 175)
	local cp = fight.cast_delay(ab, 0.2)
	local behind = special(ab, {"throw_distance_behind"})
	if behind <= 0 then behind = 250 end
	local allies = (not pack) and hb.mc_allies(hero) or {}
	local fid = ctx.focus and ctx.focus.npc
	local valid = {}
	for _, u in ipairs(ctx.units) do
		if u.npc and not u.immune and not u.attack_only and u.visible ~= false
			and (u.x - hx) ^ 2 + (u.y - hy) ^ 2 <= (range + 880) ^ 2 then
			valid[#valid + 1] = u
		end
	end
	local best, rank, caught
	for _, u in ipairs(valid) do
		local d = dist(hx, hy, u.x, u.y)
		if d <= range + math.min(24, u.hull or 0) and not (NPC.IsBoss and NPC.IsBoss(u.npc)) then
			local x, y, rad, delay
			if pack then
				x, y, rad, delay = u.x + (u.vx or 0) * cp, u.y + (u.vy or 0) * cp, 250, cp
			else
				x, y = hx - (u.x - hx) * behind / math.max(1, d), hy - (u.y - hy) * behind / math.max(1, d)
				rad, delay = 300, cp + 0.5
			end
			if pack or not hb.mc_exposed(allies, x, y) then
				local n, major = 0, 0
				for _, v in ipairs(valid) do
					if v == u or (v.x + (v.vx or 0) * delay - x) ^ 2 + (v.y + (v.vy or 0) * delay - y) ^ 2 <= rad * rad then
						n = n + 1
						if hb.eliteu(v) then major = major + 1 end
					end
				end
				local score = n + major * 0.75 + (u.npc == fid and 0.12 or 0) - d * 0.0004
				if (n >= 2 or major > 0 or ctx.hp < 0.48) and (not rank or score > rank) then best, rank, caught = u, score, n end
			end
		end
	end
	if not best then return false end
	local ok, cp2, inst = hb.cast_tgt(ab, best.npc, ctx)
	if ok and pack then
		hb.marci_lift = {hero = hero, t = GameRules.GetGameTime(), range = range + 600, dx = best.x - hx, dy = best.y - hy, count = caught}
	end
	return ok, cp2, inst
end
function hb.mc_throw(hero, ctx, ab)
	local t = GameRules.GetGameTime()
	local lift = hb.marci_lift
	if lift and (lift.hero ~= hero or lift.t > t or t - lift.t > 4.35) then lift = nil end
	if lift and lift.sent and t - lift.sent < 0.42 then return false end
	local raw = Ability.GetCastRange(ab) or 0
	local rng = (raw > 0 and hb.ab_range(hero, ab, 775) or (lift and lift.range) or (775 + (NPC.GetCastRangeBonus(hero) or 0))) - 8
	local hx, hy = origin(hero)
	local z = Entity.GetAbsOrigin(hero).z
	local allies = hb.mc_allies(hero)
	local lead = fight.cast_delay(ab, 0.1) + 0.5
	local units = {}
	for _, u in ipairs(ctx.units) do
		if not u.immune and not u.attack_only and u.visible ~= false then units[#units + 1] = u end
	end
	local x, y, _, hits = fight.best_circle(hx, hy, units, 300, rng, lead, nil)
	local min_d = math.min(245, rng * 0.7)
	local function good(px, py)
		return px ~= nil and dist(hx, hy, px, py) >= min_d and hb.mc_open(px, py, z) and not hb.mc_exposed(allies, px, py)
	end
	if not good(x, y) then
		local fx, fy
		if x then fx, fy = x - hx, y - hy elseif lift then fx, fy = lift.dx, lift.dy end
		if not fx or fx * fx + fy * fy < 1 then fx, fy = hb.hero_forward(hero) end
		if not fx then fx, fy = 1, 0 end
		local angle = math.atan(fy, fx)
		x, y = nil, nil
		local best
		for _, a in ipairs({0, 0.72, -0.72, 1.53, -1.53, 2.38, -2.38, math.pi}) do
			for _, d in ipairs({math.min(435, rng), min_d}) do
				local px, py = hx + math.cos(angle + a) * d, hy + math.sin(angle + a) * d
				if good(px, py) then
					local count = 0
					for _, u in ipairs(units) do
						if (u.x + (u.vx or 0) * lead - px) ^ 2 + (u.y + (u.vy or 0) * lead - py) ^ 2 <= 90000 then count = count + 1 end
					end
					local value = count * 5 - math.abs(a) + d * 0.002
					if not best or value > best then x, y, best, hits = px, py, value, count end
				end
			end
		end
	end
	if not x then return false end
	local ok, cp, inst = hb.cast_pos(ab, x, y, ctx)
	if ok and lift then lift.sent = t end
	return ok, cp, inst
end
function hb.mc_rebound(hero, ctx, ab, spring, sash)
	if ctx.hp < 0.46 or ctx.kiting then return false end
	if Ability.GetAutoCastState and Ability.GetAutoCastState(ab) then return false end
	local hx, hy = origin(hero)
	local z = Entity.GetAbsOrigin(hero).z
	local rng = hb.ab_range(hero, ab, 450)
	local leap = special(ab, {"max_jump_distance"})
	if leap <= 0 then leap = math.min(750, rng) end
	local radius = special(ab, {"landing_radius"})
	if radius <= 0 then radius = 300 end
	local team = Ability.GetTargetTeam(ab) or 0
	local allies = hb.mc_allies(hero)
	local targets = {}
	for _, u in ipairs(ctx.units) do
		if u.npc and not u.immune and not u.attack_only and u.visible ~= false then targets[#targets + 1] = u end
	end
	local best
	local function test(a, ax, ay)
		local gap = dist(hx, hy, ax, ay)
		if gap > rng or not hb.dashok(ctx, ax, ay) or not fight.safe_dash(ctx, ax, ay, false, 0.25 + gap / 1700) then return end
		local delay = 0.25 + gap / 1700
		local x, y, _, n = fight.best_circle(ax, ay, targets, radius, leap, delay, ctx.focus)
		if not x or n == 0 or dist(x, y, ax, ay) > leap + 1 or not hb.mc_open(x, y, z) or hb.unsafe(ctx, x, y) then return end
		local steps = math.ceil(dist(ax, ay, x, y) / 100)
		for i = 1, steps - 1 do
			if hb.unsafe(ctx, ax + (x - ax) * i / steps, ay + (y - ay) * i / steps) then return end
		end
		local hits, important = 0, false
		for _, u in ipairs(targets) do
			if (u.x + (u.vx or 0) * delay - x) ^ 2 + (u.y + (u.vy or 0) * delay - y) ^ 2 <= radius * radius then
				hits = hits + 1
				if hb.eliteu(u) then important = true end
			end
		end
		if hits < 1 or (hits == 1 and not (important or spring)) or (hits > 5 and ctx.hp < 0.8) then return end
		local score = hits + (important and 2 or 0) - gap * 0.0003
		if sash then
			for _, p in ipairs(allies) do
				if (p.x - x) ^ 2 + (p.y - y) ^ 2 <= 160000 then score = score + 0.65 + 0.4 * (1 - p.hp) end
			end
		end
		if not best or score > best.score then best = {score = score, anchor = a, x = x, y = y} end
	end
	if team == 0 or has(team, TEAM_FRIENDLY_BIT) then
		for _, p in ipairs(allies) do test(p.npc, p.x, p.y) end
	end
	local f = ctx.focus
	if has(team, TEAM_ENEMY_BIT) and f and f.npc and not f.immune and not f.attack_only and f.visible ~= false then
		test(f.npc, f.x, f.y)
	end
	if not best then return false end
	return hb.castvt(ab, best.anchor, best.x, best.y, ctx)
end
function hb.marci(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local gthrow = hb.find_ab(hero, {"marci_grapple_throw_dc"}, allow_fn)
	if gthrow and hb.ready_ok(hero, gthrow, ctx) then
		return hb.mc_throw(hero, ctx, gthrow)
	end
	local sash = hb.rlc(hero, "royal_escort_sash")
	local bg = (not sash) and hb.find_ab(hero, {"marci_bodyguard_dc", "marci_bodyguard"}, allow_fn) or nil
	local buff, brng
	if bg and hb.ready_ok(hero, bg, ctx) and not (Ability.IsPassive and Ability.IsPassive(bg)) then
		brng = hb.ab_range(hero, bg, 600)
		buff = hb.ab_beh(bg)
		if has(buff, B_UNIT) then
			local save = hb.aid(hero, ctx, brng, 0.38, special(bg, {"strong_dispel"}) > 0)
			if save and not hb.has_mod(save, "modifier_marci_bodyguard_dc_escort") then
				return hb.cast_tgt(bg, save, ctx)
			end
		end
	end
	local ult = hb.find_ab(hero, {"marci_unleash_dc", "marci_unleash"}, allow_fn)
	local spring = ult and (Ability.GetLevel(ult) or 0) > 0 and hb.rlc(hero, "springstep_boots")
	local tempest = hb.rlc(hero, "tempest_wraps")
	local flurry = hb.has_mod(hero, "modifier_marci_unleash_flurry")
	local active = flurry or hb.has_mod(hero, "modifier_marci_unleash")
	local n, elite = hb.contact(ctx, math.min(300, (NPC.GetAttackRange(hero) or 150) + 100), 0.18)
	if flurry and n > 0 and not ctx.kiting then return false end
	if not active and not ctx.kiting and ult and hb.ready_ok(hero, ult, ctx) and precious_ok(ctx) then
		local count = 0
		for _, u in ipairs(units) do
			if u.npc and not u.attack_only and u.visible ~= false
				and (u.x - hx + 0.35 * (u.vx or 0)) ^ 2 + (u.y - hy + 0.35 * (u.vy or 0)) ^ 2 <= 129600 then
				count = count + 1
				if count >= 2 or hb.eliteu(u) or (NPC.IsBoss and NPC.IsBoss(u.npc)) then
					return hb.cast_nt(ult, ctx)
				end
			end
		end
	end
	if buff then
		if has(buff, B_NO_TARGET) and not has(buff, B_UNIT) then
			if hb.enemies_in(units, hx, hy, 700) > 0 then return hb.cast_nt(bg, ctx) end
		else
			local a = hb.best_ally(hero, brng, "frontline", units)
			if a and not hb.has_mod(a, "modifier_marci_bodyguard_dc_escort") and (ctx.big or hb.enemies_in(units, hx, hy, 700) >= 2) then
				return hb.cast_tgt(bg, a, ctx)
			elseif ctx.hp < 0.65 and hb.enemies_in(units, hx, hy, 600) > 0 then
				return hb.cast_tgt(bg, hero, ctx)
			end
		end
	end
	local close = active and n > 0 and (elite or tempest)
	local reb = hb.find_ab(hero, {"marci_companion_run_dc", "marci_companion_run", "marci_rebound"}, allow_fn)
	if reb and (not close or spring) and hb.ready_ok(hero, reb, ctx) then
		local ok, cp, inst = hb.mc_rebound(hero, ctx, reb, spring, sash)
		if ok then return ok, cp, inst end
	end
	if not close then
		local grap = hb.find_ab(hero, {"marci_grapple_dc", "marci_grapple"}, allow_fn)
		if grap and hb.ready_ok(hero, grap, ctx) then
			local ok, cp, inst = hb.mc_grapple(hero, ctx, grap)
			if ok then return ok, cp, inst end
		end
	end
	local sd = hb.find_ab(hero, {"marci_special_delivery_dc"}, allow_fn)
	if sd and hb.ready_ok(hero, sd, ctx) then
		local x, y, sc, hits = fight.best_line(hx, hy, units, 200, 1500, 850, 0.2, ctx.focus)
		if x and (hits >= 2 or sc >= 2.2) then
			return hb.cast_pos(sd, x, y, ctx)
		end
	end
	return false
end
function hb.vs_pulled(hero, ctx, t, phase, radius)
	local pull = hb.void_pull
	if not pull or pull.hero ~= hero or t < pull.t or t - pull.t > 0.70 or phase > 1.2 then return false end
	local hx, hy = origin(hero)
	if (hx - pull.x) ^ 2 + (hy - pull.y) ^ 2 > (radius - 30) ^ 2 then return false end
	local count = 0
	for _, u in ipairs(ctx.units) do
		if u.visible ~= false and not u.attack_only and not u.immune then
			local dx = u.x + (u.vx or 0) * 0.20 - pull.x
			local dy = u.y + (u.vy or 0) * 0.20 - pull.y
			local along = dx * pull.nx + dy * pull.ny
			if along >= -40 and along <= 450 and math.abs(dx * pull.ny - dy * pull.nx) < 135 then
				count = count + 1
				if count >= 2 or hb.eliteu(u) then return true end
			end
		end
	end
	return false
end
function hb.vs_retreat(hero, ctx, step, hx, hy)
	if not step or not hb.ready_ok(hero, step, ctx) then return false end
	local cap = special(step, {"max_travel_distance"})
	local d = math.min(580, hb.ab_range(hero, step, cap > 0 and cap or 900) - 35, cap > 0 and cap - 35 or 900)
	if d < 300 then return false end
	local best, bx, by
	for i = 0, 7 do
		local x, y = hx + d * math.cos(i * math.pi / 4), hy + d * math.sin(i * math.pi / 4)
		local clear = 720
		for _, u in ipairs(ctx.units) do
			local dx, dy = u.x + (u.vx or 0) * 0.35 - x, u.y + (u.vy or 0) * 0.35 - y
			clear = math.min(clear, math.sqrt(dx * dx + dy * dy))
		end
		if clear > 360 and (not best or clear > best) and hb.dashok(ctx, x, y, true) and fight.safe_dash(ctx, x, y, true, 0.35) then best, bx, by = clear, x, y end
	end
	if bx then return hb.cast_pos(step, bx, by, ctx) end
	return false
end
function hb.void_spirit(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local now = GameRules.GetGameTime()
	local near = hb.enemies_in(units, hx, hy, 330)
	local risk = near > 0 and (ctx.hp < 0.44 or (near >= 3 and ctx.hp < 0.60 and ctx.kiting))
	local dis = hb.find_ab(hero, {"void_spirit_dissimilate", "void_spirit_dissimilate_dc"}, allow_fn)
	local step = hb.find_ab(hero, {"void_spirit_astral_step", "void_spirit_astral_step_dc"}, allow_fn)
	local phase = dis and special(dis, {"phase_duration"}) or 0
	if phase <= 0 then phase = 1.1 end
	if phase <= 1.1 and hb.rlc(hero, "rift_aid_kit") then phase = phase + 1.5 end
	local radius = dis and special(dis, {"damage_radius"}) or 0
	if radius <= 0 then radius = 275 end
	if risk then
		local ok, cp, inst = hb.vs_retreat(hero, ctx, step, hx, hy)
		if ok then return ok, cp, inst end
	end
	if dis and (risk or hb.vs_pulled(hero, ctx, now, phase, radius)) and hb.ready_ok(hero, dis, ctx) then
		hb.void_pull = nil
		return hb.cast_nt(dis, ctx)
	end
	local rp = hb.find_ab(hero, {"void_spirit_resonant_pulse_dc", "void_spirit_resonant_pulse"}, allow_fn)
	if rp and hb.ready_ok(hero, rp, ctx) and hb.future_hits(units, hx, hy, hb.radius(rp, 500), fight.cast_delay(rp, 0)) >= 1 then
		return hb.cast_nt(rp, ctx)
	end
	local ar = hb.find_ab(hero, {"void_spirit_aether_remnant_dc", "void_spirit_aether_remnant"}, allow_fn)
	if ar and hb.ready_ok(hero, ar, ctx) then
		local rng = hb.ab_range(hero, ar, 850)
		local x, y, sc, hits = fight.best_circle(hx, hy, units, 260, rng, 0.25, ctx.focus)
		if x and (hits >= 2 or sc >= 2.2 or ctx.mana >= 0.30) then
			local dx, dy = x - hx, y - hy
			local dl = math.sqrt(dx * dx + dy * dy)
			if dl >= 1 then
				local nx, ny = dx / dl, dy / dl
				local offset = dl >= 450 and 210 or 120
				if dis and dl <= 490 and dl >= 180 and phase <= 1.2 and hb.ready_ok(hero, dis, ctx)
					and (NPC.GetMana(hero) or 0) >= (Ability.GetManaCost(dis) or 0) + (Ability.GetManaCost(ar) or 0) then
					offset = dl - 96
				end
				local px, py = x - nx * offset, y - ny * offset
				local ok, cp, inst = hb.cast_vec(ar, px, py, x + nx * 350, y + ny * 350, ctx)
				if ok then hb.void_pull = {hero = hero, t = now, x = px, y = py, nx = nx, ny = ny} end
				return ok, cp, inst
			end
		end
	end
	if dis and hb.ready_ok(hero, dis, ctx) then
		local n_d = hb.enemies_in(units, hx, hy, 450)
		local count, elite = hb.contact(ctx, radius, fight.cast_delay(dis, 0.3) + phase)
		if (ctx.hp < 0.48 and n_d >= 1) or count >= 3 or elite then
			return hb.cast_nt(dis, ctx)
		end
	end
	if step and not ctx.kiting and ctx.hp >= 0.44 and hb.ready_ok(hero, step, ctx) then
		local cap = special(step, {"max_travel_distance"})
		local rng = hb.ab_range(hero, step, cap > 0 and cap or 900)
		if cap > 0 then rng = math.min(rng, cap) end
		local reserve = false
		if ctx.hp < 0.65 and Ability.GetCurrentCharges then
			local okc, charges = pcall(Ability.GetCurrentCharges, step)
			reserve = okc and charges == 1
		end
		if not reserve then
			local eager = hb.rlc(hero, "dimensional_blade") or hb.rlc(hero, "aether_echoes")
			local x, y, sc, hits = fight.best_line(hx, hy, units, 200, rng, 0, 0.15, ctx.focus)
			if x and (hits >= 2 or sc >= 2.2 or (eager and hits >= 1 and (ctx.big or sc >= 1.5))) then
				local dx, dy = x - hx, y - hy
				local dl = math.max(1, math.sqrt(dx * dx + dy * dy))
				local far = dl
				for i = 1, #units do
					local u = units[i]
					local ux, uy = u.x - hx, u.y - hy
					local along = (ux * dx + uy * dy) / dl
					local side = math.abs(ux * dy - uy * dx) / dl
					if along > far and along <= rng and side <= 100 + (u.hull or 24) * 0.5 then far = along end
				end
				local step_d = math.min(rng - 40, math.max(300, far + 140))
				local lx, ly = hx + dx / dl * step_d, hy + dy / dl * step_d
				if hb.enemies_in(units, lx, ly, 260) <= 3 and hb.dashok(ctx, lx, ly) and fight.safe_dash(ctx, lx, ly) then
					return hb.cast_pos(step, lx, ly, ctx)
				end
			end
		end
	end
	return false
end
function hb.slark(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local sd = hb.find_ab(hero, {"darkcarnival_slark_shadow_dance", "slark_shadow_dance"}, allow_fn)
	if sd and hb.ready_ok(hero, sd, ctx) then
		if ctx.hp < 0.46 or (ctx.big and ctx.hp < 0.62 and hb.enemies_in(units, hx, hy, 450) >= 2) then
			return hb.cast_nt(sd, ctx)
		end
	end
	local ds = hb.find_ab(hero, {"slark_depth_shroud"}, allow_fn)
	if ds and hb.ready_ok(hero, ds, ctx) then
		local rng = hb.ab_range(hero, ds, 800)
		local ally = hb.best_ally(hero, rng, "hurt", units)
		local ahp = ally and (Entity.GetHealth(ally) / math.max(1, Entity.GetMaxHealth(ally))) or 1
		if ally and ahp < 0.45 then
			local ax, ay = origin(ally)
			return hb.cast_pos(ds, ax, ay, ctx)
		elseif ctx.hp < 0.50 and hb.enemies_in(units, hx, hy, 600) >= 1 then
			return hb.cast_pos(ds, hx, hy, ctx)
		end
	end
	local dp = hb.find_ab(hero, {"darkcarnival_slark_dark_pact", "slark_dark_pact"}, allow_fn)
	if dp and hb.ready_ok(hero, dp, ctx) then
		if hb.enemies_in(units, hx, hy, 350) >= 1 then
			return hb.cast_nt(dp, ctx)
		end
	end
	local pnc = hb.find_ab(hero, {"darkcarnival_slark_pounce", "slark_pounce"}, allow_fn)
	if pnc and hb.ready_ok(hero, pnc, ctx) and ctx.hp >= 0.36 and ctx.focus then
		local fd = dist(hx, hy, ctx.focus.x, ctx.focus.y)
		if fd >= 110 and fd <= 620 then
			local fx, fy = hb.hero_forward(hero)
			if fx then
				local dot = ((ctx.focus.x - hx) * fx + (ctx.focus.y - hy) * fy) / fd
				if dot >= 0.80 then
					return hb.cast_nt(pnc, ctx)
				end
			end
		end
	end
	return false
end
function hb.ursa(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local enr = hb.find_ab(hero, {"ursa_enrage", "ursa_enrage_dc"}, allow_fn)
	if enr and hb.ready_ok(hero, enr, ctx) then
		local paws = hb.has_mod(hero, "modifier_item_dark_carnival_relic_rampage_paws")
		local n_close, el_close = hb.contact(ctx, 390, 0.1)
		if (ctx.hp < 0.54 and n_close >= 1) or (paws and (n_close >= 3 or el_close)) or (ctx.big and n_close >= 2) then
			return hb.cast_nt(enr, ctx)
		end
	end
	local fs = hb.find_ab(hero, {"ursa_fury_swipes_dc", "ursa_fury_swipes"}, allow_fn)
	if fs and hb.ready_ok(hero, fs, ctx) and has(hb.ab_beh(fs), B_NO_TARGET) and not has(hb.ab_beh(fs), B_PASSIVE) then
		local n_fs = hb.contact(ctx, 820, 0)
		if (n_fs >= 2 or (ctx.big and n_fs >= 1)) and (NPC.GetMana(hero) or 0) >= 50 then
			return hb.cast_nt(fs, ctx)
		end
	end
	local op = hb.find_ab(hero, {"ursa_overpower"}, allow_fn)
	if op and hb.ready_ok(hero, op, ctx) and not hb.has_mod(hero, "modifier_ursa_overpower") then
		if hb.contact(ctx, 420, 0.35) >= 1 or hb.enemies_in(units, hx, hy, 420) >= 1 then
			return hb.cast_nt(op, ctx)
		end
	end
	local es = hb.find_ab(hero, {"ursa_earthshock"}, allow_fn)
	if es and hb.ready_ok(hero, es, ctx) then
		local fx, fy = hb.hero_forward(hero)
		if fx then
			local radius = special(es, {"shock_radius", "radius"})
			if radius < 100 then radius = 385 end
			local hop = special(es, {"hop_distance"})
			if hop <= 0 then hop = 250 end
			local lx, ly = hx + fx * hop, hy + fy * hop
			local n_l, sc_l = hb.enemies_in(units, lx, ly, radius - 16)
			if (n_l >= 2 or sc_l >= 2.0 or (n_l >= 1 and ctx.focus and dist(lx, ly, ctx.focus.x, ctx.focus.y) <= radius - 16)) and not hb.unsafe(ctx, lx, ly) then
				return hb.cast_nt(es, ctx)
			end
		elseif hb.enemies_in(units, hx, hy, 385) >= 1 then
			return hb.cast_nt(es, ctx)
		end
	end
	return false
end
function hb.troll_warlord(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local t = GameRules.GetGameTime()
	local bt = hb.find_ab(hero, {"troll_warlord_battle_trance", "troll_warlord_battle_trance_dc"}, allow_fn)
	if bt and hb.ready_ok(hero, bt, ctx) then
		local n_close = hb.enemies_in(units, hx, hy, 550)
		if (ctx.hp < 0.38 and n_close >= 1) or (precious_ok(ctx) and ctx.big and n_close >= 1 and ctx.hp < 0.72)
			or (not hb.has_mod(hero, "modifier_troll_warlord_battle_trance") and not hb.protected(hero) and hb.lethal(hero, ctx)) then
			return hb.cast_nt(bt, ctx)
		end
	end
	local wam = hb.find_ab(hero, {"troll_warlord_whirling_axes_melee"}, allow_fn)
	if wam and hb.ready_ok(hero, wam, ctx) then
		if fight.contact_targets(wam, units, hx, hy, 450) >= 1 then
			return hb.cast_nt(wam, ctx)
		end
	end
	local war = hb.find_ab(hero, {"troll_warlord_whirling_axes_ranged"}, allow_fn)
	if war and hb.ready_ok(hero, war, ctx) then
		local rng = hb.ab_range(hero, war, 950)
		local x, y, sc, hits = fight.best_line(hx, hy, units, 240, rng, 1500, 0.2, ctx.focus)
		if x and hits > 0 and (hits >= 2 or sc >= 2.0 or ctx.mana >= 0.25) then
			return hb.cast_pos(war, x, y, ctx)
		end
	end
	local rage = hb.find_ab(hero, {"troll_warlord_switch_stance", "troll_warlord_berserkers_rage"}, allow_fn)
	if rage and hb.ready_ok(hero, rage, ctx) and (t - (hb.stance_t or -99)) >= 1.2 then
		local is_melee = Ability.GetToggleState(rage) or (NPC.GetAttackRange(hero) or 150) < 260
		local near = fight.nearest(hx, hy, units)
		local nd = near and dist(hx, hy, near.x, near.y) or 9999
		local want_melee = (not ctx.kiting) and nd <= 270 and ctx.hp >= 0.40
		local want_ranged = ctx.kiting or nd > 380 or ctx.hp < 0.34
		if (want_melee and not is_melee) or (want_ranged and is_melee) then
			hb.stance_t = t
			if has(hb.ab_beh(rage), B_TOGGLE) then
				Ability.Toggle(rage, false, ctx.push == true, true, ctx.tag)
				mark(rage)
				return true, 0, true
			else
				return hb.cast_nt(rage, ctx)
			end
		end
	end
	return false
end
hb.DISPATCH.kez           = hb.kez
hb.DISPATCH.marci         = hb.marci
hb.DISPATCH.void_spirit   = hb.void_spirit
hb.DISPATCH.slark         = hb.slark
hb.DISPATCH.ursa          = hb.ursa
hb.DISPATCH.troll_warlord = hb.troll_warlord
function hb.find_chain_tree(hx, hy, units, rng, escape_mode, dir_a, danger)
	if not Trees or not Trees.GetAll then return nil, nil end
	local ok_t, all_t = pcall(Trees.GetAll)
	if not (ok_t and type(all_t) == "table") then return nil, nil end
	local best_x, best_y, best_sc = nil, nil, -999
	local function unsafe_at(x, y)
		return danger ~= nil and ((danger(x, y) or 0) > 0 or (danger((hx + x) * 0.5, (hy + y) * 0.5) or 0) > 0)
	end
	local near = {}
	local r2 = (rng + 60) * (rng + 60)
	for i = 1, #all_t do
		local ok_n, live_n = true, true
		if Tree and Tree.IsActive then ok_n, live_n = pcall(Tree.IsActive, all_t[i]) end
		if ok_n and live_n and Entity.IsAlive(all_t[i]) then
			local np = Entity.GetAbsOrigin(all_t[i])
			if (np.x - hx) * (np.x - hx) + (np.y - hy) * (np.y - hy) <= r2 then near[#near + 1] = np end
		end
	end
	local function clear_path(tx, ty, d)
		local nx, ny = (tx - hx) / d, (ty - hy) / d
		for k = 1, #near do
			local rx, ry = near[k].x - hx, near[k].y - hy
			local along = rx * nx + ry * ny
			if along > 40 and along < d - 70 and math.abs(rx * ny - ry * nx) <= 90 then return false end
		end
		return true
	end
	for i = 1, #near do
		do
			local tp = near[i]
			local dx, dy = tp.x - hx, tp.y - hy
			local d = math.sqrt(dx * dx + dy * dy)
			if d >= 280 and d <= rng then
				local land_n = hb.enemies_in(units, tp.x, tp.y, 260)
				if escape_mode then
					if land_n == 0 then
						local sc = d * 0.01
						if dir_a then
							local cs = (dx * math.cos(dir_a) + dy * math.sin(dir_a)) / d
							sc = cs >= 0.35 and sc + cs * 10 or -999
						end
						if sc > best_sc and not unsafe_at(tp.x, tp.y) and clear_path(tp.x, tp.y, d) then best_sc, best_x, best_y = sc, tp.x, tp.y end
					end
				elseif land_n <= 2 then
					local nx, ny = dx / d, dy / d
					local hits, wsum = 0, 0
					for j = 1, #units do
						local u = units[j]
						local rx, ry = u.x - hx, u.y - hy
						local along = rx * nx + ry * ny
						if along >= 60 and along <= d - 40 then
							local side = math.abs(rx * ny - ry * nx)
							if side <= 220 then hits, wsum = hits + 1, wsum + (u.weight or 1) end
						end
					end
					if hits >= 2 or wsum >= 2.8 then
						local sc = wsum - land_n * 1.5 - d * 0.001
						if sc > best_sc and not unsafe_at(tp.x, tp.y) and clear_path(tp.x, tp.y, d) then best_sc, best_x, best_y = sc, tp.x, tp.y end
					end
				end
			end
		end
	end
	return best_x, best_y
end
function hb.timber(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local ra = hb.find_ab(hero, {"shredder_reactive_armor_dc", "shredder_reactive_armor"}, allow_fn)
	if ra and hb.ready_ok(hero, ra, ctx) and has(hb.ab_beh(ra), B_NO_TARGET) then
		if hb.enemies_in(units, hx, hy, 520) >= 1 then
			return hb.cast_nt(ra, ctx)
		end
	end
	local wd = hb.find_ab(hero, {"shredder_whirling_death_dc", "shredder_whirling_death"}, allow_fn)
	if wd and hb.ready_ok(hero, wd, ctx) then
		if fight.contact_targets(wd, units, hx, hy, 325) >= 1 then
			return hb.cast_nt(wd, ctx)
		end
	end
	local ch_list = {"shredder_chakram", "shredder_chakram_2", "shredder_twisted_chakram"}
	for i = 1, #ch_list do
		local ch = hb.find_ab(hero, {ch_list[i]}, allow_fn)
		if ch and hb.ready_ok(hero, ch, ctx) and NPC.GetMana(hero) - (Ability.GetManaCost(ch) or 0) >= NPC.GetMaxMana(hero) * 0.25 then
			local rng = hb.ab_range(hero, ch, 1200)
			local x, y, sc, hits = fight.best_circle(hx, hy, units, 240, rng, 0.4, ctx.focus)
			if x and (hits >= 2 or sc >= 2.2) then
				return hb.cast_pos(ch, x, y, ctx)
			end
		end
	end
	local tc = hb.find_ab(hero, {"shredder_timber_chain_dc", "shredder_timber_chain"}, allow_fn)
	local gt_tc = GameRules.GetGameTime()
	if gt_tc < (hb.tc_next or -99) - 1 then hb.tc_next = -99 end
	if gt_tc < (hb.tc_esc or -99) - 1 then hb.tc_esc = -99 end
	local escape = ctx.hp < 0.42 and hb.enemies_in(units, hx, hy, 350) >= 2
	if tc and hb.ready_ok(hero, tc, ctx) and (gt_tc >= (hb.tc_next or -99) or (escape and gt_tc >= (hb.tc_esc or -99))) then
		local rng = hb.ab_range(hero, tc, 1050)
		local dz = ctx.danger_fn or rd.shared.danger_at
		if escape then
			local ex, ey, en = 0, 0, 0
			for i = 1, #units do
				if dist(hx, hy, units[i].x, units[i].y) <= 600 then ex, ey, en = ex + units[i].x, ey + units[i].y, en + 1 end
			end
			local tx, ty = hb.find_chain_tree(hx, hy, units, rng, true, en > 0 and math.atan(hy - ey / en, hx - ex / en) or nil, dz)
			if not tx and en > 0 then tx, ty = hb.find_chain_tree(hx, hy, units, rng, true, nil, dz) end
			if tx and en > 0 and not fight.safe_dash(ctx, tx, ty, true) then tx, ty = hb.find_chain_tree(hx, hy, units, rng, true, nil, dz) end
			if tx and fight.safe_dash(ctx, tx, ty, true) then return hb.cast_pos(tc, tx, ty, ctx) end
			hb.tc_next = gt_tc + 0.6
			hb.tc_esc = gt_tc + 0.6
		elseif ctx.hp >= 0.50 and not ctx.kiting then
			local tx, ty = hb.find_chain_tree(hx, hy, units, rng, false, nil, dz)
			if tx and fight.safe_dash(ctx, tx, ty) then return hb.cast_pos(tc, tx, ty, ctx) end
			hb.tc_next = gt_tc + 0.6
		end
	end
	return false
end
function hb.mu_rico(ds, ctx, hx, hy, rng, spirits)
	local speed = special(ds, {"speed"})
	if speed < 100 then speed = 2000 end
	local width = special(ds, {"ricochet_radius_start"})
	if width < 20 then width = 115 end
	local mul = special(ds, {"ricochet_distance_multiplier"})
	local reach = rng * (mul > 0 and mul or 1.5)
	local cast = fight.cast_delay(ds, 0.15)
	local fid = ctx.focus and ctx.focus.npc
	local pool = {}
	for pass = 1, 2 do
		for _, u in ipairs(ctx.units) do
			if #pool < 14 and (hb.eliteu(u) or u.npc == fid) == (pass == 1) and u.npc and u.visible ~= false
				and not (u.attack_only or u.immune) and (u.x - hx) ^ 2 + (u.y - hy) ^ 2 <= (rng + reach) ^ 2 then
				pool[#pool + 1] = u
			end
		end
	end
	local best, bx, by, hits, top = nil, nil, nil, 0, -math.huge
	for _, a in ipairs(pool) do
		local d = dist(hx, hy, a.x, a.y)
		if d <= rng then
			local first = cast + d / speed
			local ax, ay = a.x + (a.vx or 0) * first, a.y + (a.vy or 0) * first
			local base = (hb.eliteu(a) and 1.45 or 0.65) + (a.npc == fid and 0.42 or 0) - d / 4500
			if base > top then best, bx, by, top, hits = a, a.x + (a.x - hx), a.y + (a.y - hy), base, 0 end
			for _, b in ipairs(pool) do
				if b ~= a then
					local lead = math.min(1.25, first + dist(ax, ay, b.x, b.y) / speed)
					local dx, dy = b.x + (b.vx or 0) * lead - ax, b.y + (b.vy or 0) * lead - ay
					local len = math.sqrt(dx * dx + dy * dy)
					if len > 8 and len <= reach then
						dx, dy = dx / len, dy / len
						local score, n = base, 0
						for _, v in ipairs(pool) do
							if v ~= a then
								local tx, ty = v.x - ax, v.y - ay
								local dt = math.min(1.25, first + math.max(0, tx * dx + ty * dy) / speed)
								tx, ty = tx + (v.vx or 0) * dt, ty + (v.vy or 0) * dt
								local along = tx * dx + ty * dy
								if along > 0 and along <= reach and math.abs(tx * dy - ty * dx) <= width then
									n = n + 1
									score = score + (hb.eliteu(v) and (spirits and 4.5 or 2.6) or 1.0)
										+ (v.npc == fid and 0.45 or 0) - along / (reach * 6)
								end
							end
						end
						if score > top then best, bx, by, hits, top = a, a.x + dx * reach, a.y + dy * reach, n, score end
					end
				end
			end
		end
	end
	return best, bx, by, hits
end
function hb.muerta(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local ult = hb.find_ab(hero, {"muerta_pierce_the_veil_dc", "muerta_pierce_the_veil"}, allow_fn)
	if ult and hb.ready_ok(hero, ult, ctx) and not hb.has_mod(hero, "modifier_muerta_pierce_the_veil_buff") then
		local flight = hb.rlc(hero, "veilwalkers_shroud")
		local fr = fighting_range(ctx)
		local alive, heavy, finish, pressure, incoming = 0, 0, false, false, false
		for _, u in ipairs(units) do
			if u.npc and u.visible ~= false and not (u.attack_only or u.immune) and Entity.IsAlive(u.npc) then
				local d = dist(hx, hy, u.x, u.y)
				local on_me = false
				if NPC.GetAttackTarget then
					local okt, tg = pcall(NPC.GetAttackTarget, u.npc)
					on_me = okt and tg == hero
				end
				if d < 360 or (on_me and d <= fr - 130) then pressure = true end
				if on_me and NPC.IsAttacking(u.npc)
					and d <= (NPC.GetAttackRange(u.npc) or 0) + (NPC.GetAttackRangeBonus(u.npc) or 0) + (u.hull or 24) then
					incoming = true
				end
				if d <= fr + 200 then
					alive = alive + 1
					local el = hb.eliteu(u)
					if el or (u.hits_to_kill or 3) > 2 then heavy = heavy + 1 end
					if el and (u.hits_to_kill or 99) <= 5 then finish = true end
				end
			end
		end
		local save = (incoming and ctx.hp < 0.8) or (pressure and (ctx.hp < 0.42 or (flight and ctx.kiting and ctx.hp < 0.55)))
		local sweep = flight and ((finish and alive >= 2) or (alive >= 4 and heavy >= 1))
		if save or (not ctx.kiting and (sweep or (heavy > 0 and precious_ok(ctx) and (heavy >= 2 or ctx.big or alive >= 3)))) then
			return hb.cast_nt(ult, ctx)
		end
	end
	local call = hb.find_ab(hero, {"muerta_the_calling"}, allow_fn)
	if call and hb.ready_ok(hero, call, ctx) then
		local rng = hb.ab_range(hero, call, 700)
		local hunt = hb.rlc(hero, "revenant_charm")
		local x, y, sc, hits = fight.best_circle(hx, hy, units, hunt and 345 or 450, rng, 0.35, ctx.focus)
		if x and (hits >= 2 or sc >= 2.2) and (hunt or hb.future_hits(units, x, y, 450, 0.75) >= math.min(2, hits)) then
			return hb.cast_pos(call, x, y, ctx)
		end
		if hunt then
			local u = fight.best_unit(hx, hy, units, rng + 240, 0, ctx.focus, true)
			if u and hb.eliteu(u) and (u.hits_to_kill or 6) > 2 then
				local dx, dy = u.x + (u.vx or 0) * 0.45 - hx, u.y + (u.vy or 0) * 0.45 - hy
				local k = math.min(1, rng / math.max(1, math.sqrt(dx * dx + dy * dy)))
				return hb.cast_pos(call, hx + dx * k, hy + dy * k, ctx)
			end
		end
	end
	local sb = hb.find_ab(hero, {"muerta_spectral_blast"}, allow_fn)
	if sb and hb.ready_ok(hero, sb, ctx) then
		local rng = hb.ab_range(hero, sb, 650)
		local x, y, sc, hits = fight.best_line(hx, hy, units, 300, rng, 1200, 0.15, ctx.focus)
		if x and hits > 0 and (hits >= 2 or sc >= 2.5 or hb.enemies_in(units, hx, hy, 360) >= 1) then
			return hb.cast_pos(sb, x, y, ctx)
		end
	end
	local ds = hb.find_ab(hero, {"muerta_dead_shot"}, allow_fn)
	if ds and hb.ready_ok(hero, ds, ctx) then
		local beh = hb.ab_beh(ds)
		local rng = hb.ab_range(hero, ds, 1000)
		local spirits = hb.rlc(hero, "restless_round") and call and (Ability.GetLevel(call) or 0) > 0
		local u, bx, by, n = hb.mu_rico(ds, ctx, hx, hy, rng, spirits)
		if u then
			local el = hb.eliteu(u)
			if not el and (u.hits_to_kill or 3) <= 1.05 and n == 0 then return false end
			if hb.rlc(hero, "deadeye_flintlocks") and not spirits and not ctx.big and not ctx.kiting and n < 2 and not el
				and (u.hits_to_kill or 3) <= 2 and dist(hx, hy, u.x, u.y) <= fighting_range(ctx) - 250 then return false end
			if has(beh, B_VECTOR) then
				if dist(u.x, u.y, bx, by) < 2 then bx = u.x + 200 end
				if has(beh, B_UNIT) then return hb.castvt(ds, u.npc, bx, by, ctx) end
				return hb.cast_vec(ds, u.x, u.y, bx, by, ctx)
			elseif has(beh, B_POINT) then
				return hb.cast_pos(ds, u.x, u.y, ctx)
			elseif has(beh, B_UNIT) then
				return hb.cast_tgt(ds, u.npc, ctx)
			end
		end
	end
	return false
end
function hb.hoodwink(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local t = GameRules.GetGameTime()
	local boom = hb.find_ab(hero, {"hoodwink_hunters_boomerang"}, allow_fn)
	if boom and hb.ready_ok(hero, boom, ctx) then
		local rng = hb.ab_range(hero, boom, 900)
		local x, y, sc, hits = fight.best_line(hx, hy, units, 240, rng, 1100, 0.2, ctx.focus)
		if x and hits > 0 and (hits >= 2 or sc >= 2.2 or ctx.big) then
			return hb.cast_pos(boom, x, y, ctx)
		end
	end
	local bw = hb.find_ab(hero, {"hoodwink_bushwhack"}, allow_fn)
	if bw and hb.ready_ok(hero, bw, ctx) then
		local rng = hb.ab_range(hero, bw, 1000)
		local net_s = hb.has_mod(hero, "modifier_item_dark_carnival_relic_bandits_net")
		if hb.acorn_x and (t - hb.acorn_t) <= 3.5 and dist(hx, hy, hb.acorn_x, hb.acorn_y) <= rng then
			if hb.enemies_in(units, hb.acorn_x, hb.acorn_y, 285) >= 1 then
				return hb.cast_pos(bw, hb.acorn_x, hb.acorn_y, ctx)
			end
		end
		if not net_s then
			local x, y, _, hits = fight.best_circle(hx, hy, units, 265, rng, 0.35, ctx.focus)
			if x and (hits >= 2 or (ctx.big and hits >= 1)) and hb.tree_near(x, y, Entity.GetAbsOrigin(hero).z, 265) then
				return hb.cast_pos(bw, x, y, ctx)
			end
		end
		if net_s then
			local x, y, sc, hits = fight.best_circle(hx, hy, units, 265, rng, 0.35, ctx.focus)
			if x and (hits >= 2 or sc >= 2.5) then
				return hb.cast_pos(bw, x, y, ctx)
			end
		end
	end
	local ac = hb.find_ab(hero, {"hoodwink_acorn_shot"}, allow_fn)
	if ac and hb.ready_ok(hero, ac, ctx) then
		local rng = hb.ab_range(hero, ac, 900)
		local x, y, sc, hits = fight.best_circle(hx, hy, units, 300, rng, 0.2, ctx.focus)
		if x and hits > 0 and (hits >= 2 or sc >= 2.0 or ctx.mana >= 0.30) then
			hb.acorn_x, hb.acorn_y, hb.acorn_t = x, y, t
			return hb.cast_pos(ac, x, y, ctx)
		end
	end
	local scur = hb.find_ab(hero, {"hoodwink_scurry"}, allow_fn)
	if scur and hb.ready_ok(hero, scur, ctx) and not hb.has_mod(hero, "modifier_hoodwink_scurry_active") then
		local calt = hb.has_mod(hero, "modifier_item_dark_carnival_relic_conifer_caltrops")
		if ctx.kiting or ctx.hp < 0.65 or hb.enemies_in(units, hx, hy, 400) >= 1 or calt then
			return hb.cast_nt(scur, ctx)
		end
	end
	local dec = hb.find_ab(hero, {"hoodwink_decoy"}, allow_fn)
	if dec and hb.ready_ok(hero, dec, ctx) then
		if ctx.kiting or hb.enemies_in(units, hx, hy, 450) >= 2 then
			return hb.cast_nt(dec, ctx)
		end
	end
	local ss = hb.find_ab(hero, {"hoodwink_sharpshooter"}, allow_fn)
	if ss and hb.ready_ok(hero, ss, ctx) and not ctx.kiting and ctx.hp >= 0.48 and precious_ok(ctx) then
		if hb.enemies_in(units, hx, hy, 460) == 0 and hb.can_channel(ctx, 440) then
			local u = fight.best_unit(hx, hy, units, 2400, 0, ctx.focus, true, nil, true)
			if u and (u.big or u.hero or #units >= 4) then
				return hb.cast_pos(ss, u.x, u.y, ctx)
			end
		end
	end
	return false
end
function hb.sf_cone(ctx, hx, hy, units, range, narrow, wide, speed, near, delay)
	local targets = {}
	for _, u in ipairs(units) do
		if u.visible ~= false and not (u.immune or u.attack_only or u.prio_destroy) and (u.hp or 1) > 0 then
			local x, y = u.x - hx, u.y - hy
			local t = delay + math.sqrt(x * x + y * y) / speed
			x, y = x + (u.vx or 0) * t, y + (u.vy or 0) * t
			local d = math.sqrt(x * x + y * y)
			if d > 0 and d <= range then
				local width = narrow + (wide - narrow) * d / range
				local elite = hb.eliteu(u)
				targets[#targets + 1] = {a = math.atan(y, x), half = math.atan(width / d), elite = elite,
					weight = 1 + (elite and 2 or 0) + (d <= near and 0.6 or 0) + (ctx.focus and u.npc == ctx.focus.npc and 0.2 or 0)}
			end
		end
	end
	local best, n = hb.cone_aim(targets)
	if best then return hx + math.cos(best) * (range - 1), hy + math.sin(best) * (range - 1), n end
end
function hb.sf_kisses(hero, units, ult)
	local hx, hy = origin(hero)
	local range = hb.ab_range(hero, ult, 2400)
	local radius = special(ult, {"impact_radius", "radius"})
	if radius <= 0 then radius = 300 end
	local atk = math.max(1, attack_damage(hero))
	local pack, boss = {}, nil
	for _, u in ipairs(units) do
		if u.npc and u.visible ~= false and not (u.immune or u.attack_only or u.prio_destroy) then
			local hp = math.min(u.hp or math.huge, Entity.GetHealth(u.npc))
			local d = dist(hx, hy, u.x, u.y)
			local lead = math.min(1.05, 0.35 + d / 2600)
			local x, y = u.x + (u.vx or 0) * lead, u.y + (u.vy or 0) * lead
			local ahead = dist(hx, hy, x, y)
			if hp > atk and d >= 620 and ahead >= 620 and ahead <= range then
				local p = {x = x, y = y, vx = 0, vy = 0, hull = u.hull or 24, weight = u.weight or 1}
				pack[#pack + 1] = p
				if u.big and hp > atk * 4 and NPC.IsBoss and NPC.IsBoss(u.npc) then boss = p end
			end
		end
	end
	if #pack >= 5 then
		local x, y, _, hits = fight.best_circle(hx, hy, pack, radius, range, 0)
		if x and hits >= 5 and dist(hx, hy, x, y) >= 620 then return x, y end
	end
	if boss then return boss.x, boss.y end
end
function hb.snapfire(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local shred = hb.find_ab(hero, {"snapfire_lil_shredder", "snapfire_lil_shredder_dc"}, allow_fn)
	if shred and hb.ready_ok(hero, shred, ctx) and not ctx.kiting then
		local spread = hb.rlc(hero, "spread_shooter")
		local reach = fighting_range(ctx) - (spread and 0 or 100)
		local n = hb.future_hits(units, hx, hy, reach, 0.12)
		local useful = not spread or n >= 2
		if spread and n == 1 then
			local atk = attack_damage(hero) * 2
			for _, u in ipairs(units) do
				if dist(u.x, u.y, hx, hy) <= reach and (hb.eliteu(u) or (u.hp or 0) > atk) then
					useful = true
					break
				end
			end
		end
		if n >= 1 and useful then return hb.cast_nt(shred, ctx) end
	end
	if (hb.has_mod(hero, "modifier_snapfire_lil_shredder_buff") or hb.has_mod(hero, "modifier_snapfire_lil_shredder_buff_dc"))
		and not (ctx.hp < 0.58 and hb.rlc(hero, "sugarsnaps")) and not ctx.kiting
		and hb.enemies_in(units, hx, hy, fighting_range(ctx)) >= 1 then
		return false
	end
	local blast = hb.find_ab(hero, {"snapfire_scatterblast", "snapfire_scatterblast_dc"}, allow_fn)
	if blast and hb.ready_ok(hero, blast, ctx) then
		local function kv(name, def)
			local v = special(blast, {name})
			return v > 0 and v or def
		end
		local x, y, hits = hb.blast_cone(ctx, hx, hy, units, hb.ab_range(hero, blast, 800), kv("blast_width_initial", 100),
			kv("blast_width_end", 300), kv("blast_speed", 3000), kv("point_blank_range", 450), fight.cast_delay(blast, 0.2))
		if x then
			local dragon = hb.rlc(hero, "dragon_shells")
			local t = GameRules.GetGameTime()
			local last = dragon and hb.shell
			local hold = false
			if last and last.hero == hero and t >= last.t and t - last.t < 1.10 and not ctx.kiting then
				local sx, sy = x - hx, y - hy
				hold = hits <= last.n and sx * last.dx + sy * last.dy > 0.86 * math.sqrt(sx * sx + sy * sy)
					and hb.future_hits(units, hx, hy, 270, 0.12) == 0
			end
			if not hold then
				local ok, cp, inst = hb.cast_pos(blast, x, y, ctx)
				if ok and dragon then
					local d = math.max(1, dist(x, y, hx, hy))
					hb.shell = {hero = hero, t = t, n = hits, dx = (x - hx) / d, dy = (y - hy) / d}
				end
				return ok, cp, inst
			end
		end
	end
	local cook = hb.find_ab(hero, {"snapfire_firesnap_cookie", "snapfire_firesnap_cookie_dc"}, allow_fn)
	if cook and hb.ready_ok(hero, cook, ctx) then
		local rng = hb.ab_range(hero, cook, 700)
		local sugar = hb.rlc(hero, "sugarsnaps")
		local jump = special(cook, {"jump_horizontal_distance", "jump_distance"})
		if jump <= 0 then jump = 420 end
		if sugar and ctx.hp < 0.58 then
			local fx, fy = hb.hero_forward(hero)
			if fx and hb.enemies_in(units, hx + fx * jump, hy + fy * jump, 280) <= 1 and hb.dashok(ctx, hx + fx * jump, hy + fy * jump, true) and fight.safe_dash(ctx, hx + fx * jump, hy + fy * jump, true) then
				return hb.cast_tgt(cook, hero, ctx)
			end
		end
		local ally = hb.best_ally(hero, rng, sugar and "hurt" or "frontline", units)
		if ally then
			local ax, ay = origin(ally)
			local fx, fy = hb.hero_forward(ally)
			if fx then
				local x, y = ax + fx * jump, ay + fy * jump
				local n, score = hb.future_hits(units, x, y, 300, 0.5)
				if Entity.GetHealth(ally) >= Entity.GetMaxHealth(ally) * 0.45 and (n >= 2 or score >= 2.8) and not hb.unsafe(ctx, x, y) then
					return hb.cast_tgt(cook, ally, ctx)
				end
			end
		end
	end
	local ult = hb.find_ab(hero, {"snapfire_mortimer_kisses", "snapfire_mortimer_kisses_dc"}, allow_fn)
	if ult and hb.ready_ok(hero, ult, ctx) and not ctx.kiting and ctx.hp >= 0.48
		and (precious_ok(ctx) or hb.rlc(hero, "autocannon")) and hb.chanok(ctx, 460) and hb.can_channel(ctx, 460) then
		local x, y = hb.sf_kisses(hero, units, ult)
		if x then return hb.cast_pos(ult, x, y, ctx) end
	end
	return false
end
function hb.techies(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local t = GameRules.GetGameTime()
	local launch = hb.find_ab(hero, {"techies_suicide_launch_dc", "techies_suicide_launch"}, allow_fn)
	if launch and hb.ready_ok(hero, launch, ctx) then
		local mw = hb.medic_windup_t or -99
		if t < mw or t - mw >= 0.35 or ctx.hp < 0.55 then return hb.cast_nt(launch, ctx) end
		return false
	end
	local buff = hb.tazer_buff
	if buff and (t < buff.t or t - buff.t >= buff.dur or not (buff.tgt and Entities.Contains(buff.tgt) and Entity.IsAlive(buff.tgt))) then
		hb.tazer_buff, buff = nil, nil
	end
	local stop = buff and t - buff.t >= 0.1 and hb.find_ab(hero, {"techies_reactive_tazer_stop_dc", "techies_reactive_tazer_stop"}, allow_fn)
	if stop and hb.ready_ok(hero, stop, ctx) then
		local bx, by = origin(buff.tgt)
		local victims, kills = 0, 0
		for _, u in ipairs(units) do
			if dist(bx, by, u.x, u.y) <= buff.r - 10 then
				victims = victims + 1
				if hb.magic_finish(hero, u, buff.dmg, 0.1) then kills = kills + 1 end
			end
		end
		local thp = Entity.GetHealth(buff.tgt) / math.max(1, Entity.GetMaxHealth(buff.tgt))
		if kills > 0 or (thp <= 0.45 and victims >= 2) then
			local ok, cp, inst = hb.cast_nt(stop, ctx)
			if ok then
				hb.tazer_buff = nil
				return ok, cp, inst
			end
		end
	end
	local mad = hb.tmad
	if mad and (t < mad.t or t - mad.t > 90) then hb.tmad, mad = nil, nil end
	if mad and t >= mad.t + mad.cp then
		local btn = hb.find_ab(hero, {"techies_focused_detonate_dc", "techies_focused_detonate"}, allow_fn)
		if btn and hb.ready_ok(hero, btn, ctx) then
			local n_d, el_d = 0, false
			for _, u in ipairs(units) do
				if dist(mad.x, mad.y, u.x, u.y) <= mad.r then
					n_d = n_d + 1
					if u.big or u.hero then el_d = true end
				end
			end
			if n_d >= 2 or el_d then
				local ok, cp, inst = hb.cast_nt(btn, ctx)
				if ok then
					hb.tmad = nil
					return ok, cp, inst
				end
			end
		end
	end
	local tz = hb.find_ab(hero, {"techies_reactive_tazer_dc", "techies_reactive_tazer"}, allow_fn)
	if tz and hb.ready_ok(hero, tz, ctx) then
		local beh = hb.ab_beh(tz)
		if has(beh, B_UNIT) then
			local rng = hb.ab_range(hero, tz, 600)
			local coil = hb.has_mod(hero, "modifier_item_dark_carnival_relic_spare_coil")
			local ally = coil and hb.best_ally(hero, rng, "frontline", units) or hb.aid_target(hero, ctx, rng, 0.72)
			local ahp = ally and (Entity.GetHealth(ally) / math.max(1, Entity.GetMaxHealth(ally))) or 1
			local ally_near = 0
			if ally and coil then
				local ax, ay = origin(ally)
				ally_near = hb.enemies_in(units, ax, ay, 450)
			end
			if ally and (ahp < 0.72 or ally_near >= 2) then
				return hb.tazer_note(tz, ally, t, hb.cast_tgt(tz, ally, ctx))
			elseif ctx.hp < 0.75 or hb.enemies_in(units, hx, hy, 400) >= 1 then
				return hb.tazer_note(tz, hero, t, hb.cast_tgt(tz, hero, ctx))
			end
		elseif has(beh, B_NO_TARGET) and (ctx.hp < 0.75 or hb.enemies_in(units, hx, hy, 400) >= 1) then
			return hb.tazer_note(tz, hero, t, hb.cast_nt(tz, ctx))
		end
	end
	local bomb = hb.find_ab(hero, {"techies_mutually_assured_destruction_dc", "techies_mutually_assured_destruction"}, allow_fn)
	if bomb and hb.ready_ok(hero, bomb, ctx) and has(hb.ab_beh(bomb), B_POINT) and not ctx.kiting and ctx.hp >= 0.56
		and hb.contact(ctx, 250, 0.28) == 0 and not hb.unsafe(ctx, hx, hy) then
		local cp = math.max(0.7, fight.cast_delay(bomb, 1))
		if not (ctx.max_cast_point and cp > ctx.max_cast_point) and not (mad and t < mad.t + mad.cp + 0.35) then
			local delay = special(bomb, {"explosion_delay"})
			local rad = special(bomb, {"radius"})
			local r = math.max(50, (rad > 0 and rad or 400) - 36)
			local x, y, sc, hits = fight.best_circle(hx, hy, units, r, hb.ab_range(hero, bomb, 450), math.max(cp, 1) + (delay > 0 and delay or 1.5), ctx.focus)
			if x and (hits >= 2 or (ctx.big and sc >= 2.0)) then
				local ok, cp2, inst = hb.cast_pos(bomb, x, y, ctx)
				if ok then
					hb.tmad = {t = t, cp = cp, x = x, y = y, r = r}
					return ok, cp2, inst
				end
			end
		end
	end
	local sb = hb.find_ab(hero, {"techies_sticky_bomb"}, allow_fn)
	if sb and hb.ready_ok(hero, sb, ctx) then
		local rng = hb.ab_range(hero, sb, 1000)
		local x, y, sc, hits = fight.best_circle(hx, hy, units, hb.radius(sb, 300), rng, 0.35, ctx.focus)
		if x and (hits >= 1 or sc >= 1.5) then
			return hb.cast_pos(sb, x, y, ctx)
		end
	end
	local lm = hb.find_ab(hero, {"techies_land_mines", "techies_land_mines_dc"}, allow_fn)
	if lm and hb.ready_ok(hero, lm, ctx) then
		local rng = hb.ab_range(hero, lm, 450)
		local x, y = hb.new_zone("mine", ctx, 400, rng, 0.4, 355, 1, math.huge)
		if x then return hb.place("mine", lm, x, y, ctx, 6) end
	end
	local bo = hb.find_ab(hero, {"techies_suicide", "techies_suicide_dc"}, allow_fn)
	local sign = hb.find_ab(hero, {"techies_minefield_sign_dc"}, allow_fn)
	if sign and hb.ready_ok(hero, sign, ctx) and ctx.hp >= 0.58 and hb.can_channel(ctx, 230) then
		local ar = special(sign, {"aura_radius"})
		local n_sg, el_sg = hb.contact(ctx, (ar > 0 and ar or 650) - 55, 0.75)
		if n_sg >= 3 or (el_sg and n_sg >= 1) then return hb.cast_pos(sign, hx, hy, ctx) end
	end
	if bo and hb.ready_ok(hero, bo, ctx) and hb.has_mod(hero, "modifier_item_dark_carnival_relic_medic_spring") then
		local mrng = math.max(hb.ab_range(hero, bo, 1000), 1400 + (NPC.GetCastRangeBonus(hero) or 0))
		local ally = hb.aid_target(hero, ctx, mrng, 0.52)
		local ax, ay = 0, 0
		if ally then ax, ay = origin(ally) end
		if ally and hb.enemies_in(units, ax, ay, 360) > 0 and not hb.unsafe(ctx, ax, ay) then
			local ok, cp, inst = hb.cast_pos(bo, ax, ay, ctx)
			if ok then
				hb.medic_windup_t = t
				return ok, cp, inst
			end
		end
	end
	if bo and hb.ready_ok(hero, bo, ctx) and not ctx.kiting and ctx.hp >= 0.56 then
		local rng = hb.ab_range(hero, bo, 1000)
		local x, y, sc, hits = fight.best_circle(hx, hy, units, 400, rng, 0.75, ctx.focus)
		if x and (hits >= 3 or sc >= 3.5) and not hb.unsafe(ctx, x, y) and fight.safe_dash(ctx, x, y, false, 0.75) then
			local ok, cp, inst = hb.cast_pos(bo, x, y, ctx)
			if ok then hb.medic_windup_t = t end
			return ok, cp, inst
		end
	end
	return false
end
hb.DISPATCH.shredder = hb.timber
hb.DISPATCH.muerta   = hb.muerta
hb.DISPATCH.hoodwink = hb.hoodwink
hb.DISPATCH.snapfire = hb.snapfire
hb.DISPATCH.techies  = hb.techies
do
	local owned = {
		axe = {"axe_counter_helix", "axe_counter_helix_dc"},
		gyrocopter = {"gyrocopter_flak_cannon", "gyrocopter_flak_cannon_dc", "gyrocopter_call_down", "gyrocopter_call_down_dc", "gyrocopter_homing_missile", "gyrocopter_homing_missile_dc", "gyrocopter_rocket_barrage", "gyrocopter_rocket_barrage_dc"},
		kunkka = {"kunkka_torrent", "kunkka_torrent_dc", "kunkka_ghostship", "kunkka_ghostship_dc", "kunkka_tidal_wave", "kunkka_tidal_wave_dc", "kunkka_tidebringer", "kunkka_tidebringer_dc"},
		spirit_breaker = {"spirit_breaker_charge_of_darkness", "spirit_breaker_charge_of_darkness_dc", "spirit_breaker_nether_strike", "spirit_breaker_nether_strike_dc"},
		legion_commander = {"legion_commander_press_the_attack", "legion_commander_press_the_attack_dc", "legion_commander_overwhelming_odds", "legion_commander_overwhelming_odds_dc", "legion_commander_gladiators_unite", "legion_commander_gladiators_unite_dc"},
		mars = {"mars_gods_rebuke", "mars_gods_rebuke_dc"},
		crystal_maiden = {"crystal_maiden_freezing_field", "crystal_maiden_freezing_field_dc", "crystal_maiden_brilliance_aura_dc"},
		sniper = {"sniper_assassinate", "sniper_assassinate_dc", "sniper_shrapnel", "sniper_shrapnel_dc"},
		shredder = {"shredder_whirling_death", "shredder_whirling_death_dc", "shredder_chakram", "shredder_chakram_2", "shredder_twisted_chakram"},
	}
	fight.hb_owned = {}
	for k, list in pairs(owned) do
		if hb.DISPATCH[k] then
			for _, n in ipairs(list) do fight.hb_owned[n] = true end
		end
	end
end
function fight.chain_escape_tree(hx, hy, units, rng, dir_a)
	local gt = GameRules.GetGameTime()
	if gt < (hb.tc_next or -99) - 1 then hb.tc_next = -99 end
	if gt < (hb.tc_next or -99) then return nil, nil end
	local x, y = hb.find_chain_tree(hx, hy, units, rng, true, dir_a, rd.shared.danger_at)
	if not x then hb.tc_next = gt + 0.6 end
	return x, y
end
end

return fight
end


