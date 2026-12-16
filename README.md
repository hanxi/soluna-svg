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
test/paint.lua      parser and color tests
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
make test SOLUNA_DIR=/path/to/soluna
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

local xml = assert(file.load "icons/hexagon.svg")
local paths, w, h = svg.parse(xml)          -- path tables, viewBox size
local parts = vg.geometry(paths)            -- geometry strings + colors
local geos = {}
for i, part in ipairs(parts) do
	geos[i] = part.geometry
end
local ids = soluna.load_shapes(geos)
for i, id in ipairs(ids) do
	batch:add(matshape.shape(id, parts[i].color), x, y)
end
```

`svg.parse(xml, opts)` returns `paths, width, height`. Each visible shape
produces a path table. Fill and stroke colors use Soluna's `0xAARRGGBB`
format and include their own opacity. The shape's `opacity` is applied by
`vg.geometry`. Fully transparent paints and zero-width strokes are omitted.
If nothing is visible, the path array is empty.

Options: `units` (default `"px"`), `dpi` (default 96), `scale` (coordinate
scale, default 1 — use it to bake the viewBox to a target size).

### Gradient paints

By default, gradients use the first stop's color. Pass `{ gradients = true }`
to `svg.parse` to keep the paint description. A gradient fill or stroke then
has a white mask color and a matching `fill_gradient` or `stroke_gradient` table.
Draw the mask with VG and apply the gradient in a separate material.

- `type` is `linear` or `radial`. `spread` is `pad`, `repeat` or `reflect`.
- `stops` contains ordered `{ offset, argb }` pairs. A zero alpha byte here
  means transparent. A paint with no visible stops is omitted.
- `xform` contains NanoSVG's inverse transform, adjusted for `opts.scale`.
  Given `a,b,c,d,e,f`, compute `u = a*x + c*y + e` and `v = b*x + d*y + f`.
  Use `v` for linear gradients and `sqrt(u*u + v*v)` for centered radial gradients.

## Limits

- NanoSVG omits `fill-opacity` and `stroke-opacity` on gradient paints.
  For object bounding box coordinates, use percentages such as `100%`.
  Separate radial focal points are unsupported.
- For transparent solid colors use `fill-opacity="0"` or `stroke-opacity="0"`.
  NanoSVG does not recognize the CSS keyword `transparent`.
- `<use>`, `clipPath`, `mask`, CSS class selectors, filters and
  `stroke-dasharray` are not supported (nanosvg's limits);
- text elements are not converted;
- nanosvg is unmaintained upstream, but it is only linked into this module:
  swapping the parser only touches this repository.

## License

[MIT](LICENSE)
