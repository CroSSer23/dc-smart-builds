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
local WHEEL_ORDER = {lag=WHEEL_DELAY}
local lat_cache = {t = -1, v = 0.05}
local function auto_latency()
	local now_c = os.clock()
	if now_c - lat_cache.t < 0.50 then return lat_cache.v end
	lat_cache.t = now_c
	local lat = 0.05
	if NetChannel and NetChannel.GetAvgLatency then
		local ok_in, v_in = pcall(NetChannel.GetAvgLatency, 0)
		local ok_out, v_out = pcall(NetChannel.GetAvgLatency, 1)
		local tot = ((ok_in and type(v_in) == "number") and v_in or 0) + ((ok_out and type(v_out) == "number") and v_out or 0)
		if tot > 0.005 and tot < 0.50 then lat = tot end
	end
	lat_cache.v = lat
	return lat
end
local RAY_N = 24
local RAY_COS, RAY_SIN = {}, {}
for i = 1, RAY_N do
	local a = ((i - 1) / RAY_N) * math.pi * 2
	RAY_COS[i] = math.cos(a)
	RAY_SIN[i] = math.sin(a)
end

local ORDER_MOVE = Enum.UnitOrder.DOTA_UNIT_ORDER_MOVE_TO_POSITION
local ORDER_AMOVE = Enum.UnitOrder.DOTA_UNIT_ORDER_ATTACK_MOVE
local ORDER_ATK = Enum.UnitOrder.DOTA_UNIT_ORDER_ATTACK_TARGET
local ISSUER = Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY
local DODGER_TAG = "dc_dodger"

local detour_side, detour_until = 0, 0
local last_hold = false
local last_move_t = 0
local last_move_x, last_move_y = nil, nil
local last_move_log_t = 0
local last_move_defer_t = 0
local last_escape_t = 0
local escape_sent = {}
local enemy_vel = {}
local stall_dirs = {}
local stall_streak = {n = 0, x = 0, y = 0, last_t = 0, yield_until = 0}

local function clear_motion()
	D.commit, D.recentering = nil, false
	last_move_x, last_move_y, last_move_defer_t = nil, nil, 0
	if #stall_dirs>0 then stall_dirs={} end
	stall_streak.n, stall_streak.yield_until, stall_streak.yield_hazard = 0, 0, nil
end

local function crossed_step(c,x,y,hull)
	if not c.obs_x or not c.sent then return false end
	local dx,dy=x-c.obs_x,y-c.obs_y
	local ax,ay=c.x-c.obs_x,c.y-c.obs_y
	local d2=dx*dx+dy*dy
	local along=ax*dx+ay*dy
	return d2>1 and along>0 and along<=d2 and (ax*dy-ay*dx)^2<=d2*math.min(24,hull)^2
end

local font = Render and Render.LoadFont and Render.LoadFont("Inter", Enum.FontCreate.FONTFLAG_ANTIALIAS, 600) or nil
local COL_PREVIEW = Color(85, 245, 145, 235)
local COL_LAZY    = Color(120, 210, 255, 235)
local COL_TANK    = Color(255, 215, 90, 235)
local COL_ESC     = Color(255, 95, 220, 245)

local function check_walkable(hx, hy, cx, cy, z)
	if World and World.GetGroundZ then
		local ok_z, gz = pcall(World.GetGroundZ, cx, cy)
		if ok_z and type(gz) == "number" and math.abs(gz - z) > 64 then
			return false, false
		end
	end
	if NAV and NAV.grid_ok then
		if not NAV.grid_ok(cx, cy, z) then return false, false end
		if NAV.wall_blocked_xy and NAV.wall_blocked_xy(cx, cy) then return false, false end
		if NAV.tree_blocked_pt and NAV.tree_blocked_pt(cx, cy, 66) then return false, false end
		local dx, dy = cx - hx, cy - hy
		local dist = math.sqrt(dx * dx + dy * dy)
		if dist < 1 then return true, true end
		local nx, ny = -dy/dist * 16, dx/dist * 16
		local steps = math.max(1, math.ceil(dist / 26))
		local clear = true
		for i = 1, steps do
			local d_now = dist * (i / steps)
			if d_now >= 18 then
				local px, py = hx + dx * (i / steps), hy + dy * (i / steps)

				if d_now >= 48 and (not NAV.grid_ok(px+nx,py+ny,z) or not NAV.grid_ok(px-nx,py-ny,z)
					or (NAV.wall_blocked_xy and (NAV.wall_blocked_xy(px+nx,py+ny) or NAV.wall_blocked_xy(px-nx,py-ny)))) then
					return true, false
				end
				if not NAV.grid_ok(px, py, z) or (NAV.wall_blocked_xy and NAV.wall_blocked_xy(px, py))
					or (d_now >= 48 and NAV.tree_blocked_pt and NAV.tree_blocked_pt(px, py, 64)) then
					clear = false
					break
				end
			end
		end
		return true, clear
	end
	local ok = (not GridNav or not GridNav.IsTraversable) or GridNav.IsTraversable(Vector(cx, cy, z))
	return ok, ok
end

local function hero_forward(hero)
	local ok_r, rot = pcall(Entity.GetRotation, hero)
	if ok_r and rot and rot.GetForward then
		local ok_f, fwd = pcall(rot.GetForward, rot)
		if ok_f and fwd then
			local l = math.sqrt(fwd.x * fwd.x + fwd.y * fwd.y)
			if l > 0.001 then return fwd.x / l, fwd.y / l end
		end
	end
	return nil, nil
end

local function face_time(hero, x, y, z)
	if NPC.GetTimeToFacePosition then
		local ok, ft = pcall(NPC.GetTimeToFacePosition, hero, Vector(x, y, z))
		if ok and type(ft) == "number" and ft >= 0 then
			return math.min(0.36, ft)
		end
	elseif NPC.GetTimeToFace then
		local ok, ft = pcall(NPC.GetTimeToFace, hero, Vector(x, y, z))
		if ok and type(ft) == "number" and ft >= 0 then
			return math.min(0.36, ft)
		end
	end
	return 0.12
end

local function dead_end_penalty(x, y, z)
	if not (NAV and NAV.grid_ok) then return 0 end
	local open = 0
	if NAV.grid_ok(x + 110, y, z) then open = open + 1 end
	if NAV.grid_ok(x - 110, y, z) then open = open + 1 end
	if NAV.grid_ok(x, y + 110, z) then open = open + 1 end
	if NAV.grid_ok(x, y - 110, z) then open = open + 1 end
	if open <= 1 then return -480 end
	if open == 2 then return -150 end
	return 0
end

