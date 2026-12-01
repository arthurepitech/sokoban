/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Test code: finds the solution with the fewest moves, or proves none exists
*/

#ifndef SOLVER_H_
    #define SOLVER_H_

    #include <stddef.h>
    #include "map.h"

typedef enum solve_status_e {
    SOLVE_FOUND,
    SOLVE_IMPOSSIBLE,
    SOLVE_LIMIT,
    SOLVE_NO_MEMORY
} solve_status_t;

/*
** moves uses the usual notation: u d l r for a step, U D L R for a step that
** pushes a box. states counts the positions the search settled.
*/
typedef struct solution_s {
    char *moves;
    size_t length;
    size_t pushes;
    size_t states;
} solution_t;

solve_status_t solve(const map_t *map, size_t max_states,
    solution_t *solution);
void solution_free(solution_t *solution);

#endif /* !SOLVER_H_ */
