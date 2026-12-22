H.EXTRA_SLOTS = {
	["npc_dota_boss_cogliacci"] = 10,
	["npc_dota_morphling_automaton"] = 23,
}

H.LS_RAGE_MODS = {
	"modifier_life_stealer_rage",
	"modifier_dark_carnival_life_stealer_automaton_rage",
	"modifier_dark_carnival_life_stealer_automaton_rage_active",
	"modifier_dark_carnival_life_stealer_automaton_rage_buff",
}
function H.ls_rage(name, mod)
	for _,id in ipairs(H.LS_RAGE_MODS) do
		if name==id then
			if mod and Modifier and Modifier.GetDuration then
				local ok,duration=pcall(Modifier.GetDuration,mod)
				if ok and type(duration)=="number" and duration<=0 then return false end
			end
			return true
		end
	end
	return false
end

function H.ls_flank(distance, dot, closing, hp)
	return distance>=400 and dot~=nil and dot<=0.20 and not closing and hp>=0.55
end

local PT_IGNORE = {
	"_glow", "_sparks", "_smoke", "_debris", "_lighting", "_blur", "_motes",
	"_fleks", "_flek", "_flash", "_ember", "_embers", "_dust", "_rocks",
	"_counter", "_overhead", "_number", "_tens", "_ribbon", "_trail", "_endcap",
	"_death", "_projected", "_scorch", "_crack_impact", "_twirl", "_timer",
	"_poof_end", "_magic_end", "_impact.", "_impact_",
	"generic_hit_blood", "blood_impact", "econ/items/", "ui_mouse",
	"dota_item_drop", "coins", "gold_pop", "healing", "lifesteal", "regen",
	"mana_restore", "levelup", "ambient", "footstep", "status_fx", "selection",
	"killstreak", "courier", "base_attacks/", "ranged_tower", "teleport",
}

local function pt_ignored(low)

	local is_dc = low:find("dark_carnival", 1, true) ~= nil
	for i = 1, #PT_IGNORE do
		local pat = PT_IGNORE[i]
		if not (is_dc and pat == "econ/items/") then
			if low:find(pat, 1, true) then return true end
		end
	end
	return false
end

