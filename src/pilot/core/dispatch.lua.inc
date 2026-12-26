local suite = {}
local __names = {}
for _, m in ipairs(__modules) do
	for key, value in pairs(m[2]) do
		if type(value) == "function" and key:sub(1, 2) == "On" then __names[key] = true end
	end
end
local __err_at, __err_msg = {}, {}
local __rt = {shared = __require("assets.dc_shared"), slow_at = {}, busy_at = {}, busy = {}, calls = {}, from = os.clock()}
function __rt.wait_dash(t)
	local sh = __rt.shared
	local start = sh.leaving_at
	if not start then return false end
	local age = t - start
	if age >= 0 and age < 2.5 then
		if age < 0.35 or t < (sh.exit_poll_at or 0) then return true end
		sh.exit_poll_at = t + 0.12
		local ok, playing = pcall(Engine.IsInGame)
		if not ok then return true end
		if playing then
			local got, state = pcall(GameRules.GetGameState)
			local gs = Enum.GameState
			if not got or not (state == gs.DOTA_GAMERULES_STATE_HERO_SELECTION or state == gs.DOTA_GAMERULES_STATE_GAME_IN_PROGRESS) then return true end
		else
			local read, ready = pcall(function()
				local p = Panorama.GetPanelByName("DotaDashboard", false)
				return p and p:IsValid() and p:IsVisible()
			end)
			if not read or not ready then
				sh.dash_since = nil
				return true
			end
			sh.dash_since = sh.dash_since or t
			if t - sh.dash_since < 0.25 then return true end
		end
	end
	sh.leaving_at, sh.exit_poll_at, sh.dash_since = nil, nil, nil
	return false
end
for name in pairs(__names) do
	local fns, keys = {}, {}
	for i = 1, #__modules do
		local m = __modules[i]
		local fn = m[2][name]
		if type(fn) == "function" then
			local k = #fns + 1
			fns[k] = fn
			keys[k] = m[1] .. "." .. name
		end
	end
	local n = #fns
	local ui_tick = name == "OnUpdate" or name == "OnUpdateEx" or name == "OnFrame" or name == "OnDraw"
	suite[name] = function(...)
		if ui_tick and __rt.shared.leaving_at and __rt.wait_dash(os.clock()) then return end
		local result
		for i = 1, n do
			if ui_tick and __rt.shared.leaving_at then break end
			local t0 = os.clock()
			local ok, r = pcall(fns[i], ...)
			local key = keys[i]
			local dt = os.clock() - t0
			local busy = __rt.busy
			busy[key] = (busy[key] or 0) + dt
			__rt.calls[key] = (__rt.calls[key] or 0) + 1
			if dt > 0.05 and t0 >= (__rt.slow_at[key] or 0) then
				__rt.slow_at[key] = t0 + 5
				Log.Write(string.format("[CarnivalPilot] slow: %s took %.0f ms", key, dt * 1000))
			end
			if t0 - __rt.from >= 5 then
				local span = t0 - __rt.from
				local shop_gap = __rt.shared.slow_shop_frame
				local elapsed, slowest, peak = 0, "-", 0
				for k, total in pairs(busy) do
					if shop_gap then
						elapsed = elapsed + total
						if total > peak then peak, slowest = total, k end
					end
					if total > span * 0.1 and t0 >= (__rt.busy_at[k] or 0) then
						__rt.busy_at[k] = t0 + 60
						Log.Write(string.format("[CarnivalPilot] busy: %s %.0f ms over %.0f s (%d calls)", k, total * 1000, span, __rt.calls[k] or 0))
					end
				end
				if shop_gap then
					Log.Write(string.format("[Build Helper Perf] max gap %.0f ms, handlers %.0f ms / %.1f s, top %s %.0f ms, build updates %d, draws %d",
						shop_gap * 1000, elapsed * 1000, span, slowest, peak * 1000, __rt.calls["build.OnUpdate"] or 0, __rt.calls["build.OnDraw"] or 0))
					__rt.shared.slow_shop_frame = nil
				end
				__rt.busy, __rt.calls, __rt.from = {}, {}, t0
			end
			if not ok then
				local msg = tostring(r)
				if t0 >= (__err_at[key] or 0) + (msg == __err_msg[key] and 55 or 0) then
					__err_msg[key], __err_at[key] = msg, t0 + 5
					Log.Write("[CarnivalPilot " .. DC_VERSION .. "] Error in " .. key .. ": " .. msg)
				end
			else
				if __err_msg[key] then __err_msg[key], __err_at[key] = nil, nil end
				if r == false then result = false
				elseif r == true and result == nil then result = true end
			end
		end
		return result
	end
end

return suite