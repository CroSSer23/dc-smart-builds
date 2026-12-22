__modules[#__modules + 1] = {"run_memory", (function()
local M = {revision = 0}
local shared = __require("assets.dc_shared")
local json = __require("assets.JSON")
local SECTION, KEEP, MAX_PROFILES, MAX_SEEN = "dc_pilot_memory", 8, 96, 24
local CAUSES = {"crowd", "exit", "boss", "blocked", "combat", "unknown"}
local LEARNED = {"crowd", "exit", "boss"}
local RUN = {"deaths", "crowd", "exit", "boss", "blocked", "combat", "unknown", "round", "duration", "finish"}
local MAX = {deaths = 9999, round = 999, duration = 86400, finish = 9999999999}
local profiles, seen, pending, frozen = {}, {}, {}, {}
local imported, offset, next_step, last_size, fails, gone, known = false, 0, 0, 0, 0, 0, {}
local complete, stored, resets, dirty, unsaved, next_flush = false, nil, {}, {}, false, 0
function M.enabled() return false end
function M.recording() return true end

local function clamp(v, hi)
	v = tonumber(v)
	if not v or v ~= v or v < 0 then return 0 end
	return math.floor(math.min(v, hi))
end
local function parse(s, hi)
	if type(s) ~= "string" or #s > 10 or not s:find("^%d+$") then return nil end
	local v = math.tointeger(tonumber(s))
	return v and v <= hi and v or nil
end
local function split(s, sep)
	local out = {}
	for part in (s .. sep):gmatch("(.-)%" .. sep) do out[#out + 1] = part end
	return out
end
local function read(name, limit)
	local ok, s = pcall(Config.ReadString, SECTION, name, "")
	return ok and type(s) == "string" and #s <= limit and s or ""
end
local function write(name, value)
	local ok, done = pcall(Config.WriteString, SECTION, name, value)
	if not ok or done == false then return false end
	local read_ok, s = pcall(Config.ReadString, SECTION, name, "\0")
	return read_ok and s == value
end
local function key_of(hero, difficulty)
	local name = type(hero) == "string" and hero:gsub("^npc_dota_hero_", ""):gsub("_dc$", "") or ""
	local d = math.tointeger(tonumber(difficulty))
	if #name > 40 or not name:find("^[a-z][a-z0-9_]*$") or not d or d < 1 or d > 99 then return nil end
	return name .. "_d" .. d, name, d
end
local function blank(key, hero, difficulty)
	local p = {key = key, hero = hero, difficulty = difficulty, wins = 0, losses = 0, deaths = 0, best_round = 0,
		causes = {}, levels = {}, runs = {}}
	for _, c in ipairs(CAUSES) do p.causes[c] = 0 end
	for _, c in ipairs(LEARNED) do p.levels[c] = 0 end
	return p
end
local function list(t, names)
	local out = {}
	for i, n in ipairs(names) do out[i] = string.format("%d", t[n]) end
	return out
end
local function encode(p)
	local runs = {}
	for i, r in ipairs(p.runs) do runs[i] = r.id .. ":" .. (r.result == "win" and "w" or "l") .. ":" .. r.used .. ":" .. table.concat(list(r, RUN), ":") end
	return table.concat({"1", string.format("%d,%d,%d,%d", p.wins, p.losses, p.deaths, p.best_round),
		table.concat(list(p.causes, CAUSES), ","), table.concat(list(p.levels, LEARNED), ","), table.concat(runs, "|")}, ";")
end
local function decode(key, raw)
	local name, d = key:match("^([a-z][a-z0-9_]*)_d(%d%d?)$")
	local parts = split(raw, ";")
	if not name or #parts ~= 5 or parts[1] ~= "1" then return nil end
	local p = blank(key, name, tonumber(d))
	local head, causes, levels = split(parts[2], ","), split(parts[3], ","), split(parts[4], ",")
	if #head ~= 4 or #causes ~= #CAUSES or #levels ~= #LEARNED then return nil end
	p.wins, p.losses, p.deaths, p.best_round = parse(head[1], 999999), parse(head[2], 999999), parse(head[3], 9999999), parse(head[4], 999)
	if not (p.wins and p.losses and p.deaths and p.best_round) then return nil end
	for i, c in ipairs(CAUSES) do
		p.causes[c] = parse(causes[i], 9999999)
		if not p.causes[c] then return nil end
	end
	for i, c in ipairs(LEARNED) do
		p.levels[c] = parse(levels[i], 3)
		if not p.levels[c] then return nil end
	end
	if parts[5] == "" then return p end
	for _, text in ipairs(split(parts[5], "|")) do
		local f = split(text, ":")
		if #f ~= #RUN + 3 or #p.runs >= KEEP or #f[1] > 24 or not f[1]:find("^%w+$") or (f[2] ~= "w" and f[2] ~= "l") or not f[3]:find("^[0-3][0-3][0-3]$") then return nil end
		local r = {id = f[1], result = f[2] == "w" and "win" or "loss", used = f[3]}
		for i, n in ipairs(RUN) do
			r[n] = parse(f[i + 3], MAX[n] or 9999)
			if not r[n] then return nil end
		end
		p.runs[#p.runs + 1] = r
	end
	return p
end
local function names(t)
	local keys = {}
	for k in pairs(t) do keys[#keys + 1] = k end
	table.sort(keys)
	return table.concat(keys, ",")
end
local function flush()
	unsaved = true
	local flag, blocked = read("imported", 8), false
	if flag ~= "0" and not (complete and flag == "1") and not write("imported", "0") then return end
	for key in pairs(dirty) do
		local p = profiles[key]
		if write(key, p and encode(p) or "") then dirty[key] = nil
		elseif p then blocked = true end
	end
	if blocked or not (write("index", names(profiles)) and write("resets", names(resets)) and write("seen", table.concat(seen, ","))) then return end
	unsaved = next(dirty) ~= nil or (complete and not write("imported", "1"))
end
local function save(p)
	dirty[p.key] = true
	flush()
end
local function last_finish(p)
	local r = p.runs[#p.runs]
	return r and r.finish or 0
end
local function trim()
	local n, oldest = 0, nil
	for _, p in pairs(profiles) do
		n = n + 1
		if not oldest or last_finish(p) < last_finish(oldest) then oldest = p end
	end
	if n > MAX_PROFILES then
		profiles[oldest.key] = nil
		dirty[oldest.key] = true
	end
end

local function digest(record)
	if type(record) ~= "table" or (record.result ~= "win" and record.result ~= "loss") or type(record.deaths) ~= "table" then return nil end
	local key, hero, difficulty = key_of(record.hero, record.difficulty)
	if not key then return nil end
	local id = record.match_id ~= nil and tostring(record.match_id) or ""
	if id == "0" or #id > 24 or not id:find("^%w+$") then id = "s" .. clamp(record.started, MAX.finish) end
	local r = {id = id, result = record.result, deaths = 0, round = clamp(record.max_round or record.round, MAX.round),
		duration = clamp((tonumber(record.last) or 0) - (tonumber(record.first) or 0), MAX.duration)}
	r.finish = clamp((tonumber(record.started) or 0) + r.duration, MAX.finish)
	local m = type(record.memory) == "table" and record.memory or {}
	r.used = clamp(m.crowd, 3) .. clamp(m.exit, 3) .. clamp(m.boss, 3)
	for _, c in ipairs(CAUSES) do r[c] = 0 end
	for _, d in ipairs(record.deaths) do
		local room = type(d) == "table" and tostring(d.room or "") or "minigame_"
		local minigame = room:find("^bonus_") or room:find("^sideshow_") or room:find("^minigame_")
		if not minigame and not d.minigame and d.context ~= "minigame" and r.deaths < MAX.deaths then
			r.deaths = r.deaths + 1
			if d.task ~= "paused" and d.task ~= "dodge_manual" and r[d.context] and MAX[d.context] == nil then r[d.context] = r[d.context] + 1 end
		end
	end
	local met = record.boss_met
	if met == nil then met = r.round >= 4 end
	local partial = (tonumber(record.first) or 0) > 300 or clamp(record.off_ticks, MAX.finish) * 0.1 > 0.2 * r.duration
	return key, hero, difficulty, r, met == true or r.boss > 0, partial
end
local function capped(r, i, c) return r ~= nil and r.used:sub(i, i) == "3" and r[c] >= 2 end
local function learn(p, r, met, partial)
	if r.round < 3 then return end
	for i, c in ipairs(LEARNED) do
		if c ~= "boss" or met then
			if capped(r, i, c) and capped(p.runs[#p.runs], i, c) and capped(p.runs[#p.runs - 1], i, c) then p.levels[c] = 0
			elseif r[c] >= 2 then p.levels[c] = math.min(3, p.levels[c] + 1)
			elseif r[c] == 0 and not partial then p.levels[c] = math.max(0, p.levels[c] - 1) end
		end
	end
end
local function add_run(key, hero, difficulty, r, met, partial)
	if known and known[r.id] then return false end
	for _, id in ipairs(seen) do if id == r.id then return false end end
	local p = profiles[key] or blank(key, hero, difficulty)
	for _, old in ipairs(p.runs) do if old.id == r.id then return false end end
	if known then known[r.id] = true end
	profiles[key] = p
	if r.result == "win" then p.wins = p.wins + 1 else p.losses = p.losses + 1 end
	p.deaths, p.best_round = p.deaths + r.deaths, math.max(p.best_round, r.round)
	for _, c in ipairs(CAUSES) do p.causes[c] = p.causes[c] + r[c] end
	learn(p, r, met, partial)
	p.runs[#p.runs + 1] = r
	if #p.runs > KEEP then table.remove(p.runs, 1) end
	seen[#seen + 1] = r.id
	if #seen > MAX_SEEN then table.remove(seen, 1) end
	trim()
	return p
end
local function add(record)
	local key, hero, difficulty, r, met, partial = digest(record)
	return key and add_run(key, hero, difficulty, r, met, partial)
end

function M.note_run(record)
	if not imported then
		pending[#pending + 1] = record
		return
	end
	local p = add(record)
	if not p then return end
	save(p)
	M.revision = M.revision + 1
end
function M.start_run(hero, difficulty, saved)
	frozen = {}
	M.current = {hero = hero, difficulty = difficulty}
	M.revision = M.revision + 1
	local source = saved
	if type(source) ~= "table" then
		if not M.enabled() then return nil end
		local p = profiles[key_of(hero, difficulty) or ""]
		source = imported and p and p.levels or {}
	end
	for _, c in ipairs(LEARNED) do frozen[c] = clamp(source[c], 3) end
	return {crowd = frozen.crowd, exit = frozen.exit, boss = frozen.boss}
end
function M.end_run()
	if next(frozen) == nil then return end
	frozen = {}
	M.revision = M.revision + 1
end
function M.active()
	if not M.enabled() or next(frozen) == nil then return nil end
	return {crowd = frozen.crowd, exit = frozen.exit, boss = frozen.boss}
end
function M.level(cause)
	local run = shared.run
	return M.enabled() and run and run.on and frozen[cause] or 0
end
function M.ready() return imported end
function M.profile(hero, difficulty) return profiles[key_of(hero, difficulty) or ""] end
function M.profiles()
	local out = {}
	for _, p in pairs(profiles) do out[#out + 1] = p end
	table.sort(out, function(a, b)
		local x, y = a.wins + a.losses, b.wins + b.losses
		if x ~= y then return x > y end
		return a.key < b.key
	end)
	return out
end
function M.recent(n)
	local out = {}
	for _, p in pairs(profiles) do
		for _, r in ipairs(p.runs) do out[#out + 1] = {hero = p.hero, difficulty = p.difficulty, run = r} end
	end
	table.sort(out, function(a, b)
		if a.run.finish ~= b.run.finish then return a.run.finish > b.run.finish end
		return a.run.id > b.run.id
	end)
	for i = #out, n + 1, -1 do out[i] = nil end
	return out
end
function M.totals()
	local t = {runs = 0, wins = 0, losses = 0, deaths = 0, causes = {}}
	for _, c in ipairs(CAUSES) do t.causes[c] = 0 end
	for _, p in pairs(profiles) do
		t.wins, t.losses, t.deaths = t.wins + p.wins, t.losses + p.losses, t.deaths + p.deaths
		for _, c in ipairs(CAUSES) do t.causes[c] = t.causes[c] + p.causes[c] end
	end
	t.runs = t.wins + t.losses
	return t
end
function M.reset(hero, difficulty)
	local p = M.profile(hero, difficulty)
	if not imported or not p then return false end
	for _, c in ipairs(LEARNED) do p.levels[c] = 0 end
	if not complete then resets[p.key] = true end
	save(p)
	M.revision = M.revision + 1
	return true
end
function M.reset_all()
	for k in pairs(profiles) do dirty[k] = true end
	for k in pairs(stored and stored.profiles or {}) do dirty[k] = true end
	profiles, pending, resets, stored, imported, complete, known = {}, {}, {}, nil, true, true, nil
	flush()
	M.revision = M.revision + 1
	return true
end

local function merge_stored()
	for key, old in pairs(stored.profiles) do
		for _, r in ipairs(old.runs) do add_run(key, old.hero, old.difficulty, r, r.boss > 0 or r.round >= 4, true) end
		local p = profiles[key]
		if p then
			for _, n in ipairs({"wins", "losses", "deaths", "best_round"}) do p[n] = math.max(p[n], old[n]) end
			for _, c in ipairs(CAUSES) do p.causes[c] = math.max(p.causes[c], old.causes[c]) end
			if resets[key] then p.levels = old.levels end
		else
			profiles[key] = old
			trim()
		end
	end
end
local function finish_import(confirmed)
	complete = confirmed
	if confirmed then
		merge_stored()
		resets = {}
	elseif next(stored.profiles) ~= nil then
		profiles, seen, known = stored.profiles, stored.seen, nil
	end
	for _, record in ipairs(pending) do add(record) end
	pending, stored, known, imported = {}, nil, nil, true
	for key in pairs(profiles) do dirty[key] = true end
	flush()
	M.revision = M.revision + 1
end
local function import_step()
	local f, why, code = io.open(Engine.GetCheatDirectory():gsub("[\\/]$", "") .. "\\dc_pilot_runs.jsonl", "rb")
	if not f then
		if code == 2 or tostring(why):find("No such file", 1, true) then gone = gone + 1 end
		error("journal")
	end
	local size = f:seek("end") or 0
	if size < last_size then offset = 0 end
	last_size = size
	f:seek("set", offset)
	local line = f:read("L")
	f:close()
	if not line then return finish_import(true) end
	offset = offset + #line
	if line:find('"result":"win"', 1, true) or line:find('"result":"loss"', 1, true) then
		local ok, record = pcall(json.decode, json, line)
		if ok then add(record) end
	end
end
function M.OnFrame()
	local t = os.clock()
	if imported then
		if unsaved and t >= next_flush then
			next_flush = t + 5
			flush()
		end
		return
	end
	if t < next_step then return end
	next_step = t + 0.1
	local ok, ingame = pcall(Engine.IsInGame)
	if not ok or ingame then return end
	local before, missing = offset, gone
	fails = (pcall(import_step) or offset > before) and 0 or fails + 1
	if gone == missing then gone = 0 end
	if fails >= 5 and not imported then finish_import(gone >= 5 and last_size == 0) end
end

for key in read("index", 8192):gmatch("[^,]+") do
	local p = not profiles[key] and #key <= 48 and decode(key, read(key, 2048)) or nil
	if p then profiles[key] = p end
end
for id in read("seen", 1024):gmatch("%w+") do
	if #seen < MAX_SEEN then seen[#seen + 1] = id end
end
for key in read("resets", 8192):gmatch("[^,]+") do resets[key] = true end
complete = read("imported", 8) == "1" or read("imported", 8) ~= "0" and next(profiles) ~= nil
imported = complete
if complete then known, resets = nil, {}
else stored, profiles, seen = {profiles = profiles, seen = seen}, {}, {} end
shared.run_memory, shared.memory_level = M, M.level
return M
end)()}
