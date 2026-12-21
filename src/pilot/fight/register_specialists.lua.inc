hb.DISPATCH.shredder = hb.timber
hb.DISPATCH.muerta   = hb.muerta
hb.DISPATCH.hoodwink = hb.hoodwink
hb.DISPATCH.snapfire = hb.snapfire
hb.DISPATCH.techies  = hb.techies
do
	local owned = {
		ursa = {"ursa_earthshock", "ursa_earthshock_dc"},
		axe = {"axe_counter_helix", "axe_counter_helix_dc"},
		gyrocopter = {"gyrocopter_flak_cannon", "gyrocopter_flak_cannon_dc", "gyrocopter_call_down", "gyrocopter_call_down_dc", "gyrocopter_homing_missile", "gyrocopter_homing_missile_dc", "gyrocopter_rocket_barrage", "gyrocopter_rocket_barrage_dc"},
		kunkka = {"kunkka_torrent", "kunkka_torrent_dc", "kunkka_ghostship", "kunkka_ghostship_dc", "kunkka_tidal_wave", "kunkka_tidal_wave_dc", "kunkka_tidebringer", "kunkka_tidebringer_dc", "kunkka_torrent_storm", "kunkka_torrent_storm_dc", "kunkka_x_marks_the_spot", "kunkka_x_marks_the_spot_dc", "kunkka_return"},
		techies = {"techies_land_mines", "techies_land_mines_dc", "techies_sticky_bomb", "techies_sticky_bomb_dc", "techies_reactive_tazer", "techies_reactive_tazer_dc", "techies_reactive_tazer_stop", "techies_reactive_tazer_stop_dc", "techies_suicide", "techies_suicide_dc", "techies_suicide_launch", "techies_suicide_launch_dc", "techies_mutually_assured_destruction", "techies_mutually_assured_destruction_dc", "techies_focused_detonate", "techies_focused_detonate_dc", "techies_minefield_sign", "techies_minefield_sign_dc"},
		spirit_breaker = {"spirit_breaker_charge_of_darkness", "spirit_breaker_charge_of_darkness_dc", "spirit_breaker_nether_strike", "spirit_breaker_nether_strike_dc", "spirit_breaker_bulldoze", "spirit_breaker_bulldoze_dc", "spirit_breaker_planar_pocket", "spirit_breaker_planar_pocket_dc"},
		void_spirit = {"void_spirit_aether_remnant", "void_spirit_aether_remnant_dc", "void_spirit_resonant_pulse", "void_spirit_resonant_pulse_dc", "void_spirit_dissimilate", "void_spirit_dissimilate_dc", "void_spirit_astral_step", "void_spirit_astral_step_dc"},
		dawnbreaker = {"dawnbreaker_celestial_hammer", "dawnbreaker_celestial_hammer_dc", "dawnbreaker_fire_wreath", "dawnbreaker_fire_wreath_dc", "dawnbreaker_luminosity", "dawnbreaker_luminosity_dc", "dawnbreaker_solar_guardian", "dawnbreaker_solar_guardian_dc"},
		legion_commander = {"legion_commander_press_the_attack", "legion_commander_press_the_attack_dc", "legion_commander_overwhelming_odds", "legion_commander_overwhelming_odds_dc", "legion_commander_gladiators_unite", "legion_commander_gladiators_unite_dc"},
		mars = {"mars_gods_rebuke", "mars_gods_rebuke_dc"},
		crystal_maiden = {"crystal_maiden_freezing_field", "crystal_maiden_freezing_field_dc", "crystal_maiden_brilliance_aura_dc"},
		sniper = {"sniper_assassinate", "sniper_assassinate_dc", "sniper_shrapnel", "sniper_shrapnel_dc"},
		shredder = {"shredder_whirling_death", "shredder_whirling_death_dc", "shredder_chakram", "shredder_chakram_2", "shredder_twisted_chakram", "shredder_flamethrower", "shredder_flamethrower_dc"},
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


