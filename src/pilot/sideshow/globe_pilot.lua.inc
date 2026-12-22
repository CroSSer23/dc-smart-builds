do
local GLOBE_DASH = "dark_carnival_rolling_globe_mad_dash"
local GLOBE_MOUNT = "modifier_dark_carnival_rolling_globe_on_ball"
local function length(x, y) return math.sqrt(x * x + y * y) end
local function dot(x, y, u, v) return x * u + y * v end
local helper

local function globe_widget()
	if not Menu or not Menu.Find then return end
	for _, tab in ipairs({"Main", ""}) do
		local ok, w = pcall(Menu.Find, "Miscellaneous", "Other", "Dark Carnival", tab, "Minigames Helpers", "Rolling Globe Helper")
		if ok and w and w.Get and w.Set then return w end
	end
end

function side.retry_globe()
	if helper and not (side.globe and side.globe.pilot) and os.clock() >= helper.retry then
		side.release_globe()
	end
end

function side.release_globe()
	if helper then
		local w = globe_widget() or helper.widget
		helper.retry = os.clock() + 1
		local ok, value = pcall(w.Get, w)
		if ok and value == false and pcall(w.Set, w, true) then ok, value = pcall(w.Get, w) end
		if ok and value == true then
			helper = nil
			Log.Write("[CarnivalPilot] Umbrella Rolling Globe Helper restored")
		end
	end
	local g = side.globe
	if g then g.pilot = nil end
end

local function take_control()
	if helper and side.globe and side.globe.pilot then return true end
	local w = globe_widget()
	if not w then return helper == nil end
	local ok, on = pcall(w.Get, w)
	if not ok or type(on) ~= "boolean" then return false end
	if on then
		if not pcall(w.Set, w, false) then return false end
		helper = {widget = w, retry = os.clock() + 1}
		local read, after = pcall(w.Get, w)
		if not read or after ~= false then return false end
		Log.Write("[CarnivalPilot] Umbrella Rolling Globe Helper paused until dismount")
	end
	return true
end

function side.sample_drop(r, p, t)
	local prev = r.sample
	if prev then
		local dt = t - prev.t
		if dt < 0.035 then return end
		if dt <= 0.55 then
			local vx, vy, vz = (p.x - prev.x) / dt, (p.y - prev.y) / dt, (prev.z - p.z) / dt
			if length(vx, vy) < 1100 and vz > 140 and vz < 900 then
				r.vx, r.vy, r.fall = vx, vy, vz
			end
		end
	end
	r.sample = {x = p.x, y = p.y, z = p.z, t = t}
end

function side.sample_drift(hero, t)
	local g = side.globe
	if not run.minigame or side.globe_done or not ui.sideshows:Get() or not Entity.IsAlive(hero)
		or NPC.IsStunned(hero) or not (NPC.HasModifier(hero, GLOBE_MOUNT) or NPC.GetAbility(hero, GLOBE_DASH)) then
		g.drift = nil
		return
	end
	local prev = g.drift
	local dt = prev and t - prev.t or 0
	if prev and prev.hero == hero and dt >= 0 and dt < 0.05 then return end
	local p, f = Entity.GetAbsOrigin(hero), Entity.GetRotation(hero):GetForward()
	local cur = {hero = hero, x = p.x, y = p.y, fx = f.x, fy = f.y, t = t}
	g.drift = cur
	if not prev or prev.hero ~= hero or dt < 0.05 or dt > 0.25 or f.x * prev.fx + f.y * prev.fy < 0.94 then return end
	local vx, vy = (p.x - prev.x) / dt, (p.y - prev.y) / dt
	if vx * vx + vy * vy > 1100 * 1100 then return end
	local against = -(vx * f.x + vy * f.y)
	if against < 55 then return end
	cur.against = against
	if prev.against and against >= prev.against * (1 - 0.6 * dt) then
		cur.since = prev.since or prev.t
		cur.confirmed = t - cur.since >= 0.16 and against >= 75
	end
end

