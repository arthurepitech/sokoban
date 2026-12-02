/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Test code: a breadth first walk over every position reachable by pushes,
** then a backward walk from the solved ones: what reaches them is solvable,
** everything else is not. Exact, by construction.
*/

#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "graph.h"

typedef struct builder_s {
    const map_t *map;
    state_graph_t *graph;
    size_t squares;
    size_t words;
    size_t capacity;
    size_t max_states;
    size_t *table;
    size_t table_size;
    unsigned int *from;
    unsigned int *to;
    size_t edge_capacity;
    bool *occupied;
    unsigned int *queue;
    unsigned int *stamp;
    unsigned int mark;
    unsigned int *key;
    unsigned int *child;
    unsigned int *moves;
} builder_t;

static bool is_open(const map_t *map, size_t square)
{
    return map->tiles[square] == TILE_FLOOR
        || map->tiles[square] == TILE_STORAGE;
}

static unsigned int region(builder_t *b, size_t player)
{
    size_t head = 0;
    size_t tail = 1;
    size_t first = player;
    size_t next;

    b->mark++;
    b->stamp[player] = b->mark;
    b->queue[0] = (unsigned int)player;
    while (head < tail) {
        size_t at = b->queue[head++];
        first = at < first ? at : first;
        for (int d = 0; d < 4; d++)
            if (game_step(b->map, at, (direction_t)d, &next)
                && is_open(b->map, next) && !b->occupied[next]
                && b->stamp[next] != b->mark) {
                b->stamp[next] = b->mark;
                b->queue[tail++] = (unsigned int)next;
            }
    }
    return (unsigned int)first;
}

static size_t hash(const unsigned int *key, size_t words)
{
    unsigned long long h = 1469598103934665603ULL;

    for (size_t i = 0; i < words; i++)
        h = (h ^ key[i]) * 1099511628211ULL;
    return (size_t)(h ^ (h >> 29));
}

static bool rehash(builder_t *b, size_t size)
{
    size_t *table = calloc(size, sizeof(size_t));

    if (table == NULL)
        return false;
    for (size_t id = 0; id < b->graph->states; id++) {
        size_t slot = hash(b->graph->keys + id * b->words, b->words)
            & (size - 1);
        while (table[slot] != 0)
            slot = (slot + 1) & (size - 1);
        table[slot] = id + 1;
    }
    free(b->table);
    b->table = table;
    b->table_size = size;
    return true;
}

static bool grow(builder_t *b)
{
    size_t capacity = b->capacity * 2;
    unsigned int *keys = realloc(b->graph->keys,
        capacity * b->words * sizeof(unsigned int));
    long *parent;

    if (keys == NULL)
        return false;
    b->graph->keys = keys;
    parent = realloc(b->graph->parent, capacity * sizeof(long));
    if (parent == NULL)
        return false;
    b->graph->parent = parent;
    b->capacity = capacity;
    return true;
}

/* The id of KEY, added after the others when new; -1 when out of room. */
static long find(builder_t *b, const unsigned int *key, long parent)
{
    size_t slot = hash(key, b->words) & (b->table_size - 1);
    size_t id;

    while (b->table[slot] != 0) {
        id = b->table[slot] - 1;
        if (memcmp(b->graph->keys + id * b->words, key,
            b->words * sizeof(unsigned int)) == 0)
            return (long)id;
        slot = (slot + 1) & (b->table_size - 1);
    }
    if (b->graph->states == b->max_states
        || (b->graph->states == b->capacity && !grow(b)))
        return -1;
    id = b->graph->states++;
    memcpy(b->graph->keys + id * b->words, key, b->words * sizeof(unsigned int));
    b->graph->parent[id] = parent;
    b->table[slot] = id + 1;
    if (b->graph->states * 2 > b->table_size && !rehash(b, b->table_size * 2))
        return -1;
    return (long)id;
}

