local function p_call(fn, ...)
	local ok, r = pcall(fn, ...)
	if ok then return r end
	return nil
end

local function panel_classes(p)
	local cls = p_call(p.GetClassList, p)
	if type(cls) ~= "table" then return {} end
	local map = {}
	for _, c in ipairs(cls) do map[c] = true end
	return map
end

local function icon_done_state(p)
	local cls = panel_classes(p)
	if cls.Completed or cls.Unlocked or cls.Collected or cls.Owned or cls.Achieved or cls.IsCompleted or cls.HasCleared then
		return true
	end
	if cls.Locked or cls.Grayscale or cls.Incomplete or cls.Unowned or cls.Missing or cls.Disabled or cls.NotEarned then
		return false
	end
	local par = p_call(p.GetParent, p)
	if par then
		local pcls = panel_classes(par)
		if pcls.Completed or pcls.Unlocked or pcls.Collected or pcls.Owned or pcls.Achieved then return true end
		if pcls.Locked or pcls.Grayscale or pcls.Incomplete or pcls.Unowned then return false end
	end
	return nil
end

function M.scan_dashboard()
	if not M.load(true) then return 0 end
	if not (Panorama and Panorama.GetPanelByName) then return 0 end
	local roots = {"DotaDashboard", "Tooltips", "PopupManager", "CustomUIRoot"}
	local parsed = 0
	local changed = false
	local seen_panels = {}

	local function walk(p, depth, in_ach_ctx)
		if not p or depth > 14 or seen_panels[p] then return end
		seen_panels[p] = true
		if not p_call(p.IsValid, p) then return end
		if p_call(p.IsVisible, p) == false then return end
		local pid = p_call(p.GetID, p) or ""
		local pt = p_call(p.GetPanelType, p) or ""
		local cls = p_call(p.GetClassList, p) or {}
		local cls_str = type(cls) == "table" and table.concat(cls, " ") or ""
		local src = (pt == "Image") and p_call(p.GetImageSrc, p) or nil
		local l_id = pid:lower()
		local l_cls = cls_str:lower()
		local l_src = type(src) == "string" and src:lower() or ""
		if pt == "Label" and (in_ach_ctx or l_id:find("souvenir", 1, true) or l_cls:find("souvenir", 1, true)) then
			local a, b = (p_call(p.GetText, p) or ""):match("(%d+)%s*/%s*(%d+)")
			a, b = tonumber(a), tonumber(b)
			if a and b and b >= 150 and b <= 250 and a <= b and M.panel_sv ~= a then M.panel_sv, changed = a, true end
		end
		local ach_match = in_ach_ctx
			or l_id:find("achiev", 1, true) or l_id:find("carnival", 1, true)
			or l_id:find("souvenir", 1, true) or l_id:find("relic", 1, true)
			or l_id:find("cogliacci", 1, true)
			or l_cls:find("achiev", 1, true) or l_cls:find("carnival", 1, true)
			or l_cls:find("souvenir", 1, true) or l_cls:find("relic", 1, true)
			or l_src:find("dark_carnival", 1, true)
		if ach_match and l_src ~= "" and icon_done_state(p) == true then
			local sv = l_src:match("dark_carnival_relic_([%w_]+)")
			if sv then sv = clean_souvenir_key(sv) end
			if sv and sv_valid()[sv] and not M.souvenirs[sv] then
				M.pending_souvenirs[sv] = nil
				M.souvenirs[sv] = true
				changed = true
				parsed = parsed + 1
			end
			local iname = TEX_TO_RELIC[texture_stem(l_src)]
			if iname and not M.relics[iname] then
				M.relics[iname] = true
				changed = true
				parsed = parsed + 1
			end
		end
		local cnt = p_call(p.GetChildCount, p) or 0
		for i = 0, cnt - 1 do
			local ch = p_call(p.GetChild, p, i)
			if ch then walk(ch, depth + 1, ach_match) end
		end
	end

	for _, rname in ipairs(roots) do
		local root = p_call(Panorama.GetPanelByName, rname, false)
		if root then walk(root, 0, false) end
	end

	if changed then M.save() end
	return parsed
end

local last_fb_probe_t = 0
function M.drop_tooltip_panels()
	scanned_inactive_panels = setmetatable({}, {__mode = "k"})
end