function side.block_dash(data)
	if ui.native_games:Get() then return false end
	if not run.on or not ui.enable:Get() or not ui.sideshows:Get() or not data or not data.ability
		or data.order ~= ORDER.DOTA_UNIT_ORDER_CAST_NO_TARGET or not data.identifier
		or data.identifier == "" or data.identifier == "dc_combo" then return false end
	local hero = Heroes.GetLocal()
	if not hero or (data.npc and data.npc ~= hero) or (data.player and data.player ~= Players.GetLocal())
		or data.ability ~= NPC.GetAbility(hero, GLOBE_DASH) then return false end
	local t = now()
	local g = side.globe
	local sample = g.drift
	local allow = sample and sample.confirmed and sample.hero == hero and t >= sample.t and t - sample.t < 0.16
	if allow then
		local f = Entity.GetRotation(hero):GetForward()
		allow = f.x * sample.fx + f.y * sample.fy >= 0.94 and not NPC.IsStunned(hero)
	end
	if not g.dash_log or t >= g.dash_log then
		g.dash_log = t + 1
		log("globe dash", allow and "against drift" or "blocked: no drift", data.identifier)
	end
	return not allow
end

local function field(hero, center, t, s)
	local risks, prizes = {}, {}
	local function risk(p, r, from, until_t, marker)
		if p and length(p.x - center.x, p.y - center.y) < 2200 then
			if not marker and r >= 300 then
				for _, h in ipairs(risks) do
					if h.marker and (p.x - h.x) ^ 2 + (p.y - h.y) ^ 2 < 55 ^ 2 then
						h.r = math.max(h.r, r)
						h.stop = math.max(h.stop, until_t)
						return
					end
				end
			end
			risks[#risks + 1] = {x = p.x, y = p.y, r = r, from = from, stop = until_t, marker = marker}
		end
	end
	local peers = {}
	for _, a in ipairs(fight.heroes()) do
		if a ~= hero and Entity.IsAlive(a) and not Entity.IsDormant(a)
			and Entity.GetTeamNum(a) == Entity.GetTeamNum(hero)
			and NPC.HasModifier(a, GLOBE_MOUNT) then
			local p = Entity.GetAbsOrigin(a)
			local old = s.peers and s.peers[a]
			local dt = old and t - old.t or 0
			local vx, vy = 0, 0
			if dt > 0.04 and dt <= 0.4 then
				local dx, dy = (p.x - old.x) / dt, (p.y - old.y) / dt
				if dx * dx + dy * dy < 1050 ^ 2 then
					vx, vy = dx * 0.78 + old.vx * 0.22, dy * 0.78 + old.vy * 0.22
				end
			end
			peers[a] = {x = p.x, y = p.y, vx = vx, vy = vy, t = t}
			if (p.x - center.x) ^ 2 + (p.y - center.y) ^ 2 < 2200 ^ 2 then
				risks[#risks + 1] = {x = p.x, y = p.y, vx = vx, vy = vy, r = 215, from = 0, stop = 2.5}
			end
		end
	end
	s.peers = peers
	for _, h in pairs(side.hazards) do
		if h.expires > t then risk(h.pos, math.max(310, h.r or 0), 0, h.expires - t, h.globe_marker) end
	end
	for id, r in pairs(side.rewards) do
		if r.is_globe_drop and r.expires > t and r.pos and r.kind then
			local eta = math.max(0, (r.pos.z - center.z - 250) / (r.fall or 400) - (r.sample and t - r.sample.t or 0))
			local p = r.land_pos
			if not p or length(p.x - center.x, p.y - center.y) > 1900 then
				p = {x = r.pos.x + (r.vx or 0) * eta, y = r.pos.y + (r.vy or 0) * eta}
			end
			if r.kind == "bomb" then
				risk(p, 355, math.max(0, eta - 0.70), eta + 0.9)
				if eta < 1.6 and length(p.x - r.pos.x, p.y - r.pos.y) > 95 then
					risk(r.pos, 300, math.max(0, eta - 0.55), eta + 0.25)
				end
			elseif not r.bad and eta < 2.1 and length(p.x - center.x, p.y - center.y) < 810 then
				prizes[#prizes + 1] = {x = p.x, y = p.y, id = id, eta = eta, val = r.val}
			end
		end
	end
	return risks, prizes
end

local function sweep(h, px, py, x, y, a, b)
	local ux, uy = px - h.x, py - h.y
	local ex, ey = x - h.x, y - h.y
	if h.vx then
		local start, finish = math.min(0.82, a), math.min(0.82, b)
		ux, uy = ux - start * h.vx, uy - start * h.vy
		ex, ey = ex - finish * h.vx, ey - finish * h.vy
	end
	local dx, dy = ex - ux, ey - uy
	local lo, hi = math.max(0, (h.from - a) / (b - a)), math.min(1, (h.stop - a) / (b - a))
	local k = math.max(lo, math.min(hi, -dot(ux, uy, dx, dy) / math.max(0.0001, dx * dx + dy * dy)))
	return length(ux + dx * k, uy + dy * k) - h.r, ex, ey
end

local function plan(s, p, c, risks, prizes)
	local best, choice
	local dt = 0.12
	local decay = math.exp(-dt)
	local function candidate(ax, ay)
		local x, y, vx, vy = p.x, p.y, s.vx, s.vy
		local score = 5 * ((ax - s.ax) ^ 2 + (ay - s.ay) ^ 2)
		local gain, target, worst = 0, nil, 0
		local tx, ty = 300 * ax + s.wx, 300 * ay + s.wy
		for i = 1, 16 do
			local elapsed = i * dt
			local px, py = x, y
			x, y = x + tx * dt + (vx - tx) * (1 - decay), y + ty * dt + (vy - ty) * (1 - decay)
			vx, vy = tx + (vx - tx) * decay, ty + (vy - ty) * decay
			local d = length(x - c.x, y - c.y)
			local outward = math.max(0, dot(x - c.x, y - c.y, vx, vy) / math.max(1, d))
			local edge = d + outward * 0.42
			score = score + (d / 460) ^ 2 + math.max(0, edge - 545) ^ 2 / 550
			worst = math.max(worst, math.max(0, edge - 785) * 3)
			for _, h in ipairs(risks) do
				if elapsed >= h.from and elapsed - dt <= h.stop then
					local gap, ex, ey = sweep(h, px, py, x, y, elapsed - dt, elapsed)
					if gap < 70 then score = score + (70 - gap) ^ 2 / 420 end
					if gap < 0 then
						worst = math.max(worst, -gap)
						score = score + 4 * math.max(0, h.r - length(ex, ey))
					end
				end
			end
			for _, r in ipairs(prizes) do
				if math.abs(elapsed - r.eta) < 0.18 then
					local gap = length(x - r.x, y - r.y)
					local g = r.val * math.max(0, 1 - gap / 260) + (gap < 125 and 30 or 0)
					if r.id == s.target and g > 0 then g = g + 22 end
					if g > gain or (g == gain and target and tostring(r.id) < tostring(target)) then gain, target = g, r.id end
				end
			end
		end
		score = score + length(vx, vy) / 56 + worst * 15
		if worst == 0 then score = score - gain else target = nil end
		local urgent = worst > 0
		if not choice or (choice.emergency and not urgent) or (choice.emergency == urgent and score < best) then
			best, choice = score, {x = ax, y = ay, target = target, emergency = urgent}
		end
	end
	local coast = true
	if length(p.x - c.x, p.y - c.y) < 730 then
		for _, h in ipairs(risks) do
			if h.r >= 300 and h.from <= 0.9 and h.stop > 0 and (p.x - h.x) ^ 2 + (p.y - h.y) ^ 2 < (h.r + 32) ^ 2 then
				coast = false
				break
			end
		end
	end
	if coast then candidate(0, 0) end
	for i = 0, 23 do
		local a = i * math.pi / 12
		candidate(math.cos(a), math.sin(a))
	end
	return choice
end

local function can_dash(hero, s, p, c, t, risks)
	local sample = side.globe.drift
	if not sample or not sample.confirmed or sample.hero ~= hero or t < sample.t or t - sample.t >= 0.16 then return false end
	local f = Entity.GetRotation(hero):GetForward()
	local x, y = c.x - p.x, c.y - p.y
	local d = length(x, y)
	if d < 470 or dot(f.x, f.y, x, y) < 0.8 * d or dot(f.x, f.y, sample.fx, sample.fy) < 0.94
		or dot(s.vx, s.vy, x, y) > -70 * d then return false end
	local px, py, vx, vy = p.x, p.y, s.vx, s.vy
	local dt = 0.125
	local decay = math.exp(-dt)
	for i = 1, 20 do
		local boost = i <= 12 and 780 or 0
		local tx, ty = f.x * boost + s.wx, f.y * boost + s.wy
		local nx, ny = px + tx * dt + (vx - tx) * (1 - decay), py + ty * dt + (vy - ty) * (1 - decay)
		vx, vy = tx + (vx - tx) * decay, ty + (vy - ty) * decay
		local radius = length(nx - c.x, ny - c.y)
		local drift = math.max(0, dot(nx - c.x, ny - c.y, vx, vy) / math.max(1, radius))
		if radius > math.max(810, d + 45) or (i > 12 and radius + drift * 0.42 > 785) then return false end
		for _, h in ipairs(risks) do
			if i * dt >= h.from and (i - 1) * dt <= h.stop
				and sweep(h, px, py, nx, ny, (i - 1) * dt, i * dt) < 0 then return false end
		end
		px, py = nx, ny
	end
	return true
end

local function trace(s, p, c, t, risks, ax, ay, mode)
	if not (ui.debug and ui.debug:Get()) or t < (s.report or 0) then return end
	s.report = t + 0.65
	local nearest, kind, gap, bombs, peers = nil, "-", 9999, 0, 0
	for _, h in ipairs(risks) do
		if h.vx then peers = peers + 1 else bombs = bombs + 1 end
		local d = length(h.x - p.x, h.y - p.y) - h.r
		if d < gap then
			gap, nearest, kind = d, h, h.vx and "ball" or (h.marker and "marker" or "bomb")
		end
	end
	log("globe", string.format("%s xy=%.0f,%.0f radius=%.0f v=%.0f,%.0f wind=%.0f,%.0f aim=%.2f,%.2f bombs=%d allies=%d",
		mode, p.x, p.y, length(p.x - c.x, p.y - c.y), s.vx, s.vy, s.wx, s.wy, ax, ay, bombs, peers),
		nearest and string.format("%s=%.0f,%.0f gap=%.0f from=%.2f until=%.2f", kind, nearest.x, nearest.y, gap, nearest.from, nearest.stop) or "-")
end

function side.drive_globe(hero, t, dash)
	local g = side.globe
	local p = Entity.GetAbsOrigin(hero)
	local s = g.pilot
	if not s or t < s.t or t - s.t > 0.6 or length(p.x - s.x, p.y - s.y) > 600 then
		local center = g.center or sready.find_room_origin(hero, "globe")
		if not center or length(center.x - p.x, center.y - p.y) > 2200 then g.center = nil side.release_globe() return end
		g.center = center
		if not take_control() then return end
		s = {t = t, x = p.x, y = p.y, vx = 0, vy = 0, wx = 0, wy = 0, ax = 0, ay = 0}
		g.pilot = s
	end
	local blocked = NPC.IsStunned(hero) or NPC.HasModifier(hero, "modifier_dark_carnival_rolling_globe_mad_dash")
		or NPC.HasModifier(hero, "modifier_dark_carnival_rolling_globe_catch_breath")
	local dt = t - s.t
	if dt < 0.09 and s.started then return end
	if dt > 0 then
		local vx, vy = (p.x - s.x) / dt, (p.y - s.y) / dt
		if length(vx, vy) < 1150 then
			if s.started then
				local alpha = math.min(1, dt / 0.145)
				vx, vy = s.vx + (vx - s.vx) * alpha, s.vy + (vy - s.vy) * alpha
			end
			if s.started and not blocked and not s.blocked then
				local wx = (vx - s.vx) / dt + vx - 300 * s.ax
				local wy = (vy - s.vy) / dt + vy - 300 * s.ay
				local k = math.min(1, 700 / math.max(1, length(wx, wy)))
				s.wx, s.wy = s.wx * 0.7 + wx * k * 0.3, s.wy * 0.7 + wy * k * 0.3
			end
			s.vx, s.vy = vx, vy
		end
	end
	s.t, s.x, s.y, s.started = t, p.x, p.y, true
	s.blocked = blocked
	if blocked then s.sent = nil return end
	side.prune_fx(t)
	local risks, prizes = field(hero, g.center, t, s)
	if dash and t >= (s.dash_after or 0) and can_dash(hero, s, p, g.center, t, risks)
		and Ability.IsCastable(dash, NPC.GetMana(hero)) then
		if order(ORDER.DOTA_UNIT_ORDER_CAST_NO_TARGET, nil, nil, dash, true) then
			s.dash_after = t + 2.5
			s.report = nil
			local f = Entity.GetRotation(hero):GetForward()
			trace(s, p, g.center, t, risks, f.x, f.y, "dash")
			return
		end
	end
	local a = plan(s, p, g.center, risks, prizes)
	trace(s, p, g.center, t, risks, a.x, a.y, a.emergency and "evade" or (a.target and "catch" or "roll"))
	local change = length(a.x - s.ax, a.y - s.ay)
	if s.sent and not a.emergency and change < 0.33 and t - s.sent < 0.42 then return end
	if s.sent and change < 0.05 and t - s.sent < 0.21 then return end
	local goal = Vector(p.x + 370 * a.x, p.y + 370 * a.y, p.z)
	if order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, goal, nil, true) then
		s.ax, s.ay, s.target, s.sent = a.x, a.y, a.target, t
	end
end
end
