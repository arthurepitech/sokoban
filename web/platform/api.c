/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** The game for the page: the same map reader, rules and drawing as the
** terminal, with the loop turned inside out (the page sends each key). The
** page runs the bonus build: the analysis judges every move, as in
** my_sokoban_bonus, and the game ends as soon as it is proven lost.
*/

#include "api.h"
#include "deadlock.h"
#include "errors.h"
#include "game.h"
#include "map.h"
#include "play.h"
#include "screen.h"
#include "undo.h"

static const int EXIT_ERROR = 84;

/* The page runs the bonus build: its messages name it. */
static const char PROGRAM[] = "my_sokoban_bonus";

static struct {
    map_t map;
    game_t game;
    history_t history;
    analysis_t analysis;
    verdict_t verdict;
    bool loaded;
    bool undo_lost;
    map_report_t report;
    char message[512];
    char reason[256];
} session;

void sokoban_unload(void)
{
    if (!session.loaded)
        return;
    history_free(&session.history);
    analysis_free(&session.analysis);
    game_free(&session.game);
    map_free(&session.map);
    session.loaded = false;
}

/* The verdict on the position in play, and why it is lost when it is. */
static void judge(void)
{
    text_buffer_t reason;

    session.verdict = analysis_check(&session.analysis, &session.game);
    buffer_init(&reason, session.reason, sizeof(session.reason));
    if (session.verdict == VERDICT_LOST)
        loss_describe(&session.analysis, &reason);
}

/* Reads TEXT into MAP; on a refusal, the message of the binary is kept. */
static bool parse(map_t *map, const char *name, const char *text,
    size_t length)
{
    map_report_t report;
    char storage[256];
    text_buffer_t detail;
    text_buffer_t message;

    buffer_init(&message, session.message, sizeof(session.message));
    map_parse(map, text, length, &report);
    session.report = report;
    if (report.status == MAP_OK)
        return true;
    buffer_init(&detail, storage, sizeof(storage));
    map_describe(&report, &detail);
    error_format(&message, PROGRAM, name, detail.data);
    return false;
}

/* 0 or 84, as the binary would exit, without touching the game in play. */
int sokoban_check(const char *name, const char *text, size_t length)
{
    map_t map;

    if (!parse(&map, name, text, length))
        return EXIT_ERROR;
    map_free(&map);
    return 0;
}

/* 0 or 84, as the binary exits; the message is the one it would print. */
int sokoban_load(const char *name, const char *text, size_t length)
{
    text_buffer_t message;

    sokoban_unload();
    if (!parse(&session.map, name, text, length))
        return EXIT_ERROR;
    if (!game_init(&session.game, &session.map)
        || !analysis_init(&session.analysis, &session.map, ANALYSIS_BUDGET)) {
        game_free(&session.game);
        map_free(&session.map);
        buffer_init(&message, session.message, sizeof(session.message));
        error_format(&message, PROGRAM, NULL,
            "not enough memory to start the game");
        return EXIT_ERROR;
    }
    history_init(&session.history);
    session.loaded = true;
    session.undo_lost = false;
    judge();
    screen_draw(&session.game);
    return 0;
}

const char *sokoban_message(void)
{
    return session.message;
}

/* The last map read: its map_status_t, and where the problem is (0 when nowhere). */
int sokoban_error(void)
{
    return (int)session.report.status;
}

unsigned int sokoban_error_line(void)
{
    return (unsigned int)session.report.line;
}

unsigned int sokoban_error_column(void)
{
    return (unsigned int)session.report.column;
}

int sokoban_resize(int lines, int cols)
{
    if (!curses_resize(lines, cols))
        return 0;
    if (session.loaded)
        play_key(&session.game, KEY_RESIZE);
    return 1;
}

/*
** Once the game is over the binary has exited: moves are refused, but the
** page still offers reset and undo. There is no q to quit a page.
*/
int sokoban_key(int key)
{
    direction_t direction;
    bool move = play_direction(key, &direction);
    play_event_t event;

    if (!session.loaded || key == 'q' || key == ERR
        || (move && sokoban_status() != GAME_PLAYING))
        return PLAY_NOTHING;
    event = play_key(&session.game, key);
    if (event == PLAY_WALKED || event == PLAY_PUSHED)
        session.undo_lost |= !history_record(&session.history, direction);
    if (event == PLAY_RESET) {
        history_clear(&session.history);
        session.undo_lost = false;
    }
    if (event == PLAY_WALKED || event == PLAY_PUSHED || event == PLAY_RESET)
        judge();
    return event;
}

