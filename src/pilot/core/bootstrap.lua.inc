
local DC_VERSION = "1.5.10"

local Config = (function()
	local c = type(Config) == "table" and Config or {}
	local mem = {}
	local function slot(s, n) return tostring(s) .. "\0" .. tostring(n) end
	local rs, ri, ws, wi = c.ReadString, c.ReadInt, c.WriteString, c.WriteInt
	if not (rs and ri and ws and wi) and Log and Log.Write then
		Log.Write("[CarnivalPilot] Config API missing, settings kept in memory")
	end
	if not (rs and ws) then rs, ws = nil, nil end
	if not (ri and wi) then ri, wi = nil, nil end
	return {
		ReadString = rs or function(s, n, d)
			local v = mem[slot(s, n)]
			if v == nil then return d end
			return tostring(v)
		end,
		ReadInt = ri or function(s, n, d) return tonumber(mem[slot(s, n)]) or d end,
		WriteString = ws or function(s, n, v) mem[slot(s, n)] = v end,
		WriteInt = wi or function(s, n, v) mem[slot(s, n)] = v end,
	}
end)()

local __loaders, __loaded = {}, {}
local function __require(name)
	local m = __loaded[name]
	if m == nil then
		local loader = __loaders[name]
		if not loader then return require(name) end
		m = loader()
		__loaded[name] = m
	end
	return m
end

local function __tipwrap(s)
	if type(s) ~= "string" then return s end
	local out = {}
	for line in (s .. "\n"):gmatch("(.-)\n") do
		local cur, n = {}, 0
		for w in line:gmatch("[^ \t\r]+") do
			local wl = utf8.len(w) or #w
			if n > 0 and n + 1 + wl > 70 then
				out[#out + 1] = table.concat(cur, " ")
				cur, n = {}, 0
			end
			cur[#cur + 1] = w
			n = n + (n > 0 and 1 or 0) + wl
		end
		out[#out + 1] = table.concat(cur, " ")
	end
	return table.concat(out, "\n")
end

local __pchan = {}
local __pchan_cls, __pchan_names = {}, {}

function __reset_pchan(suppress_s)
	if suppress_s then
		__pchan.off_until = os.clock() + suppress_s
		for _, s in pairs(__pchan) do
			if type(s) == "table" then s.cf = nil end
		end
		return
	end
	for k in pairs(__pchan) do __pchan[k] = nil end
end

function __hero_channel_like(hero)
	if not hero then return false end
	local idx = Entity.GetIndex(hero)
	local s = __pchan[idx]
	if not s then
		s = {sig = nil, since = 0, cf = nil, cv = false}
		__pchan[idx] = s
	end
	local f = GlobalVars.GetFrameCount()
	if s.cf == f then return s.cv end
	if NPC.IsChannellingAbility(hero) then
		s.sig, s.since = nil, 0
		s.cf, s.cv = f, true
		return true
	end
	if __pchan.off_until and os.clock() < __pchan.off_until then
		s.cf, s.cv = f, false
		return false
	end
	local PSEUDO_CAP = 6.5
	local names, n = __pchan_names, 0
	for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
		local dur = Modifier.GetDuration(m) or 0
		if dur >= 0 and dur <= 10.5 then
			local raw = Modifier.GetName(m) or ""
			local mn = __pchan_cls[raw]
			if mn == nil then
				mn = raw:lower()
				local is_post_or_buff = mn:find("complete", 1, true) or mn:find("captured", 1, true)
					or mn:find("buff", 1, true) or mn:find("bonus", 1, true) or mn:find("cooldown", 1, true)
					or mn:find("reward", 1, true) or mn:find("aura", 1, true) or mn:find("done", 1, true)
					or mn:find("finished", 1, true) or mn:find("speed", 1, true) or mn:find("damage", 1, true)
					or mn:find("armor", 1, true) or mn:find("regen", 1, true) or mn:find("heal", 1, true)
					or mn:find("affix", 1, true) or mn:find("watcher", 1, true) or mn:find("souvenir", 1, true)
				if is_post_or_buff or not (mn:find("channel_outpost", 1, true) or mn:find("channeling", 1, true)
					or mn:find("channelling", 1, true) or mn:find("capturing", 1, true)
					or mn:find("open_chest", 1, true) or mn:find("channel_chest", 1, true)
					or mn:find("teleport_then_delete", 1, true)) then
					mn = false
				end
				__pchan_cls[raw] = mn
			end
			if mn then
				n = n + 1
				names[n] = mn
			end
		end
	end
	for i = #names, n + 1, -1 do names[i] = nil end
	local res
	if n == 0 then
		s.sig, s.since = nil, 0
		res = false
	else
		table.sort(names)
		local sig = table.concat(names, "|")
		local t = os.clock()
		if s.sig ~= sig then
			s.sig, s.since = sig, t
			res = true
		else
			res = (t - (s.since or t)) <= PSEUDO_CAP
		end
	end
	s.cf, s.cv = f, res
	return res
end

