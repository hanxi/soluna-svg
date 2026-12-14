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

SRC = src/svgparse.c src/lsvg.c src/svg_extlua.c $(SOLUNA_DIR)/extlua/extlua.c

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRC)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -fPIC $(SHARED) $(INCLUDES) -o $@ $(SRC) -lm

clean:
	rm -rf build
