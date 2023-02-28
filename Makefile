##
## EPITECH PROJECT, 2023
## my_sokoban
## File description:
## Builds my_sokoban (all, re, clean, fclean) and its bonus, runs the tests,
## builds the site
##

NAME		=	my_sokoban
NAME_BONUS	=	my_sokoban_bonus

CC			?=	cc
CFLAGS		?=	-O2
CFLAGS		+=	-std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wformat=2
CPPFLAGS	+=	-D_DEFAULT_SOURCE -Iinclude
LDLIBS		=	-lncurses

# GCC turns some plain loops into memset or memcpy calls (and malloc with a
# clearing loop into calloc), functions the subject does not authorize: this
# keeps the loops as they are written. Kept out of CFLAGS so that a CFLAGS
# given on the command line cannot drop it; the tests build with it too.
SUBJECT		=	-fno-tree-loop-distribute-patterns

# The map, the rules and the text helpers: no curses.
ENGINE		=	src/game.c				\
				src/game_move.c			\
				src/game_push.c			\
				src/game_square.c		\
				src/loader.c			\
				src/loader_describe.c	\
				src/map.c				\
				src/map_describe.c		\
				src/map_normalise.c		\
				src/text.c				\
				src/text_buffer.c

# Shared with the unit tests and the WebAssembly build.
CORE		=	$(ENGINE)				\
				src/errors.c			\
				src/last_turn.c			\
				src/play.c				\
				src/screen.c			\
				src/screen_message.c

# The ncurses front end of the terminal, without its referee.
TERMINAL	=	src/program.c			\
				src/terminal.c

SRC			=	$(CORE) $(TERMINAL) src/main.c
OBJ			=	$(SRC:.c=.o)

# The analysis that ends a game as soon as it can no longer be won.
ANALYSIS	=	bonus/analysis.c		\
				bonus/analysis_check.c	\
				bonus/corral.c			\
				bonus/dead.c			\
				bonus/freeze.c			\
				bonus/heap.c			\
				bonus/loss_describe.c	\
				bonus/matching.c		\
				bonus/positions.c		\
				bonus/region.c			\
				bonus/search.c			\
				bonus/settled.c			\
				bonus/settled_lookup.c	\
				bonus/storable.c		\
				bonus/walk.c

SRC_BONUS	=	$(CORE) $(TERMINAL) $(ANALYSIS) bonus/main.c
OBJ_BONUS	=	$(SRC_BONUS:.c=.o)
DEP			=	$(sort $(SRC:.c=.d) $(SRC_BONUS:.c=.d))

BONUS		=	bonus/undo.c $(ANALYSIS)
WEB_GLUE	=	web/platform/curses.c	\
				web/platform/api.c
