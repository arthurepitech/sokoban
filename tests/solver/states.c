/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Test tool: level_states [--limit-ms N] MAP... walks every position each
** level can reach, works out exactly which can still be solved, and checks
** the verdict of the bonus analysis on each: a solvable position is never
** lost, an unsolvable one is lost, within the budget of one move. The
** verdict depends on the position only, not on the way there, so this
** covers every push that loses a level. One line per level on the standard
** output (compared with bonus/levels/states.tsv), the time of the slowest
** check on the error output.
** level_states --settle MAP... writes bonus/settled.c instead: the
** positions one check leaves open, with their exact verdict.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "deadlock_parts.h"
#include "graph.h"
#include "loader.h"

static const size_t MAX_STATES = 8000000;

/* The slowest checks are timed again: the best of these runs counts. */
static const size_t TIMED_AGAIN = 32;
static const int RUNS = 5;

typedef struct level_s {
    map_t map;
    state_graph_t graph;
    game_t game;
    analysis_t analysis;
} level_t;

typedef struct tally_s {
    size_t unsolvable;
    size_t kinds[LOSS_SEARCH + 1];
    size_t ahead;
    size_t max_nodes;
    size_t wrong;
    double *times;
} tally_t;

static double now_ms(void)
{
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec * 1e3 + (double)t.tv_nsec / 1e6;
}

static bool open_level(level_t *level, const char *path)
{
    char *text;
    size_t length;
    map_report_t report;

    if (load_file(path, &text, &length) != LOAD_OK)
        return false;
    map_parse(&level->map, text, length, &report);
    free(text);
    return report.status == MAP_OK
        && graph_build(&level->graph, &level->map, MAX_STATES)
        && game_init(&level->game, &level->map)
        && analysis_init(&level->analysis, &level->map, ANALYSIS_BUDGET);
}

static void close_level(level_t *level)
{
    analysis_free(&level->analysis);
    game_free(&level->game);
    graph_free(&level->graph);
    map_free(&level->map);
}

static void place(level_t *level, size_t state)
{
    const unsigned int *key = graph_key(&level->graph, state);
    game_t *game = &level->game;

    for (size_t s = 0; s < level->map.width * level->map.height; s++)
        game->boxes[s] = false;
    game->boxes_on_storage = 0;
    for (size_t i = 0; i < level->graph.count; i++) {
        game->boxes[key[i]] = true;
        game->boxes_on_storage += level->map.tiles[key[i]] == TILE_STORAGE;
    }
    game->player = key[level->graph.count];
}

/* One check as after a move, nothing proven before: the worst case of a move. */
static verdict_t cold_check(level_t *level, size_t state, double *ms)
{
    analysis_t *a = &level->analysis;
    double start;
    verdict_t verdict;

    place(level, state);
    positions_reset(&a->solvable, a->boxes);
    a->last_known = false;
    start = now_ms();
    verdict = analysis_check(a, &level->game);
    *ms = now_ms() - start;
    return verdict;
}

static void judge_state(tally_t *t, level_t *level, size_t state)
{
    verdict_t verdict = cold_check(level, state, &t->times[state]);
    const analysis_t *a = &level->analysis;

    t->max_nodes = a->nodes > t->max_nodes ? a->nodes : t->max_nodes;
    if (level->graph.solvable[state]) {
        t->wrong += verdict == VERDICT_LOST;
        return;
    }
    t->unsolvable++;
    if (verdict != VERDICT_LOST)
        t->wrong++;
    else if (a->loss == LOSS_SEARCH && a->nodes == 0)
        t->ahead++;
    else
        t->kinds[a->loss]++;
}

/* The TIMED_AGAIN slowest positions first in ORDER, by their first time. */
static void slowest_first(const tally_t *t, size_t *order, size_t states)
{
    for (size_t s = 0; s < states; s++)
        order[s] = s;
    for (size_t i = 0; i < TIMED_AGAIN && i < states; i++)
        for (size_t j = i + 1; j < states; j++)
            if (t->times[order[j]] > t->times[order[i]]) {
                size_t swap = order[i];
                order[i] = order[j];
                order[j] = swap;
            }
}

/* The slowest check, each of the slowest timed again and kept at its best run. */
static double slowest(tally_t *t, level_t *level)
{
    size_t states = level->graph.states;
    size_t *order = malloc(states * sizeof(size_t));
    double worst = 0;
    double best;
    double ms;

    slowest_first(t, order, states);
    for (size_t i = 0; i < TIMED_AGAIN && i < states; i++) {
        best = t->times[order[i]];
        for (int run = 1; run < RUNS; run++) {
            cold_check(level, order[i], &ms);
            best = ms < best ? ms : best;
        }
        worst = best > worst ? best : worst;
    }
    free(order);
    return worst;
}

static void print_line(const char *path, const level_t *level,
    const tally_t *t)
{
    const char *name = strrchr(path, '/');

    printf("%s\t%zu\t%zu\t%zu", name == NULL ? path : name + 1,
        level->graph.states, t->unsolvable, level->graph.fatal);
    for (int kind = LOSS_STUCK; kind <= LOSS_SEARCH; kind++)
        printf("\t%zu", t->kinds[kind]);
    printf("\t%zu\t%zu\n", t->ahead, t->max_nodes);
}

