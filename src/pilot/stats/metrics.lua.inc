__loaders["assets.dc_stats"] = function()
local JSON = __require("assets.JSON")

local REPO = "madonchik123/dc-build-brain"
local BRANCH = "dc-brain-data"
local MIRRORS = {
	"https://raw.githubusercontent.com/" .. REPO .. "/" .. BRANCH .. "/game/%s",
	"https://fastly.jsdelivr.net/gh/" .. REPO .. "@" .. BRANCH .. "/game/%s",
	"https://cdn.jsdelivr.net/gh/" .. REPO .. "@" .. BRANCH .. "/game/%s",
}
local ROOT_MIRRORS = {
	"https://raw.githubusercontent.com/" .. REPO .. "/" .. BRANCH .. "/%s",
	"https://fastly.jsdelivr.net/gh/" .. REPO .. "@" .. BRANCH .. "/%s",
	"https://cdn.jsdelivr.net/gh/" .. REPO .. "@" .. BRANCH .. "/%s",
}
local MIN_GAMES = 12
local DIFFICULTY = {"Clown", "Joker", "Jester", "Harlequin", "Puppet King", "Insanity"}
local DIFFICULTY_RU = {"Клоун", "Джокер", "Шут", "Арлекин", "Король марионеток", "Безумие"}

local M = {
	index = nil,
	heroes = {},
	files = {},
	views = {},
	difficulty = nil,
	bar = {},
	status = "idle",
	MIN_BUYS = 5,
	MIN_OFFERS = 10,
}

local CACHE_DIR = Engine.GetCheatDirectory():gsub("[\\/]$", "") .. "\\assets\\data\\"

local function cache_path(file)
	return CACHE_DIR .. "dc_stats_" .. file:gsub("[/\\]", "_")
end

local function read_file(path)
	local f = io.open(path, "rb")
	if not f then return nil end
	local text = f:read("a")
	f:close()
	return text
end

local function write_file(path, text)
	local f = io.open(path, "wb")
	if not f then return end
	f:write(text)
	f:close()
end

local function decode(text)
	if not text or text == "" then return nil end
	local ok, data = pcall(JSON.decode, JSON, text)
	return ok and type(data) == "table" and data or nil
end

local function request_mirrors(mirrors, file, timeout, tag, accept, done)
	local i = 0
	local function try()
		i = i + 1
		if i > #mirrors then return done(nil) end
		local sent = HTTP.Request("GET", string.format(mirrors[i], file), {timeout = timeout}, function(res)
			local body = tonumber(res and res.code) == 200 and res.response or nil
			local value = accept(body)
			if value == nil then return try() end
			done(value)
		end, tag)
		if sent == false then try() end
	end
	try()
end

local function fetch(file, done)
	request_mirrors(MIRRORS, file, 15, "dc_stats", function(body)
		local data = decode(body)
		if data then write_file(cache_path(file), body) end
		return data
	end, done)
end

local REFRESH = 6 * 3600
local VERSION_POLL = 1800
local RETRY = 60
local GIVE_UP = 60

local ver_state = {local_ver = nil, checked_at = 0, busy = nil, loaded = false}

local function fetch_text(mirrors, file, done)
	request_mirrors(mirrors, file, 10, "dc_stats_ver", function(body)
		local clean = type(body) == "string" and body:match("^%s*(.-)%s*$") or nil
		if not clean or clean == "" or #clean > 64 then return nil end
		return clean
	end, done)
end

local function invalidate_all_cache()
	for _, st in pairs(M.files) do
		st.ok_at = nil
		st.failed_at = nil
	end
	M.views = {}
end

local function reload_known()
	M.load_index()
	for npc in pairs(M.heroes) do M.load_hero(npc) end
end