local PARTICLE_RULES = {

	{pat = "cogliacci_spotlight_arena",                    sh = "spotlight_arena", t = TIER_LETHAL, dt = "magic", r = 305, ttl = 14.0, cp_rad = 7, cp_rad_any = true, ability = "dark_carnival_cogliacci_spotlight"},

	{pat = "cogliacci_spotlight_lightshaft",               sh = "safe_zone", t = TIER_LETHAL, dt = "magic", r = 305, ttl = 11.0, cp_rad = 1, ability = "dark_carnival_cogliacci_spotlight"},

	{pat = "cogliacci_spotlight_hook",                     sh = "capsule",   t = TIER_LETHAL, dt = "magic", cc = true, w = 175, spd = 950, d = 2200, ttl = 3.2, dmax = 2550, cp_end = 1, cp_spec = 2},

	{pat = "cogliacci_whip_aoe",                           sh = "circle",    t = TIER_LETHAL, dt = "magic", cc = true, r = 360, whip = true, dly = 1.66, ttl = 2.82, dmax = 3100, cp_pos = 1, cp_rad = 3, cp_rad_any = true, ability = "dark_carnival_cogliacci_whip"},

	{pat = "cogliacci_wheel_projectile_linear",            sh = "wheel_proj", t = TIER_LETHAL, dt = "pure", bkb = true, r = 70, w = 70, ttl = 8.5, dmax = 2000, ability = "dark_carnival_cogliacci_wheel_of_wonder"},
	{pat = "cogliacci_wheel_windup",                       sh = "circle", wheel_warning = true,    t = TIER_LETHAL, dt = "pure",  bkb = true, r = 240, dly = 1.50, exact_tti = true, ttl = 2.4, dmax = 2000},
	{pat = "ringmaster_wheel_aoe",                         sh = "circle",    t = TIER_LETHAL, dt = "pure",  bkb = true, wheel = true, r = 120, dly = 0.0, ttl = 1.4, dmax = 2000, cp_rad = 1},

	{pat = "primal_beast_onslaught_range_finder",          guarded = true, sh = "capsule",   t = TIER_LETHAL, dt = "phys",  bkb = true, cc = true, w = 240, d = 1600, dly = 1.15, exact_tti = false, ttl = 2.8, dmax = 3120, cp_end = 1, static_beam = true, enemy_only = true, ally_hero = "primal_beast"},
	{pat = "cogliacci_unicycle_spawn",                     sh = "circle",    t = TIER_LETHAL, dt = "phys",  bkb = true, cc = true, r = 240, dly = 1.10, ttl = 1.8, dmax = 3120, ability = "dark_carnival_cogliacci_unicycle_move"},

	{pat = "ringmaster_innate_whoopee_cushion",            sh = "zone",      t = TIER_HEAVY,  dt = "magic", r = 450, ttl = 16.0, dmax = 1050, cp_rad = 1, ability = "dark_carnival_cogliacci_unicycle_move"},
	{pat = "whoopee_cloud",                                sh = "zone",      t = TIER_HEAVY,  dt = "magic", r = 450, ttl = 16.0, dmax = 1050, cp_rad = 1, ability = "dark_carnival_cogliacci_unicycle_move"},

	{pat = "dragon_slave_trail",                           sh = "zone",      t = TIER_HEAVY,  dt = "magic", r = 250, ttl = 3, dmax = 1050, enemy_only = true, ally_hero = "lina", ability = "dark_carnival_morphling_automaton_lina_dragon_slave"},
	{pat = "cogliacci_bounce_burn",                        sh = "zone",      t = TIER_HEAVY,  dt = "magic", r = 215, ttl = 3.8, dmax = 1200, cp_rad = 1, ability = "dark_carnival_cogliacci_bounce_attack"},

	{pat = "cleave_warning",                               sh = "cone",      t = TIER_LETHAL, dt = "phys",  bkb = true, cc = true, r = 500, ang = 1.22, dly = 0.50, ttl = 0.9, dmax = 2730, cp_cone_spec = 1, ability = "dark_carnival_sven_automaton_cleaving_strike"},
	{pat = "darkmoon_creep_warning",                       sh = "circle",    t = TIER_HEAVY,  dt = "magic", r = 280, dly = 1.00, ttl = 1.8, dmax = 1000, cp_rad = 1},
	{pat = "dungeon_generic_blast_pre",                    sh = "circle",    t = TIER_HEAVY,  dt = "magic", r = 300, dly = 1.10, ttl = 1.8, dmax = 1200, cp_rad = 1},
	{pat = "dungeon_generic_blast_ovr_pre",                sh = "circle",    t = TIER_HEAVY,  dt = "magic", r = 300, dly = 1.10, ttl = 1.8, dmax = 1200, cp_rad = 1},

	{pat = "pugna_dc_netherblast_pre",                     nether_pre = true, sh = "circle",    t = TIER_HEAVY,  dt = "magic", r = 250, dly = 1.50, dmax = 475, cp_rad = 1, ability = "dark_carnival_pugna_automaton_nether_blast"},

	{pat = "pugna_dc_decrepify_warning", pugna_warning = true,                   sh = "zone",      t = TIER_LETHAL, dt = "magic", cc = true, r = 680, ttl = 5.8, linger = 3.5, dmax = 1200, cp_rad = 1, ability = "dark_carnival_pugna_automaton_decrepify"},

	{pat = "icicle_bomb_projectile", icicle_warning=true, sh = "circle",    t = TIER_LETHAL, dt = "magic", r = 655, guarded=true, dly = 0.0, ttl = 2.3, linger = 0.25, dmax = 1350, cp_pos = 5, merge_calldown = true, ability = "dark_carnival_lich_automaton_icicle_bomb"},
	{pat = "hoodwink_sharpshooter_range_finder",           sh = "capsule",   t = TIER_LETHAL, dt = "magic", w = 135, d = 3000, dly = 1.20, ttl = 4.0, dmax = 2520, cp_end = 1, static_beam = true, enemy_only = true, ally_hero = "hoodwink"},

	{pat = "life_stealer_automaton/melee_swipe",           sh = "cone",      t = TIER_HEAVY,  dt = "phys",  bkb = true, cc = true, r = 500, ang = 0.70, dly = 0.35, ttl = 0.8, dmax = 460, ability = "dark_carnival_life_stealer_automaton_swipe"},
	{pat = "life_stealer_automaton/melee_bash",            sh = "circle",    t = TIER_HEAVY,  dt = "phys",  bkb = true, cc = true, r = 340, dly = 0.55, ttl = 1.0, dmax = 750},

	{pat = "pugna_netherblast_pre",                        nether_pre = true, sh = "circle",    t = TIER_HEAVY,  dt = "magic", r = 250, dly = 1.50, dmax = 475, cp_rad = 1, enemy_only = true, ally_hero = "pugna", ability = "dark_carnival_pugna_automaton_nether_blast"},
	{pat = "tidehunter_spell_ravage",                      sh = "donut",     t = TIER_LETHAL, dt = "magic", cc = true, r = 20000, spd = 665, band = 300, ttl = 30.4, dmax = 1200, enemy_only = true, ally_hero = "tidehunter", ability = "dark_carnival_tidehunter_automaton_ravage"},
	{pat = "shredder_chakram_morphling_dc",                sh = "zone",      t = TIER_LETHAL, dt = "pure",  r = 250, ttl = 8.0, dmax = 1200, cp_rad = 1, ability = "dark_carnival_morphling_automaton_timbersaw_chakram"},
	{pat = "void_spirit_dissimilate_parent_dc",            sh = "circle",    t = TIER_LETHAL, dt = "magic", cc = true, r = 320, dly = 1.10, ttl = 1.8, dmax = 1100, enemy_only = true, ally_hero = "void_spirit"},
	{pat = "warlock_upheaval_dc",                          sh = "zone",      t = TIER_HEAVY,  dt = "magic", r = 550, ttl = 6.0, dmax = 600, cp_rad = 1, enemy_only = true, ally_hero = "warlock"},
	{pat = "kunkka_ghost_ship",                            sh = "circle",    t = TIER_LETHAL, dt = "magic", cc = true, r = 425, dly = 1.60, ttl = 3.0, dmax = 1200, enemy_only = true, ally_hero = "kunkka"},
	{pat = "morphling_automaton_ion_shell",                sh = "zone",      t = TIER_LETHAL, dt = "magic", r = 360, ttl = 8.0, dmax = 980, guarded = true, ability = "dark_carnival_morphling_automaton_dark_seer_ion_shell"},

	{pat = "aghanim_crystal_attack",                       sh = "circle",    t = TIER_LETHAL, dt = "phys",  cc = true, r = 250, dly = 0.85, ttl = 1.6, dmax = 2550, ability = "dark_carnival_aghanim_crystal_attack"},
	{pat = "aghanim_shard_channel",                        sh = "circle",    t = TIER_LETHAL, dt = "pure",  r = 350, dly = 1.20, ttl = 3.0, dmax = 2500},
	{pat = "aghanim/portal_summon",                        sh = "circle",    t = TIER_HEAVY,  dt = "magic", r = 400, dly = 1.40, ttl = 3.0, dmax = 1800, enemy_only = true, ability = "dark_carnival_aghanim_summon_portals"},
	{pat = "cosmic_roshan_wavefront",                      sh = "donut",     t = TIER_LETHAL, dt = "magic", bkb = true, cc = true, r = 1100, spd = 700, band = 220, ttl = 2.0, dmax = 1500},

	{pat = "calldown_marker",                              sh = "circle",    t = TIER_HEAVY,  dt = "magic", r = 260, ttl = 2.2, dmax = 1200, cp_rad = 1, landing = "marker"},
	{pat = "calldown_burning",                             sh = "zone",      t = TIER_HEAVY,  dt = "magic", r = 340, ttl = 4.5, dmax = 400, cp_rad = 1},

	{pat = "giga_clown_earth_shock",                       sh = "circle",    t = TIER_LETHAL, dt = "phys",  bkb = true, cc = true, r = 225, dly = 0.0, ttl = 1.3, dmax = 1750, ability = "giga_clown_earth_shock"},
	{pat = "elite_meteoric_target",                        sh = "circle",    t = TIER_LETHAL, dt = "magic", cc = true, r = 275, dly = 2.20, exact_tti = true, ttl = 3.15, dmax = 1400, cp_rad = 1},
	{pat = "elite_wavefront",                              sh = "donut",     t = TIER_HEAVY,  dt = "magic", cc = true, r = 1100, spd = 700, band = 210, ttl = 2.0, dmax = 1100},
	{pat = "ancient_apparition_ice_blast_explode_dc",      sh = "circle",    t = TIER_HEAVY,  dt = "magic", r = 320, dly = 0.0, ttl = 0.9, dmax = 900},
	{pat = "clinkz_tar_bomb_thinker",                      sh = "zone",      t = TIER_CHIP,   dt = "magic", r = 330, ttl = 1.8, dmax = 220, enemy_only = true, ally_hero = "clinkz"},

	{pat = "frog_mystic_bubble_lob",                       sh = "circle",    t = TIER_HEAVY,  dt = "magic", cc = true, r = 275, dly = 0.0, ttl = 1.9, dmax = 1275, cp_pos = 1, merge_calldown = true, ability = "dark_carnival_frog_mystic_bubble_lob"},

	{pat = "undead_bone_ball_start",                       sh = "circle",    t = TIER_HEAVY,  dt = "magic", cc = true, r = 330, dly = 1.45, exact_tti = true, ttl = 1.8, dmax = 640, ability = "dark_carnival_undead_tusk_bone_ball"},
	{pat = "undead_bone_ball.vpcf",                        rolling = true, guarded = true, sh = "moving_unit", t = TIER_HEAVY,  dt = "magic", cc = true, r = 220, ttl = 4.2, dmax = 640, cp_rad = 3, cp_rad_any = true, follow_ent = true, ability = "dark_carnival_undead_tusk_bone_ball"},
	{pat = "undead_bone_ball_proj.vpcf",                      rolling = true, guarded = true, sh = "moving_unit", t = TIER_HEAVY,  dt = "magic", cc = true, r = 220, ttl = 4.2, dmax = 640, cp_rad = 3, cp_rad_any = true, follow_ent = true, ability = "dark_carnival_undead_tusk_bone_ball"},
	{pat = "giga_frog_rock_throw", landing = "frog", guarded = true, sh = "circle",    t = TIER_LETHAL, dt = "phys",  cc = true, r = 225, dly = 0.95, dmax = 4000, ability = "giga_frog_rock_throw"},
	{pat = "primal_beast_rock_throw_arc.vpcf", landing = "frog", guarded = true, sh = "circle",    t = TIER_LETHAL, dt = "phys",  cc = true, r = 225, dly = 0.95, dmax = 4000, cp_pos = 1, ability = "giga_frog_rock_throw"},
	{pat = "slime_launcher_magma_pool",                    sh = "zone",      t = TIER_CHIP,   dt = "phys",  r = 250, ttl = 2.2, dmax = 120, cp_rad = 1, ability = "slime_launcher_area_ignite"},
	{pat = "slime_launcher_ult_ground_ring",               sh = "circle",    t = TIER_HEAVY,  dt = "phys",  r = 250, dly = 0.85, ttl = 1.8, dmax = 450, cp_rad = 1},
	{pat = "pie_catapult_arced",                           sh = "circle",    t = TIER_HEAVY,  dt = "magic", cc = true, r = 275, dmax = 750, cp_pos = 1, landing = "pie", ability = "pie_catapult_pie_launch"},
	{pat = "snail_rock_cluster_arced",                     landing = "cluster", guarded = true, sh = "circle",    t = TIER_HEAVY,  dt = "magic", cc = true, r = 150, dly = 0.85, ttl = 1.8, dmax = 600, cp_pos = 1, ability = "snail_trebuchet_rock_cluster"},
	{pat = "snail_rock_arced",                             landing = "rock", guarded = true, sh = "circle",    t = TIER_HEAVY,  dt = "magic", cc = true, r = 150, dly = 0.75, ttl = 1.6, dmax = 600, cp_pos = 1, ability = "snail_trebuchet_rock_cluster"},

	{pat = "tendril_of_beyond_ground",                     sh = "circle",    t = TIER_LETHAL, dt = "phys", bkb = true, cc = true, r = 175, dly = 1.20, ttl = 2.0, dmax = 900, guarded = true, cp_rad = 1, ability = "dark_carnival_tendril_of_beyond_strike"},
	{pat = "tendril_of_beyond_strike",                     sh = "circle",    t = TIER_LETHAL, dt = "phys", bkb = true, cc = true, r = 175, dly = 0.35, ttl = 1.0, dmax = 900, guarded = true, cp_pos = 1, ability = "dark_carnival_tendril_of_beyond_strike"},

	{pat = "spiketrap_anticipate",                         sh = "circle",    t = TIER_HEAVY,  dt = "phys",  bkb = true, cc = true, r = 200, dly = 0.95, ttl = 1.6, dmax = 650, cp_rad = 1},

	{pat = "razor_plasmafield",                            sh = "circle",    t = TIER_LETHAL, dt = "magic", r = 460, dly = 0.0, ttl = 1.0, dmax = 1274, cp_rad = 1, cp_rad_any = true, enemy_only = true, ally_hero = "razor"},

	{pat = "alchemist_acid_spray",                         sh = "zone",      t = TIER_HEAVY, dt = "magic", r = 330, ttl = 5.2, dmax = 740, cp_rad = 1, enemy_only = true, ally_hero = "alchemist", acid=true, guarded=true, ability="dark_carnival_cosmic_jelly_acid_burst"},

	{pat = "sun_strike_team",                              sh = "circle",    t = TIER_LETHAL, dt = "pure",  bkb = true, r = 200, dly = 1.65, exact_tti = true, ttl = 2.0, dmax = 1500, cp_rad = 1, enemy_only = true, ally_hero = "invoker"},
	{pat = "kunkka_spell_torrent_bubbles",                 sh = "circle",    t = TIER_HEAVY,  dt = "magic", cc = true, r = 250, dly = 1.55, exact_tti = true, ttl = 2.0, dmax = 900, cp_rad = 1, enemy_only = true, ally_hero = "kunkka"},
	{pat = "lina_spell_light_strike_array_ray",            sh = "circle",    t = TIER_HEAVY,  dt = "magic", cc = true, r = 250, dly = 0.50, ttl = 0.9, dmax = 850, cp_rad = 1, enemy_only = true, ally_hero = "lina"},
	{pat = "sniper_shrapnel",                              sh = "zone",      t = TIER_HEAVY,  dt = "magic", r = 300, ttl = 8.0, dmax = 420, cp_rad = 1, guarded = true, enemy_only = true, ally_hero = "sniper", ability = "dark_carnival_morphling_automaton_sniper_shrapnel"},
	{pat = "cm_freezing_field",                            sh = "zone",      t = TIER_LETHAL, dt = "magic", r = 1000, ttl = 7.0, dmax = 1400, enemy_only = true, ally_hero = "crystal_maiden", follow_ent = true, ability = "dark_carnival_morphling_automaton_crystal_maiden_freezing_field"},
	{pat = "muerta_calling",                               sh = "zone",      t = TIER_LETHAL, dt = "magic", cc = true, r = 550, ttl = 8.0, dmax = 700, guarded = true, ability = "dark_carnival_morphling_automaton_muerta_the_calling", enemy_only = true, ally_hero = "muerta"},
	{pat = "arc_warden_wraith", sh = "zone", t = TIER_LETHAL, dt = "magic", cc = true, r = 375, ttl = 7.0, dmax = 910, cp_rad = 1, enemy_only = true, ally_hero = "arc_warden", ability = "dark_carnival_morphling_automaton_arc_warden_spark_wraith"},
	{pat = "invoker_chaos_meteor_fly", sh = "circle", t = TIER_HEAVY, dt = "magic", r = 150, dly = 0.40, ttl = 0.55, dmax = 700, ability = "dark_carnival_morphling_automaton_invoker_chaos_meteor", enemy_only = true, ally_hero = "invoker"},
	{pat = "techies_blast_off", ability = "dark_carnival_morphling_automaton_techies_suicide", sh = "circle",    t = TIER_LETHAL, dt = "magic", cc = true, r = 480, dly = 0.95, ttl = 1.4, dmax = 1540, enemy_only = true, ally_hero = "techies"},
	{pat = "dark_carnival_aoe_warning",                    sh = "circle",    t = TIER_HEAVY,  dt = "magic", r = 280, dly = 1.00, ttl = 2.0, dmax = 1000, cp_rad = 1},
	{pat = "danger_circle",                                sh = "circle",    t = TIER_HEAVY,  dt = "magic", r = 280, dly = 1.00, ttl = 2.0, dmax = 1000, cp_rad = 1},
	{pat = "warning_circle",                               sh = "circle",    t = TIER_HEAVY,  dt = "magic", r = 280, dly = 1.00, ttl = 2.0, dmax = 1000, cp_rad = 1},
}

