__loaders["assets.dc_hazard"] = function()

local H = {}
local TIER_CHIP, TIER_HEAVY, TIER_LETHAL = 1, 2, 3
H.TIER_CHIP, H.TIER_HEAVY, H.TIER_LETHAL = TIER_CHIP, TIER_HEAVY, TIER_LETHAL

local KV_ABILITIES = {
	["breathe_fire"] = {t=2, sh="capsule", dt="pure", w=70, spd=1050},
	["dark_carnival_aghanim_crystal_attack"] = {t=3, sh="circle", dt="phys", cc=true, cp=0.5, r=250, dur=0.75, dmin=1950, dmax=2550},
	["dark_carnival_aghanim_shard_attack"] = {t=3, sh="capsule", dt="pure", cp=2, ch=10, w=50, spd=850, dmin=2450, dmax=3250},
	["dark_carnival_aghanim_spear"] = {t=3, sh="capsule", dt="magic", cc=true, w=90, d=10000, spd=1500, dmax=3200},
	["dark_carnival_aghanim_spell_swap"] = {t=2, sh="circle", dt="magic", cp=2, ch=7.5, r=450},
	["dark_carnival_aghanim_staff_beams"] = {t=2, sh="capsule", dt="magic", cp=2, ch=6, r=200, spd=420},
	["dark_carnival_aghanim_summon_portals"] = {t=3, sh="circle", dt="magic", pbaoe=true, cc=true, cp=1.4, ch=5, r=400, dmax=4900},
	["dark_carnival_axe_automaton_battle_hunger"] = {t=1, sh="buff", dt="none", cp=0.4},
	["dark_carnival_axe_automaton_berserkers_call"] = {t=3, sh="circle", dt="none", pbaoe=true, bkb=true, cc=true, cp=1, r=450, dmax=800},
	["dark_carnival_axe_automaton_counter_helix"] = {t=2, sh="circle", dt="pure", pbaoe=true, bkb=true, r=350, dmax=650},
	["dark_carnival_axe_automaton_culling_blade"] = {t=3, sh="circle", dt="phys", pbaoe=true, bkb=true, cp=0.6, r=320, dmax=1540},
	["dark_carnival_bashy_crush"] = {t=2, sh="circle", dt="phys", pbaoe=true, cc=true, cp=0.8, r=250, dur=1},
	["dark_carnival_broodmother_kidnap"] = {t=2, sh="tracking", dt="phys", bkb=true, cp=0.1, d=180, spd=1200, dur=3},
	["dark_carnival_broodmother_spin_web"] = {t=1, sh="circle", dt="none", cp=0.4, r=770},
	["dark_carnival_bubble_cannon"] = {t=1, sh="capsule", dt="magic", cp=1, ch=1.5, w=110, d=700, spd=400, dmax=100},
	["dark_carnival_cogliacci_bounce_attack"] = {t=3, sh="capsule", dt="magic", cc=true, cp=2, r=200, d=4000, spd=500, dur=3.5, dmin=1500, dmax=2500},
	["dark_carnival_cogliacci_impalement_arts"] = {t=3, sh="capsule", dt="magic", cc=true, cp=2, r=100, w=90, d=2000, dur=4, dmin=1800, dmax=2800},
	["dark_carnival_cogliacci_spotlight"] = {t=3, sh="safe_zone", dt="magic", cc=true, cp=2, ch=7, dly=1, r=305, w=175, spd=1050, dmin=1800, dmax=2550},
	["dark_carnival_cogliacci_the_box_summons"] = {t=2, sh="summon", dt="magic", cc=true, cp=0.5, dly=1, r=200, w=750, d=600, dur=1},
	["dark_carnival_cogliacci_transformation"] = {t=2, sh="circle", dt="none", cc=true, dly=3, r=130, d=2000, dur=5},
	["dark_carnival_cogliacci_unicycle_move"] = {t=3, sh="capsule", dt="phys", bkb=true, cc=true, cp=1.2, r=225, w=90, d=1200, spd=1800, dur=6, dmin=1820, dmax=3120},
	["dark_carnival_cogliacci_weak_man_tonic"] = {t=2, sh="tracking", dt="none", cc=true, cp=0.5, spd=1200, dur=0.4},
	["dark_carnival_cogliacci_wheel_of_wonder"] = {t=3, sh="donut", dt="pure", bkb=true, cp=2, ch=10, dly=0.4, r=70, d=400, spd=800, dmin=1500, dmax=2000},
	["dark_carnival_cogliacci_whip"] = {t=3, sh="cone", dt="magic", cc=true, ch=1.55, dly=1.66, r=350, w=450, ew=225, dur=0.5, dmin=2100, dmax=3100},
	["dark_carnival_cosmic_jelly_acid_burst"] = {t=1, sh="passive", dt="magic", dly=1.25, r=330, dur=3},
	["dark_carnival_cosmic_roshan_roar"] = {t=2, sh="circle", dt="magic", cc=true, r=5000, spd=2500, dur=10, dmin=200, dmax=200},
	["dark_carnival_death_prophet_spirit_siphon"] = {t=2, sh="target", dt="magic", cp=0.3, dur=6},
	["dark_carnival_event_npc_rubick_portal"] = {t=1, sh="passive", dt="none", r=72, dur=6.1},
	["dark_carnival_faceless_void_time_zone_bolt"] = {t=2, sh="capsule", dt="none", bkb=true, cp=0.4, r=375, w=100, spd=900, dur=5},
	["dark_carnival_flamethrower"] = {t=1, sh="cone", dt="magic", cp=1, ch=2, ang=0.45, r=750, dmax=175},
	["dark_carnival_frog_mystic_bloodlust"] = {t=1, sh="circle", dt="none", cp=0.35, r=550, dur=8},
	["dark_carnival_frog_mystic_bubble_lob"] = {t=3, sh="circle", dt="magic", cc=true, cp=0.45, r=275, dur=1.2, dmin=1050, dmax=1275},
	["dark_carnival_frog_shaman_fish_hex"] = {t=2, sh="capsule", dt="magic", cc=true, cp=0.7, r=110, d=1000, spd=900, dur=2},
	["dark_carnival_frog_shaman_swing"] = {t=2, sh="cone", dt="phys", cc=true, cp=0.85, ang=0.85, r=360, dmax=1200},
	["dark_carnival_frogmen_tendrils_of_the_deep"] = {t=1, sh="capsule", dt="magic", cp=0.75, w=110, d=600, spd=400, dur=0.5, dmin=216, dmax=233},
	["dark_carnival_gaoler_melee_smash"] = {t=3, sh="circle", dt="phys", bkb=true, cc=true, r=250, cast_range=450, dur=0.5, dmin=2750, dmax=3000},
	["dark_carnival_gaoler_shock"] = {t=3, sh="zone", dt="magic", pbaoe=true, cp=1.5, ch=5, r=345, dmax=1274},
	["dark_carnival_hero_cannonball_arena"] = {t=1, sh="passive", dt="none", r=250, d=75},
	["dark_carnival_lich_automaton_chain_frost_linear"] = {t=3, sh="capsule", dt="magic", cp=2, ch=4, w=75, d=3000, spd=700, dmax=1550},
	["dark_carnival_lich_automaton_hypothermia"] = {t=1, sh="buff", dt="pure", bkb=true, cp=0.8},
	["dark_carnival_lich_automaton_icicle"] = {t=3, sh="capsule", dt="magic", cp=0.8, w=100, d=2500, spd=1200, dmax=1350},
	["dark_carnival_lich_automaton_icicle_bomb"] = {t=3, sh="capsule", dt="magic", cp=0.75, w=100, d=2500, spd=1200, dmax=1350},
	["dark_carnival_lich_automaton_impending_gaze"] = {t=2, sh="buff", dt="none", cc=true, cp=0.3, dly=4, dur=2},
	["dark_carnival_lich_automaton_lich_frost_shield"] = {t=2, sh="zone", dt="magic", pbaoe=true, r=400, dmax=275},
	["dark_carnival_lich_automaton_lich_ice_spire"] = {t=2, sh="circle", dt="none", cp=0.3, r=550, d=600},
	["dark_carnival_life_stealer_automaton_infest"] = {t=3, sh="circle", dt="magic", pbaoe=true, bkb=true, cc=true, cp=0.2, r=450, dmax=750},
	["dark_carnival_life_stealer_automaton_infest_ally"] = {t=2, sh="circle", dt="magic", pbaoe=true, cp=0.2, r=450, dmax=685},
	["dark_carnival_life_stealer_automaton_open_wounds"] = {t=2, sh="capsule", dt="magic", cc=true, cp=1, w=275, d=1000, spd=1200, dmax=200},
	["dark_carnival_life_stealer_automaton_rage"] = {t=2, sh="buff", dt="none", dly=1, dur=6, dmin=90, dmax=90},
	["dark_carnival_life_stealer_automaton_swipe"] = {t=2, sh="cone", dt="phys", bkb=true, cc=true, cp=0.36, ang=0.7, r=500, dmax=460},
	["dark_carnival_lifestealer_enraged_pulse"] = {t=2, sh="circle", dt="magic", pbaoe=true, cc=true, r=350, dmax=350},
	["dark_carnival_mecha_donkey_explosion"] = {t=3, sh="circle", dt="none", pbaoe=true, dly=1.5, r=300, dmin=1500, dmax=1500},
	["dark_carnival_mecha_donkey_explosion_giga"] = {t=3, sh="circle", dt="pure", pbaoe=true, bkb=true, dly=1.5, r=700, dmax=99999},
	["dark_carnival_mecha_donkey_explosion_large"] = {t=3, sh="circle", dt="none", pbaoe=true, cc=true, dly=1.5, r=450, dur=0.5, dmin=2500, dmax=2500},
	["dark_carnival_monkey_king_boundless_strike"] = {t=2, sh="capsule", dt="phys", cc=true, cp=0.6, w=175, d=900, no_lazy=true},
	["dark_carnival_morphling_automaton_agi_adaptive_strike"] = {t=2, sh="circle", dt="magic", cc=true, ch=1, dly=1.4, r=350, dur=1.2},
	["dark_carnival_morphling_automaton_agi_waveform"] = {t=2, sh="capsule", dt="magic", cp=0.25, w=300, d=925, spd=1250, dmax=800},
	["dark_carnival_morphling_automaton_arc_warden_spark_wraith"] = {t=3, sh="circle", dt="magic", cc=true, cp=0.3, dly=1.5, r=375, spd=450, dur=7, dmin=650, dmax=910},
	["dark_carnival_morphling_automaton_axe_culling_blade"] = {t=3, sh="circle", dt="pure", pbaoe=true, bkb=true, dly=2.7, r=420, d=500, dmax=2000},
	["dark_carnival_morphling_automaton_bex_shriek"] = {t=2, sh="cone", dt="magic", cp=0.5, ch=6, ang=0.45, r=1100, dmax=750},
	["dark_carnival_morphling_automaton_crystal_maiden_freezing_field"] = {t=3, sh="zone", dt="magic", pbaoe=true, ch=8, r=1000, dmax=1400},
	["dark_carnival_morphling_automaton_dark_seer_ion_shell"] = {t=1, sh="zone", dt="magic", cp=0.2, dly=1, r=360, dur=8, dmin=350, dmax=490},
	["dark_carnival_morphling_automaton_dawnbreaker_starbreaker"] = {t=3, sh="capsule", dt="phys", bkb=true, cc=true, cp=0.5, w=300, d=660, dmax=840},
	["dark_carnival_morphling_automaton_gyrocopter_homing_missile"] = {t=3, sh="tracking", dt="magic", cc=true, cp=0.5, r=200, spd=200, dur=1.8, dmin=1800, dmax=2520},
	["dark_carnival_morphling_automaton_hoodwink_sharpshooter"] = {t=3, sh="capsule", dt="magic", w=125, d=3000, spd=2200, dmax=2520},
	["dark_carnival_morphling_automaton_invoker_chaos_meteor"] = {t=2, sh="zone", dt="magic", cp=0.3, dly=0.4, r=150, spd=600, dur=3, dmin=500, dmax=700},
	["dark_carnival_morphling_automaton_keeper_of_the_light_will_o_wisp"] = {t=1, sh="circle", dt="magic", cp=0.1, r=825, dur=1.85, dmin=85, dmax=125},
	["dark_carnival_morphling_automaton_kez_raptor_dance"] = {t=3, sh="circle", dt="pure", pbaoe=true, bkb=true, cp=1, r=750, dmax=1200},
	["dark_carnival_morphling_automaton_kunkka_ghostship"] = {t=2, sh="capsule", dt="magic", cc=true, cp=0.3, w=325, d=2000, spd=650, dmax=950},
	["dark_carnival_morphling_automaton_largo_bullbelly_blitz"] = {t=2, sh="circle", dt="magic", pbaoe=true, r=600, pulse=1, pulses=5, dmax=840},
	["dark_carnival_morphling_automaton_legion_commander_press_the_attack"] = {t=1, sh="circle", dt="none", cp=0.2, r=800, dur=12},
	["dark_carnival_morphling_automaton_lina_dragon_slave"] = {t=3, sh="capsule", dt="magic", cp=2.75, w=250, d=1500, spd=300, dmax=1000},
	["dark_carnival_morphling_automaton_marci_dispose"] = {t=2, sh="circle", dt="magic", cp=0.1, r=250, dur=0.8, dmin=600, dmax=840},
	["dark_carnival_morphling_automaton_mars_soldier_spear"] = {t=3, sh="passive", dt="magic", cc=true, w=125, d=2700, spd=1400, dur=0.5, dmin=600, dmax=800},
	["dark_carnival_morphling_automaton_mirana_starstorm"] = {t=1, sh="circle", dt="magic", cp=0.4, ch=5, r=110, d=150, dur=0.6, dmin=350, dmax=490},
	["dark_carnival_morphling_automaton_morph_dazzle_poison_touch"] = {t=1, sh="buff", dt="magic", cp=0.3, dur=6, dmin=200, dmax=200},
	["dark_carnival_morphling_automaton_morph_kunkka_ghost_ship"] = {t=2, sh="buff", dt="magic", cp=0.3, dur=8, dmin=550, dmax=770},
	["dark_carnival_morphling_automaton_morph_snapfire_scatterblast"] = {t=1, sh="buff", dt="none", cp=0.3},
	["dark_carnival_morphling_automaton_morph_venomancer_plague_ward"] = {t=1, sh="circle", dt="magic", cp=0.3, r=300, dur=8},
	["dark_carnival_morphling_automaton_morph_void_spirit_aether_remnant"] = {t=2, sh="buff", dt="magic", cc=true, cp=0.3, dur=8},
	["dark_carnival_morphling_automaton_muerta_the_calling"] = {t=3, sh="zone", dt="magic", cc=true, cp=0.1, r=150, d=400, dur=8, dmin=500, dmax=700},
	["dark_carnival_morphling_automaton_oracle_fortunes_end"] = {t=2, sh="capsule", dt="magic", cc=true, ch=2.5, w=100, d=2000, spd=1200, dmax=840},
	["dark_carnival_morphling_automaton_snapfire_scatterblast"] = {t=3, sh="capsule", dt="magic", cp=0.4, w=300, ew=700, d=1400, spd=3000, dmax=1680, no_lazy=true},
	["dark_carnival_morphling_automaton_sniper_shrapnel"] = {t=1, sh="zone", dt="magic", cp=0.4, dly=0.8, r=300, dur=8, dmin=300, dmax=420},
	["dark_carnival_morphling_automaton_spirit_breaker_nether_strike"] = {t=3, sh="circle", dt="magic", pbaoe=true, cc=true, cp=1.2, r=350, dmax=2100},
	["dark_carnival_morphling_automaton_str_adaptive_strike"] = {t=2, sh="circle", dt="magic", pbaoe=true, cc=true, cp=0.2, dly=1.4, r=450, dur=3.6},
	["dark_carnival_morphling_automaton_str_waveform"] = {t=2, sh="capsule", dt="magic", cp=1.2, w=250, d=2000, spd=1250, dmax=800},
	["dark_carnival_morphling_automaton_techies_suicide"] = {t=3, sh="circle", dt="magic", cc=true, cp=1, r=480, dur=1.2, dmin=1100, dmax=1540},
	["dark_carnival_morphling_automaton_tidal_wave"] = {t=3, sh="capsule", dt="magic", cc=true, cp=2, w=300, d=2000, spd=400, depth=100, dmax=1000},
	["dark_carnival_morphling_automaton_timbersaw_chakram"] = {t=1, sh="circle", dt="pure", cp=0.3, r=250, dur=2, dmin=300, dmax=420},
	["dark_carnival_morphling_automaton_troll_warlord_berserkers_rage"] = {t=1, sh="passive", dt="phys", bkb=true, dur=2, dmin=100, dmax=140},
	["dark_carnival_morphling_automaton_troll_warlord_fervor"] = {t=2, sh="passive", dt="none", r=80, spd=1200, dmin=400, dmax=560},
	["dark_carnival_morphling_automaton_ursa_earthshock"] = {t=3, sh="circle", dt="magic", pbaoe=true, cp=1.5, r=450, dmax=1200},
	["dark_carnival_morphling_automaton_venomancer_venomous_gale"] = {t=1, sh="capsule", dt="magic", r=125, d=800, spd=1200, dur=10, dmin=200, dmax=280},
	["dark_carnival_morphling_automaton_void_spirit_aether_remnant"] = {t=3, sh="capsule", dt="magic", cc=true, cp=0.2, dly=0.5, r=160, d=1000, spd=900, dur=12, dmin=600, dmax=840},
	["dark_carnival_morphling_automaton_windrunner_focus_fire"] = {t=1, sh="circle", dt="phys", bkb=true, dly=0.4, r=100, dur=5, dmin=300, dmax=420},
	["dark_carnival_mystery_box_arena"] = {t=1, sh="passive", dt="none", dly=1.4, r=380, d=500, dur=1.5},
	["dark_carnival_naga_siren_ensnare"] = {t=3, sh="circle", dt="phys", cc=true, cp=0.5, dly=0.75, r=250, spd=900, dur=1.5, dmin=700, dmax=710},
	["dark_carnival_nyx_assassin_impale"] = {t=2, sh="capsule", dt="magic", cc=true, cp=0.4, w=155, d=500, spd=500, dur=1, dmin=303, dmax=356},
	["dark_carnival_nyx_assassin_spiked_carapace"] = {t=2, sh="buff", dt="pure", cc=true, cp=0.4, dur=3},
	["dark_carnival_primal_beast_boss_onslaught"] = {t=2, sh="tracking", dt="none", bkb=true, cc=true, cp=0.05, dly=2.5, r=220, spd=1700, dur=1.3},
	["dark_carnival_primal_beast_pulverize"] = {t=3, sh="circle", dt="magic", pbaoe=true, bkb=true, cc=true, ch=3, r=600, dmax=1200},
	["dark_carnival_primal_beast_trample"] = {t=2, sh="zone", dt="magic", pbaoe=true, cp=0.25, r=330, dmax=510},
	["dark_carnival_primal_beast_uproar"] = {t=1, sh="buff", dt="none"},
	["dark_carnival_primal_spring"] = {t=1, sh="circle", dt="magic", ch=1, r=375, dur=4, dmin=100, dmax=100},
	["dark_carnival_pugna_automaton_decrepify"] = {t=1, sh="buff", dt="magic", cp=2.5, dmax=345},
	["dark_carnival_pugna_automaton_life_drain"] = {t=2, sh="circle", dt="magic", cp=0.2, ch=10, r=1200, dmin=86, dmax=120},
	["dark_carnival_pugna_automaton_nether_blast"] = {t=2, sh="circle", dt="magic", cp=0.2, ch=2, dly=1.5, r=250, dmin=340, dmax=475},
	["dark_carnival_pugna_automaton_nether_ward_swap"] = {t=2, sh="circle", dt="none", cp=0.1, ch=2.5, r=750},
	["dark_carnival_pugna_automaton_summon_wards"] = {t=2, sh="circle", dt="none", cp=0.2, r=1400, d=1200, dur=60, dmin=88, dmax=123},
	["dark_carnival_rolling_globe_arena"] = {t=2, sh="passive", dt="none", cc=true, r=80, d=150, dur=0.5},
	["dark_carnival_roshan_grab_and_throw"] = {t=3, sh="tracking", dt="pure", bkb=true, cp=0.25, ch=0.84, spd=1500, dur=0.8, dmin=100000, dmax=100000},
	["dark_carnival_side_gunner"] = {t=1, sh="passive", dt="none", r=700},
	["dark_carnival_smashy_crush"] = {t=2, sh="circle", dt="phys", pbaoe=true, cc=true, cp=1.5, r=700, dur=1},
	["dark_carnival_splitting_horror_eldritch_grasp"] = {t=3, sh="capsule", dt="magic", cc=true, cp=1.5, w=110, d=1100, spd=1100, dmax=250, no_lazy=true},
	["dark_carnival_sven_automaton_cleave_wave"] = {t=3, sh="capsule", dt="magic", cp=0.5, w=150, d=5000, spd=1200, dmax=1715},
	["dark_carnival_sven_automaton_cleaving_strike"] = {t=3, sh="cone", dt="phys", bkb=true, cc=true, cp=0.5, ang=1.22, r=500, dmax=2730},
	["dark_carnival_sven_automaton_gods_strength"] = {t=1, sh="buff", dt="none", cp=0.3},
	["dark_carnival_sven_automaton_storm_hammer"] = {t=2, sh="tracking", dt="magic", cc=true, cp=0.4, r=275, spd=900, dur=1.6},
	["dark_carnival_sven_automaton_warcry_orbit"] = {t=2, sh="circle", dt="magic", cp=0.6, r=250, d=2000},
	["dark_carnival_swarm_beetle_explosion"] = {t=1, sh="circle", dt="none", pbaoe=true, dly=1.5, r=300, dmin=350, dmax=350},
	["dark_carnival_tendril_of_beyond_strike"] = {t=3, sh="capsule", dt="phys", bkb=true, cc=true, cp=1.2, w=175, d=740, dur=0.6, dmax=900, no_lazy=true},
	["dark_carnival_tidehunter_automaton_anchor_smash"] = {t=2, sh="circle", dt="phys", pbaoe=true, bkb=true, ch=1.5, dly=1.45, r=475, dmax=450},
	["dark_carnival_tidehunter_automaton_backstroke"] = {t=2, sh="capsule", dt="magic", cp=1, w=200, d=3000, spd=675, dmax=600},
	["dark_carnival_tidehunter_automaton_dead_in_the_water"] = {t=2, sh="tracking", dt="magic", cp=0.3, d=350, spd=1000, dur=30},
	["dark_carnival_tidehunter_automaton_gush"] = {t=2, sh="capsule", dt="magic", cp=1, w=250, d=5000, spd=545, dmax=575},
	["dark_carnival_tidehunter_automaton_ravage"] = {t=3, sh="donut", dt="magic", cc=true, cp=0.3, ch=1.7, r=20000, spd=665, band=300, dmax=500},
	["dark_carnival_tight_rope_dagger_thrower"] = {t=1, sh="passive", dt="none", dly=5, w=16, d=220, dur=1.2},
	["dark_carnival_tight_rope_jump"] = {t=2, sh="circle", dt="none", cc=true, r=100, d=140, dur=0.4},
	["dark_carnival_tree_dance"] = {t=2, sh="tracking", dt="none", cc=true, cp=0.2, d=1850, spd=600, dur=3},
	["dark_carnival_undead_ogre_seal_flop"] = {t=3, sh="capsule", dt="phys", cc=true, cp=0.4, w=360, d=850, spd=550, dmax=1200},
	["dark_carnival_undead_tusk_bone_ball"] = {t=3, sh="tracking", dt="magic", cc=true, cp=0.1, dly=1.5, r=220, spd=350, dur=4, dmin=600, dmax=638},
	["dark_carnival_undead_tusk_walrus_kick"] = {t=2, sh="cone", dt="magic", bkb=true, cc=true, cp=1, ang=0.65, r=320, dmax=1700},
	["dark_carnival_undying_clown_decay"] = {t=1, sh="circle", dt="magic", cp=0.3, dly=1.2, r=345, dur=20, dmin=475, dmax=500},
	["dark_carnival_undying_clown_tombstone"] = {t=1, sh="circle", dt="none", bkb=true, cp=0.6, r=1100, dur=15},
	["dark_carnival_undying_clown_zombie_bite"] = {t=3, sh="cone", dt="magic", cp=1, ang=0.85, r=360, dmax=1400},
	["dark_carnival_unicycle_race_track"] = {t=2, sh="passive", dt="none", cc=true, r=70, d=400},
	["dark_carnival_whoopie_blast"] = {t=2, sh="capsule", dt="magic", cp=1, w=140, d=1200, spd=600, dmax=490},
	["darkcarnival_slark_dark_pact"] = {t=1, sh="circle", dt="magic", pbaoe=true, cp=0, dly=1.5, r=325, dur=1, dmin=75, dmax=300},
	["darkcarnival_slark_pounce"] = {t=2, sh="capsule", dt="none", cc=true, r=95, d=700, spd=933, dur=3.25},
	["frog_emerge"] = {t=2, sh="circle", dt="magic", cc=true, cp=1.7, r=300, dmax=420},
	["frog_submerge"] = {t=1, sh="buff", dt="none", cp=0.7},
	["giant_clown_melee_smash"] = {t=2, sh="circle", dt="phys", bkb=true, cc=true, r=225, cast_range=350, dur=0.6},
	["giga_clown_earth_shock"] = {t=3, sh="circle", dt="phys", pbaoe=true, bkb=true, cc=true, r=225, dmax=1750},
	["giga_clown_jump_smash"] = {t=3, sh="circle", dt="phys", pbaoe=true, bkb=true, cc=true, cp=0.6, r=375, dmax=1800},
	["giga_clown_melee_smash"] = {t=2, sh="circle", dt="phys", bkb=true, cc=true, r=250, cast_range=500, dur=1.2},
	["giga_frog_melee_smash"] = {t=2, sh="circle", dt="phys", bkb=true, cc=true, r=230, cast_range=400, dur=0.9},
	["giga_frog_rock_throw"] = {t=3, sh="circle", dt="phys", cc=true, cp=0.5, r=225, dur=1.4, dmin=2750, dmax=3000},
	["jester_arrow_barrage"] = {t=2, sh="capsule", dt="phys", bkb=true, cp=1, ch=1, w=140, d=1400, spd=1200, dmax=280},
	["jester_summon_jack_in_the_box"] = {t=1, sh="summon", dt="phys", bkb=true, r=330, spd=2000, dur=1.5},
	["largo_dc_catchy_lick"] = {t=2, sh="circle", dt="magic", cc=true, cp=0.2, r=90, dur=0.3, dmin=85, dmax=340},
	["legion_commander_gladiators_unite"] = {t=1, sh="circle", dt="none", cp=0.3, r=625, dur=12},
	["monkey_king_primal_spring"] = {t=1, sh="circle", dt="magic", ch=1.75, r=415, dur=4, dmin=321, dmax=321},
	["muerta_spectral_blast"] = {t=2, sh="capsule", dt="magic", cc=true, cp=0.2, w=100, spd=2500, dur=3, dmin=150, dmax=150},
	["pie_catapult_pie_launch"] = {t=2, sh="circle", dt="magic", cp=0.7, r=275, spd=950, dur=3, dmin=850, dmax=850},
	["ranged_clown_attack"] = {t=1, sh="capsule", dt="phys", bkb=true, cp=0.8, w=80, d=1452, spd=950, dmax=275},
	["sandstinger_burrowstrike"] = {t=3, sh="capsule", dt="magic", cc=true, cp=0.9, dly=1, r=300, d=1550, spd=1100, dur=1, dmin=1900, dmax=2100},
	["sandstinger_stinger"] = {t=3, sh="cone", dt="phys", cp=1.2, ang=0.65, r=420, dmax=2100},
	["sandstinger_tail_slam"] = {t=3, sh="cone", dt="phys", cc=true, cp=2.1, ang=0.7, r=480, dmax=4200},
	["slime_launcher_area_ignite"] = {t=1, sh="capsule", dt="phys", cp=0.45, r=250, spd=700, dur=1, dmin=38, dmax=41},
	["snail_trebuchet_rock_cluster"] = {t=3, sh="circle", dt="magic", cc=true, cp=0.7, dly=0.4, r=150, d=600, spd=700, dur=0.75, dmin=700, dmax=700},
	["undying_tombstone_zombie_deathstrike"] = {t=1, sh="passive", dt="none", bkb=true, r=1200, dur=2.5},
	["unicycle_race_bananas"] = {t=1, sh="circle", dt="none", r=100, dur=1.5},
	["unicycle_race_summon_unicycle"] = {t=2, sh="circle", dt="none", cc=true, cp=0.5, r=75, d=100, dur=10},
	["warlock_golem_flaming_fists"] = {t=1, sh="passive", dt="pure", bkb=true, r=300, dmin=40, dmax=60},
	["warlock_golem_permanent_immolation"] = {t=1, sh="passive", dt="magic", r=300, dmin=30, dmax=60},
}
H.KV_ABILITIES = KV_ABILITIES

