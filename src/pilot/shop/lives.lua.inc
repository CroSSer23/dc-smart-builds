function B.read_lives(specials)
	local life = find("LifeItem")
	if life and life:IsVisible() and (life:HasClass("AtMaxLives") or life:HasClass("MaxLives")) then specials.life_max_observed = true end
	if life and life:IsVisible() and not life:HasClass("AtMaxLives") and not life:HasClass("MaxLives") and not life:HasClass("Purchased") then
		local filled, total = 0, 0
		each_child(life, function(p)
			if p:HasClass("ShopLifeHeart") then
				total = total + 1
				local full
				for j = 0, p:GetChildCount() - 1 do
					local c = p:GetChild(j)
					if c and c:HasClass("ShopLifeHeartFilled") then full = c end
				end
				if full and full:IsVisible() then filled = filled + 1 end
				return false
			end
		end)
		local price, fallback_price, saw_max_lbl = nil, nil, false
		for _, t in ipairs(visible_labels(life)) do
			local up_l = upper(t)
			if up_l == "MAX" or up_l:find("MAX ", 1, true) or up_l:find("FULL", 1, true)
				or up_l:find("МАКС", 1, true) or up_l:find("ПОЛН", 1, true) then
				saw_max_lbl = true
			elseif is_number(t) then
				local n = number_of(t)
				if n and n >= 50 then price = n elseif n and n > 0 then fallback_price = n end
			end
		end
		price = price or fallback_price
		local at_max = saw_max_lbl or life:HasClass("FullLives")
		local raw_filled = filled
		local ok_h, have, cap = pcall(__require("assets.dc_shared").hud_lives)
		if ok_h and have and cap then filled, total = have, cap end
		local life_unknown = false
		if total > 0 and filled >= total then
			local dis_only = life:HasClass("Disabled") and not life:HasClass("CannotAfford")
			if at_max or dis_only then
				at_max = true
			else
				life_unknown = true
			end
		end
		if total > 0 and at_max then specials.life_max_observed = true
		elseif total > 0 and not life_unknown then specials.measured_hearts = filled end
		if price and not at_max then specials.life = {price = price, filled = filled, total = total, raw_total = total, unknown = life_unknown, rect = bounds(life), panel = life, kind = "life"} end
		local diag_k = string.format("%s|%d/%d|%d|%s", tostring(dialog and dialog.opened or 0), filled, total, raw_filled, tostring(at_max))
		if B.life_diag_key ~= diag_k then
			B.life_diag_key = diag_k
			Log.Write(string.format("[Build] Life read: filled %d/%d (raw %d, hud %s), at_max %s, max_lbl %s, FullLives %s, Disabled %s, CannotAfford %s, price %s",
				filled, total, raw_filled, tostring(ok_h and have), tostring(at_max), tostring(saw_max_lbl), tostring(life:HasClass("FullLives")),
				tostring(life:HasClass("Disabled")), tostring(life:HasClass("CannotAfford")), tostring(price)))
		end
	end
	return specials
end

function B.want_life_priority(life)
	if not (life and life.price and life.price > 0) then return false, "no_offer" end
	local filled = life.filled or 0
	local keep_on = ui.max_lives and ui.max_lives:Get() == true
	local boss_on = ui.boss_lives and ui.boss_lives:Get() == true
	local rnd = B.current_round and B.current_round() or 0
	local pre_boss = B.is_pre_boss_shop()
	local function slider(w, d)
		local v = w and tonumber(w:Get()) or d
		return math.max(0, math.min(4, math.floor(v or d)))
	end
	local tgt, why
	if pre_boss and (keep_on or boss_on) then
		tgt, why = slider(ui.hearts_boss, 4), "boss"
	elseif keep_on then
		tgt, why = slider(ui.hearts_regular, 2), "regular"
	else
		return false, string.format("lives_off_r%d", rnd)
	end
	if life.raw_total == 0 or life.total == 0 or type(life.filled) ~= "number" or life.filled < 0 then
		return false, string.format("%s_r%d_unreadable(tgt=%d)", why, rnd, tgt)
	end
	if dialog and B._life_visit_id == dialog.opened then
		filled = math.max(filled, B._life_visit_floor or 0)
	end
	local want = filled < tgt
	local reason = string.format("%s_r%d(%d/%d)", why, rnd, filled, tgt)
	local now = os.clock()
	if now - (B._life_log_t or 0) > 6 or B._life_log_sig ~= reason then
		B._life_log_t = now
		B._life_log_sig = reason
		local sh_l = __require("assets.dc_shared")
		local stg_l = (sh_l and type(sh_l.run_stage) == "string" and sh_l.run_stage ~= "") and sh_l.run_stage or "-"
		Log.Write(string.format("[Build] Жизни: %s [hearts=%d/%d, stg=%s, pre_boss=%s] -> %s (цена=%d)",
			reason, math.floor(filled), math.floor(life.raw_total or life.total or 0),
			stg_l, tostring(pre_boss), want and "ПОКУПАТЬ" or "хватает", math.floor(life.price)))
	end
	return want, reason
end

function B.life_urgent(life)
	return not buyer.life_blocked and (B.want_life_priority(life)) == true
end

function B.final_life(life, money)
	if not (life and ui.final_hearts:Get() and (ui.max_lives:Get() or ui.boss_lives:Get()))
		or buyer.life_blocked or buyer.skip["life:0"] then return nil end
	local check = B.read_lives({})
	local f = check.life
	if f and f.price and f.price > 0 and f.price <= money and check.measured_hearts
		and f.filled >= life.filled and f.filled >= (B._life_visit_floor or 0)
		and f.filled < (f.raw_total or 0) then return f end
end

function B.settle_life(t, money, work)
	local j = buyer.life_job
	if not j and not (buyer.key == "life:0" and buyer.gold ~= nil) then return false end
	local confirmed
	if j and j.visit == buyer.visit and buyer.key == "life:0" then
		if money ~= j.sample then j.sample, j.sample_t = money, t end
		if money < j.before and t - j.sent >= 0.65 and t - j.sample_t >= 0.18 then
			local check = B.read_lives({})
			local n = check.measured_hearts
			if check.life_max_observed then n = math.min(4, j.filled + 1) end
			if n and n > j.filled then confirmed = n end
		end
		if not confirmed and t - j.sent < 2.8 then buyer.next = t + 0.25 return true end
	end
	if confirmed then
		B._life_visit_floor = math.max(B._life_visit_floor or 0, confirmed)
		Log.Write(string.format("[Build] Жизни подтверждены %d -> %d, цена %d, баланс %d -> %d", j.filled, confirmed, j.price, j.before, money))
		buyer.misses = 0
	else
		buyer.life_blocked = true
		buyer.skip["life:0"] = true
		Log.Write("[Build] Сердце не подтверждено, до следующего визита покупаю только предметы")
	end
	B.wr_end(confirmed and "spent" or "unverified", true, j and j.before and math.max(0, j.before - money) or nil)
	buyer.life_job, buyer.gold, buyer.expect_price, buyer.shop_sig = nil, nil, nil, nil
	buyer.key, buyer.way, buyer.plan_logged = nil, 1, false
	if work then work.money, work.planned = money, false end
	shop.next, buyer.next = 0, t + 0.25
	return true
end
