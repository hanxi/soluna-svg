---@meta soluna.svg

---SVG 解析：soluna-svg 的入口
---SVG parsing: the entry point of soluna-svg.
---
---把 SVG 文本转成 path 表（`soluna.VGPath`），交给 soluna-vg 生成几何。
---Converts SVG text into path tables (`soluna.VGPath`) for soluna-vg.
---
---```lua
---local paths, w, h = svg.parse(xml)
---local parts = vg.geometry(paths)
---local geos = {}
---for i, part in ipairs(parts) do
---	geos[i] = part.geometry
---end
---local ids = soluna.load_shapes(geos)
---```
---
---填充和描边颜色为 0xAARRGGBB，渐变默认取第一个色标。跳过全透明的填充和描边，
---零宽度的描边以及没有可见部分的图形。图形的 `opacity` 由 soluna-vg 乘进 alpha。
---Fill and stroke use 0xAARRGGBB. Gradients default to their first stop. Transparent
---paints, zero-width strokes and shapes without visible paint are omitted.
---soluna-vg applies the shape's `opacity` to the alpha channel.
---
---@class soluna.SVGGradient
---@field type "linear"|"radial"
---@field spread "pad"|"repeat"|"reflect"
---@field xform number[] 路径坐标到渐变坐标 / inverse paint transform
---@field stops table[] 有序的 {offset, argb} 数组 / ordered {offset, argb} pairs

---@class soluna.SVGPath : soluna.VGPath
---@field fill_gradient? soluna.SVGGradient
---@field stroke_gradient? soluna.SVGGradient

---@class soluna.SVGOpts
---@field gradients? boolean 保留渐变并输出白色遮罩，默认 false / keep gradients and emit white masks
---@field units? string 长度单位，默认 "px" / length unit, default "px"
---@field dpi? number 默认 96 / default 96
---@field scale? number 坐标缩放，默认 1 / coordinate scale, default 1

---解析 SVG 文本
---Parses SVG text.
---@param xml string SVG 源码 / SVG source
---@param opts? soluna.SVGOpts
---@return soluna.SVGPath[] paths
---@return number width
---@return number height
function parse(xml, opts)
end

return {}
