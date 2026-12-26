local ORDER = {
	"axe", "largo", "shredder", "sniper", "gyrocopter", "crystal_maiden", "legion_commander", "lina", "troll_warlord",
	"mirana", "kunkka", "ursa", "mars", "windrunner", "dark_seer", "hoodwink", "venomancer", "snapfire",
	"void_spirit", "muerta", "keeper_of_the_light", "spirit_breaker", "techies", "marci", "kez",
	"dazzle", "oracle", "arc_warden", "invoker",
	"bex", "dawnbreaker",
}

local COLLECTION_SOUVENIRS = {
	arc_warden = {"flux_repulsor", "double_bubble", "blastfire_wraith", "attunement_core"},
	axe = {"raging_rotor", "red_mist_war_drum", "executioners_whetstone", "bloody_stew"},
	bex = {"bloated_bilesac", "fertile_wraps", "curse_whistle", "engorgers_orb"},
	crystal_maiden = {"frosty_locket", "miniature_igloo", "chilling_cane", "arctic_coat"},
	dark_seer = {"damathryx_belt", "quantum_knuckles", "ishkafels_kaleidoscope", "pocket_mirror"},
	dawnbreaker = {"gleaming_hammer", "sunward_armor", "pulsar_explosion", "solar_battery"},
	dazzle = {"dezun_charm", "gravediggers_cloak", "hexbloom_orchid", "nothl_sigil"},
	gyrocopter = {"rocket_rig", "aviators_radio", "napalm_array", "wingmans_badge"},
	hoodwink = {"seed_repeater", "bandits_net", "conifer_caltrops", "squirrel_scope"},
	invoker = {"frostbound_compass", "resounding_gong", "emberfall_gauntlets", "meteoric_lodestone", "solar_mirror"},
	keeper_of_the_light = {"celestial_saddle", "sanctified_shroud", "prayer_beads", "wizards_staff"},
	kez = {"adepts_talon", "kraws_old_faithful", "resonant_uchigatana", "shadowhawks_charm"},
	kunkka = {"sea_legs", "captains_wheel", "claddish_cutlass", "tiny_boat"},
	largo = {"bottomless_gullet", "frogling_flippers", "swan_song_score", "stomping_metronome"},
	legion_commander = {"pyrebrand", "bronze_legion_emblem", "stonehall_gauntlet", "commanders_warhorn"},
	lina = {"dancing_dragon", "brightest_core", "smoldering_soul", "splintered_bolt"},
	marci = {"porters_gauntlets", "springstep_boots", "royal_escort_sash", "tempest_wraps"},
	mars = {"boomstick", "total_rebuke", "legion_standard", "colosseum"},
	mirana = {"starcallers_sight", "moonlit_fletching", "moonstrider_saddle", "sunburst_quiver"},
	muerta = {"revenant_charm", "deadeye_flintlocks", "restless_round", "veilwalkers_shroud"},
	oracle = {"wheel_of_fortune", "fatespinners_threads", "pyromancers_flint", "false_prophets_manuscripts"},
	shredder = {"warped_saw", "barbed_plate", "whirlwind_rig", "lifeline_chain"},
	snapfire = {"spread_shooter", "sugarsnaps", "autocannon", "dragon_shells"},
	sniper = {"drum_magazine", "sawed_off_barrel", "training_scope", "flak_bombs"},
	spirit_breaker = {"frenzied_whistle", "imperators_regalia", "heavy_dice", "planeshifting_gauntlets"},
	techies = {"medic_spring", "spare_coil", "cluster_charge", "bombastic_ordnance"},
	troll_warlord = {"trick_hatchets", "berserkers_kit", "rage_band", "hypnotic_salts"},
	ursa = {"rampage_paws", "bear_scouts_sash", "dirty_claws", "sharp_shredders"},
	venomancer = {"miasma_fang", "serpent_locket", "nesting_urn", "spiteblood_gland"},
	void_spirit = {"dimensional_blade", "rift_aid_kit", "reverberating_gloves", "aether_echoes"},
	windrunner = {"sunbreeze_twine", "behemoths_sinew", "bladed_fletchettes", "scattering_prism"},
}

