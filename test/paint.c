#include <stdio.h>

#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>

int luaopen_svg(lua_State *L);

int
main(void) {
	lua_State *L = luaL_newstate();
	if (L == NULL)
		return 1;
	luaL_openlibs(L);
	luaL_requiref(L, "ext.svg", luaopen_svg, 0);
	int failed = luaL_dofile(L, "test/paint.lua") != LUA_OK;
	if (failed)
		fprintf(stderr, "%s\n", lua_tostring(L, -1));
	lua_close(L);
	return failed;
}
