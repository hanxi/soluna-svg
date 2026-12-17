#include <lua.h>
#include <lauxlib.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

#include "nanosvg.h"

// ext.svg.parse(xml, opts) -> paths, width, height
//
// paths is an array of soluna-vg path tables:
//   { verbs, fill, stroke, width, dash, dash_offset, rule, cap, join, miter, opacity }
// With opts.gradients, use a white mask and keep the paint beside it.
// Otherwise use the first stop. VG applies shape opacity in both modes.

static uint32_t
argb(uint32_t c) {
	// NanoSVG ABGR -> Soluna ARGB.
	return (c & 0xff00ff00) | ((c & 0xff) << 16) | ((c >> 16) & 0xff);
}

static uint32_t
paint_color(const NSVGpaint *paint, int gradients) {
	uint32_t c;
	switch (paint->type) {
	case NSVG_PAINT_COLOR:
		c = paint->color;
		break;
	case NSVG_PAINT_LINEAR_GRADIENT:
	case NSVG_PAINT_RADIAL_GRADIENT:
		if (paint->gradient == NULL || paint->gradient->nstops <= 0)
			return 0;
		if (gradients) {
			for (int i = 0; i < paint->gradient->nstops; i++)
				if (paint->gradient->stops[i].color >> 24)
					return 0xffffffff;
			return 0;
		}
		c = paint->gradient->stops[0].color;
		break;
	default:
		return 0;
	}
	// VG treats a missing alpha byte as opaque RGB. Omit invisible paints.
	return c >> 24 ? argb(c) : 0;
}

static void
push_gradient(lua_State *L, const NSVGpaint *paint, float scale, const char *key) {
	if (paint->type == NSVG_PAINT_COLOR)
		return;
	const NSVGgradient *g = paint->gradient;
	lua_createtable(L, 0, 4);
	lua_pushstring(L, paint->type == NSVG_PAINT_LINEAR_GRADIENT ? "linear" : "radial");
	lua_setfield(L, -2, "type");
	lua_pushstring(L, g->spread == NSVG_SPREAD_REFLECT ? "reflect" :
		g->spread == NSVG_SPREAD_REPEAT ? "repeat" : "pad");
	lua_setfield(L, -2, "spread");
	// NanoSVG already inverted this matrix. Input coordinates include opts.scale.
	lua_createtable(L, 6, 0);
	for (int i = 0; i < 6; ++i) {
		lua_pushnumber(L, i < 4 && scale != 0 ? g->xform[i] / scale : g->xform[i]);
		lua_rawseti(L, -2, i + 1);
	}
	lua_setfield(L, -2, "xform");
	lua_createtable(L, g->nstops, 0);
	for (int i = 0; i < g->nstops; ++i) {
		lua_createtable(L, 2, 0);
		lua_pushnumber(L, g->stops[i].offset);
		lua_rawseti(L, -2, 1);
		lua_pushinteger(L, argb(g->stops[i].color));
		lua_rawseti(L, -2, 2);
		lua_rawseti(L, -2, i + 1);
	}
	lua_setfield(L, -2, "stops");
	lua_setfield(L, -2, key);
}

static const char *
fill_rule(int rule) {
	return rule == NSVG_FILLRULE_EVENODD ? "evenodd" : "nonzero";
}

static const char *
line_cap(int cap) {
	switch (cap) {
	case NSVG_CAP_ROUND: return "round";
	case NSVG_CAP_SQUARE: return "square";
	default: return "butt";
	}
}

static const char *
line_join(int join) {
	switch (join) {
	case NSVG_JOIN_ROUND: return "round";
	case NSVG_JOIN_BEVEL: return "bevel";
	default: return "miter";
	}
}

static void
push_verb(lua_State *L, int table, const char *op, const float *pts, int n, float scale) {
	lua_createtable(L, n + 1, 0);
	lua_pushstring(L, op);
	lua_rawseti(L, -2, 1);
	int i;
	for (i = 0; i < n; i++) {
		lua_pushnumber(L, (lua_Number)(pts[i] * scale));
		lua_rawseti(L, -2, i + 2);
	}
	lua_rawseti(L, table, (int)luaL_len(L, table) + 1);
}

static void
push_close(lua_State *L, int table) {
	lua_createtable(L, 1, 0);
	lua_pushliteral(L, "Z");
	lua_rawseti(L, -2, 1);
	lua_rawseti(L, table, (int)luaL_len(L, table) + 1);
}

