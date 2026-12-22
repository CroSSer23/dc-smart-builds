function H.on_particle_update_ent(data)
	if not (data and data.index) then return end
	local hz = active["pt:" .. tostring(data.index)]
	if not hz then return end
	if data.entity and Entity.IsEntity(data.entity) then
		if hz.cog_speed or hz.bike_spawn or hz.wheel_ring then
			local cp = tonumber(data.controlPoint) or 0
			local thinker = safe_uname(data.entity) == "npc_dota_thinker"
			if cp==0 and not hz.world_origin and thinker then
				local p = Entity.GetAbsOrigin(data.entity)
				if p then hz.x,hz.y,hz.z = p.x,p.y,p.z or 0 end
			elseif cp==1 and hz.cog_speed and not hz.world_end and thinker then
				local p = Entity.GetAbsOrigin(data.entity)
				if p then hz.ex,hz.ey = p.x,p.y end
			end
			if hz.cog_speed then H.update_beam(hz) end
			return
		end
		if hz.wheel then return end
		if hz.landing=="marker" and safe_uname(data.entity)=="npc_dota_cogliacci_bounce_ball" then
			hz.ball_index = Entity.GetIndex(data.entity)
		end
		if hz.morph_mark or hz.bounce or hz.ability_name == "dark_carnival_cogliacci_bounce_attack"
			or (hz.landing == "marker" and (in_cogliacci() or safe_uname(data.entity)=="npc_dota_cogliacci_bounce_ball")) then

			if not hz.x and (tonumber(data.controlPoint) or 0)==0 and safe_uname(data.entity)=="npc_dota_thinker" then
				local ok,p = pcall(Entity.GetAbsOrigin,data.entity)
				if ok and p then hz.x,hz.y,hz.z = p.x,p.y,p.z end
			end
			return
		end
		if hz.rolling and (tonumber(data.controlPoint) or 0) ~= 0 then return end
		if hz.rock or hz.landing == "pie" then
			local ok, p = pcall(Entity.GetAbsOrigin, data.entity)
			if ok and p then update_landing(hz, tonumber(data.controlPoint) or 0, p) end
			return
		end
		if hz.sharp_warning then

			local cp = tonumber(data.controlPoint) or 0
			if cp == hz.cp_pos and is_ally_npc(data.entity) then active[hz.id]=nil; return end
			if cp == hz.cp_pos or cp == hz.cp_end then
				local ok,p = pcall(Entity.GetAbsOrigin,data.entity)
				if ok and p then on_pt_cp({index=data.index,controlPoint=cp,position=p}) end
			end
			return
		end
		if is_ally_npc(data.entity) or (hz.ability_name == MORPH .. "sniper_shrapnel" and H.allied_shrapnel_thinker(data.entity)) then
			active[hz.id] = nil
			return
		end
		if hz.label and hz.label:find("whoopee_cushion", 1, true)
			and safe_uname(data.entity) == "npc_dota_dark_carnival_whoopie_clown" then
			active[hz.id] = nil
			return
		end
		hz.src_ent = data.entity
		local is_th = (safe_uname(data.entity) == "npc_dota_thinker")
		if hz.pending_shrapnel and (is_th or (safe_uname(data.entity) or ""):find("morphling_automaton", 1, true)) then
			hz.pending_shrapnel = nil
		end
		if hz.ground_effect and not is_th and not (hz.revenant and (safe_uname(data.entity) or ""):find("revenant", 1, true)) then
			hz.src_ent = nil
			return
		end
		if is_th then hz.src_is_thinker = true end
		local cp = tonumber(data.controlPoint) or 0
		if cp == (hz.cp_pos or 0) then

			local can_snap = (hz.sh ~= "zone") or hz.follow_ent or is_th or (not hz.x)
			if can_snap then
				local ok_p, p = pcall(Entity.GetAbsOrigin, data.entity)
				if ok_p and p then
					hz.x, hz.y, hz.z = p.x, p.y, p.z
					if hz.sh == "spotlight_arena" then hz.ax, hz.ay, hz.az = p.x, p.y, p.z end
				end
			end
			if hz.sh == "cone" then hz.fx, hz.fy = ent_forward(data.entity) end
		end
	end
end

function H.on_particle_destroy(data)
	if not (data and data.index) then return end
	local idx_s = tostring(data.index)
	local hz, ice = active["pt:" .. idx_s], H.ice_index[idx_s]
	if ice then ice.removed, H.ice_index[idx_s] = gt_now(), nil end
	if hz then release_particle(idx_s, hz, gt_now()) end
