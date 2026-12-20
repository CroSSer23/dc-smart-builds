local function danger_at_scalar(x, y, no_zone)
	if shared.hazard_off or shared.in_airlock or (#active_list == 0 and #safe_zones == 0) then return 0 end
	local t = H._bt or gt_now()
	local hull = hero_hull or 24
	local bkb_on = H._bb == true
	local hp_ok = H._bh ~= false
	local best = 0
	local chip_hits = 0
	for i = 1, #active_list do
		local hz = active_list[i]
		local is_chip = hz.t <= TIER_CHIP and not hz.cc and not hz.pie_size
		if hz.sh ~= "tracking" and not (bkb_on and hz.dt == "magic" and not hz.bkb) then
			local hit, tti = eval_one(hz, x, y, t, hull)
			local max_tti = (hz.sh == "capsule" and hz.layer == "lin" and not hz.wheel) and 0.72 or 1.15
			if hit and tti <= max_tti then
				if is_chip and hp_ok then

					chip_hits = chip_hits + 1
					if chip_hits >= 2 then
						best = math.max(best, hz.barrage and 1.8 or 1.1)
					end
				else
					local w = hz.t == TIER_LETHAL and 3.0 or (hz.t == TIER_HEAVY and 1.8 or 0.75)
					if hz.cc then w = math.max(w, 2.0) end
					if w > best then best = w end
					if best >= 3.0 then return best end
				end
			end
		end
	end
	if #safe_zones > 0 and not no_zone then
		local inside = false
		for i = 1, #safe_zones do
			local sz = safe_zones[i]
			if sz.x and sz.y then
				local dx, dy = x - sz.x, y - sz.y
				local lim = math.max(80, (sz.r or 305) - 35)
				if dx * dx + dy * dy <= lim * lim then inside = true; break end
			end
		end
		if not inside then best = math.max(best, 3.0) end
	end
	return best
end

local function danger_at_safe(x, y, no_zone)
	local ok, v = pcall(danger_at_scalar, x, y, no_zone)
	if ok and type(v) == "number" then return v end
	return 0
end

function H.enable_bus(on)
	if on then
		shared.danger_at = danger_at_safe
	elseif shared.danger_at == danger_at_safe then
		shared.danger_at = nil
	end
end

return H
end
