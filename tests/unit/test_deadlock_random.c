/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Unit tests: on thousands of random small maps, after every move of a
** random walk, the verdict of the analysis against the complete solver of
** tests/solver. A loss is never declared where a solution exists, every
** position without one is declared lost, and no check expands more
** positions than its budget, corrals and search together.
*/

#include "deadlock.h"
#include "helpers.h"
#include "solver.h"

/* Far more than any of these maps needs: the solver always answers. */
static const size_t SOLVER_LIMIT = 4000000;

static solve_status_t truth(const board_t *b)
{
    map_t now = b->map;
    solution_t solution;
    solve_status_t status;

    now.boxes = b->game.boxes;
    now.player = b->game.player;
    status = solve(&now, SOLVER_LIMIT, &solution);
    solution_free(&solution);
    cr_assert_neq(status, SOLVE_LIMIT);
    cr_assert_neq(status, SOLVE_NO_MEMORY);
    return status;
}

static verdict_t judge_now(board_t *b, analysis_t *analysis, const char *text)
{
    verdict_t verdict = analysis_check(analysis, &b->game);

    cr_assert_leq(analysis->nodes, ANALYSIS_BUDGET, "over budget:\n%s", text);
    if (truth(b) == SOLVE_FOUND)
        cr_assert_neq(verdict, VERDICT_LOST, "false loss (%d):\n%s",
            analysis->loss, text);
    else
        cr_assert_eq(verdict, VERDICT_LOST, "missed:\n%s", text);
    return verdict;
}

static void judge_walk(unsigned long long *seed, const char *text,
    size_t *lost)
{
    board_t b;
    analysis_t analysis;
    verdict_t verdict;

    board_open(&b, text);
    cr_assert(analysis_init(&analysis, &b.map, ANALYSIS_BUDGET));
    verdict = judge_now(&b, &analysis, text);
    for (int step = 0; step < 30 && verdict != VERDICT_LOST
        && game_status(&b.game) != GAME_SOLVED; step++)
        if (game_move(&b.game, (direction_t)next_random(seed, 4))
            != MOVE_BLOCKED)
            verdict = judge_now(&b, &analysis, text);
    *lost += verdict == VERDICT_LOST;
    analysis_free(&analysis);
    board_close(&b);
}

Test(deadlock_random, agrees_with_the_complete_solver, .timeout = 900)
{
    unsigned long long seed = 20231201;
    char text[160];
    map_t map;
    map_report_t report;
    size_t lost = 0;

    for (int round = 0; round < 5000; round++) {
        do
            random_map(&seed, text);
        while (map_parse(&map, text, text_length(text), &report) != MAP_OK);
        map_free(&map);
        judge_walk(&seed, text, &lost);
    }
    cr_assert_gt(lost, 500, "too few losses to test anything: %zu", lost);
}