local RAVAGE = "dark_carnival_tidehunter_automaton_ravage"
local LINEAR_RULES = {
	{pat = "tidehunter_arm_of_the_deep", radial_ray = true, t = TIER_LETHAL, dt = "magic", cc = true, w = 150, dmax = 500, d = 20000, ability = RAVAGE},
	{pat = "time_zone_bolt", t = TIER_HEAVY, dt = "magic", w = 100, ability = "dark_carnival_faceless_void_time_zone_bolt"},
	{pat = "backstroke", t = TIER_HEAVY, dt = "magic", w = 200, d = 3000, dmax = 600, ability = "dark_carnival_tidehunter_automaton_backstroke"},
	{pat = "storm_hammer", t = TIER_LETHAL, dt = "magic", cc = true, w = 275, dmax = 1100, ability = "dark_carnival_sven_automaton_storm_hammer"},

	{pat = "cogliacci_wheel",           t = TIER_LETHAL, dt = "pure",  bkb = true, wheel = true, w = 70, ttl = 8.5, dmax = 2000, ability = "dark_carnival_cogliacci_wheel_of_wonder"},
	{pat = "nyx_assassin_impale",       t = TIER_LETHAL, dt = "magic", cc = true, w = 155, d=750, nyx=true, ability = "dark_carnival_nyx_assassin_impale"},
	{pat = "aghanim_staff_beam",        t = TIER_HEAVY, dt = "magic", w = 200, ability = "dark_carnival_aghanim_staff_beams"},
	{pat = "ringmaster_wheel_dagger",   t = TIER_LETHAL, dt = "magic", cc = true,  w = 95,  dmax = 2800, d = 2000, ability = "dark_carnival_cogliacci_impalement_arts"},
	{pat = "impalement",                t = TIER_LETHAL, dt = "magic", cc = true,  w = 95,  dmax = 2800, d = 2000, ability = "dark_carnival_cogliacci_impalement_arts"},
	{pat = "scuttle_dagger",            t = TIER_HEAVY,  dt = "phys",  bkb = true, w = 95,  dmax = 1100, d = 1200, ability = "dark_carnival_cogliacci_unicycle_move"},
	{pat = "tidehunter_carnival_gush",  t = TIER_HEAVY,  dt = "magic", w = 250,    dmax = 575, d = 5000, ability = "dark_carnival_tidehunter_automaton_gush"},
	{pat = "gush",                      t = TIER_HEAVY,  dt = "magic", w = 250,    dmax = 575, d = 5000, ability = "dark_carnival_tidehunter_automaton_gush"},
	{pat = "clinkz_searing_arrow",      t = TIER_HEAVY,  dt = "phys",  bkb = true, w = 140, dmax = 280, d = 1400, ability = "jester_arrow_barrage", volley=true},
	{pat = "splitting_horror_eldritch", t = TIER_LETHAL, dt = "magic", cc = true,  w = 125, dmax = 350, d = 1100, ability = "dark_carnival_splitting_horror_eldritch_grasp"},
	{pat = "eldritch_grasp",            t = TIER_LETHAL, dt = "magic", cc = true,  w = 125, dmax = 350, d = 1100, ability = "dark_carnival_splitting_horror_eldritch_grasp"},
	{pat = "sven_cleave_wave",          t = TIER_LETHAL, dt = "magic", w = 150,    dmax = 1715, d = 5000, ability = "dark_carnival_sven_automaton_cleave_wave"},
	{pat = "magnataur_shockanvil",      t = TIER_LETHAL, dt = "magic", w = 150,    dmax = 1715, d = 5000, ability = "dark_carnival_sven_automaton_cleave_wave"},
	{pat = "pugna_dc_decrepify", radial_ray = true, t = TIER_HEAVY,  dt = "magic", cc = true,  w = 205,    dmax = 550, d = 3000, ability = "dark_carnival_pugna_automaton_decrepify"},
	{pat = "dungeon_pugna_blast",       t = TIER_HEAVY,  dt = "magic", w = 150,    dmax = 475},
	{pat = "icicle_bomb", radial_ray=true, t = TIER_LETHAL, dt = "magic", w = 100,   dmax = 1350, d = 1500, ability = "dark_carnival_lich_automaton_icicle_bomb"},
	{pat = "lich_icicle", radial_ray=true, t = TIER_LETHAL, dt = "magic", w = 100,   dmax = 1350, d = 2500, ability = "dark_carnival_lich_automaton_icicle"},
	{pat = "chain_frost",               t = TIER_LETHAL, dt = "magic", w = 75,    dmax = 1550, d = 3000, ability = "dark_carnival_lich_automaton_chain_frost_linear"},
	{pat = "sharpshooter", t = TIER_LETHAL, dt = "magic", w = 125, d = 3000, dmax = 2520, ability = "dark_carnival_morphling_automaton_hoodwink_sharpshooter"},
	{pat = "mars_soldier_spear", t = TIER_LETHAL, dt = "magic", cc = true, w = 125, dmax = 800, d = 2700, ability = "dark_carnival_morphling_automaton_mars_soldier_spear"},
	{pat = "mars_spear",                t = TIER_LETHAL, dt = "magic", cc = true,  w = 125, dmax = 800, d = 2700, ability = "dark_carnival_morphling_automaton_mars_soldier_spear"},
	{pat = "ghostship", t = TIER_HEAVY, dt = "magic", cc = true, w = 325, d = 2000, dmax = 950, ability = "dark_carnival_morphling_automaton_kunkka_ghostship"},
	{pat = "tidal_wave", depth = 100,                t = TIER_LETHAL, dt = "magic", cc = true,  w = 300, d = 2000, dmax = 1000, ability = "dark_carnival_morphling_automaton_tidal_wave"},
	{pat = "agi_waveform", t = TIER_HEAVY, dt = "magic", w = 300, d = 925, dmax = 800, ability = "dark_carnival_morphling_automaton_agi_waveform"},
	{pat = "morphling_automaton_troll_warlord_base_attack", t = TIER_HEAVY, dt = "phys", bkb = true, w = 80, d = 1400, dmax = 560, ability = "dark_carnival_morphling_automaton_troll_warlord_fervor"},
	{pat = "chaos_meteor", t = TIER_HEAVY, dt = "magic", w = 150, dmax = 700, ability = "dark_carnival_morphling_automaton_invoker_chaos_meteor"},
	{pat = "waveform",                  t = TIER_HEAVY,  dt = "magic", w = 250, dmax = 800, d = 2000, ability = "dark_carnival_morphling_automaton_str_waveform"},
	{pat = "bex_shriek", t = TIER_HEAVY, dt = "magic", w = 80, ew = 300, d = 1100, dmax = 750, ability = "dark_carnival_morphling_automaton_bex_shriek"},
	{pat = "fortunes_end", t = TIER_HEAVY, dt = "magic", cc = true, w = 100, d = 2000, dmax = 840, ability = "dark_carnival_morphling_automaton_oracle_fortunes_end"},
	{pat = "dragon_slave", t = TIER_LETHAL, dt = "magic", w = 250, d = 1500, dmax = 1000, ability = "dark_carnival_morphling_automaton_lina_dragon_slave"},
	{pat = "scatterblast", t = TIER_LETHAL, dt = "magic", w = 300, ew = 700, d = 1400, dmax = 1680, ability = "dark_carnival_morphling_automaton_snapfire_scatterblast"},
	{pat = "venomous_gale", t = TIER_HEAVY, dt = "magic", w = 125, d = 800, dmax = 280, ability = "dark_carnival_morphling_automaton_venomancer_venomous_gale"},
	{pat = "tendrils",                  t = TIER_HEAVY,  dt = "magic", cc = true,  w = 110, dmax = 240, d = 600, ability = "dark_carnival_frogmen_tendrils_of_the_deep"},
	{pat = "whoopie_blast", whoopie = true, t = TIER_HEAVY,  dt = "magic", w = 140,    dmax = 490, d = 1200, ability = "dark_carnival_whoopie_blast"},
	{pat = "splitting_horror_split",    ignore = true},
	{pat = "slime_launcher_magma",      t = TIER_CHIP,   dt = "phys",  w = 120,    dmax = 180},

	{pat = "bubble_cannon",             t = TIER_CHIP,   dt = "magic", w = 110,    dmax = 220, barrage = true, ability = "dark_carnival_bubble_cannon"},
	{pat = "frogmen_arm_of_the_deep",   t = TIER_HEAVY,  dt = "magic", cc = true,  w = 110, dmax = 240, d = 600, ability = "dark_carnival_frogmen_tendrils_of_the_deep"},
	{pat = "aghanim_spear",             t = TIER_LETHAL, dt = "magic", cc = true,  w = 90,  dmax = 3200, d = 10000, ability = "dark_carnival_aghanim_spear"},
	{pat = "aghanim_shard",             t = TIER_LETHAL, dt = "pure",  bkb = true, w = 60, dmax = 3250, ability = "dark_carnival_aghanim_shard_attack"},
	{pat = "breathe_fire",              t = TIER_HEAVY,  dt = "pure", w = 70, blocked_by_immunity = true, hp_pct = 35, ability = "breathe_fire"},

	{pat = "mini_rosh_fire",            t = TIER_CHIP,   dt = "magic", w = 175,    dmax = 220, barrage = true, d = 750, ability = "dark_carnival_flamethrower"},
	{pat = "arrow",                     t = TIER_HEAVY,  dt = "phys",  bkb = true, cc = true, w = 105, dmax = 650},
	{pat = "hex_shockwave",             t = TIER_HEAVY,  dt = "magic", cc = true,  w = 110, dmax = 300, d = 1000, ability = "dark_carnival_frog_shaman_fish_hex"},
	{pat = "ranged_tower_good_linear",  t = TIER_CHIP,   dt = "phys",  bkb = true, w = 80,  dmax = 275, d = 1452, ability = "ranged_clown_attack"},
}

