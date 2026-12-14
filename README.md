# soluna-svg

SVG text → path tables for [soluna-vg](https://github.com/hanxi/soluna-vg).

An [extlua](https://blog.codingnow.com/2026/03/soluna_external_lib.html) module:
it parses SVG with [nanosvg](https://github.com/memononen/nanosvg) and emits the
same `path table` format that `soluna-vg` consumes, so the two modules stay
independent (this one does not know how the geometry is built, and it does not
need the engine).

```
SVG text → nanosvg (NSVGimage) → path tables (Lua) → soluna-vg → geometry
```

## Layout

```
src/
  svgparse.c        nanosvg implementation (single translation unit)
  lsvg.c            ext.svg.parse (NSVGimage → path tables)
  svg_extlua.c      extlua entry (luaapi_init + extlua_init)
clibs/svg/make.lua  wasm side module (emcc)
Makefile            native .so / .dylib / .dll
docs/svg.lua        API
test/svg.lua        engine side sample (needs soluna-vg too)
test/icons/*.svg
3rd/nanosvg         submodule
```

## Requirements

- a soluna checkout (`extlua/extlua.c`)
- `soluna-vg` if you actually want to draw the result
- `3rd/nanosvg` — by Mikko Mononen, zlib

## Build

```bash
git submodule update --init
make SOLUNA_DIR=/path/to/soluna
# → build/lib/svg.so (or .dylib / .dll)
```

WebAssembly side module: import `clibs/svg/make.lua` from the project root
`make.lua` when compiling with emcc; it assumes the layout

```
<project>/
├── 3rd/soluna/          the engine
├── 3rd/soluna-svg/      this repository
└── make.lua
```

## Use

```lua
-- svg.game: entry : svg.lua
-- soluna-vg has to be preloaded in the same call: extlua.preload can only be
-- used once per process, so load both libraries together
-- (see test/svg.lua) and append extlua.searcher to package.searchers.
local svg = require "ext.svg"
local vg = require "ext.vg"

local xml = assert(file.load "icons/home.svg")
local paths, w, h = svg.parse(xml)          -- path tables, viewBox size
local parts = vg.geometry(paths)            -- geometry strings + colors
local ids = soluna.load_shapes(parts)
batch:add(matshape.shape(ids[1], parts[1].color), x, y)
```

`svg.parse(xml, opts)` returns `paths, width, height`. One SVG shape produces
one path table, so a multi-color icon naturally becomes several parts.

Options: `units` (default `"px"`), `dpi` (default 96), `scale` (coordinate
scale, default 1 — use it to bake the viewBox to a target size).

## Limits

- gradients are reduced to their first stop;
- `<use>`, `clipPath`, `mask`, CSS class selectors, filters and
  `stroke-dasharray` are not supported (nanosvg's limits);
- text elements are not converted;
- nanosvg is unmaintained upstream, but it is only linked into this module:
  swapping the parser only touches this repository.

## License

[MIT](LICENSE)
