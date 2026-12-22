__loaders["assets.dc_dodger"] = function()

local D = {}
local shared = __require("assets.dc_shared")
local HAZ = __require("assets.dc_hazard")
local NAV = __require("assets.dc_nav")

local TIER_CHIP, TIER_HEAVY, TIER_LETHAL = HAZ.TIER_CHIP, HAZ.TIER_HEAVY, HAZ.TIER_LETHAL

local cfg = {
	show_preview = true,
}
D.cfg = cfg

D.state = "idle"
D.active = false
D.pending = nil
D.last_reason = ""
D.last_preview = nil
D.commit = nil

local def_cache = setmetatable({}, {__mode = "k"})

local function mod_rem(hero, names, gt)
	local best = 0
	for i = 1, #names do
		if NPC.HasModifier(hero, names[i]) then

			local ok_ms, mods = pcall(NPC.GetModifiers, hero)
			if ok_ms and mods then
				for j = 1, #mods do
					local ok_n, mn = pcall(Modifier.GetName, mods[j])
					if ok_n and mn == names[i] then
						local ok_dt, dt = pcall(Modifier.GetDieTime, mods[j])
						if ok_dt and type(dt) == "number" then
							local rem = dt - gt
							if rem > best then best = rem end
						end
					end
				end
			end
		end
	end
	return best
end

local BKB_MODS = {
	"modifier_black_king_bar_immune", "modifier_magic_immune",
	"modifier_life_stealer_rage", "modifier_juggernaut_blade_fury",
	"modifier_omniknight_martyr", "modifier_dawnbreaker_fire_wreath_magic_immunity_tooltip",
}
local ETHEREAL_MODS = {
	"modifier_ghost_state", "modifier_item_ethereal_blade_ethereal",
	"modifier_muerta_pierce_the_veil_buff", "modifier_muerta_pierce_the_veil",
}
local UNKILLABLE_MODS = {
	"modifier_dazzle_shallow_grave", "modifier_dazzle_shallow_grave_dc",
	"modifier_troll_warlord_battle_trance", "modifier_troll_warlord_battle_trance_dc",
}
local SUSTAIN_MODS = {
	"modifier_item_satanic_unholy", "modifier_item_bloodstone_active",
	"modifier_item_crimson_guard_extra", "modifier_item_pipe_barrier",
}

local function gt_now()
	if GameRules and GameRules.GetGameTime then
		local ok, t = pcall(GameRules.GetGameTime)
		if ok and type(t) == "number" and t > 0 then return t end
	end
	return HAZ.gt_now()
end

local function bex_barrier_end(hero, gt)
	if not hero or not Entity.IsEntity(hero) or not NPC.GetUnitName or not NPC.GetModifiers or not Modifier then return end
	local name = NPC.GetUnitName(hero)
	if name ~= "npc_dota_hero_bex" and name ~= "npc_dota_hero_bex_dc" then return end
	local ok, mods = pcall(NPC.GetModifiers, hero)
	if not ok or type(mods) ~= "table" then return end
	local latest
	for _, mod in ipairs(mods) do
		if mod then
			local named, key = pcall(Modifier.GetName, mod)
			if named and type(key) == "string" and key:find("bex_howling_mass", 1, true) then
				local timed, until_t = pcall(Modifier.GetDieTime, mod)
				if timed and type(until_t) == "number" and until_t >= gt and until_t <= gt + 40
					and (not latest or until_t > latest) then latest = until_t end
			end
		end
	end
	return latest
end

local function all_barrier(def, dt)
	if def.bar_end and def.gt + dt + 0.24 >= def.bar_end then return 0 end
	return def.bar_all or 0
end

function D.motion(hero, t)
	local actual = math.max(1, (NPC.GetMoveSpeed and NPC.GetMoveSpeed(hero)) or 350)
	local m = D.motion_sample
	if not m or hero ~= m.hero or t < m.t or t - m.t > 2.2 then
		m = {hero = hero, t = t, check = t}
		D.motion_sample = m
	end
	if t >= m.check then
		local ok, fight = pcall(__require, "assets.dc_fight")
		m.phased = ok and fight.has_relic(hero, "spectral_prowlers")
		m.oyo = ok and fight.has_relic(hero, "oyo_malt_draught")
		m.check = t + 0.58
	end
	local prev, age = m.last, t - m.t
	m.t = t
	if not m.oyo or actual < 170 or actual > 690 or age > 1.3 then
		m.last, m.changed, m.alt = nil, nil, nil
		return actual
	end
	m.last = actual
	if prev and prev ~= actual then
		local ratio = math.max(prev, actual) / math.min(prev, actual)
		if ratio >= 1.23 and ratio <= 1.49 and (not m.changed or t - m.changed >= 0.76) then
			m.changed, m.alt = t, prev
		elseif ratio > 1.09 then
			m.changed, m.alt = nil, nil
		end
	end
	if not m.changed or t - m.changed > 1.15 then return actual end
	local fraction = math.min(1, math.max(0, t - m.changed + 0.10))
	local ms = actual + (math.min(actual, m.alt) - actual) * fraction
	return ms, actual == ms and m.alt or actual
