-- wasm side module for soluna-svg.
--
-- Imported from the project root make.lua when compiling with emcc:
--
--   lm:import "3rd/soluna-svg/clibs/svg/make.lua"
--
-- Native builds use this repository's Makefile instead.
--
-- Assumes the layout
--
--   <project>/3rd/soluna      the engine
--   <project>/3rd/soluna-svg  this repository

local lm = require "luamake"

local engine = lm.basedir / "3rd/soluna"
local root = lm.basedir / "3rd/soluna-svg"

lm:dll "svg" {
	sources = {
		root / "src/svgparse.c",
		root / "src/lsvg.c",
		root / "src/svg_extlua.c",
		engine / "extlua/extlua.c",
	},
	includes = {
		root / "3rd/nanosvg/src",
		engine / "3rd/lua",
		engine / "3rd",
		engine / "extlua",
	},
	emcc = {
		flags = { "-pthread", "-fPIC", "-fwasm-exceptions" },
		ldflags = { "-pthread", "-fwasm-exceptions" },
	},
}