static int check_level(const char *path, double *worst)
{
    level_t level;
    tally_t t = { 0 };

    if (!open_level(&level, path))
        return 84;
    t.times = malloc(level.graph.states * sizeof(double));
    for (size_t s = 0; s < level.graph.states; s++)
        judge_state(&t, &level, s);
    *worst = slowest(&t, &level);
    print_line(path, &level, &t);
    if (t.wrong > 0)
        fprintf(stderr, "%s: %zu positions misjudged: run make settle?\n",
            path, t.wrong);
    if (t.max_nodes > ANALYSIS_BUDGET)
        fprintf(stderr, "%s: a check expanded %zu positions, over the budget"
            " of %zu\n", path, t.max_nodes, ANALYSIS_BUDGET);
    free(t.times);
    close_level(&level);
    return t.wrong > 0 || t.max_nodes > ANALYSIS_BUDGET;
}

static const unsigned int *sorted_keys;
static size_t sorted_words;

static int by_key(const void *left, const void *right)
{
    return key_compare(sorted_keys + *(const size_t *)left * sorted_words,
        sorted_keys + *(const size_t *)right * sorted_words, sorted_words);
}

/* The positions the analysis leaves open without the table, in key order. */
static size_t open_states(level_t *level, size_t *found)
{
    size_t count = 0;
    double ms;

    level->analysis.settled = NULL;
    for (size_t s = 0; s < level->graph.states; s++)
        if (cold_check(level, s, &ms) == VERDICT_OPEN)
            found[count++] = s;
    sorted_keys = level->graph.keys;
    sorted_words = level->graph.count + 1;
    qsort(found, count, sizeof(size_t), by_key);
    return count;
}

static void print_table(const char *name, const level_t *level,
    const size_t *found, size_t count)
{
    size_t words = level->graph.count + 1;

    printf("\nstatic const unsigned int KEYS_%s[] = {\n", name);
    for (size_t i = 0; i < count; i++) {
        printf("   ");
        for (size_t w = 0; w < words; w++)
            printf(" %u,", graph_key(&level->graph, found[i])[w]);
        printf("\n");
    }
    printf("};\n\nstatic const unsigned char LOST_%s[] = {\n", name);
    for (size_t i = 0; i < count; i++)
        printf("%s%d,%s", i % 16 == 0 ? "   " : "",
            !level->graph.solvable[found[i]],
            i % 16 == 15 || i + 1 == count ? "\n" : "");
    printf("};\n");
}

static int settle(int count, char **paths)
{
    level_t level;
    size_t *found;
    size_t open;
    char entries[4096] = "";
    char name[16];
    int levels = 0;

    printf("/*\n** EPITECH PROJECT, 2023\n** my_sokoban\n** File description:\n"
        "** Bonus: the positions of the shipped levels that one check "
        "cannot\n** settle within its budget, settled ahead of time by an "
        "exhaustive search.\n** Written by make settle (tests/solver/states.c)"
        ", checked by make states.\n*/\n\n#include \"deadlock_parts.h\"\n");
    for (int i = 0; i < count; i++) {
        if (!open_level(&level, paths[i]))
            return 84;
        found = malloc((level.graph.states + 1) * sizeof(size_t));
        open = open_states(&level, found);
        if (open > 0) {
            sscanf(strrchr(paths[i], '/') == NULL ? paths[i]
                : strrchr(paths[i], '/') + 1, "%15[^.]", name);
            print_table(name, &level, found, open);
            snprintf(entries + strlen(entries), sizeof(entries) - strlen(entries),
                "    { 0x%016llxULL, %zu, %zu, KEYS_%s, LOST_%s },\n",
                map_fingerprint(&level.map), level.graph.count, open, name, name);
            levels++;
        }
        free(found);
        close_level(&level);
    }
    if (levels == 0)
        printf("\nconst settled_t SETTLED[] = { { 0, 0, 0, NULL, NULL } };\n\n"
            "const size_t SETTLED_LEVELS = 0;\n");
    else
        printf("\nconst settled_t SETTLED[] = {\n%s};\n\nconst size_t "
            "SETTLED_LEVELS = sizeof(SETTLED) / sizeof(SETTLED[0]);\n", entries);
    return 0;
}

static void print_header(void)
{
    printf("# Written by make states (tests/solver/states.c): per level, the"
        " positions\n# reachable by pushes, those that cannot be solved, the"
        " pushes that lose a\n# solvable level, how many unsolvable positions"
        " each reason proves (ahead:\n# settled ahead of time, in"
        " bonus/settled.c), and the most positions one\n# check expanded.\n"
        "# file\tstates\tunsolvable\tfatal\tstuck\tcorner\twall\tdead-square"
        "\tfrozen\tdiagonal\tmatching\tcorral\tsearch\tahead\tmax-nodes\n");
}

int main(int argc, char **argv)
{
    double limit = 0;
    double worst;
    double slowest_of_all = 0;
    int first = 1;
    int status = 0;

    if (argc > 1 && strcmp(argv[1], "--settle") == 0)
        return settle(argc - 2, argv + 2);
    if (argc > 2 && strcmp(argv[1], "--limit-ms") == 0) {
        limit = atof(argv[2]);
        first = 3;
    }
    print_header();
    for (int i = first; i < argc; i++) {
        status |= check_level(argv[i], &worst);
        fprintf(stderr, "%s: slowest check %.2f ms\n", argv[i], worst);
        slowest_of_all = worst > slowest_of_all ? worst : slowest_of_all;
    }
    if (limit > 0 && slowest_of_all > limit) {
        fprintf(stderr, "slowest check %.2f ms, over %.0f ms\n",
            slowest_of_all, limit);
        status |= 1;
    }
    return status;
}