H.UNIT_GEOMETRY_KEYS = {
	["breathe_fire"] = {radius="start_radius", speed="speed"},
	["dark_carnival_aghanim_blink"] = {speed="travel_speed"},
	["dark_carnival_aghanim_crystal_attack"] = {radius="explosion_radius"},
	["dark_carnival_aghanim_shard_attack"] = {width="spiral_projectile_width", speed="spiral_projectile_speed"},
	["dark_carnival_aghanim_spear"] = {width="spear_width", speed="spear_speed"},
	["dark_carnival_aghanim_spell_swap"] = {radius="revive_crystal_orbit_radius"},
	["dark_carnival_aghanim_staff_beams"] = {radius="beam_radius", speed="beam_speed"},
	["dark_carnival_aghanim_summon_portals"] = {radius="staff_crush_radius"},
	["dark_carnival_axe_automaton_battle_hunger"] = {radius="radius"},
	["dark_carnival_axe_automaton_berserkers_call"] = {radius="radius"},
	["dark_carnival_axe_automaton_counter_helix"] = {radius="radius"},
	["dark_carnival_bashy_crush"] = {radius="crush_radius"},
	["dark_carnival_broodmother_kidnap"] = {speed="projectile_speed"},
	["dark_carnival_broodmother_spin_web"] = {radius="web_radius"},
	["dark_carnival_bubble_cannon"] = {radius="radius", speed="speed"},
	["dark_carnival_cogliacci_bounce_attack"] = {radius="impact_radius", speed="roll_speed"},
	["dark_carnival_cogliacci_impalement_arts"] = {radius="orbit_start_radius", width="dagger_width"},
	["dark_carnival_cogliacci_spotlight"] = {radius="radius", width="hook_width", speed="hook_speed"},
	["dark_carnival_cogliacci_the_box_summons"] = {radius="radius", width="box_arc_half_width"},
	["dark_carnival_cogliacci_transformation"] = {radius="howling_mass_ball_radius"},
	["dark_carnival_cogliacci_unicycle_move"] = {radius="hit_radius", width="scuttle_dagger_width", speed="speed"},
	["dark_carnival_cogliacci_wheel_of_wonder"] = {radius="wheel_radius", speed="wheel_speed"},
	["dark_carnival_cogliacci_whip"] = {radius="crack_scatter_radius", width="start_width"},
	["dark_carnival_cosmic_jelly_acid_burst"] = {radius="radius"},
	["dark_carnival_cosmic_roshan_roar"] = {radius="radius", speed="speed"},
	["dark_carnival_event_npc_rubick_portal"] = {radius="plate_trigger_radius"},
	["dark_carnival_faceless_void_time_walk"] = {speed="speed"},
	["dark_carnival_faceless_void_time_zone_bolt"] = {radius="zone_radius", width="width", speed="speed"},
	["dark_carnival_flamethrower"] = {radius="radius", speed="speed"},
	["dark_carnival_frog_mystic_bloodlust"] = {radius="radius"},
	["dark_carnival_frog_mystic_bubble_lob"] = {radius="radius"},
	["dark_carnival_frog_shaman_fish_hex"] = {radius="projectile_radius", speed="projectile_speed"},
	["dark_carnival_frog_shaman_swing"] = {radius="damage_radius"},
	["dark_carnival_frogmen_tendrils_of_the_deep"] = {width="projectile_width", speed="speed"},
	["dark_carnival_gaoler_melee_smash"] = {radius="impact_radius"},
	["dark_carnival_gaoler_shock"] = {radius="start_radius"},
	["dark_carnival_lich_automaton_chain_frost_linear"] = {radius="radius", speed="projectile_speed"},
	["dark_carnival_lich_automaton_dead_mans_drift"] = {speed="drift_speed"},
	["dark_carnival_lich_automaton_hypothermia"] = {radius="blast_radius", speed="blast_speed"},
	["dark_carnival_lich_automaton_icicle"] = {width="projectile_width", speed="projectile_speed"},
	["dark_carnival_lich_automaton_icicle_bomb"] = {radius="explosion_radius", width="icicle_width", speed="projectile_speed"},
	["dark_carnival_lich_automaton_lich_frost_shield"] = {radius="radius"},
	["dark_carnival_lich_automaton_lich_ice_spire"] = {radius="aura_radius"},
	["dark_carnival_life_stealer_automaton_infest"] = {radius="explosion_radius"},
	["dark_carnival_life_stealer_automaton_infest_ally"] = {radius="explosion_radius"},
	["dark_carnival_life_stealer_automaton_open_wounds"] = {radius="radius"},
	["dark_carnival_life_stealer_automaton_swipe"] = {radius="radius"},
	["dark_carnival_mecha_donkey_explosion"] = {radius="radius"},
	["dark_carnival_mecha_donkey_explosion_giga"] = {radius="radius"},
	["dark_carnival_mecha_donkey_explosion_large"] = {radius="radius"},
	["dark_carnival_monkey_king_boundless_strike"] = {radius="strike_radius"},
	["dark_carnival_morphling_automaton_agi_adaptive_strike"] = {impact_delay="impact_delay", radius="radius", strike_count="strike_count", stun_duration="stun_duration"},
	["dark_carnival_morphling_automaton_agi_waveform"] = {speed="speed", width="width"},
	["dark_carnival_morphling_automaton_arc_warden_spark_wraith"] = {activation_delay="activation_delay", duration="duration", ministun_duration="ministun_duration", radius="radius", scatter_min_radius_pct="scatter_min_radius_pct", scatter_radius="scatter_radius", think_interval="think_interval", wraith_count="wraith_count", wraith_speed="wraith_speed"},
	["dark_carnival_morphling_automaton_axe_culling_blade"] = {cull_delay="cull_delay", cull_radius="cull_radius"},
	["dark_carnival_morphling_automaton_bex_shriek"] = {channel_duration="channel_duration", projectile_count="projectile_count", projectile_speed="projectile_speed", projectile_width_end="projectile_width_end", projectile_width_start="projectile_width_start"},
	["dark_carnival_morphling_automaton_crystal_maiden_freezing_field"] = {explosion_interval="explosion_interval", explosion_radius="explosion_radius", movespeed_slow="movespeed_slow", radius="radius", slow_duration="slow_duration"},
	["dark_carnival_morphling_automaton_dark_seer_ion_shell"] = {duration="duration", landing_delay="landing_delay", radius="radius", scatter_min_radius_pct="scatter_min_radius_pct", scatter_radius="scatter_radius", shell_count="shell_count", tick_interval="tick_interval"},
	["dark_carnival_morphling_automaton_dawnbreaker_starbreaker"] = {duration="duration", movement_distance="movement_distance", smash_distance_from_hero="smash_distance_from_hero", smash_radius="smash_radius", smash_stun_duration="smash_stun_duration", sweep_slow_duration="sweep_slow_duration", swipe_radius="swipe_radius"},
	["dark_carnival_morphling_automaton_dazzle_poison_touch"] = {projectile_speed="projectile_speed"},
	["dark_carnival_morphling_automaton_gyrocopter_homing_missile"] = {radius="radius", speed="speed", stun_duration="stun_duration"},
	["dark_carnival_morphling_automaton_hoodwink_sharpshooter"] = {arrow_range="arrow_range", arrow_speed="arrow_speed", arrow_width="arrow_width", max_charge_time="max_charge_time", max_slow_debuff_duration="max_slow_debuff_duration", recoil_distance="recoil_distance", recoil_duration="recoil_duration"},
	["dark_carnival_morphling_automaton_invoker_chaos_meteor"] = {area_of_effect="area_of_effect", burn_duration="burn_duration", damage_interval="damage_interval", meteor_count="meteor_count", meteor_interval="meteor_interval", travel_speed="travel_speed", vision_distance="vision_distance"},
	["dark_carnival_morphling_automaton_keeper_of_the_light_will_o_wisp"] = {fixed_movement_speed="fixed_movement_speed", hit_count="hit_count", off_duration="off_duration", off_duration_initial="off_duration_initial", on_count="on_count", on_duration="on_duration", radius="radius"},
	["dark_carnival_morphling_automaton_kez_raptor_dance"] = {radius="radius", strike_interval="strike_interval"},
	["dark_carnival_morphling_automaton_kunkka_ghostship"] = {ghostship_distance="ghostship_distance", ghostship_speed="ghostship_speed", ghostship_width="ghostship_width", stun_duration="stun_duration"},
	["dark_carnival_morphling_automaton_largo_bullbelly_blitz"] = {move_speed="move_speed", pulse_interval="pulse_interval", radius="radius"},
	["dark_carnival_morphling_automaton_legion_commander_press_the_attack"] = {duration="duration", move_speed="move_speed", radius="radius"},
	["dark_carnival_morphling_automaton_lina_dragon_slave"] = {burn_duration="burn_duration", dragon_slave_count="dragon_slave_count", dragon_slave_distance="dragon_slave_distance", dragon_slave_speed="dragon_slave_speed", dragon_slave_width_end="dragon_slave_width_end", dragon_slave_width_initial="dragon_slave_width_initial", trail_duration="trail_duration", trail_radius="trail_radius"},
	["dark_carnival_morphling_automaton_marci_dispose"] = {air_duration="air_duration", debuff_duration="debuff_duration", grab_radius="grab_radius", landing_radius="landing_radius", throw_distance_behind="throw_distance_behind"},
	["dark_carnival_morphling_automaton_mars_soldier_spear"] = {knockback_distance="knockback_distance", knockback_duration="knockback_duration", soldier_linger_duration="soldier_linger_duration", spear_range="spear_range", spear_speed="spear_speed", spear_width="spear_width", stun_duration="stun_duration"},
	["dark_carnival_morphling_automaton_mars_spear"] = {soldier_count="soldier_count", soldier_distance="soldier_distance", soldier_interval="soldier_interval", telegraph_duration="telegraph_duration"},
	["dark_carnival_morphling_automaton_mirana_starstorm"] = {star_duration="star_duration", star_interval="star_interval", star_min_distance="star_min_distance", star_radius="star_radius", star_scatter_radius="star_scatter_radius"},
	["dark_carnival_morphling_automaton_modes"] = {agi_move_speed="agi_move_speed", str_move_speed="str_move_speed"},
	["dark_carnival_morphling_automaton_morph_arc_warden_spark_wraith"] = {intro_duration="intro_duration", linger_duration="linger_duration", morph_max_duration="morph_max_duration", move_speed_slow_pct="move_speed_slow_pct"},
	["dark_carnival_morphling_automaton_morph_axe_culling_blade"] = {intro_duration="intro_duration", morph_max_duration="morph_max_duration"},
	["dark_carnival_morphling_automaton_morph_bex_shriek"] = {attack_projectile_speed="attack_projectile_speed", attack_range_bonus="attack_range_bonus", attack_range_min="attack_range_min", attack_speed="attack_speed", debuff_duration="debuff_duration", intro_duration="intro_duration", linger_duration="linger_duration", madness_recovery_delay="madness_recovery_delay", morph_max_duration="morph_max_duration", movement_speed_pct="movement_speed_pct", tick_interval="tick_interval"},
	["dark_carnival_morphling_automaton_morph_crystal_maiden_freezing_field"] = {intro_duration="intro_duration", morph_max_duration="morph_max_duration"},
	["dark_carnival_morphling_automaton_morph_dark_seer_ion_shell"] = {intro_duration="intro_duration", linger_duration="linger_duration", morph_max_duration="morph_max_duration"},
	["dark_carnival_morphling_automaton_morph_dawnbreaker_starbreaker"] = {intro_duration="intro_duration", linger_duration="linger_duration", morph_max_duration="morph_max_duration"},
	["dark_carnival_morphling_automaton_morph_dazzle_poison_touch"] = {intro_duration="intro_duration", linger_duration="linger_duration", morph_max_duration="morph_max_duration", poison_duration="poison_duration"},
	["dark_carnival_morphling_automaton_morph_gyrocopter_homing_missile"] = {intro_duration="intro_duration", morph_max_duration="morph_max_duration"},
	["dark_carnival_morphling_automaton_morph_hoodwink_sharpshooter"] = {arrow_width="arrow_width", charge_time="charge_time", intro_duration="intro_duration", morph_max_duration="morph_max_duration"},
	["dark_carnival_morphling_automaton_morph_invoker_chaos_meteor"] = {intro_duration="intro_duration", morph_max_duration="morph_max_duration"},
	["dark_carnival_morphling_automaton_morph_keeper_of_the_light_will_o_wisp"] = {intro_duration="intro_duration", linger_duration="linger_duration", morph_max_duration="morph_max_duration"},
	["dark_carnival_morphling_automaton_morph_kez_raptor_dance"] = {intro_duration="intro_duration", morph_max_duration="morph_max_duration"},
	["dark_carnival_morphling_automaton_morph_kunkka_ghost_ship"] = {intro_duration="intro_duration", morph_max_duration="morph_max_duration", pass_through_slow_duration="pass_through_slow_duration"},
	["dark_carnival_morphling_automaton_morph_largo_amphibian_rhapsody"] = {intro_duration="intro_duration", linger_duration="linger_duration", morph_max_duration="morph_max_duration"},
	["dark_carnival_morphling_automaton_morph_legion_commander_press_the_attack"] = {intro_duration="intro_duration", linger_duration="linger_duration", morph_max_duration="morph_max_duration", summon_count="summon_count", summon_distance="summon_distance"},
	["dark_carnival_morphling_automaton_morph_lina_dragon_slave"] = {intro_duration="intro_duration", morph_max_duration="morph_max_duration"},
	["dark_carnival_morphling_automaton_morph_marci_dispose"] = {intro_duration="intro_duration", morph_max_duration="morph_max_duration"},
	["dark_carnival_morphling_automaton_morph_mars_spear"] = {intro_duration="intro_duration", morph_max_duration="morph_max_duration"},
	["dark_carnival_morphling_automaton_morph_mirana_starstorm"] = {intro_duration="intro_duration", morph_max_duration="morph_max_duration"},
	["dark_carnival_morphling_automaton_morph_muerta_the_calling"] = {intro_duration="intro_duration", morph_max_duration="morph_max_duration"},
	["dark_carnival_morphling_automaton_morph_oracle_fortunes_end"] = {intro_duration="intro_duration", linger_duration="linger_duration", morph_max_duration="morph_max_duration"},
	["dark_carnival_morphling_automaton_morph_snapfire_scatterblast"] = {blast_width_end="blast_width_end", blast_width_initial="blast_width_initial", charge_time="charge_time", intro_duration="intro_duration", morph_max_duration="morph_max_duration", point_blank_range="point_blank_range"},
	["dark_carnival_morphling_automaton_morph_sniper_shrapnel"] = {intro_duration="intro_duration", morph_max_duration="morph_max_duration"},
	["dark_carnival_morphling_automaton_morph_spirit_breaker_nether_strike"] = {intro_duration="intro_duration", linger_duration="linger_duration", morph_max_duration="morph_max_duration"},
	["dark_carnival_morphling_automaton_morph_techies_blastoff"] = {intro_duration="intro_duration", morph_max_duration="morph_max_duration"},
	["dark_carnival_morphling_automaton_morph_timbersaw_chakram"] = {intro_duration="intro_duration", morph_max_duration="morph_max_duration"},
	["dark_carnival_morphling_automaton_morph_troll_warlord_fervor"] = {attack_duration="attack_duration", attack_range="attack_range", intro_duration="intro_duration", morph_max_duration="morph_max_duration"},
	["dark_carnival_morphling_automaton_morph_ursa_earthshock"] = {intro_duration="intro_duration", linger_duration="linger_duration", morph_max_duration="morph_max_duration"},
	["dark_carnival_morphling_automaton_morph_venomancer_plague_ward"] = {intro_duration="intro_duration", morph_max_duration="morph_max_duration", ward_scatter_radius="ward_scatter_radius"},
	["dark_carnival_morphling_automaton_morph_void_spirit_aether_remnant"] = {intro_duration="intro_duration", morph_max_duration="morph_max_duration"},
	["dark_carnival_morphling_automaton_morph_windrunner_focus_fire"] = {intro_duration="intro_duration", linger_duration="linger_duration", morph_max_duration="morph_max_duration"},
	["dark_carnival_morphling_automaton_muerta_the_calling"] = {aura_movespeed_slow="aura_movespeed_slow", circle_count="circle_count", dead_zone_distance="dead_zone_distance", duration="duration", hit_radius="hit_radius", silence_duration="silence_duration", speed_initial="speed_initial", speed_max="speed_max"},
	["dark_carnival_morphling_automaton_oracle_fortunes_end"] = {bolt_range="bolt_range", bolt_speed="bolt_speed", bolt_width="bolt_width", purge_duration="purge_duration", radius="radius"},
	["dark_carnival_morphling_automaton_snapfire_scatterblast"] = {blast_speed="blast_speed", blast_width_end="blast_width_end", blast_width_initial="blast_width_initial", debuff_duration="debuff_duration", point_blank_range="point_blank_range"},
	["dark_carnival_morphling_automaton_sniper_shrapnel"] = {damage_delay="damage_delay", duration="duration", radius="radius", shrapnel_count="shrapnel_count", shrapnel_delay="shrapnel_delay", slow_duration="slow_duration", slow_movement_speed="slow_movement_speed"},
	["dark_carnival_morphling_automaton_spirit_breaker_nether_strike"] = {bash_radius="bash_radius", knockback_distance="knockback_distance", knockback_duration="knockback_duration", stun_duration="stun_duration"},
	["dark_carnival_morphling_automaton_str_adaptive_strike"] = {impact_delay="impact_delay", radius="radius", stun_duration="stun_duration"},
	["dark_carnival_morphling_automaton_str_waveform"] = {min_travel_distance="min_travel_distance", slow_duration="slow_duration", speed="speed", width="width"},
	["dark_carnival_morphling_automaton_techies_suicide"] = {duration="duration", radius="radius", stun_duration="stun_duration"},
	["dark_carnival_morphling_automaton_tidal_wave"] = {wave_count="wave_count", wave_depth="wave_depth", wave_distance="wave_distance", wave_interval="wave_interval", wave_speed="wave_speed", wave_width="wave_width"},
	["dark_carnival_morphling_automaton_timbersaw_chakram"] = {pass_slow_duration="pass_slow_duration", radius="radius", step_interval="step_interval"},
	["dark_carnival_morphling_automaton_troll_warlord_berserkers_rage"] = {maim_duration="maim_duration"},
	["dark_carnival_morphling_automaton_troll_warlord_fervor"] = {attack_speed="attack_speed", projectile_radius="projectile_radius", projectile_speed="projectile_speed"},
	["dark_carnival_morphling_automaton_ursa_earthshock"] = {leap_duration="leap_duration", shock_delay="shock_delay", shock_radius="shock_radius", shock_slow_duration="shock_slow_duration", swipe_count="swipe_count", swipe_impact_delay="swipe_impact_delay", swipe_interval="swipe_interval"},
	["dark_carnival_morphling_automaton_venomancer_plague_ward"] = {duration="duration"},
	["dark_carnival_morphling_automaton_venomancer_venomous_gale"] = {acquisition_range="acquisition_range", duration="duration", gale_interval="gale_interval", radius="radius", speed="speed", tick_interval="tick_interval"},
	["dark_carnival_morphling_automaton_void_spirit_aether_remnant"] = {activation_delay="activation_delay", duration="duration", projectile_speed="projectile_speed", pull_duration="pull_duration", remnant_count="remnant_count", remnant_watch_distance="remnant_watch_distance", remnant_watch_radius="remnant_watch_radius", spawn_radius="spawn_radius"},
	["dark_carnival_morphling_automaton_windrunner_focus_fire"] = {focusfire_duration="focusfire_duration", shot_delay="shot_delay", shot_interval="shot_interval", shot_radius="shot_radius"},
	["dark_carnival_naga_siren_ensnare"] = {radius="radius", speed="net_speed"},
	["dark_carnival_nyx_assassin_impale"] = {width="width", speed="speed"},
	["dark_carnival_primal_beast_boss_onslaught"] = {radius="knockback_radius", speed="charge_speed"},
	["dark_carnival_primal_beast_pulverize"] = {radius="splash_radius"},
	["dark_carnival_primal_beast_trample"] = {radius="effect_radius"},
	["dark_carnival_primal_beast_uproar"] = {radius="radius"},
	["dark_carnival_pugna_automaton_decrepify"] = {radius="wave_radius", speed="wave_speed"},
	["dark_carnival_pugna_automaton_life_drain"] = {radius="target_search_radius"},
	["dark_carnival_pugna_automaton_nether_blast"] = {radius="radius"},
	["dark_carnival_pugna_automaton_nether_ward_swap"] = {radius="enemy_search_radius"},
	["dark_carnival_pugna_automaton_summon_wards"] = {radius="radius"},
	["dark_carnival_roshan_grab_and_throw"] = {speed="throw_speed"},
	["dark_carnival_side_gunner"] = {radius="attack_radius"},
	["dark_carnival_smashy_crush"] = {radius="crush_radius"},
	["dark_carnival_splitting_horror_eldritch_grasp"] = {width="projectile_width", speed="projectile_speed"},
	["dark_carnival_sven_automaton_cleave_wave"] = {radius="aoe", speed="speed"},
	["dark_carnival_sven_automaton_cleaving_strike"] = {radius="radius"},
	["dark_carnival_sven_automaton_gods_strength"] = {radius="blast_radius", speed="blast_speed"},
	["dark_carnival_sven_automaton_storm_hammer"] = {radius="bolt_aoe", speed="bolt_speed"},
	["dark_carnival_sven_automaton_warcry_orbit"] = {radius="shield_radius"},
	["dark_carnival_swarm_beetle_explosion"] = {radius="radius"},
	["dark_carnival_tendril_of_beyond_strike"] = {radius="strike_radius"},
	["dark_carnival_tidehunter_automaton_backstroke"] = {width="width", speed="speed"},
	["dark_carnival_tidehunter_automaton_dead_in_the_water"] = {speed="projectile_speed"},
	["dark_carnival_tidehunter_automaton_gush"] = {radius="aoe", speed="speed"},
	["dark_carnival_tidehunter_automaton_ravage"] = {width="projectile_width", speed="speed"},
	["dark_carnival_undead_ogre_seal_flop"] = {radius="radius"},
	["dark_carnival_undead_tusk_bone_ball"] = {radius="radius", speed="speed"},
	["dark_carnival_undead_tusk_walrus_kick"] = {radius="radius"},
	["dark_carnival_undying_clown_decay"] = {radius="radius"},
	["dark_carnival_undying_clown_tombstone"] = {radius="radius"},
	["dark_carnival_undying_clown_zombie_bite"] = {radius="radius"},
	["dark_carnival_whoopie_blast"] = {radius="fart_cloud_radius", width="attack_width_initial", speed="attack_speed"},
	["frog_emerge"] = {radius="radius"},
	["frog_submerge"] = {radius="aura_radius"},
	["giant_clown_melee_smash"] = {radius="impact_radius"},
	["giga_clown_jump_smash"] = {radius="impact_radius"},
	["giga_clown_melee_smash"] = {radius="impact_radius"},
	["giga_frog_melee_smash"] = {radius="impact_radius"},
	["giga_frog_rock_throw"] = {radius="impact_radius"},
	["jester_arrow_barrage"] = {width="projectile_width"},
	["jester_summon_jack_in_the_box"] = {radius="tar_radius", speed="projectile_speed"},
	["monkey_king_primal_spring"] = {radius="impact_radius"},
	["monkey_king_tree_dance"] = {speed="leap_speed"},
	["pie_catapult_pie_launch"] = {radius="radius", speed="projectile_speed"},
	["ranged_clown_attack"] = {width="attack_width_initial", speed="attack_speed"},
	["sandstinger_burrowstrike"] = {radius="radius", speed="travel_speed"},
	["sandstinger_stinger"] = {radius="radius"},
	["sandstinger_tail_slam"] = {radius="radius"},
	["slime_launcher_area_ignite"] = {radius="radius", speed="projectile_speed"},
	["snail_trebuchet_rock_cluster"] = {radius="radius", speed="cluster_projectile_speed"},
	["undying_tombstone_zombie_deathstrike"] = {radius="radius"},
	["warlock_golem_flaming_fists"] = {radius="radius"},
	["warlock_golem_permanent_immolation"] = {radius="aura_radius"},
}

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
	{pat = "cogliacci_wheel_windup",                       sh = "circle",    t = TIER_LETHAL, dt = "pure",  bkb = true, r = 240, dly = 1.50, exact_tti = true, ttl = 2.4, dmax = 2000},
	{pat = "ringmaster_wheel_aoe",                         sh = "circle",    t = TIER_LETHAL, dt = "pure",  bkb = true, wheel = true, r = 120, dly = 0.0, ttl = 1.4, dmax = 2000, cp_rad = 1},

	{pat = "primal_beast_onslaught_range_finder",          sh = "capsule",   t = TIER_LETHAL, dt = "phys",  bkb = true, cc = true, w = 240, d = 1600, dly = 1.15, exact_tti = false, ttl = 2.8, dmax = 3120, cp_end = 1, static_beam = true, enemy_only = true, ally_hero = "primal_beast"},
	{pat = "cogliacci_unicycle_spawn",                     sh = "circle",    t = TIER_LETHAL, dt = "phys",  bkb = true, cc = true, r = 240, dly = 1.10, ttl = 1.8, dmax = 3120, ability = "dark_carnival_cogliacci_unicycle_move"},

	{pat = "ringmaster_innate_whoopee_cushion",            sh = "zone",      t = TIER_HEAVY,  dt = "magic", r = 450, ttl = 16.0, dmax = 1050, cp_rad = 1, ability = "dark_carnival_cogliacci_unicycle_move"},
	{pat = "whoopee_cloud",                                sh = "zone",      t = TIER_HEAVY,  dt = "magic", r = 450, ttl = 16.0, dmax = 1050, cp_rad = 1, ability = "dark_carnival_cogliacci_unicycle_move"},

	{pat = "cogliacci_bounce_burn",                        sh = "zone",      t = TIER_HEAVY,  dt = "magic", r = 215, ttl = 3.8, dmax = 1200, cp_rad = 1, ability = "dark_carnival_cogliacci_bounce_attack"},

	{pat = "cleave_warning",                               sh = "cone",      t = TIER_LETHAL, dt = "phys",  bkb = true, cc = true, r = 500, ang = 1.22, dly = 0.50, ttl = 0.9, dmax = 2730, cp_cone_spec = 1, ability = "dark_carnival_sven_automaton_cleaving_strike"},
	{pat = "darkmoon_creep_warning",                       sh = "circle",    t = TIER_HEAVY,  dt = "magic", r = 280, dly = 1.00, ttl = 1.8, dmax = 1000, cp_rad = 1},
	{pat = "dungeon_generic_blast_pre",                    sh = "circle",    t = TIER_HEAVY,  dt = "magic", r = 300, dly = 1.10, ttl = 1.8, dmax = 1200, cp_rad = 1},
	{pat = "dungeon_generic_blast_ovr_pre",                sh = "circle",    t = TIER_HEAVY,  dt = "magic", r = 300, dly = 1.10, ttl = 1.8, dmax = 1200, cp_rad = 1},

	{pat = "pugna_dc_netherblast_pre",                     nether_pre = true, sh = "circle",    t = TIER_HEAVY,  dt = "magic", r = 250, dly = 1.50, dmax = 475, cp_rad = 1, ability = "dark_carnival_pugna_automaton_nether_blast"},

	{pat = "pugna_dc_decrepify_warning", pugna_warning = true,                   sh = "zone",      t = TIER_LETHAL, dt = "magic", cc = true, r = 680, ttl = 5.8, linger = 3.5, dmax = 1200, cp_rad = 1, ability = "dark_carnival_pugna_automaton_decrepify"},

	{pat = "icicle_bomb_projectile",                       sh = "circle",    t = TIER_LETHAL, dt = "magic", r = 540, dly = 0.0, ttl = 2.1, linger = 0.25, dmax = 1350, cp_pos = 5, merge_calldown = true, ability = "dark_carnival_lich_automaton_icicle_bomb"},
	{pat = "hoodwink_sharpshooter_range_finder",           sh = "capsule",   t = TIER_LETHAL, dt = "magic", w = 135, d = 3000, dly = 1.20, ttl = 4.0, dmax = 2520, cp_end = 1, static_beam = true, enemy_only = true, ally_hero = "hoodwink"},

	{pat = "life_stealer_automaton/melee_swipe",           sh = "cone",      t = TIER_HEAVY,  dt = "phys",  bkb = true, cc = true, r = 500, ang = 0.70, dly = 0.35, ttl = 0.8, dmax = 460, ability = "dark_carnival_life_stealer_automaton_swipe"},
	{pat = "life_stealer_automaton/melee_bash",            sh = "circle",    t = TIER_HEAVY,  dt = "phys",  bkb = true, cc = true, r = 340, dly = 0.55, ttl = 1.0, dmax = 750},

	{pat = "pugna_netherblast_pre",                        nether_pre = true, sh = "circle",    t = TIER_HEAVY,  dt = "magic", r = 250, dly = 1.50, dmax = 475, cp_rad = 1, enemy_only = true, ally_hero = "pugna", ability = "dark_carnival_pugna_automaton_nether_blast"},
	{pat = "tidehunter_spell_ravage",                      sh = "donut",     t = TIER_LETHAL, dt = "magic", cc = true, r = 20000, spd = 665, band = 300, ttl = 30.4, dmax = 1200, enemy_only = true, ally_hero = "tidehunter", ability = "dark_carnival_tidehunter_automaton_ravage"},
	{pat = "shredder_chakram_morphling_dc",                sh = "zone",      t = TIER_LETHAL, dt = "pure",  r = 250, ttl = 8.0, dmax = 1200, cp_rad = 1, ability = "dark_carnival_morphling_automaton_timbersaw_chakram"},
	{pat = "void_spirit_dissimilate_parent_dc",            sh = "circle",    t = TIER_LETHAL, dt = "magic", cc = true, r = 320, dly = 1.10, ttl = 1.8, dmax = 1100, enemy_only = true, ally_hero = "void_spirit"},
	{pat = "warlock_upheaval_dc",                          sh = "zone",      t = TIER_HEAVY,  dt = "magic", r = 550, ttl = 6.0, dmax = 600, cp_rad = 1, enemy_only = true, ally_hero = "warlock"},
	{pat = "kunkka_ghost_ship",                            sh = "circle",    t = TIER_LETHAL, dt = "magic", cc = true, r = 425, dly = 1.60, ttl = 3.0, dmax = 1200, enemy_only = true, ally_hero = "kunkka"},
	{pat = "morphling_automaton_ion_shell",                sh = "zone",      t = TIER_CHIP,   dt = "magic", r = 360, ttl = 8.0, dmax = 490, follow_ent = true, ability = "dark_carnival_morphling_automaton_dark_seer_ion_shell"},

	{pat = "aghanim_crystal_attack",                       sh = "circle",    t = TIER_LETHAL, dt = "phys",  cc = true, r = 250, dly = 0.85, ttl = 1.6, dmax = 2550, ability = "dark_carnival_aghanim_crystal_attack"},
	{pat = "aghanim_shard_channel",                        sh = "circle",    t = TIER_LETHAL, dt = "pure",  r = 350, dly = 1.20, ttl = 3.0, dmax = 2500},
	{pat = "aghanim/portal_summon",                        sh = "circle",    t = TIER_HEAVY,  dt = "magic", r = 400, dly = 1.40, ttl = 3.0, dmax = 1800, enemy_only = true, ability = "dark_carnival_aghanim_summon_portals"},
	{pat = "cosmic_roshan_wavefront",                      sh = "donut",     t = TIER_LETHAL, dt = "magic", bkb = true, cc = true, r = 1100, spd = 700, band = 220, ttl = 2.0, dmax = 1500},

	{pat = "calldown_marker",                              sh = "circle",    t = TIER_HEAVY,  dt = "magic", r = 260, ttl = 2.2, dmax = 1200, cp_rad = 1, landing = "marker"},
	{pat = "calldown_burning",                             sh = "zone",      t = TIER_HEAVY,  dt = "magic", r = 340, ttl = 4.5, dmax = 400, cp_rad = 1},

	{pat = "giga_clown_earth_shock",                       sh = "circle",    t = TIER_LETHAL, dt = "phys",  bkb = true, cc = true, r = 225, dly = 0.0, ttl = 1.3, dmax = 1750, ability = "giga_clown_earth_shock"},
	{pat = "elite_meteoric_target",                        sh = "circle",    t = TIER_LETHAL, dt = "magic", cc = true, r = 275, dly = 2.20, exact_tti = true, ttl = 2.8, dmax = 1400, cp_rad = 1},
	{pat = "elite_wavefront",                              sh = "donut",     t = TIER_HEAVY,  dt = "magic", cc = true, r = 1100, spd = 700, band = 210, ttl = 2.0, dmax = 1100},
	{pat = "ancient_apparition_ice_blast_explode_dc",      sh = "circle",    t = TIER_HEAVY,  dt = "magic", r = 320, dly = 0.0, ttl = 0.9, dmax = 900},
	{pat = "clinkz_tar_bomb_thinker",                      sh = "zone",      t = TIER_CHIP,   dt = "magic", r = 330, ttl = 1.8, dmax = 220, enemy_only = true, ally_hero = "clinkz"},

	{pat = "frog_mystic_bubble_lob",                       sh = "circle",    t = TIER_HEAVY,  dt = "magic", cc = true, r = 275, dly = 0.0, ttl = 1.9, dmax = 1275, cp_pos = 1, merge_calldown = true, ability = "dark_carnival_frog_mystic_bubble_lob"},

	{pat = "undead_bone_ball_start",                       sh = "circle",    t = TIER_HEAVY,  dt = "magic", cc = true, r = 330, dly = 1.45, exact_tti = true, ttl = 1.8, dmax = 640, ability = "dark_carnival_undead_tusk_bone_ball"},
	{pat = "undead_bone_ball.vpcf",                        sh = "zone",      t = TIER_HEAVY,  dt = "magic", cc = true, r = 220, ttl = 4.2, dmax = 640, cp_rad = 3, cp_rad_any = true, follow_ent = true, ability = "dark_carnival_undead_tusk_bone_ball"},
	{pat = "slime_launcher_magma_pool",                    sh = "zone",      t = TIER_CHIP,   dt = "phys",  r = 250, ttl = 2.2, dmax = 120, cp_rad = 1, ability = "slime_launcher_area_ignite"},
	{pat = "slime_launcher_ult_ground_ring",               sh = "circle",    t = TIER_HEAVY,  dt = "phys",  r = 250, dly = 0.85, ttl = 1.8, dmax = 450, cp_rad = 1},
	{pat = "pie_catapult_arced",                           sh = "circle",    t = TIER_HEAVY,  dt = "magic", cc = true, r = 275, dmax = 750, cp_pos = 1, landing = "pie", ability = "pie_catapult_pie_launch"},
	{pat = "snail_rock_cluster_arced",                     sh = "circle",    t = TIER_HEAVY,  dt = "magic", cc = true, r = 150, dly = 0.85, ttl = 1.8, dmax = 600, cp_pos = 1, ability = "snail_trebuchet_rock_cluster"},
	{pat = "snail_rock_arced",                             sh = "circle",    t = TIER_HEAVY,  dt = "magic", cc = true, r = 150, dly = 0.75, ttl = 1.6, dmax = 600, cp_pos = 1, ability = "snail_trebuchet_rock_cluster"},

	{pat = "tendril_of_beyond_ground",                     sh = "circle",    t = TIER_LETHAL, dt = "phys", bkb = true, cc = true, r = 175, dly = 1.20, ttl = 2.0, dmax = 900, guarded = true, cp_rad = 1, ability = "dark_carnival_tendril_of_beyond_strike"},
	{pat = "tendril_of_beyond_strike",                     sh = "circle",    t = TIER_LETHAL, dt = "phys", bkb = true, cc = true, r = 175, dly = 0.35, ttl = 1.0, dmax = 900, guarded = true, cp_pos = 1, ability = "dark_carnival_tendril_of_beyond_strike"},

	{pat = "spiketrap_anticipate",                         sh = "circle",    t = TIER_HEAVY,  dt = "phys",  bkb = true, cc = true, r = 200, dly = 0.95, ttl = 1.6, dmax = 650, cp_rad = 1},

	{pat = "razor_plasmafield",                            sh = "circle",    t = TIER_LETHAL, dt = "magic", r = 460, dly = 0.0, ttl = 1.0, dmax = 1274, cp_rad = 1, cp_rad_any = true, enemy_only = true, ally_hero = "razor"},

	{pat = "alchemist_acid_spray",                         sh = "zone",      t = TIER_CHIP,   dt = "magic", r = 330, ttl = 5.2, dmax = 75, cp_rad = 1, enemy_only = true, ally_hero = "alchemist"},

	{pat = "sun_strike_team",                              sh = "circle",    t = TIER_LETHAL, dt = "pure",  bkb = true, r = 200, dly = 1.65, exact_tti = true, ttl = 2.0, dmax = 1500, cp_rad = 1, enemy_only = true, ally_hero = "invoker"},
	{pat = "kunkka_spell_torrent_bubbles",                 sh = "circle",    t = TIER_HEAVY,  dt = "magic", cc = true, r = 250, dly = 1.55, exact_tti = true, ttl = 2.0, dmax = 900, cp_rad = 1, enemy_only = true, ally_hero = "kunkka"},
	{pat = "lina_spell_light_strike_array_ray",            sh = "circle",    t = TIER_HEAVY,  dt = "magic", cc = true, r = 250, dly = 0.50, ttl = 0.9, dmax = 850, cp_rad = 1, enemy_only = true, ally_hero = "lina"},
	{pat = "sniper_shrapnel",                              sh = "zone",      t = TIER_CHIP,   dt = "magic", r = 300, ttl = 8.0, dmax = 420, cp_rad = 1, enemy_only = true, ally_hero = "sniper", ability = "dark_carnival_morphling_automaton_sniper_shrapnel"},
	{pat = "cm_freezing_field",                            sh = "zone",      t = TIER_LETHAL, dt = "magic", r = 1000, ttl = 7.0, dmax = 1400, enemy_only = true, ally_hero = "crystal_maiden", follow_ent = true, ability = "dark_carnival_morphling_automaton_crystal_maiden_freezing_field"},
	{pat = "muerta_calling",                               sh = "zone",      t = TIER_LETHAL, dt = "magic", cc = true, r = 420, ttl = 6.5, dmax = 700, cp_rad = 1, enemy_only = true, ally_hero = "muerta"},
	{pat = "arc_warden_wraith", sh = "zone", t = TIER_LETHAL, dt = "magic", cc = true, r = 375, ttl = 7.0, dmax = 910, cp_rad = 1, enemy_only = true, ally_hero = "arc_warden", ability = "dark_carnival_morphling_automaton_arc_warden_spark_wraith"},
	{pat = "invoker_chaos_meteor_fly", sh = "circle", t = TIER_HEAVY, dt = "magic", r = 150, dly = 0.40, ttl = 0.55, dmax = 700, ability = "dark_carnival_morphling_automaton_invoker_chaos_meteor", enemy_only = true, ally_hero = "invoker"},
	{pat = "techies_blast_off", ability = "dark_carnival_morphling_automaton_techies_suicide", sh = "circle",    t = TIER_LETHAL, dt = "magic", cc = true, r = 480, dly = 0.95, ttl = 1.4, dmax = 1540, enemy_only = true, ally_hero = "techies"},
	{pat = "dark_carnival_aoe_warning",                    sh = "circle",    t = TIER_HEAVY,  dt = "magic", r = 280, dly = 1.00, ttl = 2.0, dmax = 1000, cp_rad = 1},
	{pat = "danger_circle",                                sh = "circle",    t = TIER_HEAVY,  dt = "magic", r = 280, dly = 1.00, ttl = 2.0, dmax = 1000, cp_rad = 1},
	{pat = "warning_circle",                               sh = "circle",    t = TIER_HEAVY,  dt = "magic", r = 280, dly = 1.00, ttl = 2.0, dmax = 1000, cp_rad = 1},
}