local RELIC_FITS = {
	item_dc_apex = {axe = true, legion_commander = true, gyrocopter = true, ursa = true, invoker = true},
	item_dc_arcanists_armor = {largo = true, oracle = true, dazzle = true, dark_seer = true, keeper_of_the_light = true},
	item_dc_vermillion_robe = {axe = true, shredder = true, dark_seer = true, mars = true, bex = true},
	item_dc_vindicators_axe = {troll_warlord = true, ursa = true, legion_commander = true, marci = true},
	item_dc_trickster_cloak = {oracle = true, dazzle = true, largo = true, keeper_of_the_light = true},
	item_dc_vambrace = {axe = true, mars = true, dawnbreaker = true, spirit_breaker = true},
	item_dc_force_boots = {crystal_maiden = true, oracle = true, dazzle = true, techies = true, sniper = true},
	item_dc_minotaur_horn = {axe = true, mars = true, shredder = true, spirit_breaker = true},
	item_dc_penta_edged_sword = {kunkka = true, legion_commander = true, dawnbreaker = true, kez = true, ursa = true},
	item_dc_princes_knife = {hoodwink = true, windrunner = true, sniper = true, gyrocopter = true},
	item_dc_elven_tunic = {muerta = true, windrunner = true, gyrocopter = true, mirana = true, troll_warlord = true},
	item_dc_khanda = {lina = true, sniper = true, mirana = true, arc_warden = true},
	item_necronomicon_4 = {largo = true, venomancer = true, invoker = true, oracle = true, dark_seer = true},
	item_dc_devils_will = {techies = true, void_spirit = true, lina = true, oracle = true, invoker = true},
}

local TICKET_WORLD = {11, 12}
local TICKET_REWARDS = {
	[1] = {
		gyrocopter = {1, 7, 9}, crystal_maiden = {2, 1, 1}, shredder = {1, 10, 1}, legion_commander = {5, 5, 11},
		lina = {2, 2, 4}, axe = {8, 7, 7}, sniper = {8, 8, 7}, mirana = {9, 5, 6}, kunkka = {7, 5, 5},
		dark_seer = {3, 3, 8}, hoodwink = {1, 6, 2}, troll_warlord = {4, 5, 7}, venomancer = {11, 11, 10},
		snapfire = {6, 9, 1}, void_spirit = {8, 3, 3}, muerta = {11, 11, 11}, ursa = {5, 9, 6}, mars = {5, 7, 5},
		windrunner = {8, 7, 9}, keeper_of_the_light = {9, 9, 9}, spirit_breaker = {10, 7, 10}, techies = {1, 1, 11},
		marci = {8, 7, 7}, kez = {7, 7, 5}, dazzle = {9, 6, 6}, oracle = {3, 3, 3}, arc_warden = {6, 9, 6},
		invoker = {2, 2, 4}, largo = {9, 3, 9}, bex = {9, 11, 6}, dawnbreaker = {1, 7, 9},
	},
	[2] = {
		gyrocopter = {3, 9, 10}, crystal_maiden = {1, 5, 6}, shredder = {7, 8, 3}, legion_commander = {4, 4, 3},
		lina = {6, 7, 9}, axe = {10, 10, 3}, sniper = {4, 4, 9}, mirana = {8, 8, 3}, kunkka = {7, 10, 11},
		dark_seer = {2, 2, 11}, hoodwink = {1, 5, 8}, troll_warlord = {3, 6, 7}, venomancer = {1, 1, 6},
		snapfire = {1, 1, 9}, void_spirit = {11, 6, 11}, muerta = {10, 10, 8}, ursa = {1, 1, 3}, mars = {3, 3, 4},
		windrunner = {9, 1, 3}, keeper_of_the_light = {9, 9, 11}, spirit_breaker = {3, 3, 3}, techies = {7, 7, 9},
		marci = {3, 9, 1}, kez = {4, 3, 6}, dazzle = {2, 2, 10}, oracle = {2, 2, 11}, arc_warden = {11, 11, 6},
		invoker = {6, 6, 11}, largo = {9, 6, 1}, bex = {8, 11, 10}, dawnbreaker = {9, 9, 10},
	},
}