local JS_READ_ACH_TOOLTIP = [[
(function(){
	try {
		var tip = $.GetContextPanel();
		var root = tip;
		while (root && root.GetParent && root.GetParent()) root = root.GetParent();
		var lbl = root && root.FindChildTraverse ? root.FindChildTraverse('__dc_ach_bridge') : null;
		if (lbl) lbl.text = '';
		var out = [];
		var check = ['Completed','Unlocked','Collected','Owned','Achieved','IsCompleted','HasCleared','HasCompleted','Earned','Done','Complete','Active','Obtained','Claimed','Cleared','Checked','Locked','Grayscale','Gray','GrayedOut','Incomplete','Unowned','Missing','Disabled','NotEarned','Unachieved','Hidden','Dimmed','Dim','TooltipVisible','Revealed','Found'];
		var walk = function(p, d, inEntries) {
			if (!p || d > 10 || out.length > 1800) return;
			var pt = p.paneltype || '';
			var pid = p.id || '';
			var par = p.GetParent ? p.GetParent() : null;
			var isEntriesBox = (pid === 'AchievementTooltipHeroEntries' || pid === 'AchievementTooltipItemEntries' || pid === 'AchievementTooltipLabelEntries');
			var cls = [];
			for (var i = 0; i < check.length; i++) {
				var c = check[i];
				if ((p.BHasClass && p.BHasClass(c)) || (par && par.BHasClass && par.BHasClass(c))) cls.push(c);
			}
			var hn = p.heroname || '';
			var itn = p.itemname || '';
			var abn = p.abilityname || '';
			if (hn || itn || abn || pt === 'Image' || (inEntries && (pt === 'Label' || pt.indexOf('Souvenir') !== -1 || pt.indexOf('Relic') !== -1))) {
				var ac = p.GetAttributeString ? p.GetAttributeString('src', '') : '';
				out.push(pt + '|' + hn + '|' + itn + '|' + abn + '|' + cls.join(',') + '|src=' + ac);
			}
			var n = p.GetChildCount ? p.GetChildCount() : 0;
			for (var k = 0; k < n; k++) walk(p.GetChild(k), d + 1, inEntries || isEntriesBox);
		};
		walk(tip, 0, false);
		if (lbl) lbl.text = out.join('\n');
	} catch (e) {}
})();
]]

local function parse_progress_nums(prog_txt)
	if type(prog_txt) ~= "string" then return nil, nil end
	local a, b = prog_txt:match("(%d+)%s*/%s*(%d+)")
	return tonumber(a), tonumber(b)
end

local positive_cls = {completed=true, unlocked=true, collected=true, owned=true, achieved=true, iscompleted=true,
	hascleared=true, hascompleted=true, earned=true, done=true, complete=true, obtained=true, claimed=true, cleared=true, checked=true}
local negative_cls = {locked=true, grayscale=true, gray=true, grayedout=true, incomplete=true, unowned=true,
	missing=true, disabled=true, notearned=true, unachieved=true, hidden=true, dimmed=true, dim=true}
local function is_positive_cls(lcls)
	local positive
	for token in lcls:gmatch("[%w_%-]+") do
		if negative_cls[token] then return false end
		if positive_cls[token] then positive = true end
	end
	return positive
end

local function quick_tip_header(root_p)
	local title_txt, prog_txt = "", ""
	local function walk_hdr(p, depth)
		if not p or depth > 4 or (title_txt ~= "" and prog_txt ~= "") then return end
		if not p_call(p.IsValid, p) then return end
		local pt = p_call(p.GetPanelType, p) or ""
		if pt == "Label" then
			local cls = p_call(p.GetClassList, p) or {}
			local cls_str = type(cls) == "table" and table.concat(cls, " ") or ""
			if title_txt == "" and cls_str:find("AchievementTooltipTitle", 1, true) then
				title_txt = p_call(p.GetText, p) or ""
			elseif prog_txt == "" and cls_str:find("AchievementTooltipProgress", 1, true) then
				prog_txt = p_call(p.GetText, p) or ""
			end
			return
		end
		local pid = p_call(p.GetID, p) or ""
		if pid == "AchievementTooltipHeroEntries" or pid == "AchievementTooltipItemEntries" or pid == "AchievementTooltipLabelEntries" then
			return
		end
		local cnt = p_call(p.GetChildCount, p) or 0
		for i = 0, cnt - 1 do
			local ch = p_call(p.GetChild, p, i)
			if ch then walk_hdr(ch, depth + 1) end
		end
	end
	walk_hdr(root_p, 0)
	return title_txt, prog_txt
end