static bool add_edge(builder_t *b, size_t from, size_t to)
{
    if (b->graph->edges == b->edge_capacity) {
        size_t capacity = b->edge_capacity * 2;
        unsigned int *f = realloc(b->from, capacity * sizeof(unsigned int));
        unsigned int *t;

        if (f == NULL)
            return false;
        b->from = f;
        t = realloc(b->to, capacity * sizeof(unsigned int));
        if (t == NULL)
            return false;
        b->to = t;
        b->edge_capacity = capacity;
    }
    b->from[b->graph->edges] = (unsigned int)from;
    b->to[b->graph->edges++] = (unsigned int)to;
    return true;
}

static int by_square(const void *left, const void *right)
{
    unsigned int a = *(const unsigned int *)left;
    unsigned int c = *(const unsigned int *)right;

    return (a > c) - (a < c);
}

/* The pushes the player can make from the region of key[]: box index * 4 + direction. */
static size_t pushes(builder_t *b)
{
    size_t count = b->graph->count;
    size_t found = 0;
    size_t from;
    size_t to;

    region(b, b->key[count]);
    for (size_t i = 0; i < count; i++)
        for (int d = 0; d < 4; d++)
            if (game_step(b->map, b->key[i], (direction_t)(d ^ 1), &from)
                && b->stamp[from] == b->mark
                && game_step(b->map, b->key[i], (direction_t)d, &to)
                && is_open(b->map, to) && !b->occupied[to])
                b->moves[found++] = (unsigned int)(i * 4 + (size_t)d);
    return found;
}

/* Every push from STATE, each child added with its edge. */
static bool expand(builder_t *b, size_t state)
{
    size_t count = b->graph->count;
    size_t moves;
    size_t box;
    size_t to;
    long id;

    memcpy(b->key, b->graph->keys + state * b->words, b->words * sizeof(unsigned int));
    for (size_t i = 0; i < count; i++)
        b->occupied[b->key[i]] = true;
    moves = pushes(b);
    for (size_t m = 0; m < moves; m++) {
        box = b->key[b->moves[m] / 4];
        game_step(b->map, box, (direction_t)(b->moves[m] % 4), &to);
        memcpy(b->child, b->key, b->words * sizeof(unsigned int));
        b->child[b->moves[m] / 4] = (unsigned int)to;
        qsort(b->child, count, sizeof(unsigned int), by_square);
        b->occupied[box] = false;
        b->occupied[to] = true;
        b->child[count] = region(b, box);
        b->occupied[to] = false;
        b->occupied[box] = true;
        id = find(b, b->child, (long)state);
        if (id < 0 || !add_edge(b, state, (size_t)id))
            return false;
    }
    for (size_t i = 0; i < count; i++)
        b->occupied[b->key[i]] = false;
    return true;
}

/* The pushes into each position: sources[first[s]] to sources[first[s + 1]]. */
static void reverse_edges(const builder_t *b, size_t *first,
    unsigned int *sources)
{
    const state_graph_t *g = b->graph;

    for (size_t e = 0; e < g->edges; e++)
        first[b->to[e] + 1]++;
    for (size_t s = 0; s < g->states; s++)
        first[s + 1] += first[s];
    for (size_t e = 0; e < g->edges; e++)
        sources[first[b->to[e]]++] = b->from[e];
    for (size_t s = g->states; s > 0; s--)
        first[s] = first[s - 1];
    first[0] = 0;
}

static bool solved(const builder_t *b, size_t state)
{
    const unsigned int *key = graph_key(b->graph, state);

    for (size_t i = 0; i < b->graph->count; i++)
        if (b->map->tiles[key[i]] != TILE_STORAGE)
            return false;
    return true;
}

/* From the solved positions backwards: whatever reaches one is solvable. */
static void spread(const builder_t *b, const size_t *first,
    const unsigned int *sources, unsigned int *todo)
{
    state_graph_t *g = b->graph;
    size_t tail = 0;

    for (size_t s = 0; s < g->states; s++)
        if (solved(b, s)) {
            g->solvable[s] = true;
            todo[tail++] = (unsigned int)s;
        }
    for (size_t head = 0; head < tail; head++)
        for (size_t e = first[todo[head]]; e < first[todo[head] + 1]; e++)
            if (!g->solvable[sources[e]]) {
                g->solvable[sources[e]] = true;
                todo[tail++] = sources[e];
            }
    for (size_t e = 0; e < g->edges; e++)
        g->fatal += g->solvable[b->from[e]] && !g->solvable[b->to[e]];
}

