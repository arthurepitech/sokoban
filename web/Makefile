##
## Web demo: compiles the game to WebAssembly (Emscripten in Docker, no local
## install), gathers the levels, builds the site.
##

EMSDK_IMAGE	=	emscripten/emsdk:7.0.1@sha256:73aece2e0ab748487945ad117b79fc4d277e9f656e54fc800a9b1a0a6562715b

# The C of the bonus binary that the page needs: the map reader, the rules,
# the drawing, the keys, undo and the analysis. Not loader.c, last_turn.c,
# program.c, terminal.c or the mains, which read the file and drive the
# terminal: here the page does that.
SOURCES		=	src/errors.c src/game.c src/game_move.c src/game_push.c \
				src/game_square.c src/map.c src/map_describe.c src/map_normalise.c \
				src/play.c \
				src/screen.c src/screen_message.c src/text.c \
				src/text_buffer.c bonus/undo.c \
				bonus/analysis.c bonus/analysis_check.c bonus/corral.c \
				bonus/dead.c bonus/freeze.c bonus/heap.c bonus/loss_describe.c \
				bonus/matching.c bonus/positions.c bonus/region.c \
				bonus/search.c bonus/settled.c bonus/settled_lookup.c \
				bonus/storable.c bonus/walk.c \
				web/platform/curses.c web/platform/api.c

comma		:=	,
empty		:=
space		:=	$(empty) $(empty)
FUNCTIONS	=	malloc free sokoban_check sokoban_load sokoban_message \
				sokoban_error sokoban_error_line sokoban_error_column \
				sokoban_unload sokoban_resize sokoban_key sokoban_undo \
				sokoban_status sokoban_loss sokoban_reason sokoban_nodes \
				sokoban_exit_status sokoban_moves \
				sokoban_pushes sokoban_boxes sokoban_stored sokoban_width \
				sokoban_height sokoban_fits sokoban_can_undo sokoban_ground \
				sokoban_mark \
				sokoban_screen sokoban_lines sokoban_cols
EXPORTS		=	$(subst $(space),$(comma),$(strip $(addprefix _,$(FUNCTIONS))))

# web/platform comes first, so that <curses.h> is the page's curses.
WASM_FLAGS	=	-O2 -std=c11 -D_DEFAULT_SOURCE -Iweb/platform -Iinclude -Ibonus \
				--no-entry -sMODULARIZE=1 -sEXPORT_ES6=1 \
				-sENVIRONMENT=web,node -sEXPORT_NAME=createSokoban \
				-sFILESYSTEM=0 -sALLOW_MEMORY_GROWTH=1 -sDYNAMIC_EXECUTION=0 \
				-sEXPORTED_FUNCTIONS=$(EXPORTS) \
				-sEXPORTED_RUNTIME_METHODS=HEAPU8,HEAPU32,UTF8ToString \
				-sINCOMING_MODULE_JS_API=wasmBinary

# The check of every position of every level (tests/solver/states.c), run
# in WebAssembly by Node: the same verdicts as the native build, and no
# check may take more than 20 ms there.
STATES_FLAGS	=	-O2 -std=gnu11 -D_DEFAULT_SOURCE -Iinclude -Ibonus -Itests/solver \
				-sENVIRONMENT=node -sNODERAWFS=1 -sALLOW_MEMORY_GROWTH=1 \
				-sMAXIMUM_MEMORY=4GB -sEXIT_RUNTIME=1
STATES_SOURCES	=	src/game.c src/game_move.c src/game_push.c src/game_square.c \
				src/loader.c src/loader_describe.c src/map.c src/map_describe.c \
				src/map_normalise.c src/text.c src/text_buffer.c \
				$(filter-out bonus/undo.c,$(filter bonus/%,$(SOURCES))) \
				tests/solver/graph.c tests/solver/states.c

all: build

wasm:
	mkdir -p src/wasm
	docker run --rm --user "$$(id -u):$$(id -g)" -v "$(CURDIR)/..":/src -w /src \
		$(EMSDK_IMAGE) emcc $(WASM_FLAGS) $(SOURCES) -o web/src/wasm/sokoban.mjs

levels:
	node scripts/build-levels.mjs

# Node runs in the Emscripten image too: the same engine in CI and here.
states:
	docker run --rm --user "$$(id -u):$$(id -g)" -v "$(CURDIR)/..":/src -w /src \
		$(EMSDK_IMAGE) sh -c 'mkdir -p build/states \
		&& emcc $(STATES_FLAGS) $(STATES_SOURCES) -o build/states/level_states.js \
		&& node build/states/level_states.js --limit-ms 20 bonus/levels/*.txt \
		> build/states/states.tsv'
	diff -u ../bonus/levels/states.tsv ../build/states/states.tsv

node_modules: package.json
	npm install
	touch node_modules

build: wasm levels node_modules
	npm run build

test: wasm levels node_modules
	npm run typecheck
	npm test
	npx playwright install --with-deps chromium webkit
	npm run build
	npm run test:e2e

.PHONY: all wasm levels states build test