local LINEAR_RULES = {
	{pat = "time_zone_bolt", t = TIER_HEAVY, dt = "magic", w = 100, ability = "dark_carnival_faceless_void_time_zone_bolt"},
	{pat = "backstroke", t = TIER_HEAVY, dt = "magic", w = 200, d = 3000, dmax = 600, ability = "dark_carnival_tidehunter_automaton_backstroke"},
	{pat = "storm_hammer", t = TIER_LETHAL, dt = "magic", cc = true, w = 275, dmax = 1100, ability = "dark_carnival_sven_automaton_storm_hammer"},

	{pat = "cogliacci_wheel",           t = TIER_LETHAL, dt = "pure",  bkb = true, wheel = true, w = 70, ttl = 8.5, dmax = 2000, ability = "dark_carnival_cogliacci_wheel_of_wonder"},
	{pat = "nyx_assassin_impale",       t = TIER_LETHAL, dt = "magic", cc = true, w = 155, ability = "dark_carnival_nyx_assassin_impale"},
	{pat = "aghanim_staff_beam",        t = TIER_HEAVY, dt = "magic", w = 200, ability = "dark_carnival_aghanim_staff_beams"},
	{pat = "ringmaster_wheel_dagger",   t = TIER_LETHAL, dt = "magic", cc = true,  w = 95,  dmax = 2800, d = 2000, ability = "dark_carnival_cogliacci_impalement_arts"},
	{pat = "impalement",                t = TIER_LETHAL, dt = "magic", cc = true,  w = 95,  dmax = 2800, d = 2000, ability = "dark_carnival_cogliacci_impalement_arts"},
	{pat = "scuttle_dagger",            t = TIER_HEAVY,  dt = "phys",  bkb = true, w = 95,  dmax = 1100, d = 1200, ability = "dark_carnival_cogliacci_unicycle_move"},
	{pat = "tidehunter_carnival_gush",  t = TIER_HEAVY,  dt = "magic", w = 250,    dmax = 575, d = 5000, ability = "dark_carnival_tidehunter_automaton_gush"},
	{pat = "gush",                      t = TIER_HEAVY,  dt = "magic", w = 250,    dmax = 575, d = 5000, ability = "dark_carnival_tidehunter_automaton_gush"},
	{pat = "clinkz_searing_arrow",      t = TIER_HEAVY,  dt = "phys",  bkb = true, w = 140, dmax = 280, d = 1400, ability = "jester_arrow_barrage"},
	{pat = "splitting_horror_eldritch", t = TIER_LETHAL, dt = "magic", cc = true,  w = 125, dmax = 350, d = 1100, ability = "dark_carnival_splitting_horror_eldritch_grasp"},
	{pat = "eldritch_grasp",            t = TIER_LETHAL, dt = "magic", cc = true,  w = 125, dmax = 350, d = 1100, ability = "dark_carnival_splitting_horror_eldritch_grasp"},
	{pat = "sven_cleave_wave",          t = TIER_LETHAL, dt = "magic", w = 150,    dmax = 1715, d = 5000, ability = "dark_carnival_sven_automaton_cleave_wave"},
	{pat = "magnataur_shockanvil",      t = TIER_LETHAL, dt = "magic", w = 150,    dmax = 1715, d = 5000, ability = "dark_carnival_sven_automaton_cleave_wave"},
	{pat = "pugna_dc_decrepify", pugna_ray = true, t = TIER_HEAVY,  dt = "magic", cc = true,  w = 205,    dmax = 550, d = 3000, ability = "dark_carnival_pugna_automaton_decrepify"},
	{pat = "dungeon_pugna_blast",       t = TIER_HEAVY,  dt = "magic", w = 150,    dmax = 475},
	{pat = "icicle_bomb",               t = TIER_LETHAL, dt = "magic", w = 100,   dmax = 1350, d = 1500, ability = "dark_carnival_lich_automaton_icicle_bomb"},
	{pat = "lich_icicle",               t = TIER_LETHAL, dt = "magic", w = 100,   dmax = 1350, d = 2500, ability = "dark_carnival_lich_automaton_icicle"},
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
	{pat = "broodmother_kidnap", t = TIER_HEAVY, dt = "magic", cc = true, ability = "dark_carnival_broodmother_kidnap"},
	{pat = "chain_frost",         t = TIER_LETHAL, dt = "magic", anti_clump = 520, dmax = 1550, ability = "dark_carnival_lich_automaton_chain_frost_linear"},
	{pat = "storm_bolt",          t = TIER_LETHAL, dt = "magic", cc = true, anti_clump = 300, dmax = 1100, ability = "dark_carnival_sven_automaton_storm_hammer"},
	{pat = "storm_hammer",        t = TIER_LETHAL, dt = "magic", cc = true, anti_clump = 300, dmax = 1100, ability = "dark_carnival_sven_automaton_storm_hammer"},
	{pat = "homing_missile",      t = TIER_LETHAL, dt = "magic", cc = true, dmax = 2520, ability = "dark_carnival_morphling_automaton_gyrocopter_homing_missile"},
	{pat = "weak_man_tonic",      t = TIER_HEAVY,  dt = "magic", cc = true, dmax = 600, ability = "dark_carnival_cogliacci_weak_man_tonic"},
	{pat = "magic_missile",       t = TIER_HEAVY,  dt = "magic", cc = true, dmax = 700},
}

local MOVING_UNITS = {
	npc_dota_warlock_golem_dc = {t = TIER_CHIP, dt = "magic", r = 300, lead = 0.25, dmax = 60, ability = "warlock_golem_permanent_immolation"},

	npc_dota_cogliacci_bounce_ball                              = {t = TIER_LETHAL, dt = "magic", cc = true, r = 210, lead = 0.85, dmax = 2500, ground_only = true, ability = "dark_carnival_cogliacci_bounce_attack"},

	npc_dota_cogliacci_impalement_dagger                        = {t = TIER_LETHAL, dt = "magic", cc = true, r = 135, lead = 0.55, dmax = 2800, ability = "dark_carnival_cogliacci_impalement_arts"},
	npc_dota_cogliacci_howling_mass                             = {t = TIER_LETHAL, dt = "magic", bkb = true, cc = true, r = 250, lead = 0.65, dmax = 1800, ability = "dark_carnival_cogliacci_transformation"},
	npc_dota_dark_carnival_sven_automaton_warcry_orbit_shield   = {t = TIER_HEAVY,  dt = "phys",  bkb = true, r = 250, lead = 0.35, dmax = 800, ability = "dark_carnival_sven_automaton_warcry_orbit"},
	npc_dota_dark_carnival_morphling_homing_missile             = {t = TIER_LETHAL, dt = "magic", cc = true, r = 210, lead = 0.40, dmax = 2520, ability = "dark_carnival_morphling_automaton_gyrocopter_homing_missile"},
	npc_dota_dark_carnival_morphling_aether_remnant             = {t = TIER_LETHAL, dt = "magic", cc = true, r = 160, d = 1000, watch = true, lead = 0.0, dmax = 840, ability = "dark_carnival_morphling_automaton_void_spirit_aether_remnant"},
	npc_dota_boss_aghanim_spear                                 = {t = TIER_LETHAL, dt = "magic", cc = true, r = 160, lead = 0.35, dmax = 3200, ability = "dark_carnival_aghanim_spear"},
	npc_dota_dark_carnival_mystery_box_landmine                 = {t = TIER_LETHAL, dt = "magic", r = 340, lead = 0.0, dmax = 1600},
	npc_dota_cosmic_roshan                                      = {t = TIER_LETHAL, dt = "phys",  bkb = true, cc = true, r = 540, lead = 0.45, dmax = 3500},
}

local THINKER_MOD_RULES = {

	{pat = "faceless_void_time_zone", sh = "zone", t = TIER_HEAVY, dt = "magic", r = 375, dly = 5, ability = "dark_carnival_faceless_void_time_zone_bolt"},
	{pat = "str_adaptive_strike", sh = "circle", t = TIER_LETHAL, dt = "magic", cc = true, r = 450, dly = 1.4, ability = "dark_carnival_morphling_automaton_str_adaptive_strike"},
	{pat = "windrunner_focus_fire", sh = "circle", t = TIER_HEAVY, dt = "phys", bkb = true, r = 100, dly = 0.4, dmax = 420, enemy_only = true, ally_hero = "windrunner", ability = "dark_carnival_morphling_automaton_windrunner_focus_fire"},
	{pat = "marci_dispose", sh = "circle", t = TIER_HEAVY, dt = "magic", cc = true, r = 400, dly = 0.8, dmax = 840, enemy_only = true, ally_hero = "marci", ability = "dark_carnival_morphling_automaton_marci_dispose"},
	{pat = "techies_suicide", sh = "circle", t = TIER_LETHAL, dt = "magic", cc = true, r = 480, dly = 1.2, dmax = 1540, enemy_only = true, ally_hero = "techies", ability = "dark_carnival_morphling_automaton_techies_suicide"},
	{pat = "ursa_earthshock", sh = "circle", t = TIER_LETHAL, dt = "magic", r = 450, dly = 1.5, dmax = 1200, enemy_only = true, ally_hero = "ursa", ability = "dark_carnival_morphling_automaton_ursa_earthshock"},
	{pat = "axe_culling_blade", sh = "circle", t = TIER_LETHAL, dt = "pure", bkb = true, r = 420, dly = 2.7, dmax = 2000, enemy_only = true, ally_hero = "axe", ability = "dark_carnival_morphling_automaton_axe_culling_blade"},
	{pat = "invoker_chaos_meteor", sh = "circle", t = TIER_HEAVY, dt = "magic", r = 150, dly = 0.4, dmax = 700, enemy_only = true, ally_hero = "invoker", ability = "dark_carnival_morphling_automaton_invoker_chaos_meteor"},
	{pat = "dragon_slave_trail", sh = "zone", t = TIER_HEAVY, dt = "magic", r = 250, dly = 3, dmax = 1050, enemy_only = true, ally_hero = "lina", ability = "dark_carnival_morphling_automaton_lina_dragon_slave"},
	{pat = "will_o_wisp", sh = "zone", t = TIER_HEAVY, dt = "magic", cc = true, r = 825, dly = 1, dmax = 125, enemy_only = true, ally_hero = "keeper_of_the_light", ability = "dark_carnival_morphling_automaton_keeper_of_the_light_will_o_wisp"},
	{pat = "ion_shell", sh = "zone", t = TIER_HEAVY, dt = "magic", r = 360, dly = 8, dmax = 490, enemy_only = true, ally_hero = "dark_seer", ability = "dark_carnival_morphling_automaton_dark_seer_ion_shell"},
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
	{pat = "giga_clown_jump_smash",   sh = "circle",  t = TIER_LETHAL, dt = "phys",  bkb = true, cc = true, r = 375, dly = 1.05, dmax = 1800},
	{pat = "giga_clown_earth_shock",  sh = "circle",  t = TIER_LETHAL, dt = "phys",  bkb = true, cc = true, r = 235, dly = 0.85, dmax = 1800, ability = "giga_clown_earth_shock"},
	{pat = "giga_frog_melee_smash",   sh = "circle",  t = TIER_HEAVY,  dt = "phys",  bkb = true, cc = true, r = 230, dly = 0.95, dmax = 1100, ability = "giga_frog_melee_smash"},
	{pat = "giga_frog_rock_throw",    sh = "circle",  t = TIER_HEAVY,  dt = "phys",  cc = true, r = 225, dly = 0.95, dmax = 1000, ability = "giga_frog_rock_throw"},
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
	{pat = "cosmic_jelly_acid_pool",  sh = "zone",    t = TIER_CHIP,   dt = "magic", r = 330, dmax = 75},
	{pat = "bounce_attack",         sh = "circle",    t = TIER_LETHAL, dt = "magic", cc = true, r = 220, dly = 1.25, dmax = 2500, ability = "dark_carnival_cogliacci_bounce_attack"},
	{pat = "cogliacci_whip",        sh = "circle",    t = TIER_LETHAL, dt = "magic", cc = true, r = 360, dly = 1.66, dmax = 3100, ability = "dark_carnival_cogliacci_whip"},
	{pat = "nether_blast",          nether_pre = true, sh = "circle",    t = TIER_HEAVY,  dt = "magic", r = 250, dly = 1.50, dmax = 475, enemy_only = true, ally_hero = "pugna", ability = "dark_carnival_pugna_automaton_nether_blast"},
	{pat = "freezing_field",        sh = "zone",      t = TIER_LETHAL, dt = "magic", r = 1000, dmax = 1400, enemy_only = true, ally_hero = "crystal_maiden", ability = "dark_carnival_morphling_automaton_crystal_maiden_freezing_field"},
	{pat = "shrapnel",              sh = "zone",      t = TIER_CHIP,   dt = "magic", r = 300, dmax = 420, enemy_only = true, ally_hero = "sniper", ability = "dark_carnival_morphling_automaton_sniper_shrapnel"},
	{pat = "the_calling",           sh = "zone",      t = TIER_LETHAL, dt = "magic", cc = true, r = 420, dmax = 700, enemy_only = true, ally_hero = "muerta", ability = "dark_carnival_morphling_automaton_muerta_the_calling"},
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
	dark_carnival_bubble_cannon                    = true,
	dark_carnival_flamethrower                     = true,
	jester_arrow_barrage                           = true,
	ranged_clown_attack                            = true,
	dark_carnival_frog_shaman_fish_hex             = true,
	dark_carnival_frogmen_tendrils_of_the_deep     = true,
	dark_carnival_nyx_assassin_impale              = true,
	dark_carnival_pugna_automaton_decrepify        = true,
	dark_carnival_life_stealer_automaton_open_wounds = true,
	dark_carnival_morphling_automaton_tidal_wave   = true,
	dark_carnival_aghanim_shard_attack             = true,
	dark_carnival_aghanim_staff_beams              = true,
}

local function match_rule(list, low)
	for i = 1, #list do
		if low:find(list[i].pat, 1, true) then return list[i] end
	end
	return nil
end

H.PARTICLE_RULES = PARTICLE_RULES
H.LINEAR_RULES = LINEAR_RULES
H.TRACK_RULES = TRACK_RULES
H.MOVING_UNITS = MOVING_UNITS
H.THINKER_MOD_RULES = THINKER_MOD_RULES

local shared = __require("assets.dc_shared")

local active = {}
local active_list = {}
local safe_zones = {}
local moving_ents = {}
local cast_seen = {}
local ally_heroes = {}
local next_scan_t = 0
local next_prune_t = 0
local next_ally_t = 0
local hero_ref, hero_team, hero_hull = nil, nil, 24
local hero_x, hero_y, hero_z = 0, 0, 0
local last_gt = 0

local function gt_now()
	if GameRules and GameRules.GetGameTime then
		local ok, t = pcall(GameRules.GetGameTime)
		if ok and type(t) == "number" and t > 0 then last_gt = t; return t end
	end
	return last_gt
end
H.gt_now = gt_now

local seen_hits = {}
local wheel_until
function shared.wheels_busy()
	if not wheel_until then return false end
	local t = gt_now()
	for _, h in pairs(active) do
		if h.wheel and h.t_exp and h.t_exp >= t then wheel_until = t + 1.25; return true end
	end
	if t < wheel_until then return true end
	wheel_until = nil
	return false
end

local function safe_uname(ent)
	if not (ent and Entity.IsEntity(ent)) then return nil end
	if Entity.IsNPC(ent) then
		local ok, nm = pcall(NPC.GetUnitName, ent)
		if ok and type(nm) == "string" and nm ~= "" then return nm end
	end
	return nil
end

local function ent_forward(ent)
	if not (ent and Entity.IsEntity(ent)) then return 1, 0 end
	local ok_r, rot = pcall(Entity.GetRotation, ent)
	if ok_r and rot and rot.GetForward then
		local ok_f, fwd = pcall(rot.GetForward, rot)
		if ok_f and fwd then
			local l = math.sqrt(fwd.x * fwd.x + fwd.y * fwd.y)
			if l > 0.001 then return fwd.x / l, fwd.y / l, true end
		end
	end
	return 1, 0
end

local function is_ally_npc(ent)
	if not (ent and hero_team and Entity.IsEntity(ent)) then return false end
	local ok_t, tm = pcall(Entity.GetTeamNum, ent)
	if not ok_t or tm ~= hero_team then return false end

	local un = safe_uname(ent)
	if un == "npc_dota_thinker" then return false end
	return true
end

