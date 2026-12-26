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
	local function sync()
		if saved:Get() ~= control:Get() then saved:Set(control:Get()) end
	end
	control:SetCallback(sync)
	M.moved[#M.moved + 1] = sync
	pcall(sync)
	return control
end

function M.sync_folds()
	for _, s in ipairs(M.moved) do pcall(s) end
	for _, f in ipairs(M.folds) do
		local ok, v = pcall(f.pred or f.parent.Get, f.parent)
		local on = ok and v == true
		if on ~= f.shown then
			f.shown = on
			for _, c in ipairs(f.children) do
				if c and c.Visible then pcall(c.Visible, c, on) end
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

return M
end

