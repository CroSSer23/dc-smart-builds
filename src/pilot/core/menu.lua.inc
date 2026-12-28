__loaders["assets.dc_menu"] = function()
local ok_lang, language_name = pcall(function()
	local s = Menu.Find("SettingsHidden", "", "", "", "Main", "Language")
	return s and s:List()[s:Get() + 1]
end)
local ru = ok_lang and type(language_name) == "string" and language_name:match("%a+") == "ru"

local page_ru = ru
pcall(function()
	local saved = Config.ReadString("dc_menu", "page_lang", "")
	if saved == "ru" or saved == "en" then
		page_ru = saved == "ru"
	elseif ok_lang and type(language_name) == "string" then
		Config.WriteString("dc_menu", "page_lang", ru and "ru" or "en")
	end
end)

local M = {
	main = page_ru and "Главная" or "Autoplay",
	fight = page_ru and "Бой" or "Fight",
	shop = page_ru and "Лавка" or "Shop",
	pick = page_ru and "Лобби" or "Lobby",
	service = page_ru and "Выход и сервис" or "Leave & Service",
	goals = page_ru and "Цели" or "Goals",
	memory = page_ru and "Память и статистика" or "Memory & Stats",
	is_ru = ru,
	folds = {},
	moved = {},
	full = true,
	want = {},
	briefs = {},
	brief_rows = {},
}

function M.group(page, name)
	return Menu.Create("Miscellaneous", "Other", "Dark Carnival", page, name)
end

function M.find(page, group, widget)
	return Menu.Find("Miscellaneous", "Other", "Dark Carnival", page, group, widget)
end

function M.moved_switch(from, to, id, default, icon)
	local saved = from:Find(id) or from:Switch(id, default)
	pcall(saved.Visible, saved, false)
	local control = to:Find(id) or to:Switch(id, saved:Get(), icon)
	local last
	local function sync()
		local old, new = saved:Get(), control:Get()
		if old ~= new then
			if last ~= nil and new == last then control:Set(old) else saved:Set(new) end
		end
		last = control:Get()
	end
	control:SetCallback(sync)
	M.moved[#M.moved + 1] = sync
	pcall(sync)
	return control
end

function M.retire(group)
	pcall(function()
		group:Visible(false)
		group:Parent():Visible(false)
	end)
end

local function changed(row)
	if row.on and row.on() then return true end
	for i = 3, #row do if changed(row[i]) then return true end end
	local w, default = row[1], row[2]
	if default == nil then return false end
	local ok, differs = pcall(function()
		if type(default) ~= "function" then return w:Get() ~= default end
		for _, id in ipairs(w:List()) do if w:Get(id) ~= default(id) then return true end end
		return false
	end)
	return not ok or differs
end

local function draw(brief)
	local any = M.full
	for _, row in ipairs(brief) do
		local on = M.want[row[1]] ~= false and (M.full or row.open)
		any = any or on
		if on ~= row.shown then
			row.shown = on
			pcall(row[1].Visible, row[1], on)
		end
	end
	if brief.group and any ~= brief.shown then
		brief.shown = any
		pcall(brief.group.Visible, brief.group, any)
	end
end

function M.show(w, on)
	M.want[w] = on
	local row = M.brief_rows[w]
	if not row then
		pcall(w.Visible, w, on)
		return
	end
	row.open = row.open or on and changed(row)
	draw(row.brief)
end

function M.brief(rows, group)
	local brief = {group = group}
	for _, row in ipairs(rows) do
		if row[1] then
			row.brief, row.open = brief, changed(row)
			brief[#brief + 1], M.brief_rows[row[1]] = row, row
		end
	end
	M.briefs[#M.briefs + 1] = brief
	draw(brief)
end

function M.sync_brief()
	M.full = M.all == nil or M.all:Get() == true
	for _, brief in ipairs(M.briefs) do
		for _, row in ipairs(brief) do row.open = changed(row) end
		draw(brief)
	end
end

function M.sync_folds()
	if M.all and M.all:Get() ~= M.full then M.sync_brief() end
	if not M.full then
		for _, brief in ipairs(M.briefs) do
			for _, row in ipairs(brief) do row.open = row.open or changed(row) end
			draw(brief)
		end
	end
	for _, s in ipairs(M.moved) do pcall(s) end
	for _, f in ipairs(M.folds) do
		local ok, v = pcall(f.pred or f.parent.Get, f.parent)
		local on = ok and v == true
		if on ~= f.shown then
			f.shown = on
			for _, c in ipairs(f.children) do
				if c then M.show(c, on) end
			end
		end
	end
end

function M.reveal(parent, children, pred)
	if not parent then return end
	M.folds[#M.folds + 1] = {parent = parent, children = children, pred = pred}
	M.sync_folds()
end

pcall(function() M.start = M.group(M.main, "Quick start") end)
pcall(function()
	local all = M.start:Find("Show All Settings") or M.start:Switch("Show All Settings", false, "\u{f1de}")
	all:ForceLocalization(ru and "Все настройки" or "All settings")
	all:ToolTip(__tipwrap(ru and "Показывает редкие и тонкие настройки на всех страницах. Скрытые настройки продолжают работать со своими значениями. Изменённые вами видны всегда."
		or "Shows rare and fine-tuning settings on every page. Hidden settings keep working with their values. The ones you changed are always visible."))
	all:SetCallback(M.sync_brief)
	M.all = all
end)
M.sync_brief()

return M
end

