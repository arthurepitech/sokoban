/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Test code: Dijkstra over the positions right after each push, so the
** first solution found has the fewest moves. Two prunings, both sound (they
** never remove a position from which the level can still be solved): a box
** on a square from which no push can bring it to storage, and a 2x2 block
** of walls and boxes with a box off storage, where nothing can move again.
*/

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "solver.h"

#define NONE UINT32_MAX

typedef struct board_s {
    const map_t *map;
    size_t squares;
    size_t cells;
    size_t words;
    uint32_t *cell_of;
    bool *dead;
    uint32_t *dist;
    uint32_t *queue;
    uint8_t *came;
} board_t;

typedef struct states_s {
    size_t count;
    size_t capacity;
    size_t limit;
    size_t words;
    uint64_t *boxes;
    uint32_t *player;
    uint32_t *parent;
    uint32_t *box;
    uint8_t *direction;
    uint32_t *cost;
    bool *closed;
    uint32_t *table;
    size_t table_size;
} states_t;

typedef struct heap_s {
    uint64_t *items;
    size_t count;
    size_t capacity;
} heap_t;

static const char WALK[] = "udlr";
static const char PUSH[] = "UDLR";

static direction_t opposite(direction_t direction)
{
    return (direction_t)(direction ^ 1);
}

static bool is_open(const map_t *map, size_t square)
{
    return map->tiles[square] == TILE_FLOOR
        || map->tiles[square] == TILE_STORAGE;
}

static bool has_box(const board_t *board, const uint64_t *boxes, size_t square)
{
    uint32_t cell = board->cell_of[square];

    return cell != NONE && (boxes[cell / 64] >> (cell % 64)) & 1;
}

static void set_box(const board_t *board, uint64_t *boxes, size_t square,
    bool on)
{
    uint32_t cell = board->cell_of[square];

    if (on)
        boxes[cell / 64] |= (uint64_t)1 << (cell % 64);
    else
        boxes[cell / 64] &= ~((uint64_t)1 << (cell % 64));
}

/*
** Squares from which a box can reach a storage location, pushed alone:
** walked back from each storage location, one pull at a time.
*/
static bool pulled_from(const map_t *map, size_t to, direction_t back,
    size_t *box)
{
    size_t player;

    return game_step(map, to, back, box) && is_open(map, *box)
        && game_step(map, *box, back, &player) && is_open(map, player);
}

static void mark_live(board_t *board, bool *live)
{
    const map_t *map = board->map;
    size_t tail = 0;
    size_t box;

    for (size_t s = 0; s < board->squares; s++)
        if (map->tiles[s] == TILE_STORAGE) {
            live[s] = true;
            board->queue[tail++] = (uint32_t)s;
        }
    for (size_t head = 0; head < tail; head++)
        for (int d = 0; d < 4; d++)
            if (pulled_from(map, board->queue[head], opposite((direction_t)d),
                &box) && !live[box]) {
                live[box] = true;
                board->queue[tail++] = (uint32_t)box;
            }
}

static void find_dead(board_t *board)
{
    bool *live = calloc(board->squares, sizeof(bool));

    if (live != NULL)
        mark_live(board, live);
    for (size_t s = 0; s < board->squares; s++)
        board->dead[s] = live != NULL && is_open(board->map, s) && !live[s];
    free(live);
}

static bool board_init(board_t *board, const map_t *map)
{
    board->map = map;
    board->squares = map->width * map->height;
    board->cells = 0;
    board->cell_of = malloc(board->squares * sizeof(uint32_t));
    board->dead = malloc(board->squares * sizeof(bool));
    board->dist = malloc(board->squares * sizeof(uint32_t));
    board->queue = malloc(board->squares * sizeof(uint32_t));
    board->came = malloc(board->squares);
    if (!board->cell_of || !board->dead || !board->dist || !board->queue
        || !board->came)
        return false;
    for (size_t s = 0; s < board->squares; s++)
        board->cell_of[s] = is_open(map, s) ? (uint32_t)board->cells++ : NONE;
    board->words = board->cells / 64 + 1;
    find_dead(board);
    return true;
}

static void board_free(board_t *board)
{
    free(board->cell_of);
    free(board->dead);
    free(board->dist);
    free(board->queue);
    free(board->came);
}

