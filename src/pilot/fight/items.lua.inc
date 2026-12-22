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
			s.vx, s.vy, s.raw_x, s.raw_y, s.steady, s.settle_until = 0, 0, nil, nil, nil, now + 0.18
		elseif dt < 0.6 then
			local rvx, rvy = (pos.x - s.x) / dt, (pos.y - s.y) / dt
			local ax, ay = s.raw_x or 0, s.raw_y or 0
			if not s.steady or (rvx - ax) ^ 2 + (rvy - ay) ^ 2 > math.max(4225, 0.20 * (rvx * rvx + rvy * rvy)) then s.steady = now end
			s.raw_x, s.raw_y = rvx, rvy
			s.vx = s.vx * 0.4 + rvx * 0.6
			s.vy = s.vy * 0.4 + rvy * 0.6
		else
			s.vx, s.vy = 0, 0
			s.raw_x, s.raw_y, s.steady = nil, nil, nil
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

function fight.spell_setting(name)
	if name == "sniper_take_aim_dc" or name == "sniper_take_aim" then return "opt_in:sniper_take_aim", 0 end
	return "spell:" .. name, 1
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
		local key, default = fight.spell_setting(nm)
		local ok, r = pcall(Config.ReadInt, "dc_combo", key, default)
		if ok and r ~= nil then v = r ~= 0 else v = default == 1 end
		c[nm] = v
	end
	return v
end

function fight.ward_radius()
	local kv = __require("assets.dc_hazard").KV_ABILITIES.dark_carnival_pugna_automaton_summon_wards
	return kv and kv.r or 1400
end

function fight.nether_ward(hero, caster, ab)
	caster = caster or hero
	if not caster or not Entity.IsEntity(caster) or not Entity.IsAlive(caster) then return false end
	local cost
	if ab then
		cost = Ability.GetManaCost(ab) or 0
		if cost <= 0 or (Ability.GetName(ab) or ""):find("^item_") then return false end
	end
	local f = cur_frame()
	local wards = _wc.wards
	if not f or _wc.ward_f ~= f or _wc.ward_hero ~= hero then
		wards = nil
		local team = Entity.GetTeamNum(hero)
		for _, n in ipairs(fight.world()) do
			if n ~= hero and Entity.IsEntity(n) and Entity.IsAlive(n) and not Entity.IsDormant(n)
				and NPC.GetUnitName(n) == "npc_dota_pugna_nether_ward" and Entity.GetTeamNum(n) ~= team then
				wards = wards or {}
				wards[#wards + 1] = n
			end
		end
		_wc.wards, _wc.ward_f, _wc.ward_hero = wards, f, hero
	end
	if not wards then return false end
	local p = Entity.GetAbsOrigin(caster)
	if not p then return false end
	local r = fight.ward_radius()
	local count, near, best = 0, nil, math.huge
	for _, n in ipairs(wards) do
		if Entity.IsEntity(n) and Entity.IsAlive(n) and not Entity.IsDormant(n) and (Entity.GetHealth(n) or 0) > 0
			and not NPC.IsWaitingToSpawn(n) and not NPC.HasState(n, OUT_OF_GAME) then
			local q = Entity.GetAbsOrigin(n)
			if q then
				local ds = (p.x - q.x) ^ 2 + (p.y - q.y) ^ 2
				if ds <= r * r then
					count = count + 1
					if ds < best then near, best = n, ds end
				end
			end
		end
	end
	if not near then return false end
	if not ab then return true, near, count end
	local mr = NPC.GetMagicalArmorValue and NPC.GetMagicalArmorValue(caster)
	if type(mr) ~= "number" or mr > 1 or mr < -1 then mr = 0.25 end
	local response = math.min(2, count) * (123 + cost) * (1 - mr)
	return response >= (Entity.GetHealth(caster) or 0), near, count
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

function fight.spire_blocked(hero, npc, now_t, hold)
	if not (NPC.HasModifier(npc, "modifier_lich_frost_shield")
		or NPC.HasModifier(npc, "modifier_dark_carnival_lich_automaton_lich_frost_shield")) then return false end
	if not NPC.IsRanged(hero) then return true end
	local hull = NPC.GetHullRadius(hero) or 24
	local reach = (NPC.GetAttackRange(hero) or 0) + (NPC.GetAttackRangeBonus(hero) or 0) + hull + math.min(32, NPC.GetHullRadius(npc) or 24) - 9
	local p = Entity.GetAbsOrigin(hero)
	local x, y, vx, vy = motion(npc, nil, now_t)
	local dx, dy = x - p.x, y - p.y
	local d = math.sqrt(dx * dx + dy * dy)
	local lock = math.max(0.35, hold or 0.46)
	local lt = math.max(0, math.min(lock, -(dx * vx + dy * vy) / math.max(1, vx * vx + vy * vy)))
	local pad = 400 + hull + 26
	return d > reach or d < pad + 75 * lock or (dx + vx * lt) ^ 2 + (dy + vy * lt) ^ 2 < pad * pad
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

