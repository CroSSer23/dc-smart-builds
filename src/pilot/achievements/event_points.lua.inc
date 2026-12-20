function M.mark_diff5(hero_short)
	M.load()
	if not hero_short then return false end
	local h = diff5_key(hero_short)
	if h == "" or M.diff5_heroes[h] then return false end
	M.diff5_heroes[h] = true
	M.pending_diff5[h] = os.time()
	M.save()
	Log.Write("[DC-Ach] Зачтён герой для 5+ сложности: " .. h .. string.format(" (всего %d/31)", tbl_count(M.diff5_heroes)))
	return true
end

local ok_stats, stats_pb = pcall(__require, "protobuf")
local stats_name = "CMsgClientToGCDarkCarnivalGetPlayerStats"
local pending_stats, last_request
local antiques = {
	[940] = "item_wand_of_the_brine",
	[12299] = "item_dc_paladin_sword",
	[12305] = "item_dc_spell_prism",
	[12307] = "item_dc_timeless_relic",
	[12311] = "item_dc_elven_tunic",
	[12322] = "item_watchers_gaze",
	[12326] = "item_treads_of_ermacor",
	[12328] = "item_dc_vambrace",
	[12330] = "item_slippers_of_the_abyss",
	[12335] = "item_necronomicon_4",
	[12340] = "item_dc_penta_edged_sword",
	[12342] = "item_dc_trickster_cloak",
	[12344] = "item_dc_havoc_hammer",
	[12348] = "item_dc_telescope",
	[12354] = "item_dc_ballista",
	[12356] = "item_dc_giants_ring",
	[12657] = "item_dc_minotaur_horn",
	[12709] = "item_dc_force_boots",
	[12724] = "item_dc_khanda",
	[12761] = "item_dc_princes_knife",
	[13244] = "item_dc_trident",
	[13404] = "item_dc_devils_will",
	[13450] = "item_dc_apex",
	[13452] = "item_dc_arcanists_armor",
	[13454] = "item_dc_vindicators_axe",
	[13456] = "item_dc_vermillion_robe",
}
local souvenirs = {}
for name, id in pairs(__require("assets.dc_item_ids")) do
	if name:match("^item_dark_carnival_relic_") then
		souvenirs[id] = clean_souvenir_key(name)
	elseif M.RELIC_ITEMS[name] and not antiques[id] then
		antiques[id] = name
	end
end

local function stats_ready()
	return ok_stats and stats_pb and stats_pb.decodeToJSON and GC and GC.SendMessage
end

local function request_stats()
	if not stats_ready() then return false end
	local t = os.time()
	if last_request and t >= last_request and t - last_request < 10 then return false end
	local owner, epoch = M.load(true)
	if not owner then return false end
	local req
	if stats_pb.encode then
		req = stats_pb.encode(stats_name, {})
	elseif stats_pb.encodeFromJSON then
		req = stats_pb.encodeFromJSON(stats_name, "{}")
	end
	if type(req) ~= "table" or not req.binary then
		if not M.gc_req_logged then M.gc_req_logged = true Log.Write("[DC-Ach] GC stats: encode failed") end
		return false
	end
	last_request = t
	pending_stats = {owner = owner, epoch = epoch, sent = t}
	return GC.SendMessage(req.binary, 9143, req.size) ~= false
end

local gc_fail_logged = false
function M.request_gc_sync()
	local previous = pending_stats
	local ok, sent = pcall(request_stats)
	if ok and sent then return true end
	if not gc_fail_logged and not stats_ready() then
		gc_fail_logged = true
		Log.Write("[DC-Ach] GC stats unavailable: protobuf=" .. tostring(ok_stats and stats_pb ~= nil) .. " GC.SendMessage=" .. tostring(GC ~= nil and GC.SendMessage ~= nil))
	end
	if pending_stats ~= previous then pending_stats = nil end
	return false
end

local function collect_ids(rows, keys, additions)
	if rows == nil then return true end
	if type(rows) ~= "table" then return false end
	local n = 0
	for i, raw in pairs(rows) do
		local id = math.tointeger(tonumber(raw))
		if math.type(i) ~= "integer" or i < 1 or i > #rows or not id or id <= 0 then return false end
		n = n + 1
		additions[keys[id] or ("gc_" .. id)] = true
	end
	return n == #rows
end