local function refresh_ally_heroes(t)
	if t < next_ally_t or not hero_team then return end
	next_ally_t = t + 3.0
	ally_heroes = {}
	local ok_h, list = pcall(Heroes.GetAll)
	if not (ok_h and type(list) == "table") then return end
	for i = 1, #list do
		local h = list[i]
		if h and Entity.IsEntity(h) and not NPC.IsIllusion(h) and Entity.GetTeamNum(h) == hero_team then
			local un = safe_uname(h)
			if un then ally_heroes[un:lower()] = true end
		end
	end
end

local function team_has_hero(sub)
	if not sub or sub == "" then return false end
	for nm in pairs(ally_heroes) do
		if nm:find(sub, 1, true) then return true end
	end
	return false
end

local function extract_radius(p, any_y)
	local x = p.x or 0
	if x < 40 or x > 2400 then return nil end
	if any_y then return x end
	local ay, az = math.abs(p.y or 0), math.abs(p.z or 0)
	if ay <= 6 and az <= 6 then return x end
	if math.abs(ay - x) <= 6 and math.abs(az - x) <= 6 then return x end
	return nil
end

local function short_label(s)
	if not s or s == "" then return "?" end
	local tail = s:match("([^/]+)$") or s
	tail = tail:gsub("%.vpcf$", ""):gsub("^dark_carnival_", ""):gsub("^cogliacci_", "cog_"):gsub("^morphling_automaton_", "morph_")
	if #tail > 22 then tail = tail:sub(1, 22) end
	return tail
end

local function rebuild_dense(t)
	local n, sn, has_particle_light = 0, 0, false
	for id, hz in pairs(active) do

		local hit_key = hz.ability_name or (hz.whip and "dark_carnival_cogliacci_whip") or (hz.wheel and "dark_carnival_cogliacci_wheel_of_wonder")
		if hit_key then
			local s = seen_hits[hit_key]
			if not s or t - s.last > 0.6 then seen_hits[hit_key] = {first = t, last = t} else s.last = t end
		end
		if hz.sh == "tracking" then
			local x, y = hero_x, hero_y
			local unit = hz.target_ent
			if not unit or unit ~= hero_ref then
				local ok, pos = false, nil
				if unit and Entity.IsEntity(unit) and Entity.IsAlive(unit) and not Entity.IsDormant(unit) then
					ok, pos = pcall(Entity.GetAbsOrigin, unit)
				end
				if ok and pos and type(pos.x) == "number" and type(pos.y) == "number" then x, y = pos.x, pos.y
				else hz.t_exp = t; x, y = hz.x, hz.y end
			end
			local dx, dy = x - hz.x, y - hz.y
			local d = math.sqrt(dx * dx + dy * dy)
			local step = math.max(0, t - (hz.updated or hz.t0)) * hz.spd
			if step >= d then
				hz.t_exp = t
			else
				hz.x, hz.y = hz.x + dx * step / d, hz.y + dy * step / d
				hz.updated, hz.impact = t, t + (d - step) / hz.spd
			end
		end
		if hz.t_exp and t >= hz.t_exp then
			active[id] = nil
		elseif hz.sharp_warning and not (hz.x and hz.y and hz.ex and hz.ey
			and (hz.ex-hz.x)^2+(hz.ey-hz.y)^2>25^2) then

		elseif hz.sh == "spotlight_arena" then

		elseif hz.sh == "safe_zone" then

			if hz.layer=="pt" and not has_particle_light then
				has_particle_light,sn=true,0
			end
			if hz.x and hz.y and (not has_particle_light or hz.layer=="pt") then
				sn = sn + 1
				safe_zones[sn] = hz
			end
		else
			n = n + 1
			active_list[n] = hz
		end
	end
	for i = n + 1, #active_list do active_list[i] = nil end
	for i = sn + 1, #safe_zones do safe_zones[i] = nil end
end

local linear_seq = 0

local WHOOPIE = "dark_carnival_whoopie_blast"
local function whoopie_shot(src,rule,x,y,ux,uy,t)
	local caster = src and safe_uname(src) == "npc_dota_dark_carnival_whoopie_clown"
	if not caster and not (rule and rule.whoopie) then return false end
	local idx = caster and Entity.GetIndex(src)
	if not idx then
		local best = 260^2
		for _,h in pairs(active) do
			if h.whoopie and h.layer=="cast" and h.ux*ux+h.uy*uy>0.85 then
				local d2=(h.x-x)^2+(h.y-y)^2
				if d2<best then best,idx=d2,h.caster_idx end
			end
		end
	end
	if idx then
		local id="cast:"..tostring(idx)
		if active[id] and active[id].whoopie then active[id]=nil end
		cast_seen["shot:"..tostring(idx)]=t
	end
	return true
end

