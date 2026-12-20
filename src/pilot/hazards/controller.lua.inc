__modules[#__modules + 1] = {"hazard", (function()
local HZ = __require("assets.dc_hazard")
local shared = __require("assets.dc_shared")
local M = {live = false, mode_at = 0, in_mode = false}

local function live()
	return M.live and not shared.hazard_off
end

local function stop()
	if M.live then
		M.live = false
		HZ.enable_bus(false)
		HZ.reset()
	end
end

function M.OnUpdate()
	local tc = os.clock()
	if tc >= M.mode_at then
		M.mode_at = tc + 0.4
		M.in_mode = Engine.IsInGame() and Engine.GetLevelNameShort() == "camp"
	end
	local hero = M.in_mode and not shared.hazard_off and Heroes.GetLocal()
	if not hero or not Entities.Contains(hero) then return stop() end
	if tc - (shared.boss_active_at or -99) > 1 then shared.boss_active_name = nil end
	M.live = true
	HZ.enable_bus(true)
	local ok, err = pcall(HZ.tick, hero)
	if not ok then
		HZ.reset()
		error(err, 0)
	end
end

function M.OnStartSound(data)
	if live() and data and (data.name == HZ.SONG_SOUND or data.name == "Hero_Morphling.ReplicateEnd") then HZ.on_start_sound(data) end
end

function M.OnParticleCreate(data) if live() then HZ.on_particle_create(data) end end
function M.OnParticleUpdate(data) if live() then HZ.on_particle_update(data) end end
M.OnParticleUpdateFallback = M.OnParticleUpdate
function M.OnParticleUpdateEntity(data) if live() then HZ.on_particle_update_ent(data) end end
function M.OnParticleDestroy(data) if live() then HZ.on_particle_destroy(data) end end
function M.OnLinearProjectileCreate(data) if live() then HZ.on_linear_create(data) end end
function M.OnLinearProjectileDestroy(data) if live() then HZ.on_linear_destroy(data) end end
function M.OnProjectile(data) if live() then HZ.on_projectile(data) end end
function M.OnProjectileLoc(data) if live() then HZ.on_projectile_loc(data) end end
function M.OnTargetProjectileDestroy(data) if live() then HZ.on_target_projectile_destroy(data) end end
function M.OnModifierCreate(npc, mod) if live() then HZ.on_modifier_create(npc, mod) end end
function M.OnModifierUpdate(npc, mod) if live() then HZ.on_modifier_update(npc, mod) end end
function M.OnModifierDestroy(npc, mod) if live() then HZ.on_modifier_destroy(npc, mod) end end
function M.OnUnitAnimation(data) if live() then HZ.on_unit_animation(data) end end
function M.OnUnitAnimationEnd(data) if live() then HZ.on_unit_animation_end(data) end end
function M.OnNpcDying(npc) if live() then HZ.on_npc_dying(npc) end end
function M.OnEntityCreate(ent) if live() then HZ.on_entity_create(ent) end end
function M.OnEntityDestroy(ent) if live() then HZ.on_entity_destroy(ent) end end
function M.OnEntityHurt(data) if live() then HZ.on_entity_hurt(data) end end

function M.OnGameEnd()
	stop()
	shared.boss_active_name, shared.boss_active_at = nil, nil
end

function M.OnPreReload()
	stop()
end

return M
end)()}

