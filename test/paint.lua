local svg = require "ext.svg"

local xml = [[
	<svg xmlns="http://www.w3.org/2000/svg" width="32" height="24">
		<defs>
			<linearGradient id="paint">
				<stop offset="0" stop-color="#ea7032"/>
				<stop offset="1" stop-color="#000000"/>
			</linearGradient>
		</defs>
		<rect width="8" height="8" fill="#4a90e2" stroke="#12283d"/>
		<rect width="8" height="8" fill-opacity="0" stroke="#e24a90"/>
		<rect width="8" height="8" fill="#ff8001" fill-opacity="0.5"
			stroke="#123456" stroke-opacity="0" opacity="0.5"/>
		<rect width="8" height="8" fill="url(#paint)"/>
	</svg>
]]

-- NanoSVG edits its input. The caller must be able to reuse the Lua string.
for i = 1, 2 do
	local paths, w, h = svg.parse(xml)
	assert(not xml:find("\0", 1, true))
	assert(w == 32 and h == 24 and #paths == 4)
	assert(paths[1].fill == 0xff4a90e2 and paths[1].stroke == 0xff12283d)
	assert(paths[2].fill == nil and paths[2].stroke == 0xffe24a90)
	assert(paths[3].fill == 0x7fff8001 and paths[3].stroke == nil)
	assert(paths[3].opacity == 0.5)
	assert(paths[4].fill == 0xffea7032)
end

local empty = svg.parse [[
	<svg xmlns="http://www.w3.org/2000/svg" width="8" height="8">
		<defs>
			<radialGradient id="clear">
				<stop offset="0" stop-color="#112233" stop-opacity="0"/>
				<stop offset="1" stop-color="#445566"/>
			</radialGradient>
		</defs>
		<rect width="8" height="8" fill="url(#clear)"/>
		<rect width="8" height="8" fill="none" stroke="none"/>
		<rect width="8" height="8" fill="none" stroke="red" stroke-width="0"/>
		<rect width="8" height="8" fill-opacity="0" stroke="red" stroke-opacity="0"/>
		<rect width="8" height="8" fill="red" stroke="blue" opacity="0"/>
	</svg>
]]
assert(#empty == 0)

-- Request a white mask even if the first stop is clear. Preserve its RGB.
local masks = svg.parse([[
	<svg xmlns="http://www.w3.org/2000/svg" width="100" height="100">
		<defs>
			<linearGradient id="fade" spreadMethod="reflect">
				<stop offset="0" stop-color="#123456" stop-opacity="0"/>
				<stop offset="0.5" stop-color="#a023de"/>
				<stop offset="1" stop-color="#77bbff"/>
			</linearGradient>
			<radialGradient id="edge">
				<stop offset="0" stop-color="red"/>
				<stop offset="1" stop-color="blue"/>
			</radialGradient>
			<linearGradient id="none">
				<stop offset="0" stop-opacity="0"/>
			</linearGradient>
		</defs>
		<rect width="100" height="100" fill="url(#fade)" stroke="url(#edge)" opacity="0.5"/>
		<rect width="100" height="100" fill="url(#none)"/>
	</svg>
]], { gradients = true, scale = 2 })
assert(#masks == 1)
local path = masks[1]
assert(path.fill == 0xffffffff and path.stroke == 0xffffffff and path.opacity == 0.5)
local paint = path.fill_gradient
assert(paint.type == "linear" and paint.spread == "reflect")
assert(#paint.stops == 3 and paint.stops[1][2] == 0x00123456)
assert(paint.stops[2][1] == 0.5 and paint.stops[2][2] == 0xffa023de)
assert(math.abs(paint.xform[2] * 200 + paint.xform[6] - 1) < 1e-5)
assert(path.stroke_gradient.type == "radial" and path.stroke_gradient.spread == "pad")
local dashed = svg.parse([[
	<svg xmlns="http://www.w3.org/2000/svg" width="32" height="32">
		<ellipse cx="16" cy="16" rx="12" ry="10" fill="none" stroke="black"
			stroke-dasharray="3 4" stroke-dashoffset="-1"/>
	</svg>
]], { scale = 2 })
assert(dashed[1].dash[1] == 6 and dashed[1].dash[2] == 8)
assert(dashed[1].dash_offset == -2)
print("soluna-svg paint tests passed")
