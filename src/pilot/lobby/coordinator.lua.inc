local function decode(name, msg)
	if not (protobuf and protobuf.decodeToJSON) then return nil end
	local ok, js = pcall(protobuf.decodeToJSON, name, msg.binary_buffer_recv, msg.size)
	if not (ok and js) then return nil end
	return json_decode(js)
end

local function own_reply(name, msg)
	local r = decode(name, msg)
	if not r or (r.account_id ~= nil and tonumber(r.account_id) ~= gc.account) then return nil end
	return r
end

function autoplay.OnGCMessage(msg)
	if not (msg and msg.binary_buffer_recv) then return true end
	local t = msg.msg_type
	if t ~= MSG.points_reply and t ~= MSG.buy_level_reply and t ~= MSG.unlock_reply and t ~= MSG.save_reply and t ~= 8945 then return true end
	if not account_id(true) then return true end
	if t == 8945 then
		ticket_accept(decode("CMsgClientToGCOverworldGetUserDataResponse", msg))
		return true
	end
	local age = gc.sent_at and os.difftime(os.time(), gc.sent_at)
	local expected = gc.pending == t and age and age >= 0 and age <= 6 and now() - gc.pending_since <= 6
	if t == MSG.points_reply then
		local r = decode("CMsgDOTAGetEventPointsResponse", msg)
		local season = type(r) == "table" and tonumber(r.event_id) == EVENT_ID and tonumber(r.account_id) == gc.account and tonumber(r.active_season_id)
		if season and season > 0 then gc.season = season end
		local actions, matched = ACH.on_gc_event_points(r)
		if actions then
			read_points(actions, expected)
			if expected then gc.pending = nil end
		elseif matched then
			gc.points_at = nil
		end
		return true
	end
	if not expected then return true end
	if t == MSG.buy_level_reply then
		local r = own_reply("CMsgClientToGCDarkCarnivalPurchaseBlessingLevelResponse", msg)
		if not r then return true end
		gc.pending, gc.known = nil, false
		if r.result ~= nil and r.result ~= "k_eSuccess" then gc.buy_fail_until = now() + 60 end
		Log.Write("[DCAutoplay] buy points: " .. tostring(r.result) .. " level " .. tostring(r.blessing_level))
	elseif t == MSG.unlock_reply then
		local r = own_reply("CMsgClientToGCDarkCarnivalPurchaseHeroUnlockResponse", msg)
		if not r then return true end
		gc.pending, gc.known = nil, false
		if r.result ~= nil and r.result ~= "k_eSuccess" then gc.unlock_fail_until = now() + 60 end
		Log.Write("[DCAutoplay] unlock: " .. tostring(r.result))
	elseif t == MSG.save_reply then
		local r = own_reply("CMsgClientToGCDarkCarnivalSaveActivatedBlessingsResponse", msg)
		if not r then return true end
		gc.pending, gc.saved = nil, true
		Log.Write("[DCAutoplay] save upgrades: " .. tostring(r.result))
	end
	return true
end

local function hero_by_id(id)
	if not id or id <= 0 then return nil end
	for name in pairs(HEROES) do
		if hero_id(name) == id then return name end
	end
end

local function my_slot_index()
	local lp = Players.GetLocal()
	if not lp then return 1, 1 end
	local ok_mp, my_pid = pcall(Player.GetPlayerID, lp)
	if not (ok_mp and type(my_pid) == "number") then return 1, 1 end
	local ok_t, my_team = pcall(Entity.GetTeamNum, lp)
	if not ok_t then my_team = nil end
	local pids = {}
	local ok_all, plist = pcall(Players.GetAll)
	if ok_all and type(plist) == "table" then
		for _, p in ipairs(plist) do
			local ok_id, pid = pcall(Player.GetPlayerID, p)
			if ok_id and type(pid) == "number" and pid >= 0 then
				local ok_pt, pteam = pcall(Entity.GetTeamNum, p)
				if not my_team or not ok_pt or not pteam or pteam == my_team then pids[#pids + 1] = pid end
			end
		end
	end
	table.sort(pids)
	for i = 1, #pids do
		if pids[i] == my_pid then return i, #pids end
	end
	return 1, math.max(1, #pids)
end

local function rotated_order(order)
	local signature = table.concat(order, ",")
	if pick.rot_order and pick.rot_signature == signature then return pick.rot_order end
	pick.rot_signature = signature
	local fresh, ages, rank = {}, {}, {}
	for i, nm in ipairs(ACH.collection_recent or {}) do ages[nm] = i end
	for i, nm in ipairs(order) do fresh[i] = nm end
	for i = #fresh, 2, -1 do
		local j = math.random(1, i)
		fresh[i], fresh[j] = fresh[j], fresh[i]
	end
	for i, nm in ipairs(fresh) do rank[nm] = i end
	table.sort(fresh, function(a, b)
		local x, y = ages[a] or 32, ages[b] or 32
		if x ~= y then return x > y end
		return rank[a] < rank[b]
	end)
	pick.rot_order = fresh
	return fresh
end