local TRACK_RULES = {
	{pat = "poison_touch", t = TIER_HEAVY, dt = "magic", dmax = 1400, ability = "dark_carnival_morphling_automaton_dazzle_poison_touch"},
	{pat = "spark_wraith", t = TIER_LETHAL, dt = "magic", cc = true, dmax = 910, ability = "dark_carnival_morphling_automaton_arc_warden_spark_wraith"},
	{pat = "dead_in_the_water", t = TIER_HEAVY, dt = "magic", cc = true, ability = "dark_carnival_tidehunter_automaton_dead_in_the_water"},
	{pat = "broodmother_kidnap", t = TIER_HEAVY, dt = "phys", bkb = true, cc = true, ability = "dark_carnival_broodmother_kidnap"},
	{pat = "chain_frost",         t = TIER_LETHAL, dt = "magic", anti_clump = 520, dmax = 1550, ability = "dark_carnival_lich_automaton_chain_frost_linear"},
	{pat = "storm_bolt",          t = TIER_LETHAL, dt = "magic", cc = true, anti_clump = 300, dmax = 1100, ability = "dark_carnival_sven_automaton_storm_hammer"},
	{pat = "storm_hammer",        t = TIER_LETHAL, dt = "magic", cc = true, anti_clump = 300, dmax = 1100, ability = "dark_carnival_sven_automaton_storm_hammer"},
	{pat = "homing_missile",      t = TIER_LETHAL, dt = "magic", cc = true, dmax = 2520, ability = "dark_carnival_morphling_automaton_gyrocopter_homing_missile"},
	{pat = "weak_man_tonic",      t = TIER_HEAVY,  dt = "magic", cc = true, dmax = 600, ability = "dark_carnival_cogliacci_weak_man_tonic"},
	{pat = "magic_missile",       t = TIER_HEAVY,  dt = "magic", cc = true, dmax = 700},
}

