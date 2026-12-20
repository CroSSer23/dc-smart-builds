__loaders["assets.dc_nav"] = function()
local shared = __require("assets.dc_shared")
return {
	grid_ok = function(x, y, z) return shared.nav_grid_ok ~= nil and shared.nav_grid_ok(x, y, z) end,
	tree_blocked_pt = function(x, y, r) return shared.nav_tree_blocked ~= nil and shared.nav_tree_blocked(x, y, r) end,
	wall_blocked_xy = function(x, y) return shared.blocked_at ~= nil and shared.blocked_at(x, y) end,
}
end
