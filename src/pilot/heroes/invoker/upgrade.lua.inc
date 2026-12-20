function fight.invoker_pick_aghanim(hero, tag)
	if not hero or not Entity.IsAlive(hero) then return false end
	if not (NPC.GetUnitName(hero) or ""):lower():find("invoker", 1, true) then return false end
	local t = GameRules.GetGameTime()
	local hidx = Entity.GetIndex(hero)
	if invoker_mem.hero ~= hidx then inv_reset_mem(hidx) end

	local function send_choice(is_scepter, want_id, attempt)
		local s_bool = is_scepter and "true" or "false"
		local kind = is_scepter and "scepter" or "shard"
		if attempt % 3 == 1 and NetChannel and NetChannel.SendNetMessage then
			local payload = string.format('{"aghanim_id":%d,"scepter":%s,"target_entindex":%d}', want_id, s_bool, hidx)
			local ok_s, sent_s = pcall(NetChannel.SendNetMessage, "CDOTAClientMsg_ChooseAghanimUpgrade", payload)
			if ok_s and sent_s ~= false then
				log("invoker: sent ChooseAghanimUpgrade", kind, "id=" .. tostring(want_id))
				return true
			end
		elseif attempt % 3 == 2 and NetChannel and NetChannel.SendNetMessage then
			local payload = string.format('{"aghanim_id":%d,"scepter":%s}', want_id, s_bool)
			local ok_s, sent_s = pcall(NetChannel.SendNetMessage, "CDOTAClientMsg_ChooseAghanimUpgrade", payload)
			if ok_s and sent_s ~= false then
				log("invoker: sent ChooseAghanimUpgrade (default ent)", kind, "id=" .. tostring(want_id))
				return true
			end
		end
		if Panorama and Panorama.GetPanelByName and Engine and Engine.RunScript then
			local ok_h, hud = pcall(Panorama.GetPanelByName, "DotaHud", false)
			if ok_h and hud then
				local js = string.format([[
(function(){
	var hud = $.GetContextPanel();
	while (hud && hud.GetParent && hud.GetParent()) hud = hud.GetParent();
	if (!hud) return;
	function findByType(p, t) {
		if (!p) return null;
		if (p.paneltype === t) return p;
		var n = p.GetChildCount ? p.GetChildCount() : 0;
		for (var i = 0; i < n; i++) {
			var r = findByType(p.GetChild(i), t);
			if (r) return r;
		}
		return null;
	}
	function findClickable(p, d) {
		if (!p || d > 4) return null;
		if (p.paneltype === "Button" || p.paneltype === "RadioButton") return p;
		var n = p.GetChildCount ? p.GetChildCount() : 0;
		for (var i = 0; i < n; i++) {
			var r = findClickable(p.GetChild(i), d + 1);
			if (r) return r;
		}
		return null;
	}
	var picker = findByType(hud, "DOTAAghanimUpgradePicker");
	if (!picker) return;
	var c1 = "%s", c2 = "%s", showId = %d, want = %d;
	function selectAndConfirm() {
		if (!picker || !picker.IsValid || !picker.IsValid()) return;
		var list = picker.FindChildTraverse("UpgradeList");
		if (list && list.GetChildCount() > 0) {
			var idx = want;
			if (idx < 0 || idx >= list.GetChildCount()) idx = 0;
			var opt = list.GetChild(idx);
			if (opt) {
				$.DispatchEvent("Activated", opt, "mouse");
				var inner = findClickable(opt, 0);
				if (inner && inner !== opt) $.DispatchEvent("Activated", inner, "mouse");
			}
		}
		$.Schedule(0.12, function(){
			if (!picker || !picker.IsValid || !picker.IsValid()) return;
			var confirm = picker.FindChildTraverse("ConfirmButton");
			if (confirm && confirm.enabled !== false) {
				$.DispatchEvent("Activated", confirm, "mouse");
			}
			$.DispatchEvent("DOTAAghanimConfirmUpgrade", picker);
		});
	}
	if (!picker.BHasClass("ShowPicker")) {
		var aghs = findByType(hud, "DOTAAghsStatusDisplay");
		var btn = aghs && (aghs.FindChildTraverse(c1) || aghs.FindChildTraverse(c2));
		if (btn) $.DispatchEvent("Activated", btn, "mouse");
		else $.DispatchEvent("DOTAAghanimShowUpgradePicker", picker, showId);
		$.Schedule(0.16, selectAndConfirm);
	} else {
		selectAndConfirm();
	}
})();]],
					is_scepter and "AghsStatusScepterContainer" or "AghsStatusShardContainer",
					is_scepter and "ScepterContainer" or "ShardContainer",
					is_scepter and 1 or 0,
					want_id - 1
				)
				if pcall(Engine.RunScript, js, hud) then
					log("invoker: triggered DOTAAghanimUpgradePicker UI", kind, "id=" .. tostring(want_id))
					return true
				end
			end
		end
		return false
	end

	local function field_set(name)
		local ok_f, uid = pcall(Entity.GetField, hero, name)
		local has_field = ok_f and type(uid) == "number"
		return has_field and uid > 0, has_field
	end

	local function shard_step()
		local m = invoker_mem
		if m.shard_done or t < m.shard_next_t then return false end
		m.shard_next_t = t + 0.35
		local shard, slot
		for i = 0, 5 do
			local item = NPC.GetItemByIndex(hero, i)
			local name = item and Ability.GetName(item)
			if name == "item_aghanims_shard" or name == "item_aghanims_shard_roshan" then
				shard, slot = item, i
				break
			end
		end
		local consumed = NPC.HasModifier(hero, "modifier_item_aghanims_shard_consumed")
		if not shard and not consumed and not (NPC.HasShard and NPC.HasShard(hero))
			and not NPC.HasModifier(hero, "modifier_item_aghanims_shard") then return false end
		local already, known = field_set("m_nShardUpgradeID")
		if already then
			m.shard_done = true
			if m.shard_tries > 0 or m.shard_casts > 0 then log("invoker: shard upgrade confirmed") end
			return false
		end
		if shard and not consumed then
			local idx = Entity.GetIndex(shard)
			if m.shard_item ~= idx then
				m.shard_item, m.shard_casts, m.shard_retry, m.shard_tries = idx, 0, 0, 0
			end
			local beh = Ability.GetBehavior(shard, false) or Ability.GetBehavior(shard) or 0
			local kind
			if not has(beh, B_PASSIVE) then
				kind = has(beh, B_UNIT) and "unit" or (has(beh, B_NO_TARGET) and "none" or nil)
			end
			if kind and t >= m.shard_retry then
				if Ability.IsHidden(shard) or (Ability.IsActivated and not Ability.IsActivated(shard)) or Ability.IsInAbilityPhase(shard)
					or not Ability.IsCastable(shard, NPC.GetMana(hero)) then return false end
				local delay = math.max(0.12, (Ability.GetCastPoint(shard) or 0) + 0.08)
				local sent, result
				if kind == "unit" then
					sent, result = pcall(Ability.CastTarget, shard, hero, false, false, true, tag)
				else
					sent, result = pcall(Ability.CastNoTarget, shard, false, false, true, tag)
				end
				m.shard_casts = m.shard_casts + 1
				m.shard_retry = t + (m.shard_casts < 3 and 2.5 or 12)
				local accepted = sent and result ~= false
				log("invoker: shard", "slot=" .. slot, kind, accepted and "requested" or "rejected")
				if accepted then
					m.shard_next_t = t + math.max(0.6, delay)
					return true, delay
				end
				m.shard_next_t = m.shard_retry
				return false
			end
			if kind then return false end
		end
		if not known and m.shard_tries >= 6 then return false end
		m.shard_tries = m.shard_tries + 1
		m.shard_next_t = t + (m.shard_tries <= 6 and 1.1 or 8)
		return send_choice(false, 2, m.shard_tries)
	end

	if invoker_mem.want or NPC.HasState(hero, HEXED) or NPC.HasState(hero, MUTED) then return false end
	local requested, delay = shard_step()
	if requested then return true, delay end

	if not invoker_mem.scepter_done then
		local has_scepter = NPC.HasScepter(hero)
			or NPC.GetItem(hero, "item_ultimate_scepter", true) ~= nil
			or NPC.GetItem(hero, "item_ultimate_scepter_2", true) ~= nil
			or NPC.HasModifier(hero, "modifier_item_ultimate_scepter")
			or NPC.HasModifier(hero, "modifier_item_ultimate_scepter_consumed")
			or NPC.HasModifier(hero, "modifier_item_ultimate_scepter_roshan")
		if has_scepter then
			local already, has_field = field_set("m_nScepterUpgradeID")
			if already then
				invoker_mem.scepter_done = true
				if (invoker_mem.scepter_tries or 0) > 0 then log("invoker: scepter upgrade confirmed") end
			elseif not has_field and (invoker_mem.scepter_tries or 0) >= 6 then
				invoker_mem.scepter_done = true
			elseif t >= (invoker_mem.scepter_next_t or 0) then
				invoker_mem.scepter_tries = (invoker_mem.scepter_tries or 0) + 1
				invoker_mem.scepter_next_t = t + (invoker_mem.scepter_tries <= 6 and 1.1 or 8.0)
				send_choice(true, NPC.HasModifier(hero, "modifier_item_dark_carnival_relic_solar_mirror") and 3 or 2, invoker_mem.scepter_tries)
				return true
			end
		else
			invoker_mem.scepter_tries, invoker_mem.scepter_next_t = 0, 0
		end
	end

	return false
end