/* Undo waits, like the keys, while the map cannot be seen. */
int sokoban_undo(void)
{
    if (!session.loaded || session.undo_lost || !screen_fits(&session.map)
        || !history_undo(&session.history, &session.game))
        return 0;
    judge();
    screen_draw(&session.game);
    return 1;
}

/* A position proven lost ends the game as no push left does: exit status 1. */
int sokoban_status(void)
{
    if (!session.loaded)
        return GAME_PLAYING;
    if (session.verdict == VERDICT_LOST)
        return GAME_STUCK;
    return (int)game_status(&session.game);
}

/* loss_t of bonus/deadlock.h: LOSS_NONE while the game can still be won. */
int sokoban_loss(void)
{
    if (!session.loaded || session.verdict != VERDICT_LOST)
        return LOSS_NONE;
    return (int)session.analysis.loss;
}

const char *sokoban_reason(void)
{
    return session.loaded && session.verdict == VERDICT_LOST
        ? session.reason : "";
}

/* The positions the last check expanded, for the page to show its cost. */
unsigned int sokoban_nodes(void)
{
    return session.loaded ? (unsigned int)session.analysis.nodes : 0;
}

/* -1 while the game goes on: the binary would still be running. */
int sokoban_exit_status(void)
{
    game_status_t status = (game_status_t)sokoban_status();

    if (!session.loaded || status == GAME_PLAYING)
        return -1;
    return game_exit_status(status);
}

unsigned int sokoban_moves(void)
{
    return session.loaded ? (unsigned int)session.game.moves : 0;
}

unsigned int sokoban_pushes(void)
{
    return session.loaded ? (unsigned int)session.game.pushes : 0;
}

unsigned int sokoban_boxes(void)
{
    return session.loaded ? (unsigned int)session.map.box_count : 0;
}

unsigned int sokoban_stored(void)
{
    return session.loaded ? (unsigned int)session.game.boxes_on_storage : 0;
}

/* The size of what is drawn, the playable area and its walls. */
unsigned int sokoban_width(void)
{
    return session.loaded ? (unsigned int)session.map.view.width : 0;
}

unsigned int sokoban_height(void)
{
    return session.loaded ? (unsigned int)session.map.view.height : 0;
}

int sokoban_fits(void)
{
    return session.loaded && screen_fits(&session.map);
}

int sokoban_can_undo(void)
{
    return session.loaded && !session.undo_lost && session.history.count > 0;
}

/*
** The tile under a cell of the screen, so that the page can draw the floor
** of the warehouse; the screen itself shows a space there, as a terminal.
*/
/* The square of the map under a cell of the screen; false off the map. */
static bool square_at(int y, int x, size_t *square)
{
    int top;
    int left;

    if (!sokoban_fits())
        return false;
    screen_origin(&session.map, &top, &left);
    y -= top;
    x -= left;
    if (y < 0 || x < 0 || (size_t)y >= session.map.view.height
        || (size_t)x >= session.map.view.width)
        return false;
    *square = (session.map.view.y + (size_t)y) * session.map.width
        + session.map.view.x + (size_t)x;
    return true;
}

int sokoban_ground(int y, int x)
{
    size_t square;

    return square_at(y, x, &square) ? (int)session.map.tiles[square]
        : TILE_OUTSIDE;
}

/* What the loss marks under a cell of the screen: MARK_BOX, MARK_SQUARE, or 0. */
int sokoban_mark(int y, int x)
{
    size_t square;

    if (sokoban_loss() == LOSS_NONE || !square_at(y, x, &square))
        return 0;
    return session.analysis.marks[square];
}

const chtype *sokoban_screen(void)
{
    return curses_screen();
}

int sokoban_lines(void)
{
    return LINES;
}

int sokoban_cols(void)
{
    return COLS;
}