end

local smash_by_unit = {
	npc_dota_giant_melee_clown = "giant_clown_melee_smash",
	npc_dota_giga_melee_clown = "giga_clown_melee_smash",
	npc_dota_giga_melee_frog = "giga_frog_melee_smash",
	npc_dota_dark_carnival_gaoler = "dark_carnival_gaoler_melee_smash",
}

function H.smash_info(mod, mn)
	if not mn or not mn:find("melee_smash",1,true) then return end
	local ok, ab = pcall(Modifier.GetAbility, mod)
	local name, radius
	if ok and ab then
		local got, value = pcall(Ability.GetName, ab)
		if got and KV_ABILITIES[value] and value:find("melee_smash",1,true) then name = value end
		local read, r = pcall(Ability.GetLevelSpecialValueFor, ab, "impact_radius")
		if read and type(r) == "number" and r >= 100 and r <= 800 then radius = r end
	end
	local has_caster, caster = pcall(Modifier.GetCaster, mod)
	local unit = has_caster and caster and safe_uname(caster) or nil
	if not name then name = smash_by_unit[unit] end
	if not name and mn:find("giga_clown_melee_smash",1,true) then name = "giga_clown_melee_smash" end
	if not name and mn:find("giga_frog_melee_smash",1,true) then name = "giga_frog_melee_smash" end
	if not name and mn:find("gaoler_melee_smash",1,true) then name = "dark_carnival_gaoler_melee_smash" end
	local spec = name and KV_ABILITIES[name]
	local source = radius and "live" or (spec and spec.r and "kv" or "fallback")
	return name or "melee_smash", radius or (spec and spec.r) or 250, unit, source
end

local function thinker_rule(mod,mn)
	if mn:find(MORPH.."morph_",1,true) then return end
	local rule=match_rule(THINKER_MOD_RULES,mn:lower())
	if rule or not Modifier.GetAbility or not Ability.GetName then return rule end
	local ok,ab=pcall(Modifier.GetAbility,mod)
	if not ok or not ab then return end
	local named,name=pcall(Ability.GetName,ab)
	if named and type(name)=="string" and (is_morph_spell(name) or name==H.wounds) then
		for _,spec in ipairs(THINKER_MOD_RULES) do
			if spec.ability==name then return spec end
		end
	end
end

local eliteByMod = {}
for _, kind in ipairs({"explosive", "shock", "decay", "freezing"}) do
	eliteByMod["modifier_dark_carnival_elite_" .. kind] = kind
end
local carriers = setmetatable({}, {__mode = "k"})
local function remember_elite(npc, kind)
	local flags = carriers[npc]
	if not flags then flags = {}; carriers[npc] = flags end
	flags[kind] = true
	return flags
end

function H.death_key(kind,idx,npc)
	local id="elite:"..kind..":"..idx
	local h=active[id]
	if h and h.owner~=npc then
		landing_seq=landing_seq+1
		h.id="death:"..landing_seq
		active[h.id],active[id]=h,nil
	end
	return id
end

local function elite_death(npc, idx)
	if shared.in_airlock or not hero_team or not Entity.IsEntity(npc) then return end
	local ok, team = pcall(Entity.GetTeamNum, npc)
	if not ok or not team or team == hero_team then return end
	local flags = carriers[npc]
	carriers[npc] = nil
	local ok_m, mods = pcall(NPC.GetModifiers, npc)
	if ok_m and type(mods) == "table" then
		for i = 1, #mods do
			local valid, name = pcall(Modifier.GetName, mods[i])
			local kind = valid and eliteByMod[name]
			if kind then flags = flags or {}; flags[kind] = true end
		end
	end
	if not flags then return end
	local t = gt_now()
	local explosive = flags.explosive or (flags.lost_explosive and flags.lost_explosive >= t)
	local shock = flags.shock or (flags.lost_shock and flags.lost_shock >= t)
	if not (explosive or shock) then return end
	local ok_p, p = pcall(Entity.GetAbsOrigin, npc)
	if not ok_p or not p or not p.x or not p.y then return end
	if explosive then
		local id=H.death_key("blast",idx,npc)
		active[id]=active[id] or {id=id,owner=npc,layer="think",label="elite_explosive_death",sh="circle",
			t=TIER_HEAVY,dt="none",x=p.x,y=p.y,z=p.z or 0,r=400,hp_pct=40,t0=t,t_hit=t+1.5,t_exp=t+1.6}
	end
	if shock then
		local id=H.death_key("shock",idx,npc)
		active[id]=active[id] or {id=id,owner=npc,layer="think",label="elite_shock_death",sh="donut",
			t=TIER_HEAVY,dt="none",x=p.x,y=p.y,z=p.z or 0,r=550,spd=467,band=0,cc=true,dmax=34,
			t0=t+1,t_hit=0,t_exp=t+1+550/467+0.1}
	end