function M.check_version(force)
	local now = os.clock()
	if not ver_state.loaded then
		ver_state.loaded = true
		local raw = read_file(cache_path("version.txt"))
		ver_state.local_ver = type(raw) == "string" and raw:match("^%s*(.-)%s*$") or nil
		M.version = ver_state.local_ver
	end
	if ver_state.busy then
		if now - ver_state.busy < GIVE_UP then return end
		ver_state.busy = nil
	end
	if (not force) and ver_state.checked_at > 0 and (now - ver_state.checked_at) < VERSION_POLL then return end
	ver_state.busy = now
	fetch_text(ROOT_MIRRORS, "version.txt", function(remote)
		ver_state.busy = nil
		ver_state.checked_at = os.clock()
		if not remote then return end
		local prev = ver_state.local_ver
		if prev ~= remote then
			ver_state.local_ver = remote
			M.version = remote
			write_file(cache_path("version.txt"), remote)
			if prev ~= nil then
				invalidate_all_cache()
				if Log and Log.Write then
					Log.Write(string.format("[DC-Stats] Обновление базы dc-build-brain: %s -> %s", tostring(prev), tostring(remote)))
				end
				reload_known()
			elseif Log and Log.Write then
				Log.Write("[DC-Stats] Актуальная база dc-build-brain: " .. tostring(remote))
			end
		end
	end)
end

function M.force_refresh()
	invalidate_all_cache()
	ver_state.checked_at = 0
	M.status = "updating"
	M.check_version(true)
	reload_known()
	local hero = Heroes and Heroes.GetLocal and Heroes.GetLocal() or nil
	if hero then M.load_hero(NPC.GetUnitName(hero)) end
	if Log and Log.Write then
		Log.Write("[DC-Stats] Запущено принудительное обновление базы dc-build-brain...")
	end
end

local function load(file, store)
	local now = os.clock()
	local st = M.files[file]
	if not st then
		st = {}
		M.files[file] = st
		local cached = decode(read_file(cache_path(file)))
		if cached then store(cached) end
		st.cached = cached ~= nil
	end
	if st.busy then
		if now - st.busy < GIVE_UP then return end
		st.busy, st.failed_at = nil, now
	end
	if st.ok_at and now - st.ok_at < REFRESH then return end
	if st.failed_at and now - st.failed_at < RETRY then return end
	st.busy = now
	fetch(file, function(data)
		if M.files[file] ~= st then return end
		st.busy = nil
		if data then
			store(data)
			st.ok_at = os.clock()
		else
			st.failed_at = os.clock()
		end
		M.status = data and "ok" or (st.cached and "cached" or "offline")
	end)
end

function M.load_index()
	M.check_version(false)
	load("index.json", function(data)
		M.index = data
		M.views = {}
	end)
end

local hero_files = {}

function M.load_hero(npc)
	M.check_version(false)
	local file = hero_files[npc]
	if not file then
		if not npc:find("^npc_dota_hero_") then return end
		file = "heroes/" .. npc:gsub("^npc_dota_hero_", "") .. ".json"
		hero_files[npc] = file
	end
	if M.heroes[npc] == nil then M.heroes[npc] = false end
	load(file, function(data)
		M.heroes[npc] = data
		M.views = {}
	end)
end

local DIFF_CYR_LO = {
	["А"]="а",["Б"]="б",["В"]="в",["Г"]="г",["Д"]="д",["Е"]="е",["Ж"]="ж",["З"]="з",["И"]="и",["Й"]="й",["К"]="к",
	["Л"]="л",["М"]="м",["Н"]="н",["О"]="о",["П"]="п",["Р"]="р",["С"]="с",["Т"]="т",["У"]="у",["Ф"]="ф",["Х"]="х",
	["Ц"]="ц",["Ч"]="ч",["Ш"]="ш",["Щ"]="щ",["Ъ"]="ъ",["Ы"]="ы",["Ь"]="ь",["Э"]="э",["Ю"]="ю",["Я"]="я",["Ё"]="ё",
}
local function diff_lower(s)
	if type(s) ~= "string" or s == "" then return "" end
	return (s:gsub("[A-Z]", string.lower):gsub("[\208\209][\128-\191]", function(c) return DIFF_CYR_LO[c] or c end))
