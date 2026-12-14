#include <lua.h>
#include <lauxlib.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

#include "nanosvg.h"

// ext.svg.parse(xml, opts) -> paths, width, height
//
// paths is an array of soluna-vg path tables:
//   { verbs, fill, stroke, width, rule, cap, join, miter, opacity }
// Gradients are reduced to the first stop. `opacity` stays in the table and
// is applied by soluna-vg, like any other path table.

static int
paint_color(const NSVGpaint *paint, uint32_t *out) {
	switch (paint->type) {
	case NSVG_PAINT_NONE:
		return 0;
	case NSVG_PAINT_COLOR:
		*out = paint->color;
		return 1;
	case NSVG_PAINT_LINEAR_GRADIENT:
	case NSVG_PAINT_RADIAL_GRADIENT:
		if (paint->gradient != NULL && paint->gradient->nstops > 0) {
			*out = paint->gradient->stops[0].color;
			return 1;
		}
		return 0;
	}
	return 0;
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
push_shape(lua_State *L, const NSVGshape *shape, float scale) {
	if (shape->paths == NULL)
		return 0;
	if (!(shape->flags & NSVG_FLAGS_VISIBLE))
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
	uint32_t color;
	if (paint_color(&shape->fill, &color)) {
		lua_pushinteger(L, (lua_Integer)color);
		lua_setfield(L, path, "fill");
	}
	if (paint_color(&shape->stroke, &color)) {
		lua_pushinteger(L, (lua_Integer)color);
		lua_setfield(L, path, "stroke");
	}
	if (shape->strokeWidth > 0.0f) {
		lua_pushnumber(L, (lua_Number)(shape->strokeWidth * scale));
		lua_setfield(L, path, "width");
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
	if (lua_type(L, 2) == LUA_TTABLE) {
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
	// luaL_checklstring always NUL terminates the string, as nanosvg expects
	NSVGimage *img = nsvgParse((char *)xml, units, dpi);
	if (img == NULL)
		return luaL_error(L, "Failed to parse SVG");
	lua_newtable(L);
	int n = 0;
	const NSVGshape *shape;
	for (shape = img->shapes; shape != NULL; shape = shape->next) {
		if (push_shape(L, shape, scale))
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
