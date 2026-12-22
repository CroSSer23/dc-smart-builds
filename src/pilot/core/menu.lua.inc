__loaders["assets.dc_menu"] = function()
local ok_lang, language_name = pcall(function()
	local s = Menu.Find("SettingsHidden", "", "", "", "Main", "Language")
	return s and s:List()[s:Get() + 1]
end)
local ru = ok_lang and type(language_name) == "string" and language_name:match("%a+") == "ru"

local M = {
	main = ru and "Главная" or "Autoplay",
	fight = ru and "Бой" or "Fight",
	shop = ru and "Лавка" or "Shop",
	pick = ru and "Лобби" or "Lobby",
	service = ru and "Выход и сервис" or "Leave & Service",
	goals = ru and "Цели" or "Goals",
	memory = ru and "Память и статистика" or "Memory & Stats",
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

function M.link(from, id, icon, title, page, group)
	local b = from:Find(id) or from:Button(id, function() end)
	pcall(b.Icon, b, icon)
	b:ForceLocalization(title)
	b:SetCallback(function()
		local ok, g = pcall(M.group, page, group)
		if ok and g and g.Open then pcall(g.Open, g) end
	end)
	return b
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

pcall(function()
	M.start = M.group(M.main, "Quick start")
	local nav = M.group(M.main, "Navigation")
	nav:ForceLocalization(ru and "Быстрый доступ" or "Quick access")
	for _, l in ipairs({
		{"Go to fight", "\u{f71d}", ru and "Бой: поведение и комбо" or "Fight: behaviour and combo", M.fight, "What It Does"},
		{"Go to shop", "\u{f290}", ru and "Лавка: авто-закуп" or "Shop: auto-buy", M.shop, "Auto-Buy"},
		{"Go to lobby", "\u{f007}", ru and "Лобби: выбор героя" or "Lobby: hero select", M.pick, "Hero Select"},
		{"Go to party", "\u{f0c0}", ru and "Telegram и пати" or "Telegram & party", M.pick, "Telegram & Party"},
		{"Go to leave", "\u{f2f5}", ru and "Выход и ливеры" or "Leave & leavers", M.service, "Auto-Leave"},
		{"Go to goals", "\u{f091}", ru and "Цели: ачивки" or "Goals: achievements", M.goals, "Achievements"},
		{"Go to memory", "\u{f1da}", ru and "Память и статистика" or "Memory & stats", M.memory, "Run Memory"},
	}) do
		M.link(nav, l[1], l[2], l[3], l[4], l[5])
	end
end)

return M
end