end

local function read_hud_difficulty()
	if not (Panorama and Panorama.GetPanelByName) then return nil end
	local function pcall1(fn, ...) local ok, r = pcall(fn, ...); return ok and r or nil end
	local found = nil
	local function check_txt(t)
		if type(t) ~= "string" or t == "" or #t > 80 then return nil end
		local lt = diff_lower(t):gsub("^.*:", ""):gsub("^%s+", ""):gsub("%s+$", "")
		if #lt > 40 then return nil end
		if lt:find("^клоун") or lt:find("^clown") then return 1 end
		if lt:find("^джокер") or lt:find("^joker") then return 2 end
		if lt:find("^шут") or lt:find("^jester") then return 3 end
		if lt:find("^арлекин") or lt:find("^harlequin") then return 4 end
		if lt:find("^король кукол") or lt:find("^король марионет") or lt:find("^puppet king") then return 5 end
		if lt:find("^безуми") or lt:find("^insanity") then
			if not lt:find("+", 1, true) then return 6 end
			local bonus = math.tointeger(lt:match("^[^%s%+]+%s*%+%s*(%d+)$") or "")
			if bonus and bonus <= math.maxinteger - 6 then return 6 + bonus end
		end
		return nil
	end
	local seen = {}
	local function walk(p, depth, in_ctx)
		if not p or found or depth > 9 or seen[p] then return end
		seen[p] = true
		if not pcall1(p.IsValid, p) then return end
		local pid = (pcall1(p.GetID, p) or ""):lower()
		local cls = pcall1(p.GetClassList, p) or {}
		local cs = type(cls) == "table" and table.concat(cls, " "):lower() or ""
		local ctx = in_ctx or pid:find("diff", 1, true) or pid:find("ascension", 1, true) or pid:find("carnival", 1, true)
			or cs:find("diff", 1, true) or cs:find("ascension", 1, true)
		if ctx and pcall1(p.GetPanelType, p) == "Label" then
			local txt = pcall1(p.GetText, p)
			local d = check_txt(txt)
			if d then found = d return end
		end
		local n = pcall1(p.GetChildCount, p) or 0
		for i = 0, n - 1 do
			local ch = pcall1(p.GetChild, p, i)
			if ch then walk(ch, depth + 1, ctx) end
		end
	end
	for _, rname in ipairs({"CustomUIRoot", "DotaHud"}) do
		local r = pcall1(Panorama.GetPanelByName, rname, false)
		if r then walk(r, 0, false) end
		if found then break end
	end
	return found
end

function M.read_difficulty()
	local tm = os.clock()
	if tm >= (M._mid_next or 0) then
		M._mid_next = tm + 1
		local okm, mid = pcall(GameRules.GetMatchID)
		mid = okm and mid and tostring(mid) or "0"
		if mid ~= "0" and M._diff_mid ~= mid then
			if M._diff_mid then M.reset() end
			M._diff_mid = mid
		end
	end
	if M.difficulty and (M._diff_from_hud or (M._diff_hud_tries or 0) >= 6) then return M.difficulty end
	local now = os.clock()
	if now < (M.difficulty_retry or 0) then return M.difficulty end
	local hero_ready = Heroes.GetLocal() ~= nil
	M.difficulty_retry = now + ((M.difficulty and hero_ready) and 5.0 or 1.0)
	if hero_ready then M._diff_hud_tries = (M._diff_hud_tries or 0) + 1 end
	local hud_d = hero_ready and (M._diff_hud_tries or 0) <= 12 and read_hud_difficulty() or nil
	local ok, raw = pcall(GameRules.GetLobbyObjectJson)
	local level = ok and type(raw) == "string" and tonumber(raw:match('"custom_difficulty"%s*:%s*(%d+)'))
	if hud_d then
		M.difficulty, M._diff_from_hud = tostring(hud_d), true
		if level and not M._diff_logged then
			M._diff_logged = true
			Log.Write(string.format("[Stats] Difficulty HUD=%d, lobby custom_difficulty=%d (lobby+1=%d)", hud_d, level, level + 1))
		end
	elseif level then
		M.difficulty = tostring(math.max(level, 1))
	end
	return M.difficulty