static bool solve_backwards(builder_t *b)
{
    state_graph_t *g = b->graph;
    size_t *first = calloc(g->states + 1, sizeof(size_t));
    unsigned int *sources = malloc((g->edges + 1) * sizeof(unsigned int));
    unsigned int *todo = malloc((g->states + 1) * sizeof(unsigned int));
    bool done;

    g->solvable = calloc(g->states + 1, sizeof(bool));
    done = first != NULL && sources != NULL && todo != NULL
        && g->solvable != NULL;
    if (done) {
        reverse_edges(b, first, sources);
        spread(b, first, sources, todo);
    }
    free(first);
    free(sources);
    free(todo);
    return done;
}

static void *take(size_t count, size_t size, bool *ok)
{
    void *cells = malloc(count * size);

    *ok = *ok && cells != NULL;
    return cells;
}

static bool start(builder_t *b, const map_t *map)
{
    bool ok = true;

    b->map = map;
    b->squares = map->width * map->height;
    b->words = map->box_count + 1;
    b->capacity = 1024;
    b->edge_capacity = 4096;
    b->mark = 0;
    b->table_size = 4096;
    b->graph->keys = take(b->capacity * b->words, sizeof(unsigned int), &ok);
    b->graph->parent = take(b->capacity, sizeof(long), &ok);
    b->table = calloc(b->table_size, sizeof(size_t));
    b->from = take(b->edge_capacity, sizeof(unsigned int), &ok);
    b->to = take(b->edge_capacity, sizeof(unsigned int), &ok);
    b->occupied = calloc(b->squares, sizeof(bool));
    b->queue = take(b->squares, sizeof(unsigned int), &ok);
    b->stamp = calloc(b->squares, sizeof(unsigned int));
    b->key = take(b->words, sizeof(unsigned int), &ok);
    b->child = take(b->words, sizeof(unsigned int), &ok);
    b->moves = take(4 * b->words, sizeof(unsigned int), &ok);
    return ok && b->table != NULL && b->occupied != NULL && b->stamp != NULL;
}

static void finish(builder_t *b)
{
    free(b->table);
    free(b->from);
    free(b->to);
    free(b->occupied);
    free(b->queue);
    free(b->stamp);
    free(b->key);
    free(b->child);
    free(b->moves);
}

/* False when the level has more than MAX_STATES positions, or memory runs out. */
bool graph_build(state_graph_t *graph, const map_t *map, size_t max_states)
{
    builder_t b;
    size_t s = 0;
    bool done;

    memset(graph, 0, sizeof(*graph));
    graph->count = map->box_count;
    b.graph = graph;
    b.max_states = max_states;
    done = start(&b, map);
    if (done) {
        for (size_t i = 0, n = 0; i < b.squares; i++)
            if (map->boxes[i])
                b.key[n++] = (unsigned int)i;
        for (size_t i = 0; i < graph->count; i++)
            b.occupied[b.key[i]] = true;
        b.key[graph->count] = region(&b, map->player);
        for (size_t i = 0; i < graph->count; i++)
            b.occupied[b.key[i]] = false;
        done = find(&b, b.key, -1) == 0;
    }
    for (; done && s < graph->states; s++)
        done = expand(&b, s);
    done = done && solve_backwards(&b);
    finish(&b);
    return done;
}

void graph_free(state_graph_t *graph)
{
    free(graph->keys);
    free(graph->parent);
    free(graph->solvable);
    memset(graph, 0, sizeof(*graph));
}

const unsigned int *graph_key(const state_graph_t *graph, size_t state)
{
    return graph->keys + state * (graph->count + 1);
}
