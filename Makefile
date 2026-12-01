# Makefile — for compiling
#   make       compile (only recompiles what changed)
#   make run   compile and run
#   make clean delete the compiled files
#   make web   build the HTML5 version for itch.io (needs Emscripten and raylib built for the web)

CC      = clang
CFLAGS  = -Wall -Wextra $(shell pkg-config --cflags raylib)
LDLIBS  = $(shell pkg-config --libs raylib)

SRC = main.c map.c game.c input.c assets.c draw.c effects.c
OBJ = $(SRC:.c=.o)

snake: $(OBJ)
	$(CC) $(OBJ) -o snake $(LDLIBS)

%.o: %.c game.h
	$(CC) $(CFLAGS) -c $< -o $@

run: snake
	./snake

# ---- HTML5 version (itch.io) ----
# RAYLIB_WEB is the raylib/src folder where libraylib.web.a was built
RAYLIB_WEB = $(HOME)/raylib/src

web: $(SRC) game.h
	mkdir -p web
	emcc $(SRC) -o web/index.html -Os -Wall -DPLATFORM_WEB \
		-I$(RAYLIB_WEB) $(RAYLIB_WEB)/libraylib.web.a \
		-sUSE_GLFW=3 -sASYNCIFY -sALLOW_MEMORY_GROWTH=1 \
		--preload-file assets --shell-file $(RAYLIB_WEB)/minshell.html
	cd web && zip -q ../snake-web.zip index.html index.js index.wasm index.data

clean:
	rm -f snake $(OBJ)
	rm -rf web snake-web.zip

.PHONY: run clean web