end

local function hero_defenses(hero, forecast)
	local gt = gt_now()
	local f = GlobalVars and GlobalVars.GetFrameCount and GlobalVars.GetFrameCount()
	local cached = f and def_cache[hero]
	if cached and cached.frame == f and cached.gt == gt then return cached end
	local cur_hp = math.max(1, Entity.GetHealth(hero) or 1)
	local max_hp = math.max(1, Entity.GetMaxHealth(hero) or 1)
	local mr = 0.25
	if NPC.GetMagicalArmorValue then
		local ok_mr, v_mr = pcall(NPC.GetMagicalArmorValue, hero)
		if ok_mr and type(v_mr) == "number" and v_mr >= -1 and v_mr <= 1 then mr = v_mr end
	end
	local armor = 0
	if NPC.GetPhysicalArmorValue then
		local ok_ar, v_ar = pcall(NPC.GetPhysicalArmorValue, hero, false)
		if ok_ar and type(v_ar) == "number" then armor = v_ar end
	end
	local phys_red = (0.06 * armor) / (1 + 0.06 * math.abs(armor))
	local bkb_rem = mod_rem(hero, BKB_MODS, gt)
	local eth_rem = mod_rem(hero, ETHEREAL_MODS, gt)
	local grave_rem = mod_rem(hero, UNKILLABLE_MODS, gt)
	local sustain_up = false
	for i = 1, #SUSTAIN_MODS do
		if NPC.HasModifier(hero, SUSTAIN_MODS[i]) then sustain_up = true; break end
	end
	local ms, other_ms
	if forecast then ms = math.max(1, (NPC.GetMoveSpeed and NPC.GetMoveSpeed(hero)) or 350)
	else ms, other_ms = D.motion(hero, gt) end
	local hull = 24
	if NPC.GetProjectileCollisionSize then
		local ok_h, hv = pcall(NPC.GetProjectileCollisionSize, hero)
		if ok_h and type(hv) == "number" and hv > 8 and hv <= 64 then hull = hv end
	end
	if hull == 24 and NPC.GetHullRadius then
		local ok_h, hv = pcall(NPC.GetHullRadius, hero)
		if ok_h and type(hv) == "number" and hv > 8 then hull = hv end
	end
	local bar_phys, bar_magic, bar_all = 0, 0, 0
	if NPC.GetBarriers then
		local ok_b, bar = pcall(NPC.GetBarriers, hero)
		if ok_b and type(bar) == "table" then
			local function pool(v)
				local n = type(v) == "table" and tonumber(v.current)
				return n and n > 0 and n < math.huge and n or 0
			end
			bar_phys, bar_magic, bar_all = pool(bar.physical), pool(bar.magic), pool(bar.all)
		end
	end
	local ms_e = Enum.ModifierState
	local tethered = (ms_e and ms_e.MODIFIER_STATE_TETHERED and NPC.HasState(hero, ms_e.MODIFIER_STATE_TETHERED))
		or NPC.HasModifier(hero, "modifier_tidehunter_dead_in_the_water")
		or false
	local d = {
		gt = gt, hero=hero,
		cur_hp = cur_hp, max_hp = max_hp, hp_frac = cur_hp / max_hp,
		magic_res = mr, phys_red = phys_red,
		bkb_rem = bkb_rem, eth_rem = eth_rem,
		grave_rem = grave_rem, sustain_up = sustain_up,
		bar_phys = bar_phys, bar_magic = bar_magic, bar_all = bar_all,
		bar_end = bar_all > 0 and bex_barrier_end(hero, gt) or nil,
		ms = ms, other_ms = other_ms, hull = hull, tethered = tethered,
	}
	if f and not forecast then d.frame = f; def_cache[hero] = d end
	return d
end