static int
push_shape(lua_State *L, const NSVGshape *shape, float scale, int gradients) {
	if (shape->paths == NULL)
		return 0;
	if (!(shape->flags & NSVG_FLAGS_VISIBLE) || shape->opacity <= 0)
		return 0;
	uint32_t fill = paint_color(&shape->fill, gradients);
	uint32_t stroke = shape->strokeWidth > 0 ? paint_color(&shape->stroke, gradients) : 0;
	// A path without either paint would get VG's default black fill.
	if (!fill && !stroke)
		return 0;
	lua_createtable(L, 0, 8);
	int path = lua_gettop(L);
	lua_createtable(L, 0, 0);
	int verbs = lua_gettop(L);

	const NSVGpath *p;
	for (p = shape->paths; p != NULL; p = p->next) {
		int n = p->npts;
		if (n < 4 || (n - 1) % 3 != 0)
			continue;
		push_verb(L, verbs, "M", p->pts, 2, scale);
		int i;
		for (i = 1; i + 2 < n; i += 3)
			push_verb(L, verbs, "C", &p->pts[i * 2], 6, scale);
		if (p->closed)
			push_close(L, verbs);
	}
	if (luaL_len(L, verbs) == 0) {
		lua_pop(L, 2);
		return 0;
	}

	lua_setfield(L, path, "verbs");
	if (fill) {
		lua_pushinteger(L, (lua_Integer)fill);
		lua_setfield(L, path, "fill");
		if (gradients)
			push_gradient(L, &shape->fill, scale, "fill_gradient");
	}
	if (stroke) {
		lua_pushinteger(L, (lua_Integer)stroke);
		lua_setfield(L, path, "stroke");
		if (gradients)
			push_gradient(L, &shape->stroke, scale, "stroke_gradient");
		lua_pushnumber(L, (lua_Number)(shape->strokeWidth * scale));
		lua_setfield(L, path, "width");
		if (shape->strokeDashCount > 0) {
			lua_createtable(L, shape->strokeDashCount, 0);
			for (int i = 0; i < shape->strokeDashCount; i++) {
				lua_pushnumber(L, shape->strokeDashArray[i] * fabsf(scale));
				lua_rawseti(L, -2, i + 1);
			}
			lua_setfield(L, path, "dash");
			lua_pushnumber(L, shape->strokeDashOffset * fabsf(scale));
			lua_setfield(L, path, "dash_offset");
		}
	}
	lua_pushstring(L, fill_rule(shape->fillRule));
	lua_setfield(L, path, "rule");
	lua_pushstring(L, line_cap(shape->strokeLineCap));
	lua_setfield(L, path, "cap");
	lua_pushstring(L, line_join(shape->strokeLineJoin));
	lua_setfield(L, path, "join");
	lua_pushnumber(L, (lua_Number)(shape->miterLimit > 0.0f ? shape->miterLimit : 4.0f));
	lua_setfield(L, path, "miter");
	lua_pushnumber(L, (lua_Number)shape->opacity);
	lua_setfield(L, path, "opacity");
	return 1;
}

static int
lparse(lua_State *L) {
	size_t len;
	const char *xml = luaL_checklstring(L, 1, &len);
	const char *units = "px";
	float dpi = 96.0f;
	float scale = 1.0f;
	int gradients = 0;
	if (lua_type(L, 2) == LUA_TTABLE) {
		lua_getfield(L, 2, "gradients");
		gradients = lua_toboolean(L, -1);
		lua_pop(L, 1);
		if (lua_getfield(L, 2, "units") == LUA_TSTRING) {
			units = lua_tostring(L, -1);
			lua_pop(L, 1);
		} else {
			lua_pop(L, 1);
		}
		if (lua_getfield(L, 2, "dpi") == LUA_TNUMBER) {
			dpi = (float)lua_tonumber(L, -1);
			lua_pop(L, 1);
		} else {
			lua_pop(L, 1);
		}
		if (lua_getfield(L, 2, "scale") == LUA_TNUMBER) {
			scale = (float)lua_tonumber(L, -1);
			lua_pop(L, 1);
		} else {
			lua_pop(L, 1);
		}
	}
	// NanoSVG tokenizes in place. Lua strings must remain immutable.
	char *input = lua_newuserdatauv(L, len + 1, 0);
	memcpy(input, xml, len + 1);
	NSVGimage *img = nsvgParse(input, units, dpi);
	lua_pop(L, 1);
	if (img == NULL)
		return luaL_error(L, "Failed to parse SVG");
	lua_newtable(L);
	int n = 0;
	const NSVGshape *shape;
	for (shape = img->shapes; shape != NULL; shape = shape->next) {
		if (push_shape(L, shape, scale, gradients))
			lua_rawseti(L, -2, ++n);
	}
	float w = img->width;
	float h = img->height;
	nsvgDelete(img);
	lua_pushnumber(L, (lua_Number)(w * scale));
	lua_pushnumber(L, (lua_Number)(h * scale));
	return 3;
}

int
luaopen_svg(lua_State *L) {
	luaL_checkversion(L);
	luaL_Reg l[] = {
		{ "parse", lparse },
		{ NULL, NULL },
	};
	luaL_newlib(L, l);
	return 1;
}
