/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** The rules: moves, pushes, reset, and when the game is over
*/

#ifndef GAME_H_
    #define GAME_H_

    #include <stdbool.h>
    #include <stddef.h>
    #include "map.h"

typedef enum direction_e {
    DIRECTION_UP,
    DIRECTION_DOWN,
    DIRECTION_LEFT,
    DIRECTION_RIGHT
} direction_t;

typedef enum move_e {
    MOVE_BLOCKED,
    MOVE_WALKED,
    MOVE_PUSHED
} move_t;

/*
** SOLVED: every box is on a storage location.
** STUCK: not solved, and no box can be moved any more. A box can be moved
** when the player can walk, without pushing anything, to the square on one
** side of it while the square on the other side is free (no wall, no box).
** Boxes already on storage count like the others. Once no push is possible,
** walking changes nothing: the boxes will never move again.
*/
typedef enum game_status_e {
    GAME_PLAYING,
    GAME_SOLVED,
    GAME_STUCK
} game_status_t;

/* queue and reached are the memory of game_can_push, allocated once. */
typedef struct game_s {
    const map_t *map;
    bool *boxes;
    size_t player;
    size_t boxes_on_storage;
    size_t moves;
    size_t pushes;
    size_t *queue;
    bool *reached;
} game_t;

bool game_init(game_t *game, const map_t *map);
void game_free(game_t *game);
void game_reset(game_t *game);
move_t game_move(game_t *game, direction_t direction);
bool game_can_push(game_t *game);
game_status_t game_status(game_t *game);
int game_exit_status(game_status_t status);
char game_square(const game_t *game, size_t square, bool *on_storage);

bool game_step(const map_t *map, size_t square, direction_t direction,
    size_t *next);
bool game_is_free(const game_t *game, size_t square);

#endif /* !GAME_H_ */
