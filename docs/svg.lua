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
---local ids = soluna.load_shapes(parts)
---```
---
---一条 SVG shape 产出一个 path 表；渐变按第一个 stop 的纯色处理；
---`opacity` 原样放进 path 表，由 soluna-vg 乘进 alpha。
---One SVG shape produces one path table. Gradients are reduced to the first
---stop, and `opacity` is kept in the path table, so soluna-vg multiplies it
---into the alpha.
---
---@class soluna.SVGOpts
---@field units? string 长度单位，默认 "px" / length unit, default "px"
---@field dpi? number 默认 96 / default 96
---@field scale? number 坐标缩放，默认 1 / coordinate scale, default 1

---解析 SVG 文本
---Parses SVG text.
---@param xml string SVG 源码 / SVG source
---@param opts? soluna.SVGOpts
---@return soluna.VGPath[] paths
---@return number width
---@return number height
function parse(xml, opts)
end

return {}
