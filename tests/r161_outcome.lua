local f = assert(io.open(assert(arg[1], "path required"), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(a, b)
	local s = assert(src:find(a, 1, true), a)
	return src:sub(s, assert(src:find(b, s, true), b) - 1)
end
local function run(o)
	local clock, state = 0, 6
	local me, mate, saved = {up = o.me, team = 2}, {up = o.mate, team = 2}, nil
	local dash = {IsValid = function() return true end, IsVisible = function() return true end, GetID = function() return "PostGame" end,
		GetClassList = function() return {o.class, "DarkCarnival"} end, GetPanelType = function() return "Panel" end, GetChildCount = function() return 0 end}
	local E
	E = {history = {}, current = {result = "active", deaths = {}, team = 2, last_alive = {room = o.room}, final_kill = o.kill}, shared = {},
		Log = {Write = function(s)  end}, checkpoint = function() end, refresh = function() end, accept_at = 0,
		os = {clock = function() return clock end}, Panorama = {GetPanelByName = function(n) return n == "DotaDashboard" and dash or nil end},
		Engine = {IsInGame = function() return true end, GetLevelNameShort = function() return "camp" end},
		GameRules = {GetGameState = function() return state end, GetLobbyObjectJson = function() end},
		Enum = {GameState = {DOTA_GAMERULES_STATE_GAME_IN_PROGRESS = 5, DOTA_GAMERULES_STATE_POST_GAME = 6}},
		Heroes = {GetLocal = function() return me end, GetAll = function() return {me, mate} end},
		Entities = {Contains = function(e) return e ~= nil end, GetAll = function() return {} end}, NPC = {IsIllusion = function() return false end},
		Entity = {IsAlive = function(e) return e.up end, GetTeamNum = function(e) return e.team end}}
	E.finish = function() saved, E.current = E.current, nil end
	setmetatable(E, {__index = _G})
	assert(load(cut("local function post_result(late)", "function history.OnEntityHurt") .. cut("local function resolve(result, src)", "\nlocal function loadout(hero)"), "o", "t", E))()
	E.history.OnFrame()
	if E.current.result ~= "active" then return E.current.result, E.current.reason end
	E.deadline, E.next_result = 30, 0
	clock = 5
	E.history.OnFrame()
	clock = 31
	if E.current then E.history.OnFrame() end
	return saved.result, saved.reason
end
local fin, mid = "combat_16_cogliacci_transformed", "combat_7_pie_catapults"
local function is(want, o)
	local got, why = run(o)
	assert(got == want, tostring(got) .. " " .. tostring(why) .. " instead of " .. want)
end
is("loss", {class = "victory", me = false, mate = false, room = mid})
is("loss", {class = "victory", me = false, mate = false, room = fin})
is("win", {class = "victory", me = false, mate = true, room = fin})
is("win", {class = "victory", me = false, mate = false, room = fin, kill = true})
is("win", {class = "victory", me = true, mate = false, room = fin})
is("win", {class = "defeat", me = true, mate = false, room = fin})
is("loss", {class = "defeat", me = true, mate = true, room = mid})
is("loss", {class = "defeat", me = false, mate = true, room = fin})
print("OK")
