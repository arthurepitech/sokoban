/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Test tool: sokoban_solver MAP prints the solution with the fewest moves
*/

#include <stdio.h>
#include <stdlib.h>
#include "loader.h"
#include "solver.h"

static const size_t MAX_STATES = 20000000;

static int report(const char *path, solve_status_t status,
    const solution_t *solution)
{
    if (status == SOLVE_FOUND) {
        printf("%s\t%zu moves\t%zu pushes\t%zu positions\t%s\n", path,
            solution->length, solution->pushes, solution->states,
            solution->moves);
        return 0;
    }
    fprintf(stderr, "%s: %s after %zu positions\n", path,
        status == SOLVE_IMPOSSIBLE ? "no solution"
        : status == SOLVE_LIMIT ? "too many positions" : "out of memory",
        solution->states);
    return status == SOLVE_IMPOSSIBLE ? 1 : 2;
}

int main(int argc, char **argv)
{
    char *text;
    size_t length;
    map_t map;
    map_report_t parsed;
    solution_t solution;
    int status;

    if (argc != 2 || load_file(argv[1], &text, &length) != LOAD_OK) {
        fprintf(stderr, "usage: sokoban_solver MAP (a readable map file)\n");
        return 84;
    }
    map_parse(&map, text, length, &parsed);
    free(text);
    if (parsed.status != MAP_OK) {
        fprintf(stderr, "%s: not a valid map\n", argv[1]);
        return 84;
    }
    status = report(argv[1], solve(&map, MAX_STATES, &solution), &solution);
    solution_free(&solution);
    map_free(&map);
    return status;
}
