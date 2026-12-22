local B64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"
local b64_index = {}
for i = 1, #B64 do b64_index[B64:sub(i, i)] = i - 1 end

local function from_base64(text)
	local out, bits, count = {}, 0, 0
	for ch in text:gmatch("[%w%+/]") do
		bits = bits * 64 + b64_index[ch]
		count = count + 6
		if count >= 8 then
			count = count - 8
			local byte = math.floor(bits / 2 ^ count) % 256
			out[#out + 1] = string.char(byte)
			bits = bits % 2 ^ count
		end
	end
	return table.concat(out)
end

local function read_kv(blob)
	if blob:sub(1, 4) ~= "VBKV" then return nil end
	local pos = 9
	local function cstring()
		local stop = blob:find("\0", pos, true)
		if not stop then return nil end
		local s = blob:sub(pos, stop - 1)
		pos = stop + 1
		return s
	end
	if blob:byte(pos) ~= 0 then return nil end
	pos = pos + 1
	cstring()
	local out = {}
	while pos <= #blob do
		local kind = blob:byte(pos)
		pos = pos + 1
		if kind == 8 or kind == 11 then break end
		local key = cstring()
		if not key then break end
		if kind == 1 then
			out[key] = cstring()
		elseif kind == 2 or kind == 3 then
			local fmt = kind == 2 and "<i4" or "<f"
			out[key] = string.unpack(fmt, blob, pos)
			pos = pos + 4
		else
			break
		end
	end
	return out
end

local B = {
	_pvalid = function(p) return p ~= nil and (p:IsValid() and true or false) end,
	_pbounds = function(p)
		if not p or not p:IsValid() then return nil end
		return p:GetBounds()
	end,
	_pfind = function(root, id) return root:FindChildTraverse(id) end,
	_ptext = function(p)
		if p:GetPanelType() == "Label" then return p:GetText() end
		return nil
	end,
	_pchild_cnt = function(p) return p:GetChildCount() end,
	_pchild_at = function(p, i) return p:GetChild(i) end,
	_pvis = function(p) return p:IsVisible() end,
	_pclass = function(p, cls) return p:HasClass(cls) end,
	_pid = function(p) return p:GetID() end,
	_pparent = function(p) return p:GetParent() end,
	NEVER_BUY = {
		item_flask = true, item_clarity = true, item_tango = true, item_tango_single = true,
		item_enchanted_mango = true, item_faerie_fire = true, item_blood_grenade = true,
		item_smoke_of_deceit = true, item_dust = true, item_ward_observer = true,
		item_ward_sentry = true, item_ward_dispenser = true, item_branches = true,
		item_tpscroll = true, item_famango = true, item_great_famango = true,
		item_greater_famango = true, item_bottle = true,
		item_rapier = true, item_caster_rapier = true,
	},
	EARLY_JUNK = {
		item_null_talisman = true, item_wraith_band = true, item_bracer = true, item_soul_ring = true,
		item_orb_of_corrosion = true, item_magic_wand = true, item_magic_stick = true,
		item_urn_of_shadows = true, item_falcon_blade = true, item_blight_stone = true,
		item_buckler = true, item_headdress = true, item_ring_of_basilius = true,
		item_dc_fairy_trinket = true, item_dc_keen_optic = true, item_quelling_blade = true,
		item_wind_lace = true, item_infused_raindrop = true, item_fluffy_hat = true,
		item_crown = true, item_diadem = true, item_cloak = true, item_ring_of_protection = true,
		item_gauntlets = true, item_slippers = true, item_mantle = true, item_circlet = true,
		item_sobi_mask = true, item_ring_of_regen = true, item_orb_of_venom = true,
		item_orb_of_frost = true, item_pers = true,
	},
	STANDALONE_NO_PARTS = {
		item_blink = true, item_ghost = true, item_glimmerdark_shield = true,
		item_guardian_shell = true, item_stonework_pendant = true, item_stony_coat = true,
		item_gravel_foot = true, item_carapace_of_qaldin = true, item_preserved_skull = true,
		item_sign_of_the_arachnid = true, item_ice_dragon_maw = true, item_ambient_sorcery = true,
		item_bogduggs_cudgel = true, item_bogduggs_lucky_femur = true,
		item_dagon_2 = true, item_dagon_3 = true, item_dagon_4 = true, item_dagon_5 = true,
	},
	SURVIVAL = {
		item_dc_force_boots = true,
		item_satanic = true, item_heart = true, item_skadi = true, item_black_king_bar = true,
		item_shivas_guard = true, item_octarine_core = true, item_bloodstone = true,
		item_assault = true, item_sange_and_yasha = true, item_kaya_and_sange = true,
		item_ristuls_devotion = true, item_consecrated_wraps = true, item_dc_giants_ring = true,
		item_eternal_shroud = true, item_berserkers_sabatons = true,
		item_slippers_of_the_abyss = true, item_treads_of_ermacor = true,
		item_dc_boots_of_bearing = true, item_dc_paladin_sword = true,
		item_vampire_fangs = true, item_lifesteal = true,
		item_sange = true, item_soul_booster = true,
	},
	SUPPORT_AURA = {
		item_mekansm = true, item_pavise = true, item_solar_crest = true, item_vladmir = true,
		item_glimmer_cape = true, item_pipe = true, item_crimson_guard = true,
		item_holy_locket = true, item_urn_of_shadows = true, item_spirit_vessel = true,
		item_medallion_of_courage = true, item_headdress = true, item_buckler = true,
		item_ring_of_basilius = true, item_force_staff = true, item_aeon_disk = true,
		item_lotus_orb = true, item_sphere = true, item_blade_mail = true,
		item_rod_of_atos = true, item_vanguard = true, item_dc_trickster_cloak = true,
		item_guardian_greaves = true, item_ancient_janggo = true, item_shadow_amulet = true,
	},
	swap_tried = {},
	swap_disabled = false,
	swap_next = 0,
	sockets_full_sig = nil,
}
local dialog = nil

local function foreign_event(data)
	local hero = Heroes.GetLocal()
	local lp = Players and Players.GetLocal and Players.GetLocal() or nil
	local my_pid = lp and Player and Player.GetPlayerID and Player.GetPlayerID(lp) or nil
	if my_pid ~= nil and data.player_id ~= nil and data.player_id ~= my_pid then return true end
	if hero and data.entindex_hero ~= nil and data.entindex_hero ~= Entity.GetIndex(hero) then return true end
	return false
end

local function on_custom_event(name, data)
	if foreign_event(data) then return end
	local function shop_dialog_live()
		return dialog and dialog.npc == SHOPKEEPER and B and B.shop_panel_visible and B.shop_panel_visible()
	end
	if name == "interact_event_npc" then
		local npc_nm = data.event_npc_name or ""
		if npc_nm == SHOPKEEPER and shop_dialog_live() then return end
		dialog = {npc = npc_nm, entindex = data.entindex_event_npc, opened = os.clock()}
	elseif name == "interact_event_npc_response" then
		local dismissed = (data.dismiss or 0) == 1 or (data.event_npc_response or 0) == 0
		local non_shop_pick = dialog and dialog.npc ~= SHOPKEEPER and (data.event_npc_response or 0) > 0
		if dismissed or non_shop_pick then
			if shop_dialog_live() then return end
			dialog = nil
			Config.WriteString("dc_shared", "npc_pick", "")
		end
	end
end

function build.OnPostReceivedNetMessage(msg)
	if msg.message_id ~= 148 then return end
	local js = protobuf.decodeToJSONfromObject(msg.msg_object)
	local name = js:match('"event_name":%s*"([^"]*)"')
	if name == "on_affix_socket_changed" then
		local data64 = js:match('"data":%s*"([^"]*)"')
		local kv = data64 and read_kv(from_base64(data64))
		if kv and foreign_event(kv) then return end
		if B then
			B.tool_revision = (B.tool_revision or 0) + 1
			B.sockets_full_sig = nil
		end
		return
	end
	if name ~= "interact_event_npc" and name ~= "interact_event_npc_response" then return end
	local data64 = js:match('"data":%s*"([^"]*)"')
	local kv = data64 and read_kv(from_base64(data64)) or {}
	on_custom_event(name, kv)
end

local function title_case(text)
	return (text:lower():gsub("(%a)([%w']*)", function(a, b) return a:upper() .. b end))
end

local function hero_key()
	local hero = Heroes.GetLocal()
	return hero and NPC.GetUnitName(hero):gsub("^npc_dota_hero_", "") or ""
end

local function plan()
	return B.bp_plan() or HERO_PLAN[hero_key()] or {items = {}, abilities = {}}
end

local function is_caster()
	return not plan().attacker
end

local ATTRIBUTE = {[0] = "str", [1] = "agi", [2] = "int"}

local function hero_profile(v)
	local hero = Heroes.GetLocal()
	local is_att = plan().attacker
	if v and v.path then
		local att_c, spl_c = 0, 0
		for name in pairs(v.path) do
			local d = ITEM_DATA[name]
			if d and d.e == "a" then att_c = att_c + 1
			elseif d and d.e == "s" then spl_c = spl_c + 1 end
		end
		if att_c >= 3 and att_c > spl_c then is_att = true
		elseif spl_c >= 3 and spl_c > att_c then is_att = false end
	end
	local attack = is_att and 0.78 or 0.25
	local spell = 1 - attack
	local ranged = hero and NPC.IsRanged(hero)
	local surv = ui.survivability ~= nil and ui.survivability:Get() == true
	local w = {
		damage = 0.35 + 1.15 * attack, attack_speed = 0.35 + 1.15 * attack,
		lifesteal = (surv and 0.45 or 0.30) + attack * 0.95,
		attack_range = ranged and 0.35 + 1.1 * attack or 0,
		spell_amp = 0.35 + 1.18 * spell, cdr = 0.45 + 1.05 * spell, cast_range = 0.28 + 0.78 * spell,
		spell_lifesteal = (surv and 0.45 or 0.30) + spell * 0.95,
		mana = 0.40 + 0.50 * spell, mana_regen = 0.40 + 0.50 * spell,
		hp = surv and 1.08 or 0.80, armor = surv and 0.98 or 0.80, magic_res = surv and 0.98 or 0.78,
		hp_regen = surv and 0.85 or 0.60, evasion = 0.85, status_res = 0.82, ms = 0.65,
		str = surv and 0.88 or 0.72, agi = 0.78, int = 0.76,
	}
	local primary = hero and ATTRIBUTE[Hero.GetPrimaryAttribute(hero)]
	if primary then w[primary] = math.max(w[primary], 1.2) else w.str, w.agi, w.int = 1, 1, 1 end
	w.all = (w.str + w.agi + w.int) / 3
	return {w = w, effect = {a = 0.4 + attack, s = 0.4 + spell, n = 1}, surv = surv, attacker = is_att}
end

local function strip_dc(name)
	return (name:gsub("_dc$", ""))
end

local function ability_factor(ability)
	local hero = Heroes.GetLocal()
	if not hero then return nil end
	local key = hero_key()
	local short = strip_dc(ability)
	if short:sub(1, #key + 1) ~= key .. "_" then return nil end
	for i, stem in ipairs(plan().abilities) do
		if short:find(stem, 1, true) then return i == 1 and 1.6 or 1.2, i == 1 end
	end
	for i = 0, 23 do
		local a = NPC.GetAbilityByIndex(hero, i)
		if a and strip_dc(Ability.GetName(a)) == short then
			if Ability.IsUltimate(a) then return 1.1, false end
			if Ability.IsInnate(a) then return 0.5, false end
			return Ability.GetLevel(a) > 0 and 0.9 or 0.6, false
		end
	end
	return 0.6, false
end

