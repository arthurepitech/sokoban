/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Bonus: the parts of the deadlock analysis, shared between its files
*/

#ifndef DEADLOCK_PARTS_H_
    #define DEADLOCK_PARTS_H_

    #include "deadlock.h"

    #define NO_POSITION ((unsigned int)-1)

typedef enum search_result_e {
    SEARCH_SOLVED,
    SEARCH_EXHAUSTED,
    SEARCH_OUT_OF_BUDGET
} search_result_t;

bool positions_init(position_set_t *set, size_t words);
void positions_free(position_set_t *set);
void positions_reset(position_set_t *set, size_t count);
unsigned int positions_find(position_set_t *set, const unsigned int *key,
    bool add);
const unsigned int *positions_at(const position_set_t *set, unsigned int id);
int key_compare(const unsigned int *left, const unsigned int *right,
    size_t words);

bool is_open(const map_t *map, size_t square);
void find_steps(analysis_t *analysis);

/*
** The open square next to SQUARE towards DIRECTION, in the order of
** direction_t (up, down, left, right; d ^ 1 is the opposite): false when a
** wall, the outside or the edge of the map is there. Inline: the searches
** call it more than anything else.
*/
static inline bool neighbour(const analysis_t *analysis, size_t square,
    int direction, size_t *next)
{
    unsigned int found = analysis->step[square * 4 + (size_t)direction];

    *next = found;
    return found != NO_POSITION;
}
unsigned int player_region(analysis_t *analysis, size_t player);
void load_boxes(analysis_t *analysis, const unsigned int *key, size_t count,
    bool on);
bool reached(const analysis_t *analysis, size_t square);
unsigned int next_generation(analysis_t *analysis);
void region_walk(analysis_t *analysis, size_t root);
bool region_has(const analysis_t *analysis, size_t square);
unsigned int region_after_push(analysis_t *analysis, size_t from, size_t to);

void find_live(analysis_t *analysis);
size_t push_closure(analysis_t *analysis, size_t square);
bool dead_box(analysis_t *analysis, const game_t *game);

bool frozen_off_storage(analysis_t *analysis, size_t square);
bool frozen_box(analysis_t *analysis, const game_t *game);
bool frozen_in_place(analysis_t *analysis, size_t square);

bool unmatched_boxes(analysis_t *analysis, const game_t *game);
void find_reach(analysis_t *analysis);

extern const settled_t SETTLED[];
extern const size_t SETTLED_LEVELS;
unsigned long long map_fingerprint(const map_t *map);
const settled_t *settled_for(const map_t *map);
int settled_verdict(const settled_t *settled, const unsigned int *key);
bool storable(analysis_t *analysis, const unsigned int *key, size_t count);
bool corral_deadlock(analysis_t *analysis, const game_t *game,
    size_t budget);

void heap_push(analysis_t *analysis, unsigned int score, unsigned int id);
unsigned int heap_pop(analysis_t *analysis);

search_result_t search_run(analysis_t *analysis, const unsigned int *start,
    size_t count, size_t budget);
void remember_solution(analysis_t *analysis, unsigned int goal);

#endif /* !DEADLOCK_PARTS_H_ */
