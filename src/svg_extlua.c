/* svg_extlua.c
 *
 * soluna extlua entry for soluna-svg.
 *
 * Linked together with <soluna>/extlua/extlua.c (the local Lua API stand-ins),
 * registered as `ext.svg`: `extlua_preload : svg` in a .game, then
 * `require "ext.svg"`.
 */
#include <lua.h>
#include <lauxlib.h>

LUA_API void luaapi_init(lua_State *L);
int luaopen_svg(lua_State *L);

#if defined(_WIN32)
#define EXTLUA_EXPORT __declspec(dllexport)
#else
#define EXTLUA_EXPORT __attribute__((visibility("default")))
#endif

EXTLUA_EXPORT int
extlua_init(lua_State *L) {
	luaapi_init(L);
	luaL_Reg modules[] = {
		{ "ext.svg", luaopen_svg },
		{ NULL, NULL },
	};
	luaL_newlib(L, modules);
	return 1;
}
