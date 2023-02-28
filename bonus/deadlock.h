/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Bonus: proves, after each move, that a level can no longer be solved,
** and says why. Every verdict is proven: a position that can still be solved
** is never declared lost.
*/

#ifndef DEADLOCK_H_
    #define DEADLOCK_H_

    #include <stdbool.h>
    #include <stddef.h>
    #include "game.h"

typedef enum verdict_e {
    VERDICT_OPEN,
    VERDICT_SOLVABLE,
    VERDICT_LOST
} verdict_t;

/* Why a position is lost, from the subject's rule to the exhaustive search. */
typedef enum loss_e {
    LOSS_NONE,
    LOSS_STUCK,
    LOSS_CORNER,
    LOSS_WALL,
    LOSS_DEAD_SQUARE,
    LOSS_FROZEN,
    LOSS_DIAGONAL,
    LOSS_MATCHING,
    LOSS_CORRAL,
    LOSS_SEARCH
} loss_t;

/* What a loss marks on the board: the boxes it is about, and squares that explain it. */
    #define MARK_BOX 1
    #define MARK_SQUARE 2

/*
** The positions one check may expand: the bound on its time, the same in the
** terminal and in the page. Clocks are not authorized by the subject, and a
** count gives the same verdict on every machine.
*/
    #define ANALYSIS_BUDGET ((size_t)1000)

/* The most words a set of positions holds: a bound on the memory of the search. */
    #define SEARCH_WORDS ((size_t)1 << 20)
    #define SOLVABLE_WORDS ((size_t)1 << 16)

/*
** Positions of a shipped level that one check cannot settle within its
** budget, settled ahead of time (bonus/settled.c, written by make settle):
** COUNT keys of BOXES + 1 words in increasing order, and whether each is lost.
*/
typedef struct settled_s {
    unsigned long long fingerprint;
    size_t boxes;
    size_t count;
    const unsigned int *keys;
    const unsigned char *lost;
} settled_t;

/* A set of positions: boxes (sorted squares) then the player's region (its first square). */
typedef struct position_set_s {
    size_t words;
    size_t count;
    size_t capacity;
    size_t used;
    unsigned int *pool;
    unsigned int *parent;
    unsigned int *slot;
    unsigned int *table;
    size_t table_size;
} position_set_t;

/*
** What one check needs, allocated once per map. stamp and generation mark the
** squares of the last walk of the player without clearing them; found holds
** the positions of the current search, solvable those already proven.
*/
typedef struct analysis_s {
    const map_t *map;
    const settled_t *settled;
    size_t squares;
    size_t budget;
    size_t boxes;
    bool *live;
    unsigned int *distance;
    unsigned int *step;
    unsigned long long *reach;
    unsigned int *owner;
    bool masks;
    unsigned int *order;
    unsigned int *low;
    unsigned int *cut;
    unsigned int *walk;
    unsigned char *walk_side;
    unsigned int order_base;
    unsigned int order_last;
    unsigned int first;
    unsigned int second;
    unsigned char *marks;
    bool *occupied;
    bool *frozen_mark;
    unsigned int *stamp;
    unsigned int generation;
    unsigned int *queue;
    unsigned int *corral;
    unsigned int *key;
    unsigned int *child;
    unsigned int *list;
    unsigned int *moves;
    unsigned long long *heap;
    size_t heap_size;
    bool *in_corral;
    unsigned int *storage_of;
    unsigned int *storage_box;
    bool *storage_seen;
    position_set_t found;
    position_set_t solvable;
    size_t freeze_steps;
    size_t nodes;
    loss_t loss;
    size_t involved;
    size_t reachable;
    unsigned int *last;
    bool last_known;
    verdict_t last_verdict;
} analysis_t;

bool analysis_init(analysis_t *analysis, const map_t *map, size_t budget);
void analysis_free(analysis_t *analysis);
verdict_t analysis_check(analysis_t *analysis, game_t *game);
void loss_describe(const analysis_t *analysis, text_buffer_t *out);

#endif /* !DEADLOCK_H_ */
