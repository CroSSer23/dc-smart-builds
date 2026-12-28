PILOT.brains = {file = "carnival_pilot_weights.txt", version = "1",
	walk = {"e0", "e2", "t0", "t2", "st", "p0", "p2", "d0", "d2", "d4"}, cast = {"e0", "e2", "t0", "t3", "t6"}}

function PILOT.brain_file()
	local dir = Engine.GetCheatDirectory() or ""
	if dir ~= "" and not dir:match("[\\/]$") then dir = dir .. "\\" end
	return dir .. "scripts\\" .. PILOT.brains.file
end

function PILOT.brain_parse(body, key)
	local version, stamp = body:match("^carnival_weights (%S+) (%S+)")
	if version ~= PILOT.brains.version then return nil, "version" end
	if not body:find("\nend%s*$") then return nil, "broken" end
	local from = body:find("\nhero " .. key .. " ", 1, true)
	if not from then return nil, "hero" end
	local part = body:sub(from + 1, (body:find("\nhero ", from + 6, true) or #body) - 1)
	local text, list, arts = {walk = {}, cast = {}}, {}, {}
	for kind, rest in part:gmatch("(%w+) ([^\n]+)") do
		if text[kind] then text[kind][#text[kind] + 1] = rest
		elseif kind == "arts" then
			for name in rest:gmatch("%S+") do arts[#arts + 1] = name end
		elseif kind == "limit" or kind == "mean" or kind == "dev" then
			local t = {}
			for v in rest:gmatch("%S+") do t[#t + 1] = tonumber(v) end
			list[kind] = t
		end
	end
	local out = {key = key, stamp = stamp, runs = tonumber(part:match("^hero %S+ (%d+)")) or 0, made = part:match("^hero %S+ %d+ (%d+)") or "", limit = list.limit, arts = {}, slot = {}, names = {}}
	for kind, lines in pairs(text) do
		out[kind] = PILOT.net.open(table.concat(lines, "\n") .. "\n")
		for _, name in ipairs(PILOT.brains[kind]) do
			if not out[kind][name] then return nil, "broken" end
		end
	end
	out.cast.mean, out.cast.dev = list.mean, list.dev
	if #arts ~= 4 or not (list.limit and #list.limit == 4 and list.mean and list.dev and #list.mean == #list.dev)
		or out.cast.t0.nin ~= #list.mean + 2 * out.cast.e2.nout or out.cast.t6.nout ~= 4 then return nil, "broken" end
	for i, name in ipairs(arts) do
		local bare = name:gsub("_dc$", "")
		if name ~= "-" and not name:find("^dark_carnival_") then
			out.arts[i] = {bare, bare .. "_dc"}
			if list.limit[i] < 99 then out.slot[bare] = i end
			out.names[i] = bare:gsub("^" .. key .. "_", ""):gsub("_", " ")
		else
			out.arts[i] = {}
		end
	end
	return out
end

function PILOT.brain(key, t)
	local held = PILOT.brain_held
	if held and held.key == key and t >= held.t and t - held.t < (held.net and 600 or 30) then return held.net, held.why end
	local ok, file = pcall(io.open, PILOT.brain_file(), "rb")
	local net, why = nil, "file"
	if ok and file then
		local head = file:read(64) or ""
		local stamp = head:match("^carnival_weights %S+ (%S+)")
		if held and held.key == key and held.net and stamp == held.net.stamp then
			net, why = held.net, nil
		else
			local good, a, b = pcall(PILOT.brain_parse, head .. (file:read("a") or ""), key)
			net, why = good and a or nil, good and b or not good and "broken" or nil
		end
		file:close()
	end
	if not net and held and held.key == key and held.net then net, why = held.net, nil end
	PILOT.brain_held = {key = key, t = t, net = net, why = why}
	return net, why
end
shared.brain_state = function() return PILOT.brain_held end
shared.brain_file = function() return PILOT.brain_file(), PILOT.brains.version, PILOT.brains.file end
shared.brain_reload = function() if PILOT.brain_held then PILOT.brain_held.t = -math.huge end end