function M.receive_gc_stats(msg)
	local request = pending_stats
	if not request or not msg or tonumber(msg.msg_type) ~= 9144 then return end
	local age = os.time() - request.sent
	if age < 0 or age > 8 then pending_stats = nil return end
	if not msg.binary_buffer_recv or type(msg.size) ~= "number" or msg.size <= 0 then return end
	local owner, epoch = M.load(true)
	if owner ~= request.owner or epoch ~= request.epoch then pending_stats = nil return end
	local data = j_decode(stats_pb.decodeToJSON(stats_name .. "Response", msg.binary_buffer_recv, msg.size))
	if not data or not (data.collected_souvenir_ids or data.collected_antique_ids) then Log.Write("[DC-Ach] GC stats reply unreadable, size " .. tostring(msg.size)) end
	if not data or (data.account_id ~= nil and tonumber(data.account_id) ~= owner) then return end
	if data.result ~= nil and tonumber(data.result) ~= 1 then return end
	if data.eresult ~= nil and tonumber(data.eresult) ~= 1 then return end
	if data.collected_souvenir_ids == nil and data.collected_antique_ids == nil then return end
	local sv, rl = {}, {}
	if not collect_ids(data.collected_souvenir_ids, souvenirs, sv)
		or not collect_ids(data.collected_antique_ids, antiques, rl) then return end
	pending_stats = nil
	if data.collected_souvenir_ids ~= nil then
		for k in pairs(sv) do M.pending_souvenirs[k] = nil end
	end
	local function same_set(a, b)
		for k, v in pairs(a) do if v and not b[k] then return false end end
		for k, v in pairs(b) do if v and not a[k] then return false end end
		return true
	end
	local changed = not M.gc_synced
	if data.collected_souvenir_ids ~= nil and not same_set(M.souvenirs, sv) then M.souvenirs, changed = sv, true end
	if data.collected_antique_ids ~= nil and not same_set(M.relics, rl) then M.relics, changed = rl, true end
	M.gc_synced = true
	Log.Write(string.format("[DC-Ach] GC sync: souvenirs %d, relics %d", tbl_count(M.souvenirs), tbl_count(M.relics)))
	if changed then M.save() end
	return changed
end

local gc_heroes = {
	[14231] = "axe",
	[14232] = "crystal_maiden",
	[14233] = "dark_seer",
	[14234] = "gyrocopter",
	[14235] = "hoodwink",
	[14236] = "invoker",
	[14237] = "kez",
	[14238] = "kunkka",
	[14239] = "largo",
	[14240] = "legion_commander",
	[14241] = "lina",
	[14242] = "marci",
	[14243] = "mirana",
	[14244] = "muerta",
	[14245] = "shredder",
	[14246] = "snapfire",
	[14247] = "sniper",
	[14248] = "techies",
	[14249] = "troll_warlord",
	[14250] = "venomancer",
	[14251] = "void_spirit",
	[14252] = "arc_warden",
	[14253] = "bex",
	[14254] = "dawnbreaker",
	[14255] = "dazzle",
	[14256] = "keeper_of_the_light",
	[14257] = "mars",
	[14258] = "oracle",
	[14259] = "spirit_breaker",
	[14260] = "ursa",
	[14261] = "windrunner",
}
M.GC_DIFF5_HEROES = gc_heroes

function M.on_gc_event_points(response)
	local owner = M.load(true)
	if not owner or type(response) ~= "table" or response.event_id ~= 54 or tonumber(response.account_id) ~= owner then return nil end
	local rows = response.completed_actions
	if type(rows) ~= "table" then return nil, true end
	local actions, count, complete = {}, 0, true
	for index, row in pairs(rows) do
		if math.type(index) == "integer" and index >= 1 and type(row) == "table" then
			count = count + 1
			local id = math.tointeger(tonumber(row.action_id))
			local times = row.times_completed == nil and 1 or math.tointeger(tonumber(row.times_completed))
			if not id or id <= 0 or id > 0xffffffff then
				complete = false
			elseif not times or times < 0 or times > 0xffffffff or actions[id] ~= nil then
				complete, actions[id] = false, false
			else
				actions[id] = times
			end
			if index > #rows then complete = false end
		else
			complete = false
		end
	end
	local meta = {}
	for k, v in pairs(response) do
		if type(v) ~= "table" then
			meta[tostring(k)] = v
		elseif k ~= "completed_actions" then
			meta[tostring(k) .. "_len"] = #v
		end
	end
	M.gc_meta = meta
	local changed = false
	for id, times in pairs(actions) do
		if times and times > 0 then
			local sk = tostring(id)
			if times > (tonumber(M.gc_actions[sk]) or 0) then
				M.gc_actions[sk] = times
				changed = true
			end
		end
	end
	if complete and count == #rows then
		local d5 = {}
		for id, times in pairs(actions) do
			local h = times and times > 0 and (gc_heroes[id] or (id >= 14400 and id <= 14430 and M.DIFF5_HERO_ORDER[id - 14400 + 1]))
			if h then d5[h] = true end
		end
		local now_t = os.time()
		for h, stamp in pairs(M.pending_diff5) do
			local age = now_t - (tonumber(stamp) or 0)
			if d5[h] or age < 0 or age > 1800 then
				M.pending_diff5[h], changed = nil, true
			else
				d5[h] = true
			end
		end
		local differs = false
		for h in pairs(d5) do if not M.diff5_heroes[h] then differs = true end end
		for h, v in pairs(M.diff5_heroes) do if v and not d5[h] then differs = true end end
		if differs then M.diff5_heroes, changed = d5, true end
	end
	if changed then M.save() end
	return complete and count == #rows and actions or nil, true
end

