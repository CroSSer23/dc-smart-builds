PILOT.net = {side = {}, tail = {}}
for i = 0, 15 do PILOT.net.side[i + 1] = {math.cos(i * math.pi / 8), math.sin(i * math.pi / 8)} end

function PILOT.net.open(data)
	local out = {}
	for name, nin, nout, wide, high, body in data:gmatch("(%w+) (%d+) (%d+) (%S+) (%S+) ([^\n]+)") do
		local layer, scale = {nin = tonumber(nin), nout = tonumber(nout)}, {tonumber(wide), tonumber(high)}
		local cells = layer.nin * layer.nout
		assert(#body == 2 * (cells + layer.nout), name)
		for i = 1, cells + layer.nout do
			local a, b = body:byte(2 * i - 1, 2 * i)
			layer[i] = ((a - 35) * 90 + (b - 35) - 4050) / 4049 * (i <= cells and scale[1] or scale[2])
		end
		out[name] = layer
	end
	return out
end

function PILOT.net.run(layer, x, from, out)
	local nin, nout = layer.nin, layer.nout
	if not out then
		out = {}
		local base = nin * nout
		for o = 1, nout do out[o] = layer[base + o] end
	end
	for i = 1, #x do
		local v = x[i]
		if v ~= 0 then
			local k = (from + i - 1) * nout
			for o = 1, nout do out[o] = out[o] + layer[k + o] * v end
		end
	end
	return out
end

function PILOT.net.fold(x)
	for i = 1, #x do if x[i] < 0 then x[i] = 0 end end
	return x
end

function PILOT.net.crowd(first, second, foes)
	local run_, fold = PILOT.net.run, PILOT.net.fold
	local sum, top, size = {}, {}, second.nout
	for i = 1, size do sum[i], top[i] = 0, 0 end
	for _, f in ipairs(foes) do
		local e = fold(run_(second, fold(run_(first, f, 0)), 0))
		for i = 1, size do
			sum[i] = sum[i] + e[i]
			if e[i] > top[i] then top[i] = e[i] end
		end
	end
	for i = 1, size do sum[i] = sum[i] / math.max(1, #foes) end
	return sum, top
end

function PILOT.net.join(...)
	local out = {}
	for _, part in ipairs({...}) do table.move(part, 1, #part, #out + 1, out) end
	return out
end

function PILOT.net.cast(n, look)
	local net = PILOT.net
	local peak = {0, 0, 0}
	for _, d in ipairs(look.ray) do
		for i = 1, 3 do peak[i] = math.max(peak[i], d[i + 1]) end
	end
	local x = net.join(look.me, look.mates, look.room, peak, look.near)
	for i = 1, #x do x[i] = math.max(-6, math.min(6, (x[i] - n.mean[i]) / n.dev[i])) end
	local sum, top = net.crowd(n.e0, n.e2, look.foes)
	return net.run(n.t6, net.fold(net.run(n.t3, net.fold(net.run(n.t0, net.join(x, sum, top), 0)), 0)), 0)
end

function PILOT.net.walk(n, look)
	local net = PILOT.net
	local sum, top = net.crowd(n.e0, n.e2, look.foes)
	local z = net.fold(net.run(n.t2, net.fold(net.run(n.t0, net.join(look.me, look.mates, look.room, look.near, sum, top), 0)), 0))
	local shared_part = net.run(n.d0, z, 0)
	local room, ray, out = look.room, look.ray, {}
	local foe_part = {}
	for i, f in ipairs(look.foes) do
		foe_part[i] = net.run(n.p0, {f[4], f[5], f[6], f[7], f[8], f[9], f[10], f[11], f[14], f[1]}, 5)
	end
	for i = 1, 16 do
		local ux, uy = net.side[i][1], net.side[i][2]
		local push = {}
		for k = 1, n.p2.nout do push[k] = 0 end
		for j, f in ipairs(look.foes) do
			local r = math.max(f[4], 0.001)
			local co = (f[2] * ux + f[3] * uy) / r
			local e = net.fold(net.run(n.p2, net.fold(net.run(n.p0, {co, co * co * co, f[12] * ux + f[13] * uy, co > 0.8 and 1 or 0, co / (r + 0.2) / 4},
				0, table.move(foe_part[j], 1, n.p0.nout, 1, {}))), 0))
			for k = 1, #push do push[k] = push[k] + e[k] / 4 end
		end
		local x = net.join(ray[i], ray[(i - 2) % 16 + 1], ray[i % 16 + 1], push)
		local m = look.mates
		for k = 0, 2 do x[#x + 1] = m[4 * k + 2] * ux + m[4 * k + 3] * uy end
		for k = 0, 2 do x[#x + 1] = m[4 * k + 4] end
		for k = 0, 2 do x[#x + 1] = math.sqrt(m[4 * k + 2] ^ 2 + m[4 * k + 3] ^ 2) end
		local out_dir, safe_dir = room[1] * ux + room[2] * uy, room[4] * ux + room[5] * uy
		table.move({out_dir, out_dir * room[10], out_dir * room[3], safe_dir, safe_dir * room[6]}, 1, 5, #x + 1, x)
		local h = net.fold(net.run(n.d0, x, #z, table.move(shared_part, 1, n.d0.nout, 1, {})))
		out[i] = net.run(n.d4, net.fold(net.run(n.d2, h, 0)), 0)[1]
	end
	out[17] = net.run(n.st, z, 0)[1]
	return out
end

