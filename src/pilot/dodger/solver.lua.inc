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

local function hero_defenses(hero)
	local f = GlobalVars and GlobalVars.GetFrameCount and GlobalVars.GetFrameCount()
	local cached = f and def_cache[hero]
	if cached and cached.frame == f then return cached end
	local gt = gt_now()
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
	local ms = math.max(1, (NPC.GetMoveSpeed and NPC.GetMoveSpeed(hero)) or 350)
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
		gt = gt,
		cur_hp = cur_hp, max_hp = max_hp, hp_frac = cur_hp / max_hp,
		magic_res = mr, phys_red = phys_red,
		bkb_rem = bkb_rem, eth_rem = eth_rem,
		grave_rem = grave_rem, sustain_up = sustain_up,
		bar_phys = bar_phys, bar_magic = bar_magic, bar_all = bar_all,
		ms = ms, hull = hull, tethered = tethered,
	}
	if f then d.frame = f; def_cache[hero] = d end
	return d
end

function D.burst(unit, diff, p, def, samples)
	local scale = 0.55 + 0.10 * math.max(1, math.min(5, tonumber(diff) or 3))
	local hits, seen
	HAZ.query(p.x, p.y, def.gt, function(h, dt)
		if (h.target_ent and h.target_ent ~= unit) or h.sh == "zone" or not h.dt
			or not (h.hp_pct or h.dmax) or type(dt) ~= "number" then return false end
		if h.landing and h.eta then dt = math.max(dt, h.eta - def.gt) end
		if dt < 0 or dt > 0.55 then return false end
		if h.layer == "cast" and h.sh == "capsule" and not h.whoopie and h.t_hit and h.t_hit > 0 and def.gt > h.t_hit then return false end
		local damage = h.hp_pct and def.max_hp * h.hp_pct / 100 or h.dmax * scale
		if h.dt == "magic" then
			if not h.bkb and def.bkb_rem > dt then return false end
			damage = damage * (1 - def.magic_res)
		elseif h.dt == "phys" then
			if def.eth_rem > dt then return false end
			damage = damage * (1 - def.phys_red)
		elseif h.dt ~= "pure" then return false end
		local key = h.handle and h.handle ~= 0 and ("h:" .. tostring(h.handle)) or h.id or h
		if not seen then hits, seen = {}, {} end
		local old = seen[key]
		if not old then
			old = {}; seen[key] = old; hits[#hits + 1] = old
		end
		if not old.damage or damage > old.damage then old.h, old.dt, old.damage = h, dt, damage end
		return false
	end, 0, unit, not samples and def.hull or nil, samples)
	if not hits then return false end
	if #hits > 1 then table.sort(hits, function(a, b) return a.dt < b.dt end) end
	local pool = {magic = def.bar_magic, phys = def.bar_phys, pure = 0}
	local left = def.cur_hp + def.bar_all
	for i, hit in ipairs(hits) do
		local k = hit.h.dt
		local absorbed = math.min(pool[k] or 0, hit.damage)
		pool[k] = (pool[k] or 0) - absorbed
		left = left - (hit.damage - absorbed)
		if def.grave_rem > hit.dt then left = math.max(1, left)
		elseif left <= 0 then
			for j = #hits, i + 1, -1 do hits[j] = nil end
			return true, hits, hit.dt
		end
	end
	if samples and #hits >= 3 and def.grave_rem <= 0 and left <= def.cur_hp * 0.50 then
		return false, hits, nil, true
	end
	return false
end

function D.oracle_lethal(unit, diff)
	if not unit or not HAZ.query or #HAZ.active_list() == 0 then return false end
	local lethal, _, eta = D.burst(unit, diff, Entity.GetAbsOrigin(unit), hero_defenses(unit))
	return lethal, eta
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

local function should_dodge(hz, tti, def, diff, rush_door, barrage_mult)
	if not hz then return false, "none" end
	if hz.sh == "safe_zone" then return true, "spotlight" end
	local t_in = tonumber(tti) or 0
	if hz.landing and hz.eta then t_in = math.max(t_in, hz.eta - def.gt) end

	if (hz.dt == "magic" or hz.blocked_by_immunity) and not hz.bkb and def.bkb_rem > t_in + 0.14 then
		return false, "bkb"
	end

	if hz.dt == "phys" and not hz.cc and def.eth_rem > t_in + 0.14 then
		return false, "ethereal"
	end

	if hz.precaution then
		if rush_door then return false, "rush_door" end
		return true, "precaution"
	end
	local d_idx = math.max(1, math.min(5, tonumber(diff) or 3))
	local mult = (hz.barrage and barrage_mult and barrage_mult > 1) and barrage_mult or 1
	local raw = (tonumber(hz.dmax) or 650) * (0.55 + d_idx * 0.10) * mult
	if hz.hp_pct then raw = math.ceil(def.max_hp * hz.hp_pct / 100) end
	local post = raw
	local shield = def.bar_all or 0
	if hz.dt == "magic" then
		post = raw * (1 - def.magic_res)
		shield = shield + (def.bar_magic or 0)
	elseif hz.dt == "phys" then
		post = raw * (1 - def.phys_red)
		shield = shield + (def.bar_phys or 0)
	end

	if hz.acid_pool and not rush_door then return true, "acid_pool" end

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
	if q.precaution_only and q.primary and q.primary.precaution then return false end
	if q.outside_safe or q.has_cc or q.max_tier >= TIER_LETHAL then return true end
	if q.max_tier >= TIER_HEAVY and def.hp_frac < 0.55 then return true end
	return false
end

local WHEEL_DELAY = 0.09