local MOVING_UNITS = {
	npc_dota_boss_cogliacci = {t=TIER_LETHAL,dt="phys",cc=true,bkb=true,r=225,lead=0.55,dmax=3120,
		unicycle=true,ability="dark_carnival_cogliacci_unicycle_move"},
	npc_dota_lich_ice_spire = {t=TIER_LETHAL,dt="magic",r=430,lead=0.68,dmax=825,spire=true,
		ability="dark_carnival_lich_automaton_lich_frost_shield"},
	npc_dota_warlock_golem_dc = {t = TIER_CHIP, dt = "magic", r = 300, lead = 0.25, dmax = 60, ability = "warlock_golem_permanent_immolation"},

	npc_dota_cogliacci_bounce_ball                              = {t = TIER_LETHAL, dt = "magic", cc = true, r = 210, lead = 0.85, dmax = 2500, ground_only = true, ability = "dark_carnival_cogliacci_bounce_attack"},

	npc_dota_cogliacci_impalement_dagger                        = {t = TIER_LETHAL, dt = "magic", cc = true, r = 135, lead = 0.55, dmax = 2800, ability = "dark_carnival_cogliacci_impalement_arts"},
	npc_dota_cogliacci_howling_mass                             = {t = TIER_LETHAL, dt = "magic", bkb = true, cc = true, r = 250, lead = 0.65, dmax = 1800, ability = "dark_carnival_cogliacci_transformation"},
	npc_dota_dark_carnival_morphling_homing_missile             = {t = TIER_LETHAL, dt = "magic", cc = true, r = 210, lead = 0.40, dmax = 2520, ability = "dark_carnival_morphling_automaton_gyrocopter_homing_missile"},
	npc_dota_dark_carnival_morphling_aether_remnant             = {t = TIER_LETHAL, dt = "magic", cc = true, r = 160, d = 1000, watch = true, lead = 0.0, dmax = 840, ability = "dark_carnival_morphling_automaton_void_spirit_aether_remnant"},
	npc_dota_boss_aghanim_spear                                 = {t = TIER_LETHAL, dt = "magic", cc = true, r = 160, lead = 0.35, dmax = 3200, ability = "dark_carnival_aghanim_spear"},
	npc_dota_dark_carnival_mystery_box_landmine                 = {t = TIER_LETHAL, dt = "magic", r = 340, lead = 0.0, dmax = 1600},
	npc_dota_cosmic_roshan                                      = {roshan_body=true, t = TIER_LETHAL, dt = "phys",  bkb = true, cc = true, r = 540, lead = 0.45, dmax = 3500},
}
MOVING_UNITS.npc_dota_practice_cogliacci=MOVING_UNITS.npc_dota_boss_cogliacci
MOVING_UNITS.npc_dota_lich_automaton={t=TIER_LETHAL,dt="magic",r=430,lead=0.58,
	dmax=825,frost_aura=true,ability="dark_carnival_lich_automaton_lich_frost_shield"}

