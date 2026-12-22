__modules[#__modules + 1] = {"achievements", (function()
local ach_mod = {}

local PAGES = __require("assets.dc_menu")
local shared = __require("assets.dc_shared")
local ACH = __require("assets.dc_ach")

local TEXT = {
	en = {
		group = "Achievements",
		souvenirs = "Farm Souvenirs",
		souvenirs_tip = "Prefers souvenirs you have not collected yet in NPC, Door Prize and limited offers.\nIf every offered souvenir is already collected, the normal best pick is used.",
		relics = "Farm Relics",
		relics_tip = "Pins, buys and crafts Dark Carnival relics you have not collected yet,\nat most one off-build relic pin at a time so the core build keeps its slots.",
		status_tip = "Collected souvenirs and relics from the local cache (pending ones in brackets).",
		status_d5_tip = "Heroes with a Difficulty 5+ win, read from the Dota event data.",
		import_title = "Import old cache for account %s",
		import_tip = "Choose this only if the old cache belongs to the displayed account. Another account cannot claim it afterward.",
		import_result = {account="Account changed or unavailable", claimed="Old cache already claimed", empty="No untagged progress to import", failed="Could not save import", imported="Imported old progress"},
		dump = "Scan Achievements",
		dump_tip = "Open the Achievements tab in the Dota main menu and click.\nReads every (i) tooltip and updates the Souvenirs, Relics and Diff 5+ counters.",
		status_sr = "Souv: %d/184 · Rel: %d/22",
		status_d5 = "Diff 5+ wins: %d/31",
		pending_fmt = " (+%d)",
	},
	ru = {
		group = "Ачивки",
		souvenirs = "Фарм сувениров",
		souvenirs_tip = "В диалогах NPC, призах и LTO берёт ещё не собранные сувениры.\nЕсли все предложенные уже собраны, работает обычный выбор.",
		relics = "Фарм реликвий",
		relics_tip = "Закрепляет, покупает и собирает ещё не полученные реликвии,\nне больше одного пина реликвии вне билда, чтобы основной билд не страдал.",
		status_tip = "Собранные сувениры и реликвии из локального кэша (ожидающие в скобках).",
		status_d5_tip = "Герои с победой на 5+ сложности по данным события Доты.",
		import_title = "Импорт старого кэша для аккаунта %s",
		import_tip = "Нажмите, только если старый кэш принадлежит указанному аккаунту. После импорта другой аккаунт не сможет его забрать.",
		import_result = {account="Аккаунт сменился или недоступен", claimed="Старый кэш уже закреплён", empty="Нет старых данных для импорта", failed="Не удалось сохранить импорт", imported="Старый прогресс импортирован"},
		dump = "Сканировать ачивки",
		dump_tip = "Откройте вкладку достижений в меню Доты и нажмите.\nОбойдёт все (i)-подсказки и обновит счётчики сувениров, реликвий и побед 5+.",
		status_sr = "Сув: %d/184 · Рел: %d/22",
		status_d5 = "Победы 5+: %d/31",
		pending_fmt = " (+%d)",
	},
}

local language_setting = Menu.Find("SettingsHidden", "", "", "", "Main", "Language")
local language_name = language_setting and language_setting:List()[language_setting:Get() + 1]
local S = TEXT[language_name and language_name:match("%a+")] or TEXT.en

local ach_group = PAGES.group(PAGES.goals, "Achievements")
ach_group:ForceLocalization(S.group)

local ui = {}
PAGES.ach_ui = ui
ui.souvenirs = ach_group:Find("Farm Souvenirs") or ach_group:Switch("Farm Souvenirs", false, "\u{f06b}")
ui.souvenirs:ForceLocalization(S.souvenirs)
ui.souvenirs:ToolTip(__tipwrap(S.souvenirs_tip))

ui.relics = PAGES.moved_switch(ach_group, PAGES.group(PAGES.shop, "Auto-Buy"), "Farm Relics", false, "\u{f3a5}")
ui.relics_hint = ach_group:Find("Relic Shop Hint") or ach_group:Label("Relic Shop Hint")
pcall(ui.relics_hint.ForceLocalization, ui.relics_hint, S == TEXT.ru and "Фарм реликвий: Лавка → Авто-закуп" or "Farm Relics: Shop → Auto-Buy")
ui.relics:ForceLocalization(S.relics)
ui.relics:ToolTip(__tipwrap(S.relics_tip))

if Config.ReadInt("dc_menu", "v2", 0) == 0 then
	local old = PAGES.group(PAGES.fight, "Achievements")
	local o_sv = old:Find("Farm Souvenirs") or old:Switch("Farm Souvenirs", false)
	local o_rl = old:Find("Farm Relics") or old:Switch("Farm Relics", false)
	local o_d5 = old:Find("Diff 5 Hero Order") or old:Switch("Diff 5 Hero Order", false)
	local o_gear = o_d5:Gear("Diff 5 Settings")
	local o_buy = o_gear:Find("Auto-Buy Diff5 Heroes") or o_gear:Switch("Auto-Buy Diff5 Heroes", false)
	local o_upg = PAGES.group(PAGES.pick, "Upgrades")
	local o_unl = o_upg:Find("Unlock Heroes With Cogs") or o_upg:Switch("Unlock Heroes With Cogs", false)
	if o_sv:Get() then ui.souvenirs:Set(true) end
	if o_rl:Get() then ui.relics:Set(true) end
	local prio = PAGES.find(PAGES.pick, "Hero Select", "Hero Priority Mode")
	if prio and o_d5:Get() then prio:Set(1) end
	local unl = PAGES.find(PAGES.pick, "Upgrades", "Unlock Heroes Mode")
	if unl and o_unl:Get() then
		unl:Set(2)
	elseif unl and o_buy:Get() then
		unl:Set(1)
	end
	for _, wn in ipairs({"Achievement Progress", "Achievement Diff5 Progress", "Diff5 Warning", "Scan Achievements", "Import Old Achievement Cache"}) do
		local ow = old:Find(wn)
		if ow and ow.Visible then pcall(ow.Visible, ow, false) end
	end
	for _, w in ipairs({o_sv, o_rl, o_d5, o_unl, old}) do
		pcall(function() w:Visible(false) end)
	end
	Config.WriteInt("dc_menu", "v2", 1)
end
if Config.ReadInt("dc_menu", "v3", 0) == 0 then
	Config.WriteInt("dc_menu", "v3", 1)
end

ui.status = ach_group:Find("Achievement Progress") or ach_group:Label("Achievement Progress")
pcall(ui.status.ForceLocalization, ui.status, string.format(S.status_sr, 0, 0))
pcall(ui.status.ToolTip, ui.status, S.status_tip)

ui.status_d5 = ach_group:Find("Achievement Diff5 Progress") or ach_group:Label("Achievement Diff5 Progress")
pcall(ui.status_d5.ForceLocalization, ui.status_d5, string.format(S.status_d5, 0))
pcall(ui.status_d5.ToolTip, ui.status_d5, S.status_d5_tip)

ui.dump = ach_group:Find("Scan Achievements") or ach_group:Button("Scan Achievements", function() end)
pcall(ui.dump.Icon, ui.dump, "\u{f002}")
ui.dump:ForceLocalization(S.dump)
ui.dump:ToolTip(__tipwrap(S.dump_tip))
ui.import_legacy = ach_group:Find("Import Old Achievement Cache") or ach_group:Button("Import Old Achievement Cache", function() end)
ui.import_legacy:ToolTip(__tipwrap(S.import_tip))
local labelled_account, import_result

local function sync_modes()
	ACH.mode_souvenirs = ui.souvenirs:Get() == true
	ACH.mode_relics = ui.relics:Get() == true
end

local last_sig = ""
local function refresh_status()
	local id = ACH.load()
	if labelled_account ~= id then import_result = nil end
	labelled_account = id
	local sv, rl, h5, pend = ACH.counts()
	local sig = string.format("%d:%d:%d:%d:%s", sv, rl, h5, pend, ACH.mode_diff5 and "1" or "0")
	sig = sig .. ":" .. tostring(id) .. ":" .. (import_result or "")
	if sig == last_sig then return end
	last_sig = sig
	local label = string.format(S.import_title, id or "?")
	if import_result then label = label .. " · " .. S.import_result[import_result] end
	ui.import_legacy:ForceLocalization(label)
	local sr_txt = string.format(S.status_sr, sv, rl)
	if pend > 0 then sr_txt = sr_txt .. string.format(S.pending_fmt, pend) end
	pcall(ui.status.ForceLocalization, ui.status, sr_txt)
	pcall(ui.status_d5.ForceLocalization, ui.status_d5, string.format(S.status_d5, h5))
end

function ach_mod.OnGCMessage(msg)
	local ok, changed = pcall(ACH.receive_gc_stats, msg)
	if ok and changed then pcall(refresh_status) end
	return true
end

local function on_toggle()
	sync_modes()
	refresh_status()
end
ui.souvenirs:SetCallback(on_toggle)
ui.relics:SetCallback(on_toggle)

local probe_queue = {}
local probe_idx = 0
local probe_phase = nil
local probe_next_t = 0
local JS_MOUSE_OVER = "(function(){try{var p=$.GetContextPanel();if(p)$.DispatchEvent('MouseOver',p);}catch(e){}})();"
local JS_MOUSE_OUT = "(function(){try{var p=$.GetContextPanel();if(p)$.DispatchEvent('MouseOut',p);}catch(e){}})();"

local function pcall1(fn, ...)
	local ok, r = pcall(fn, ...)
	return ok and r or nil
end

local function collect_ach_info_panels()
	local list = {}
	if not (Panorama and Panorama.GetPanelByName) then return list end
	local dash = pcall1(Panorama.GetPanelByName, "DotaDashboard", false)
	if not dash then return list end
	local ach_list = pcall1(dash.FindChildTraverse, dash, "AchievementList")
	if not ach_list then return list end
	local n = pcall1(ach_list.GetChildCount, ach_list) or 0
	for i = 0, n - 1 do
		local row = pcall1(ach_list.GetChild, ach_list, i)
		if row and pcall1(row.IsValid, row) then
			local status_row = pcall1(row.FindChildTraverse, row, "AchievementStatusRow")
			if status_row and pcall1(status_row.IsValid, status_row) then
				local sc = pcall1(status_row.GetChildCount, status_row) or 0
				for j = 0, sc - 1 do
					local ch = pcall1(status_row.GetChild, status_row, j)
					if ch and pcall1(ch.IsValid, ch) and pcall1(ch.IsVisible, ch) == true then
						local cls = pcall1(ch.GetClassList, ch) or {}
						local cs = type(cls) == "table" and table.concat(cls, " "):lower() or ""
						local cid = (pcall1(ch.GetID, ch) or ""):lower()
						if cs:find("info", 1, true) or cid:find("info", 1, true) or cs:find("tooltip", 1, true) then
							list[#list + 1] = ch
							break
						end
					end
				end
			end
		end
	end
	return list
end

ui.import_legacy:SetCallback(function()
	import_result = ACH.import_legacy(labelled_account)
	refresh_status()
end)

ui.dump:SetCallback(function()
	sync_modes()
	ACH.request_gc_sync()
	if shared.ach_ask_points then pcall(shared.ach_ask_points) end
	ACH.capture_live_tooltip(true)
	ACH.scan_dashboard()
	local in_game = Engine.IsInGame() == true
	if not in_game and Panorama and Panorama.GetPanelByName and Engine.RunScript then
		probe_queue = collect_ach_info_panels()
		probe_idx = 1
		probe_phase = (#probe_queue > 0) and "over" or nil
		probe_next_t = os.clock() + 0.05
	end
	refresh_status()
end)

sync_modes()
refresh_status()

local next_tick_t, next_inv_t, next_gc_ask_t = 0, 0, 0

local function probe_step(t)
	if t < probe_next_t then return end
	local p = probe_queue[probe_idx]
	if not (p and pcall1(p.IsValid, p)) then
		probe_idx = probe_idx + 1
		if probe_idx > #probe_queue then
			probe_phase, probe_queue = nil, {}
			refresh_status()
		else
			probe_phase = "over"
			probe_next_t = t + 0.02
		end
	elseif probe_phase == "over" then
		pcall(Engine.RunScript, JS_MOUSE_OVER, p)
		probe_phase = "read"
		probe_next_t = t + 0.18
	else
		ACH.capture_live_tooltip(true)
		pcall(Engine.RunScript, JS_MOUSE_OUT, p)
		probe_idx = probe_idx + 1
		probe_phase = (probe_idx <= #probe_queue) and "over" or nil
		probe_next_t = t + 0.08
		refresh_status()
	end
end

function ach_mod.OnFrame()
	local t = os.clock()
	if not probe_phase and t < next_tick_t then return end
	if Engine.IsInGame() == true then
		if probe_phase then probe_phase, probe_queue = nil, {} end
		next_tick_t = t + 2.0
		return
	end
	ACH.load(true)
	if shared.boss_killed or ACH.first_boss_cleared or next(ACH.pending_souvenirs) then
		if shared.boss_killed then ACH.commit_pending_souvenirs() end
		shared.boss_killed = nil
		ACH.reset_run()
	end
	if probe_phase then
		probe_step(t)
		return
	end
	next_tick_t = t + 2.0
	sync_modes()
	ACH.capture_live_tooltip()
	if t >= next_gc_ask_t then
		next_gc_ask_t = t + 60.0
		ACH.request_gc_sync()
		if shared.ach_ask_points then pcall(shared.ach_ask_points) end
	end
	refresh_status()
end

do
	local ids = __require("assets.dc_item_ids")
	local peak, entities, pending = {}, {}, {}
	local function expire(now)
		for id, p in pairs(pending) do
			if now >= p.deadline then
				pending[id] = nil
				pcall(shared.wr_confirm, p.token, nil, "unverified")
			end
		end
	end

	local function scan()
		expire(os.clock())
		if not shared.wr_ready or not shared.wr_ready() then return false end
		local hero = Heroes.GetLocal()
		if not hero or not Entities.Contains(hero) or not Entity.IsAlive(hero) then return false end
		local counts, evidence = {}, {}
		local function observe(id, n, source)
			if n > (counts[id] or 0) then counts[id], evidence[id] = n, source end
		end
		local items, seen, complete = {}, {}, true
		for _, slot in ipairs({0,1,2,3,4,5,6,7,8,15,16}) do
			local read, it = pcall(NPC.GetItemByIndex, hero, slot)
			if not read then
				complete = false
			elseif it and not seen[it] and Entities.Contains(it) and Entity.IsAbility(it) then
				seen[it] = true
				local valid, name = pcall(Ability.GetName, it)
				if not valid or type(name) ~= "string" then complete, name = false, nil end
				local id = type(name) == "string" and name:match("^item_dark_carnival_relic_([%w_]+)$")
				if id and id ~= "satchel" and not ACH.is_relic(name) then
					items[id] = (items[id] or 0) + 1
					local ok, idx = pcall(Entity.GetIndex, it)
					if ok and type(idx) == "number" and idx > 0 then
						local set = entities[id] or {n = 0}
						entities[id] = set
						if not set[idx] then set[idx], set.n = true, set.n + 1 end
						observe(id, set.n, "inventory entity")
					end
					observe(id, items[id], "inventory count")
				end
			end
		end
		local mods, handles = {}, {}
		local read, list = pcall(NPC.GetModifiers, hero)
		if not read or type(list) ~= "table" then complete, list = false, {} end
		for _, m in ipairs(list) do
			local valid, name = pcall(Modifier.GetName, m)
			if not valid or type(name) ~= "string" then complete, name = false, nil end
			local id = type(name) == "string" and (name:match("^modifier_item_dark_carnival_relic_([%w_]+)$")
				or name:match("^modifier_dark_carnival_relic_([%w_]+)$"))
			if id and not handles[m] and id ~= "satchel" and not ACH.is_relic("item_dark_carnival_relic_" .. id) and (ids["item_dark_carnival_relic_" .. id] or id == "block_of_cheese") then
				handles[m] = true
				mods[name] = (mods[name] or 0) + 1
				observe(id, mods[name], "modifier count")
			end
		end
		for id, n in pairs(counts) do
			local old = peak[id] or 0
			peak[id] = math.max(old, n)
			for i = old + 1, n do
				local p = pending[id]
				if p then
					pending[id] = nil
					pcall(shared.wr_confirm, p.token, id, "confirmed")
				else
					pcall(shared.wr_acquired, "souvenir", id, evidence[id])
				end
			end
		end
		return complete
	end

	function shared.wr_sv_prepare(offered, selected, reason)
		local ok, baseline = pcall(scan)
		return function()
			local prior = pending[selected]
			if prior then
				pending[selected] = nil
				pcall(shared.wr_confirm, prior.token, nil, "unverified")
			end
			local token = shared.wr_choice("souvenir", offered, selected, reason)
			if token == nil then return end
			if ok and baseline then
				pending[selected] = {token = token, deadline = os.clock() + 5}
			else
				pcall(shared.wr_confirm, token, nil, "unverified")
			end
		end
	end

	function ach_mod.wr_sv_reset()
		expire(math.huge)
		peak, entities, pending = {}, {}, {}
	end
	ach_mod.wr_sv_scan = scan
end

function ach_mod.OnUpdate()
	local t = os.clock()
	if t < next_inv_t then return end
	next_inv_t = t + 1.5
	if not (Engine.IsInGame() and Engine.GetLevelNameShort() == "camp") then return end
	pcall(ach_mod.wr_sv_scan)
	ACH.load(true)
	if shared.boss_killed and not ACH.first_boss_cleared then ACH.commit_pending_souvenirs() end
	local hero = Heroes.GetLocal()
	if not hero or not Entities.Contains(hero) or not Entity.IsAlive(hero) then return end
	for _, slot in ipairs({0, 1, 2, 3, 4, 5, 6, 7, 8, 15, 16}) do
		local it = NPC.GetItemByIndex(hero, slot)
		if it and Entities.Contains(it) and Entity.IsAbility(it) then
			local ok_n, nm = pcall(Ability.GetName, it)
			if ok_n and type(nm) == "string" then
				if ACH.is_relic(nm) then
					ACH.mark_relic(nm)
				elseif nm:find("^item_dark_carnival_relic_") then
					ACH.mark_pending_souvenir(nm)
				end
			end
		end
	end
	for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
		local ok_m, mn = pcall(Modifier.GetName, m)
		if ok_m and type(mn) == "string" and (mn:find("^modifier_item_dark_carnival_relic_") or mn:find("^modifier_dark_carnival_relic_")) then
			ACH.mark_pending_souvenir(mn)
		end
	end
	refresh_status()
end

function ach_mod.OnGameEnd()
	ACH.drop_tooltip_panels()
	ach_mod.wr_sv_reset()
	next_gc_ask_t = os.clock() + 3.5
	ACH.load(true)
	if shared.boss_killed then ACH.commit_pending_souvenirs() end
	ACH.reset_run()
	shared.boss_killed = nil
	refresh_status()
end

return ach_mod
end)()}

