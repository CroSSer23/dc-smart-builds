function B.between_rounds()
	local p = B._dc_hud
	if not (p and p:IsValid()) then
		local t = os.clock()
		if t < (B._dc_hud_next or 0) then return false end
		B._dc_hud_next = t + 1
		local root = Panorama.GetPanelByName("DotaHud", false)
		p = root and root:FindChildTraverse("DarkCarnivalGameHUD") or nil
		B._dc_hud = p
		if not p then return false end
	end
	return p:HasClass("Airlock") == true
end

function B.orb_pump_abort(hero)
	if not ui.orb_pump:Get() then return "выключено" end
	if not Entity.IsAlive(hero) then return "герой умер" end
	if not B.between_rounds() then return "раунд начался" end
	if shop_open() then return "открыт магазин" end
	if dialog then return "диалог NPC" end
	for _, u in ipairs(__require("assets.dc_fight").enemies(hero, Entity.GetAbsOrigin(hero), 1300) or {}) do
		if u.npc and Entities.Contains(u.npc) and not NPC.IsIllusion(u.npc) then return "враг рядом " .. tostring(u.name) end
	end
	return nil
end

function B.orb_pump_free_bp(hero)
	local free = {}
	for s = 6, 8 do
		if not NPC.GetItemByIndex(hero, s) then free[#free + 1] = s end
	end
	return free
end

function B.orb_pump_sig(hero)
	local ids = {}
	for s = 0, 5 do
		local it = NPC.GetItemByIndex(hero, s)
		if it and Entities.Contains(it) then ids[#ids + 1] = Entity.GetIndex(it) end
	end
	table.sort(ids)
	return table.concat(ids, ",")
end

function B.orb_pump_resolve(hero, list)
	local out = {}
	for s = 0, 5 do
		local it = NPC.GetItemByIndex(hero, s)
		if it and Entities.Contains(it) then
			local id = Entity.GetIndex(it)
			for _, h in ipairs(list) do
				if h.idx == id then out[#out + 1] = {item = it, idx = id, home = s, orb = h.orb, name = Ability.GetName(it)} end
			end
		end
	end
	return out
end

function B.orb_pump_save(p)
	local list, names = {}, {}
	for _, h in ipairs(p.hosts) do
		list[#list + 1] = {idx = h.idx, orb = h.orb}
		names[#names + 1] = string.format("%s (%s, слот %d)", tostring(h.name), tostring(h.orb), h.home)
	end
	B.orb_pump_cache = {sig = p.sig, hosts = list}
	Log.Write("[OrbPump] предметы с примочкой на сферу: " .. (#names > 0 and table.concat(names, ", ") or "нет"))
end

function B.orb_pump_begin(hero, t)
	if #B.orb_pump_free_bp(hero) == 0 then
		local rnd = B.current_round()
		if B.orb_pump_full_warn ~= rnd then
			B.orb_pump_full_warn = rnd
			Log.Write("[OrbPump] рюкзак полон, освободи слот 6-8")
		end
		B.orb_pump_next = t + 3
		return
	end
	local handles, hosts, scan, nseen, open = {}, {}, {}, 0, false
	for idx, nm in pairs(affix_set(handles)) do
		local o, aff = B.ORB_AFFIX[nm], handles[idx]
		if o and aff and Entities.Contains(aff) then
			nseen = nseen + 1
			local owner = Entity.GetOwner(aff)
			local slot = owner and owner ~= hero and Entities.Contains(owner) and B.orb_slot_of(hero, owner)
			if slot and slot <= 5 then
				local oid, dup = Entity.GetIndex(owner), false
				for _, h in ipairs(hosts) do if h.idx == oid then dup = true end end
				if not dup then hosts[#hosts + 1] = {item = owner, idx = oid, home = slot, orb = o, name = Ability.GetName(owner)} end
			else
				open = true
			end
		end
	end
	if nseen == 0 then
		B.orb_pump_cache, B.orb_pump_next = nil, t + 5
		return
	end
	local p = {pump = true, hero = hero, round = B.current_round(), t0 = t, at = 0, cycle = 0, batches = 0, back_tries = 0,
		moving = {}, rot = 1, sig = B.orb_pump_sig(hero) .. "|" .. nseen, dl = ui.orb_delay:Get() / 1000}
	local c = B.orb_pump_cache
	if c and c.sig == p.sig then
		if #c.hosts == 0 then B.orb_pump_next = t + 5 return end
		p.hosts = B.orb_pump_resolve(hero, c.hosts)
		if #p.hosts < #c.hosts then B.orb_pump_cache = nil return end
		p.base, p.phase = B.orb_stats(hero), "out"
	else
		if open then
			for s = 0, 5 do
				local it = NPC.GetItemByIndex(hero, s)
				if it and Entities.Contains(it) then
					local id, known = Entity.GetIndex(it), false
					for _, h in ipairs(hosts) do if h.idx == id then known = true end end
					if not known then scan[#scan + 1] = {item = it, idx = id, home = s, name = Ability.GetName(it)} end
				end
			end
		end
		p.hosts = hosts
		if #scan > 0 then
			p.scan, p.scan_i, p.phase = scan, 1, "scan_out"
			Log.Write(string.format("[OrbPump] ищу предметы с примочкой: %d по владельцу, перебираю %d предметов", #hosts, #scan))
		else
			B.orb_pump_save(p)
			if #hosts == 0 then return end
			p.base, p.phase = B.orb_stats(hero), "out"
		end
	end
	B.orb_probe = p
end

function B.orb_pump_out(p, t)
	local free = B.orb_pump_free_bp(p.hero)
	if #free == 0 then
		p.ending, p.phase, p.moving = "рюкзак полон", "restore", {}
		return
	end
	local batch, n = {}, math.min(#free, #p.hosts)
	for k = 1, n do
		local h = p.hosts[(p.rot + k - 2) % #p.hosts + 1]
		h.bp = free[k]
		batch[k] = h
		B.orb_move(p.hero, h.item, h.bp)
	end
	p.rot = (p.rot + n - 1) % #p.hosts + 1
	p.moving, p.phase, p.deadline = batch, "wait_out", t + 3
end

function B.orb_pump_step(p, t)
	local hero = p.hero
	if not Entities.Contains(hero) then
		B.orb_probe = nil
		return false
	end
	if p.phase ~= "restore" then
		local why = B.orb_pump_abort(hero)
		for _, m in ipairs(p.moving) do
			if not why and not Entities.Contains(m.item) then why = "предмет пропал" end
		end
		if why then p.ending, p.phase, p.at = why, "restore", 0 end
	end
	if t < p.at then return true end
	if p.phase == "scan_out" then
		local s = p.scan[p.scan_i]
		local free = B.orb_pump_free_bp(hero)
		if #free == 0 then
			p.ending, p.phase = "рюкзак полон", "restore"
			return true
		end
		s.bp, p.lv, p.arr = free[1], B.orb_stats(hero), nil
		B.orb_move(hero, s.item, s.bp)
		p.moving, p.phase, p.deadline = {s}, "scan_wait", t + 3
	elseif p.phase == "scan_wait" then
		local s = p.scan[p.scan_i]
		if B.orb_slot_of(hero, s.item) == s.bp then
			p.arr = p.arr or (t + p.dl)
			if t < p.arr then return true end
			local st = B.orb_stats(hero)
			for _, o in ipairs({"quas", "wex", "exort"}) do
				if not s.orb and (st[o] or 0) < (p.lv[o] or 0) then s.orb = o end
			end
			Log.Write(string.format("[OrbPump] перебор: %s слот %d -> %s", tostring(s.name), s.home, s.orb and ("примочка " .. s.orb) or "нет"))
			B.orb_move(hero, s.item, s.home)
			p.phase, p.deadline = "scan_back", t + 3
		elseif t > p.deadline then
			p.ending, p.phase = "предмет не ушёл в рюкзак за 3 с", "restore"
		end
	elseif p.phase == "scan_back" then
		local s = p.scan[p.scan_i]
		if B.orb_slot_of(hero, s.item) == s.home then
			if s.orb then p.hosts[#p.hosts + 1] = s end
			p.moving = {}
			p.scan_i = p.scan_i + 1
			while p.scan[p.scan_i] and not Entities.Contains(p.scan[p.scan_i].item) do p.scan_i = p.scan_i + 1 end
			if p.scan[p.scan_i] then
				p.phase = "scan_out"
			else
				p.scan = nil
				B.orb_pump_save(p)
				if #p.hosts == 0 then
					B.orb_probe = nil
					return false
				end
				p.base = B.orb_stats(hero)
				B.orb_pump_out(p, t)
			end
		elseif t > p.deadline then
			p.ending, p.phase = "предмет не вернулся за 3 с", "restore"
		end
	elseif p.phase == "out" then
		B.orb_pump_out(p, t)
	elseif p.phase == "wait_out" then
		local all = true
		for _, h in ipairs(p.moving) do
			if B.orb_slot_of(hero, h.item) ~= h.bp then all = false end
		end
		if all then
			for _, h in ipairs(p.moving) do B.orb_move(hero, h.item, h.home) end
			p.phase, p.deadline = "wait_back", t + 3
		elseif t > p.deadline then
			p.ending, p.phase = "предмет не ушёл в рюкзак за 3 с", "restore"
		end
	elseif p.phase == "wait_back" then
		local all = true
		for _, h in ipairs(p.moving) do
			if B.orb_slot_of(hero, h.item) ~= h.home then all = false end
		end
		if all then
			p.cycle, p.batches, p.moving = p.cycle + #p.moving, p.batches + 1, {}
			if p.batches % 10 == 0 then
				Log.Write(string.format("[OrbPump] %d перекладок: %s", p.cycle, B.orb_fmt(B.orb_stats(hero))))
			end
			if p.batches == 4 and p.base and p.base.Strength then
				local st = B.orb_stats(hero)
				if st.Strength and (st.Strength + (st.Agility or 0) + (st.Intellect or 0)) - (p.base.Strength + (p.base.Agility or 0) + (p.base.Intellect or 0)) < 1 then
					B.orb_pump_nogain = (B.orb_pump_nogain or 0) + 1
					p.ending, p.phase, p.at = "нет прироста статов", "restore", 0
					return true
				end
				B.orb_pump_nogain = 0
			end
			p.phase, p.at = "out", t + p.dl
		elseif t > p.deadline then
			p.ending, p.phase = "предмет не вернулся за 3 с", "restore"
		end
	elseif p.phase == "restore" then
		local done = p.back_tries > 0
		for _, m in ipairs(p.moving) do
			local cur = Entities.Contains(m.item) and B.orb_slot_of(hero, m.item)
			if p.back_tries == 0 or (cur and cur > 5) then
				if cur and cur > 5 then done = false end
				if cur then B.orb_move(hero, m.item, m.home) end
			end
		end
		p.back_tries = p.back_tries + 1
		if done or p.back_tries > 12 then
			if not done then
				Log.Write("[OrbPump] не смог вернуть предмет из рюкзака, повторю")
				B.orb_pump_lost, B.orb_pump_lost_at = p.moving, t + 1
			end
			B.orb_probe = nil
			B.orb_pump_next = t + 0.5
			B.orb_pump_report(p, p.ending)
			return false
		end
		p.at = t + 0.3
	end
	return true
end