local recent_adaptive
local MORPH = "dark_carnival_morphling_automaton_"
local function is_morph_spell(name)
	return name and name:sub(1,#MORPH)==MORPH
end

local SONG = MORPH.."largo_bullbelly_blitz"
H.SONG_SOUND = "DarkCarnival.MorphlingAutomaton.BullbellyBlitz.Song"
local function morph_song(npc,t)
	if safe_uname(npc)~="npc_dota_morphling_automaton" or is_ally_npc(npc) then return end
	local idx=Entity.GetIndex(npc)
	local id="song:"..tostring(idx)
	if active[id] and active[id].t_exp>t then return end
	local p,kv=Entity.GetAbsOrigin(npc),KV_ABILITIES[SONG]
	if not p then return end
	active[id]={id=id,layer="song",sh="zone",t=kv.t,dt=kv.dt,dmax=kv.dmax,
		x=p.x,y=p.y,z=p.z,r=kv.r,t0=t,t_hit=0,t_exp=t+kv.pulse*kv.pulses+0.12,
		src_ent=npc,source_idx=idx,label="bullbelly_blitz",ability_name=SONG}
end
function H.on_start_sound(data)
	if not data or shared.in_airlock or not data.source then return end
	if data.name==H.SONG_SOUND then
		morph_song(data.source,gt_now())
	elseif data.name=="Hero_Morphling.ReplicateEnd" and safe_uname(data.source)=="npc_dota_morphling_automaton" then
		active["song:"..tostring(Entity.GetIndex(data.source))]=nil
	end
end

local WHOOPIE_RULE = match_rule(LINEAR_RULES, "whoopie_blast")
local ignored_linear = {}
local function linear_range(d)
	if type(d) == "number" and d > 50 and d <= 20000 then return d end
end

local function waveform_form(data, low, check_cast)
	if low:find("agi_waveform",1,true) then return "agi_waveform" end
	if low:find("str_waveform",1,true) then return "str_waveform" end
	local src=check_cast and data.source
	local prev=src and Entity.IsEntity(src) and active["cast:"..tostring(Entity.GetIndex(src))]
	if prev and prev.ability_name==MORPH.."agi_waveform" then return "agi_waveform" end
	if prev and prev.ability_name==MORPH.."str_waveform" then return "str_waveform" end
	local range=linear_range(data.distance) or linear_range(data.max_dist)
	if range then return range<1200 and "agi_waveform" or "str_waveform" end
end

local function refine_waveform(h,data)
	local form=waveform_form(data,tostring(data.fullName or data.name or ""):lower(),false)
	if not form then return end
	local rule=match_rule(LINEAR_RULES,form)
	h.pending_wave,h.ability_name,h.r,h.w=nil,rule.ability,rule.w,rule.w
	h.range=linear_range(data.distance) or linear_range(data.max_dist) or rule.d
end

local function register_linear(id, data, p, start, t, vx, vy, spd, traveled, name, previous)
	local low = name:lower()
	local rule = match_rule(LINEAR_RULES, low)
	local pending_wave
	if rule and rule.pat=="waveform" then
		local form=waveform_form(data,low,true)
		if form then rule=match_rule(LINEAR_RULES,form) else pending_wave=true end
	end
	if (rule and rule.ignore) or (data.source and is_ally_npc(data.source)) then
		active[id] = nil
		if data.handle and LinearProjectiles and LinearProjectiles.GetAll then ignored_linear[id] = t end
		return
	end
	local ux, uy = vx/spd, vy/spd
	local whoopie = whoopie_shot(data.source, rule, start.x, start.y, ux, uy, t)
	if whoopie then rule = WHOOPIE_RULE end
	local fow = data.fowRadius or data.fow_radius
	local w = (rule and rule.w) or (type(fow)=="number" and fow>=50 and fow<=350 and fow) or 115
	local reported = linear_range(data.distance) or linear_range(data.max_dist)
	local range = reported or (rule and rule.d) or (rule and rule.wheel and rule.ttl*spd) or 1400
	local dist = math.max(0,range-traveled)
	if rule and rule.wheel then wheel_until = t + 1.25 end
	local launch = t-traveled/spd
	if previous then launch = math.min(previous.launch, launch) end
	active[id] = {
		id=id, layer="lin", sh="capsule", handle=data.handle, wheel=rule and rule.wheel,
		whoopie=whoopie, barrage=rule and rule.barrage==true, pugna_ray=rule and rule.pugna_ray,
		launch=launch, ox=start.x, oy=start.y, range=range, classified=rule~=nil, pending_wave=pending_wave,
		t=(rule and rule.t) or TIER_HEAVY, dt=(rule and rule.dt) or "magic",
		bkb=rule and rule.bkb==true or false, cc=rule and rule.cc==true or false,
		dmax=(rule and rule.dmax) or 750, ability_name=rule and rule.ability,
		hp_pct=rule and rule.hp_pct, blocked_by_immunity=rule and rule.blocked_by_immunity,
		x=p.x, y=p.y, z=p.z or 0, ux=ux, uy=uy, vx=vx, vy=vy, spd=spd, dist=dist,
		w=w, ew=rule and rule.ew, depth=rule and rule.depth, r=w, exact_tti=true, source_idx=data.source and Entity.IsEntity(data.source) and Entity.GetIndex(data.source) or nil,
		t0=t, t_hit=0, t_exp=t+math.min(12,dist/spd+0.45), label=short_label(name),
	}
end

function H.linear_missing(data)
	if not data.handle or (data.origin and data.velocity) then return data end
	local lib = LinearProjectilesManager
	if type(lib) ~= "table" or type(lib.get_by_handle) ~= "function" then return data end
	local ok, obj = pcall(lib.get_by_handle, lib, data.handle)
	if not ok or type(obj) ~= "table" or (obj.handle and obj.handle ~= data.handle) then return data end
	local origin, velocity = data.origin or obj.origin, data.velocity or obj.velocity
	local function valid(v)
		if type(v) ~= "table" and type(v) ~= "userdata" then return false end
		local x, y = v.x, v.y
		return type(x) == "number" and type(y) == "number" and math.abs(x) < 100000 and math.abs(y) < 100000
	end
	if not valid(origin) or not valid(velocity) then return data end
	local merged = {}
	for k, v in pairs(data) do merged[k] = v end
	merged.origin, merged.velocity = origin, velocity
	return merged
end

function H.on_linear_create(data)
	if type(data) == "table" and not shared.in_airlock then
		local ok, merged = pcall(H.linear_missing, data)
		if ok then data = merged end
	end
	if not (data and data.origin and data.velocity) or shared.in_airlock then return end
	local vx,vy = data.velocity.x or 0, data.velocity.y or 0
	local spd = math.sqrt(vx*vx+vy*vy)
	if spd < 25 then return end
	linear_seq = linear_seq+1
	local id = "lin:" .. tostring(data.handle or ("anon:"..linear_seq))
	ignored_linear[id] = nil
	local t, p = gt_now(), data.origin
	local prev, traveled = active[id], 0

	if prev and prev.polled and t-prev.t0<=0.10 and prev.ux*vx+prev.uy*vy>0.95*spd
		and ((prev.ox-p.x)^2+(prev.oy-p.y)^2<32^2 or (prev.no_start
			and math.abs((prev.x-p.x)*prev.uy-(prev.y-p.y)*prev.ux)<32
			and (prev.x-p.x)*prev.ux+(prev.y-p.y)*prev.uy>=0)) then
		if prev.classified then
			if data.source and is_ally_npc(data.source) then
				active[id],ignored_linear[id]=nil,t
			elseif data.source and Entity.IsEntity(data.source) then
				prev.source_idx=Entity.GetIndex(data.source)
			end
			if prev.no_start or linear_range(data.distance) or prev.pending_wave then
				if prev.pending_wave then refine_waveform(prev,data) end
				local elapsed=math.sqrt((prev.x-p.x)^2+(prev.y-p.y)^2)
				prev.no_start,prev.ox,prev.oy=nil,p.x,p.y
				prev.range=linear_range(data.distance) or prev.range
				prev.dist=math.max(0,prev.range-elapsed)
				prev.launch=math.min(prev.launch,prev.t0-elapsed/spd)
				prev.t_exp=prev.t0+prev.dist/spd+0.45
			end
			return
		end
		traveled = math.sqrt((prev.x-p.x)^2+(prev.y-p.y)^2)
		p = prev
	else
		prev = nil
	end
	register_linear(id,data,p,data.origin,t,vx,vy,spd,traveled,tostring(data.fullName or data.name or "linear"),prev)
end

function H.on_linear_destroy(data)
	if not (data and data.handle) then return end
	local id = "lin:"..tostring(data.handle)
	active[id], ignored_linear[id] = nil, nil
end

local function sync_linear_projectiles(t)
	if not (LinearProjectiles and LinearProjectiles.GetAll) then return end
	local ok,list = pcall(LinearProjectiles.GetAll)
	if not ok or type(list)~="table" then return end
	local seen = {}
	for i=1,#list do
		local pr = list[i]
		if pr and pr.handle and pr.position and pr.velocity then
			local id = "lin:"..tostring(pr.handle)
			seen[id] = true
			local vx,vy = pr.velocity.x or 0, pr.velocity.y or 0
			local spd = math.sqrt(vx*vx+vy*vy)
			if spd>=25 and not ignored_linear[id] then
				local cur,p = active[id],pr.position
				local start = pr.start_position
				local ox,oy = start and start.x or (cur and cur.ox) or p.x, start and start.y or (cur and cur.oy) or p.y
				local traveled = math.sqrt((p.x-ox)^2+(p.y-oy)^2)
				local name = pr.fullName or pr.name
				if cur and pr.source and is_ally_npc(pr.source) then
					active[id],ignored_linear[id]=nil,t
				elseif not cur or (not cur.classified and name and name~=cur.poll_name) then
					register_linear(id,pr,p,start or (cur and {x=ox,y=oy}) or p,t,vx,vy,spd,traveled,tostring(name or "lin_proj"),cur)
					cur = active[id]
					if cur then cur.polled,cur.poll_name,cur.no_start = true,name,not start end
				else
					cur.x,cur.y,cur.z = p.x,p.y,p.z or 0
					if not cur.source_idx and pr.source and Entity.IsEntity(pr.source) then cur.source_idx=Entity.GetIndex(pr.source) end
					if start then
						cur.ox,cur.oy=ox,oy
						if cur.no_start then cur.launch=math.min(cur.launch,t-traveled/spd) end
						cur.no_start=nil
					end
					cur.vx,cur.vy,cur.ux,cur.uy,cur.spd = vx,vy,vx/spd,vy/spd,spd
					if cur.pending_wave then refine_waveform(cur,pr) end
					cur.range = linear_range(pr.max_dist) or cur.range
					cur.dist = math.max(0,cur.range-traveled)
					cur.t0 = t
					cur.t_exp = t+math.min(12,cur.dist/spd+0.25)
				end
			end
		end
	end
	for id,hz in pairs(active) do
		if hz.layer=="lin" and hz.handle~=nil and not seen[id] and t-hz.t0>0.08 then active[id]=nil end
	end
	for id in pairs(ignored_linear) do
		if not seen[id] then ignored_linear[id]=nil end
	end
end

local function on_track_proj(data)
	if not data then return end
	if data.isAttack then
		local w, a, src = shared.static_watch, data.target, data.source
		if w and gt_now() <= w and w - gt_now() <= 2.5 and a and src and Entity.IsEntity(a) and Entity.IsEntity(src) and Entity.IsHero(a)
			and is_ally_npc(a) and not is_ally_npc(src) then
			local hits = shared.static_hits or {}
			shared.static_hits = hits
			hits[Entity.GetIndex(src)] = {unit = a, target_id = Entity.GetIndex(a), source = src, at = gt_now()}
		end
		return
	end
	if shared.in_airlock then return end
	if data.source and is_ally_npc(data.source) then return end
	local tgt = data.target
	if not (tgt and Entity.IsEntity(tgt)) then return end
	if hero_ref and tgt ~= hero_ref then
		if not (Entity.IsHero(tgt) and is_ally_npc(tgt)) then return end
	end
	local spd = tonumber(data.moveSpeed) or 0
	if spd < 50 then return end
	local fn = tostring(data.fullName or data.name or "track")
	local rule = match_rule(TRACK_RULES, fn:lower())
	local sx, sy, sz
	if data.sourceLoc then
		sx, sy, sz = data.sourceLoc.x or 0, data.sourceLoc.y or 0, data.sourceLoc.z or 0
	elseif data.source and Entity.IsEntity(data.source) then
		local ok_p, p = pcall(Entity.GetAbsOrigin, data.source)
		if ok_p and p then sx, sy, sz = p.x, p.y, p.z end
	end
	if not sx or not sy then return end
	local t = gt_now()
	local id = "trk:" .. tostring(data.handle or (math.floor(t * 1000) .. "_" .. math.floor(sx)))
	active[id] = {
		id = id, layer = "trk", sh = "tracking",
		t = (rule and rule.t) or TIER_HEAVY,
		dt = (rule and rule.dt) or "magic",
		bkb = rule and rule.bkb == true or false,
		cc = rule and rule.cc == true or false,
		dmax = (rule and rule.dmax) or 800,
		x = sx, y = sy, z = sz,
		spd = spd, r = 120,
		dodgeable = data.dodgeable == true,
		anti_clump = (rule and rule.anti_clump) or 0,
		target_ent = data.target,
		t0 = t, t_hit = 0, t_exp = t + 5.5,
		label = short_label(fn), ability_name = rule and rule.ability,
		source_idx = data.source and Entity.IsEntity(data.source) and Entity.GetIndex(data.source) or nil,
	}
end

H.on_projectile = on_track_proj
H.on_projectile_loc = on_track_proj

function H.on_target_projectile_destroy(data)
	if not (data and data.handle) then return end
	active["trk:" .. tostring(data.handle)] = nil
end

local PIE_SPEED = KV_ABILITIES.pie_catapult_pie_launch.spd
local PIE_RADIUS = KV_ABILITIES.pie_catapult_pie_launch.r
local MAX_FLIGHT = 5000 / PIE_SPEED + 0.25
local LANDING_PAD = 0.30
local landing_seq = 0
local wheel_batch

local function observe_release(h,t,vx,vy,speed)
	local batch=h.batch
	if not batch or not h.x or not h.y then return end
	local ux,uy=vx/speed,vy/speed
	local b
	for _,lane in ipairs(batch.lanes) do
		local dx,dy=h.x-lane.x,h.y-lane.y
		if math.abs(dx*lane.ux+dy*lane.uy)<=110 then
			if ux*lane.ux+uy*lane.uy>0.998 then b=lane; break end
			if dx*dx+dy*dy<110^2 then lane.invalid=true; return end
		end
	end
	if not b then
		b={x=h.x,y=h.y,ux=ux,uy=uy,seen=0}
		batch.lanes[#batch.lanes+1]=b
	end
	if b.invalid then return end
	local slot=0
	for i=1,h.ordinal do
		local p=batch.members[i]
		if p.x and math.abs((p.x-b.x)*ux+(p.y-b.y)*uy)<=110 then slot=slot+1 end
	end
	if not b.first then
		b.first,b.start,b.vx,b.vy,b.speed = slot,t,vx,vy,speed
	elseif math.abs(speed-b.speed)>0.05*b.speed or slot<=b.last then
		b.invalid = true
		return
	end
	b.last,b.time,b.seen,b.ordinal = slot,t,b.seen+1,h.ordinal
end

function H.wheel_forecast(h,t)
	local batch=h.batch
	if not batch or h.sh~="wheel_proj" or not h.x then return end
	local b
	for _,lane in ipairs(batch.lanes) do

		local pair=lane.seen==2 and lane.speed>=1100 and lane.last==lane.first+1
			and lane.time>lane.start and lane.time-lane.start<=0.10
		if not lane.invalid and (lane.seen>=3 or pair) and h.ordinal>lane.ordinal and t-lane.time<0.7
			and math.abs((h.x-lane.x)*lane.ux+(h.y-lane.y)*lane.uy)<=110 then
			if b then return end
			b=lane
		end
	end
	if not b then return end
	local slot=b.last
	for i=b.ordinal+1,h.ordinal do
		local p=batch.members[i]
		if p.x and math.abs((p.x-b.x)*b.ux+(p.y-b.y)*b.uy)<=110 then slot=slot+1 end
	end

	local span = b.last-b.first
	if b.seen==2 and slot~=b.last+1 then return end
	local period = b.seen==2 and b.time-b.start or (b.time-b.start+6*0.042)/(span+6)
	if period < 0.015 or period > 0.12 then return end
	local launch = b.start+(slot-b.first)*period
	if launch < t-0.20 then return end
	return {sh="capsule",wheel=true,predicted=true,x=h.x,y=h.y,w=h.w,ax=h.ax,ay=h.ay,
		vx=b.vx,vy=b.vy,ux=b.vx/b.speed,uy=b.vy/b.speed,spd=b.speed,
		dist=4.5*b.speed,t0=math.max(t,launch),t=h.t,dt=h.dt,bkb=h.bkb,label=h.label}
end
local whip_start
local function in_cogliacci()
	return (shared.boss_active_name and shared.boss_active_name:find("cogliacci",1,true))
		or (type(shared.run_stage) == "string" and shared.run_stage:find("cogliacci",1,true)) or nil
end

local BLAST_TAIL = 0.08

local function merge_blast(h)
	if not h.x or h.matched then return end
	for _,other in pairs(active) do
		if other.nether_pre and other.x and other~=h and ((h.layer=="think")~=(other.layer=="think"))
			and math.abs(h.t0-other.t0)<0.25 and (h.x-other.x)^2+(h.y-other.y)^2<=24^2 then
			local th,pt=h,other
			if other.layer=="think" then th,pt=other,h end
			pt.t_hit=math.min(pt.t_hit,th.t_hit)
			pt.t_exp=pt.t_hit+BLAST_TAIL
			pt.source_idx,pt.matched=th.source_idx,true
			active[th.id]=nil
			return
		end
	end
end

local function retain_strike(h, t)
	if h and h.nether_pre and h.x and h.y then

		landing_seq = landing_seq + 1
		h.id,h.pt_idx,h.src_ent,h.layer = "blast:"..landing_seq,nil,nil,"guard"
		if h.t_exp>t then active[h.id]=h end
		return
	end

	if not h or h.landing or not h.guarded or not h.x or not h.y then return end
	landing_seq = landing_seq + 1
	h.id, h.pt_idx, h.src_ent = "strike:" .. landing_seq, nil, nil
	h.layer = "guard"

	if not h.series_end then h.t_hit = math.min(h.t_hit, t) end
	h.t_exp = h.series_end or (t + (h.whip and 0.50 or 0.18))
	if h.t_exp > t then active[h.id] = h end
end
local pie_catapult_seen_t = -999
local scanned_live = false

local function is_pie_marker(hz, t)
	if not hz or hz.open_wounds then return false end
	if hz.landing == "pie" then return true end
	if math.abs((hz.r or 0) - PIE_RADIUS) > 2 then return false end

	if shared.boss_active_name then return false end

	if scanned_live and (t - pie_catapult_seen_t) > 15.0 then
		return hz.eta~=nil and hz.eta-hz.t0>2.2
	end
	return true
end

local function update_landing(hz, cp, p)
	local t = gt_now()
	if hz.landing == "pie" then
		pie_catapult_seen_t = t
		if cp == 0 then

			if not hz.sx then hz.sx, hz.sy = p.x, p.y end
		elseif cp == 1 then
			hz.x, hz.y, hz.z = p.x, p.y, p.z or 0
		end
		if (cp == 0 or cp == 1) and hz.sx and hz.x then
			local distance = math.sqrt((hz.x-hz.sx)^2 + (hz.y-hz.sy)^2)
			if distance > 25 then
				hz.eta = hz.t0 + math.min(MAX_FLIGHT, distance / PIE_SPEED)
			end
		end
	elseif cp == 2 then

		local d = p.x or 0
		if d >= 0.1 and d <= 6 and math.abs(p.y or 0) <= 2 and math.abs(p.z or 0) <= 2 then
			hz.eta = math.max(hz.eta or 0, hz.t0 + d)
		end
	end
	if hz.landing=="marker" and cp==1 and tostring(shared.boss_active_name or ""):find("life_stealer_automaton",1,true) then
		local ability="dark_carnival_life_stealer_automaton_open_wounds"
		local kv=KV_ABILITIES[ability]
		if math.abs(hz.r-kv.w)<=2 then
			hz.open_wounds,hz.guarded,hz.cc=true,true,true
			hz.ability_name,hz.label,hz.dmax=ability,"open_wounds",kv.dmax
		end
	end
	if hz.landing=="marker" and cp==1 and tostring(shared.boss_active_name or ""):find("morphling",1,true) then

		local recent=recent_adaptive
		if recent and t>=recent.t and t-recent.t<2.8 and math.abs(hz.r-recent.r)<=2 then
			hz.ability_name,hz.source_idx=recent.name,recent.idx
			hz.cc,hz.t,hz.guarded=true,TIER_LETHAL,true
		end
	end
	hz.pie_size = is_pie_marker(hz, t)
	if hz.eta then

		hz.t_exp = hz.eta + LANDING_PAD
	else
		local timeout = hz.pie_size and MAX_FLIGHT or 2.2
		hz.t_exp = hz.t0 + timeout + LANDING_PAD
	end
end

local function retain_landing(hz, t)
	if not hz or not hz.landing or not hz.x or not hz.y then return end

	landing_seq = landing_seq + 1
	hz.id = "landing:" .. landing_seq
	hz.src_ent, hz.pt_idx = nil, nil
	hz.layer = "landing"
	if hz.landing ~= "pie" and not is_pie_marker(hz, t) then
		local boss_nm = shared.boss_active_name
		local guard = (boss_nm and boss_nm:find("cogliacci", 1, true)) and 0.26 or 0.15
		if hz.bounce then

			hz.t_exp = math.max(t, math.min(hz.eta or t, t+0.65)) + 0.15
		else
			hz.t_exp = math.min(hz.t_exp or (t + guard), t + guard)
		end
	else
		local until_hit = hz.eta or 0
		if hz.pie_size and not hz.eta then until_hit = hz.t0 + MAX_FLIGHT end
		hz.t_exp = math.max(t, until_hit) + LANDING_PAD
	end
	active[hz.id] = hz
end

function H.on_particle_create(data)
	if not (data and data.index) then return end
	if shared.in_airlock then return end
	local fn = data.fullName or data.name
	if not fn or fn == "" then return end
	local low = fn:lower()
	if low:find("ringmaster_whip_twirl",1,true) and in_cogliacci() then
		local owner = data.entity or data.entityForModifiers
		if not owner or not is_ally_npc(owner) then whip_start = gt_now() end
		return
	end
	if pt_ignored(low) then return end
	local rule = match_rule(PARTICLE_RULES, low)
	if not rule then return end
	if rule.pat=="calldown_marker" and low:find("calldown_marker_ring",1,true)
		and tostring(shared.boss_active_name or ""):find("morphling",1,true) then return end
	if rule.nether_pre or rule.pat=="morphling_automaton_ion_shell" then
		local stem = (low:match("([^/]+)$") or low):gsub("%.vpcf_c$", ""):gsub("%.vpcf$", "")
		if stem~=rule.pat then return end
	end
	local ent = data.entity or data.entityForModifiers
	if ent and is_ally_npc(ent) then return end
	if rule.enemy_only then
		if ent then
			if is_ally_npc(ent) then return end
		else

			if rule.ally_hero then
				if team_has_hero(rule.ally_hero) and not shared.boss_active_name then return end
			elseif not shared.boss_active_name then
				return
			end
		end
	end

	if rule.pat == "ringmaster_innate_whoopee_cushion" and ent and safe_uname(ent) == "npc_dota_dark_carnival_whoopie_clown" then
		return
	end
	local x, y, z = nil, nil, 0
	local fx, fy = 1, 0
	if ent and Entity.IsEntity(ent) then
		local ok_p, p = pcall(Entity.GetAbsOrigin, ent)
		if ok_p and p then x, y, z = p.x, p.y, p.z end
		if rule.sh == "cone" then fx, fy = ent_forward(ent) end
	end
	local t = gt_now()
	local id = "pt:" .. tostring(data.index)
	retain_strike(active[id], t)
	retain_landing(active[id], t)

	if (rule.nether_pre and safe_uname(ent)~="npc_dota_thinker") or rule.landing == "pie" or rule.sh == "wheel_proj" or (rule.cp_pos and rule.cp_pos ~= 0) then x, y = nil, nil end
	local dly = rule.dly or 0
	local series_end
	if rule.whip then
		if whip_start and t >= whip_start and t < whip_start + 2.82 then
			dly = math.max(0, whip_start + 1.66 - t)
			series_end = whip_start + 1.66 + 2 * 0.33 + 0.50
		else
			dly = 0.47
		end
	end
	local is_cog_marker = (rule.pat == "calldown_marker" and in_cogliacci() ~= nil)
	if is_cog_marker or rule.pat == "cogliacci_bounce_burn" then
		x,y,ent = nil,nil,nil
	end
	active[id] = {
		id = id, pt_idx = tostring(data.index), layer = "pt", sh = rule.sh,
		ability_name = rule.ability,
		guarded = rule.whip or rule.guarded, whip = rule.whip, series_end = series_end,
		nether_pre = rule.nether_pre, pugna_warning = rule.pugna_warning, landing = rule.landing, wheel = (rule.sh == "wheel_proj") or (rule.wheel == true),
		t = is_cog_marker and TIER_LETHAL or rule.t, dt = rule.dt or "magic",
		bkb = rule.bkb == true, cc = is_cog_marker or (rule.cc == true),
		dmax = is_cog_marker and 2500 or (rule.dmax or 800),
		x = x, y = y, z = z,
		fx = fx, fy = fy, ux = 1, uy = 0, ang = rule.ang or 0.65,
		r = rule.r or 240, w = rule.w or 120, dist = rule.d or 1400,
		spd = rule.spd or 750, band = rule.band or 220,
		cp_pos = rule.cp_pos or 0,
		cp_rad = rule.cp_rad,
		cp_rad_any = rule.cp_rad_any == true,
		cp_dur = rule.cp_dur,
		cp_end = rule.cp_end,
		cp_spec = rule.cp_spec,
		cp_cone_spec = rule.cp_cone_spec,
		merge_calldown = rule.merge_calldown == true,
		static_beam = rule.static_beam == true,
		sharp_warning = rule.pat == "hoodwink_sharpshooter_range_finder",
		follow_ent = rule.follow_ent == true,
		src_is_thinker = (ent ~= nil and safe_uname(ent) == "npc_dota_thinker"),
		exact_tti = rule.exact_tti == true,
		src_ent = ent,
		t0 = t,
		t_hit = (dly > 0 and (rule.sh == "circle" or rule.sh == "cone" or rule.sh == "wheel_proj" or rule.static_beam))
			and (t + dly) or 0,
		t_exp = series_end or t + (rule.nether_pre and dly + BLAST_TAIL or rule.ttl or 2.5),
		linger = rule.linger,
		label = short_label(fn),
	}
	if active[id].wheel then wheel_until = t + 1.25 end
	if rule.sh == "wheel_proj" then
		if not wheel_batch or t-wheel_batch.spawn > 0.10 then
			wheel_batch = {spawn=t,n=0,lanes={},members={}}
		end
		wheel_batch.n = wheel_batch.n+1
		active[id].batch,active[id].ordinal = wheel_batch,wheel_batch.n
		wheel_batch.members[wheel_batch.n]={}
	end
	if rule.nether_pre then merge_blast(active[id]) end
	if rule.landing then update_landing(active[id], -1, {}) end
end

local function light_motion(cur,p,t)
	local dt=t-cur.vt
	if dt>=0.03 then
		local vx,vy=(p.x-(cur.sample_x or cur.x))/dt,(p.y-(cur.sample_y or cur.y))/dt
		if dt>0.60 or vx*vx+vy*vy>650^2 then
			cur.steady=nil
			cur.vx,cur.vy=0,0
		else
			local dot=cur.vx*vx+cur.vy*vy
			local same=dot>0 and dot*dot>.9999*(cur.vx^2+cur.vy^2)*(vx*vx+vy*vy)
			cur.steady=same and (cur.steady or t) or nil
			local blend=(cur.vx*vx+cur.vy*vy<=0) and 1 or 0.6
			cur.vx,cur.vy=cur.vx+(vx-cur.vx)*blend,cur.vy+(vy-cur.vy)*blend
		end
		cur.sample_x,cur.sample_y,cur.vt=p.x,p.y,t
	end
	cur.x,cur.y,cur.z=p.x,p.y,p.z or 0
end

local function update_spotlight_slot(hz, cp, p, t)
	local sid = "sp:" .. tostring(hz.pt_idx or hz.id) .. ":" .. tostring(cp)
	local pz = p.z or 0

	local near_ok = false
	if pz > 15 then
		local rx, ry = hz.ax or hero_x, hz.ay or hero_y
		if rx ~= 0 or ry ~= 0 then
			local dx, dy = (p.x or 0) - rx, (p.y or 0) - ry
			near_ok = (dx * dx + dy * dy) <= 3200 * 3200
		else
			near_ok = true
		end
	end
	if not near_ok then
		active[sid] = nil
		return
	end
	local cur = active[sid]
	if cur then
		light_motion(cur,p,t)
		cur.r = hz.r or cur.r or 305
		cur.t_exp = t + 1.5
	else
		active[sid] = {
			id = sid, layer = "pt", sh = "safe_zone",
			t = TIER_LETHAL, dt = "magic", bkb = false, cc = false, dmax = 2000,
			x = p.x, y = p.y, z = pz, vx = 0, vy = 0, vt = t, sample_x=p.x, sample_y=p.y,
			r = hz.r or 305,
			t0 = t, t_hit = 0, t_exp = t + 1.5,
			label = "SPOTLIGHT",
		}
	end
end

local function on_pt_cp(data)
	if not (data and data.index and data.position) then return end
	local hz = active["pt:" .. tostring(data.index)]
	if not hz then return end
	local cp = tonumber(data.controlPoint) or 0
	local p = data.position
	local t = gt_now()
	if hz.landing then
		update_landing(hz, cp, p)
		if hz.landing == "pie" or cp == 2 then return end
	end

	if hz.sh == "spotlight_arena" then
		if cp == 0 then
			hz.ax, hz.ay, hz.az = p.x, p.y, p.z or 0
		elseif cp == 7 then
			local nr = extract_radius(p, true)
			if nr then
				hz.r = nr
				local pref = "sp:" .. tostring(hz.pt_idx or hz.id) .. ":"
				for k = 1, 6 do
					local sp = active[pref .. k]
					if sp then sp.r = nr end
				end
			end
		elseif cp >= 1 and cp <= 6 then
			update_spotlight_slot(hz, cp, p, t)
		end
		return
	end

	if hz.wheel and hz.sh == "wheel_proj" or (hz.wheel and hz.layer == "pt" and hz.sh == "capsule") then
		if cp == 0 and not hz.x then
			hz.x, hz.y, hz.z = p.x, p.y, p.z or 0
			local origin=hz.batch.members[hz.ordinal]
			origin.x,origin.y=p.x,p.y
		elseif cp == 4 then
			hz.ax, hz.ay = p.x, p.y
		elseif cp == 1 then
			local vx, vy = p.x or 0, p.y or 0
			local speed = math.sqrt(vx*vx + vy*vy)
			if speed < 200 or speed > 3000 or (vx == hz.vx and vy == hz.vy) then return end
			observe_release(hz,t,vx,vy,speed)
			if hz.vx and hz.x then
				local elapsed = math.max(0,t-hz.t0)
				hz.x, hz.y = hz.x + hz.vx*elapsed, hz.y + hz.vy*elapsed
			end
			hz.vx, hz.vy, hz.spd = vx, vy, speed
			hz.ux, hz.uy = vx/speed, vy/speed
			hz.t0, hz.t_hit, hz.exact_tti = t, 0, true

			hz.t_exp = math.max(hz.t_exp,t+4.5)
			hz.dist = speed*(hz.t_exp-t)
			hz.sh = "capsule"
		end
		return
	end

	if cp == (hz.cp_pos or 0) then
		hz.x, hz.y, hz.z = p.x, p.y, p.z or hz.z or 0
		if hz.nether_pre then merge_blast(hz) end

		if hz.merge_calldown then
			for oid, ohz in pairs(active) do
				if oid ~= hz.id and ohz.layer == "pt" and ohz.sh == "circle" and ohz.x and ohz.y and ohz.label == "calldown_marker" then
					local dx, dy = ohz.x - hz.x, ohz.y - hz.y
					if dx * dx + dy * dy <= 75 * 75 then
						if (hz.r or 0) > (ohz.r or 0) then ohz.r = hz.r end
						if (hz.t or 0) > (ohz.t or 0) then ohz.t = hz.t end
						if hz.cc then ohz.cc = true end
						if hz.linger and (hz.linger > (ohz.linger or 0)) then ohz.linger = hz.linger end
						if (hz.dmax or 0) > (ohz.dmax or 0) then ohz.dmax = hz.dmax end
						ohz.label = hz.label
						active[hz.id] = nil
						return
					end
				end
			end
		elseif hz.label == "calldown_marker" then
			for oid, ohz in pairs(active) do
				if oid ~= hz.id and ohz.merge_calldown and ohz.x and ohz.y then
					local dx, dy = ohz.x - hz.x, ohz.y - hz.y
					if dx * dx + dy * dy <= 75 * 75 then
						if (ohz.r or 0) > (hz.r or 0) then hz.r = ohz.r end
						if (ohz.t or 0) > (hz.t or 0) then hz.t = ohz.t end
						if ohz.cc then hz.cc = true end
						if ohz.linger and (ohz.linger > (hz.linger or 0)) then hz.linger = ohz.linger end
						if (ohz.dmax or 0) > (hz.dmax or 0) then hz.dmax = ohz.dmax end
						hz.label = ohz.label
						active[oid] = nil
						break
					end
				end
			end
		end

		if hz.ex and hz.ey then
			local dx, dy = hz.ex - hz.x, hz.ey - hz.y
			local len = math.sqrt(dx * dx + dy * dy)
			if len > 25 then
				hz.ux, hz.uy = dx / len, dy / len
				if hz.static_beam or len > (hz.dist or 0) then hz.dist = len end
			end
		end
		return
	end

	if hz.cp_end and cp == hz.cp_end then
		hz.ex, hz.ey = p.x, p.y
		if hz.x and hz.y then
			local dx, dy = hz.ex - hz.x, hz.ey - hz.y
			local len = math.sqrt(dx * dx + dy * dy)
			if len > 25 then
				hz.ux, hz.uy = dx / len, dy / len
				if hz.static_beam then
					hz.dist = len
				elseif not hz.spec_set then
					hz.dist = len
				end
				if not hz.static_beam and (hz.spd or 0) >= 250 then
					hz.t_exp = (hz.t0 or t) + math.min(3.2, (hz.dist or len) / hz.spd + 0.18)
				end
			end
		end
		return
	end

	if hz.cp_spec and cp == hz.cp_spec then
		local sx, sy, sz = p.x or 0, p.y or 0, p.z or 0
		if sx >= 250 and sx <= 3000 then hz.spd = sx end
		if sy >= 200 and sy <= 4500 then hz.dist = sy; hz.spec_set = true end
		if sz >= 60 and sz <= 500 then hz.w = sz end
		if not hz.static_beam and (hz.spd or 0) >= 250 and (hz.dist or 0) > 25 then
			hz.t_exp = (hz.t0 or t) + math.min(3.2, hz.dist / hz.spd + 0.18)
		end
		return
	end

	if hz.cp_rad and cp == hz.cp_rad then
		local nr
		if hz.label and hz.label:find("razor_plasmafield", 1, true) then
			local ax, ay = math.abs(p.x or 0), math.abs(p.y or 0)
			if ax >= 220 and ax <= 950 and ay >= 220 and ay <= 950 then
				nr = math.max(ax, ay)
			elseif ax >= 220 and ax <= 950 then
				nr = ax
			elseif ay >= 220 and ay <= 950 then
				nr = ay
			end
		else
			nr = extract_radius(p, hz.cp_rad_any)
		end
		if nr then

			if hz.nether_pre then
				nr = math.max(nr, hz.r)
			elseif hz.label and hz.label:find("bounce_burn", 1, true) then
				nr = math.max(nr+16,215)
			elseif hz.label and hz.label:find("whip_aoe", 1, true) then
				nr = nr + 18
			elseif hz.label == "calldown_marker" and in_cogliacci() then
				if nr >= 174 and nr <= 201 then
					hz.bounce = true
					hz.ability_name = "dark_carnival_cogliacci_bounce_attack"
					nr = nr + 32
				else
					nr = nr + 20
				end
			elseif hz.label and hz.label:find("pugna_dc_decrepify_war", 1, true) then
				nr = math.max(nr, 680)
			elseif hz.label and hz.label:find("icicle_bomb", 1, true) then
				nr = math.max(nr, 540)
			end
			hz.r = nr
			if hz.landing then update_landing(hz, cp, p) end
		end
		return
	end

	if hz.cp_dur and cp == hz.cp_dur then
		local d = p.x or 0
		if d >= 0.30 and d <= 6.0 and math.abs(p.y or 0) <= 2 and math.abs(p.z or 0) <= 2 then
			hz.t_hit = (hz.t0 or t) + d
			hz.t_exp = math.max(hz.t_hit + 0.25, t + 0.35)
		end
		return
	end

	if hz.cp_cone_spec and cp == hz.cp_cone_spec then
		local cr, cdeg = p.x or 0, p.y or 0
		if cr >= 120 and cr <= 1400 then hz.r = cr end
		if cdeg >= 20 and cdeg <= 360 then hz.ang = math.rad(cdeg * 0.5) end
		if hz.src_ent and Entity.IsEntity(hz.src_ent) then
			hz.fx, hz.fy = ent_forward(hz.src_ent)
		end
		return
	end

	if cp == 1 and hz.sh == "cone" and hz.x then
		local is_param_tuple = (math.abs(p.z or 0) <= 1 and (p.x or 0) >= 100 and (p.x or 0) <= 1500 and (p.y or 0) >= 15 and (p.y or 0) <= 360)
		if not is_param_tuple then
			local dx, dy = (p.x or 0) - hz.x, (p.y or 0) - hz.y
			local l = math.sqrt(dx * dx + dy * dy)
			if l > 20 and l < 2400 then hz.fx, hz.fy = dx / l, dy / l end
		end
	end
end

H.on_particle_update = on_pt_cp
H.on_particle_update_fallback = on_pt_cp

function H.on_particle_update_ent(data)
	if not (data and data.index) then return end
	local hz = active["pt:" .. tostring(data.index)]
	if not hz then return end
	if data.entity and Entity.IsEntity(data.entity) then
		if hz.wheel then return end
		if hz.bounce or hz.ability_name == "dark_carnival_cogliacci_bounce_attack"
			or (hz.landing == "marker" and (in_cogliacci() or safe_uname(data.entity)=="npc_dota_cogliacci_bounce_ball")) then

			if not hz.x and (tonumber(data.controlPoint) or 0)==0 and safe_uname(data.entity)=="npc_dota_thinker" then
				local ok,p = pcall(Entity.GetAbsOrigin,data.entity)
				if ok and p then hz.x,hz.y,hz.z = p.x,p.y,p.z end
			end
			return
		end
		if hz.landing == "pie" then
			local ok, p = pcall(Entity.GetAbsOrigin, data.entity)
			if ok and p then update_landing(hz, tonumber(data.controlPoint) or 0, p) end
			return
		end
		if hz.sharp_warning then

			local cp = tonumber(data.controlPoint) or 0
			if cp == hz.cp_pos and is_ally_npc(data.entity) then active[hz.id]=nil; return end
			if cp == hz.cp_pos or cp == hz.cp_end then
				local ok,p = pcall(Entity.GetAbsOrigin,data.entity)
				if ok and p then on_pt_cp({index=data.index,controlPoint=cp,position=p}) end
			end
			return
		end
		if is_ally_npc(data.entity) then
			active[hz.id] = nil
			return
		end
		if hz.label and hz.label:find("whoopee_cushion", 1, true)
			and safe_uname(data.entity) == "npc_dota_dark_carnival_whoopie_clown" then
			active[hz.id] = nil
			return
		end
		hz.src_ent = data.entity
		local is_th = (safe_uname(data.entity) == "npc_dota_thinker")
		if is_th then hz.src_is_thinker = true end
		local cp = tonumber(data.controlPoint) or 0
		if cp == (hz.cp_pos or 0) then

			local can_snap = (hz.sh ~= "zone") or hz.follow_ent or is_th or (not hz.x)
			if can_snap then
				local ok_p, p = pcall(Entity.GetAbsOrigin, data.entity)
				if ok_p and p then
					hz.x, hz.y, hz.z = p.x, p.y, p.z
					if hz.sh == "spotlight_arena" then hz.ax, hz.ay, hz.az = p.x, p.y, p.z end
				end
			end
			if hz.sh == "cone" then hz.fx, hz.fy = ent_forward(data.entity) end
		end
	end
end

function H.on_particle_destroy(data)
	if not (data and data.index) then return end
	local idx_s = tostring(data.index)
	local hz = active["pt:" .. idx_s]
	local t = gt_now()
	retain_strike(hz, t)
	retain_landing(hz, t)
	if hz and hz.linger and hz.x and hz.y then
		local lid = "linger:" .. idx_s
		hz.id = lid
		hz.t_exp = hz.pugna_warning and math.min(hz.t_exp,t+hz.linger) or t+hz.linger
		hz.linger = nil
		active[lid] = hz
	end
	if hz and hz.sh == "spotlight_arena" then
		local pref = "sp:" .. idx_s .. ":"
		for k = 1, 6 do active[pref .. k] = nil end
	end
	active["pt:" .. idx_s] = nil
end

local smash_by_unit = {
	npc_dota_giant_melee_clown = "giant_clown_melee_smash",
	npc_dota_giga_melee_clown = "giga_clown_melee_smash",
	npc_dota_giga_melee_frog = "giga_frog_melee_smash",
	npc_dota_dark_carnival_gaoler = "dark_carnival_gaoler_melee_smash",
}

function H.smash_info(mod, mn)
	if not mn or not mn:find("melee_smash",1,true) then return end
	local ok, ab = pcall(Modifier.GetAbility, mod)
	local name, radius
	if ok and ab then
		local got, value = pcall(Ability.GetName, ab)
		if got and KV_ABILITIES[value] and value:find("melee_smash",1,true) then name = value end
		local read, r = pcall(Ability.GetLevelSpecialValueFor, ab, "impact_radius")
		if read and type(r) == "number" and r >= 100 and r <= 800 then radius = r end
	end
	local has_caster, caster = pcall(Modifier.GetCaster, mod)
	local unit = has_caster and caster and safe_uname(caster) or nil
	if not name then name = smash_by_unit[unit] end
	if not name and mn:find("giga_clown_melee_smash",1,true) then name = "giga_clown_melee_smash" end
	if not name and mn:find("giga_frog_melee_smash",1,true) then name = "giga_frog_melee_smash" end
	if not name and mn:find("gaoler_melee_smash",1,true) then name = "dark_carnival_gaoler_melee_smash" end
	local spec = name and KV_ABILITIES[name]
	local source = radius and "live" or (spec and spec.r and "kv" or "fallback")
	return name or "melee_smash", radius or (spec and spec.r) or 250, unit, source
end

local function thinker_rule(mod,mn)
	if mn:find(MORPH.."morph_",1,true) then return end
	local rule=match_rule(THINKER_MOD_RULES,mn:lower())
	if rule or not Modifier.GetAbility or not Ability.GetName then return rule end
	local ok,ab=pcall(Modifier.GetAbility,mod)
	if not ok or not ab then return end
	local named,name=pcall(Ability.GetName,ab)
	if named and type(name)=="string" and is_morph_spell(name) then
		for _,spec in ipairs(THINKER_MOD_RULES) do
			if spec.ability==name then return spec end
		end
	end
end

local eliteByMod = {}
for _, kind in ipairs({"explosive", "shock", "decay", "freezing"}) do
	eliteByMod["modifier_dark_carnival_elite_" .. kind] = kind
end
local carriers = setmetatable({}, {__mode = "k"})
local function remember_elite(npc, kind)
	local flags = carriers[npc]
	if not flags then flags = {}; carriers[npc] = flags end
	flags[kind] = true
	return flags
end

local function elite_death(npc, idx)
	if shared.in_airlock or not hero_team or not Entity.IsEntity(npc) then return end
	local ok, team = pcall(Entity.GetTeamNum, npc)
	if not ok or not team or team == hero_team then return end
	local flags = carriers[npc]
	carriers[npc] = nil
	local ok_m, mods = pcall(NPC.GetModifiers, npc)
	if ok_m and type(mods) == "table" then
		for i = 1, #mods do
			local valid, name = pcall(Modifier.GetName, mods[i])
			local kind = valid and eliteByMod[name]
			if kind then flags = flags or {}; flags[kind] = true end
		end
	end
	if not flags then return end
	local t = gt_now()
	local explosive = flags.explosive or (flags.lost_explosive and flags.lost_explosive >= t)
	local shock = flags.shock or (flags.lost_shock and flags.lost_shock >= t)
	if not (explosive or shock) then return end
	local ok_p, p = pcall(Entity.GetAbsOrigin, npc)
	if not ok_p or not p or not p.x or not p.y then return end
	local key = "death:" .. tostring(idx) .. ":"
	local function place(kind, r, delay, life, wave)
		local id = key .. kind
		if active[id] then return end
		active[id] = {id = id, layer = "death", sh = wave and "donut" or "circle", x = p.x, y = p.y, z = p.z or 0,
			elite = true, label = "elite_" .. kind, r = r, t = TIER_LETHAL, dt = "magic", cc = wave,
			t0 = wave and t + delay or t, t_hit = t + delay, t_exp = t + life,
			spd = wave and 467 or nil, band = wave and 120 or nil, source_idx = idx}
	end
	if explosive then place("explosive", 400, 1.5, 1.6, false) end
	if shock then place("shock", 550, 0.65, 2.04, true) end
end

function H.elite_threat(npc)
	local f = carriers[npc]
	if f == nil then
		f = false
		local ok, mods = pcall(NPC.GetModifiers, npc)
		if ok and type(mods) == "table" then
			for i = 1, #mods do
				local v, n = pcall(Modifier.GetName, mods[i])
				local k = v and eliteByMod[n]
				if k then f = f or {}; f[k] = true end
			end
		end
		carriers[npc] = f
	end
	if not f then return end
	return f.shock and 550 or f.explosive and 400 or f.decay and 600 or f.freezing and 350 or nil
end

function H.on_modifier_create(npc, mod, updating)
	if not (npc and mod) or shared.in_airlock then return end
	if npc==hero_ref then
		local ok,name=pcall(Modifier.GetName,mod)
		if ok and type(name)=="string" and (name:find("siphon",1,true) or name:find("life_drain",1,true)) then
			next_scan_t=0
		end
		return
	end
	if updating and carriers[npc] then return end
	local ok_m, mn = pcall(Modifier.GetName, mod)
	local kind = ok_m and eliteByMod[mn]
	if kind then
		if not is_ally_npc(npc) then remember_elite(npc, kind) end
		return
	end
	local un = safe_uname(npc)
	if un ~= "npc_dota_thinker" and un ~= "npc_dota_explosive_barrel" then return end
	if ok_m and type(mn)=="string" and mn:find("explosive_barrel",1,true)
		and not mn:find("cooldown",1,true) and not mn:find("passive",1,true) then
		local ok_ab,ab=pcall(Modifier.GetAbility,mod)
		local ok_name,name=pcall(Ability.GetName,ab)
		local ok_t,impact=pcall(Modifier.GetDieTime,mod)
		local t=gt_now()
		if ok_ab and ok_name and name=="aghsfort_explosive_barrel" and ok_t and type(impact)=="number"
			and impact>t and impact<t+30 and not is_ally_npc(npc) then
			local r=H.barrel_radius(ab)
			local ok_p,p=pcall(Entity.GetAbsOrigin,npc)
			if r and ok_p and p then
				local id="barrel:"..tostring(Entity.GetIndex(npc))
				active[id]={id=id,layer="think",sh="circle",t=TIER_HEAVY,dt="none",r=r,
					x=p.x,y=p.y,z=p.z or 0,t0=t,t_hit=impact,t_exp=impact+0.15,
					label="explosive_barrel",ability_name=name,mod=mod}
			end
		end
		return
	end
	if un~="npc_dota_thinker" then return end
	if not (ok_m and type(mn) == "string" and mn ~= "") then return end
	local rule = thinker_rule(mod,mn)
	if not rule then return end

	local caster = nil
	if Modifier.GetCaster then
		local ok_c, c = pcall(Modifier.GetCaster, mod)
		if ok_c and c and Entity.IsEntity(c) then caster = c end
	end
	if caster then
		local cu = safe_uname(caster)
		local ok_h, is_h = false, false
		if Entity.IsHero then ok_h, is_h = pcall(Entity.IsHero, caster) end
		local is_hero_caster = (ok_h and is_h == true) or (cu ~= nil and cu:find("^npc_dota_hero_") ~= nil)
		if (is_hero_caster or is_morph_spell(rule.ability)) and is_ally_npc(caster) then return end
	elseif rule.enemy_only then
		if not shared.boss_active_name then return end
		if rule.ally_hero and team_has_hero(rule.ally_hero) then return end
	end
	local ok_p, p = pcall(Entity.GetAbsOrigin, npc)
	if not (ok_p and p) then return end
	local t = gt_now()
	local ok_dt, die_t = pcall(Modifier.GetDieTime, mod)
	local has_die = (ok_dt and type(die_t) == "number" and die_t > t and die_t < t + 30)
	if rule.nether_pre then
		local id = "th:"..tostring(Entity.GetIndex(npc))..":"..rule.pat
		local old = active[id]
		if updating and not old then return end
		local start = old and old.t0 or t
		local impact = old and old.t_hit or (start+rule.dly)
		if has_die then impact=math.min(impact,die_t) end
		active[id]={
			id=id, layer="think", sh=rule.sh, t=rule.t, dt=rule.dt, dmax=rule.dmax,
			x=p.x, y=p.y, z=p.z or 0, r=rule.r, nether_pre=true,
			t0=start, t_hit=impact, t_exp=impact+BLAST_TAIL, label=short_label(mn),
			ability_name=rule.ability, source_idx=caster and Entity.GetIndex(caster) or nil,
		}
		merge_blast(active[id])
		return
	end
	if is_morph_spell(rule.ability) then
		local id="th:"..tostring(Entity.GetIndex(npc))..":"..rule.pat
		local old=active[id]
		local zone=rule.sh=="zone"
		if updating and not old and not zone then return end
		local start=old and old.t0 or t
		local deadline=start+(rule.dly or 1)
		if has_die then deadline=zone and die_t or math.min(deadline,die_t) end
		if old and not zone then deadline=math.min(deadline,old.t_hit) end
		active[id]={id=id,layer="think",sh=rule.sh,t=rule.t,dt=rule.dt,bkb=rule.bkb,cc=rule.cc,
			dmax=rule.dmax or 800,r=rule.r,x=p.x,y=p.y,z=p.z or 0,t0=start,
			t_hit=zone and 0 or deadline,t_exp=deadline+(zone and 0 or 0.1),exact_tti=false,
			label=rule.pat,ability_name=rule.ability,source_idx=caster and Entity.GetIndex(caster) or nil}
		return
	end
	local smash, radius = H.smash_info(mod, mn)
	if smash then

		local id = "th:" .. tostring(Entity.GetIndex(npc)) .. ":" .. rule.pat
		local impact = has_die and die_t or (t + 1.0)
		active[id] = {
			id=id, layer="think", sh="circle", t=TIER_HEAVY, dt="phys", bkb=true, cc=true,
			x=p.x, y=p.y, z=p.z or 0, r=radius, t0=t, t_hit=impact, t_exp=impact+0.15,
			exact_tti=false, landing="smash", guarded=true, eta=impact, label=smash, ability_name=smash, source_idx=caster and Entity.GetIndex(caster) or nil,
		}
		return
	end
	local exp = has_die and die_t or (t + (rule.dly or 5.0))
	local t_hit = (rule.sh == "circle") and (has_die and math.min(exp, t + (rule.dly or 1.6)) or (t + (rule.dly or 1.1))) or 0

	if rule.sh == "circle" then
		for _, hz in pairs(active) do
			if hz.layer == "pt" and hz.sh == "circle" and not hz.nether_pre and hz.landing ~= "pie" and hz.x and hz.y then
				local dx, dy = hz.x - p.x, hz.y - p.y
				if dx * dx + dy * dy <= 48 * 48 then
					if has_die then

						local merge_exp = math.min(exp, t + (rule.dly or 2.0) + 0.50)
						if hz.landing then hz.eta = math.max(hz.eta or 0, merge_exp) end
						hz.t_hit = t_hit
						hz.exact_tti = (merge_exp - t) >= 0.85
						hz.t_exp = math.min(math.max(hz.t_exp or merge_exp, merge_exp + 0.1), merge_exp + 0.35)
					end
					if rule.ability then
						hz.ability_name = rule.ability
						hz.source_idx = caster and Entity.GetIndex(caster) or nil
						hz.r = math.max(hz.r or 0, rule.r or 0)
					end
					if rule.t > hz.t then hz.t = rule.t end
					if rule.cc then hz.cc = true end
					if rule.bkb then hz.bkb = true end
					if (rule.dmax or 0) > (hz.dmax or 0) then hz.dmax = rule.dmax end
					return
				end
			end
		end
	end

	local idx = Entity.GetIndex(npc)
	local id = "th:" .. tostring(idx) .. ":" .. rule.pat
	active[id] = {
		id = id, layer = "think", sh = rule.sh,
		t = rule.t, dt = rule.dt or "magic",
		bkb = rule.bkb == true, cc = rule.cc == true,
		dmax = rule.dmax or 800,
		x = p.x, y = p.y, z = p.z or 0,
		r = rule.r or 260,
		exact_tti = has_die and (exp - t) >= 0.85,
		src_ent = npc,
		t0 = t, t_hit = has_die and t_hit or 0, t_exp = exp,

		acid_pool = rule.pat == "cosmic_jelly_acid_pool",
		label = rule.pat == "cosmic_jelly_acid_pool" and rule.pat or short_label(mn), ability_name = rule.ability,
		source_idx = caster and Entity.GetIndex(caster) or nil,
	}
end

function H.on_modifier_update(npc, mod)
	H.on_modifier_create(npc, mod, true)
end

function H.on_modifier_destroy(npc, mod)
	if not (npc and mod) then return end
	local f = carriers[npc]
	if f then
		local ok, name = pcall(Modifier.GetName, mod)
		local k = ok and eliteByMod[name]
		if k and f[k] then
			f[k] = nil
			if k == "explosive" or k == "shock" then
				local ok_a, alive = pcall(Entity.IsAlive, npc)
				local ok_h, hp = pcall(Entity.GetHealth, npc)
				local dying = (ok_a and alive == false) or (ok_h and type(hp) == "number" and hp <= 0)
				f["lost_" .. k] = gt_now() + (dying and 0.70 or 0.12)
			end
			return
		end
	end
	local valid,index=pcall(Entity.GetIndex,npc)
	if valid and index then
		local id="barrel:"..tostring(index)
		local barrel=active[id]
		if barrel and barrel.mod==mod and gt_now()<barrel.t_hit-0.1 then active[id]=nil end
	end
	local un = safe_uname(npc)
	if un ~= "npc_dota_thinker" then return end
	local ok_m, mn = pcall(Modifier.GetName, mod)
	if not (ok_m and type(mn) == "string" and mn ~= "") then return end
	local rule = thinker_rule(mod,mn)
	if not rule then return end
	local ok_i, idx = pcall(Entity.GetIndex, npc)
	if ok_i and idx then
		local id = "th:" .. tostring(idx) .. ":" .. rule.pat
		local hz = active[id]
		if hz and hz.nether_pre then retain_strike(hz,gt_now()) end
		if hz and hz.landing == "smash" then

			landing_seq = landing_seq+1
			hz.id = "landing:" .. landing_seq
			hz.layer = "landing"
			active[hz.id] = hz
		end
		active[id] = nil
	end
end

local function match_moving_spec(ent)
	local un = safe_uname(ent)
	if un and MOVING_UNITS[un] then return un, MOVING_UNITS[un] end
	if Entity.GetClassName then
		local ok_c, cn = pcall(Entity.GetClassName, ent)
		if ok_c and cn == "C_DOTA_Unit_Cogliacci_HowlingMass" then
			return "npc_dota_cogliacci_howling_mass", MOVING_UNITS.npc_dota_cogliacci_howling_mass
		elseif ok_c and (cn == "CDOTA_DarkCarnival_SvenAutomaton_Warcry_Shield" or cn == "C_DOTA_DarkCarnival_SvenAutomaton_Warcry_Shield") then
			return "npc_dota_dark_carnival_sven_automaton_warcry_orbit_shield", MOVING_UNITS.npc_dota_dark_carnival_sven_automaton_warcry_orbit_shield
		end
	end
	return nil, nil
end

local function register_moving_ent(ent)
	if not (ent and Entity.IsEntity(ent) and Entity.IsNPC(ent)) then return end
	if is_ally_npc(ent) then return end
	local un, spec = match_moving_spec(ent)
	if not spec then return end
	local idx = Entity.GetIndex(ent)
	local ok_p, p = pcall(Entity.GetAbsOrigin, ent)
	if not (ok_p and p) then return end
	local t = gt_now()
	moving_ents[idx] = {
		ent = ent, spec = spec, name = un,
		px = p.x, py = p.y, pt = t,
		vx = 0, vy = 0,
	}
end

local slot_cache = setmetatable({}, {__mode = "k"})
local function slot_abilities(npc, t)
	local c = slot_cache[npc]
	if c and t < c.exp and c.exp - t <= 0.5 then return c end
	c = {exp = t + 0.5}
	for slot = 0, H.EXTRA_SLOTS[safe_uname(npc)] or 9 do
		local ok_a, ab = pcall(NPC.GetAbilityByIndex, npc, slot)
		if ok_a and ab and Entity.IsAbility(ab) and not Ability.IsPassive(ab) then c[#c + 1] = slot end
	end
	slot_cache[npc] = c
	return c
end
H.slot_abilities = slot_abilities

function H.on_entity_create(ent)
	if shared.in_airlock then return end
	register_moving_ent(ent)
end

function H.on_entity_destroy(ent)
	if ent then carriers[ent] = nil; slot_cache[ent] = nil end
	if not (ent and Entity.IsEntity(ent)) then return end
	local ok_i, idx = pcall(Entity.GetIndex, ent)
	if not ok_i or not idx then return end
	if moving_ents[idx] then
		moving_ents[idx] = nil
		active["unit:" .. tostring(idx)] = nil
	end
	active["cast:" .. tostring(idx)] = nil
	active["song:"..tostring(idx)]=nil
end

function H.barrel_radius(ab)
	if not ab then return end
	for _,key in ipairs({"explosion_radius", "blast_radius", "radius"}) do
		local ok,r = pcall(Ability.GetLevelSpecialValueFor, ab, key)
		if ok and type(r)=="number" and r>0 and r<=3000 then return r,key end
	end
	local ok,r = pcall(Ability.GetAOERadius, ab)
	if ok and type(r)=="number" and r>0 and r<=3000 then return r,"aoe" end
end

local function cast_spec(anm, ab)
	if anm=="aghsfort_explosive_barrel" then
		local radius = H.barrel_radius(ab)
		if radius then
			return {t=TIER_HEAVY, sh="circle", pbaoe=true, dt="none", r=radius, no_lazy=true}
		end
	elseif anm and not CAST_SKIP[anm] then
		return KV_ABILITIES[anm]
	end
end

local function register_cast_hazard(npc, idx, np, anm, kv, in_ch, t)
	if not (kv and kv.sh ~= "buff" and kv.sh ~= "passive" and kv.sh ~= "summon") then return false end
	local ck = tostring(idx) .. ":" .. anm
	local t0 = cast_seen[ck]
	local cast_id = "cast:"..tostring(idx)
	if kv.sh=="donut" then cast_id=cast_id..":"..anm end
	local last = active[cast_id]
	if not last or last.ability_name~=anm or (last.t_exp and t>=last.t_exp) then t0=nil end
	if not t0 or (t - t0) > math.max(3.0, (kv.cp or 0) + (kv.ch or 0) + 1.2) then
		t0 = t
		cast_seen[ck] = t0
	end
	local cp = kv.cp or 0.6
	local ch = kv.ch or 0
	local dly = kv.dly or 0
	local sh = kv.sh
	local r = kv.r or 0
	local id = cast_id

	if anm==MORPH.."agi_adaptive_strike" or anm==MORPH.."str_adaptive_strike" then
		recent_adaptive={t=t,name=anm,idx=idx,r=r}
	end
	if anm==SONG then morph_song(npc,t) return true end
	if anm==MORPH.."axe_culling_blade" then

		local fx,fy,known=ent_forward(npc)
		if not known then return false end
		local key=id..":"..anm
		local prev=active[key]
		if not prev or prev.t_exp<=t then
			active[key]={id=key,layer="guard",sh="circle",t=kv.t,dt=kv.dt,bkb=kv.bkb,
				x=np.x+fx*kv.d,y=np.y+fy*kv.d,z=np.z,r=r,t0=t,t_hit=t+dly,t_exp=t+dly+0.1,
				dmax=kv.dmax,ability_name=anm,source_idx=idx,label="axe_culling_blade"}
		end
		return true
	end
	local exact_cast = (not in_ch) and (not kv.no_lazy) and ((dly >= 1.1) or (cp >= 1.1))
	if sh == "cone" then

		local rad = (r >= 100) and math.min(r, 1400) or ((kv.d and kv.d >= 100) and math.min(kv.d, 1400) or 500)
		local fx, fy, known = ent_forward(npc)
		if is_morph_spell(anm) and not known then return false end
		active[id] = {
			id = id, layer = "cast", sh = "cone",
			t = kv.t, dt = kv.dt or "magic",
			bkb = kv.bkb == true, cc = kv.cc == true,
			dmax = kv.dmax or 1000,
			x = np.x, y = np.y, z = np.z or 0,
			fx = fx, fy = fy, ang = kv.ang or 0.68,
			r = rad, src_ent = npc,
			exact_tti = exact_cast,
			t0 = t0,
			t_hit = (in_ch and 0) or (t0 + math.max(0.25, cp)),
			t_exp = t + 0.45,
			label = short_label(anm), ability_name = anm, source_idx = idx,
		}
		return true
	elseif sh == "capsule" then

		if anm==WHOOPIE then
			if t-(cast_seen["shot:"..tostring(idx)] or -99)<0.35 then return false end
			local prev=active[id]
			local launch=(prev and prev.whoopie and prev.t_exp>t and prev.launch) or t+cp
			local fx,fy,known=ent_forward(npc)
			if not known then return false end
			active[id]={id=id,layer="cast",sh="capsule",whoopie=true,caster_idx=idx,
				x=np.x,y=np.y,z=np.z or 0,ux=fx,uy=fy,dist=kv.d,spd=kv.spd,w=kv.w,
				t=kv.t,dt=kv.dt,dmax=kv.dmax,launch=launch,t0=launch,t_hit=launch,
				t_exp=math.min(t+0.18,launch+0.2),exact_tti=false,label="whoopie_blast",ability_name=anm,source_idx=idx}
			return true
		end

		local dist = (kv.d and kv.d >= 120) and math.min(kv.d, is_morph_spell(anm) and 3000 or 1800) or (r >= 120 and r or 750)
		local fx, fy, known = ent_forward(npc)
		if is_morph_spell(anm) and not known then return false end
		active[id] = {
			id = id, layer = "cast", sh = "capsule",
			t = kv.t, dt = kv.dt or "magic",
			bkb = kv.bkb == true, cc = kv.cc == true,
			dmax = kv.dmax or 1000,
			x = np.x, y = np.y, z = np.z or 0,
			ux = fx, uy = fy,
			dist = dist, w = (kv.w and kv.w > 0) and kv.w or 140, ew = kv.ew,
			spd = kv.spd or 1200,
			src_ent = npc,
			exact_tti = exact_cast,
			t0 = t0,
			t_hit = (in_ch and 0) or (t0 + math.max(0.25, cp)),
			t_exp = t + 0.45,
			label = short_label(anm), ability_name = anm, source_idx = idx,
		}
		return true
	elseif sh == "donut" then

		local prev = active[id]
		local wave_delay = math.max(0, cp) + ((anm == "dark_carnival_tidehunter_automaton_ravage" and ch > 0) and ch or 0)
		local wave_t0 = (prev and prev.cast_start == t0) and prev.t0 or (t0 + wave_delay)
		active[id] = {
			id = id, layer = "cast", sh = "donut", cast_start = t0,
			t = kv.t, dt = kv.dt or "magic",
			bkb = kv.bkb == true, cc = kv.cc == true,
			dmax = kv.dmax or 1000,
			x = np.x, y = np.y, z = np.z or 0,
			r = (r >= 300) and math.min(r, 20000) or 1400,
			spd = (kv.spd and kv.spd >= 150) and kv.spd or 700,
			band = (kv.band and kv.band >= 100) and kv.band or 220,
			src_ent = npc,
			exact_tti = false,
			t0 = wave_t0,
			t_hit = 0,
			t_exp = math.max(t + 0.45, wave_t0 + math.max(2.4, r/math.max(150,kv.spd or 700)+0.25)),
			label = short_label(anm), ability_name = anm, source_idx = idx,
		}
		return true
	elseif kv.pbaoe and ((r >= 120 and r <= 1100) or anm=="aghsfort_explosive_barrel") then

		if anm == "dark_carnival_gaoler_shock" then

			local g_r = 425
			local g_sh = "circle"
			local g_hit = t0 + 1.5
			local g_exact = true
			local ch_t0
			if in_ch then

				ch_t0 = last and last.ability_name==anm and last.src_ent==npc
					and last.t_exp>t and last.sh=="zone" and last.channel_start or t
				local pulse = math.floor(math.max(0, t - ch_t0) / 0.7) + 1
				g_r = math.min(945, 300 + (pulse + 1) * 80 + 45)
				g_sh = "zone"
				g_hit = 0
				g_exact = false
			end
			active[id] = {
				id = id, layer = "cast", sh = g_sh,
				t = TIER_LETHAL, dt = "magic",
				bkb = false, cc = false, dmax = 1274,
				x = np.x, y = np.y, z = np.z or 0,
				r = g_r, src_ent = npc,
				exact_tti = g_exact, channel_start = ch_t0,
				t0 = t0, t_hit = g_hit, t_exp = t + 0.55,
				label = "gaoler_shock", ability_name = anm, source_idx = idx,
			}
			return true
		end
		local is_zone = (sh == "zone") or (in_ch and ch >= 3.0 and dly == 0)
		local hit_delay = (dly > 0) and dly or ((ch > 0 and ch <= 2.5) and ch or math.max(0.25, cp))
		active[id] = {
			id = id, layer = "cast",
			sh = is_zone and "zone" or "circle",
			t = kv.t, dt = kv.dt or "magic",
			bkb = kv.bkb == true, cc = kv.cc == true,
			dmax = kv.dmax or 1000,
			x = np.x, y = np.y, z = np.z or 0,
			r = r,
			src_ent = npc,
			exact_tti = (not is_zone) and not kv.no_lazy and (hit_delay >= 1.15),
			t0 = t0,
			t_hit = is_zone and 0 or (t0 + hit_delay),
			t_exp = t + 0.45,
			label = short_label(anm), ability_name = anm, source_idx = idx,
		}
		return true
	end
	return false
end

function H.on_unit_animation(data)
	if shared.in_airlock or not (data and data.unit) then return end
	local npc = data.unit
	if not (Entity.IsEntity(npc) and Entity.IsNPC(npc) and Entity.IsAlive(npc)) then return end
	if is_ally_npc(npc) then return end
	local ok_p, np = pcall(Entity.GetAbsOrigin, npc)
	if not (ok_p and np) then return end
	local dx, dy = np.x - hero_x, np.y - hero_y
	local scan_range = safe_uname(npc)=="npc_dota_morphling_automaton" and 3200 or 1900
	if dx * dx + dy * dy > scan_range^2 then return end
	local idx = Entity.GetIndex(npc)
	local t = gt_now()
	local slots = slot_abilities(npc, t)
	for si = 1, #slots do
		local ok_a, ab = pcall(NPC.GetAbilityByIndex, npc, slots[si])
		if ok_a and ab and Entity.IsAbility(ab) then
			local ok_ph, in_ph = pcall(Ability.IsInAbilityPhase, ab)
			local ok_ch, in_ch = pcall(Ability.IsChannelling, ab)
			if (ok_ph and in_ph) or (ok_ch and in_ch) then
				local ok_an, anm = pcall(Ability.GetName, ab)
				local kv = ok_an and cast_spec(anm, ab)
				if kv and register_cast_hazard(npc, idx, np, anm, kv, ok_ch and in_ch, t) then
					return
				end
			end
		end
	end
end

function H.on_unit_animation_end(data)
	if not (data and data.unit) then return end
	local u = data.unit
	local ok_i, idx = pcall(Entity.GetIndex, u)
	if not (ok_i and idx) then return end
	local exact_id = "cast:" .. tostring(idx)
	local pref = exact_id .. ":"
	for id, hz in pairs(active) do
		if hz.layer == "cast" and (id == exact_id or id:sub(1, #pref) == pref) then
			local still_busy = false
			if Entity.IsEntity(u) and Entity.IsAlive(u) then
				local slots = slot_abilities(u, gt_now())
				for si = 1, #slots do
					local ok_a, ab = pcall(NPC.GetAbilityByIndex, u, slots[si])
					if ok_a and ab and Entity.IsAbility(ab) then
						local ok_ph, in_ph = pcall(Ability.IsInAbilityPhase, ab)
						local ok_ch, in_ch = pcall(Ability.IsChannelling, ab)
						if (ok_ph and in_ph) or (ok_ch and in_ch) then still_busy = true; break end
					end
				end
			end
			if not still_busy and not (hz.sh=="donut" and gt_now()>=hz.t0-0.05) then active[id] = nil end
		end
	end
end

function H.on_npc_dying(npc)
	if not npc then return end
	local ok_i, idx = pcall(Entity.GetIndex, npc)
	if not (ok_i and idx) then return end
	elite_death(npc, idx)
	moving_ents[idx] = nil
	active["unit:" .. tostring(idx)] = nil
	active["aura:" .. tostring(idx)] = nil
	active["song:"..tostring(idx)]=nil
	active["infest:" .. tostring(idx)] = nil
	active["drain:" .. tostring(idx)] = nil
	local exact_id = "cast:" .. tostring(idx)
	local pref = exact_id .. ":"
	for id, hz in pairs(active) do
		if hz.layer == "cast" and (id == exact_id or id:sub(1, #pref) == pref) then
			active[id] = nil
		end
	end
end

function H.siphon_reach(hero, npc, idx, p, hpos, t)
	local key = "siphon_reach:" .. idx
	local ab = NPC.GetAbility(npc, "dark_carnival_death_prophet_spirit_siphon")
	local d2 = (p.x - hpos.x) ^ 2 + (p.y - hpos.y) ^ 2
	if d2 > 932 ^ 2 or active["drain:" .. idx] or not (ab and Entity.IsAbility(ab)) or Ability.IsHidden(ab)
		or NPC.IsStunned(npc) or NPC.HasState(npc, Enum.ModifierState.MODIFIER_STATE_SILENCED)
		or NPC.HasState(npc, Enum.ModifierState.MODIFIER_STATE_HEXED) or (Ability.GetLevel(ab) or 0) < 1 then
		active[key] = nil
		return
	end
	local healthy = Entity.GetHealth(hero) > 0.58 * Entity.GetMaxHealth(hero)
	local cd = Ability.GetCooldown(ab) or 0
	local ranged = NPC.IsRanged(hero)
	local reach = ranged and (NPC.GetAttackRange(hero) or 0) or 0
	local ms = math.max(145, math.min(650, NPC.GetMoveSpeed(hero) or 330))
	local warn = math.max(0.27, math.min(1.70, 0.18 + (552 - math.sqrt(d2)) / ms))
	local h = active[key]
	local retreat = h and h.src_ent == npc and t >= h.t0 and t <= h.t_exp and cd <= 1.70 and d2 <= 567 ^ 2
	if not Ability.IsInAbilityPhase(ab) and ((cd > warn and not retreat) or (healthy and not ranged)
		or (healthy and reach < 525 and d2 > 360 ^ 2 and not retreat)) then
		active[key] = nil
		return
	end
	if not h or h.src_ent ~= npc then
		h = {id = key, layer = "guard", sh = "zone", t = TIER_HEAVY, dt = "magic", bkb = false, cc = false, dmax = 0,
			src_ent = npc, source_idx = idx, guarded = true, precaution = true, exact_tti = false, t_hit = 0, label = "siphon_range"}
		active[key] = h
	end
	h.r, h.x, h.y, h.z, h.t0, h.t_exp = healthy and 496 or 537, p.x, p.y, p.z or 0, t, t + 0.18
end

function H.kidnap_reach(hero, npc, idx, p, hpos, t, npcs)
	local key = "kidnap:" .. idx
	local ab = NPC.GetAbility(npc, "dark_carnival_broodmother_kidnap")
	if (p.x - hpos.x) ^ 2 + (p.y - hpos.y) ^ 2 > 710 ^ 2 or not (ab and Entity.IsAbility(ab))
		or NPC.IsStunned(npc) or NPC.HasState(npc, Enum.ModifierState.MODIFIER_STATE_SILENCED)
		or (Ability.GetLevel(ab) or 0) < 1 or (Ability.GetCooldown(ab) or 0) > 0.22 then
		active[key] = nil
		return
	end
	local melee = not NPC.IsRanged(hero) or (NPC.GetAttackRange(hero) or 0) < 350
	if melee and Entity.GetHealth(hero) >= Entity.GetMaxHealth(hero) * 0.52 then
		local adds = 0
		for i = 1, #npcs do
			local u = npcs[i]
			if u ~= npc and Entity.IsEntity(u) and Entity.IsAlive(u) and not Entity.IsDormant(u) then
				local q = Entity.GetAbsOrigin(u)
				if q and (q.x - hpos.x) ^ 2 + (q.y - hpos.y) ^ 2 < 550 ^ 2 and not (NPC.GetUnitName(u) or ""):find("broodmother_egg", 1, true) then
					adds = adds + 1
					if adds >= 3 then break end
				end
			end
		end
		if adds < 3 then active[key] = nil return end
	end
	local h = active[key]
	if not h or h.src_ent ~= npc then
		h = {id = key, layer = "guard", sh = "zone", t = TIER_HEAVY, dt = "phys", bkb = true, cc = true, dmax = 0, precaution = true,
			src_ent = npc, source_idx = idx, guarded = true, exact_tti = false, t_hit = 0, label = "kidnap_range"}
		active[key] = h
	end
	h.r, h.x, h.y, h.z, h.t0, h.t_exp = melee and 348 or 288, p.x, p.y, p.z or 0, t, t + 0.17
end

function H.finale_clearance(hero, npc, idx, p, t)
	local key = "cog_center:" .. idx
	local h = active[key]
	if h and (h.src_ent ~= npc or t < h.t0) then active[key], h = nil, nil end
	local volley = false
	local wheel = NPC.GetAbility(npc, "dark_carnival_cogliacci_wheel_of_wonder")
	local ball = NPC.GetAbility(npc, "dark_carnival_cogliacci_bounce_attack")
	if (wheel and (Ability.IsInAbilityPhase(wheel) or Ability.IsChannelling(wheel)))
		or (ball and (Ability.IsInAbilityPhase(ball) or Ability.IsChannelling(ball))) then volley = true end
	if not volley then
		for i = 1, #active_list do
			local w = active_list[i]
			if (w.wheel or w.bounce) and w.x and w.y and (not w.t_exp or t < w.t_exp) then
				local el = math.max(0, t - (w.t0 or t))
				local dx, dy = w.x + (w.vx or 0) * el - p.x, w.y + (w.vy or 0) * el - p.y
				local spent = w.wheel and w.sh == "capsule" and w.spd and w.dist and el * w.spd > w.dist
				if not spent and dx * dx + dy * dy <= 820 ^ 2 then volley = true break end
			end
		end
	end
	if not volley and (not h or t >= h.t_exp) then active[key] = nil return end
	if not h then
		h = {id = key, layer = "guard", sh = "zone", t = TIER_HEAVY, dt = "pure", bkb = true, dmax = 0, precaution = true,
			src_ent = npc, source_idx = idx, guarded = true, finale_center = true, exact_tti = false, t0 = t, t_hit = 0, label = "cog_clearance"}
		active[key] = h
	end
	if volley then h.t_exp = math.max(h.t_exp or 0, t + 0.26) end
	h.r = NPC.IsRanged(hero) and math.min(390, math.max(235, (NPC.GetAttackRange(hero) or 400) - 125)) or 196
	h.x, h.y, h.z = p.x, p.y, p.z or 0
end

function H.precaution(hero, npc, idx, p, un_s, hpos, t, npcs)
	if carriers[npc] == nil then H.elite_threat(npc) end
	local pw = shared.dc_precaution_ui
	if not (pw and pw:Get()) then return end
	if un_s == "npc_dota_dark_carnival_death_prophet" then
		H.siphon_reach(hero, npc, idx, p, hpos, t)
	elseif un_s == "npc_dota_dark_carnival_broodmother" then
		H.kidnap_reach(hero, npc, idx, p, hpos, t, npcs)
	elseif un_s == "npc_dota_boss_cogliacci" or un_s == "npc_dota_practice_cogliacci" then
		H.finale_clearance(hero, npc, idx, p, t)
	end
end

function H.infest_party(hero, t)
	local mine = false
	local ok_m, mods = pcall(NPC.GetModifiers, hero)
	if ok_m and type(mods) == "table" then
		for i = 1, #mods do
			local ok_n, n = pcall(Modifier.GetName, mods[i])
			local l = ok_n and type(n) == "string" and n:lower() or ""
			if l:find("infest", 1, true) and not l:find("modifier_life_stealer_infest", 1, true)
				and not l:find("cooldown", 1, true) and not l:find("ready", 1, true) and not l:find("intrinsic", 1, true)
				and not l:find("immunity", 1, true) and not l:find("counter", 1, true) then
				mine = true
				break
			end
		end
	end
	local zones = H.infest_zones
	if not zones then zones = {}; H.infest_zones = zones end
	local gen = (H.infest_gen or 0) + 1
	H.infest_gen = gen
	if mine and Heroes and Heroes.GetAll then
		for _, mate in ipairs(Heroes.GetAll() or {}) do
			if mate ~= hero and Entity.IsEntity(mate) and Entity.IsAlive(mate) and not Entity.IsDormant(mate)
				and Entity.GetTeamNum(mate) == hero_team and not NPC.IsIllusion(mate) then
				local mp = Entity.GetAbsOrigin(mate)
				local id = "infest_party:" .. tostring(Entity.GetIndex(mate))
				local z = zones[id] or {id = id, layer = "guard", sh = "zone", t = TIER_LETHAL, dt = "none", dmax = 0, cc = false, bkb = true,
					guarded = true, infest = true, self_host = true, precaution = true, exact_tti = false, t_hit = 0, label = "ls_infest_self",
					ability_name = "dark_carnival_life_stealer_automaton_infest"}
				z.x, z.y, z.z, z.r, z.src_ent, z.t0, z.t_exp, z.gen = mp.x, mp.y, mp.z or 0, 500, mate, t, t + 0.35, gen
				zones[id], active[id] = z, z
			end
		end
	end
	for id, z in pairs(zones) do
		if z.gen ~= gen then active[id], zones[id] = nil, nil end
	end
end

local function scan_casts_and_units(hero, t)
	if not (hero and Entity.IsEntity(hero)) then return end
	local ok_hp, hpos = pcall(Entity.GetAbsOrigin, hero)
	if not (ok_hp and hpos) then return end
	local scan_range = tostring(shared.boss_active_name or ""):find("morphling",1,true) and 3200 or 1850
	local ok_n, npcs = pcall(NPCs.InRadius, hpos, scan_range, hero_team or 2, Enum.TeamType.TEAM_ENEMY)
	if not (ok_n and type(npcs)=="table") then npcs={} end
	if #npcs > 0 then scanned_live = true end

	for i = 1, #npcs do
		local npc = npcs[i]
		if npc and Entity.IsEntity(npc) and Entity.IsAlive(npc) and not Entity.IsDormant(npc) then
			local idx = Entity.GetIndex(npc)
			if not moving_ents[idx] then
				local _, sp = match_moving_spec(npc)
				if sp then register_moving_ent(npc) end
			end
			local ok_p, np = pcall(Entity.GetAbsOrigin, npc)
			if ok_p and np then
				local cast_hit = false
				local un_s = safe_uname(npc)
				H.precaution(hero, npc, idx, np, un_s, hpos, t, npcs)
				local slots = slot_abilities(npc, t)
				for si = 1, #slots do
					local ok_a, ab = pcall(NPC.GetAbilityByIndex, npc, slots[si])
					if ok_a and ab and Entity.IsAbility(ab) then
						local ok_ph, in_ph = pcall(Ability.IsInAbilityPhase, ab)
						local ok_ch, in_ch = pcall(Ability.IsChannelling, ab)
						if (ok_ph and in_ph) or (ok_ch and in_ch) then
							local ok_an, anm = pcall(Ability.GetName, ab)
							if ok_an and anm == "dark_carnival_lich_automaton_impending_gaze" and not (H.gaze_until and t < H.gaze_until) then H.gaze_until = t + 6.3 end
							local kv = ok_an and cast_spec(anm, ab)
							if kv and register_cast_hazard(npc, idx, np, anm, kv, ok_ch and in_ch, t) then
								cast_hit = true
								break
							end
						end
					end
				end

				if not cast_hit and un_s=="npc_dota_dark_carnival_whoopie_clown" then
					local cid="cast:"..tostring(idx)
					if active[cid] and active[cid].whoopie then active[cid]=nil end
				end
				if un_s == "npc_dota_pie_catapult" then
					pie_catapult_seen_t = t
				elseif not cast_hit and un_s == "npc_dota_dark_carnival_undead_ogre_seal" then
					local flopping = false
					local recent_c = cast_seen[tostring(idx) .. ":dark_carnival_undead_ogre_seal_flop"]
					if recent_c and (t - recent_c) <= 2.4 and ((np.z or 0) > hero_z + 28 or (t - recent_c) <= 1.35) then
						flopping = true
					else
						local ok_ms, mods = pcall(NPC.GetModifiers, npc)
						if ok_ms and mods then
							for mi = 1, #mods do
								local ok_mn, mn = pcall(Modifier.GetName, mods[mi])
								if ok_mn and type(mn) == "string" and mn:lower():find("flop", 1, true) then
									flopping = true
									break
								end
							end
						end
					end
					if flopping then
						local fx, fy = ent_forward(npc)
						local id = "cast:" .. tostring(idx)
						active[id] = {
							id = id, layer = "cast", sh = "capsule",
							t = TIER_LETHAL, dt = "phys", bkb = false, cc = true,
							dmax = 1200,
							x = np.x, y = np.y, z = np.z or 0,
							ux = fx, uy = fy,
							dist = 560, w = 360, spd = 550,
							src_ent = npc,
							exact_tti = false,
							t0 = t, t_hit = t + 0.35, t_exp = t + 0.40,
							label = "ogre_seal_flop", ability_name="dark_carnival_undead_ogre_seal_flop", source_idx=idx,
						}
					end
				elseif un_s == "npc_dota_dark_carnival_morphling_mars_soldier" then

					local fx, fy = ent_forward(npc)
					local id = "mars:" .. tostring(idx)
					local prev = active[id]
					active[id] = {
						id = id, layer = "cast", sh = "capsule",
						t = TIER_LETHAL, dt = "magic", bkb = false, cc = true,
						dmax = 800,
						x = np.x, y = np.y, z = np.z or 0,
						ux = fx, uy = fy,
						dist = 2700, w = 130, spd = 1400,
						src_ent = npc,
						exact_tti = false,
						t0 = prev and prev.t0 or t, t_hit = (prev and prev.t0 or t) + 1.25, t_exp = t + 0.35,
						label = "mars_soldier_spear", ability_name="dark_carnival_morphling_automaton_mars_soldier_spear", source_idx=idx,
					}
				elseif un_s == "npc_dota_lich_automaton" then

					if NPC.HasModifier(npc, "modifier_lich_frost_shield") then
						local id = "aura:" .. tostring(idx)
						active[id] = {
							id = id, layer = "cast", sh = "zone",
							t = TIER_HEAVY, dt = "magic", bkb = false, cc = false,
							dmax = 275,
							x = np.x, y = np.y, z = np.z or 0,
							r = 415, src_ent = npc,
							exact_tti = false,
							t0 = t, t_hit = 0, t_exp = t + 0.35,
							label = "lich_frost_shield", ability_name="dark_carnival_lich_automaton_lich_frost_shield", source_idx=idx,
						}
					end
				elseif un_s == "npc_dota_creature_primal_beast" then

					if NPC.HasModifier(npc, "modifier_primal_beast_trample") or NPC.HasModifier(npc, "modifier_dark_carnival_primal_beast_trample") then
						local id = "aura:" .. tostring(idx)
						active[id] = {
							id = id, layer = "cast", sh = "zone",
							t = TIER_HEAVY, dt = "magic", bkb = false, cc = false,
							dmax = 510,
							x = np.x, y = np.y, z = np.z or 0,
							r = 340, src_ent = npc,
							exact_tti = false,
							t0 = t, t_hit = 0, t_exp = t + 0.35,
							label = "primal_trample", ability_name="dark_carnival_primal_beast_trample", source_idx=idx,
						}
					end
				end

				local boss_nm = shared.boss_active_name
				if boss_nm and boss_nm:find("life_stealer", 1, true) then
					local ok_im, imods = pcall(NPC.GetModifiers, npc)
					if ok_im and imods then
						for mi = 1, #imods do
							local m = imods[mi]
							local ok_mn, mn = pcall(Modifier.GetName, m)
							if ok_mn and type(mn) == "string" then
								local lmn = mn:lower()
								if lmn:find("infest", 1, true) and not lmn:find("cooldown", 1, true) then
									local ok_dt, die_t = pcall(Modifier.GetDieTime, m)
									local has_die = ok_dt and type(die_t) == "number" and die_t > t and die_t < t + 6.0
									local id = "infest:" .. tostring(idx)
									active[id] = {
										id = id, layer = "cast", sh = "circle",
										t = TIER_LETHAL, dt = "magic", bkb = true, cc = true,
										dmax = 750,
										x = np.x, y = np.y, z = np.z or 0,
										r = 465, src_ent = npc,
										exact_tti = has_die and (die_t - t) >= 0.85,
										t0 = t, t_hit = has_die and die_t or (t + 1.2), t_exp = t + 0.35,
										label = "ls_infest", ability_name="dark_carnival_life_stealer_automaton_infest",
									}
									break
								end
							end
						end
					end
				end
			end
		end
	end

	local boss_nm_a = shared.boss_active_name
	if boss_nm_a and boss_nm_a:find("life_stealer", 1, true) and shared.dc_precaution_ui and shared.dc_precaution_ui:Get() then H.infest_party(hero, t) end
	if boss_nm_a and boss_nm_a:find("life_stealer", 1, true) and Heroes and Heroes.InRadius then
		local ok_ah, ahs = pcall(Heroes.InRadius, hpos, 1600, hero_team or 2, Enum.TeamType.TEAM_FRIEND, true, true)
		if ok_ah and type(ahs) == "table" then
			for ai = 1, #ahs do
				local ah = ahs[ai]
				if ah and ah ~= hero and Entity.IsEntity(ah) and Entity.IsAlive(ah) and not Entity.IsDormant(ah) then
					local ok_im, imods = pcall(NPC.GetModifiers, ah)
					if ok_im and imods then
						for mi = 1, #imods do
							local m = imods[mi]
							local ok_mn, mn = pcall(Modifier.GetName, m)
							if ok_mn and type(mn) == "string" then
								local lmn = mn:lower()
								if lmn:find("infest", 1, true) and not lmn:find("cooldown", 1, true) then
									local ok_ap, ap = pcall(Entity.GetAbsOrigin, ah)
									if ok_ap and ap then
										local ok_dt, die_t = pcall(Modifier.GetDieTime, m)
										local has_die = ok_dt and type(die_t) == "number" and die_t > t and die_t < t + 6.0
										local id = "infest:" .. tostring(Entity.GetIndex(ah))
										active[id] = {
											id = id, layer = "cast", sh = "circle",
											t = TIER_LETHAL, dt = "magic", bkb = true, cc = true,
											dmax = 750,
											x = ap.x, y = ap.y, z = ap.z or 0,
											r = 465, src_ent = ah,
											exact_tti = has_die and (die_t - t) >= 0.85,
											t0 = t, t_hit = has_die and die_t or (t + 1.2), t_exp = t + 0.35,
											label = "ls_infest", ability_name="dark_carnival_life_stealer_automaton_infest_ally",
										}
									end
									break
								end
							end
						end
					end
				end
			end
		end
	end

	if NPC.GetModifiers then
		local ok_hm, hmods = pcall(NPC.GetModifiers, hero)
		if ok_hm and hmods then
			for mi = 1, #hmods do
				local m = hmods[mi]
				local ok_mn, mn = pcall(Modifier.GetName, m)
				if ok_mn and type(mn) == "string" then
					local lmn = mn:lower()
					local siphon = lmn:find("spirit_siphon",1,true) and not lmn:find("cooldown",1,true)
					if not siphon and Modifier.GetAbility and not lmn:find("cooldown",1,true)
						and (lmn:find("siphon",1,true) or lmn:find("death_prophet",1,true)) then
						local ok,ab=pcall(Modifier.GetAbility,m)
						if ok and ab then
							local named,name=pcall(Ability.GetName,ab)
							siphon=named and name=="dark_carnival_death_prophet_spirit_siphon"
						end
					end
					if siphon or (lmn:find("life_drain", 1, true) and not lmn:find("cooldown", 1, true)) then
						local caster = nil
						if Modifier.GetCaster then
							local ok_c, c = pcall(Modifier.GetCaster, m)
							if ok_c and c and Entity.IsEntity(c) then caster = c end
						end
						if not (caster and is_ally_npc(caster)) then
							local src = caster
							if siphon and safe_uname(src) ~= "npc_dota_dark_carnival_death_prophet" then
								src = nil
								if lmn:find("dark_carnival",1,true) and not caster then
									local best = 700^2
									for _,n in ipairs(npcs) do
										if safe_uname(n)=="npc_dota_dark_carnival_death_prophet" and Entity.IsAlive(n) and not is_ally_npc(n) then
											local np=Entity.GetAbsOrigin(n)
											local d2=(np.x-hpos.x)^2+(np.y-hpos.y)^2
											if d2<best then best,src=d2,n end
										end
									end
								end
							elseif not siphon and not (src and Entity.IsEntity(src) and Entity.IsAlive(src)) then
								for i = 1, #npcs do
									local un_n = safe_uname(npcs[i])
									if un_n == "npc_dota_pugna_automaton" then src = npcs[i]; break end
								end
							end
							if src and Entity.IsEntity(src) and Entity.IsAlive(src) then
								local ok_sp, sp = pcall(Entity.GetAbsOrigin, src)
								if ok_sp and sp then
									local s_idx = Entity.GetIndex(src)
									local is_ward = (safe_uname(src) == "npc_dota_pugna_nether_ward")
									local id = "drain:" .. tostring(s_idx)
									active[id] = {
										id = id, layer = "cast", sh = "zone",
										t = TIER_LETHAL, dt = "magic", bkb = false, cc = false,
										dmax = 1800,
										x = sp.x, y = sp.y, z = sp.z or 0,

										r = siphon and 650 or (is_ward and 1260 or 1460),
										src_ent = src, break_tether = true,
										exact_tti = false,
										t0 = t, t_hit = 0, t_exp = t + (siphon and 0.12 or 0.35),
										label = siphon and "spirit_siphon" or "pugna_life_drain",
										ability_name = siphon and "dark_carnival_death_prophet_spirit_siphon" or "dark_carnival_pugna_automaton_life_drain",
									}
								end
							end
						end
					end
				end
			end
		end
	end
	if t >= next_prune_t then
		next_prune_t = t + 1.5
		for ck, ts in pairs(cast_seen) do
			if t - ts > 8.0 then cast_seen[ck] = nil end
		end
	end
end

local function update_moving_units(t)
	for idx, m in pairs(moving_ents) do
		local ent = m.ent
		local id = "unit:" .. tostring(idx)
		if not (ent and Entity.IsEntity(ent) and Entity.IsAlive(ent) and not Entity.IsDormant(ent)) then
			moving_ents[idx] = nil
			active[id] = nil
		else
			local ok_p, p = pcall(Entity.GetAbsOrigin, ent)
			if ok_p and p then
				local dt = t - (m.pt or t)
				if dt >= 0.04 then
					local vx = (p.x - m.px) / dt
					local vy = (p.y - m.py) / dt
					if vx * vx + vy * vy < 3000 * 3000 then
						m.vx = m.vx * 0.35 + vx * 0.65
						m.vy = m.vy * 0.35 + vy * 0.65
					else
						m.vx, m.vy = 0, 0
					end
					m.px, m.py, m.pt = p.x, p.y, t
				end
				local sp = m.spec
				local spd2 = m.vx * m.vx + m.vy * m.vy
				local suppress = false
				if sp.ground_only then

					local z = p.z or 0
					if math.abs(z-hero_z) > 70 or spd2 < 100^2 then
						m.ground_since = nil
					elseif not m.ground_since or math.abs(z-m.ground_z) > 12 then
						m.ground_since, m.ground_z = t,z
					end
					suppress = not m.ground_since or t-m.ground_since < 0.22
				end

				if sp.move_min and spd2 < (sp.move_min * sp.move_min) then
					suppress = true
				end
				if suppress then
					active[id] = nil
				elseif sp.watch then

					local fx,fy,known=ent_forward(ent)
					active[id]={id=id,layer="unit",sh=known and "capsule" or "zone",
						static_beam=true,ux=fx,uy=fy,dist=sp.d,w=sp.r,r=sp.r,
						x=p.x,y=p.y,z=p.z,t=sp.t,dt=sp.dt,cc=sp.cc,dmax=sp.dmax,
						t0=t,t_hit=0,t_exp=t+0.12,source_idx=idx,label="aether_remnant",ability_name=sp.ability}
				else
					active[id] = {
						id = id, layer = "unit", sh = "moving_unit",
						t = sp.t, dt = sp.dt or "magic",
						bkb = sp.bkb == true, cc = sp.cc == true,
						dmax = sp.dmax or 1500,
						x = p.x, y = p.y, z = p.z or 0,
						vx = m.vx, vy = m.vy, lead = sp.lead or 0.4,
						r = sp.r or 180,
						src_ent = ent,
						t0 = t, t_hit = 0, t_exp = t + 0.5,
						label = short_label(m.name), bounce = sp.ground_only,
						ability_name = sp.ability, roshan = m.name == "npc_dota_cosmic_roshan",
					}
				end
			end
		end
	end
end

local next_sp_scan_t = 0
local function scan_spotlight_thinkers(hero, t)
	local has_dark = hero and NPC.HasModifier and NPC.HasModifier(hero, "modifier_dark_carnival_cogliacci_spotlight_darkness")
	if not has_dark and not in_cogliacci() then return end
	if t < next_sp_scan_t then return end
	next_sp_scan_t = t + 0.05
	local fight = __require("assets.dc_fight")
	local ok_all, all_npcs = pcall(fight.world)
	if not (ok_all and type(all_npcs) == "table") then return end
	local sp_rad = 305
	for i = 1, #all_npcs do
		local npc = all_npcs[i]
		if npc and Entity.IsEntity(npc) and not Entity.IsDormant(npc) then
			local un = safe_uname(npc)
			if un == "npc_dota_boss_cogliacci" and NPC.GetAbility then
				local ab = NPC.GetAbility(npc, "dark_carnival_cogliacci_spotlight")
				if ab and Entity.IsAbility(ab) and Ability.GetLevelSpecialValueFor then
					local ok_r, rv = pcall(Ability.GetLevelSpecialValueFor, ab, "radius")
					if ok_r and type(rv) == "number" and rv >= 150 and rv <= 600 then sp_rad = rv end
				end
			end
		end
	end
	for i = 1, #all_npcs do
		local npc = all_npcs[i]
		if npc and Entity.IsEntity(npc) and not Entity.IsDormant(npc) and safe_uname(npc) == "npc_dota_thinker" then
			local is_sp = NPC.HasModifier and NPC.HasModifier(npc, "modifier_dark_carnival_cogliacci_spotlight_thinker")
			if not is_sp and NPC.GetModifiers then
				local ok_ms, mods = pcall(NPC.GetModifiers, npc)
				if ok_ms and mods then
					for mi = 1, #mods do
						local ok_mn, mn = pcall(Modifier.GetName, mods[mi])
						if ok_mn and type(mn) == "string" then
							local lmn = mn:lower()
							if lmn:find("spotlight_thinker", 1, true) or lmn:find("safe_zone_thinker", 1, true) then
								is_sp = true; break
							end
						end
					end
				end
			end
			if is_sp then
				local ok_p, p = pcall(Entity.GetAbsOrigin, npc)
				if ok_p and p and (p.z or 0) > 15 then
					local sid = "sp_th:" .. tostring(Entity.GetIndex(npc))
					local cur = active[sid]
					if cur then
						light_motion(cur,p,t)
						cur.r = sp_rad
						cur.t_exp = t + 0.6
					else
						active[sid] = {
							id = sid, layer = "think", sh = "safe_zone",
							t = TIER_LETHAL, dt = "magic", bkb = false, cc = false, dmax = 2000,
							x = p.x, y = p.y, z = p.z or 0, vx = 0, vy = 0, vt = t, sample_x=p.x, sample_y=p.y,
							r = sp_rad, t0 = t, t_hit = 0, t_exp = t + 0.6,
							label = "SPOTLIGHT",
						}
					end
				end
			end
		end
	end
end

function H.tick(hero)
	if shared.hazard_off then return end
	if not (hero and Entity.IsEntity(hero)) then return end
	if GameRules and GameRules.IsPaused and GameRules.IsPaused() then return end
	hero_ref = hero
	if not hero_team then
		local ok_tm, tm = pcall(Entity.GetTeamNum, hero)
		if ok_tm then hero_team = tm end
	end
	local ok_hu, hu = pcall(NPC.GetProjectileCollisionSize or NPC.GetHullRadius, hero)
	if not (ok_hu and type(hu) == "number" and hu > 8 and hu <= 64) then
		ok_hu, hu = pcall(NPC.GetHullRadius, hero)
	end
	if ok_hu and type(hu) == "number" and hu > 8 then hero_hull = hu end
	local ok_hp, hp = pcall(Entity.GetAbsOrigin, hero)
	if ok_hp and hp then hero_x, hero_y, hero_z = hp.x, hp.y, hp.z or 0 end

	local t = gt_now()
	refresh_ally_heroes(t)

	if shared.in_airlock then
		recent_adaptive=nil
		if next(active) ~= nil then
			active = {}
			for i = 1, #active_list do active_list[i] = nil end
			for i = 1, #safe_zones do safe_zones[i] = nil end
		end
		return
	end

	sync_linear_projectiles(t)

	if #safe_zones == 0 or safe_zones[1].layer == "think" then
		scan_spotlight_thinkers(hero, t)
	end

	update_moving_units(t)

	for id, hz in pairs(active) do
		if hz.layer=="song" then
			if Entity.IsEntity(hz.src_ent) and Entity.IsAlive(hz.src_ent) and not Entity.IsDormant(hz.src_ent) then
				local p=Entity.GetAbsOrigin(hz.src_ent)
				if p then hz.x,hz.y,hz.z=p.x,p.y,p.z end
			else
				active[id]=nil
			end
		elseif hz.layer == "pt" and not hz.wheel and hz.src_ent then
			local ent_ok = Entity.IsEntity(hz.src_ent) and Entity.IsAlive(hz.src_ent) and (not Entity.IsDormant or not Entity.IsDormant(hz.src_ent))
			if ent_ok then
				local is_thinker = (safe_uname(hz.src_ent) == "npc_dota_thinker")
				if hz.sh == "safe_zone" or hz.sh == "cone" or (hz.sh == "zone" and (hz.follow_ent or is_thinker)) then
					local ok_p, p = pcall(Entity.GetAbsOrigin, hz.src_ent)
					if ok_p and p then hz.x, hz.y, hz.z = p.x, p.y, p.z end
					if hz.sh == "cone" then hz.fx, hz.fy = ent_forward(hz.src_ent) end
				end
			elseif hz.sh == "zone" and hz.src_is_thinker then
				active[id] = nil
			end
		end
	end

	if t >= next_scan_t then
		next_scan_t = t + 0.05
		scan_casts_and_units(hero, t)
	end

	rebuild_dense(t)
	H._bt = t
	H._bb = NPC.HasModifier(hero, "modifier_black_king_bar_immune") or NPC.HasModifier(hero, "modifier_magic_immune") or false
	H._bh = (Entity.GetHealth(hero) or 1) / math.max(1, Entity.GetMaxHealth(hero) or 1) >= 0.45
end

function H.finale_channel_unsafe(hero, t)
	if shared.in_airlock or not hero then return false end
	local ok, p = pcall(Entity.GetAbsOrigin, hero)
	if not (ok and p) then return false end
	for i = 1, #active_list do
		local h = active_list[i]
		if (h.finale_center or h.wheel or h.bounce) and h.x and h.y and (not h.t_exp or t < h.t_exp) then
			local dx, dy = p.x - h.x, p.y - h.y
			local lane = h.wheel and (h.sh == "capsule" and h or H.wheel_forecast(h, t))
			if lane and lane.ux and lane.uy and lane.spd then
				local wait = math.max(0, (lane.t0 or t) - t)
				local passed = math.max(0, t - (lane.t0 or t)) * lane.spd
				local ahead = dx * lane.ux + dy * lane.uy - passed
				local left = (lane.dist or math.huge) - passed
				if left >= 0 and ahead >= -130 and ahead <= left + 130 and ahead < lane.spd * (1.6 - wait)
					and math.abs(dx * lane.uy - dy * lane.ux) < 360 then return true end
			end
			if h.sh ~= "capsule" then
				local reach = h.finale_center and 1740 or (h.bounce and 780 or 950)
				if dx * dx + dy * dy < reach * reach then return true end
			end
		end
	end
	return false
end

function H.lich_channel_unsafe(hero, t)
	if shared.in_airlock or not hero then return false end
	if H.gaze_until and t < H.gaze_until then return true end
	local ok, p = pcall(Entity.GetAbsOrigin, hero)
	if not (ok and p) then return false end
	for i = 1, #active_list do
		local h = active_list[i]
		local an = h.ability_name
		if an and (not h.t_exp or t < h.t_exp) then
			if an == "dark_carnival_lich_automaton_impending_gaze" then return true end
			if an == "dark_carnival_lich_automaton_chain_frost_linear" and h.x and h.ux and h.uy then
				local dx, dy = p.x - h.x, p.y - h.y
				local ahead = dx * h.ux + dy * h.uy - (h.layer == "lin" and math.max(0, t - (h.t0 or t)) * (h.spd or 0) or 0)
				if ahead >= -120 and ahead <= math.min(2400, (h.dist or 3000) + 90)
					and math.abs(dx * h.uy - dy * h.ux) < (h.w or 75) + 285 then return true end
			end
		end
	end
	return false
end

H.cov = {seen = 0, late = 0, unseen = 0, by = {}}
H.series = {}

function H.repeated_hit(name, src, t)
	local step, dur
	if name == "dark_carnival_broodmother_kidnap" then step, dur = 0.50, 3
	elseif name == "dark_carnival_primal_beast_pulverize" then step, dur = 0.75, 4
	else return false end
	if not (src and Entity.IsEntity(src)) then return false end
	local idx = Entity.GetIndex(src)
	local s = H.series[idx]
	if s and s.name == name and t >= s.last and t - s.start <= dur + 0.12 and math.abs(t - s.last - step) <= 0.16 then
		s.last = t
		return true
	end
	H.series[idx] = {name = name, last = t, start = t}
	return false
end

function H.cov_add(name, kind)
	local c = H.cov
	c[kind] = c[kind] + 1
	local b = c.by[name]
	if not b then b = {seen = 0, late = 0, unseen = 0}; c.by[name] = b end
	b[kind] = b[kind] + 1
end

function H.coverage()
	local c = H.cov
	local det = c.seen + c.late
	local tot = det + c.unseen
	return det, c.unseen, tot > 0 and det * 100 / tot or nil, c.late
end

function H.on_entity_hurt(data)
	if not (hero_ref and data and data.target == hero_ref and data.ability and (data.damage or 0) >= 40) or shared.in_airlock then return end
	local ok, name = pcall(Ability.GetName, data.ability)
	if not (ok and type(name) == "string" and name ~= "") then return end
	local t = gt_now()
	local repeated = H.repeated_hit(name, data.source, t)
	local s = seen_hits[name]
	local lead = s and t - s.last <= 0.45 and t - s.first or nil
	local kv = KV_ABILITIES[name]
	local tracked = s ~= nil or (kv ~= nil and kv.sh ~= "buff" and kv.sh ~= "passive" and kv.sh ~= "summon" and not CAST_SKIP[name])
	if not repeated and (lead or tracked) then
		H.cov_add(name, not lead and "unseen" or (lead < 0.10 and "late" or "seen"))
	end
	local ring = shared.hazard_hits
	if not ring then ring = {}; shared.hazard_hits = ring end
	if #ring >= 24 then table.remove(ring, 1) end
	local dd = shared.dc_dodger_native_active and __require("assets.dc_dodger")
	ring[#ring + 1] = {time = t, spell = name, damage = data.damage, lead = lead,
		detection = not lead and "unseen" or (lead < 0.10 and "late" or "seen"),
		state = dd and dd.state or "inactive", reason = dd and dd.last_reason or nil,
		sent = dd and dd.issued_step or false}
end

function H.active_list() return active_list end
function H.safe_zones() return safe_zones end

function H.reset()
	H.gaze_until = nil
	carriers = setmetatable({}, {__mode = "k"})
	seen_hits = {}
	wheel_until = nil
	recent_adaptive=nil
	wheel_batch = nil
	linear_seq = 0
	ignored_linear = {}
	whip_start = nil
	landing_seq = 0
	pie_catapult_seen_t = -999
	scanned_live = false
	active = {}
	active_list = {}
	safe_zones = {}
	moving_ents = {}
	cast_seen = {}
	ally_heroes = {}
	next_scan_t, next_prune_t, next_ally_t, next_sp_scan_t = 0, 0, 0, 0
	hero_ref, hero_team, hero_hull = nil, nil, 24
	hero_x, hero_y, hero_z = 0, 0, 0
	last_gt = 0
	H._bt, H._bb, H._bh = nil, nil, nil
	H.cov = {seen = 0, late = 0, unseen = 0, by = {}}
	H.series = {}
	H.infest_zones, H.infest_gen = nil, nil
end

H.WHEEL_PAD = 34
H.WHEEL_LOOK = 1.60
H.WHEEL_GAP = 40

local function contact(rx,ry,vx,vy,radius,duration,growth)
	local c=rx*rx+ry*ry-radius*radius
	if c<=0 then return 0 end
	local a,b=vx*vx+vy*vy,rx*vx+ry*vy
	if growth then a,b=a-growth*growth,b-radius*growth end
	if b>=0 and a>=0 then return nil end
	local disc=b*b-a*c
	if disc<0 then return nil end
	local denom=math.sqrt(disc)-b
	if denom>0 and c/denom<=duration then return c/denom end
end

function H.line_radius(h,along)
	if not h.ew then return h.w or 120 end
	local length=math.max(1,h.range or h.dist)
	local fraction=math.max(0,math.min(1,(length-h.dist+along)/length))
	return h.w+(h.ew-h.w)*fraction
end

local function eval_one(hz, px, py, t_eval, hull, recipient)
	local hx, hy = hz.x, hz.y
	if not hx or not hy then return false, 99, 0 end
	local sh = hz.sh

	if sh == "circle" or sh == "zone" or sh == "wheel_proj" then
		local rad = (hz.r or 200) + hull + (hz.wheel and H.WHEEL_PAD or 0)
		local dx, dy = px - hx, py - hy
		local d2 = dx * dx + dy * dy
		if d2 >= rad * rad then return false, 99, 0 end
		local dist = math.sqrt(d2)
		local tti = (sh == "zone" or not hz.t_hit or hz.t_hit <= 0) and 0 or math.max(0, hz.t_hit - t_eval)
		return true, tti, rad - dist

	elseif sh == "capsule" then
		local ux, uy = hz.ux or 1, hz.uy or 0
		local spd = hz.spd or 1000
		local total_d = hz.dist or 1200
		local is_static = (hz.layer == "cast" and not hz.whoopie) or hz.static_beam == true
		local traveled = is_static and 0 or math.max(0, (t_eval - (hz.t0 or t_eval)) * spd)
		if traveled > total_d + 120 then return false, 99, 0 end
		local rem = math.max(0, total_d - traveled)
		local cx, cy = hx + ux * traveled, hy + uy * traveled
		local rx, ry = px - cx, py - cy
		local proj = rx * ux + ry * uy

		local half_w = H.line_radius(hz,traveled+proj) + hull + (hz.wheel and H.WHEEL_PAD or 18)
		local back_lag = (is_static or hz.wheel or hz.layer == "cast") and 0 or math.min(75, spd * 0.16)
		local trail_cut = half_w + back_lag
		if proj < -trail_cut or proj > rem + half_w then return false, 99, 0 end
		local perp = math.abs(rx * (-uy) + ry * ux)
		if hz.depth then
			local depth=hz.depth+hull+18
			if perp>=half_w or proj < -depth-back_lag or proj>rem+depth then return false,99,0 end
			local arrival=math.max(0,(proj-depth)/spd)
			if arrival>2.0 then return false,99,0 end
			return true,arrival,half_w-perp
		elseif hz.ew and not is_static then
			local radius=H.line_radius(hz,traveled)+hull+18
			local growth=(hz.ew-hz.w)*spd/(hz.range or total_d)
			local hit=contact(proj,perp,-spd,0,radius,math.max(0,rem/spd),growth)
			if hit then return true,hit,math.max(0,half_w-perp) end
			if proj>=0 then return false,99,0 end
		end
		if perp > half_w or (perp == half_w and not hz.wheel) then return false, 99, 0 end
		local tti
		if is_static then
			tti = (hz.t_hit and hz.t_hit > 0) and math.max(0, hz.t_hit - t_eval) or 0
		else
			local chord = math.sqrt(math.max(0, half_w * half_w - perp * perp))
			if proj < -(chord + back_lag) or proj > rem + chord then return false, 99, 0 end
			tti = math.max(0, (proj - chord) / math.max(1, spd))
			if hz.whoopie and hz.layer=="cast" then
				tti=tti+math.max(0,hz.launch-t_eval)

				if tti>1.35 then return false,99,0 end
			end
			if hz.wheel and tti > H.WHEEL_LOOK then return false, 99, 0 end
		end
		return true, tti, half_w - perp

	elseif sh == "cone" then
		local rad = (hz.r or 500) + hull
		local dx, dy = px - hx, py - hy
		local d2 = dx * dx + dy * dy
		if d2 >= rad * rad then return false, 99, 0 end
		local dist = math.sqrt(d2)
		local fx, fy = hz.fx or 1, hz.fy or 0
		local dot = (dist > 1) and ((dx * fx + dy * fy) / dist) or 1
		local half_ang = (hz.ang or 0.65) + math.atan(hull / math.max(60, dist))
		if dot < math.cos(half_ang) then return false, 99, 0 end
		local ang_cur = math.acos(math.max(-1, math.min(1, dot)))
		local d_ang = math.max(0, half_ang - ang_cur) * math.max(80, dist)
		local d_out = math.min(rad - dist, d_ang + 20)
		local tti = math.max(0, (hz.t_hit or t_eval) - t_eval)
		return true, tti, d_out

	elseif sh == "donut" then
		local dx, dy = px - hx, py - hy
		local dist = math.sqrt(dx * dx + dy * dy)
		local max_r = (hz.r or 1200) + hull
		if dist > max_r then return false, 99, 0 end
		local spd = hz.spd or 750
		local wait = math.max(0,(hz.t0 or t_eval)-t_eval)
		local r_mid = math.max(0, (t_eval - (hz.t0 or t_eval)) * spd)
		local half_b = (hz.band or 220) * 0.5 + hull
		local r_in, r_out = math.max(0, r_mid - half_b), math.min(max_r, r_mid + half_b)
		if dist >= r_in and dist <= r_out then
			return true, wait, math.min(dist - r_in, r_out - dist) + 20
		elseif dist > r_out then
			local tti = wait + (dist - r_out) / math.max(100, spd)
			if tti <= 0.85 then
				return true, tti, half_b
			end
		end
		return false, 99, 0

	elseif sh == "moving_unit" then
		local vx, vy = hz.vx or 0, hz.vy or 0
		local lead = hz.lead or 0.4
		local elapsed = math.max(0, t_eval - (hz.t0 or t_eval))
		hx, hy = hx + vx * elapsed, hy + vy * elapsed
		local ex, ey = hx + vx * lead, hy + vy * lead
		local sx, sy = ex - hx, ey - hy
		local sl2 = sx * sx + sy * sy
		local frac = 0
		if sl2 > 4 then
			frac = ((px - hx) * sx + (py - hy) * sy) / sl2
			if frac < 0 then frac = 0 elseif frac > 1 then frac = 1 end
		end
		local cx, cy = hx + sx * frac, hy + sy * frac
		local dx, dy = px - cx, py - cy
		local rad = (hz.r or 180) + hull
		local d2 = dx * dx + dy * dy
		if d2 >= rad * rad then return false, 99, 0 end

		local speed2 = vx*vx+vy*vy
		local ax, ay = px-hx, py-hy
		local tti = 0
		if speed2 > 1 and ax*ax+ay*ay > rad*rad then
			local along = ax*vx+ay*vy
			local disc = along*along-speed2*(ax*ax+ay*ay-rad*rad)
			tti = math.max(0,(along-math.sqrt(math.max(0,disc)))/speed2)
		end
		return true, tti, rad - math.sqrt(d2)

	elseif sh == "tracking" then
		if hz.target_ent and hz.target_ent == (recipient or hero_ref) and hz.impact then
			local tti = hz.impact - t_eval
			if tti >= 0 and tti <= 1.2 then
				return true, tti, 0
			end
		end
		return false, 99, 0
	end
	return false, 99, 0
end

function H.query(px, py, t_eval, filter_fn, extra_pad, recipient, radius, samples, replay)
	local t = t_eval or gt_now()
	local hull = (radius or hero_hull or 24) + (extra_pad or 0)
	local danger, max_tier, min_tti, max_dout = 0, 0, 99, 0
	local primary, has_cc, count, wheel_count = nil, false, 0, 0
	local tracking_soon, live_area = nil,nil
	local all_exact_tti = true
	local prec_only = true

	for i = 1, #active_list do
		local hz = active_list[i]
		local hit, tti, d_out
		if replay and samples then
			tti, d_out = samples[2 * i - 1], samples[2 * i]
			hit = tti ~= false
		else
			hit, tti, d_out = eval_one(hz, px, py, t, hull, recipient)
			if samples then samples[2 * i - 1], samples[2 * i] = hit and tti or false, d_out end
		end
		if hit then

			if hz.pie_size and hz.eta then tti=math.max(0,hz.eta-t) end
			if (not filter_fn) or filter_fn(hz, tti) then
				count = count + 1
				if not hz.precaution then prec_only = false end

				if (hz.acid_pool or hz.roshan or hz.label=="gaoler_shock")
					and (not live_area or (hz.r or 0) > (live_area.r or 0)) then live_area=hz end
				if hz.wheel and hz.sh == "capsule" then wheel_count = wheel_count+1 end
				if not (hz.exact_tti == true and tti > 0) then
					all_exact_tti = false
				end
				local w = hz.t == TIER_LETHAL and 3.0 or (hz.t == TIER_HEAVY and 1.8 or 0.9)
				if hz.cc then has_cc = true; w = math.max(w, 2.2) end
				if w > danger then danger = w end
				if hz.t > max_tier then max_tier = hz.t end
				if tti < min_tti or (tti == min_tti and (not primary or hz.t > primary.t)) then
					min_tti = tti
					primary = hz
				end
				if d_out > max_dout then max_dout = d_out end
				if hz.sh == "tracking" and (not tracking_soon or tti < tracking_soon.tti) then
					tracking_soon = {hz = hz, tti = tti}
				end
			end
		end
	end

	local outside_safe, best_sz = false, nil
	if #safe_zones > 0 then
		local inside_any = false
		local best_d2 = math.huge
		for i = 1, #safe_zones do
			local sz = safe_zones[i]
			if sz.x and sz.y then
				local dx, dy = px - sz.x, py - sz.y
				local d2 = dx * dx + dy * dy
				local lim = math.max(80, (sz.r or 305) - 35)
				if d2 <= lim * lim then inside_any = true end
				if d2 < best_d2 then best_d2 = d2; best_sz = sz end
			end
		end
		if not inside_any and best_sz then
			outside_safe = true
			all_exact_tti = false
			if danger < 3.0 then danger = 3.0 end
			if max_tier < TIER_LETHAL then max_tier = TIER_LETHAL end
			if not primary then primary = best_sz end
		end
	end

	return {
		danger = danger,
		max_tier = max_tier,
		min_tti = min_tti,
		all_exact_tti = (count > 0) and all_exact_tti or false,
		max_dout = max_dout,
		primary = primary,
		count = count, wheel_count = wheel_count,
		has_cc = has_cc, live_area = live_area,
		outside_safe = outside_safe,
		precaution_only = count > 0 and prec_only and not outside_safe,
		safe_zone = best_sz,
		tracking_soon = tracking_soon,
	}
end

local function clip_axis(p,v,r,lo,hi)
	if math.abs(v)<0.0001 then
		if math.abs(p)<=r then return lo,hi end
		return
	end
	local a,b=(-r-p)/v,(r-p)/v
	lo,hi=math.max(lo,math.min(a,b)),math.min(hi,math.max(a,b))
	if lo<=hi then return lo,hi end
end

local function phase_contact(h,x,y,vx,vy,radius,duration,growth)
	if not h.depth then return contact(x,y,vx,vy,radius,duration,growth) end
	local ux,uy=h.ux,h.uy
	local a,b=clip_axis(x*ux+y*uy,vx*ux+vy*uy,radius-h.w+h.depth,0,duration)
	if a then return clip_axis(y*ux-x*uy,vy*ux-vx*uy,radius,a,b) end
end

local function moving_contact_at(h, x, y, dx, dy, vx, vy, age, radius, life, turn, walk, settle)
	if life <= 0 then return nil end
	local rx, ry = x - h.x - vx*age, y - h.y - vy*age
	local growth
	if h.ew then
		growth=(h.ew-h.w)*h.spd/(h.range or h.dist)
		radius=radius-h.w+H.line_radius(h,h.spd*age)
	end
	local hit = phase_contact(h,rx,ry,-vx,-vy,radius,math.min(turn,life),growth)
	if hit then return hit end
	if life <= turn then return nil end
	rx, ry = rx - vx*turn, ry - vy*turn
	if walk > 0 then
		hit = phase_contact(h,rx,ry,dx/walk-vx,dy/walk-vy,radius+(growth or 0)*turn,math.min(walk,life-turn),growth)
		if hit then return turn + hit end
	end
	local arrive = turn + walk
	if life <= arrive then return nil end
	hit = phase_contact(h,rx+dx-vx*walk,ry+dy-vy*walk,-vx,-vy,radius+(growth or 0)*arrive,math.min(settle,life-arrive),growth)
	if hit then return arrive + hit end
	return nil
end

local function moving_contact(h, x, y, dx, dy, t, turn, walk, hull, lag)
	local linear = h.sh == "capsule"
	local speed = h.spd or 1000
	local vx = linear and (h.ux or 1)*speed or h.vx or 0
	local vy = linear and (h.uy or 0)*speed or h.vy or 0
	local age = math.max(0, t - (h.t0 or t))
	local radius = hull + (linear and ((h.w or 120) + 18) or (h.r or 180))
	local total_t = linear and ((h.dist or 1200) / math.max(1, speed)) or nil
	local life = linear and (total_t - age) or math.max(0.5, h.lead or 0)
	local settle = (linear and lag and lag > 0) and ((speed <= 500) and 1.35 or 0.90) or 0.50

	if h.bounce and not linear then
		life,settle = math.max(life,turn+walk+1.15),1.15
	end
	if h.pugna_ray and lag then settle = 2.8 end
	if h.depth then settle=2.0 end

	if h.whoopie and h.layer=="cast" and t<h.launch then
		local delay=h.launch-t
		local walked=math.min(walk,math.max(0,delay-turn))
		local f=walk>0 and walked/walk or 0
		local rest=settle-math.max(0,delay-turn-walk)
		if rest<0 then return nil end
		local hit=moving_contact_at(h,x+dx*f,y+dy*f,dx*(1-f),dy*(1-f),vx,vy,0,radius,life,
			math.max(0,turn-delay),walk-walked,rest)
		if hit then return delay+hit end
		return nil
	end
	local hit = moving_contact_at(h, x, y, dx, dy, vx, vy, age, radius, life, turn, walk, settle)
	if (h.pugna_ray or h.depth or h.ew) and lag and lag > 0 then
		local late = moving_contact_at(h,x,y,dx,dy,vx,vy,age,radius,life,turn+lag,walk,settle)
		if late and (not hit or late<hit) then hit = late end
	end
	if linear and not h.wheel and lag and lag > 0 then
		local lag_s = math.min(0.20, lag)

		if h.pugna_ray then lag_s = math.max(lag_s,0.16) end
		local age_back = math.max(h.pugna_ray and h.launch and h.launch-h.t0 or 0, age - lag_s)
		if age_back < age - 0.001 then
			local hit_back = moving_contact_at(h, x, y, dx, dy, vx, vy, age_back, radius, total_t - age_back, turn, walk, settle)
			if hit_back and (not hit or hit_back < hit) then hit = hit_back end
		end
	end
	return hit
end

local function wheel_phase(x,y,vx,vy,r,dt)
	local a = vx*vx+vy*vy
	local u = a > 0 and math.min(dt,math.max(0,-(x*vx+y*vy)/a)) or 0
	local px,py = x+vx*u,y+vy*u
	local d2 = px*px+py*py
	if d2 <= r*r then return d2,contact(x,y,vx,vy,r,dt) end
	return d2,nil
end

local function wheel_path(x,y,vx,vy,dx,dy,r,life,turn,walk,finish)
	local best,hit = x*x+y*y,nil
	if turn > 0 then best,hit = wheel_phase(x,y,-vx,-vy,r,math.min(turn,life)) end
	if life <= turn then return best,hit end
	x,y = x-vx*turn,y-vy*turn
	if walk > 0 then
		local d2,dt = wheel_phase(x,y,dx/walk-vx,dy/walk-vy,r,math.min(walk,life-turn))
		best = math.min(best,d2)
		if dt and not hit then hit = turn+dt end
	end
	local arrive = turn+walk
	if life > arrive then
		local d2,dt = wheel_phase(x+dx-vx*walk,y+dy-vy*walk,-vx,-vy,r,math.min(life,finish)-arrive)
		best = math.min(best,d2)
		if dt and not hit then hit = arrive+dt end
	end
	return best,hit
end

function H.pugna_step_gap(x,y,dx,dy,t,turn,walk,hull,lag)
	local best=1000
	for _,h in ipairs(active_list) do
		if h.pugna_ray then
			local r=h.w+hull+18
			local rx,ry=x-h.x,y-h.y
			local side=rx*h.uy-ry*h.ux
			local last=side+dx*h.uy-dy*h.ux
			local reach=r+35
			if math.min(side,last)<reach and math.max(side,last)>-reach then
				for i=1,3 do
					local age=t-h.t0
					if i==3 then age=math.max(h.launch-h.t0,age-0.16) end
					local life=math.min(0.9,h.dist/h.spd-age)
					if life>0 then
						local d2=wheel_path(x-h.x-h.vx*age,y-h.y-h.vy*age,h.vx,h.vy,dx,dy,r,
							life,turn+(i==2 and lag or 0),walk,life)
						best=math.min(best,math.sqrt(d2)-r)
					end
				end
			end
		end
	end
	return best
end

local function wheel_contact(h,x,y,dx,dy,t,turn,walk,hull,lag,look)
	local age = math.max(0,t-h.t0)
	local life = h.dist/h.spd-age
	if life <= 0 then return end
	local rx,ry = x-h.x-h.vx*age,y-h.y-h.vy*age
	local r = h.w+hull+H.WHEEL_PAD
	local reach = r+H.WHEEL_GAP

	local side = ry*h.ux-rx*h.uy
	local last = side+dy*h.ux-dx*h.uy
	if (side > reach and last > reach) or (side < -reach and last < -reach) then return end
	local finish = math.max(look or H.WHEEL_LOOK,turn+lag+walk+0.55)
	local front = rx*h.ux+ry*h.uy
	local back = front+dx*h.ux+dy*h.uy
	if math.max(front,back) < -reach or math.min(front,back) > h.spd*math.min(life,finish)+reach then return end
	local d2,hit = wheel_path(rx,ry,h.vx,h.vy,dx,dy,r,life,turn,walk,finish)

	if lag > 0 and walk > 0 and d2 <= (reach+lag*math.sqrt(dx*dx+dy*dy)/walk)^2 then
		for i=1,2 do
			local late,dt = wheel_path(rx,ry,h.vx,h.vy,dx,dy,r,life,turn+lag*i/2,walk,finish)
			d2 = math.min(d2,late)
			if dt and (not hit or dt < hit) then hit = dt end
		end
	end
	if d2 < reach*reach then return hit,math.sqrt(d2)-r end
end

function H.forecast_crossing(h,x,y,dx,dy,t,turn,walk,hull,lag,settle)
	local wait = h.t0-t
	if walk <= 0 and settle then walk,dx,dy = 0.001,0,0 end
	if walk <= 0 or wait >= turn+walk+lag+(settle or 0) then return false end
	for i=0,2 do
		local start = turn+lag*i/2
		local f = math.max(0,(wait-start)/walk)
		if f < 1 and wheel_contact(h,x+dx*f,y+dy*f,dx*(1-f),dy*(1-f),h.t0,
			math.max(0,start-wait),walk*(1-f),hull,0,0) then return true end
		if f>=1 and settle and wait<start+walk+settle and
			wheel_contact(h,x+dx,y+dy,0,0,h.t0,0,0,hull,0,start+walk+settle-wait) then return true end
	end
	return false
end

local function area_contact(h,x,y,dx,dy,t,turn,walk,hull,lag)
	local rx,ry = x-h.x,y-h.y
	local radius = (h.r or 200)+hull+(h.wheel and H.WHEEL_PAD or 0)
	local a,b,c = dx*dx+dy*dy,rx*dx+ry*dy,rx*rx+ry*ry-radius*radius
	local enter,leave = 0,1
	if a < 0.001 then
		if c >= 0 then return end
	else
		local disc = b*b-a*c
		if disc <= 0 then return end
		local root = math.sqrt(disc)
		enter,leave = math.max(0,(-b-root)/a),math.min(1,(-b+root)/a)
		if enter >= leave then return end
	end

	if h.guarded and c >= 0 and (not h.t_exp or t < h.t_exp) then
		return turn+walk*enter, leave == 1
	end
	local start = c < 0 and 0 or turn+walk*enter
	local finish = turn+walk*leave
	local delay = (h.sh == "zone" or h.landing) and 0 or math.max(0,(h.t_hit or 0)-t)

	local expires = not h.roshan and h.layer ~= "cast" and h.t_exp and h.t_exp-t or math.huge

	if h.landing and t < h.t_exp then expires = math.huge end
	if h.nether_pre then

		if start>=expires then return end
		if leave==1 then return math.max(start,delay),true end
		local spare=delay-finish-lag-0.03
		if spare>=0 then return nil,false,nil,spare end
		if c<0 and delay==0 then return nil,false,math.min(finish,expires) end
		return math.min(finish,math.max(start,delay)),false
	end
	if c < 0 and delay == 0 and (leave < 1 or expires <= finish) then
		return nil,false,math.min(finish,expires)
	end
	local hit = math.max(start,delay)
	if hit >= expires then return end

	if leave == 1 then return hit,true end
	if hit < finish then return hit,false end
end

local function in_light(x,y,dt)
	local t_lead = dt or 0
	for i=1,#safe_zones do
		local z = safe_zones[i]
		local zx = z.x + (z.vx or 0) * t_lead
		local zy = z.y + (z.vy or 0) * t_lead
		if (x-zx)^2 + (y-zy)^2 <= math.max(80,(z.r or 305)-42)^2 then return true end
	end
	return false
end

function H.eval_segment(x0, y0, x1, y1, t0, ms, filter_fn, turn, wheels)
	turn = turn or 0
	local dx, dy = x1-x0, y1-y0
	local dist = math.sqrt(dx*dx+dy*dy)
	local walk = dist / math.max(1, ms or 350)
	local arrive = turn + walk
	local lag = wheels and wheels.lag or 0
	local steps = math.max(2, math.min(32, math.ceil(dist/40)))
	local hull = hero_hull or 24
	local seg = {max_danger=0, end_danger=0, end_tti=99, imminent_mid=false,
		max_tier=0, min_tti=99, outside_safe=false, exposure=0}
	if #safe_zones > 0 then

		local entered = in_light(x0,y0,0)
		for k=1,steps do
			local frac = k/steps
			local dt_s = math.min(0.65, turn + walk*frac)
			local inside = in_light(x0+dx*frac,y0+dy*frac,dt_s)
			if entered and not inside then seg.imminent_mid,seg.other_hit = true,true end
			entered = inside
		end
		seg.outside_safe = not entered
	end
	for i=1,#active_list do
		local h = active_list[i]
		if h.x and h.y and h.sh ~= "tracking" then
			local impact, at_end, exposure, gap
			if h.wheel and h.sh == "capsule" then
				impact,gap = wheel_contact(h,x0,y0,dx,dy,t0,turn,walk,hull,lag,wheels and wheels.look)
				at_end = impact and impact >= arrive
			elseif h.sh == "zone" or h.sh == "circle" or h.sh == "wheel_proj"
				or (h.sh == "moving_unit" and (h.lead == 0 or ((h.vx or 0)^2+(h.vy or 0)^2 < 1))) then
				local spare
				impact,at_end,exposure,spare = area_contact(h,x0,y0,dx,dy,t0,turn,walk,hull,lag)
				if spare and (not filter_fn or filter_fn(h,h.t_hit-t0)) then
					seg.blast_slack=math.min(seg.blast_slack or math.huge,spare)
				end
			elseif h.sh == "moving_unit" or (h.sh == "capsule" and (h.layer ~= "cast" or h.whoopie) and not h.static_beam) then
				impact = moving_contact(h,x0,y0,dx,dy,t0,turn,walk,hull,lag)
				at_end = impact and impact >= arrive
				if h.roshan then

					local disk,stop,leaving=area_contact(h,x0,y0,dx,dy,t0,turn,walk,hull,lag)
					local lead=math.min(arrive,h.lead or 0)
					local ex,ey=x1-h.x-(h.vx or 0)*lead,y1-h.y-(h.vy or 0)*lead
					if ex*ex+ey*ey<=((h.r or 180)+hull)^2 then

						impact,at_end=impact or disk or arrive,true
					elseif leaving then

						impact,at_end,exposure=nil,false,leaving
					elseif disk then
						impact,at_end=math.min(impact or disk,disk),at_end or stop
					end
				end
			else
				local delay = math.max(0,(h.t_hit or 0)-t0)
				local initial = eval_one(h,x0,y0,t0,hull) and delay == 0
				local escaping = initial

				if delay > 0 and delay <= arrive then
					local f = math.max(0,math.min(1,(delay-turn)/math.max(0.001,walk)))
					if eval_one(h,x0+dx*f,y0+dy*f,t0+delay,hull) then impact = delay end
				end
				for k=1,steps do
					local dt = turn + walk*k/steps
					local hit, tti = eval_one(h,x0+dx*k/steps,y0+dy*k/steps,t0+dt,hull)
					if not hit then
						escaping = false
					elseif tti <= 0.001 then
						if escaping then
							exposure = dt
						elseif not impact or dt < impact then
							impact = dt
						end
					end
					if k == steps and hit and (h.sh ~= "donut" or tti <= 0.50) then
						at_end = true
						impact = impact or (dt+tti)
					end
				end
				if h.sh == "donut" then
					for j=1,2 do
						local dt = arrive + j*0.25
						local hit, tti = eval_one(h,x1,y1,t0+dt,hull)
						if hit and tti == 0 then at_end = true; impact = impact or dt end
					end
				end
			end
			if at_end and impact and filter_fn and impact < arrive and not filter_fn(h,impact) then

				impact = arrive
			end
			if exposure and (not filter_fn or filter_fn(h,exposure)) then

				if h.pie_size and h.eta and h.eta>=t0 then
					local slack=h.eta-t0-exposure-lag-0.08
					seg.pie_slack=math.min(seg.pie_slack or math.huge,slack)
				end
				seg.exposure = math.max(seg.exposure,exposure)
			end
			local relevant = (impact or gap) and (not filter_fn or filter_fn(h,impact or arrive))
			if gap and relevant then
				seg.wheel_gap = math.min(seg.wheel_gap or H.WHEEL_GAP,gap)
				if impact and wheels and wheels.safe_only then

					seg.imminent_mid = true
					return seg
				end
			end
			if impact and relevant then
				if h.roshan or h.acid_pool or h.label=="gaoler_shock" then seg.live_area=true end
				if h.landing then seg.landing = true end
				if h.nether_pre then seg.blast_hit = true end
				if h.bounce then seg.bounce = true end
				if h.guarded then seg.guarded = true end
				if h.wheel then seg.wheel_hits = (seg.wheel_hits or 0)+1 end
				if not gap then seg.other_hit = true end
				local w = h.t == TIER_LETHAL and 3 or (h.t == TIER_HEAVY and 1.8 or 0.9)
				if h.cc then w = math.max(w,2.2) end
				seg.max_danger = math.max(seg.max_danger,w)
				seg.max_tier = math.max(seg.max_tier,h.t)
				if impact < seg.min_tti then
					seg.min_tti,seg.first_hit = impact,h
				end
				if impact < arrive then seg.imminent_mid = true end
				if at_end then
					seg.end_danger = math.max(seg.end_danger,w)
					seg.end_tti = math.min(seg.end_tti,math.max(0,impact-arrive))
				end
			end
		end
	end
	return seg
end

local function danger_at_scalar(x, y, no_zone)
	if shared.hazard_off or shared.in_airlock or (#active_list == 0 and #safe_zones == 0) then return 0 end
	local t = H._bt or gt_now()
	local hull = hero_hull or 24
	local bkb_on = H._bb == true
	local hp_ok = H._bh ~= false
	local best = 0
	local chip_hits = 0
	for i = 1, #active_list do
		local hz = active_list[i]
		local is_chip = hz.t <= TIER_CHIP and not hz.cc and not hz.pie_size
		if hz.sh ~= "tracking" and not (bkb_on and hz.dt == "magic" and not hz.bkb) then
			local hit, tti = eval_one(hz, x, y, t, hull)
			local max_tti = (hz.sh == "capsule" and hz.layer == "lin" and not hz.wheel) and 0.72 or 1.15
			if hit and tti <= max_tti then
				if is_chip and hp_ok then

					chip_hits = chip_hits + 1
					if chip_hits >= 2 then
						best = math.max(best, hz.barrage and 1.8 or 1.1)
					end
				else
					local w = hz.t == TIER_LETHAL and 3.0 or (hz.t == TIER_HEAVY and 1.8 or 0.75)
					if hz.cc then w = math.max(w, 2.0) end
					if w > best then best = w end
					if best >= 3.0 then return best end
				end
			end
		end
	end
	if #safe_zones > 0 and not no_zone then
		local inside = false
		for i = 1, #safe_zones do
			local sz = safe_zones[i]
			if sz.x and sz.y then
				local dx, dy = x - sz.x, y - sz.y
				local lim = math.max(80, (sz.r or 305) - 35)
				if dx * dx + dy * dy <= lim * lim then inside = true; break end
			end
		end
		if not inside then best = math.max(best, 3.0) end
	end
	return best
end

local function danger_at_safe(x, y, no_zone)
	local ok, v = pcall(danger_at_scalar, x, y, no_zone)
	if ok and type(v) == "number" then return v end
	return 0
end

function H.enable_bus(on)
	if on then
		shared.danger_at = danger_at_safe
	elseif shared.danger_at == danger_at_safe then
		shared.danger_at = nil
	end
end

return H
end