function D.burst(unit, diff, p, def, samples)
	local scale = 0.55 + 0.10 * math.max(1, math.min(5, tonumber(diff) or 3))
	local hits
	HAZ.query(p.x, p.y, def.gt, function(h, dt)
		if (h.target_ent and h.target_ent ~= unit) or h.sh == "zone" or not h.dt
			or not (h.hp_pct or h.dmax) or type(dt) ~= "number" then return false end
		if h.landing and h.eta then dt = math.max(dt, h.eta - def.gt) end
		if dt < 0 or dt > 0.55 or h.precaution or h.predicted
			or h.wheel_warning or (h.t_exp and h.t_exp <= def.gt) then return false end
		if h.layer == "cast" and h.sh == "capsule" and not h.whoopie and h.t_hit and h.t_hit > 0 and def.gt > h.t_hit then return false end
		local damage = h.hp_pct and def.max_hp * h.hp_pct / 100 or h.dmax * scale
		if (h.dt == "magic" or h.blocked_by_immunity) and not h.bkb and def.bkb_rem > dt then return false end
		if h.dt == "magic" then
			damage = damage * (1 - def.magic_res)
		elseif h.dt == "phys" then
			if def.eth_rem > dt then return false end
			damage = damage * (1 - def.phys_red)
		elseif h.dt ~= "pure" then return false end
		local shot = h.layer == "lin" or (h.layer == "trk" and h.target_ent == unit)
		local source = shot and h.source_idx
		local known = type(source) == "number" and source > 0
		local barrier = h.dt == "magic" and def.bar_magic or h.dt == "phys" and def.bar_phys or 0
		local lethal = dt >= def.grave_rem and damage >= def.cur_hp + all_barrier(def, dt) + barrier
		if lethal or known then
			hits = hits or {}
			hits[#hits + 1] = {h = h, dt = dt, damage = damage, lethal = lethal}
		end
		return false
	end, 0, unit, not samples and def.hull or nil, samples)
	if not hits then return false end
	if #hits > 1 then
		table.sort(hits, function(a, b)
			if a.dt == b.dt then return a.damage > b.damage end
			return a.dt < b.dt
		end)
	end
	local pool = {magic = def.bar_magic, phys = def.bar_phys, pure = 0}
	local left, remaining = def.cur_hp, def.bar_all
	local seen, counted = {}, {}
	for _, hit in ipairs(hits) do
		if hit.lethal then return true, {hit}, hit.dt end
		local source, k = hit.h.source_idx, hit.h.dt
		if not seen[source] then
			seen[source] = true
			counted[#counted + 1] = hit
			local absorbed = math.min(pool[k], hit.damage)
			pool[k] = pool[k] - absorbed
			remaining = math.min(remaining, all_barrier(def, hit.dt))
			local spill = hit.damage - absorbed
			local blocked = math.min(remaining, spill)
			remaining = remaining - blocked
			left = left - (spill - blocked)
			if hit.dt < def.grave_rem then left = math.max(1, left) end
			if left <= 0 then return true, counted, hit.dt end
		end
	end
	if samples and #counted >= 3 and def.grave_rem <= 0 and left + remaining <= def.cur_hp * 0.50 then
		return false, counted, nil, true
	end
	return false
end

function D.oracle_lethal(unit, diff)
	if not unit or not HAZ.query or #HAZ.active_list() == 0 or shared.in_airlock
		or not Entity.IsEntity(unit) or not Entity.IsAlive(unit) or Entity.IsDormant(unit) then return false end
	local p = Entity.GetAbsOrigin(unit)
	if not p then return false end
	local lethal, _, eta = D.burst(unit, diff, p, hero_defenses(unit, true))
	return lethal, eta
end

function D.lethal_impact(unit,diff)
	if #HAZ.active_list()==0 or shared.in_airlock or not unit or not Entity.IsEntity(unit)
		or not Entity.IsAlive(unit) or Entity.IsDormant(unit) then return end
	local p=Entity.GetAbsOrigin(unit)
	if not p then return end
	local def=hero_defenses(unit,true)
	local hull=def.hull
	local hits=HAZ.imminent_hits(unit,p.x,p.y,gt_now(),hull)
	if not hits then return end
	local scale=0.55+0.10*math.max(1,math.min(5,tonumber(diff) or D.difficulty or 3))
	local magic,phys,all,hp=def.bar_magic,def.bar_phys,def.bar_all,def.cur_hp
	local sources
	for _,event in ipairs(hits) do
		local h,dt=event.h,event.tti
		if def.grave_rem<=dt and not ((h.dt=="magic" or h.blocked_by_immunity) and not h.bkb and def.bkb_rem>dt)
			and not (h.dt=="phys" and def.eth_rem>dt) then
			local raw=h.hp_pct and def.max_hp*h.hp_pct/100 or event.damage*scale
			local kind=h.dt
			local post=raw*(kind=="magic" and (1-def.magic_res) or kind=="phys" and (1-def.phys_red) or 1)
			local single=kind=="magic" and def.bar_magic or kind=="phys" and def.bar_phys or 0
			local threshold=def.cur_hp+all_barrier(def,dt)
			if post>=threshold+single then return dt end
			local shot=h.layer=="lin" or (h.layer=="trk" and h.target_ent==unit)
			if shot and h.source_idx and not (sources and sources[h.source_idx]) then
				sources=sources or {}
				sources[h.source_idx]=true
				if kind=="magic" then
					local used=math.min(magic,post)
					magic,post=magic-used,post-used
				elseif kind=="phys" then
					local used=math.min(phys,post)
					phys,post=phys-used,post-used
				end
				all=math.min(all,all_barrier(def,dt))
				local used=math.min(all,post)
				all,hp=all-used,hp-(post-used)
				if hp<=0 then return dt end
			end
		end
	end
end

local MINIGAME_KEYS = {"cannon", "unicycle", "globe", "tight_rope", "rope", "mystery", "chicken"}

local function check_context(hero, ctx)
	if not (hero and Entity.IsEntity(hero) and Entity.IsAlive(hero)) then
		return false, false, "dead"
	end
	if shared.in_airlock or (ctx and (ctx.in_airlock or ctx.in_vestibule or ctx.finale_commit or ctx.dialog)) then
		return false, false, (ctx and (ctx.in_vestibule or ctx.finale_commit)) and "door_commit" or "airlock"
	end
	local enc = tostring((ctx and ctx.encounter) or shared.run_stage or ""):lower()
	if enc ~= "" then
		if enc:find("^bonus_") and enc ~= "bonus_player_battle" then
			return false, false, "minigame"
		end
		for i = 1, #MINIGAME_KEYS do
			if enc:find(MINIGAME_KEYS[i], 1, true) then
				return false, false, "minigame"
			end
		end
	end
	if NPC.HasModifier(hero, "modifier_dark_carnival_mystery_box_in_box")
		or NPC.HasModifier(hero, "modifier_dark_carnival_tight_rope_walking")
		or NPC.HasModifier(hero, "modifier_dark_carnival_tight_rope_ready") then
		return false, false, "minigame_mod"
	end
	local ms_e = Enum.ModifierState
	if ms_e then
		if (ms_e.MODIFIER_STATE_INVULNERABLE and NPC.HasState(hero, ms_e.MODIFIER_STATE_INVULNERABLE))
			or (ms_e.MODIFIER_STATE_OUT_OF_GAME and NPC.HasState(hero, ms_e.MODIFIER_STATE_OUT_OF_GAME)) then
			return false, false, "invuln"
		end
		if NPC.IsStunned(hero)
			or (ms_e.MODIFIER_STATE_HEXED and NPC.HasState(hero, ms_e.MODIFIER_STATE_HEXED))
			or (ms_e.MODIFIER_STATE_FEARED and NPC.HasState(hero, ms_e.MODIFIER_STATE_FEARED))
			or (ms_e.MODIFIER_STATE_TAUNTED and NPC.HasState(hero, ms_e.MODIFIER_STATE_TAUNTED))
			or (ms_e.MODIFIER_STATE_COMMAND_RESTRICTED and NPC.HasState(hero, ms_e.MODIFIER_STATE_COMMAND_RESTRICTED)) then
			return false, false, "disabled"
		end
		if ms_e.MODIFIER_STATE_ROOTED and NPC.HasState(hero, ms_e.MODIFIER_STATE_ROOTED) then
			return true, false, "rooted"
		end
	end
	if __hero_channel_like and __hero_channel_like(hero) and not NPC.IsChannellingAbility(hero) then

		return true, true, "pchan"
	end
	return true, true, "ok"
end

local CHIP_THRESH = { [1] = 0.18, [2] = 0.18, [3] = 0.14, [4] = 0.10, [5] = 0.07 }

local function should_dodge(hz, tti, def, diff, rush_door, barrage_mult, ctx)
	if not hz then return false, "none" end
	if ctx and ctx.exit_lane then
		if hz.siphon_reach then return false, "exit_siphon_range" end
		if hz.siphon and ctx.exit_swarm then return false, "exit_swarm" end
	end
	if ctx and ctx.exit_run then
		if hz.precaution and (hz.pulverize or hz.swipe_reach or hz.flop_ready or hz.jump_ready or hz.smash_ready) then return false, "exit_reach" end
		if ctx.exit_roshan and hz.roshan_body then return false, "exit_steer" end
	end
	if hz.finale_center and #HAZ.safe_zones() > 0 then return false, "keep_spotlight" end
	if hz.infest then return true, "infest" end
	if hz.sh == "safe_zone" then return true, "spotlight" end
	local t_in = tonumber(tti) or 0
	if hz.landing and hz.eta then t_in = math.max(t_in, hz.eta - def.gt) end

	if (hz.dt == "magic" or hz.blocked_by_immunity) and not hz.bkb and def.bkb_rem > t_in + 0.14 then
		return false, "bkb"
	end

	if hz.dt == "phys" and not hz.cc and def.eth_rem > t_in + 0.14 then
		return false, "ethereal"
	end

	if hz.jump_ready then return true,"jump_ready" end
	if hz.gush then return true,"gush" end
	if HAZ.escape.urgent(hz) then return true,"escape" end
	local d_idx = math.max(1, math.min(5, tonumber(diff) or 3))
	local mult = (hz.barrage and barrage_mult and barrage_mult > 1) and barrage_mult or 1
	local avoid_clown=false
	if hz.ranged_shot then
		if def.clown_guard==nil then
			local name=def.hero and NPC.GetUnitName(def.hero)
			local stage=tonumber(tostring((ctx and ctx.encounter) or shared.run_stage or ""):match("combat_(%d+)")) or 0
			def.clown_guard=stage>=10 or name=="npc_dota_hero_sniper" or name=="npc_dota_hero_sniper_dc"
		end
		avoid_clown=d_idx>=4 or def.clown_guard
	end
	local scaled=hz.ranged_shot and d_idx>=4
	local raw = math.max(tonumber(hz.dmax) or 650,scaled and 630 or 0) * (0.55 + d_idx * 0.10) * mult
	if hz.ranged_shot then
		if def.clown_pair==nil and def.hero then
			local p=Entity.GetAbsOrigin(def.hero)
			def.clown_pair=p and HAZ.clown_volley(p.x,p.y,def.gt,def.hull) or false
		end
		avoid_clown=avoid_clown or def.clown_pair
		raw=math.max(raw,avoid_clown and 630 or 275)*(def.clown_pair and 2 or 1)
	end
	if hz.hp_pct then raw = math.ceil(def.max_hp * hz.hp_pct / 100) end
	local post = raw
	local shield = all_barrier(def, t_in)
	if hz.dt == "magic" then
		post = raw * (1 - def.magic_res)
		shield = shield + (def.bar_magic or 0)
	elseif hz.dt == "phys" then
		post = raw * (1 - def.phys_red)
		shield = shield + (def.bar_phys or 0)
	end

	if not hz.cc and not hz.pie_size and hz.t < TIER_LETHAL and shield > 0 then
		if shield >= post + 35 then
			return false, "barrier"
		end
		post = math.max(0, post - shield)
	end
	local pct = post / def.cur_hp

	if rush_door and hz.landing ~= "smash" then
		if hz.t < TIER_LETHAL and pct < 0.45 and not (hz.cc and def.hp_frac < 0.35) then
			return false, "rush_door"
		end
	end

	if avoid_clown and def.grave_rem<=t_in+0.30 then return true, "clown_volley" end
	if hz.whoopie then return true, "whoopie" end
	if hz.pie_size then
		return true, "landing"
	end

	if def.grave_rem > t_in + 0.30 and not hz.cc and hz.sh ~= "zone" then
		return false, "grave"
	end

	if hz.cc then return true, "cc" end
	if hz.t == TIER_LETHAL then return true, "lethal" end

	if pct >= 0.42 then return true, "heavy_dmg" end

	local thresh = CHIP_THRESH[d_idx] or 0.12
	if def.sustain_up and def.hp_frac >= 0.50 then
		thresh = thresh * 1.50
	end
	if pct < thresh and def.hp_frac >= 0.52 then
		return false, "tank_chip"
	end

	if hz.t <= TIER_CHIP and pct < thresh * 0.70 and def.hp_frac >= 0.32 then
		return false, "tank_chip"
	end
	return true, "dmg"
end

local function should_break_channel(q, def)
	if q.outside_safe or q.has_cc or q.max_tier >= TIER_LETHAL then return true end
	if q.max_tier >= TIER_HEAVY and def.hp_frac < 0.55 then return true end
	return false
end

local WHEEL_DELAY = 0.09