H.wounds="dark_carnival_life_stealer_automaton_open_wounds"
local THINKER_MOD_RULES = {
	{pat = H.wounds, sh = "zone", t = TIER_HEAVY, dt = "magic", cc = true, r = 275, dly = 0.90, ability = H.wounds},

	{pat = "faceless_void_time_zone", time_field=true, sh = "zone", t = TIER_LETHAL, dt = "none", bkb = true, r = 375, dly = 5, ability = "dark_carnival_faceless_void_time_zone_bolt"},
	{pat = "str_adaptive_strike", sh = "circle", t = TIER_LETHAL, dt = "magic", cc = true, r = 450, dly = 1.4, ability = "dark_carnival_morphling_automaton_str_adaptive_strike"},
	{pat = "spirit_breaker_nether_strike", sh = "circle", t = TIER_LETHAL, dt = "magic", cc = true, r = 350, dly = 1.2, dmax = 2100, guarded = true, enemy_only = true, ally_hero = "spirit_breaker", ability = "dark_carnival_morphling_automaton_spirit_breaker_nether_strike"},
	{pat = "windrunner_focus_fire", sh = "circle", t = TIER_HEAVY, dt = "phys", bkb = true, r = 100, dly = 0.4, dmax = 420, enemy_only = true, ally_hero = "windrunner", ability = "dark_carnival_morphling_automaton_windrunner_focus_fire"},
	{pat = "marci_dispose", sh = "circle", t = TIER_HEAVY, dt = "magic", cc = true, r = 400, dly = 0.8, dmax = 840, enemy_only = true, ally_hero = "marci", ability = "dark_carnival_morphling_automaton_marci_dispose"},
	{pat = "techies_suicide", sh = "circle", t = TIER_LETHAL, dt = "magic", cc = true, r = 480, dly = 1.2, dmax = 1540, enemy_only = true, ally_hero = "techies", ability = "dark_carnival_morphling_automaton_techies_suicide"},
	{pat = "ursa_earthshock", sh = "circle", t = TIER_LETHAL, dt = "magic", r = 450, dly = 1.5, dmax = 1200, enemy_only = true, ally_hero = "ursa", ability = "dark_carnival_morphling_automaton_ursa_earthshock"},
	{pat = "axe_culling_blade", sh = "circle", t = TIER_LETHAL, dt = "pure", bkb = true, r = 420, dly = 2.7, dmax = 2000, enemy_only = true, ally_hero = "axe", ability = "dark_carnival_morphling_automaton_axe_culling_blade"},
	{pat = "invoker_chaos_meteor", sh = "circle", t = TIER_HEAVY, dt = "magic", r = 150, dly = 0.4, dmax = 700, enemy_only = true, ally_hero = "invoker", ability = "dark_carnival_morphling_automaton_invoker_chaos_meteor"},
	{pat = "dragon_slave_trail", sh = "zone", t = TIER_HEAVY, dt = "magic", r = 250, dly = 3, dmax = 1050, enemy_only = true, ally_hero = "lina", ability = "dark_carnival_morphling_automaton_lina_dragon_slave"},
	{pat = "will_o_wisp", sh = "zone", t = TIER_HEAVY, dt = "magic", cc = true, r = 825, dly = 1, dmax = 125, enemy_only = true, ally_hero = "keeper_of_the_light", ability = "dark_carnival_morphling_automaton_keeper_of_the_light_will_o_wisp"},
	{pat = "ion_shell", sh = "zone", t = TIER_LETHAL, dt = "magic", r = 360, dly = 8, dmax = 980, enemy_only = true, ally_hero = "dark_seer", ability = "dark_carnival_morphling_automaton_dark_seer_ion_shell"},
	{pat = "agi_adaptive_strike", sh = "circle", t = TIER_HEAVY, dt = "magic", cc = true, r = 350, dly = 1.4, ability = "dark_carnival_morphling_automaton_agi_adaptive_strike"},
	{pat = "mirana_starstorm", sh = "circle", t = TIER_HEAVY, dt = "magic", r = 110, dly = 0.6, enemy_only = true, ally_hero = "mirana", ability = "dark_carnival_morphling_automaton_mirana_starstorm"},
	{pat = "dark_carnival_primal_spring", sh = "circle", t = TIER_HEAVY, dt = "magic", r = 375, dly = 1, dmax = 100, ability = "dark_carnival_primal_spring"},
	{pat = "monkey_king_primal_spring", sh = "circle", t = TIER_HEAVY, dt = "magic", r = 415, enemy_only = true, ally_hero = "monkey_king", ability = "monkey_king_primal_spring"},
	{pat = "sandstinger_burrowstrike", sh = "circle", t = TIER_HEAVY, dt = "phys", cc = true, r = 300, dly = 1, ability = "sandstinger_burrowstrike"},
	{pat = "sandstinger_tail_slam", sh = "circle", t = TIER_LETHAL, dt = "phys", cc = true, r = 175, dly = 1.8, ability = "sandstinger_tail_slam"},
	{pat = "cogliacci_spotlight",   sh = "safe_zone", t = TIER_LETHAL, dt = "magic", r = 305},
	{pat = "whoopee_cloud",         sh = "zone",      t = TIER_HEAVY,  dt = "magic", r = 450, dly = 15.5, dmax = 1050, ability = "dark_carnival_cogliacci_unicycle_move"},

	{pat = "giant_clown_melee_smash", sh = "circle",  t = TIER_HEAVY,  dt = "phys",  bkb = true, cc = true, r = 250, dly = 1.0, dmax = 900, ability = "giant_clown_melee_smash"},
	{pat = "giga_clown_melee_smash",  sh = "circle",  t = TIER_LETHAL, dt = "phys",  bkb = true, cc = true, r = 250, dly = 0.98, dmax = 1500, ability = "giga_clown_melee_smash"},
	{pat = "giga_clown_jump_smash",   sh = "circle",  t = TIER_LETHAL, dt = "phys",  bkb = true, cc = true, r = 375, dly = 1.05, dmax = 4200, ability = "giga_clown_jump_smash"},
	{pat = "giga_clown_earth_shock",  sh = "circle",  t = TIER_LETHAL, dt = "phys",  bkb = true, cc = true, r = 235, dly = 0.85, dmax = 1800, ability = "giga_clown_earth_shock"},
	{pat = "giga_frog_melee_smash",   sh = "circle",  t = TIER_HEAVY,  dt = "phys",  bkb = true, cc = true, r = 230, dly = 0.95, dmax = 1100, ability = "giga_frog_melee_smash"},
	{pat = "giga_frog_rock_throw",    sh = "circle",  t = TIER_LETHAL, dt = "phys",  cc = true, r = 225, dly = 0.95, dmax = 4000, ability = "giga_frog_rock_throw"},
	{pat = "ogre_seal_flop",          sh = "circle",  t = TIER_LETHAL, dt = "phys",  cc = true, r = 360, dly = 0.85, dmax = 1400, ability = "dark_carnival_undead_ogre_seal_flop"},
	{pat = "mecha_donkey_explosion_giga", sh = "circle", t = TIER_LETHAL, dt = "pure", bkb = true, r = 700, dly = 1.50, dmax = 99999, ability = "dark_carnival_mecha_donkey_explosion_giga"},
	{pat = "mecha_donkey_explosion_large", sh = "circle", t = TIER_LETHAL, dt = "pure", bkb = true, cc = true, r = 450, dly = 1.5, dmax = 2500, ability = "dark_carnival_mecha_donkey_explosion_large"},
	{pat = "swarm_beetle_explosion", sh = "circle", t = TIER_CHIP, dt = "none", r = 300, dly = 1.5, dmax = 350, ability = "dark_carnival_swarm_beetle_explosion"},
	{pat = "mecha_donkey_explosion",  sh = "circle",  t = TIER_LETHAL, dt = "pure",  bkb = true, r = 300, dly = 1.50, dmax = 1500, ability = "dark_carnival_mecha_donkey_explosion"},
	{pat = "gaoler_melee_smash",      sh = "circle",  t = TIER_HEAVY,  dt = "phys",  bkb = true, cc = true, r = 250, dly = 0.95, dmax = 3000, ability = "dark_carnival_gaoler_melee_smash"},
	{pat = "melee_smash",             sh = "circle",  t = TIER_HEAVY,  dt = "phys",  bkb = true, cc = true, r = 240, dly = 0.95, dmax = 1000},
	{pat = "undying_clown_decay",     sh = "circle",  t = TIER_HEAVY,  dt = "magic", r = 345, dly = 1.20, dmax = 750, ability = "dark_carnival_undying_clown_decay"},
	{pat = "naga_siren_ensnare",      sh = "circle",  t = TIER_HEAVY,  dt = "phys",  cc = true, r = 250, dly = 0.85, dmax = 500, ability = "dark_carnival_naga_siren_ensnare"},
	{pat = "elite_meteoric",          sh = "circle",  t = TIER_LETHAL, dt = "magic", cc = true, r = 275, dly = 2.30, dmax = 1400},
	{pat = "elite_clumsy_net",        sh = "circle",  t = TIER_HEAVY,  dt = "magic", cc = true, r = 240, dly = 0.85, dmax = 600},
	{pat = "elite_shock_bolt",        sh = "circle",  t = TIER_HEAVY,  dt = "magic", r = 250, dly = 0.80, dmax = 900},
	{pat = "cosmic_jelly_acid_pool", sh = "zone", t = TIER_HEAVY, dt = "magic", r = 330, dmax = 740, acid=true, ability="dark_carnival_cosmic_jelly_acid_burst"},
	{pat = "bounce_attack",         sh = "circle",    t = TIER_LETHAL, dt = "magic", cc = true, r = 220, dly = 1.25, dmax = 2500, ability = "dark_carnival_cogliacci_bounce_attack"},
	{pat = "cogliacci_whip",        sh = "circle",    t = TIER_LETHAL, dt = "magic", cc = true, r = 360, dly = 1.66, dmax = 3100, ability = "dark_carnival_cogliacci_whip"},
	{pat = "nether_blast",          nether_pre = true, sh = "circle",    t = TIER_HEAVY,  dt = "magic", r = 250, dly = 1.50, dmax = 475, enemy_only = true, ally_hero = "pugna", ability = "dark_carnival_pugna_automaton_nether_blast"},
	{pat = "freezing_field",        sh = "zone",      t = TIER_LETHAL, dt = "magic", r = 1000, dmax = 1400, enemy_only = true, ally_hero = "crystal_maiden", ability = "dark_carnival_morphling_automaton_crystal_maiden_freezing_field"},
	{pat = "shrapnel",              sh = "zone",      t = TIER_HEAVY,  dt = "magic", r = 300, dmax = 420, dly = 8.0, guarded = true, enemy_only = true, ally_hero = "sniper", ability = "dark_carnival_morphling_automaton_sniper_shrapnel"},
	{pat = "the_calling",           sh = "zone",      t = TIER_LETHAL, dt = "magic", cc = true, r = 550, dly = 8, dmax = 700, enemy_only = true, ally_hero = "muerta", ability = "dark_carnival_morphling_automaton_muerta_the_calling"},
	{pat = "spark_wraith",          sh = "zone",    t = TIER_LETHAL, dt = "magic", cc = true, r = 375, dly = 7.0, dmax = 910, enemy_only = true, ally_hero = "arc_warden", ability = "dark_carnival_morphling_automaton_arc_warden_spark_wraith"},
	{pat = "sun_strike",            sh = "circle",    t = TIER_LETHAL, dt = "pure",  bkb = true, r = 200, dly = 1.70, dmax = 1500, enemy_only = true, ally_hero = "invoker"},
	{pat = "torrent",               sh = "circle",    t = TIER_HEAVY,  dt = "magic", cc = true, r = 250, dly = 1.60, dmax = 900, enemy_only = true, ally_hero = "kunkka"},
	{pat = "calldown",              sh = "zone",      t = TIER_HEAVY,  dt = "magic", r = 340, dmax = 900},
	{pat = "fire_trap",             sh = "zone",      t = TIER_HEAVY,  dt = "magic", r = 260, dmax = 700},
}

local CAST_SKIP = {
	breathe_fire = true,
	pie_catapult_pie_launch                        = true,
	slime_launcher_area_ignite                     = true,
	dark_carnival_cogliacci_the_box_summons        = true,
	dark_carnival_cogliacci_wheel_of_wonder        = true,
	dark_carnival_cogliacci_bounce_attack          = true,
	dark_carnival_cogliacci_spotlight              = true,
	dark_carnival_cogliacci_whip                   = true,
	dark_carnival_cogliacci_unicycle_move          = true,
	dark_carnival_cogliacci_impalement_arts        = true,
	dark_carnival_pugna_automaton_decrepify        = true,
	dark_carnival_life_stealer_automaton_open_wounds = true,
	dark_carnival_morphling_automaton_oracle_fortunes_end = true,
	dark_carnival_morphling_automaton_void_spirit_aether_remnant = true,
	dark_carnival_morphling_automaton_tidal_wave   = true,
	dark_carnival_aghanim_shard_attack             = true,
	dark_carnival_aghanim_staff_beams              = true,
}

