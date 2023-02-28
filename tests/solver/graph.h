/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Test code: every position a level can reach, and which of them can still
** be solved, worked out exactly (no pruning, no budget)
*/

#ifndef GRAPH_H_
    #define GRAPH_H_

    #include <stdbool.h>
    #include <stddef.h>
    #include "map.h"

/*
** A position: the boxes (sorted squares), then the first square of the
** player's region. parent is the position it was first reached from, by one
** push (or -1 for the start). fatal counts the pushes that lead from a
** solvable position to one that is not: the moves that lose the level.
*/
typedef struct state_graph_s {
    size_t count;
    size_t states;
    unsigned int *keys;
    bool *solvable;
    long *parent;
    size_t edges;
    size_t fatal;
} state_graph_t;

bool graph_build(state_graph_t *graph, const map_t *map, size_t max_states);
void graph_free(state_graph_t *graph);
const unsigned int *graph_key(const state_graph_t *graph, size_t state);

#endif /* !GRAPH_H_ */