/* Distances from FROM to every square the player reaches without pushing. */
static void walk(const board_t *board, const uint64_t *boxes, size_t from)
{
    size_t head = 0;
    size_t tail = 1;
    size_t next;

    for (size_t s = 0; s < board->squares; s++)
        board->dist[s] = NONE;
    board->dist[from] = 0;
    board->queue[0] = (uint32_t)from;
    while (head < tail) {
        size_t at = board->queue[head++];
        for (int d = 0; d < 4; d++) {
            if (!game_step(board->map, at, (direction_t)d, &next)
                || !is_open(board->map, next) || has_box(board, boxes, next)
                || board->dist[next] != NONE)
                continue;
            board->dist[next] = board->dist[at] + 1;
            board->came[next] = (uint8_t)d;
            board->queue[tail++] = (uint32_t)next;
        }
    }
}

static bool blocked(const board_t *board, const uint64_t *boxes, size_t x,
    size_t y)
{
    const map_t *map = board->map;

    if (x >= map->width || y >= map->height)
        return true;
    return !is_open(map, y * map->width + x)
        || has_box(board, boxes, y * map->width + x);
}

static bool stored(const map_t *map, size_t x, size_t y)
{
    return x < map->width && y < map->height
        && map->tiles[y * map->width + x] == TILE_STORAGE;
}

/* The 2x2 square from (X, Y) holds walls and boxes only, one box off storage. */
static bool frozen_square(const board_t *board, const uint64_t *boxes,
    size_t x, size_t y)
{
    const map_t *map = board->map;
    bool off = false;

    for (size_t i = 0; i < 4; i++) {
        size_t cx = x + i % 2;
        size_t cy = y + i / 2;
        if (!blocked(board, boxes, cx, cy))
            return false;
        off |= cx < map->width && cy < map->height
            && has_box(board, boxes, cy * map->width + cx)
            && !stored(map, cx, cy);
    }
    return off;
}

/* A 2x2 square of walls and boxes around TO, with a box off storage. */
static bool frozen(const board_t *board, const uint64_t *boxes, size_t to)
{
    size_t tx = to % board->map->width;
    size_t ty = to / board->map->width;

    for (size_t y = ty == 0 ? 0 : ty - 1; y <= ty; y++)
        for (size_t x = tx == 0 ? 0 : tx - 1; x <= tx; x++)
            if (frozen_square(board, boxes, x, y))
                return true;
    return false;
}

static bool solved(const board_t *board, const uint64_t *boxes)
{
    for (size_t s = 0; s < board->squares; s++)
        if (has_box(board, boxes, s) && board->map->tiles[s] != TILE_STORAGE)
            return false;
    return true;
}

static uint64_t hash(const uint64_t *boxes, size_t words, uint32_t player)
{
    uint64_t h = 0x9e3779b97f4a7c15ULL ^ player;

    for (size_t i = 0; i < words; i++) {
        h ^= boxes[i] + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        h *= 0xff51afd7ed558ccdULL;
    }
    return h ^ (h >> 33);
}

/* realloc that keeps the old block when it fails, so that it is still freed. */
#define GROW(field, size) do {                \
        void *bigger = realloc((field), (size)); \
        if (bigger == NULL)                    \
            return false;                      \
        (field) = bigger;                      \
    } while (0)

static bool states_grow(states_t *st)
{
    size_t capacity = st->capacity == 0 ? 4096 : st->capacity * 2;

    if (capacity > st->limit)
        capacity = st->limit;
    if (capacity <= st->capacity)
        return false;
    GROW(st->boxes, capacity * st->words * sizeof(uint64_t));
    GROW(st->player, capacity * sizeof(uint32_t));
    GROW(st->parent, capacity * sizeof(uint32_t));
    GROW(st->box, capacity * sizeof(uint32_t));
    GROW(st->direction, capacity);
    GROW(st->cost, capacity * sizeof(uint32_t));
    GROW(st->closed, capacity * sizeof(bool));
    st->capacity = capacity;
    return true;
}

static bool table_rebuild(states_t *st, size_t size)
{
    free(st->table);
    st->table = malloc(size * sizeof(uint32_t));
    if (st->table == NULL)
        return false;
    st->table_size = size;
    for (size_t i = 0; i < size; i++)
        st->table[i] = NONE;
    for (size_t id = 0; id < st->count; id++) {
        size_t slot = hash(st->boxes + id * st->words, st->words,
            st->player[id]) & (size - 1);
        while (st->table[slot] != NONE)
            slot = (slot + 1) & (size - 1);
        st->table[slot] = (uint32_t)id;
    }
    return true;
}