local GS = (Enum and Enum.GameState) or {}
local STATE_HERO_SELECTION = GS.DOTA_GAMERULES_STATE_HERO_SELECTION or 2
local STATE_STRATEGY = GS.DOTA_GAMERULES_STATE_STRATEGY_TIME or 3
local STATE_GAME_IN_PROGRESS = GS.DOTA_GAMERULES_STATE_GAME_IN_PROGRESS or 5
local STATE_POST_GAME = GS.DOTA_GAMERULES_STATE_POST_GAME or 6

do
	local list = {}
	for _, name in ipairs(ORDER) do
		list[#list + 1] = {name, "panorama/images/heroes/icons/npc_dota_hero_" .. name .. "_png.vtex_c", true}
	end
	ui.heroes = pick_group:Find("Heroes") or pick_group:MultiSelect("Heroes", list, false)
	ui.heroes:Icon("\u{f0c0}")
	ui.heroes:ForceLocalization(S.heroes)
	ui.heroes:ToolTip(__tipwrap(S.heroes_tip))
end

local gc = {
	account = nil,
	known = false,
	level = 0, cogs = 0,
	unlocked = {},
	pending = nil,
	pending_since = 0,
	saved = false,
	asked_at = -100,
}

local pick = {tried = {}, current = nil, since = 0, done = false, ready_sent = false, ready_at = 0}
local post = {saw_in_progress = false, end_seen_at = nil, next_dc = 0, tries = 0}

local function now() return os.clock() end

local function json_encode(tbl)
	if not JSON_MOD then return nil end
	if type(JSON_MOD.encode) == "function" then
		local ok, res = pcall(JSON_MOD.encode, JSON_MOD, tbl)
		if ok and type(res) == "string" then return res end
		local ok2, res2 = pcall(JSON_MOD.encode, tbl)
		if ok2 and type(res2) == "string" then return res2 end
	end
	return nil
end

local function json_decode(str)
	if not (JSON_MOD and type(str) == "string" and str ~= "") then return nil end
	if type(JSON_MOD.decode) == "function" then
		local ok, res = pcall(JSON_MOD.decode, JSON_MOD, str)
		if ok and type(res) == "table" then return res end
		local ok2, res2 = pcall(JSON_MOD.decode, str)
		if ok2 and type(res2) == "table" then return res2 end
	end
	return nil
end

local function account_id(force)
	local id, epoch = ACH.load(force)
	if gc.account_epoch ~= epoch then
		gc.account, gc.account_epoch = id, epoch
		gc.known, gc.saved, gc.pending, gc.points_at = false, false, nil, nil
		gc.level, gc.cogs, gc.spent, gc.unlocked = 0, 0, 0, {}
		gc.asked_at = -100
	end
	return id
end

local function send_gc(name, body, msg_type, reply)
	if not (protobuf and protobuf.encodeFromJSON and GC and GC.SendMessage) then return false end
	local payload = json_encode(body)
	if not payload then return false end
	local ok, request = pcall(protobuf.encodeFromJSON, name, payload)
	if not (ok and request and request.binary) then return false end
	local ok_s = pcall(GC.SendMessage, request.binary, msg_type, request.size)
	if not ok_s then return false end
	gc.pending, gc.pending_since = reply, now()
	if reply ~= MSG.points_reply then gc.buy_at = now() end
	gc.sent_at = os.time()
	return true
end

local function ask_event_points()
	local account = account_id(true)
	if not account then return end
	gc.asked_at = now()
	send_gc("CMsgDOTAGetEventPoints", {event_id = EVENT_ID, account_id = account}, MSG.points, MSG.points_reply)
end

__require("assets.dc_shared").ach_ask_points = function()
	if gc.pending and now() - (gc.pending_since or 0) < 6 then return end
	ask_event_points()
end

local function is_unlocked(name)
	local hero = HEROES[name]
	if not hero then return false end
	if not hero.unlock then return true end
	account_id()
	if not gc.known then return true end
	return gc.unlocked[hero.unlock] == true
end

local HERO_PLAN = __require("assets.dc_hero_plan")

local function pick_mode()
	return ui.priority:Get()
end

local function diff5_active()
	local mode = pick_mode()
	return mode == 1 or mode == 7
end

local function teammate_picked_ids()
	local taken = {}
	local lp = Players.GetLocal()
	local ok_all, plist = pcall(Players.GetAll)
	if ok_all and type(plist) == "table" then
		for _, p in ipairs(plist) do
			if p ~= lp then
				local ok_td, td = pcall(Player.GetTeamData, p)
				local hid = ok_td and td and tonumber(td.selected_hero_id) or 0
				if hid > 0 then taken[hid] = true end
			end
		end
	end
	return taken
end

local relic_fit = {}
local function fit_for(hero)
	if relic_fit[hero] then return relic_fit[hero] end
	local paths = {}
	for _, name in ipairs((HERO_PLAN[hero] or {}).items or {}) do
		if ACH.ACH_RELICS[name] then paths[name] = 12 end
	end
	for name, heroes in pairs(RELIC_FITS) do
		if heroes[hero] and not paths[name] and ACH.ACH_RELICS[name] then paths[name] = 4 end
	end
	if hero == "largo" or hero == "venomancer" or hero == "snapfire" then
		paths.item_slippers_of_the_abyss, paths.item_dc_vindicators_axe = nil, nil
	end
	relic_fit[hero] = paths
	return paths
end

local function souvenir_unlocked(name)
	local hero = HEROES[name]
	if not hero then return false end
	if not hero.unlock or gc.known then return is_unlocked(name) end
	return (tonumber((ACH.gc_actions or {})[tostring(hero.unlock)]) or 0) > 0
end

local function collection_order(names, mode)
	if mode < 4 or mode > 6 then return names end
	local ages, rank, locked = {}, {}, 0
	for i, n in ipairs(ACH.collection_recent or {}) do ages[n] = i end
	for i, hero in ipairs(names) do
		local unique, rel, score = 0, 0, 0
		if mode ~= 5 then
			for _, key in ipairs(COLLECTION_SOUVENIRS[hero] or {}) do
				if not ACH.has_souvenir(key) then unique = unique + 1 end
			end
		end
		if mode ~= 4 and not ACH.relics_done() then
			for name, w in pairs(fit_for(hero)) do
				if not ACH.has_relic(name) then rel, score = rel + 1, score + w end
			end
		end
		if mode ~= 4 or (unique > 0 and souvenir_unlocked(hero)) then
			rank[#rank + 1] = {hero = hero, index = i, age = ages[hero] or 32, unique = unique, relics = rel,
				score = unique * 8 + score, goals = (unique > 0 and 1 or 0) + (rel > 0 and 1 or 0)}
		elseif unique > 0 then
			locked = locked + 1
		end
	end
	table.sort(rank, function(a, b)
		if (a.goals > 0) ~= (b.goals > 0) then return a.goals > 0 end
		if (a.unique > 0) ~= (b.unique > 0) then return a.unique > 0 end
		if a.age ~= b.age then return a.age > b.age end
		if a.goals ~= b.goals then return a.goals > b.goals end
		if a.score ~= b.score then return a.score > b.score end
		return a.index < b.index
	end)
	local out = {}
	for i, r in ipairs(rank) do out[i] = r.hero end
	return out, rank, locked
end

local tickets = {}

local function ticket_request()
	if not (ui.farm:Get() and ui.auto_pick:Get()) then return false end
	local world = TICKET_WORLD[gc.season or 0]
	local account = account_id()
	if not (world and account and protobuf and protobuf.encodeFromJSON and GC and GC.SendMessage) then return false end
	local t = now()
	if tickets.account ~= account or tickets.world ~= world then
		tickets.account, tickets.world, tickets.count, tickets.done, tickets.counts, tickets.due = account, world, 0, false, nil, 0
	end
	if tickets.done or tickets.count >= 3 or t < tickets.due then return false end
	tickets.count, tickets.due = tickets.count + 1, t + 3
	if tickets.count == 1 then tickets.first_at = t end
	local payload = json_encode({overworld_id = world})
	if not payload then return false end
	local ok, req = pcall(protobuf.encodeFromJSON, "CMsgClientToGCOverworldGetUserData", payload)
	if not (ok and req and req.binary) then return false end
	local ok_s = pcall(GC.SendMessage, req.binary, 8944, req.size)
	return ok_s
end

