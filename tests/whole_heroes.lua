local f = assert(io.open(assert(arg[1]), "rb"))
local bytes = string.dump(assert(load(f:read("a"), "=carnival_pilot", "t")))
f:close()
local w = assert(io.open("tests/whole_bundle.lua", "rb"))
local base, cuts = w:read("a"):gsub('\ncheck%("every callback runs in the camp.*$', "\n")
w:close()
assert(cuts == 1, "tests/whole_bundle.lua no longer has the checks this file cuts off")
base = base .. [[
function _G.whole_room(enc)
	return panel("DotaHud", "Panel", nil, {panel("CustomUIRoot", "Panel", nil, {panel("DarkCarnivalGameHUD", "Panel", {cls = {[enc] = true}}, {
		panel("StageObjectiveList", "Panel", nil, {panel("", "Panel", {cls = {DarkCarnival_StageObjective_Survive = true}})}),
	})})})
end
]]

local KITS = {
	arc_warden = "r flux_dc:t magnetic_field_dc:p spark_wraith_dc:p runic_infusion:x tempest_double_dc:p summon_runes_dc:n",
	axe = "m berserkers_call_dc:n battle_hunger_dc:t counter_helix_dc:x culling_blade_dc:t one_man_army:x",
	bex = "r eldritch_grasp:p cosmic_horrors:p howling_mass:n shriek_dc:n shriek_stop:n engorge:t",
	bristleback = "m viscous_nasal_goo:t quill_spray:n bristleback:x hairball:p warpath:x prickly:x",
	crystal_maiden = "r crystal_nova_dc:p frostbite_dc:t brilliance_aura_dc:x crystal_clone_dc:p glacial_guard:x freezing_field_dc:n freezing_field_stop_dc:n",
	dark_seer = "m vacuum_dc:p ion_shell_dc:t surge_dc:t normal_punch:x aggrandize:x wall_of_replica_dc:p",
	dawnbreaker = "m fire_wreath_dc:p celestial_hammer_dc:p luminosity_dc:x converge:n break_of_dawn:x solar_guardian_dc:p land:n",
	dazzle = "r poison_touch_dc:t shallow_grave_dc:t shadow_wave_dc:t innate_weave:x nothl_projection_dc:p nothl_projection_end_dc:n",
	disruptor = "r thunder_strike:t glimpse:t kinetic_field:p kinetic_fence:p electromagnetic_repulsion:x static_storm:p",
	gyrocopter = "r rocket_barrage_dc:n homing_missile_dc:t flak_cannon_dc:n afterburner:x side_gunner_spawn_ability:x call_down_dc:p",
	hoodwink = "r acorn_shot:t bushwhack:p scurry:n decoy:n hunters_boomerang:t sharpshooter:p sharpshooter_release_dc:n mistwoods_wayfarer:x",
	invoker = "r quas:n wex:n exort:n empty1:x empty2:x invoke_dc:n cold_snap:t ghost_walk:n tornado:p emp:p alacrity:t chaos_meteor:p sun_strike:p forge_spirit:n ice_wall:n deafening_blast:p",
	juggernaut = "m blade_fury:n healing_ward:p blade_dance:x swift_slash:t bladeform:x omni_slash:t",
	keeper_of_the_light = "r illuminate_dc:p blinding_light:p chakra_magic_dc:t radiant_bind_dc:t will_o_wisp:p spirit_form_dc:n illuminate_end:n bright_speed:x recall:t spirit_form_illuminate_dc:p",
	kez = "m echo_slash:n grappling_claw_dc:t kazurai_katana:t switch_weapons:n raptor_dance_dc:n falcon_rush:n talon_toss:t shodo_sai:p ravens_veil_dc:n shodo_sai_parry_cancel:n echo_slash_falcon_rush:n",
	kunkka = "m torrent_dc:p tidebringer_dc:t x_marks_the_spot_dc:t admirals_rum:x tidal_wave_dc:p ghostship_dc:p return:n torrent_storm_dc:p",
	largo = "m catchy_lick:t frogstomp:p croak_of_genius:t encore:x amphibian_rhapsody:g song_fight_song:n song_double_time:n song_good_vibrations:n",
	legion_commander = "m overwhelming_odds_dc:n press_the_attack_dc:t moment_of_courage_dc:x outfight_them:x duel_dc:t gladiators_unite_dc:n",
	lich = "r frost_nova:t frost_shield:t sinister_gaze:t ice_spire:p death_charge:t chain_frost:t",
	lina = "r dragon_slave_dc:t light_strike_array_dc:p fiery_soul_dc:x flame_cloak:n slow_burn:x laguna_blade_dc:t",
	marci = "m grapple_dc:t companion_run_dc:t bodyguard_dc:t special_delivery_dc:n unleash_dc:n rebound:t grapple_throw_dc:p",
	mars = "m spear_dc:p gods_rebuke_dc:p bulwark_dc:p dauntless:x arena_of_blood_dc:p",
	medusa = "r split_shot:g mystic_snake:t gorgon_grasp:p cold_blooded:x mana_shield:x stone_gaze:n",
	mirana = "r starfall_dc:n arrow_dc:p leap_dc:n celestial_quiver:t invis:n solar_flare_dc:n",
	muerta = "r dead_shot_dc:t the_calling:p gunslinger:g spectral_slug:t pierce_the_veil_dc:n supernatural:x",
	ogre_magi = "m fireblast:t ignite:t bloodlust:t unrefined_fireblast:t smash:t dumb_luck:x multicast:x",
	oracle = "r fortunes_end_dc:t fates_edict_dc:t purifying_flames_dc:t rain_of_destiny_dc:p diviners_deck:x false_promise_dc:t prognosticate:x",
	phantom_assassin = "m stifling_dagger:t phantom_strike:t blur:n fan_of_knives:n immaterial:x coup_de_grace:x",
	shredder = "m whirling_death_dc:n timber_chain_dc:p reactive_armor_dc:x flamethrower_dc:n chakram:p return_chakram:n exposure_therapy:x chakram_2:p return_chakram_2:n twisted_chakram:p return_twisted_chakram:n",
	skywrath_mage = "r arcane_bolt:t concussive_shot:n ancient_seal:t shield_of_the_scion:x mystic_flare:p",
	slark = "m dark_pact:n pounce:n saltwater_shiv:t depth_shroud:p essence_shift:x shadow_dance:n",
	snapfire = "r scatterblast_dc:p firesnap_cookie_dc:t lil_shredder_dc:n gobble_up:t spit_creep:p mortimer_kisses_dc:p boomstick:x",
	sniper = "r shrapnel_dc:p headshot_dc:x take_aim_dc:n concussive_grenade_dc:p keen_scope:x assassinate_dc:t",
	spirit_breaker = "m charge_of_darkness_dc:t bulldoze_dc:n greater_bash:x planar_pocket_dc:t bull_rush:x nether_strike_dc:t",
	sven = "m storm_bolt:t great_cleave:x warcry:n gods_strength:n wrath_of_god:x",
	techies = "r sticky_bomb_dc:p reactive_tazer_dc:t suicide_dc:p mutually_assured_destruction_dc:x minefield_sign_dc:p land_mines_dc:p reactive_tazer_stop_dc:n focused_detonate_dc:n suicide_launch_dc:n",
	troll_warlord = "r switch_stance:g whirling_axes_ranged_dc:t whirling_axes_melee_dc:n fervor:x berserkers_rage:x battle_trance_dc:n",
	ursa = "m earthshock_dc:n overpower:n fury_swipes_dc:x maul:x enrage_dc:n",
	venomancer = "r venomous_gale:p snakebite:t plague_ward:p poison_sting:x noxious_plague:t",
	void_spirit = "m aether_remnant_dc:p dissimilate_dc:n resonant_pulse_dc:n intrinsic_edge:x astral_step_dc:p",
	weaver = "r the_swarm:p shukuchi:n geminate_attack:t time_lapse:n threads_of_fate:x",
	windrunner = "r shackleshot_dc:t powershot_dc:p windrun_dc:n gale_force_dc:p focusfire_cancel_dc:g focusfire_dc:t tailwind:x",
	witch_doctor = "r paralyzing_cask:t voodoo_restoration:g maledict:p voodoo_switcheroo:n gris_gris:x death_ward:p",
	zuus = "r arc_lightning:t lightning_bolt:t heavenly_jump:n cloud:p lightning_hands:g thundergods_wrath:n static_field:x",
}
local ROOT = "Miscellaneous|Other|Dark Carnival|"
local ENEMY = {"npc_dota_giga_melee_clown", "npc_dota_ranged_clown", "npc_dota_sven_automaton"}