/* The id of the state, added when new; NONE when memory or the limit ran out. */
static uint32_t states_find(states_t *st, const uint64_t *boxes,
    uint32_t player, bool *added)
{
    size_t slot = hash(boxes, st->words, player) & (st->table_size - 1);
    uint32_t id;

    *added = false;
    while ((id = st->table[slot]) != NONE) {
        if (st->player[id] == player && memcmp(st->boxes + id * st->words,
            boxes, st->words * sizeof(uint64_t)) == 0)
            return id;
        slot = (slot + 1) & (st->table_size - 1);
    }
    if (st->count == st->capacity && !states_grow(st))
        return NONE;
    id = (uint32_t)st->count++;
    memcpy(st->boxes + id * st->words, boxes, st->words * sizeof(uint64_t));
    st->player[id] = player;
    st->closed[id] = false;
    st->table[slot] = id;
    *added = true;
    if (st->count * 2 > st->table_size
        && !table_rebuild(st, st->table_size * 2))
        return NONE;
    return id;
}

static bool heap_push(heap_t *heap, uint32_t cost, uint32_t id)
{
    size_t i = heap->count;
    uint64_t item = (uint64_t)cost << 32 | id;

    if (heap->count == heap->capacity) {
        GROW(heap->items, (heap->capacity == 0 ? 4096 : heap->capacity * 2)
            * sizeof(uint64_t));
        heap->capacity = heap->capacity == 0 ? 4096 : heap->capacity * 2;
    }
    heap->count++;
    for (; i > 0 && heap->items[(i - 1) / 2] > item; i = (i - 1) / 2)
        heap->items[i] = heap->items[(i - 1) / 2];
    heap->items[i] = item;
    return true;
}

static uint64_t heap_pop(heap_t *heap)
{
    uint64_t top = heap->items[0];
    uint64_t last = heap->items[--heap->count];
    size_t i = 0;
    size_t child;

    while ((child = 2 * i + 1) < heap->count) {
        if (child + 1 < heap->count
            && heap->items[child + 1] < heap->items[child])
            child++;
        if (heap->items[child] >= last)
            break;
        heap->items[i] = heap->items[child];
        i = child;
    }
    heap->items[i] = last;
    return top;
}

typedef struct search_s {
    board_t board;
    states_t states;
    heap_t heap;
    uint64_t *next;
} search_t;

/* Records a cheaper way to reach a position after a push. */
static solve_status_t offer(search_t *s, uint32_t from, size_t box,
    direction_t direction, uint32_t cost)
{
    bool added;
    uint32_t id = states_find(&s->states, s->next, (uint32_t)box, &added);

    if (id == NONE)
        return s->states.count >= s->states.limit ? SOLVE_LIMIT
            : SOLVE_NO_MEMORY;
    if (s->states.closed[id] || (!added && s->states.cost[id] <= cost))
        return SOLVE_FOUND;
    s->states.cost[id] = cost;
    s->states.parent[id] = from;
    s->states.box[id] = (uint32_t)box;
    s->states.direction[id] = (uint8_t)direction;
    return heap_push(&s->heap, cost, id) ? SOLVE_FOUND : SOLVE_NO_MEMORY;
}

/* The player reaches FROM behind BOX, and TO in front of it is free and not dead. */
static bool can_push(const board_t *b, const uint64_t *boxes, size_t box,
    direction_t d, size_t *from, size_t *to)
{
    const map_t *map = b->map;

    return game_step(map, box, opposite(d), from) && b->dist[*from] != NONE
        && game_step(map, box, d, to) && is_open(map, *to) && !b->dead[*to]
        && !has_box(b, boxes, *to);
}

/*
** Every push of the box on BOX in position ID: offered unless it freezes.
** An offer can move the table of positions: the boxes are read from it again.
*/
static solve_status_t push_box(search_t *s, uint32_t id, size_t box)
{
    board_t *b = &s->board;
    size_t words = s->states.words;
    size_t from;
    size_t to;
    solve_status_t status = SOLVE_FOUND;

    for (int d = 0; status == SOLVE_FOUND && d < 4; d++) {
        if (!can_push(b, s->states.boxes + id * words, box, (direction_t)d,
            &from, &to))
            continue;
        memcpy(s->next, s->states.boxes + id * words, words * 8);
        set_box(b, s->next, box, false);
        set_box(b, s->next, to, true);
        if (!frozen(b, s->next, to))
            status = offer(s, id, box, (direction_t)d,
                s->states.cost[id] + b->dist[from] + 1);
    }
    return status;
}

