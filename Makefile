# soluna-svg native build (Linux / macOS / MinGW).
#
#   make SOLUNA_DIR=/path/to/soluna
#
# nanosvg is a single header library (3rd/nanosvg/src/nanosvg.h), no object
# files are compiled from it.

SOLUNA_DIR ?= ../soluna
NANOSVG_DIR ?= 3rd/nanosvg

CC ?= cc
CFLAGS ?= -O2 -Wall
INCLUDES = -I$(SOLUNA_DIR)/extlua -I$(SOLUNA_DIR)/3rd/lua -I$(NANOSVG_DIR)/src

UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
  SHARED = -dynamiclib
  TARGET = build/lib/svg.dylib
else
  SHARED = -shared
  TARGET = build/lib/svg.so
endif

PARSER_SRC = src/svgparse.c src/lsvg.c
SRC = $(PARSER_SRC) src/svg_extlua.c $(SOLUNA_DIR)/extlua/extlua.c
LUA_DIR = $(SOLUNA_DIR)/3rd/lua
LUA_SRC = $(filter-out $(addprefix $(LUA_DIR)/,lua.c onelua.c ltests.c),$(wildcard $(LUA_DIR)/*.c))

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(SRC) $(NANOSVG_DIR)/src/nanosvg.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -fPIC $(SHARED) $(INCLUDES) -o $@ $(SRC) -lm

test: build/paint-test
	./build/paint-test

build/paint-test: test/paint.c $(PARSER_SRC) $(LUA_SRC) $(NANOSVG_DIR)/src/nanosvg.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ test/paint.c $(PARSER_SRC) $(LUA_SRC) -lm

clean:
	rm -rf build