SOLVER		=	tests/solver/solver.c
# The unit tests play the terminal themselves (tests/unit/test_program.c).
UNIT_SRC	=	$(CORE) $(BONUS) $(WEB_GLUE) $(SOLVER) src/program.c \
				$(wildcard tests/unit/*.c)
UNIT_TESTS	=	unit_tests
SOLVE		=	sokoban_solver
STATES		=	level_states

# The unit tests draw with the in-memory curses of the page (web/platform),
# so that what the screen shows can be read back; the real ncurses is
# exercised by the functional tests, in a pseudo-terminal.
TEST_CPPFLAGS	=	-D_DEFAULT_SOURCE -Iweb/platform -Iinclude -Ibonus \
					-Itests/solver
# Criterion's assertions leave variadic arguments empty, a GNU extension.
GNU			=	-std=gnu11
# malloc goes through tests/unit/fail_malloc.c, which can make it fail.
WRAP		=	-Wl,--wrap=malloc

SANITIZE	=	-fsanitize=address,undefined -fno-sanitize-recover=all \
				-fno-omit-frame-pointer -g
STRICT		=	-std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wformat=2 -Werror
FUNCTIONAL	=	uv run --project tests/functional --locked pytest \
				tests/functional
VALGRIND	=	valgrind --quiet --error-exitcode=99 --leak-check=full \
				--errors-for-leak-kinds=definite,indirect \
				--show-leak-kinds=definite,indirect

all: $(NAME)

$(NAME): $(OBJ)
	$(CC) $(LDFLAGS) -o $@ $(OBJ) $(LDLIBS)

bonus: $(NAME_BONUS)

$(NAME_BONUS): $(OBJ_BONUS)
	$(CC) $(LDFLAGS) -o $@ $(OBJ_BONUS) $(LDLIBS)

%.o: %.c
	$(CC) $(CFLAGS) $(SUBJECT) $(CPPFLAGS) -MMD -MP -c -o $@ $<

-include $(DEP)

$(UNIT_TESTS): $(UNIT_SRC)
	$(CC) $(CFLAGS) $(GNU) $(SUBJECT) $(TEST_CPPFLAGS) -o $@ $^ $(WRAP) -lcriterion

unit: $(UNIT_TESTS)
	./$(UNIT_TESTS)

functional: $(NAME) $(NAME_BONUS)
	$(FUNCTIONAL)

# The binary and the unit tests under AddressSanitizer and UBSan. A report
# exits with 99, never with 1, the status of a lost game. One worker at a
# time: Criterion's parallel runner keeps 48 bytes of its own to the end.
sanitize: export ASAN_OPTIONS = exitcode=99
sanitize: export UBSAN_OPTIONS = halt_on_error=1:print_stacktrace=1:exitcode=99
sanitize:
	mkdir -p build/sanitize
	$(CC) $(STRICT) -O1 $(SANITIZE) $(SUBJECT) $(CPPFLAGS) \
		-o build/sanitize/$(NAME) $(SRC) $(LDLIBS)
	$(CC) $(STRICT) -O1 $(SANITIZE) $(SUBJECT) $(CPPFLAGS) \
		-o build/sanitize/$(NAME_BONUS) $(SRC_BONUS) $(LDLIBS)
	$(CC) $(STRICT) $(GNU) -O1 $(SANITIZE) $(SUBJECT) $(TEST_CPPFLAGS) \
		-o build/sanitize/$(UNIT_TESTS) $(UNIT_SRC) $(WRAP) -lcriterion
	./build/sanitize/$(UNIT_TESTS) -j1
	SOKOBAN_BINARY=build/sanitize/$(NAME) \
		SOKOBAN_BONUS_BINARY=build/sanitize/$(NAME_BONUS) $(FUNCTIONAL)

# Every functional test and every unit test under valgrind: any error or
# lost block fails. What ncurses keeps for the life of the program is
# still reachable, not lost.
memcheck:
	mkdir -p build/memcheck
	$(CC) $(STRICT) -O0 -g $(SUBJECT) $(CPPFLAGS) \
		-o build/memcheck/$(NAME) $(SRC) $(LDLIBS)
	$(CC) $(STRICT) -O0 -g $(SUBJECT) $(CPPFLAGS) \
		-o build/memcheck/$(NAME_BONUS) $(SRC_BONUS) $(LDLIBS)
	$(CC) $(STRICT) $(GNU) -O0 -g $(SUBJECT) $(TEST_CPPFLAGS) \
		-o build/memcheck/$(UNIT_TESTS) $(UNIT_SRC) $(WRAP) -lcriterion
	$(VALGRIND) --trace-children=yes ./build/memcheck/$(UNIT_TESTS) -j1
	SOKOBAN_BINARY=build/memcheck/$(NAME) \
		SOKOBAN_BONUS_BINARY=build/memcheck/$(NAME_BONUS) \
		SOKOBAN_WRAPPER="$(VALGRIND)" $(FUNCTIONAL)

# gcovr takes a line run more than 2^32 times for a known gcov bug, whose
# counts are near 2^64; the tests of the bonus analysis can run a line that
# often, for real.
REAL_HITS	=	1000000000000

# Line and branch coverage of the unit and functional tests together, both
# built at -O0 so that they count the same lines. Criterion's workers end
# with _exit unless told otherwise, which would lose their counts.
coverage:
	mkdir -p build/coverage
	rm -f build/coverage/*.gcda
	$(CC) $(STRICT) -O0 --coverage $(SUBJECT) $(CPPFLAGS) \
		-o build/coverage/$(NAME) $(SRC) $(LDLIBS)
	$(CC) $(STRICT) -O0 --coverage $(SUBJECT) $(CPPFLAGS) \
		-o build/coverage/$(NAME_BONUS) $(SRC_BONUS) $(LDLIBS)
	$(CC) $(STRICT) $(GNU) -O0 --coverage $(SUBJECT) $(TEST_CPPFLAGS) \
		-o build/coverage/$(UNIT_TESTS) $(UNIT_SRC) $(WRAP) -lcriterion
	CRITERION_NO_EARLY_EXIT=1 ./build/coverage/$(UNIT_TESTS)
	SOKOBAN_BINARY=build/coverage/$(NAME) \
		SOKOBAN_BONUS_BINARY=build/coverage/$(NAME_BONUS) $(FUNCTIONAL)
	$(PYTHON) gcovr --root . --filter src/ --filter bonus/ \
		--gcov-suspicious-hits-threshold $(REAL_HITS) \
		--exclude-unreachable-branches --txt --txt-summary \
		--json-summary build/coverage/summary.json build/coverage

# The Python of the tests and of CI: ruff, then mypy --strict.
PYTHON		=	uv run --project tests/functional --locked
PY_CONFIG	=	tests/functional/pyproject.toml

lint:
	$(PYTHON) ruff check --config $(PY_CONFIG) tests/functional ci
	$(PYTHON) ruff format --check --config $(PY_CONFIG) tests/functional ci
	$(PYTHON) mypy --config-file $(PY_CONFIG) tests/functional ci/check_subject.py \
		ci/check_readme.py ci/figures.py

# What the C suites count, for the figures of the page and the READMEs: after
# make coverage, whose summary it reads. CI hands c-figures.json to the page.
figures: $(UNIT_TESTS)
	python3 ci/figures.py ./$(UNIT_TESTS) build/coverage/summary.json \
		c-figures.json

# Builds my_sokoban with each rule, then checks what it imports against the
# functions the subject authorizes; writes functions.json for the site.
check:
	python3 ci/check_subject.py functions.json

$(SOLVE): $(ENGINE) $(SOLVER) tests/solver/main.c
	$(CC) $(CFLAGS) $(CPPFLAGS) -Itests/solver -o $@ $^

# Proves each level solvable, and prints the fewest moves it takes.
levels: $(SOLVE)
	for level in bonus/levels/*.txt; do ./$(SOLVE) "$$level" || exit 1; done

# The figure tables of the README, checked against what the solver reports
# and bonus/levels/states.tsv: they cannot drift from what the tests measure.
readme: $(SOLVE)
	mkdir -p build
	for level in bonus/levels/*.txt; do ./$(SOLVE) "$$level" || exit 1; done \
		> build/solved.tsv
	python3 ci/check_readme.py build/solved.tsv

$(STATES): $(ENGINE) $(ANALYSIS) tests/solver/graph.c tests/solver/states.c
	$(CC) $(CFLAGS) $(GNU) $(SUBJECT) $(CPPFLAGS) -Ibonus -Itests/solver \
		-o $@ $^

# Every position of every level, judged by the analysis against the exact
# answer: the figures must match bonus/levels/states.tsv, and
# bonus/settled.c what the walk gives.
states: $(STATES)
	./$(STATES) bonus/levels/*.txt | diff -u bonus/levels/states.tsv -
	./$(STATES) --settle bonus/levels/*.txt | diff -u bonus/settled.c -

# Writes bonus/settled.c: the positions of the levels one check leaves open.
settle: $(STATES)
	./$(STATES) --settle bonus/levels/*.txt > bonus/settled.c.new
	mv bonus/settled.c.new bonus/settled.c

tests_run: unit functional lint sanitize memcheck

web:
	$(MAKE) -C web

clean:
	rm -f $(OBJ) $(OBJ_BONUS) $(DEP)
	rm -rf build

fclean: clean
	rm -f $(NAME) $(NAME_BONUS) $(UNIT_TESTS) $(SOLVE) $(STATES) \
		functions.json c-figures.json

re: fclean
	$(MAKE) all

.PHONY: all bonus unit functional sanitize memcheck coverage lint check levels \
	states settle readme figures \
	tests_run web clean fclean re
