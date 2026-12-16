-- bin/soluna modules/soluna-svg/test/svg.game
--
-- Needs both modules: soluna-vg (path tables → geometry) and soluna-svg
-- (SVG text → path tables). The library search path below assumes the two
-- repositories build into `build/lib` next to this one.

local soluna = require "soluna"
local file = require "soluna.file"
local matshape = require "soluna.material.shape"

soluna.set_window_title "soluna-svg sample"

local extlua = require "soluna.extlua"

-- soluna chdir's to the directory of the .game file before running the game
-- thread, and extlua.preload must be called from there, so the library search
-- path below is relative to this test directory.
local LIB_DIRS <const> = {
	"..",					-- this module
	"../../soluna-vg",			-- the sibling module
	"../../../3rd/soluna-vg",
	"../../../vendor/soluna-vg",
	".",
}
local cpath = {}
for _, dir in ipairs(LIB_DIRS) do
	cpath[#cpath + 1] = dir .. "/build/lib/?.so"
	cpath[#cpath + 1] = dir .. "/build/lib/?.dylib"
	cpath[#cpath + 1] = dir .. "/build/lib/?.dll"
end
package.cpath = table.concat(cpath, ";") .. ";" .. package.cpath

-- extlua.preload can only be called once per process, and it installs the
-- `require` searcher, so both modules go in one call.
local function open_lib(name)
	local path = assert(package.searchpath(name, package.cpath), "Cannot find " .. name .. " in package.cpath")
	-- the parentheses drop the extra assert() return value
	return (assert(package.loadlib(path, "extlua_init"), "Cannot load " .. path))
end

extlua.preload { open_lib "vg", open_lib "svg" }
package.searchers[#package.searchers + 1] = extlua.searcher

local vg = require "ext.vg"
local svg = require "ext.svg"

local ICON_DIRS <const> = {
	"icons/",
	"../test/icons/",
}

local function load_icon(name)
	for _, dir in ipairs(ICON_DIRS) do
		local data = file.load(dir .. name)
		if data then
			return data
		end
	end
	error("Cannot load icon " .. name)
end

local args = ...
local batch = args.batch

local geos, colors = {}, {}
for _, name in ipairs { "hexagon.svg", "ring.svg" } do
	local xml = load_icon(name)
	local paths = svg.parse(xml)
	local generated = vg.geometry(paths)
	for _, part in ipairs(generated) do
		local i = #geos + 1
		geos[i] = part.geometry
		colors[i] = part.color
	end
end

local ids = soluna.load_shapes(geos)

local callback = {}

function callback.frame(count)
	local x, y = 80, 80
	for i = 1, #ids do
		batch:add(matshape.shape(ids[i], colors[i]), x, y)
		x = x + 140
		if x > 560 then
			x = 80
			y = y + 140
		end
	end
	-- the AA fringe stays one physical pixel wide under layer scaling
	batch:layer(3, 0, 0, 0)
	batch:add(matshape.shape(ids[1], colors[1]), 200, 400)
	batch:layer()
end

return callback