end

function M.difficulty_name(key, ru)
	if not key or key == "all" then return ru and "Все" or "All" end
	local n = tonumber(key) or 0
	local names = ru and DIFFICULTY_RU or DIFFICULTY
	return (names[math.min(n, 6)] or "?") .. (n > 6 and (" +" .. (n - 6)) or "")
end

local function make_view(d, key)
	local v = {data = d, key = key, shop = {}, items = {}, augments = {}, by_ability = {}, souvenirs = {}, dialogs = {}, path = {},
		smart_core = {}, smart_list = {}, scrolls = {}, lto = {}}
	for _, s in ipairs(d.shop or {}) do v.shop[s.item] = s end
	for _, s in ipairs(d.scrolls or {}) do v.scrolls[s.augment] = s end
	for _, s in ipairs(d.lto or {}) do v.lto[s.item] = s end
	for _, s in ipairs(d.items or {}) do v.items[s.item] = s end
	for _, s in ipairs(d.build_path or {}) do
		if (s.share or 0) >= 0.3 then v.path[s.item] = s end
	end
	local games = d.games or 0
	local base_wr = d.wr or 0.5
	if games >= 20 and type(d.items) == "table" then
		local min_n = games < 200 and math.max(15, math.floor(games * 0.08)) or math.max(25, math.floor(games * 0.06))
		local prior_k = 80.0
		local ranked = {}
		local function eval_items(min_rate, min_safe_d, allow_zero_post)
			for _, it in ipairs(d.items) do
				local n = it.n or 0
				local wr = it.wr
				local rate = it.rate or 0
				local skip_dodge_item = (it.item == "item_cyclone" or it.item == "item_wind_waker")
				if it.item and not skip_dodge_item and wr and n >= min_n and rate >= min_rate then
					local already = false
					for _, ex in ipairs(ranked) do
						if ex.item == it.item then already = true; break end
					end
					if not already then
						local post_wr = (wr * n + base_wr * prior_k) / (n + prior_k)
						local post_delta = post_wr - base_wr
						local se = math.sqrt(math.max(1e-6, wr * (1.0 - wr)) / n)
						local safe_delta = post_delta - 0.55 * se
						if safe_delta >= min_safe_d or (allow_zero_post and post_delta >= 0.0 and rate >= 0.14) then
							local r_cap = math.min(rate, 0.70)
							local eff_d = math.max(0, safe_delta)
							local score = r_cap * 0.36 + eff_d * (0.14 + 0.86 * (r_cap ^ 0.72))
							ranked[#ranked + 1] = {
								item = it.item, score = score, delta = post_delta,
								safe_delta = safe_delta, rate = rate, wr = wr, n = n,
							}
						end
					end
				end
			end
		end
		eval_items(0.08, 0.010, false)
		if #ranked < 4 then
			eval_items(0.14, -0.015, true)
		end
		table.sort(ranked, function(a, b) return a.score > b.score end)
		for rank = 1, math.min(12, #ranked) do
			local e = ranked[rank]
			e.rank = rank
			e.proven_core = (rank <= 7 and (e.rate or 0) >= 0.14)
			v.smart_core[e.item] = e
			v.smart_list[rank] = e
		end
	end
	for _, s in ipairs(d.souvenirs or {}) do v.souvenirs[s.souvenir] = s end
	for npc, options in pairs(d.dialogs or {}) do
		local t = {}
		for _, o in ipairs(options) do t[o.option] = o end
		v.dialogs[npc] = t
	end
	for _, a in ipairs(d.augments or {}) do
		v.augments[a.augment] = a
		v.by_ability[#v.by_ability + 1] = a
	end
	return v
end

function M.view(npc)
	M.load_hero(npc)
	local hero = M.heroes[npc]
	if not hero then return nil end
	local diff = M.read_difficulty()
	local cache_key = npc .. ":" .. (diff or "all")
	local v = M.views[cache_key]
	if v then return v end
	local by = hero.by_difficulty or {}
	local key = diff and by[diff] and (by[diff].games or 0) >= MIN_GAMES and diff or "all"
	if not by[key] then return nil end
	v = make_view(by[key], key)
	M.views[cache_key] = v
	return v
end

function M.augments_for(v, ability)
	local base = ability:gsub("_dc$", "")
	local list = {}
	for _, a in ipairs(v.by_ability) do
		if a.augment:sub(1, #ability + 1) == ability .. "_" or a.augment:sub(1, #base + 1) == base .. "_" then list[#list + 1] = a end
	end
	table.sort(list, function(a, b) return a.wr > b.wr end)
	return list
end

local function words(text, into)
	for w in text:lower():gmatch("%a+") do
		into[(w:gsub("s$", ""))] = true
	end
	return into
end

function M.match_augment(v, ability, lines)
	if not ability or ability == "" then return nil end
	local exact = ability:find("^item_dark_carnival_affix_")
	local base = ability:gsub("^item_dark_carnival_affix_", ""):gsub("^item_dark_carnival_", "")
	local scrolls, augments = v.scrolls or {}, v.augments or {}
	if scrolls[base] or augments[base] then return base end
	base = base:gsub("_dc$", "")
	if scrolls[base] or augments[base] then return base end
	if exact then return nil end
	local want = {}
	for _, line in ipairs(lines or {}) do words(line:match("^[^:]+") or line, want) end
	if not next(want) then return nil end
	local best, best_score, tied = nil, 0, false
	local function consider(name)
		local norm = name:gsub("_dc_", "_")
		if norm:sub(1, #base + 1) ~= base .. "_" then return end
		local score = 0
		for w in pairs(words(norm:sub(#base + 2), {})) do
			if want[w] then score = score + 1 end
		end
		if score > best_score then
			best, best_score, tied = name, score, false
		elseif score == best_score and name ~= best then
			tied = true
		end
	end
	for name in pairs(scrolls) do consider(name) end
	for name in pairs(augments) do if not scrolls[name] then consider(name) end end
	if not tied then return best end
end

function M.npc_kind(unit)
	local short = unit:gsub("^npc_dota_dark_carnival_funhouse_event_npc_", "")
	if short:find("crumpy", 1, true) then return "SouvenirDealer", short end
	return (short:gsub("_(%a)", string.upper):gsub("^%a", string.upper)), short
end

function M.tiers()
	local index = M.index
	if not index then return nil end
	local diff = M.read_difficulty()
	local key = diff and index.tiers[diff] and #index.tiers[diff] > 0 and diff or "all"
	return index.tiers[key], key, index.difficulties[key]
end

local font = Render.LoadFont("Inter", Enum.FontCreate.FONTFLAG_ANTIALIAS, 700)
M.font = font
M.GOOD = Color(120, 225, 120, 255)
M.BAD = Color(235, 105, 100, 255)
M.GOLD = Color(242, 193, 78, 255)
M.PLAIN = Color(225, 225, 230, 255)

function M.pct(rate)
	return rate and string.format("%.1f%%", rate * 100) or "–"
end

function M.tone(wr, base)
	if not wr or not base then return M.PLAIN end
	if wr > base + 0.02 then return M.GOOD end
	if wr < base - 0.02 then return M.BAD end
	return M.PLAIN
end


function M.reset()
	M.difficulty, M.difficulty_retry = nil, nil
	M._diff_from_hud, M._diff_hud_tries, M._diff_logged = nil, nil, nil
	M.views = {}
end

return M
end