end

function H.elite_threat(npc)
	local f = carriers[npc]
	if f == nil then
		f = false
		local ok, mods = pcall(NPC.GetModifiers, npc)
		if ok and type(mods) == "table" then
			for i = 1, #mods do
				local v, n = pcall(Modifier.GetName, mods[i])
				local k = v and eliteByMod[n]
				if k then f = f or {}; f[k] = true end
			end
		end
		carriers[npc] = f
	end
	if not f then return end
	return f.shock and 550 or f.explosive and 400 or f.decay and 600 or f.freezing and 350 or nil
end

function H.on_modifier_create(npc, mod, updating)
	if not (npc and mod) or shared.in_airlock then return end
	if not updating then
		local ok,name=pcall(Modifier.GetName,mod)
		if ok and (name==H.hw_wind or name==H.hw_aim) and safe_uname(npc)=="npc_dota_morphling_automaton" then
			H.hw_lane(npc,Entity.GetIndex(npc),Entity.GetAbsOrigin(npc),gt_now(),name==H.hw_wind and mod or nil)
			next_scan_t=0
			return
		end
		if ok and type(name)=="string" and name:find("infest",1,true) then H.infest_next=0 end
		if ok and type(name)=="string" and (name:find("primal_beast_boss_onslaught_",1,true)
			or name=="modifier_primal_beast_trample" or name=="modifier_dark_carnival_primal_beast_trample") then
			next_scan_t=0
		end
	end
	if npc==hero_ref then
		local ok,name=pcall(Modifier.GetName,mod)
		if ok and type(name)=="string" and (name:find("siphon",1,true) or name:find("life_drain",1,true)) then
			next_scan_t=0
		end
		return
	end
	if updating and carriers[npc] then return end
	local ok_m, mn = pcall(Modifier.GetName, mod)
	local kind = ok_m and eliteByMod[mn]
	if kind then
		if not is_ally_npc(npc) then remember_elite(npc, kind) end
		return
	end
	local un = safe_uname(npc)
	if un=="npc_dota_giga_melee_clown" and not is_ally_npc(npc) then
		if ok_m and type(mn)=="string" and mn:find("giga_clown_jump_smash",1,true)
			and not mn:find("cooldown",1,true) and not mn:find("passive",1,true) then
			local t=gt_now()
			local got,expiry=pcall(Modifier.GetDieTime,mod)
			if got and type(expiry)=="number" and expiry>t and expiry<=t+1.6 then
				H.clown_jump(npc,Entity.GetIndex(npc),Entity.GetAbsOrigin(npc),t,t,expiry)
			end
		end
		return
	end
	if un ~= "npc_dota_thinker" and un ~= "npc_dota_explosive_barrel" then return end
	if ok_m and type(mn)=="string" and mn:find("explosive_barrel",1,true)
		and not mn:find("cooldown",1,true) and not mn:find("passive",1,true) then
		local ok_ab,ab=pcall(Modifier.GetAbility,mod)
		local ok_name,name=pcall(Ability.GetName,ab)
		local ok_t,impact=pcall(Modifier.GetDieTime,mod)
		local t=gt_now()
		if ok_ab and ok_name and name=="aghsfort_explosive_barrel" and ok_t and type(impact)=="number"
			and impact>t and impact<t+30 and not is_ally_npc(npc) then
			local r=H.barrel_radius(ab)
			local ok_p,p=pcall(Entity.GetAbsOrigin,npc)
			if r and ok_p and p then
				local id="barrel:"..tostring(Entity.GetIndex(npc))
				active[id]={id=id,layer="think",sh="circle",t=TIER_HEAVY,dt="none",r=r,
					x=p.x,y=p.y,z=p.z or 0,t0=t,t_hit=impact,t_exp=impact+0.15,
					label="explosive_barrel",ability_name=name,mod=mod}
			end
		end
		return
	end
	if un~="npc_dota_thinker" then return end
	if not (ok_m and type(mn) == "string" and mn ~= "") then return end
	if mn == H.wheel_marker then H.note_anchor(npc, gt_now()) return end
	local rule = thinker_rule(mod,mn)
	if not rule or (rule.pat=="shrapnel" and H.allied_shrapnel_thinker(npc)) then return end

	local caster = nil
	if Modifier.GetCaster then
		local ok_c, c = pcall(Modifier.GetCaster, mod)
		if ok_c and c and Entity.IsEntity(c) then caster = c end
	end
	if caster then
		local cu = safe_uname(caster)
		local ok_h, is_h = false, false
		if Entity.IsHero then ok_h, is_h = pcall(Entity.IsHero, caster) end
		local is_hero_caster = (ok_h and is_h == true) or (cu ~= nil and cu:find("^npc_dota_hero_") ~= nil)
		if (is_hero_caster or is_morph_spell(rule.ability)) and is_ally_npc(caster) then return end
	elseif rule.enemy_only then
		local copied = mn:find(MORPH,1,true)
		if not shared.boss_active_name and not (rule.pat=="shrapnel" and copied and H.morph_room()) then return end
		if rule.ally_hero and team_has_hero(rule.ally_hero) and not copied then return end
	end
	local ok_p, p = pcall(Entity.GetAbsOrigin, npc)
	if not (ok_p and p) then return end
	local t = gt_now()
	local ok_dt, die_t = pcall(Modifier.GetDieTime, mod)
	local has_die = (ok_dt and type(die_t) == "number" and die_t > t and die_t < t + 30)
	if rule.nether_pre then
		local id = "th:"..tostring(Entity.GetIndex(npc))..":"..rule.pat
		local old = active[id]
		if updating and not old then return end
		local start = old and old.t0 or t
		local impact = old and old.t_hit or (start+rule.dly)
		if has_die then impact=math.min(impact,die_t) end
		active[id]={
			id=id, layer="think", sh=rule.sh, t=rule.t, dt=rule.dt, dmax=rule.dmax,
			x=p.x, y=p.y, z=p.z or 0, r=rule.r, nether_pre=true,
			t0=start, t_hit=impact, t_exp=impact+BLAST_TAIL, label=short_label(mn),
			ability_name=rule.ability, source_idx=caster and Entity.GetIndex(caster) or nil,
		}
		merge_blast(active[id])
		return
	end
	local wound=rule.ability==H.wounds
	if is_morph_spell(rule.ability) or wound then
		if wound and (caster and (safe_uname(caster)~="npc_dota_life_stealer_automaton" or is_ally_npc(caster))
			or (not caster and not tostring(shared.boss_active_name or shared.run_stage or ""):find("life_stealer_automaton",1,true))) then return end
		local id="th:"..tostring(Entity.GetIndex(npc))..":"..rule.pat
		local old=active[id]
		if old and old.mod~=mod then
			if updating then return end
			old=nil
		end
		local zone=rule.sh=="zone"
		if updating and not old and not zone then return end
		local start=old and old.t0 or t
		local deadline=start+(rule.dly or 1)
		if has_die then deadline=zone and die_t or math.min(deadline,die_t) end
		if old and not zone then deadline=math.min(deadline,old.t_hit) end
		active[id]={id=id,layer="think",sh=rule.sh,t=rule.t,dt=rule.dt,bkb=rule.bkb,cc=rule.cc,
			dmax=rule.dmax or 800,r=rule.r,x=p.x,y=p.y,z=p.z or 0,t0=start,
			t_hit=zone and 0 or deadline,t_exp=deadline+(zone and 0 or 0.1),exact_tti=false,
			guarded=wound or rule.guarded,mod=mod,open_wounds=wound,
			label=wound and "wounds_ground" or rule.pat,ability_name=rule.ability,source_idx=caster and Entity.GetIndex(caster) or nil}
		if wound then
			for key,h in pairs(active) do
				if h.wound_trace and (h.x-p.x)^2+(h.y-p.y)^2<=rule.r^2 then active[key]=nil end
			end
		end
		return
	end
	local smash, radius = H.smash_info(mod, mn)
	if rule.pat=="giga_clown_jump_smash" then smash,radius=rule.pat,rule.r end
	if smash then
		if smash=="giant_clown_melee_smash" and caster then active["smash_ready:"..Entity.GetIndex(caster)]=nil end

		local id = "th:" .. tostring(Entity.GetIndex(npc)) .. ":" .. rule.pat
		local old = updating and active[id]
		if updating and not old then return end
		local start = old and old.t0 or t
		local impact = has_die and die_t or (old and old.t_hit or start + 1.0)
		active[id] = {
			id=id, layer="think", sh="circle", t=rule.t or TIER_HEAVY, dt="phys", bkb=true, cc=true,
			x=p.x, y=p.y, z=p.z or 0, r=radius, t0=start, t_hit=impact, t_exp=impact+0.15,
			exact_tti=false, landing="smash", guarded=true, eta=impact, label=smash, ability_name=smash, source_idx=caster and Entity.GetIndex(caster) or nil,
		}
		return
	end
	local id = "th:" .. tostring(Entity.GetIndex(npc)) .. ":" .. rule.pat
	local exp = has_die and die_t or (t + (rule.dly or 5.0))
	local t_hit = (rule.sh == "circle") and (has_die and math.min(exp, t + (rule.dly or 1.6)) or (t + (rule.dly or 1.1))) or 0

	if rule.pat=="elite_meteoric" then
		local closest,d2=nil,48*48
		for _,mark in pairs(active) do
			if mark.label=="elite_meteoric_target" and mark.x and mark.y and t<mark.t_exp then
				if mark.thinker_key==id then closest=mark break end
				local dist=(mark.x-p.x)^2+(mark.y-p.y)^2
				if not mark.thinker_key and dist<=d2 then closest,d2=mark,dist end
			end
		end
		if closest then
			bind_meteor(closest,{id=id,t_hit=has_die and t_hit,exact_tti=has_die and exp-t>=0.85,
				source_idx=caster and Entity.GetIndex(caster)})
			return
		end
	elseif rule.sh == "circle" then
		for _, hz in pairs(active) do
			local same = (hz.label == "calldown_marker" and not hz.ability_name) or (hz.ability_name and hz.ability_name == rule.ability)
			if (hz.thinker_key == id or (not hz.thinker_key and hz.layer == "pt" and same))
				and hz.sh == "circle" and not hz.nether_pre and hz.landing ~= "pie" and hz.x and hz.y then
				local dx, dy = hz.x - p.x, hz.y - p.y
				if dx * dx + dy * dy <= 48 * 48 then
					hz.thinker_key = id
					active[id] = nil
					if has_die then

						local merge_exp = math.min(exp, t + (rule.dly or 2.0) + 0.50)
						if hz.landing then hz.eta = math.max(hz.eta or 0, merge_exp) end
						hz.t_hit = t_hit
						hz.exact_tti = (merge_exp - t) >= 0.85
						hz.t_exp = math.min(math.max(hz.t_exp or merge_exp, merge_exp + 0.1), merge_exp + 0.35)
					end
					if rule.ability then
						hz.ability_name = rule.ability
						hz.source_idx = caster and Entity.GetIndex(caster) or nil
						hz.r = math.max(hz.r or 0, rule.r or 0)
					end
					if rule.t > hz.t then hz.t = rule.t end
					if rule.cc then hz.cc = true end
					if rule.bkb then hz.bkb = true end
					if (rule.dmax or 0) > (hz.dmax or 0) then hz.dmax = rule.dmax end
					return
				end
			end
		end
	end

	active[id] = {
		id = id, layer = "think", sh = rule.sh, meteor=rule.pat=="elite_meteoric",
		t = rule.t, dt = rule.dt or "magic",
		bkb = rule.bkb == true, cc = rule.cc == true,
		dmax = rule.dmax or 800,
		x = p.x, y = p.y, z = p.z or 0,
		r = rule.r or 260,
		exact_tti = has_die and (exp - t) >= 0.85,
		src_ent = npc,
		t0 = t, t_hit = (has_die or is_morph_spell(rule.ability)) and t_hit or 0, t_exp = exp,
		guarded = rule.acid or rule.time_field or is_morph_spell(rule.ability), acid=rule.acid,time_field=rule.time_field,
		label = rule.time_field and "time_zone" or rule.pat=="elite_meteoric" and rule.pat or short_label(mn), ability_name = rule.ability,
		source_idx = caster and Entity.GetIndex(caster) or nil,
	}
	if rule.acid then H.escape.pool(active,active[id]) end
end