static solve_status_t expand(search_t *s, uint32_t id)
{
    board_t *b = &s->board;
    size_t words = s->states.words;
    solve_status_t status = SOLVE_FOUND;

    walk(b, s->states.boxes + id * words, s->states.player[id]);
    for (size_t box = 0; status == SOLVE_FOUND && box < b->squares; box++)
        if (has_box(b, s->states.boxes + id * words, box))
            status = push_box(s, id, box);
    return status;
}

/* Replays the pushes from the start, walking the shortest way to each. */
static solve_status_t rebuild(search_t *s, uint32_t goal, solution_t *out)
{
    board_t *b = &s->board;
    size_t pushes = 0;
    uint32_t *path;
    size_t player = b->map->player;
    size_t from;
    size_t at;

    for (uint32_t id = goal; s->states.parent[id] != NONE;
        id = s->states.parent[id])
        pushes++;
    path = malloc((pushes + 1) * sizeof(uint32_t));
    out->moves = malloc(s->states.cost[goal] + 1);
    if (path == NULL || out->moves == NULL) {
        free(path);
        return SOLVE_NO_MEMORY;
    }
    for (uint32_t id = goal, i = (uint32_t)pushes; s->states.parent[id] != NONE;
        id = s->states.parent[id])
        path[--i] = id;
    memcpy(s->next, s->states.boxes, s->states.words * 8);
    out->length = 0;
    for (size_t i = 0; i < pushes; i++) {
        size_t box = s->states.box[path[i]];
        direction_t d = (direction_t)s->states.direction[path[i]];
        size_t start = out->length;
        walk(b, s->next, player);
        game_step(b->map, box, opposite(d), &from);
        out->length += b->dist[from];
        for (at = from; at != player; ) {
            direction_t came = (direction_t)b->came[at];
            out->moves[start + b->dist[at] - 1] = WALK[came];
            game_step(b->map, at, opposite(came), &at);
        }
        out->moves[out->length++] = PUSH[d];
        set_box(b, s->next, box, false);
        game_step(b->map, box, d, &at);
        set_box(b, s->next, at, true);
        player = box;
    }
    out->moves[out->length] = '\0';
    out->pushes = pushes;
    free(path);
    return SOLVE_FOUND;
}

static solve_status_t search(search_t *s, solution_t *out)
{
    solve_status_t status = SOLVE_IMPOSSIBLE;
    uint64_t item;
    uint32_t id;

    while (s->heap.count > 0) {
        item = heap_pop(&s->heap);
        id = (uint32_t)item;
        if (s->states.closed[id] || (uint32_t)(item >> 32) != s->states.cost[id])
            continue;
        s->states.closed[id] = true;
        out->states++;
        if (solved(&s->board, s->states.boxes + id * s->states.words))
            return rebuild(s, id, out);
        status = expand(s, id);
        if (status != SOLVE_FOUND)
            return status;
        status = SOLVE_IMPOSSIBLE;
    }
    return status;
}

static solve_status_t start(search_t *s, const map_t *map, size_t limit)
{
    bool added;
    uint32_t id;

    if (!board_init(&s->board, map))
        return SOLVE_NO_MEMORY;
    s->states.words = s->board.words;
    s->states.limit = limit;
    s->next = calloc(s->board.words, sizeof(uint64_t));
    if (s->next == NULL || !states_grow(&s->states)
        || !table_rebuild(&s->states, 8192))
        return SOLVE_NO_MEMORY;
    for (size_t sq = 0; sq < s->board.squares; sq++)
        if (map->boxes[sq])
            set_box(&s->board, s->next, sq, true);
    id = states_find(&s->states, s->next, (uint32_t)map->player, &added);
    if (id == NONE)
        return SOLVE_NO_MEMORY;
    s->states.cost[id] = 0;
    s->states.parent[id] = NONE;
    return heap_push(&s->heap, 0, id) ? SOLVE_FOUND : SOLVE_NO_MEMORY;
}

solve_status_t solve(const map_t *map, size_t max_states, solution_t *out)
{
    search_t s;
    solve_status_t status;

    memset(&s, 0, sizeof(s));
    out->moves = NULL;
    out->length = 0;
    out->pushes = 0;
    out->states = 0;
    status = start(&s, map, max_states);
    if (status == SOLVE_FOUND)
        status = search(&s, out);
    board_free(&s.board);
    free(s.states.boxes);
    free(s.states.player);
    free(s.states.parent);
    free(s.states.box);
    free(s.states.direction);
    free(s.states.cost);
    free(s.states.closed);
    free(s.states.table);
    free(s.heap.items);
    free(s.next);
    return status;
}

void solution_free(solution_t *solution)
{
    free(solution->moves);
    solution->moves = NULL;
}