local extend
local compile = load
load(base, "whole_bundle", "t", setmetatable({load = function(_, name, _, env) extend(env) return compile(bytes, name, "b", env) end}, {__index = _G, __newindex = _G}))()

local function fight(key)
	local kit, S = {}, {orders = {}, units = {}, now = 0, ui = nil}
	local ranged
	for word in KITS[key]:gmatch("%S+") do
		local name, kind = word:match("^(.+):(%a)$")
		if name then kit[#kit + 1] = {name = name:sub(1, 1) == "=" and name:sub(2) or key .. "_" .. name, kind = kind, idx = 100 + #kit, ability = true, cd = 0, slot = #kit}
		else ranged = word == "r" end
	end
	local hero, W
	local function gap(a, b) return math.sqrt((a.x - b.x) ^ 2 + (a.y - b.y) ^ 2) end
	local function near(pos, r, team, kind, me)
		local out = {}
		for _, u in ipairs(S.units) do
			if u.hp > 0 and u ~= me and gap(u.pos, pos) <= r and (kind == 2 or (u.team == team) == (kind == 1)) then out[#out + 1] = u end
		end
		return out
	end
	extend = function(env)
		local U, B, T = env.Enum.UnitOrder, env.Enum.AbilityBehavior, env.Enum.TeamType
		T.TEAM_ENEMY, T.TEAM_FRIEND, T.TEAM_BOTH = 0, 1, 2
		local BEH = {x = B.DOTA_ABILITY_BEHAVIOR_PASSIVE, g = B.DOTA_ABILITY_BEHAVIOR_TOGGLE | B.DOTA_ABILITY_BEHAVIOR_NO_TARGET, t = B.DOTA_ABILITY_BEHAVIOR_UNIT_TARGET, p = B.DOTA_ABILITY_BEHAVIOR_POINT, n = B.DOTA_ABILITY_BEHAVIOR_NO_TARGET}
		local function order(kind, target, pos, ab)
			S.orders[#S.orders + 1] = kind
			if kind == "cast" then
				ab.cd = S.now + 4
				for _, u in ipairs(target and target.team == 3 and {target} or near(pos or hero.pos, 300, 2, 0)) do u.hp = u.hp - 60 end
			elseif kind == "attack" and target then
				if gap(hero.pos, target.pos) <= hero.range + 50 then target.hp = target.hp - 25 else pos = target.pos end
			end
			if (kind == "move" or kind == "attack") and pos then
				local d = gap(hero.pos, pos)
				local k = d > 0 and math.min(1, 45 / d) or 0
				hero.pos = hero.pos + (pos - hero.pos) * k
			end
		end
		local function put(t, more) for k, v in pairs(more) do t[k] = v end end
		put(env.Entity, {
			GetUnitsInRadius = function(e, r, kind) return near(e.pos, r, e.team, kind or 0, e) end, GetHeroesInRadius = function(e, r, kind) return kind == 1 and e ~= hero and {hero} or {} end,
			GetRotation = function(e) return setmetatable({x = 0, y = e.yaw or 0, z = 0, GetForward = function(a) return env.Vector(math.cos(math.rad(a.y)), math.sin(math.rad(a.y)), 0) end}, getmetatable(env.Vector())) end,
			IsNPC = function(e) return e.hp ~= nil and e.ability == nil end, IsAbility = function(e) return e.ability == true end,
		})
		put(env.NPCs, {GetAll = function() return S.units end, Count = function() return #S.units end, InRadius = function(p, r, team, kind) return near(p, r, team, kind or 0) end})
		put(env.NPC, {
			GetAbilityByIndex = function(e, i) return e == hero and kit[i + 1] or nil end, GetAbility = function(e, n) for _, a in ipairs(e == hero and kit or {}) do if a.name == n then return a end end end,
			IsRanged = function(e) return e.range and e.range > 200 end, GetAttackRange = function(e) return e.range or 150 end,
			MoveTo = function(_, pos) order("move", nil, pos) end,
		})
		put(env.Ability, {
			GetLevel = function() return 3 end, IsReady = function(a) return a.ability and S.now >= a.cd end, IsCastable = function(a) return a.kind ~= "x" and S.now >= a.cd end, IsActivated = function() return true end,
			GetBehavior = function(a) return BEH[a.kind] or 0 end, IsPassive = function(a) return a.kind == "x" end, GetCastRange = function() return 600 end, GetManaCost = function() return 40 end, GetCastPoint = function() return 0.2 end,
			GetTargetTeam = function() return env.Enum.TargetTeam.DOTA_UNIT_TARGET_TEAM_ENEMY end, GetOwner = function() return hero end, GetMaxLevel = function() return 4 end, GetCooldown = function(a) return math.max(0, (a.cd or 0) - S.now) end,
			CastTarget = function(a, u) order("cast", u, nil, a) end, CastPosition = function(a, p) order("cast", nil, p, a) end, CastNoTarget = function(a) order("cast", nil, nil, a) end, Toggle = function(a) order("cast", nil, nil, a) end,
		})
		put(env.Player, {
			AttackTarget = function(_, _, u) order("attack", u) end, HoldPosition = function() order("hold") end,
			PrepareUnitOrders = function(_, kind, u, pos, ab)
				if ab then order("cast", u, pos, ab) elseif kind == U.DOTA_UNIT_ORDER_ATTACK_TARGET or kind == U.DOTA_UNIT_ORDER_ATTACK_MOVE then order("attack", u, pos) else order("move", nil, pos) end
			end,
		})
		env.GridNav.BuildPath = function(a, b) return {a, b} end
	end
	W = whole_world({hero = "npc_dota_hero_" .. key})
	hero = W.hero
	hero.range, S.units = ranged and 550 or 150, {hero}
	W.widgets[ROOT .. "Autoplay|Self-Play|Enable"].value = true
	local vec = W.env.Vector
	local function room(n)
		hero.pos = vec(n * 9000, 0, 0)
		W.hud = whole_room("combat_" .. n .. "_clowns")
		S.units = {hero}
		for i, name in ipairs(ENEMY) do
			local u = {name = name, idx = n * 10 + i, pos = vec(n * 9000 + 250 + i * 60, i * 120 - 240, 0), hp = 600, max = 600, team = 3, range = i == 2 and 500 or 140, yaw = 180}
			S.units[#S.units + 1] = u
			W.call("OnEntityCreate", u)
		end
	end
	for n = 1, 2 do
		room(n)
		local before = #S.orders
		for i = 1, 80 do
			S.now = W.t
			hero.hp = i > 55 and hero.max * 0.3 or hero.max
			if i % 9 == 0 then W.call("OnUnitAnimation", {unit = S.units[#S.units], sequenceName = "attack", castpoint = 0.4, playbackRate = 1, activity = 1}) end
			W.tick(1)
			for k = #S.units, 2, -1 do
				local u = S.units[k]
				if u.hp <= 0 then W.call("OnEntityDestroy", table.remove(S.units, k)) end
			end
		end
		assert(#S.orders > before, "no order in room " .. n)
		for k = #S.units, 2, -1 do W.call("OnEntityDestroy", table.remove(S.units, k)) end
	end
	W.clean()
	local seen = {}
	for _, k in ipairs(S.orders) do seen[k] = (seen[k] or 0) + 1 end
	return seen
end

local names, failed, sum = {}, {}, {}
for key in pairs(KITS) do names[#names + 1] = key end
table.sort(names)
for _, key in ipairs(names) do
	local ok, seen = pcall(fight, key)
	if ok then for k, n in pairs(seen) do sum[k] = (sum[k] or 0) + n end if not (seen.cast or seen.attack) then ok, seen = false, "never attacked or cast" end end
	if not ok then failed[#failed + 1] = key .. ": " .. tostring(seen) end
end
assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print(("whole heroes: %d heroes fight and change rooms without errors (%d casts, %d attacks, %d moves) OK"):format(#names, sum.cast or 0, sum.attack or 0, sum.move or 0))