local function ally_positions(hero)
	local out = {}
	local ok, list = pcall(Heroes.GetAll)
	if not ok or not list then return out end
	local team = Entity.GetTeamNum(hero)
	for i=1,#list do
		local h = list[i]
		if h and h ~= hero and Entity.IsEntity(h) and Entity.IsAlive(h)
			and Entity.GetTeamNum(h) == team and not NPC.IsIllusion(h) then
			local ok_p, p = pcall(Entity.GetAbsOrigin,h)
			if ok_p and p then out[#out+1] = p end
		end
	end
	return out
end

local function nearest_ally_dist(allies,x,y)
	local d2 = math.huge
	for i=1,#allies do
		local p = allies[i]
		d2 = math.min(d2,(p.x-x)^2+(p.y-y)^2)
	end
	return math.sqrt(d2)
end

local PREDICT_CONES = {
	dark_carnival_sven_automaton_cleaving_strike = 540,
	dark_carnival_sven_automaton_cleave_wave     = 640,
	dark_carnival_life_stealer_automaton_swipe   = 530,
	dark_carnival_cogliacci_whip                 = 520,
	giga_clown_melee_smash                       = 440,
	giga_frog_melee_smash                        = 430,
	dark_carnival_gaoler_melee_smash             = 460,
}
local ENRAGE_MODS = {
	"modifier_sven_gods_strength",
	"modifier_dark_carnival_sven_automaton_gods_strength",
}

local function ent_facing(e)
	if not (e and Entity.GetRotation) then return nil, nil end
	local ok_r, rot = pcall(Entity.GetRotation, e)
	if ok_r and rot and rot.GetForward then
		local ok_f, fwd = pcall(rot.GetForward, rot)
		if ok_f and fwd then
			local fl = math.sqrt(fwd.x * fwd.x + fwd.y * fwd.y)
			if fl > 0.001 then return fwd.x / fl, fwd.y / fl end
		end
	end
	return nil, nil
end

local tick_scan = {}
local function collect_enemies(hero, hpos, want_anchor, gt, memo)
	local my_team = Entity.GetTeamNum(hero)
	local hx, hy = hpos.x, hpos.y
	local t_now = gt or gt_now()
	local ms_e = Enum.ModifierState
	local phased = ms_e and ms_e.MODIFIER_STATE_NO_UNIT_COLLISION and NPC.HasState(hero, ms_e.MODIFIER_STATE_NO_UNIT_COLLISION)

	local anchor_mode = not not want_anchor
	if memo and memo.hero == hero and memo.team == my_team and memo.t == t_now
		and memo.x == hx and memo.y == hy and memo.z == hpos.z
		and memo.anchor_mode == anchor_mode and memo.phased == phased then
		return memo.out, memo.blk, memo.close_m, memo.anchor, memo.pack, memo.enraged
	end
	local ok_n, npcs = pcall(NPCs.InRadius, hpos, 920, my_team or 2, Enum.TeamType.TEAM_ENEMY)
	if not (ok_n and type(npcs) == "table") then
		if memo then memo.hero = nil end
		return nil, nil, 0, nil, nil, nil
	end
	if memo then
		memo.hero, memo.team, memo.t = hero, my_team, t_now
		memo.x, memo.y, memo.z = hx, hy, hpos.z
		memo.anchor_mode, memo.phased = anchor_mode, phased
	end
	if #npcs == 0 then
		if memo then memo.out, memo.blk, memo.close_m, memo.anchor, memo.pack, memo.enraged = nil, nil, 0, nil, nil, nil end
		return nil, nil, 0, nil, nil, nil
	end
	local out, blk = {}, nil
	if not phased then blk = {} end
	local n, bn, close_m = 0, 0, 0
	local anchor, anchor_d2 = nil, 460 * 460
	local px_sum, py_sum, pw_sum, has_heavy = 0, 0, 0, false
	local enraged_boss, enraged_d2 = nil, math.huge
	for i = 1, #npcs do
		local e = npcs[i]
		if e and Entity.IsEntity(e) and Entity.IsAlive(e) and not Entity.IsDormant(e) then
			local ok_p, p = pcall(Entity.GetAbsOrigin, e)
			if ok_p and p then
				local hu = (NPC.GetHullRadius and NPC.GetHullRadius(e)) or 24
				local ar = (NPC.GetAttackRange and NPC.GetAttackRange(e)) or 150
				local is_r
				if NPC.IsRanged then
					is_r = (NPC.IsRanged(e) == true)
				else
					is_r = (ar > 260)
				end
				local mhp = (Entity.GetMaxHealth and Entity.GetMaxHealth(e)) or 0
				local is_boss_e = (NPC.IsBoss and NPC.IsBoss(e) == true) or false
				local is_heavy = (mhp >= 5000) or is_boss_e
				local is_ch = (NPC.IsChannellingAbility and NPC.IsChannellingAbility(e) == true) or false
				local is_enr,ls_rage = false,false
				if is_heavy and NPC.HasModifier then
					for mi = 1, #ENRAGE_MODS do
						if NPC.HasModifier(e, ENRAGE_MODS[mi]) then is_enr = true; break end
					end
					if not is_enr then
						for _,id in ipairs(HAZ.LS_RAGE_MODS) do
							if NPC.HasModifier(e,id) and HAZ.ls_rage(id,NPC.GetModifier and NPC.GetModifier(e,id)) then
								is_enr,ls_rage=true,true
								break
							end
						end
					end
				end

				local vx, vy = 0, 0
				local eidx = Entity.GetIndex and Entity.GetIndex(e) or nil
				if eidx then
					local ev = enemy_vel[eidx]
					if ev and ev.npc == e and t_now >= ev.t and (t_now - ev.t) < 0.70 then
						local dt = t_now - ev.t
						if dt >= 0.04 then
							local nvx, nvy = (p.x - ev.x) / dt, (p.y - ev.y) / dt
							if nvx * nvx + nvy * nvy <= 1200 * 1200 then
								ev.vx = ev.vx * 0.40 + nvx * 0.60
								ev.vy = ev.vy * 0.40 + nvy * 0.60
							else
								ev.vx, ev.vy = 0, 0
							end
							ev.x, ev.y, ev.t = p.x, p.y, t_now
						end
						vx, vy = ev.vx, ev.vy
					else
						enemy_vel[eidx] = {npc = e, x = p.x, y = p.y, vx = 0, vy = 0, t = t_now}
					end
				end
				local pred_x = p.x + math.max(-340, math.min(340, vx * 0.45))
				local pred_y = p.y + math.max(-340, math.min(340, vy * 0.45))
				local efx, efy = nil, nil
				local ready_cone_r = 0
				if is_ch or is_heavy or is_enr then
					efx, efy = ent_facing(e)
				end

				if is_heavy and NPC.GetAbilityByIndex and Ability and Ability.GetCooldown then
					local slots = HAZ.slot_abilities(e, t_now)
					for si = 1, #slots do
						local ok_a, ab = false, nil
						if slots[si] <= 5 then ok_a, ab = pcall(NPC.GetAbilityByIndex, e, slots[si]) end
						if ok_a and ab and Entity.IsAbility(ab) then
							local ok_an, anm = pcall(Ability.GetName, ab)
							local cr = ok_an and anm and PREDICT_CONES[anm] or nil
							if cr then
								local ok_cd, cd = pcall(Ability.GetCooldown, ab)
								if ok_cd and type(cd) == "number" and cd <= 0.65 then
									local eff_r = is_enr and (cr + 95) or cr
									if eff_r > ready_cone_r then ready_cone_r = eff_r end
								end
							end
						end
					end
				end
				if is_enr and ready_cone_r < 580 then ready_cone_r = 580 end
				local reach = ar + hu + (is_r and 0 or 55)
				local dx, dy = p.x - hx, p.y - hy
				local d2 = dx * dx + dy * dy
				local is_anchor = false
				if want_anchor and d2 <= anchor_d2 and NPC.GetUnitName then
					local ok_u, un = pcall(NPC.GetUnitName, e)
					if ok_u and type(un) == "string" and un:lower():find("tidehunter_anchor", 1, true) then
						is_anchor = true
						anchor_d2 = d2
						anchor = {x = p.x, y = p.y, r = 325}
					end
				end
				if not is_anchor then
					if not is_r and d2 <= 380 * 380 then close_m = close_m + 1 end
					if is_heavy and d2 <= 780 * 780 then has_heavy = true end
					if d2 <= 820 * 820 then
						local wt = (is_heavy and 3.0 or 1.0) * (is_r and 0.7 or 1.4) * (is_ch and 1.6 or 1.0) * (is_enr and 1.8 or 1.0)
						px_sum = px_sum + pred_x * wt
						py_sum = py_sum + pred_y * wt
						pw_sum = pw_sum + wt
					end
				end
				n = n + 1
				out[n] = {
					x = p.x, y = p.y, px = pred_x, py = pred_y, vx = vx, vy = vy,
					elite_range = HAZ.elite_threat and HAZ.elite_threat(e),
					r = hu, ranged = is_r, reach = reach, is_anchor = is_anchor,
					heavy = is_heavy, channeling = is_ch, enraged = is_enr, ls_rage=ls_rage,
					fx = efx, fy = efy, ready_cone_r = ready_cone_r,
				}
				if is_enr and not is_anchor and d2 < enraged_d2 then
					enraged_d2 = d2
					enraged_boss = out[n]
				end
				if blk and not is_anchor and hu >= 16 and d2 <= 620 * 620 then
					bn = bn + 1
					blk[bn] = out[n]
				end
			end
		end
	end
	local pack = (pw_sum > 0) and {x = px_sum / pw_sum, y = py_sum / pw_sum, w = pw_sum, has_heavy = has_heavy, close_m = close_m} or nil
	if n == 0 then out = nil end
	if bn == 0 then blk = nil end
	if memo then memo.out, memo.blk, memo.close_m, memo.anchor, memo.pack, memo.enraged = out, blk, close_m, anchor, pack, enraged_boss end
	return out, blk, close_m, anchor, pack, enraged_boss
end

local function creep_crowd_penalty(cx, cy, hx, hy, enemies, is_ranged, hp_frac, pack, kiting, is_boss)
	if not enemies then return 0 end
	local pen = 0
	local near_m = 0
	local low_mul = (hp_frac and hp_frac < 0.55) and 1.45 or 1.0
	for i = 1, #enemies do
		local e = enemies[i]
		if not e.is_anchor then
			local dx, dy = cx - e.x, cy - e.y
			local d2 = dx * dx + dy * dy

			local pdx, pdy = cx - (e.px or e.x), cy - (e.py or e.y)
			local pd2 = pdx * pdx + pdy * pdy
			local min_d2 = math.min(d2, pd2)
			if e.elite_range and min_d2 < e.elite_range ^ 2 then
				local weight = is_ranged and 650 or 175
				pen = pen - weight * (1 - math.sqrt(min_d2) / e.elite_range) * low_mul
			end
			if not e.ranged then
				local safe_r
				if e.enraged then
					safe_r = is_ranged and 640 or 540
				elseif is_ranged then
					safe_r = math.max(e.heavy and 440 or 350, (e.reach or 175) + (e.heavy and 210 or 155))
				else
					safe_r = math.max(185, (e.reach or 165) + 45)
				end
				if min_d2 < safe_r * safe_r then
					near_m = near_m + 1
					local d = math.sqrt(min_d2)
					local dep = (safe_r - d) / safe_r
					local hmul = e.enraged and 2.1 or (e.heavy and 1.55 or 1.0)
					if is_ranged or e.enraged then
						pen = pen - (540 * dep + (d < (e.enraged and 380 or 220) and 480 or 0)) * low_mul * hmul
					else
						if near_m >= 3 or (hp_frac and hp_frac < 0.45) then
							pen = pen - (340 * dep + (d < 130 and 220 or 0)) * low_mul * hmul
						else
							pen = pen - 85 * dep
						end
					end
				end
			elseif is_ranged then

				if min_d2 < 310 * 310 then
					pen = pen - 380 * (1 - math.sqrt(min_d2) / 310) * low_mul
				end
			end

			if e.channeling and e.fx and d2 > 16 and d2 < 740 * 740 then
				local d = math.sqrt(d2)
				local dot = (dx * e.fx + dy * e.fy) / d
				if dot > 0.70 then
					pen = pen - 950 * (dot - 0.65) / 0.35
				end
			end

			if (e.ready_cone_r or 0) > 0 and e.fx and d2 > 16 and d2 < (e.ready_cone_r * e.ready_cone_r) then
				local d = math.sqrt(d2)
				local dot = (dx * e.fx + dy * e.fy) / d
				if dot > 0.52 then
					local enr_w = e.enraged and 1150 or 680
					pen = pen - enr_w * ((dot - 0.50) / 0.50) * (1 - 0.35 * d / e.ready_cone_r)
				elseif dot < 0.15 and not e.enraged then
					pen = pen + 190
				end
			end
		end
	end

	if near_m >= 3 then
		pen = pen - (near_m - 2) * (is_ranged and 400 or 260) * low_mul
	end

	if is_ranged and not is_boss and pack and hx and hy and (kiting or pack.w >= 2.2 or pack.has_heavy) then
		local d0 = math.sqrt((hx - pack.x)^2 + (hy - pack.y)^2)
		local d1 = math.sqrt((cx - pack.x)^2 + (cy - pack.y)^2)
		local delta = d1 - d0
		if delta < -25 then
			pen = pen + math.max(-900, delta * (kiting and 3.6 or 2.6)) * low_mul
		elseif delta > 25 then
			pen = pen + math.min(340, delta * (kiting and 1.35 or 0.75))
		end
	end
	return pen
end

local function segment_bodyblocked(hx, hy, cx, cy, hero_hull, blockers)
	if not blockers then return false end
	local sx, sy = cx - hx, cy - hy
	local sl2 = sx * sx + sy * sy
	if sl2 < 100 then return false end
	for i = 1, #blockers do
		local b = blockers[i]
		local frac = ((b.x - hx) * sx + (b.y - hy) * sy) / sl2
		if frac > 0 then
			frac = math.min(1, frac)
			local px, py = hx + sx * frac, hy + sy * frac
			local dx, dy = b.x - px, b.y - py
			local rad = hero_hull + b.r + 12
			if dx * dx + dy * dy < rad * rad then
				return true
			end
		end
	end
	return false
end

local function crossing_cost(blockers, x, y, dx, dy, walk, delay, hull)
	if not blockers or walk < 0.04 or delay >= 0.45 then return 0 end
	local stop = math.min(walk, 0.45 - delay)
	for i = 1, #blockers do
		local b = blockers[i]
		if b.vx * b.vx + b.vy * b.vy > 80 ^ 2 then
			local rx, ry = b.x - x + b.vx * delay, b.y - y + b.vy * delay
			local vx, vy = b.vx - dx / walk, b.vy - dy / walk
			local tc = -(rx * vx + ry * vy) / math.max(1, vx * vx + vy * vy)
			if tc > 0 then
				tc = math.min(stop, tc)
				if (rx + tc * vx) ^ 2 + (ry + tc * vy) ^ 2 < (hull + b.r + 8) ^ 2 then return 1250 end
			end
		end
	end
	return 0
end

local function nearest_spotlight(hx, hy)
	local szs = HAZ.safe_zones and HAZ.safe_zones() or nil
	if not (szs and #szs > 0) then return nil, 99999 end
	local best, best_d, best_cost = nil, 99999, math.huge
	for i = 1, #szs do
		local sz = szs[i]
		if sz.x and sz.y then
			local dx, dy = hx - sz.x, hy - sz.y
			local d = math.sqrt(dx * dx + dy * dy)
			local cost = d
			if #szs > 1 then
				local x, y = dx - (sz.vx or 0) * 0.20, dy - (sz.vy or 0) * 0.20
				cost = 0.55 * d + 0.45 * math.sqrt(x * x + y * y)
				if d > (sz.r or 305) - 45 then cost = cost + 160 end
				if sz == D.light_source then cost = cost - 48 end
			end
			if cost < best_cost then best_cost, best_d, best = cost, d, sz end
		end
	end
	return best, best_d
end

local function light_core(sz)
	return math.max(45,math.min(100,(sz.r or 305)*0.32))
end

local function spotlight_lead(sz)
	local sr = math.max(65, (sz.r or 305) - 54)
	local ox, oy = (sz.vx or 0) * 0.28, (sz.vy or 0) * 0.28
	local ol = math.sqrt(ox * ox + oy * oy)
	local cap = sr * 0.42
	if ol > cap and ol > 0.001 then
		ox, oy = ox * (cap / ol), oy * (cap / ol)
	end
	return sz.x + ox, sz.y + oy, sr
end

local function pugna_gaps(add,hx,hy,hull,t,pri)
	local waves = {}
	for _,h in ipairs(HAZ.active_list()) do
		if h.pugna_ray then
			local wave
			for _,g in ipairs(waves) do
				if math.abs(g.t-h.launch)<0.20 and (g.x-h.ox)^2+(g.y-h.oy)^2<100^2 then wave=g; break end
			end
			if not wave then
				wave={x=h.ox,y=h.oy,t=h.launch,w=h.w,speed=h.spd}
				waves[#waves+1]=wave
			end
			wave[#wave+1]=math.atan(h.uy,h.ux)
		end
	end

	local count=#waves
	local sampled_x,sampled_y
	for i=1,count do
		local a=waves[i]
		for k=i+1,count do
			local b=waves[k]
			if (a.x-b.x)^2+(a.y-b.y)^2<48^2 and math.abs(a.t-b.t)<1.9 then
				local pair={x=a.x,y=a.y,t=math.min(a.t,b.t),w=math.max(a.w,b.w),speed=a.speed,pair=true}
				for _,angle in ipairs(a) do pair[#pair+1]=angle end
				for _,angle in ipairs(b) do pair[#pair+1]=angle end
				waves[#waves+1]=pair
			end
		end
	end
	for _,g in ipairs(waves) do
		local dx,dy=hx-g.x,hy-g.y
		local d=math.sqrt(dx*dx+dy*dy)
		if #g>=2 and (t-g.t)*g.speed<d+g.w+hull+90 then
			table.sort(g)
			if d>1 and not g.pair and (g.x~=sampled_x or g.y~=sampled_y) then
				sampled_x,sampled_y=g.x,g.y
				for _,side in ipairs({-1,1}) do
					for _,step in ipairs({90,165,255}) do
						add(hx-side*step*dy/d,hy+side*step*dx/d,260)
					end
				end
				for _,dr in ipairs({-240,-110,120,320}) do
					add(hx+dr*dx/d,hy+dr*dy/d,100)
				end
			end
			for i,a in ipairs(g) do
				local b=g[i+1] or g[1]+2*math.pi
				local half=math.min(math.pi/2,(b-a)/2)
				if g.pair and half>0.15 then
					local mid=(a+b)/2
					local r=math.max(d,(g.w+hull+31)/math.sin(half))
					local x,y=g.x+r*math.cos(mid),g.y+r*math.sin(mid)
					if (x-hx)^2+(y-hy)^2<=650^2 then add(x,y,940) end
				elseif not g.pair and half>0.08 then
					local clear=g.w+hull+18
					local r=math.max(d,(clear+36)/math.sin(half))
					if pri.pugna_warning then r=math.max(r,pri.r+hull+54) end
					local mid=(a+b)/2
					local bearing=math.atan(dy,dx)
					local delta=math.atan(math.sin(bearing-mid),math.cos(bearing-mid))
					local slack=math.max(0,(b-a)/2-math.asin((clear+34)/r))
					local near=mid+math.max(-slack,math.min(slack,delta))
					for _,angle in ipairs({mid,near}) do
						local x,y=g.x+r*math.cos(angle),g.y+r*math.sin(angle)
						if (x-hx)^2+(y-hy)^2<=700^2 then
							add(x,y,880)
							add(x+240*math.cos(angle),y+240*math.sin(angle),320)
						end
					end
				end
			end
		end
	end
end

local function pugna_margin(x,y,t,hull)
	local gap=45
	for _,h in ipairs(HAZ.active_list()) do
		if h.pugna_ray then
			local dx,dy=x-h.x,y-h.y
			local front=math.max(0,t-h.t0-0.16)*h.spd
			local along=dx*h.ux+dy*h.uy
			if along>=front-310 and along<=h.dist+310 then
				local back=math.max(0,front-along)
				local side=dx*h.uy-dy*h.ux
				gap=math.min(gap,math.sqrt(side*side+back*back)-h.w-hull-18)
			end
		end
	end
	return gap
end

local WHEEL_HORIZON = 3.30

local function wheel_intersections(add,lanes,hx,hy,t,ux,uy,mid,half_w)
	local bx,by=hx-uy*mid,hy+ux*mid
	local nx,ny,den
	local offsets={}
	for _,h in ipairs(lanes) do
		local cross=uy*h.ux-ux*h.uy
		if math.abs(cross)>0.42 then
			local eta=((bx-h.x)*h.ux+(by-h.y)*h.uy)/h.spd+h.t0-t
			if eta>-0.10 and eta<WHEEL_HORIZON then
				if not nx then nx,ny,den=-h.uy,h.ux,cross end
				if math.abs(h.ux*ny-h.uy*nx)>0.995 then
					offsets[#offsets+1]=(h.x-bx)*nx+(h.y-by)*ny
				end
			end
		end
	end
	table.sort(offsets)
	for i=2,#offsets do
		local along=(offsets[i]+offsets[i-1])/(2*den)
		if offsets[i]-offsets[i-1]>=2*(half_w-HAZ.WHEEL_PAD) and along^2+mid^2<=480^2 then
			add(bx+ux*along,by+uy*along,650)
		end
	end
end

local function build_candidates(hx, hy, hull, q, ctx, spot_sz, t, tether_anchor, lanes, ms)
	local cands = {}
	local n = 0
	local function add(x, y, tag_bonus, is_commit)
		n = n + 1
		cands[n] = {x = x, y = y, bonus = tag_bonus or 0, is_commit = is_commit == true}
	end

	if D.commit then
		local cdx, cdy = D.commit.x - hx, D.commit.y - hy
		if cdx * cdx + cdy * cdy >= 14 * 14 then
			add(D.commit.x, D.commit.y, 460, true)
		end
	end

	if tether_anchor then
		add(tether_anchor.x, tether_anchor.y, 180)
		for i = 1, 8 do
			local k = (i - 1) * 3 + 1
			add(tether_anchor.x + RAY_COS[k] * 135, tether_anchor.y + RAY_SIN[k] * 135, 160)
			add(tether_anchor.x + RAY_COS[k] * 260, tether_anchor.y + RAY_SIN[k] * 260, 120)
		end
	end

	local pri = q.primary
	if pri and (pri.pugna_ray or pri.pugna_warning) then pugna_gaps(add,hx,hy,hull,t,pri) end
	local d_out = math.max(64, (q.max_dout or 120) + 40)

	if q.spread then
		local r = math.max(70,q.spread + 24)
		for i=1,RAY_N do add(hx+RAY_COS[i]*r,hy+RAY_SIN[i]*r,100) end
	end
	local sz = spot_sz or q.safe_zone

	if sz and sz.x and sz.y then
		local lx, ly, sr = spotlight_lead(sz)
		if sz.steady and ms and t - sz.steady > 0.09 and not pri and not q.outside_safe then
			local speed = math.sqrt(sz.vx ^ 2 + sz.vy ^ 2)
			if speed >= ms - 5 and speed > 1 and (hx - sz.x) * sz.vx + (hy - sz.y) * sz.vy < -speed * 40 then
				local dt = math.min(0.42, sr * 0.66 / speed)
				add(sz.x + sz.vx * dt, sz.y + sz.vy * dt, 1470)
			end
		end
		add(lx, ly, 960)
		add(sz.x, sz.y, 820)
		for i = 1, 8 do
			local k = (i - 1) * 3 + 1
			add(lx + RAY_COS[k] * sr * 0.28, ly + RAY_SIN[k] * sr * 0.28, 420)
			add(lx + RAY_COS[k] * sr * 0.62, ly + RAY_SIN[k] * sr * 0.62, 140)
		end

		if q.outside_safe then
			local angle=math.atan(ly-hy,lx-hx)
			for _,turn in ipairs({0.65,-0.65,1.10,-1.10,1.48,-1.48}) do
				for _,step in ipairs({115,210}) do
					add(hx+step*math.cos(angle+turn),hy+step*math.sin(angle+turn),-250)
				end
			end
		end
		if pri and pri.sh == "capsule" and pri.ux then
			local px, py = -pri.uy, pri.ux
			for _, r in ipairs({d_out, d_out + 85}) do
				for _, s in ipairs({1, -1}) do
					local cx, cy = hx + px * r * s, hy + py * r * s
					local sdx, sdy = cx - lx, cy - ly
					local sd = math.sqrt(sdx * sdx + sdy * sdy)
					if sd > sr then
						cx = lx + (sdx / sd) * sr
						cy = ly + (sdy / sd) * sr
					end
					add(cx, cy, 420)
				end
			end
		end
		return cands
	end

	if pri and pri.sh == "capsule" and pri.ux and pri.x then
		local ux, uy = pri.ux, pri.uy
		local px, py = -uy, ux
		local along = (hx-pri.x)*ux+(hy-pri.y)*uy
		local half_w = HAZ.line_radius(pri,along) + hull + (pri.wheel and HAZ.WHEEL_PAD or 20)
		local perp_s = (hx - pri.x) * px + (hy - pri.y) * py
		local near_s = (perp_s >= 0) and 1 or -1
		local abs_p = math.abs(perp_s)
		local d_near = math.max(56, (half_w - abs_p) + 38)
		local d_far  = math.max(64, (half_w + abs_p) + 38)

		for _, extra in ipairs({0, 95, 195}) do
			local rn = d_near + extra
			add(hx + px * near_s * rn, hy + py * near_s * rn, 320 - extra * 0.4)
			add(hx + (px * near_s * 0.92 + ux * 0.38) * rn, hy + (py * near_s * 0.92 + uy * 0.38) * rn, 200 - extra * 0.3)
			add(hx + (px * near_s * 0.92 - ux * 0.38) * rn, hy + (py * near_s * 0.92 - uy * 0.38) * rn, 200 - extra * 0.3)
		end

		for _, extra in ipairs({0, 100}) do
			local rf = d_far + extra
			add(hx - px * near_s * rf, hy - py * near_s * rf, 180)
			add(hx + (-px * near_s * 0.92 - ux * 0.38) * rf, hy + (-py * near_s * 0.92 - uy * 0.38) * rf, 110)
		end
		if pri.wheel then

			local left,right = -math.huge,math.huge
			for _,h in ipairs(HAZ.active_list()) do
				if h ~= pri and h.wheel and h.sh == "capsule" and h.x then
					local dot = ux*h.ux+uy*h.uy
					if math.abs(dot) > 0.45 then
						local offset = ((h.y-hy)*h.ux-(h.x-hx)*h.uy)/dot
						local along = (hx+px*offset-h.x)*h.ux+(hy+py*offset-h.y)*h.uy
						local eta = along/h.spd-(t-h.t0)
						if eta >= 0 and eta <= 1.6 then
							local span = (h.w+hull+HAZ.WHEEL_PAD)/math.abs(dot)
							if offset < -perp_s then left = math.max(left,offset+span)
							else right = math.min(right,offset-span) end
						end
					end
				end
			end
			for _,mid in ipairs({(left-perp_s-half_w)/2,(right-perp_s+half_w)/2}) do
				if math.abs(mid) <= 400 and math.abs(mid+perp_s) > half_w-HAZ.WHEEL_PAD then
					add(hx+px*mid,hy+py*mid,360)
				end
			end

			local offsets = {}
			for _,h in ipairs(lanes) do
				local dot = ux*h.ux+uy*h.uy
				if math.abs(dot)>0.99 then
					local off = ((h.y-hy)*h.ux-(h.x-hx)*h.uy)/dot
					local eta = ((hx-h.x)*h.ux+(hy-h.y)*h.uy)/h.spd+h.t0-t
					if eta > -0.10 and eta < WHEEL_HORIZON then offsets[#offsets+1] = off end
				end
			end
			table.sort(offsets)
			for i=2,#offsets do
				local mid = (offsets[i]+offsets[i-1])/2
				if math.abs(mid)<=540 and offsets[i]-offsets[i-1]>=2*(half_w-HAZ.WHEEL_PAD) then
					add(hx+px*mid,hy+py*mid,480)
					if math.abs(mid)<=360 then wheel_intersections(add,lanes,hx,hy,t,ux,uy,mid,half_w) end
				end
			end

			local dense = (q.wheel_count or 0) >= 16
			for i=1,RAY_N do
				local x,y = RAY_COS[i],RAY_SIN[i]
				if dense then
					if i%2 == 1 then add(hx+x*165,hy+y*165,55) end
					add(hx+x*315,hy+y*315,35)
					if i%2 == 0 then add(hx+x*425,hy+y*425,15) end
				else
					add(hx+x*86,hy+y*86,55)
					add(hx+x*178,hy+y*178,85)
					if i%2 == 0 then add(hx+x*265,hy+y*265,70) end
					if i%2 == 1 then add(hx+x*355,hy+y*355,45) end
					if i%3 == 0 then add(hx+x*440,hy+y*440,20) end
				end
			end

			if pri.ax and pri.ay then
				local adx, ady = pri.ax - hx, pri.ay - hy
				local al = math.sqrt(adx * adx + ady * ady)
				if al > 160 then
					local aux, auy = adx / al, ady / al
					add(hx + aux * math.min(al, 220), hy + auy * math.min(al, 220), 95)
					add(hx + aux * math.min(al, 360), hy + auy * math.min(al, 360), 80)
					add(hx + aux * math.min(al, 480), hy + auy * math.min(al, 480), 55)
				end
			end
			return cands
		end

		local r_ov = math.min(460, d_near + 120)
		for i = 1, 12 do
			local k = i * 2 - 1
			add(hx + RAY_COS[k] * r_ov, hy + RAY_SIN[k] * r_ov, 40)
		end
		return cands
	end

	if pri and pri.roshan and pri.x and pri.y then
		local dx,dy=hx-pri.x,hy-pri.y
		local r=(pri.r or 0)+hull+38
		local a=math.atan(dy,dx)
		for _,off in ipairs({0,0.42,-0.42,0.85,-0.85,1.30,-1.30}) do
			add(pri.x+r*math.cos(a+off),pri.y+r*math.sin(a+off),380-math.abs(off)*140)
		end
		if ctx and ctx.exit_x and ctx.exit_y then
			local ex,ey=ctx.exit_x-hx,ctx.exit_y-hy
			local el=math.sqrt(ex*ex+ey*ey)
			if el>8 then
				for _,d in ipairs({220,380,560}) do
					if d<el then add(hx+ex/el*d,hy+ey/el*d,460) end
				end
				if el<=700 then add(ctx.exit_x,ctx.exit_y,520) end
			end
		end
	end
	if pri and pri.bounce and pri.sh == "moving_unit" then
		local speed = math.sqrt(pri.vx^2+pri.vy^2)
		if speed > 50 then
			local nx,ny = -pri.vy/speed,pri.vx/speed
			local offset = (hx-pri.x)*nx+(hy-pri.y)*ny
			for _,side in ipairs({1,-1}) do
				local travel = side*(pri.r+hull+42)-offset
				add(hx+nx*travel,hy+ny*travel,430)
			end
		end
	end
	local overlap_circles = 0
	if pri and (pri.sh == "circle" or pri.sh == "zone" or pri.sh == "wheel_proj") and pri.x and pri.y then
		local r_exit = (pri.sh == "wheel_proj") and 250 or ((pri.r or 240) + hull + 38)
		local dx, dy = hx - pri.x, hy - pri.y
		local dl = math.sqrt(dx * dx + dy * dy)
		if pri.pugna_warning and dl>8 then

			local rr=math.max(r_exit,(205+hull+18+36)/math.sin(math.pi/10))
			for _,off in ipairs({0,0.28,-0.28,0.55,-0.55}) do
				local a=math.atan(dy,dx)+off
				add(pri.x+rr*math.cos(a),pri.y+rr*math.sin(a),980-math.abs(off)*320)
			end
		end
		if pri.break_tether then

			local base_a = (dl > 8) and math.atan(dy, dx) or 0
			for _, ang_off in ipairs({0, 0.42, -0.42, 0.85, -0.85, 1.30, -1.30}) do
				local a = base_a + ang_off
				local ca, sa = math.cos(a), math.sin(a)
				local pen = math.abs(ang_off) * 140
				add(hx + ca * 240, hy + sa * 240, 260 - pen)
				add(hx + ca * 400, hy + sa * 400, 360 - pen)
				add(hx + ca * 560, hy + sa * 560, 420 - pen)
			end
		end
		if pri.sh ~= "wheel_proj" and dl > r_exit - 48 then
			r_exit = dl + 48
		end
		if dl > 8 then
			local ux, uy = dx / dl, dy / dl

			add(pri.x + ux * r_exit, pri.y + uy * r_exit, 380)
			add(pri.x + ux * (r_exit + 95), pri.y + uy * (r_exit + 95), 260)
		end

		for i = 1, 16 do
			local a = ((i - 1) / 16) * math.pi * 2
			add(pri.x + math.cos(a) * r_exit, pri.y + math.sin(a) * r_exit, 140)
		end

		if pri.sh == "wheel_proj" then
			for i = 1, RAY_N do
				local rx, ry = RAY_COS[i], RAY_SIN[i]
				add(hx + rx * 175, hy + ry * 175, 70)
				if (i % 2) == 0 then add(hx + rx * 285, hy + ry * 285, 65) end
				if (i % 2) == 1 then add(hx + rx * 395, hy + ry * 395, 45) end
			end
			if pri.ax and pri.ay then
				local adx, ady = pri.ax - hx, pri.ay - hy
				local al = math.sqrt(adx * adx + ady * ady)
				if al > 140 then
					local aux, auy = adx / al, ady / al
					add(hx + aux * math.min(al, 240), hy + auy * math.min(al, 240), 110)
					add(hx + aux * math.min(al, 390), hy + auy * math.min(al, 390), 90)
				end
			end
		end

		if pri.sh == "circle" then
			local rep_x, rep_y = (dl > 1 and dx / dl or 0), (dl > 1 and dy / dl or 0)
			local hlist = HAZ.active_list()
			for i = 1, #hlist do
				local h2 = hlist[i]
				if h2 ~= pri and h2.sh == "circle" and h2.x and h2.y and h2.t >= TIER_HEAVY then
					local cdx, cdy = h2.x - pri.x, h2.y - pri.y
					local cd = math.sqrt(cdx * cdx + cdy * cdy)
					local r2_exit = (h2.r or 240) + hull + 44
					if cd > 20 and cd < (r_exit + r2_exit + 180) then
						overlap_circles = overlap_circles + 1
						local nx, ny = -cdy / cd, cdx / cd
						local mx, my = (pri.x + h2.x) * 0.5, (pri.y + h2.y) * 0.5
						if pri.nether_pre and h2.nether_pre then

							for _,pad in ipairs({6,32}) do
								local r1,r2=pri.r+hull+pad,h2.r+hull+pad
								local along=(r1*r1-r2*r2+cd*cd)/(2*cd)
								local height=math.sqrt(math.max(0,r1*r1-along*along))
								local x,y=pri.x+cdx*along/cd,pri.y+cdy*along/cd
								if height>0 then
									add(x+nx*height,y+ny*height,180+pad*6)
									add(x-nx*height,y-ny*height,180+pad*6)
								end
							end
						end
						local h_off = math.max(r_exit, r2_exit) + 32
						add(mx + nx * h_off, my + ny * h_off, 340)
						add(mx - nx * h_off, my - ny * h_off, 340)
						add(mx + nx * (h_off + 115), my + ny * (h_off + 115), 240)
						add(mx - nx * (h_off + 115), my - ny * (h_off + 115), 240)

						local hdx, hdy = hx - h2.x, hy - h2.y
						local hd = math.sqrt(hdx * hdx + hdy * hdy)
						if hd > 1 and hd < r2_exit + 160 then
							rep_x = rep_x + hdx / hd
							rep_y = rep_y + hdy / hd
						end
					end
				end
			end
			if overlap_circles > 0 then
				local rl = math.sqrt(rep_x * rep_x + rep_y * rep_y)
				if rl > 0.15 then
					local rux, ruy = rep_x / rl, rep_y / rl
					add(hx + rux * 260, hy + ruy * 260, 290)
					add(hx + rux * 410, hy + ruy * 410, 250)
					add(hx + rux * 540, hy + ruy * 540, 190)
				end
			end
		end
	end

	if pri and pri.sh == "cone" and pri.x then
		local dx, dy = hx - pri.x, hy - pri.y
		local dl = math.max(120, math.sqrt(dx * dx + dy * dy))
		local base_a = math.atan(dy, dx)
		local ha = (pri.ang or 0.65) + 0.36
		for _, side in ipairs({1, -1}) do
			for _, mult in ipairs({1.0, 1.35}) do
				local a = base_a + side * ha * mult
				add(pri.x + math.cos(a) * dl, pri.y + math.sin(a) * dl, 280)
				add(pri.x + math.cos(a) * math.max(160, dl - 70), pri.y + math.sin(a) * math.max(160, dl - 70), 220)
			end
		end
	end

	if pri and pri.sh == "donut" and pri.x then
		local dx, dy = hx - pri.x, hy - pri.y
		local dl = math.max(1, math.sqrt(dx * dx + dy * dy))
		local ux, uy = dx / dl, dy / dl
		if pri.elite then
			local radius = pri.r + hull + 26
			add(pri.x + ux * radius, pri.y + uy * radius, 1800)
		else
			add(hx - ux * (d_out + 75), hy - uy * (d_out + 75), 260)
		end
		add(hx + ux * (d_out + 95), hy + uy * (d_out + 95), 140)
	end

	local r1 = math.max(64, math.min(540, d_out))
	local r2 = math.min(680, r1 + 130)
	local r3 = overlap_circles > 0 and math.min(720, math.max(r2 + 160, 440)) or nil
	for i = 1, RAY_N do
		local cx, sy = RAY_COS[i], RAY_SIN[i]
		add(hx + cx * r1, hy + sy * r1, 60)
		if (i % 2) == 1 then
			add(hx + cx * r2, hy + sy * r2, 0)
		end
		if r3 and (i % 2) == 0 then
			add(hx + cx * r3, hy + sy * r3, -10)
		end
	end
	return cands
end

local function remaining_delay(turn, lag, t)
	local c = D.commit
	if not (c and c.wheel and c.sent and c.progress and c.hero and last_move_x and not last_hold)
		or (last_move_x-c.x)^2+(last_move_y-c.y)^2 >= 18^2 or t-last_move_t > 0.75 or not NPC.IsRunning(c.hero) then return turn,lag end
	local p = Entity.GetAbsOrigin(c.hero)
	local fx,fy = hero_forward(c.hero)
	local dx,dy = c.x-p.x,c.y-p.y
	if not fx or dx*fx+dy*fy < 0.92*math.sqrt(dx*dx+dy*dy) then return turn,lag end
	local elapsed = math.max(0,t-(last_move_t))
	return math.max(0,turn-elapsed),math.min(lag,math.max(0.06,turn+lag-elapsed))
end

local function volley_window(q)
	if q.primary and q.primary.wheel then return math.min(HAZ.WHEEL_LOOK, math.max(1.10, q.min_tti + 0.60)) end
end
local function wheel_phase(ctx)
	local name=tostring((ctx and ctx.encounter) or shared.run_stage)
	if name:find("cogliacci_transformed",1,true) then return 2 end
	if name:find("cogliacci",1,true) then return 1 end
end

local function collect_wheels(t)
	local flying, spawning, ax, ay = {}, {}, nil, nil
	local list = HAZ.active_list()
	for i = 1, #list do
		local h = list[i]
		if h.wheel and h.x and h.y then
			if not ax and h.ax and h.ay then ax, ay = h.ax, h.ay end
			if h.sh == "capsule" and h.vx and h.vy and (h.spd or 0) > 100 then
				flying[#flying + 1] = h
			elseif h.sh == "wheel_proj" or h.sh == "circle" then
				spawning[#spawning + 1] = h
				local guess = HAZ.wheel_forecast(h,t)
				if guess then flying[#flying+1] = guess end
			end
		end
	end
	return flying, spawning, ax, ay
end

local function wheel_future_risk(cx,cy,t_arrive,t_now,hull,flying,spawning,ax,ay,hx,hy,turn,lag)
	local risk,primary,peak = 0,nil,0
	for i = 1, #flying do
		local w = flying[i]
		local begin = math.max(t_arrive,w.t0)
		local dt0 = begin-w.t0
		local spd = w.spd
		local rem = math.min(WHEEL_HORIZON-(begin-t_now),w.dist/spd-dt0)
		if hx and w.predicted and HAZ.forecast_crossing(w,hx,hy,cx-hx,cy-hy,t_now,turn,t_arrive-t_now-turn,hull,lag) then
			risk = risk+3200
		end
		if rem > 0 then
			local wx = w.x + w.vx * dt0
			local wy = w.y + w.vy * dt0
			local rx, ry = cx - wx, cy - wy
			local u = (rx * w.vx + ry * w.vy) / (spd * spd)
			if u < 0 then u = 0 elseif u > rem then u = rem end
			local dx, dy = rx - w.vx * u, ry - w.vy * u
			local d2 = dx * dx + dy * dy

			local r_safe = (w.w or 70) + hull + HAZ.WHEEL_PAD + 10
			if d2 < r_safe * r_safe then
				local eta = begin-t_arrive+u
				local pen = (1-math.sqrt(d2)/r_safe)*(1150/math.max(0.28,eta))
				if w.predicted then pen = pen*0.85 end
				if pen > peak then primary,peak = w,pen end
				risk = risk+pen
			end
		end
	end
	for i = 1, #spawning do
		local sw = spawning[i]
		local dx, dy = cx - sw.x, cy - sw.y
		local d2 = dx * dx + dy * dy
		if d2 < 340 * 340 then
			risk = risk + (340 - math.sqrt(d2)) * 9.5
		end
	end
	if (#spawning > 0 or #flying > 0) and ax and ay then
		local dc = math.sqrt((cx - ax) ^ 2 + (cy - ay) ^ 2)
		if dc > 540 then
			risk = risk + (dc - 540) * 1.15
		end
	end
	return risk,primary
end

local function stall_lane(hx,hy,dx,dy,dist,t)
	if dist <= 20 then return false,false end
	local back = false
	for i=1,#stall_dirs do
		local s = stall_dirs[i]
		if t < s.until_t then
			local ax,ay = s.x-hx,s.y-hy
			if ax*ax+ay*ay <= 115*115 then
				if dx*s.ux+dy*s.uy > 0.55*dist then return true,false end
			else
				local along = ax*dx+ay*dy
				if along > 0 then
					local f = math.min(1,along/(dist*dist))
					local rx,ry = ax-f*dx,ay-f*dy
					if rx*rx+ry*ry <= 115*115 then back=true end
				end
			end
		end
	end
	return false,back
end

local function find_best_escape(hero, hpos, def, q, filter_fn, ctx, spot_sz)
	local hx, hy, hz_z = hpos.x, hpos.y, hpos.z or 0
	local t = def.gt
	local ms = def.ms
	local w_lag = math.max(WHEEL_DELAY, math.min(0.18, auto_latency() + 0.05))
	local wheels = {lag=w_lag,look=volley_window(q)}
	local flying_w, spawn_w, w_ax, w_ay = collect_wheels(t)
	local has_wheels = (#flying_w > 0) or (#spawn_w > 0)
	local phase=has_wheels and wheel_phase(ctx)
	local center_d=w_ax and math.sqrt((hx-w_ax)^2+(hy-w_ay)^2)
	local enemies, blockers, close_m, tether_anchor, pack_info, enraged_boss = collect_enemies(hero, hpos, def.tethered, t, tick_scan)
	local cands = build_candidates(hx, hy, def.hull, q, ctx, spot_sz, t, tether_anchor, flying_w, ms)
	local tx, ty = ctx and ctx.target_x, ctx and ctx.target_y
	local is_boss = (ctx and ctx.is_boss) == true
	local kiting = (ctx and ctx.kiting) == true
	local kx, ky = ctx and ctx.kite_x, ctx and ctx.kite_y
	local atk_r = (ctx and ctx.attack_range) or (NPC.GetAttackRange and NPC.GetAttackRange(hero)) or 180
	local is_ranged = (NPC.IsRanged and NPC.IsRanged(hero)) == true or atk_r >= 320
	local is_wheel = (q.primary and q.primary.wheel) == true
	local pugna = q.primary and (q.primary.pugna_ray or q.primary.pugna_warning)
	local is_tether_break = (q.primary and q.primary.break_tether) == true
	local tb_x, tb_y, tb_d0 = nil, nil, 0
	if is_tether_break and q.primary.x and q.primary.y then
		tb_x, tb_y = q.primary.x, q.primary.y
		tb_d0 = math.sqrt((hx - tb_x)^2 + (hy - tb_y)^2)
	end
	local multi_whip = false
	if q.primary and q.primary.label and q.primary.label:find("whip_aoe", 1, true) then
		local wc = 0
		local hlist = HAZ.active_list()
		for i = 1, #hlist do
			local h = hlist[i]
			if h.label and h.label:find("whip_aoe", 1, true) then wc = wc + 1 end
		end
		multi_whip = (wc >= 2)
	end
	local anti_clump = q.anti_clump or 0
	local enr_allies = nil
	if enraged_boss and anti_clump == 0 then
		enr_allies = ally_positions(hero)
	end
	local best_rank = -1
	local clock_now = os.clock()

	local cur_ux, cur_uy = nil, nil
	if D.commit then
		local hdx, hdy = D.commit.x - hx, D.commit.y - hy
		local hl = math.sqrt(hdx * hdx + hdy * hdy)
		if hl > 16 then cur_ux, cur_uy = hdx / hl, hdy / hl end
	elseif NPC.IsRunning and NPC.IsRunning(hero) then
		cur_ux, cur_uy = hero_forward(hero)
	end

	local best, best_sc, best_t_reach = nil, -math.huge, 99
	local outward
	local compare_back = #stall_dirs>0 and not (spot_sz or has_wheels or def.tethered
		or is_tether_break or pugna or q.spread or q.outside_safe or (ctx and ctx.rush_door))
	for i = 1, #cands do
		local c = cands[i]
		local cx, cy = c.x, c.y
		local in_leash = true
		if tether_anchor then
			local adx, ady = cx - tether_anchor.x, cy - tether_anchor.y
			if adx * adx + ady * ady > tether_anchor.r * tether_anchor.r then
				in_leash = false
			end
		end
		local dest_ok, line_clear = false, false
		if in_leash then
			dest_ok, line_clear = check_walkable(hx, hy, cx, cy, hz_z)
		end
		if dest_ok and line_clear and not segment_bodyblocked(hx,hy,cx,cy,def.hull,blockers) then
			local dx, dy = cx - hx, cy - hy
			local dist = math.sqrt(dx * dx + dy * dy)

			if not ((q.danger > 0 or q.outside_safe) and not is_wheel and not spot_sz and dist < 10) then
			local ft = face_time(hero, cx, cy, hz_z)
				wheels.lag = w_lag
				if c.is_commit and is_wheel then ft,wheels.lag=remaining_delay(ft,w_lag,clock_now) end
			local t_reach = dist / ms + ft
			wheels.safe_only = best_rank == 3
			local seg = HAZ.eval_segment(hx,hy,cx,cy,t,ms,filter_fn,ft,wheels)

			local bonus = c.bonus
			if (q.danger > 0 or q.outside_safe) and not is_wheel and not spot_sz and not c.is_commit and dist < 32 then
				bonus = bonus - 550
			end
			if c.is_commit and (seg.outside_safe or (seg.end_danger > 0 and (seg.end_tti or 0) <= 0.45)) then
				bonus = 0
			end

			local strictly_safe = seg.end_danger == 0 and not seg.outside_safe and not seg.imminent_mid
			local rank = strictly_safe and 3 or (seg.outside_safe and 0 or (seg.end_danger > 0 and 1 or 2))
			local reach_w = pugna and 750 or (spot_sz and q.danger <= 0) and 150 or (is_tether_break and 320 or ((is_wheel or has_wheels) and 520 or (multi_whip and 950 or 1850)))
			local sc = bonus - t_reach*reach_w - seg.exposure*2000
			if seg.blast_slack then

				sc=sc+math.min(0.28,seg.blast_slack)*3600
			end
			if seg.blast_hit and not seg.outside_safe and seg.first_hit and seg.first_hit.nether_pre then

				rank=2
				sc=sc+math.min(1.6,seg.min_tti)*6500
			end
			if q.primary and q.primary.open_wounds then

				sc=sc-ft*3800-seg.exposure*2400
			end
			if seg.pie_slack then
				sc=sc+math.min(0.35,seg.pie_slack)*2600
				if seg.pie_slack<0 then sc=sc-6500 end
			end
			if pugna then
				sc = sc + 32*pugna_margin(cx,cy,t+t_reach,def.hull)
				if not strictly_safe and not seg.outside_safe and seg.first_hit and seg.first_hit.pugna_ray then

					rank = 2
					local gap=HAZ.pugna_step_gap(hx,hy,dx,dy,t,ft,dist/ms,def.hull,w_lag)
					sc = sc + math.min(1.6,seg.min_tti)*8000 + math.min(35,gap)*260
					if cur_ux and dist>10 then sc=sc+1800*(dx*cur_ux+dy*cur_uy)/dist end
					if seg.min_tti < t_reach then sc = sc-3200 end
				end
			end
			if is_tether_break and tb_x then

				local d_tb = math.sqrt((cx - tb_x)^2 + (cy - tb_y)^2)
				sc = sc + (d_tb - tb_d0) * 8.5
			end
			if cur_ux and cur_uy and dist > 24 and not spot_sz and not c.is_commit then
				local dot_h = (dx * cur_ux + dy * cur_uy) / dist

				local expanding = D.commit and D.commit.progress and q.primary and
					(q.primary.label=="gaoler_shock" or q.primary.label=="razor_plasmafield")
					and D.commit.source==(q.primary.id or q.primary)
				sc = sc + dot_h * (expanding and 720 or 220)
			end

			if spot_sz and spot_sz.x and spot_sz.y then
				local slx, sly = spotlight_lead(spot_sz)
				local dc = math.sqrt((cx - slx)^2 + (cy - sly)^2)
				sc = sc - dc * 4.5
			end
			if seg.wheel_hits then

				if not seg.outside_safe and not seg.other_hit and seg.wheel_gap and seg.wheel_gap > -HAZ.WHEEL_PAD then
					rank = 2.5
				else
					if not seg.other_hit and not seg.outside_safe then

						rank = 2
						sc = sc + math.min(1.6,seg.min_tti)*18000
					end
					sc = sc - seg.wheel_hits*1600
				end
			end

			if seg.wheel_gap then sc = sc - (HAZ.WHEEL_GAP-seg.wheel_gap)*(rank == 2.5 and 240 or 65) end
			if has_wheels and rank == 3 then
				sc = sc - wheel_future_risk(cx,cy,t+t_reach,t,def.hull,flying_w,spawn_w,w_ax,w_ay,hx,hy,ft,wheels.lag)

				if not spot_sz and not (ctx and ctx.exit_x) then
					if phase==1 then sc=sc-math.max(0,dist-180)*4 end
					if center_d and center_d<=3600 then
						local dc=math.sqrt((cx-w_ax)^2+(cy-w_ay)^2)
						if phase==2 then
							local gain=math.max(0,center_d-360)-math.max(0,dc-360)
							sc=sc+math.min(380,gain)*4.2
						else
							sc=sc-math.max(0,dc-540)*1.15
						end
					end
				end
			end
			if seg.wheel_hits and not seg.other_hit and not seg.outside_safe and best_rank < 3 then

				if rank < 2.5 then
					local f = math.min(1,0.65/math.max(0.01,t_reach))
					local step = HAZ.eval_segment(hx,hy,hx+dx*f,hy+dy*f,t,ms,filter_fn,ft,{lag=wheels.lag,look=0.65})
					if step.wheel_gap then
						sc = sc - math.max(0,12-step.wheel_gap)*320
						if step.wheel_gap < -12 then rank = math.min(rank,1.9) end
					end
				end
				if cur_ux and dist > 24 then
					sc = sc + (dx*cur_ux+dy*cur_uy)/dist*1800
				end
			end
			if rank < 2.5 then
				sc = sc - seg.max_danger*1200 - seg.end_danger*1500 + math.min(1,seg.min_tti)*650
			end

			local crowd_pen = creep_crowd_penalty(cx, cy, hx, hy, enemies, is_ranged, def.hp_frac, pack_info, kiting, is_boss)

			if is_wheel then crowd_pen=math.max(-520,math.min(0,crowd_pen)) end
			sc = sc + crowd_pen

			if enr_allies and #enr_allies > 0 and not spot_sz then
				local ad_e = nearest_ally_dist(enr_allies, cx, cy)
				if ad_e < 360 then sc = sc - (360 - ad_e) * 2.2 end
			end

			if ctx and ctx.exit_x and ctx.exit_y and not is_wheel then
				local d_ex0 = math.sqrt((hx - ctx.exit_x)^2 + (hy - ctx.exit_y)^2)
				local d_ex1 = math.sqrt((cx - ctx.exit_x)^2 + (cy - ctx.exit_y)^2)
				local ex_k = (q.primary and q.primary.roshan) and 2 or 1
				sc = sc + math.max(-600 * ex_k, math.min(600 * ex_k, (d_ex0 - d_ex1) * 2.2 * ex_k))
			end

			if kiting and kx and ky and not is_wheel and not spot_sz then
				local dk0 = math.sqrt((hx - kx)^2 + (hy - ky)^2)
				local dk1 = math.sqrt((cx - kx)^2 + (cy - ky)^2)
				sc = sc + math.max(-420, math.min(420, (dk0 - dk1) * 1.9))
			end

			if tx and ty and not spot_sz then
				local dtx, dty = cx - tx, cy - ty
				local dt = math.sqrt(dtx * dtx + dty * dty)

				local suppress_pull = pugna or (q.primary and (q.primary.nether_pre or q.primary.open_wounds)) or kiting or (enraged_boss ~= nil) or is_wheel or has_wheels or is_tether_break
					or (not is_boss and is_ranged and ((close_m or 0) >= 1 or (pack_info and pack_info.has_heavy)))
				if not suppress_pull then
					local uptime = dt <= atk_r-20 and 700 or -math.min(700,(dt-atk_r)*1.3)
					local up_scale = is_boss and (multi_whip and 0.25 or 1.0) or 0.35

					if crowd_pen < -180 and uptime > 0 then uptime = 0 end
					sc = sc + uptime * up_scale * (spot_sz and 0.20 or 1)
				end

				local min_r_stand = enraged_boss and 580 or (is_boss and 300 or 320)
				if is_ranged and dt < min_r_stand then
					sc = sc - (min_r_stand - dt) * 4.8
				end
			end

			local blocked,back = stall_lane(hx,hy,dx,dy,dist,clock_now)
			if blocked then

				sc = sc - 4200
				rank = rank == 3 and 2.75 or math.min(rank,1.5)
			end

			if def.tethered and not tether_anchor and dist > math.max(150, ms * 1.25) then
				sc = sc - (dist - math.max(150, ms * 1.25)) * 12
			end
			if strictly_safe and blockers then
				sc = sc - crossing_cost(blockers, hx, hy, dx, dy, dist / ms, ft + w_lag, def.hull)
			end

			if anti_clump > 0 then
				local f = math.max(0,math.min(1,(q.track_tti-ft)/math.max(0.001,dist/ms)))
				local ad = nearest_ally_dist(q.allies, hx+dx*f, hy+dy*f)
				if ad < anti_clump then sc = sc - (anti_clump - ad) * 14 end
			end

			if rank > best_rank or (rank == best_rank and sc > best_sc) or compare_back then
				sc = sc + dead_end_penalty(cx, cy, hz_z)
			end
			local wins = rank > best_rank or (rank == best_rank and sc > best_sc)
			local safe = strictly_safe and not blocked and (not seg.pie_slack or seg.pie_slack>=0)
			local keep = compare_back and rank==3 and safe and not back and (not outward or sc>outward.sc)
			if wins or keep then
				local pt = {x=cx,y=cy,z=hz_z,safe=safe,t_reach=t_reach,sc=sc,
					blocked=blocked,back=back,exposure=seg.exposure,crowd=crowd_pen}
				if wins then best_rank,best_sc,best_t_reach,best=rank,sc,t_reach,pt end
				if keep then outward=pt end
			end
			end
		end
	end
	if best and best.back and outward and outward.t_reach<=best.t_reach+1e-6
		and outward.exposure<=best.exposure+1e-6 and outward.crowd>=best.crowd then
		best,best_t_reach=outward,outward.t_reach
	end

	local pri = q.primary
	if best_rank < 3 and pri and (pri.sh == "circle" or pri.sh == "zone")
		and not has_wheels and not spot_sz and not def.tethered and not q.spread
		and pri.x and pri.y and q.count == 1 and (hx-pri.x)^2+(hy-pri.y)^2 < ((pri.r or 200)+def.hull)^2 then
		local shortest = math.huge
		local radius = (pri.r or 200) + def.hull + 38
		for i=1,RAY_N,2 do
			local ax,ay = hx+RAY_COS[i]*96, hy+RAY_SIN[i]*96
			local ok, clear = check_walkable(hx,hy,ax,ay,hz_z)
			if stall_lane(hx,hy,ax-hx,ay-hy,96,clock_now) then clear=false end
			if ok and clear and not segment_bodyblocked(hx,hy,ax,ay,def.hull,blockers) then
				local first = 96/ms + face_time(hero,ax,ay,hz_z)
				for j=1,RAY_N,2 do
					local ux,uy = RAY_COS[j],RAY_SIN[j]
					local rx,ry = ax-pri.x,ay-pri.y
					local proj = rx*ux+ry*uy
					local length = math.sqrt(math.max(0,proj*proj+radius*radius-rx*rx-ry*ry))-proj
					local bx,by = ax+ux*length,ay+uy*length
					local dx,dy = bx-ax,by-ay
					local travel = first + 0.12 + math.sqrt(dx*dx+dy*dy)/ms
					if (not pri.nether_pre or travel+w_lag+0.03<q.min_tti) and length > 0 and travel < shortest and dx*RAY_COS[i]+dy*RAY_SIN[i] > -12 then
						local dst,line = check_walkable(ax,ay,bx,by,hz_z)
						if dst and line and not segment_bodyblocked(ax,ay,bx,by,def.hull,blockers) then
							local function other(h,tti) return h ~= pri and filter_fn(h,tti) end
							local a = HAZ.eval_segment(hx,hy,ax,ay,t,ms,other,first-96/ms)
							local b = HAZ.eval_segment(ax,ay,bx,by,t+first,ms,other,0.12)
							if a.max_danger == 0 and b.max_danger == 0 and not a.outside_safe and not b.outside_safe then
								shortest = travel

								best, best_t_reach = {x=ax,y=ay,z=hz_z,safe=false,t_reach=travel,corner=true}, travel
							end
						end
					end
				end
			end
		end
	end
	return best, best_t_reach
end

local function can_cast_ab(ab, mana, t)
	if not (ab and Entity.IsAbility(ab)) then return false end
	local idx = Entity.GetIndex(ab)
	if escape_sent[idx] and t < escape_sent[idx] then return false end
	local ok_c, can = pcall(Ability.IsCastable, ab, mana)
	return ok_c and can == true
end

local function mark_sent(ab, t)
	local idx = Entity.GetIndex(ab)
	escape_sent[idx] = t + 0.45
	last_escape_t = t
end

local forward_escapes = {
	{"item_dc_force_boots","push_length"}, {"item_force_boots","push_length"},
	{"mirana_leap","leap_distance"}, {"mirana_leap_dc","leap_distance"},
	{"slark_pounce","pounce_distance"}, {"slark_pounce_dc","pounce_distance"},
}

local function astral_limits(ab)
	local function read(key,fallback)
		local ok,v=pcall(Ability.GetLevelSpecialValueFor,ab,key)
		return ok and type(v)=="number" and v>0 and v or fallback
	end
	return read("min_travel_distance",200),read("max_travel_distance",800)
end

local function astral_escape(hero,ab,hpos,pos,dist,def,tti)
	local ms=Enum.ModifierState
	if def.tethered or (ms and ms.MODIFIER_STATE_ROOTED and NPC.HasState(hero,ms.MODIFIER_STATE_ROOTED))
		or (ms and ms.MODIFIER_STATE_SILENCED and NPC.HasState(hero,ms.MODIFIER_STATE_SILENCED))
		or (Ability.IsActivated and not Ability.IsActivated(ab)) or (Ability.IsHidden and Ability.IsHidden(ab)) then return end
	local ok,n=pcall(Ability.GetCurrentCharges,ab)
	if ok and n==0 then return end
	local cp=__require("assets.dc_fight").cast_delay(ab,0.2)
	local lo,hi=astral_limits(ab)
	local range=Ability.GetCastRange(ab) or 0
	if range>0 then hi=math.min(hi,range+(NPC.GetCastRangeBonus(hero) or 0)) end
	if dist>hi then return end
	if dist<lo then
		local k=lo/dist
		pos=Vector(hpos.x+(pos.x-hpos.x)*k,hpos.y+(pos.y-hpos.y)*k,hpos.z)
	end
	local delay=cp+face_time(hero,pos.x,pos.y,hpos.z or 0)+auto_latency()
	if tti>0 and delay>=tti then return end
	local land=HAZ.eval_segment(pos.x,pos.y,pos.x,pos.y,def.gt+delay,def.ms)
	if not land.outside_safe and land.end_danger==0 and not (land.imminent_mid or land.guarded or land.other_hit or land.wheel_hits)
		and not D.forecast_veto(pos.x,pos.y,pos.x,pos.y,def.gt+delay,def.ms,def.hull,nil,0,0)
		and check_walkable(hpos.x,hpos.y,pos.x,pos.y,hpos.z or 0) then return pos end
end

local function try_defensive_escape(hero, hpos, def, q, best_pt, items_allowed)
	local t = os.clock()
	if last_escape_t > 0 and t - last_escape_t < 0.20 then return false, nil end
	local pri = q.primary
	if q.precaution_only and pri and pri.precaution then return false, nil end
	local mana = NPC.GetMana(hero) or 0
	local tti = q.min_tti or 0
	if pri and pri.landing and pri.eta then tti = math.max(tti, pri.eta - def.gt) end

	local function cast(ab, fn, target)
		if not can_cast_ab(ab,mana,t) then return false end
		local ok, result
		if target then
			ok, result = pcall(fn,ab,target,false,false,true,DODGER_TAG)
		else
			ok, result = pcall(fn,ab,false,false,true,DODGER_TAG)
		end
		if not ok or result == false then return false end
		mark_sent(ab,t)
		return true
	end

	if best_pt and not q.tracking_soon and tti <= 0.38 then
		local x,y = best_pt.x,best_pt.y
		local dist = math.sqrt((x-hpos.x)^2+(y-hpos.y)^2)
		local landing = HAZ.eval_segment(x,y,x,y,def.gt,def.ms)
		if dist >= 100 and not landing.outside_safe and landing.end_danger == 0 and not landing.imminent_mid then
			local pos = Vector(x,y,best_pt.z)
			for _,nm in ipairs({"item_blink","item_arcane_blink","item_swift_blink","item_overwhelming_blink",
				"void_spirit_astral_step","void_spirit_astral_step_dc","morphling_waveform","morphling_waveform_dc",
				"faceless_void_time_walk","faceless_void_time_walk_dc"}) do
				local item = nm:sub(1,5) == "item_"
				local ab
				if item then if items_allowed then ab = NPC.GetItem(hero,nm,false) end else ab = NPC.GetAbility(hero,nm) end
				if ab and Entity.IsAbility(ab) then
					local dest
					if nm=="void_spirit_astral_step" or nm=="void_spirit_astral_step_dc" then
						dest=astral_escape(hero,ab,hpos,pos,dist,def,tti)
					elseif (Ability.GetCastRange(ab) or 0)>=dist then dest=pos end
					if dest and cast(ab,Ability.CastPosition,dest) then
						__require("assets.dc_fight").note_blink(hero,dest.x,dest.y)
						return true,item and "Blink" or nm
					end
				end
			end
		end
		local fx,fy = hero_forward(hero)
		if fx and dist > 0 and (fx*(x-hpos.x)+fy*(y-hpos.y)) > 0.90*dist then
			for i=1,#forward_escapes do
				local name,key = table.unpack(forward_escapes[i])
				local ab
				if i <= 2 then if items_allowed then ab = NPC.GetItem(hero,name,false) end else ab = NPC.GetAbility(hero,name) end
				if can_cast_ab(ab,mana,t) then
					local ok,d = pcall(Ability.GetLevelSpecialValueFor,ab,key)
					if ok and type(d) == "number" and d > 0 then
						local lx,ly = hpos.x+fx*d,hpos.y+fy*d
						local clear = check_walkable(hpos.x,hpos.y,lx,ly,hpos.z or 0)
						local land = HAZ.eval_segment(lx,ly,lx,ly,def.gt,def.ms)
						if clear and land.end_danger == 0 and not land.outside_safe and not land.imminent_mid
							and cast(ab,Ability.CastNoTarget) then return true,name end
					end
				end
			end
		end
	end
	if tti <= 0.11 and items_allowed and cast(NPC.GetItem(hero,"item_manta",false),Ability.CastNoTarget) then
		return true,"Manta"
	end
	if tti <= 0.18 then
		for _,name in ipairs({"void_spirit_dissimilate","void_spirit_dissimilate_dc"}) do
			if cast(NPC.GetAbility(hero,name),Ability.CastNoTarget) then return true,name end
		end
		if items_allowed and cast(NPC.GetItem(hero,"item_book_of_shadows",false),Ability.CastTarget,hero) then return true,"BookShadows" end
		if items_allowed and cast(NPC.GetItem(hero,"item_wind_waker",false),Ability.CastTarget,hero) then return true,"WindWaker" end
		if pri and pri.dt == "magic" and not pri.bkb and (q.max_tier >= TIER_LETHAL or q.has_cc or def.hp_frac < 0.55)
			and items_allowed and cast(NPC.GetItem(hero,"item_black_king_bar",false),Ability.CastNoTarget) then return true,"BKB" end
		if pri and pri.dt == "phys" and not pri.cc and (q.max_tier >= TIER_LETHAL or def.hp_frac < 0.50)
			and items_allowed and cast(NPC.GetItem(hero,"item_ghost",false),Ability.CastNoTarget) then return true,"Ghost" end
	end
	return false, nil
end

local function humanizer_ready(t)
	if not Humanizer then return true end

	if last_move_defer_t > 0 and (t - last_move_defer_t) >= 0.12 then
		return true
	end
	if Humanizer.OrdersCanBeCastedThisTick then
		local ok, n = pcall(Humanizer.OrdersCanBeCastedThisTick)
		if ok and type(n) == "number" and n <= 0 then return false end
	end
	if Humanizer.IsSafeToCastOrder then
		local ok, safe = pcall(Humanizer.IsSafeToCastOrder)
		if ok and safe == false then return false end
	end
	return true
end

local function issue_dodge_move(hero, pt, hx, hy, why, hold, def, filter_fn)
	local player = Players and Players.GetLocal and Players.GetLocal() or nil
	if not player then return false end
	local t = os.clock()
	local dt = t - last_move_t

	local same_kind = last_hold == (hold == true)
	local running = NPC.IsRunning and NPC.IsRunning(hero) == true
	if last_move_x and same_kind then
		local dx, dy = pt.x - last_move_x, pt.y - last_move_y
		if dx * dx + dy * dy < 18 * 18 then

			local c=D.commit
			local retry=not hold and c and c.sent and not c.retried and
				((not running and c.jump) or (c.watch and pt.safe and not c.progress))
				and t>=c.stall_t+0.14
			local advancing=c and c.watch and c.progress and t-c.stall_t<=0.10
			if dt < ((running or advancing) and 0.75 or 0.30) and not retry then return true end
		elseif dt < 0.095 then

			if hold or not pt.safe then return true end
			local turn = face_time(hero, last_move_x, last_move_y, pt.z or 0)
			local old = HAZ.eval_segment(hx,hy,last_move_x,last_move_y,def.gt,def.ms,filter_fn,turn,WHEEL_ORDER)
			if not old.outside_safe and not old.imminent_mid and old.end_danger == 0 then return true end
		end
	end

	if not humanizer_ready(t) then
		if last_move_defer_t == 0 then last_move_defer_t = t end
		return true
	end
	last_move_defer_t = 0
	local kind = hold and Enum.UnitOrder.DOTA_UNIT_ORDER_HOLD_POSITION or ORDER_MOVE
	local dest = hold and Vector(0,0,0) or Vector(pt.x, pt.y, pt.z or 0)
	local ok, err = pcall(Player.PrepareUnitOrders, player, kind, nil, dest, nil, ISSUER, hero, false, false, false, true, DODGER_TAG)
	if not ok or err == false then
		if Log and Log.Write then Log.Write("[DC-Dodger] PrepareUnitOrders ERR: " .. tostring(err)) end
		return false
	end
	if not hold and D.commit then

		if D.commit.sent then D.commit.retried=true end
		D.commit.sent=true
	end
	D.issued_step = true
	D.step_order, D.step_dest = kind, dest
	last_hold = hold == true
	last_move_t = t
	last_move_x, last_move_y = pt.x, pt.y
	if Log and Log.Write and (t - last_move_log_t >= 0.30) then
		last_move_log_t = t
		local d = (hx and hy) and math.sqrt((pt.x - hx) ^ 2 + (pt.y - hy) ^ 2) or 0
		Log.Write(string.format("[DC-Dodger] STEP (%.0f,%.0f)->(%.0f,%.0f) d=%.0f run=%s why=%s",
			hx or 0, hy or 0, pt.x, pt.y, d, running and "1" or "0", tostring(why or "")))
	end
	return true
end

local function count_nearby_barrage(hx, hy)
	local n = 0
	local list = HAZ.active_list()
	for i = 1, #list do
		local h = list[i]
		if h.barrage and h.x and h.y then
			local dx, dy = h.x - hx, h.y - hy
			if dx * dx + dy * dy <= 850 * 850 then
				n = n + 1
				if n >= 4 then return 4 end
			end
		end
	end
	return n
end

local function wheel_barrage(hx,hy,t,horizon)
	local count=0
	for _,h in ipairs(HAZ.active_list()) do
		if h.wheel and h.x then
			local pending=h.sh=="wheel_proj" and h.t0 and t-h.t0<2.8
			if h.sh=="capsule" and h.spd and h.t0 then
				local front=(hx-h.x)*h.ux+(hy-h.y)*h.uy-(t-h.t0)*h.spd
				pending=front>=-160 and front<=h.spd*(horizon or 2.15)
			end
			if pending then
				count=count+1
				if count>=3 then return true end
			end
		end
	end
	return false
end

function D.forecast_veto(hx,hy,x,y,t,ms,hull,filter,turn,lag)
	local dx,dy=x-hx,y-hy
	for _,h in ipairs(HAZ.active_list()) do
		if h.sh=="wheel_proj" and h.x and h.y then
			local lane=HAZ.wheel_forecast(h,t)
			if lane and (not filter or filter(lane,lane.t0-t)) and HAZ.forecast_crossing(lane,hx,hy,dx,dy,
				t,turn,math.sqrt(dx*dx+dy*dy)/ms,hull,lag,0.55) then return true end
		end
	end
	return false
end

local function order_segment(hx,hy,x,y,def,filter,turn)
	local seg=HAZ.eval_segment(hx,hy,x,y,def.gt,def.ms,filter,turn,WHEEL_ORDER)
	if seg.wheel_hits or seg.imminent_mid then return seg end
	if D.forecast_veto(hx,hy,x,y,def.gt,def.ms,def.hull,filter,turn,WHEEL_ORDER.lag) then seg.wheel_hits=1 end
	return seg
end

function D.engage_shield(h, ctx, def)
	if h.precaution and D.prec_free_until and def.gt < D.prec_free_until then return true end
	return ctx and ctx.attack_shields and def.hp_frac >= 0.55 and h.sh == "moving_unit"
		and h.ability_name == "dark_carnival_sven_automaton_warcry_orbit"
end

function D.breakout_clear(hero,dest,ctx)
	local enabled,mobile=check_context(hero,ctx)
	if not enabled or not mobile then return false end
	local p,def=Entity.GetAbsOrigin(hero),hero_defenses(hero)
	local barrage=count_nearby_barrage(p.x,p.y)
	local function filter(h,tti)
		return h.sh~="tracking" and not D.engage_shield(h,ctx,def) and should_dodge(h,tti,def,ctx and ctx.diff or 3,false,barrage)
	end
	local seg=order_segment(p.x,p.y,dest.x,dest.y,def,filter,face_time(hero,dest.x,dest.y,p.z))
	return seg.end_danger==0 and not (seg.imminent_mid or seg.wheel_hits or seg.bounce
		or seg.guarded or seg.outside_safe or seg.other_hit)
end

function D.filter_order(hero, kind, target, pos, diff, context)
	D.prec_hit = false
	local act, np = D.filter_order_core(hero, kind, target, pos, diff, context)
	if kind == ORDER_ATK then
		local now = gt_now()
		if act == "block" and D.prec_hit then
			if not D.prec_block_t or now - (D.prec_last or now) > 0.6 then D.prec_block_t = now end
			D.prec_last = now
			if now - D.prec_block_t >= 2.5 then D.prec_free_until, D.prec_block_t = now + 3.0, nil end
		elseif act ~= "block" then
			D.prec_block_t = nil
		end
	end
	return act, np
end

function D.filter_order_core(hero, kind, target, pos, diff, context)
	if shared.auto_dodge_v4 and not shared.auto_dodge_v4:Get() then return "allow", pos end
	if not check_context(hero, context) then return "allow", pos end
	if kind ~= ORDER_MOVE and kind ~= ORDER_AMOVE and kind ~= ORDER_ATK then return "allow", pos end
	local ok_hp, hpos = pcall(Entity.GetAbsOrigin, hero)
	if not (ok_hp and hpos) then return "allow", pos end
	local hx, hy, hz_z = hpos.x, hpos.y, hpos.z or 0

	local def = hero_defenses(hero)
	local rush_door = context and context.rush_door == true
	local b_mult = count_nearby_barrage(hx, hy)
	local function filter_fn(hz, tti)
		if hz.sh == "tracking" then return false end
		if D.engage_shield(hz,context,def) then return false end
		local want = should_dodge(hz, tti, def, diff or 3, rush_door, b_mult)
		if want and hz.precaution then D.prec_hit = true end
		return want
	end

	local inside = HAZ.query(hx, hy, def.gt, filter_fn)

	local dest_x, dest_y, dest_z = nil, nil, hz_z
	if kind == ORDER_ATK and target and Entity.IsEntity(target) then
		local ok_tp, tp = pcall(Entity.GetAbsOrigin, target)
		if not (ok_tp and tp) then return "allow", pos end
		local atk_r = ((NPC.GetAttackRange and NPC.GetAttackRange(hero)) or 180)
			+ (NPC.GetAttackRangeBonus and NPC.GetAttackRangeBonus(hero) or 0)

		local dx, dy = tp.x - hx, tp.y - hy

		if dx * dx + dy * dy <= math.max(1, atk_r - 8) ^ 2 then
			return "allow", pos
		end
		local dl = math.sqrt(dx * dx + dy * dy)
		local step_d = math.min(dl, math.max(32, dl - atk_r + 25))
		dest_x = hx + (dx / dl) * step_d
		dest_y = hy + (dy / dl) * step_d
		dest_z = tp.z or hz_z
	elseif pos then
		dest_x, dest_y, dest_z = pos.x, pos.y, pos.z or hz_z
	else
		return "allow", pos
	end

	local cog=tostring((context and context.encounter) or shared.run_stage):find("cogliacci",1,true)
	if inside.danger<=0 and not rush_door and not (context and (context.exit_x or (context.kiting and kind~=ORDER_ATK))) then
		if (cog or (context and context.is_boss)) and wheel_barrage(hx,hy,def.gt) then return "block",nil end
	end
	local light = nearest_spotlight(hx,hy)
	if light then

		if kind==ORDER_ATK or kind==ORDER_AMOVE then return "block",nil end
		local radius = light_core(light)
		local dt = math.min(0.55,math.sqrt((dest_x-hx)^2+(dest_y-hy)^2)/def.ms+0.12)
		local rx,ry = dest_x-light.x,dest_y-light.y
		if rx*rx+ry*ry>radius^2 or (rx-(light.vx or 0)*dt)^2+(ry-(light.vy or 0)*dt)^2>radius^2 then
			return "block",nil
		end
	end
	if inside.danger > 0 then

		if kind == ORDER_ATK then return "block", nil end
		if not inside.live_area and not (inside.primary and (inside.primary.nether_pre or inside.primary.guarded or inside.primary.pie_size or inside.primary.whoopie)) then return "allow", pos end
	end
	local dx, dy = dest_x - hx, dest_y - hy
	local dl = math.sqrt(dx * dx + dy * dy)
	if dl < 1 then return "allow", pos end

	local check_d = math.min(dl, kind == ORDER_ATK and 1200 or math.max(200, math.min(480, def.ms*0.75)))
	if inside.primary and (inside.primary.nether_pre or inside.primary.landing == "smash" or inside.primary.pie_size) then

		check_d = math.min(dl,math.max(check_d,2*(inside.primary.r+def.hull)+1))
	end
	if inside.live_area then
		check_d=math.min(dl,math.max(check_d,2*((inside.live_area.r or 0)+def.hull)+1))
	end
	local cx, cy = hx + (dx / dl) * check_d, hy + (dy / dl) * check_d
	local seg = order_segment(hx,hy,cx,cy,def,filter_fn,face_time(hero,cx,cy,hz_z))
	local imminent = seg.live_area or seg.blast_hit or (kind == ORDER_ATK and seg.other_hit) or seg.bounce or seg.guarded or seg.wheel_hits or seg.outside_safe or seg.imminent_mid or (seg.end_danger > 0 and (seg.end_tti or 0) <= 0.55)

	local unsafe_return = false
	if #stall_dirs>0 and not rush_door and not light and inside.danger<=0 and not inside.outside_safe
		and seg.max_tier>=TIER_HEAVY and (seg.imminent_mid or seg.end_danger>0) then
		local _,back = stall_lane(hx,hy,cx-hx,cy-hy,check_d,os.clock())
		unsafe_return = back
	end
	if not unsafe_return and (not imminent or (kind ~= ORDER_ATK and dl < 30 and not seg.live_area and not seg.blast_hit and not seg.bounce and not seg.guarded and not seg.landing and not seg.wheel_hits)) then
		return "allow", pos
	end

	local ux, uy = dx / dl, dy / dl
	local best_sx, best_sy, best_side
	local best_sc = -math.huge
	local enemies, blockers, close_melee, _, pack_info = collect_enemies(hero, hpos, false, def.gt)
	local is_boss_f = (context and context.is_boss) == true
	local kiting_f = (context and context.kiting) == true
	local atk_r_h = (context and context.attack_range) or (NPC.GetAttackRange and NPC.GetAttackRange(hero)) or 180
	local is_ranged_h = (NPC.IsRanged and NPC.IsRanged(hero)) == true or atk_r_h >= 320
	local angles = (seg.blast_hit or seg.landing) and {0.55,-0.55,0.95,-0.95,1.30,-1.30,1.57,-1.57,1.92,-1.92}
		or (seg.guarded or seg.wheel_hits) and {0.55,-0.55,0.95,-0.95,1.30,-1.30,1.57,-1.57}
		or (seg.imminent_mid and {0.70,-0.70,1.15,-1.15,1.55,-1.55} or {0.90,-0.90,1.50,-1.50})
	for _, ang in ipairs(angles) do
		local ca, sa = math.cos(ang), math.sin(ang)
		local rx, ry = ux * ca - uy * sa, ux * sa + uy * ca
		local step = (seg.blast_hit or seg.landing) and math.min(380,math.max(185,check_d)) or 185
		local sx, sy = hx + rx * step, hy + ry * step
		local ok_d, ok_l = check_walkable(hx, hy, sx, sy, hz_z)
		if ok_d and ok_l and not segment_bodyblocked(hx,hy,sx,sy,def.hull,blockers) then
			local sseg = order_segment(hx,hy,sx,sy,def,filter_fn,face_time(hero,sx,sy,hz_z))
			if not sseg.guarded and not sseg.wheel_hits and sseg.end_danger == 0 and not sseg.imminent_mid and not sseg.outside_safe then
				local cpen = (not seg.wheel_hits) and creep_crowd_penalty(sx, sy, hx, hy, enemies, is_ranged_h, def.hp_frac, pack_info, kiting_f, is_boss_f) or 0
				local sc = 200 - math.abs(ang) * 100 + cpen * 0.45
				if sseg.wheel_gap then sc = sc - (HAZ.WHEEL_GAP-sseg.wheel_gap)*5 end
				if def.gt < detour_until and ang*detour_side > 0 then sc = sc + 85 end
				if seg.guarded or seg.landing or seg.blast_hit then

					local nx,ny = dest_x-sx,dest_y-sy
					local frac = math.min(1,step/math.max(1,math.sqrt(nx*nx+ny*ny)))
					local arrive=def.gt+face_time(hero,sx,sy,hz_z)+step/def.ms
					local next_leg = HAZ.eval_segment(sx,sy,sx+nx*frac,sy+ny*frac,arrive,def.ms,filter_fn,0.10,WHEEL_ORDER)
					if next_leg.guarded or next_leg.landing or next_leg.blast_hit then sc = sc - 180 end
				end
				if sc > best_sc then best_sc = sc; best_sx, best_sy = sx, sy; best_side = ang end
			end
		end
	end
	if best_sx then

		if best_sc < -420 and kind ~= ORDER_ATK and not seg.live_area and not seg.blast_hit and not seg.guarded and seg.max_tier < TIER_LETHAL and not seg.wheel_hits and not seg.landing then
			return "allow", pos
		end
		detour_side, detour_until = best_side, def.gt + 0.38
		return "redirect", Vector(best_sx, best_sy, dest_z)
	end

	if seg.live_area or unsafe_return or seg.blast_hit or seg.bounce or seg.guarded or seg.outside_safe or (kind == ORDER_ATK and seg.other_hit) then return "block", nil end
	if (seg.landing or seg.wheel_hits or (seg.imminent_mid and seg.max_tier >= TIER_HEAVY))
		and not rush_door and (seg.wheel_hits or (close_melee or 0) < 2) then
		return "block", nil
	end
	return "allow", pos
end

local burst_samples = {}
function D.tick(hero, ctx)
	tick_scan.hero = nil
	D.issued_step = false
	D.step_order, D.step_dest = nil, nil
	if shared.auto_dodge_v4 and not shared.auto_dodge_v4:Get() then
		if D.running then D.reset() end
		return false
	end
	shared.dc_dodger_native_active = true
	D.running = true
	D.active = false
	D.pending = nil
	shared.dc_dodger_pending = nil

	if GameRules and GameRules.IsPaused and GameRules.IsPaused() then
		clear_motion()
		D.state = "idle"
		return false
	end

	local items_allowed = not ctx or ctx.items ~= false

	shared.dc_spotlight_active = false
	local can_run, can_walk, ctx_reason = check_context(hero, ctx)
	if not can_run then
		D.state = "idle"
		clear_motion()
		D.last_preview = nil
		D.last_reason = ctx_reason
		return false
	end

	if not can_walk then clear_motion() end

	local ok_p, hpos = pcall(Entity.GetAbsOrigin, hero)
	if not (ok_p and hpos) then clear_motion(); return false end
	local hx, hy, hz_z = hpos.x, hpos.y, hpos.z or 0
	if #stall_dirs>0 and os.clock() >= stall_dirs[#stall_dirs].until_t then stall_dirs={} end
	if can_walk and not D.commit and not D.recentering and not (ctx and ctx.rush_door)
		and #HAZ.active_list() == 0 and #HAZ.safe_zones() == 0 then
		local _, _, _, _, _, angry = collect_enemies(hero, hpos, false, gt_now(), tick_scan)
		if not angry then
			last_move_x, last_move_y, last_move_defer_t = nil, nil, 0
			stall_streak.yield_until, stall_streak.yield_hazard = 0, nil
			D.state, D.last_reason, D.last_preview = "clear", "", nil
			return false
		end
	end
	local def = hero_defenses(hero)
	if D.prec_free_until and def.gt < D.prec_free_until
		and ((tonumber(ctx and ctx.swing_rem) or 0) > 0 or (NPC.IsAttacking and NPC.IsAttacking(hero))) then
		D.prec_free_until = math.max(D.prec_free_until, def.gt + 1.5)
	end
	if D.commit and D.commit.obs_gt then
		local c=D.commit
		if def.gt<c.obs_gt or def.gt-c.obs_gt>0.60 or c.hero~=hero or c.stage~=(ctx and ctx.encounter or shared.run_stage) then
			clear_motion()
		elseif crossed_step(c,hx,hy,def.hull) then
			D.commit = nil
		else
			c.obs_x,c.obs_y,c.obs_gt=hx,hy,def.gt
		end
	end
	local diff = (ctx and ctx.diff) or 3
	local rush_door = ctx and ctx.rush_door == true
	local live_lat = auto_latency()
	local margin_s = math.max(0.13, math.min(0.26, live_lat + 0.08))
	WHEEL_ORDER.lag = math.max(WHEEL_DELAY, math.min(0.18, live_lat + 0.05))

	local tank_reason = nil
	local b_mult = count_nearby_barrage(hx, hy)

	local nearby_barrage = b_mult
	if b_mult > 1 and ctx and ctx.is_boss == false and not ctx.kiting and not rush_door
		and ctx.encounter ~= "bonus_player_battle" and def.hp_frac >= 0.52
		and ((tonumber(ctx.swing_rem) or 0) > 0 or (NPC.IsAttacking and NPC.IsAttacking(hero)))
		and NPC.IsRunning and not NPC.IsRunning(hero) and NPC.GetUnitName then
		local name = NPC.GetUnitName(hero)
		if name == "npc_dota_hero_axe" or name == "npc_dota_hero_axe_dc" then
			local incoming = HAZ.query(hx, hy, def.gt, function(h) return h.barrage == true end)
			if incoming.count == 1 then b_mult = 1 end
		end
	end
	local urgent, samples
	if #HAZ.active_list() >= 2 then
		samples = burst_samples
		local lethal, hits, _, cluster = D.burst(hero, diff, hpos, def, samples)
		if (lethal or (cluster and not rush_door and not NPC.IsChannellingAbility(hero))) and #hits > 1 then
			urgent = {}
			for _, hit in ipairs(hits) do urgent[hit.h] = true end
		end
	end
	local function filter_fn(hz, tti)
		if urgent and urgent[hz] and tti and tti >= 0 and tti <= 0.55 then return true end
		if D.engage_shield(hz,ctx,def) then return false end
		local want, why = should_dodge(hz, tti, def, diff, rush_door, b_mult)
		if not want and not tank_reason then tank_reason = why end
		return want
	end

	local q = HAZ.query(hx, hy, def.gt, filter_fn, 0, hero, nil, samples, true)

	local track = q.tracking_soon
	if track then
		local original = filter_fn
		filter_fn = function(hz,tti) return hz.sh ~= "tracking" and original(hz,tti) end
		q = HAZ.query(hx,hy,def.gt,filter_fn,0,hero,nil,samples,true)
		local h = track.hz
		if track.tti <= 0.11 and (h.cc or h.t >= TIER_HEAVY)
			and (track.tti <= q.min_tti or (h.cc and not q.has_cc)) then
			local threat = {primary=h,min_tti=track.tti,tracking_soon=track,max_tier=h.t,has_cc=h.cc}
			if not (ctx_reason == "pchan" or NPC.IsChannellingAbility(hero)) or should_break_channel(threat,def) then
				local used, name = try_defensive_escape(hero,hpos,def,threat,nil,items_allowed)
				if used then
					D.state, D.last_reason, D.active = "escape", name, true
					D.last_preview = {hx=hx,hy=hy,hz=hz_z,tag="ESCAPE: "..name,col=COL_ESC,t=os.clock()}
					return true
				end
			end
		end
	end
	b_mult = nearby_barrage
	local spot_sz, spot_d = nearest_spotlight(hx, hy)
	D.light_source = spot_sz

	local finishing_commit = false
	if D.commit and q.danger <= 0 and not q.outside_safe then
		local cdx, cdy = D.commit.x - hx, D.commit.y - hy
		local cd = math.sqrt(cdx * cdx + cdy * cdy)
		if D.commit.pugna and D.commit.pugna.t_exp and cd>16 and cd<350 and D.commit.pugna.t_exp>def.gt
			and def.gt<D.commit.finish_by and filter_fn(D.commit.pugna,0) then
			local endseg=HAZ.eval_segment(hx,hy,D.commit.x,D.commit.y,def.gt,def.ms,filter_fn,
				face_time(hero,D.commit.x,D.commit.y,hz_z),WHEEL_ORDER)
			if not endseg.imminent_mid and endseg.end_danger==0 and not endseg.outside_safe then
				q.primary,q.danger,q.max_tier,q.min_tti,q.all_exact_tti=D.commit.pugna,1,TIER_HEAVY,0,false
				finishing_commit=true
			end
		elseif cd > 40 and cd < 140 then
			local q_pad = HAZ.query(hx, hy, def.gt, filter_fn, 18)
			if q_pad.danger > 0 and (q_pad.max_tier >= TIER_HEAVY or q_pad.has_cc) then
				q = q_pad
				finishing_commit = true
			end
		end
	end

	local predictive_intercept = false
	if q.danger <= 0 and not q.outside_safe and can_walk and NPC.IsRunning(hero) then
		local fx, fy = hero_forward(hero)
		if fx and fy then
			local look_d = math.min(130, def.ms * 0.24)
			local route = HAZ.eval_segment(hx,hy,hx+fx*look_d,hy+fy*look_d,def.gt,def.ms,filter_fn,0,WHEEL_ORDER)
			local hit = route.first_hit
			local is_soft_zone = not route.live_area and hit and hit.sh == "zone" and hit.t < TIER_LETHAL and not hit.cc
			local tti_lim = (hit and (hit.nether_pre or hit.wheel or hit.bounce or hit.pie_size or hit.whoopie)) and 0.85 or ((hit and hit.layer == "lin" and hit.t >= TIER_LETHAL) and 0.75 or 0.45)

			if hit and not is_soft_zone and route.min_tti <= tti_lim
				and (route.live_area or hit.t >= TIER_HEAVY or hit.cc or hit.wheel or hit.landing or hit.layer == "lin")
				and not (rush_door and not route.live_area and hit.t < TIER_LETHAL and hit.landing ~= "smash") then
				q.primary, q.min_tti, q.danger = hit, route.min_tti, route.max_danger
				q.max_tier, q.has_cc, q.all_exact_tti = route.max_tier, hit.cc, false
				predictive_intercept = true
			end
		end
	end

	local spotlight_drift = false
	shared.dc_spotlight_active = (spot_sz ~= nil)
	if spot_sz then
		local lx,ly = spotlight_lead(spot_sz)
		local core = light_core(spot_sz)
		local moving = (spot_sz.vx or 0)^2+(spot_sz.vy or 0)^2 > 45^2
		local threshold = D.recentering and 32 or (moving and math.min(60,core) or core)
		local lead_d = math.sqrt((hx-lx)^2+(hy-ly)^2)
		if q.outside_safe or lead_d > threshold or (spot_d > core and lead_d > 25) then
			spotlight_drift = not q.outside_safe
			if D.commit and ((D.commit.x - lx)^2 + (D.commit.y - ly)^2 > 45 * 45) then
				local c=D.commit
				local dx,dy=c.x-hx,c.y-hy

				local dt=math.min(0.65,math.sqrt(dx*dx+dy*dy)/def.ms+WHEEL_ORDER.lag)
				local rx,ry=c.x-spot_sz.x-(spot_sz.vx or 0)*dt,c.y-spot_sz.y-(spot_sz.vy or 0)*dt
				if not c.progress or rx*rx+ry*ry>core^2 or dx*(lx-hx)+dy*(ly-hy)<=0 then
					D.commit = nil
				end
			end
		end
	end
	if spotlight_drift and q.danger<=0 and not q.spread and not q.outside_safe
		and ctx and (ctx.save_until or 0)>def.gt then
		local dt=ctx.save_until-def.gt+0.12
		local dx,dy=hx-spot_sz.x,hy-spot_sz.y
		local r=math.max(0,(spot_sz.r or 305)-90)
		if dt<=0.65 and dx*dx+dy*dy<r*r
			and (dx-(spot_sz.vx or 0)*dt)^2+(dy-(spot_sz.vy or 0)*dt)^2<r*r then spotlight_drift=false end
	end
	D.recentering = spotlight_drift or q.outside_safe

	if q.danger <= 0 and not q.outside_safe and can_walk then
		local flying_w, spawn_w, w_ax, w_ay = collect_wheels(def.gt)
		if #flying_w > 0 or #spawn_w > 0 then
			local near_sw, near_d2 = nil, 310 * 310
			for i = 1, #spawn_w do
				local h = spawn_w[i]
				local sdx, sdy = hx - h.x, hy - h.y
				local d2 = sdx * sdx + sdy * sdy
				if d2 < near_d2 then near_sw, near_d2 = h, d2 end
			end
			if near_sw then
				q.primary, q.danger, q.max_tier, q.min_tti, q.all_exact_tti = near_sw, 3.0, TIER_LETHAL, 0.25, false
			else
				local cur_wrisk, incoming = wheel_future_risk(hx, hy, def.gt, def.gt, def.hull, flying_w, spawn_w, w_ax, w_ay)
				local rim2=w_ax and ((hx-w_ax)^2+(hy-w_ay)^2)
				local phase2=wheel_phase(ctx)==2
				local rim_out=rim2 and rim2<=3600^2 and rim2>(phase2 and 510 or 620)^2
				local incoming_side=rim_out and phase2 and #flying_w>=3 and wheel_barrage(hx,hy,def.gt,WHEEL_HORIZON)
				if cur_wrisk >= 460 or (rim_out and (#spawn_w>0 or incoming_side)) then
					local ref_w = flying_w[1] or spawn_w[1]
					q.primary = incoming or {
						sh = "wheel_proj", wheel = true,
						x = ref_w.x, y = ref_w.y, ax = w_ax, ay = w_ay,
						t = TIER_LETHAL, dt = "pure", bkb = true, dmax = 2000,
						label = "wheel_pocket",
					}
					q.danger, q.max_tier, q.min_tti, q.all_exact_tti = 2.5, TIER_LETHAL, 0.55, false
					q.wheel_count = #flying_w
				end
			end
		end
	end

	if q.danger <= 0 and not q.outside_safe and can_walk and not rush_door then

		local enemies=collect_enemies(hero,hpos,false,def.gt,tick_scan)
		local closest=math.huge
		for i=1,enemies and #enemies or 0 do
			local e=enemies[i]
			if e.enraged and not e.is_anchor then
				local dx,dy=hx-e.x,hy-e.y
				local d=math.sqrt(dx*dx+dy*dy)
				local dot=e.fx and d>1 and (dx*e.fx+dy*e.fy)/d or nil
				local front=dot and dot>0.45
				local closing=d>1 and (dx*e.vx+dy*e.vy)/d>75
				local flank=e.ls_rage and NPC.IsRanged and NPC.IsRanged(hero)
					and HAZ.ls_flank(d,dot,closing,def.hp_frac)
				if d<closest and (d<460 or (d<580 and front)) and not flank then
					closest=d
					q.primary = {
						sh = front and "cone" or "circle",
						x = e.x, y = e.y, r = 610, ang = 0.72,
						fx = e.fx or 1, fy = e.fy or 0,
						t = TIER_HEAVY, dt = "phys", bkb = true, cc = false, dmax = 1200,
						label = "enraged_boss",
					}
					q.danger, q.max_tier, q.min_tti, q.all_exact_tti = 2.0, TIER_HEAVY, 0.22, false
					q.max_dout = math.max(120,610-d)
				end
			end
		end
	end

	if can_walk and track and (track.hz.anti_clump or 0) > 0 then
		local allies = ally_positions(hero)
		local gap = track.hz.anti_clump - nearest_ally_dist(allies,hx,hy)
		if gap > 0 and track.tti > 0.06 then
			q.spread = math.min(gap,def.ms*track.tti)
			q.anti_clump, q.track_tti, q.allies = track.hz.anti_clump, track.tti, allies
		end
	end
	if q.danger <= 0 and not q.outside_safe and not q.spread and not spotlight_drift then
		D.commit = nil
		last_move_x, last_move_y, last_move_defer_t = nil, nil, 0
		stall_streak.yield_until, stall_streak.yield_hazard = 0, nil
		if tank_reason then
			D.state = "tank"
			D.last_reason = tank_reason
			D.last_preview = {hx = hx, hy = hy, hz = hz_z, tag = "TANK(" .. tank_reason .. ")", col = COL_TANK, t = os.clock()}
		else
			D.state = "clear"
			D.last_reason = ""
			D.last_preview = nil
		end
		return false
	end

	if (NPC.IsChannellingAbility(hero) or ctx_reason == "pchan") and not should_break_channel(q, def) then
		D.state = "tank"
		D.last_reason = "keep_channel"
		clear_motion()
		D.last_preview = {hx = hx, hy = hy, hz = hz_z, tag = "KEEP CHANNEL", col = COL_TANK, t = os.clock()}
		return false
	end

	local clock_tick = os.clock()

	local primary = q.primary
	local immediate = primary and (primary.elite or primary.whip or primary.roshan or primary.acid_pool
		or primary.ability_name=="dark_carnival_morphling_automaton_hoodwink_sharpshooter"
		or primary.sharp_warning or primary.label == "gaoler_shock"
		or (primary.ability_name or ""):find("lich_automaton_icicle", 1, true))
	local urgent_step = can_walk and (immediate or q.outside_safe or (q.danger > 0
		and (q.has_cc or q.max_tier >= TIER_HEAVY) and q.min_tti <= 0.60))

	if urgent_step or stall_streak.yield_hazard ~= q.primary or clock_tick >= stall_streak.yield_until then
		stall_streak.yield_until, stall_streak.yield_hazard = 0, nil
	end
	if stall_streak.n > 0 then
		local sdx, sdy = hx - stall_streak.x, hy - stall_streak.y
		if (sdx * sdx + sdy * sdy) > 115 * 115 or (clock_tick - stall_streak.last_t) > 1.6 then
			stall_streak.n, stall_streak.yield_until, stall_streak.yield_hazard = 0, 0, nil
		end
	end

	local fast_commit = nil
	if D.commit then
		local t_now = clock_tick
		local remaining = math.sqrt((D.commit.x-hx)^2+(D.commit.y-hy)^2)
		local stall_wait = (def.tethered or def.ms <= 220) and 0.30 or 0.22
		if remaining < 12 then
			D.commit = nil
		elseif remaining < (D.commit.remaining or math.huge) - math.min(16,def.ms*0.08) then
			D.commit.remaining, D.commit.stall_t, D.commit.progress = remaining, t_now, true
		elseif can_walk and t_now - D.commit.stall_t > stall_wait then

			if items_allowed and not def.tethered and NPC.GetItem then
				local mana_p = NPC.GetMana(hero) or 0
				for _, pnm in ipairs({"item_phase_boots", "item_spider_legs"}) do
					local pab = NPC.GetItem(hero, pnm, false)
					if can_cast_ab(pab, mana_p, t_now) then
						local ok_ph,accepted = pcall(Ability.CastNoTarget, pab, false, false, true, DODGER_TAG)
						if ok_ph and accepted~=false then mark_sent(pab, t_now); break end
					end
				end
			end

			local fdx, fdy = D.commit.x - hx, D.commit.y - hy
			local fl = math.sqrt(fdx * fdx + fdy * fdy)
			if fl > 20 then
				local alive = {}
				for si = 1, #stall_dirs do
					if t_now < stall_dirs[si].until_t then alive[#alive + 1] = stall_dirs[si] end
				end
				while #alive >= 4 do table.remove(alive, 1) end
				alive[#alive + 1] = {x=hx,y=hy,ux=fdx/fl,uy=fdy/fl,until_t=t_now+1.4, at=t_now,
					tx=D.commit.x,ty=D.commit.y,source=D.commit.source}
				stall_dirs = alive
			end
			local sdx, sdy = hx - stall_streak.x, hy - stall_streak.y
			if stall_streak.n > 0 and (sdx * sdx + sdy * sdy) <= 115 * 115 and (t_now - stall_streak.last_t) <= 1.5 then
				stall_streak.n = stall_streak.n + 1
			else
				stall_streak.n, stall_streak.x, stall_streak.y = 1, hx, hy
			end
			stall_streak.last_t = t_now
			local heavy_or_cc = (q.max_tier >= TIER_HEAVY or q.has_cc)
			local _, s_blockers = collect_enemies(hero, hpos, false, def.gt, tick_scan)
			local close_m = 0
			if s_blockers then
				for bi = 1, #s_blockers do
					local b = s_blockers[bi]
					local bdx, bdy = b.x - hx, b.y - hy
					if bdx * bdx + bdy * bdy <= 155 * 155 then close_m = close_m + 1 end
				end
			end

			local can_yield = def.tethered or close_m >= 2
			local yield_lim = def.tethered and 2 or ((q.max_tier >= TIER_LETHAL and q.min_tti <= 0.60) and 3 or 2)
			local will_yield = not urgent_step and not spot_sz and can_yield and (stall_streak.n >= yield_lim)
			if Log and Log.Write then
				Log.Write(string.format("[DC-Dodger] STALL #%d at (%.0f,%.0f) toward (%.0f,%.0f) -> %s",
					stall_streak.n, hx, hy, D.commit.x, D.commit.y,
					will_yield and "yielding!" or (can_yield and "pivoting!" or "pivoting! (free)")))
			end
			D.commit = nil
			last_move_x, last_move_y = nil, nil
			if will_yield then
				if q.danger > 0 and (heavy_or_cc or q.outside_safe) then
					local used, esc_name = try_defensive_escape(hero, hpos, def, q, nil, items_allowed)
					if used then
						D.state, D.last_reason = "escape", esc_name or "escape"
						D.last_preview = {hx = hx, hy = hy, hz = hz_z, tag = "ESCAPE: " .. tostring(esc_name), col = COL_ESC, t = t_now}
						D.active = true; return true
					end
				end
				stall_streak.yield_hazard = q.primary
				stall_streak.yield_until = t_now + (def.tethered and 0.70 or (heavy_or_cc and 0.25 or 0.45))
				D.state, D.last_reason = "tank", "stall_yield"
				D.last_preview = {hx = hx, hy = hy, hz = hz_z, tag = "STALL YIELD", col = COL_TANK, t = t_now}
				return false
			elseif stall_streak.n >= 2 and q.danger > 0 and q.min_tti <= 0.35 and (heavy_or_cc or q.outside_safe) then
				local used, esc_name = try_defensive_escape(hero, hpos, def, q, nil, items_allowed)
				if used then
					D.state, D.last_reason = "escape", esc_name or "escape"
					D.last_preview = {hx = hx, hy = hy, hz = hz_z, tag = "ESCAPE: " .. tostring(esc_name), col = COL_ESC, t = t_now}
					D.active = true; return true
				end
			end
		end
		if D.commit and can_walk and not D.commit.blocked then
			local cdx, cdy = D.commit.x - hx, D.commit.y - hy
			local cd = math.sqrt(cdx * cdx + cdy * cdy)
			if cd >= 12 and cd <= 720 and not q.spread then
				local ok_d, clear = check_walkable(hx, hy, D.commit.x, D.commit.y, hz_z)
				local _, c_blockers = collect_enemies(hero, hpos, false, def.gt, tick_scan)
				if ok_d and clear and not segment_bodyblocked(hx,hy,D.commit.x,D.commit.y,def.hull,c_blockers) then
					local ft = face_time(hero,D.commit.x,D.commit.y,hz_z)
					local lag = WHEEL_ORDER.lag
					if q.primary and (q.primary.wheel) then ft,lag=remaining_delay(ft,lag,clock_tick) end
					local cseg = HAZ.eval_segment(hx, hy, D.commit.x, D.commit.y, def.gt, def.ms, filter_fn,ft,{lag=lag,look=volley_window(q)})
					local replan = not cseg.wheel_hits and D.forecast_veto(hx,hy,D.commit.x,D.commit.y,def.gt,def.ms,def.hull,filter_fn,ft,lag)
					if (q.primary and q.primary.wheel) or D.commit.wheel then
						local lanes,spawns,ax,ay = collect_wheels(def.gt)
						local score = wheel_future_risk(D.commit.x,D.commit.y,def.gt+ft+cd/def.ms,def.gt,
							def.hull,lanes,spawns,ax,ay,hx,hy,ft,lag)
						replan = replan or score >= 1800
						if ax and wheel_phase(ctx)==2 and not spot_sz then
							local before=(hx-ax)^2+(hy-ay)^2
							local after=(D.commit.x-ax)^2+(D.commit.y-ay)^2
							if after>510^2 and after>before+120^2 then replan=true end
						end
					end
					if (cseg.pie_slack and cseg.pie_slack<0) or (cseg.blast_hit and not D.commit.corner) then replan=true end
					if not replan and D.commit.corner and q.count == 1 and q.primary == D.commit.hazard and cd > 22 then
						fast_commit = {x=D.commit.x,y=D.commit.y,z=hz_z,corner=true,safe=false,t_reach=cd/def.ms+ft}
					elseif not replan and cseg.end_danger == 0 and not cseg.outside_safe and not cseg.imminent_mid
						and (not cseg.wheel_gap or cseg.wheel_gap >= 12) then
						fast_commit = {
							x = D.commit.x, y = D.commit.y, z = D.commit.z or hz_z,
							safe = true, t_reach = cd / def.ms + ft,
						}
					end
				end
			end
		end
	end

	if clock_tick < stall_streak.yield_until and not spot_sz and not q.outside_safe then
		if q.danger > 0 and q.min_tti > 0 and q.min_tti <= 0.42 and (q.max_tier >= TIER_HEAVY or q.has_cc) then
			local used, esc_name = try_defensive_escape(hero, hpos, def, q, nil, items_allowed)
			if used then
				D.state, D.last_reason = "escape", esc_name or "escape"
				D.last_preview = {hx = hx, hy = hy, hz = hz_z, tag = "ESCAPE: " .. tostring(esc_name), col = COL_ESC, t = clock_tick}
				D.active = true; return true
			end
		end
		D.state, D.last_reason = "tank", "stall_yield"
		return false
	end

	local best_pt, t_reach = nil, 99
	if fast_commit then
		best_pt, t_reach = fast_commit, fast_commit.t_reach
	elseif can_walk then
		best_pt, t_reach = find_best_escape(hero, hpos, def, q, filter_fn, ctx, spot_sz)
	end

	if predictive_intercept and q.primary and (q.primary.roshan or q.primary.acid_pool or q.primary.label=="gaoler_shock" or q.primary.nether_pre or q.primary.guarded or q.primary.bounce or q.primary.landing or q.primary.wheel or (q.primary.sh == "capsule" and q.primary.t >= TIER_HEAVY))
		and not spotlight_drift and (not best_pt or not best_pt.safe) then
		local stay = HAZ.eval_segment(hx,hy,hx,hy,def.gt,def.ms,filter_fn)
		if not stay.outside_safe and not stay.imminent_mid and stay.end_danger == 0 then
			D.commit, D.last_reason = nil, q.primary.wheel and "wheel_wait" or (q.primary.landing and "landing_wait" or "proj_wait")
			D.state = "step"
			D.last_preview = {hx=hx,hy=hy,hz=hz_z,tag=q.primary.wheel and "WAIT: wheel" or (q.primary.landing and "WAIT: landing" or "WAIT: proj"),col=COL_LAZY,t=os.clock()}
			D.active = issue_dodge_move(hero,hpos,hx,hy,D.last_reason,true)
			return D.active
		end
	end
	if q.spread and q.danger == 0 and not spotlight_drift and (not best_pt or not best_pt.safe
		or nearest_ally_dist(q.allies,best_pt.x,best_pt.y) <= nearest_ally_dist(q.allies,hx,hy)) then
		D.state, D.commit, D.last_preview = "clear", nil, nil
		return false
	end
	local t_escape = t_reach + margin_s

	local incoming_ray = q.primary and q.primary.pugna_ray and q.min_tti<3.3
	local allow_lazy = q.all_exact_tti and not incoming_ray and not (q.primary and q.primary.wheel)
	local swing_rem = (ctx and tonumber(ctx.swing_rem)) or 0
	local finish_swing = not incoming_ray and (swing_rem > 0 and swing_rem <= 0.18) and not (q.primary and q.primary.wheel)
		and q.min_tti > 0 and q.min_tti > t_escape + swing_rem + 0.04
	if not immediate and (allow_lazy or finish_swing) and not D.commit and not q.spread and can_walk and best_pt and best_pt.safe
		and not q.outside_safe and not spotlight_drift and not finishing_commit and not predictive_intercept
		and q.min_tti > 0 and q.min_tti < 10 and (finish_swing or q.min_tti > t_escape + 0.14) then
		local fw = math.max(0.02, q.min_tti - t_escape)
		D.state = "lazy"
		D.pending = {tti = q.min_tti, free_window = fw, pt = best_pt, label = q.primary and q.primary.label or "?"}
		shared.dc_dodger_pending = D.pending
		D.last_reason = finish_swing and "swing" or "lazy"
		last_move_x, last_move_y = nil, nil
		D.last_preview = {
			hx = hx, hy = hy, hz = hz_z, gx = best_pt.x, gy = best_pt.y, gz = best_pt.z,
			tag = string.format("LAZY %dms (DPS!)", math.floor(fw * 1000)),
			col = COL_LAZY, t = os.clock(),
		}
		return false
	end

	local has_walk_out = best_pt and best_pt.safe
	local is_tether_break = (q.primary and q.primary.break_tether) == true
	local walk_too_late = (not can_walk)
		or (not has_walk_out and ((is_tether_break and def.hp_frac < 0.55) or (not is_tether_break and (q.min_tti <= 0.35 or q.outside_safe))))
		or (def.tethered and q.min_tti > 0 and q.min_tti <= 0.45 and t_escape > q.min_tti + 0.02)
		or (q.all_exact_tti and not (has_walk_out and q.primary and q.primary.wheel) and q.min_tti > 0 and q.min_tti <= 0.38 and t_escape > q.min_tti + 0.02)

	if walk_too_late and q.danger > 0 and not finishing_commit and not predictive_intercept
		and (q.max_tier >= TIER_HEAVY or q.has_cc or q.outside_safe or not can_walk) then
		local used, esc_name = try_defensive_escape(hero, hpos, def, q, best_pt, items_allowed)
		if used then
			D.state = "escape"
			D.last_reason = esc_name or "escape"
			D.last_preview = {
				hx = hx, hy = hy, hz = hz_z,
				gx = best_pt and best_pt.x or nil, gy = best_pt and best_pt.y or nil, gz = best_pt and best_pt.z or nil,
				tag = "ESCAPE: " .. tostring(esc_name), col = COL_ESC, t = os.clock(),
			}
			do
				D.active = true
				return true
			end
		end
	end

	if def.tethered and not q.outside_safe and q.max_tier < TIER_LETHAL
		and (not has_walk_out or (q.min_tti > 0 and t_reach > q.min_tti + 0.14)) then
		D.state, D.last_reason, D.commit = "tank", "tether_dps", nil
		D.last_preview = {hx = hx, hy = hy, hz = hz_z, tag = "BREAK ANCHOR", col = COL_TANK, t = os.clock()}
		return false
	end

	if can_walk and best_pt then

		if spotlight_drift and q.danger <= 0 and not q.outside_safe then
			local bdx, bdy = best_pt.x - hx, best_pt.y - hy
			if bdx * bdx + bdy * bdy < 28 * 28 then
				D.state, D.commit, D.last_preview = "clear", nil, nil
				return false
			end
		end

		if best_pt.blocked and q.primary and not urgent_step and not spot_sz and not q.outside_safe and q.count==1 then
			local repeated,recent=0,false
			for i=1,#stall_dirs do
				local s=stall_dirs[i]
				if s.source==(q.primary.id or q.primary) and clock_tick<s.until_t
					and (hx-s.x)^2+(hy-s.y)^2<=16^2
					and (best_pt.x-s.tx)^2+(best_pt.y-s.ty)^2<=18^2 then
					repeated=repeated+1
					if clock_tick-s.at<0.58 then recent=true end
				end
			end
			if repeated>=2 and recent then
				D.commit,D.last_preview=nil,nil
				D.state,D.last_reason="tank","blocked_retry_wait"
				return false
			end
		end

		local same_commit,previous = false,D.commit
		if D.commit then
			local cdx, cdy = best_pt.x - D.commit.x, best_pt.y - D.commit.y
			same_commit = (cdx * cdx + cdy * cdy <= 16 * 16)
		end
		if not same_commit then
			local t_now = os.clock()

			local prev = D.commit
			local stationary = prev and prev.start_x and (hx-prev.start_x)^2 + (hy-prev.start_y)^2 < 4^2
			D.commit = {
				obs_x=hx,obs_y=hy,obs_gt=def.gt,hero=hero,stage=ctx and ctx.encounter or shared.run_stage,
				watch=immediate or spotlight_drift or q.outside_safe or
					(q.primary and (q.primary.pie_size or q.primary.label=="razor_plasmafield")),
				source=q.primary and (q.primary.id or q.primary),
				start_x = stationary and prev.start_x or hx, start_y = stationary and prev.start_y or hy,
				x = best_pt.x, y = best_pt.y, z = best_pt.z,
				corner = best_pt.corner, hazard = best_pt.corner and q.primary or nil, blocked=best_pt.blocked,
				wheel = q.primary and q.primary.wheel,
				jump = q.primary and q.primary.open_wounds,
				pugna = q.primary and (q.primary.pugna_ray or q.primary.pugna_warning) and q.primary or nil,
				finish_by = def.gt + t_reach + 0.30,
				set_t = t_now, stall_t = stationary and prev.stall_t or t_now + face_time(hero,best_pt.x,best_pt.y,hz_z) + math.min(0.10, math.max(0, live_lat - 0.06)),
				remaining = math.sqrt((best_pt.x-hx)^2+(best_pt.y-hy)^2),
			}
		end
		local tag_txt = spotlight_drift and "SPOTLIGHT"
			or (predictive_intercept and "AVOID" or "v4 STEP")
		D.last_preview = {
			hx = hx, hy = hy, hz = hz_z, gx = best_pt.x, gy = best_pt.y, gz = best_pt.z,
			tag = tag_txt, col = COL_PREVIEW, t = os.clock(),
		}
		do
			D.state = "step"
			D.active = true
			D.last_reason = spotlight_drift and "spotlight_track" or (q.primary and q.primary.label or "dodge")
			D.active = issue_dodge_move(hero, best_pt, hx, hy, D.last_reason, false, def, filter_fn)

			if not D.issued_step and not same_commit then D.commit=previous end
			return D.active
		end
	end

	return false
end

function D.draw_preview()
	if not cfg.show_preview then return end
	if font and HAZ.coverage then
		local det, miss, pct = HAZ.coverage()
		if det + miss > 0 then
			local txt = string.format("Coverage %s (%d/%d)", pct and string.format("%.0f%%", pct) or "N/A", det, det + miss)
			local scr = Render.ScreenSize()
			local sz = Render.TextSize(font, 12, txt)
			if scr and sz then
				local x = math.floor((scr.x - sz.x) * 0.5)
				Render.FilledRect(Vec2(x - 10, 118), Vec2(x + sz.x + 10, 126 + sz.y), Color(18, 18, 22, 200), 5, Enum.DrawFlags.RoundCornersAll)
				Render.Text(font, 12, txt, Vec2(x, 122), (miss == 0 or (pct or 0) >= 95) and COL_PREVIEW or COL_TANK)
			end
		end
	end
	local pv = D.last_preview
	if not pv or (os.clock() - (pv.t or 0)) > 0.25 then return end
	local p0, v0 = Render.WorldToScreen(Vector(pv.hx, pv.hy, (pv.hz or 0) + 25))
	if pv.gx and pv.gy then
		local p1, v1 = Render.WorldToScreen(Vector(pv.gx, pv.gy, (pv.gz or pv.hz or 0) + 25))
		if (v0 or v1) and p0 and p1 then
			Render.Line(p0, p1, pv.col or COL_PREVIEW, 3.0)
			Render.FilledCircle(p1, 5.5, pv.col or COL_PREVIEW)
			if font and pv.tag then
				Render.Text(font, 12, pv.tag, Vec2(p1.x + 8, p1.y - 8), pv.col or COL_PREVIEW)
			end
		end
	elseif v0 and p0 and font and pv.tag then
		Render.Text(font, 12, pv.tag, Vec2(p0.x - 36, p0.y - 34), pv.col or COL_TANK)
	end
end

function D.reset()
	D.prec_hit, D.prec_block_t, D.prec_last, D.prec_free_until = false, nil, nil, nil
	D.issued_step = false
	D.step_order, D.step_dest = nil, nil
	D.running = false
	shared.dc_dodger_native_active = false
	detour_side, detour_until = 0, 0
	D.state = "idle"
	D.active = false
	D.pending = nil
	D.last_reason = ""
	D.last_preview = nil
	D.commit = nil
	shared.dc_dodger_pending = nil
	D.recentering = false
	shared.dc_spotlight_active = false
	last_hold = false
	last_move_t, last_move_x, last_move_y = 0, nil, nil
	last_move_log_t, last_move_defer_t = 0, 0
	last_escape_t = 0
	escape_sent = {}
	enemy_vel = {}
	tick_scan = {}
	stall_dirs = {}
	stall_streak = {n = 0, x = 0, y = 0, last_t = 0, yield_until = 0}
	def_cache = setmetatable({}, {__mode = "k"})
	D.light_source = nil
end

function D.set_preview(on)
	cfg.show_preview = on == true
end

function D.release()
	D.reset()
end

function D.can_cast_at(hero, ab, pt)
	if not shared.dc_dodger_native_active or not pt then return true end
	local p = Entity.GetAbsOrigin(hero)
	local dx, dy = pt.x-p.x, pt.y-p.y
	local dist = math.sqrt(dx*dx+dy*dy)
	if dist < 1 then return true end
	local range = Ability.GetCastRange and Ability.GetCastRange(ab) or 0
	if range > 0 then range = range + (NPC.GetCastRangeBonus and NPC.GetCastRangeBonus(hero) or 0) end
	if dist <= range - 8 then return true end
	if D.active or D.pending or #HAZ.safe_zones()>0 then return false end
	if #HAZ.active_list() == 0 and #HAZ.safe_zones() == 0 then return true end
	local fraction = math.min(1, math.max(32, dist-range+24)/dist)
	local x,y = p.x+dx*fraction,p.y+dy*fraction
	local def = hero_defenses(hero)
	local seg = HAZ.eval_segment(p.x,p.y,x,y,def.gt,def.ms,nil,face_time(hero,x,y,p.z),WHEEL_ORDER)
	if seg.max_danger > 0 or seg.imminent_mid or seg.outside_safe or seg.exposure > 0 then return false end
	local ok, clear = check_walkable(p.x,p.y,x,y,p.z)
	return ok and clear
end

function D.spotlight_action(hero, tx, ty)
	local p = Entity.GetAbsOrigin(hero)
	local sz = nearest_spotlight(p.x,p.y)
	if not sz or not tx or not ty then return "wait" end
	local def = hero_defenses(hero)
	local dx,dy = tx-p.x,ty-p.y
	local dist = math.sqrt(dx*dx+dy*dy)
	local range = (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus and NPC.GetAttackRangeBonus(hero) or 0)
	if dist <= range-8 then return "attack" end
	local radius = light_core(sz)-10

	if math.sqrt((tx-sz.x)^2+(ty-sz.y)^2)>radius+range-8 then return "wait" end
	local step = math.min(dist,math.max(28,dist-range+24),def.ms*0.52)
	local best, gain = nil, 12
	local _,blockers = collect_enemies(hero,p,false,def.gt)
	local bearing = math.atan(dy,dx)
	for _,angle in ipairs({0,0.42,-0.42,0.85,-0.85,1.25,-1.25}) do
		local x,y = p.x+step*math.cos(bearing+angle),p.y+step*math.sin(bearing+angle)
		local rx,ry = x-sz.x,y-sz.y
		local r = math.sqrt(rx*rx+ry*ry)
		if r > radius then x,y = sz.x+radius*rx/r,sz.y+radius*ry/r end
		local progress = dist-math.sqrt((tx-x)^2+(ty-y)^2)
		if progress > gain and dist-progress<=range-8 then
			local ok,clear = check_walkable(p.x,p.y,x,y,p.z)
			if ok and clear and not segment_bodyblocked(p.x,p.y,x,y,def.hull,blockers) then
				local turn = face_time(hero,x,y,p.z)
				local dt = math.min(0.65,turn+math.sqrt((x-p.x)^2+(y-p.y)^2)/def.ms+0.12)
				local fx,fy = x-sz.x-(sz.vx or 0)*dt,y-sz.y-(sz.vy or 0)*dt
				local seg = HAZ.eval_segment(p.x,p.y,x,y,def.gt,def.ms,nil,turn,WHEEL_ORDER)
				if fx*fx+fy*fy <= radius*radius and not seg.outside_safe and not seg.imminent_mid
					and seg.max_danger == 0 and seg.exposure == 0 then
					best,gain = Vector(x,y,p.z),progress
				end
			end
		end
	end
	if best then return "move",best end
	return "wait"
end

return D
end
