/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** The program around the game: arguments, the map file, the terminal, the
** last turn and the exit status, whoever the referee
*/

#include <stdlib.h>
#include "errors.h"
#include "loader.h"
#include "referee.h"
#include "terminal.h"
#include "text.h"

static const char DESCRIPTION[] =
    " map\n"
    "DESCRIPTION\n"
    "     map  file representing the warehouse map, containing '#' for walls,\n"
    "          'P' for the player, 'X' for boxes and 'O' for storage"
    " locations.\n";

static const int EXIT_ERROR = 84;

/* The usage of the subject, with the name of this program. */
static int usage(const char *name)
{
    char storage[512];
    text_buffer_t text;

    buffer_init(&text, storage, sizeof(storage));
    buffer_add(&text, "USAGE\n     ./");
    buffer_add(&text, name);
    buffer_add(&text, DESCRIPTION);
    return write_text(1, text.data) ? 0 : EXIT_ERROR;
}

static int no_memory(const referee_t *referee)
{
    error_write(referee->name, NULL, "not enough memory to start the game");
    return EXIT_ERROR;
}

static void after_game(const game_t *game, const referee_t *referee,
    game_status_t end)
{
    if (end == GAME_STUCK && referee->report != NULL
        && !referee->report(referee->data))
        error_write(referee->name, NULL,
            "the reason for the loss could not be written");
    if (!print_last_turn(game))
        error_write(referee->name, NULL, "the last turn could not be written");
}

static int play_map(const map_t *map, const referee_t *referee)
{
    game_t game;
    game_status_t end = GAME_PLAYING;
    bool started;

    if (!game_init(&game, map))
        return no_memory(referee);
    if (referee->start != NULL && !referee->start(referee->data, map)) {
        game_free(&game);
        return no_memory(referee);
    }
    started = terminal_play(&game, referee, &end);
    if (started)
        after_game(&game, referee, end);
    if (referee->stop != NULL)
        referee->stop(referee->data);
    game_free(&game);
    if (!started) {
        error_write(referee->name, NULL, "cannot start the terminal interface:"
            " is TERM set to a known terminal?");
        return EXIT_ERROR;
    }
    return game_exit_status(end);
}

static int run(const char *path, const referee_t *referee)
{
    char *text;
    size_t length;
    map_t map;
    map_report_t report;
    char storage[256];
    text_buffer_t message;
    load_status_t loaded = load_file(path, &text, &length);
    int status;

    if (loaded != LOAD_OK) {
        error_write(referee->name, path, load_describe(loaded));
        return EXIT_ERROR;
    }
    map_parse(&map, text, length, &report);
    free(text);
    if (report.status != MAP_OK) {
        buffer_init(&message, storage, sizeof(storage));
        map_describe(&report, &message);
        error_write(referee->name, path, message.data);
        return EXIT_ERROR;
    }
    status = play_map(&map, referee);
    map_free(&map);
    return status;
}

int program_run(int argc, char **argv, const referee_t *referee)
{
    char storage[128];
    text_buffer_t expected;

    if (argc == 2 && text_equal(argv[1], "-h"))
        return usage(referee->name);
    if (argc != 2) {
        buffer_init(&expected, storage, sizeof(storage));
        buffer_add(&expected, "one map file expected, see ./");
        buffer_add(&expected, referee->name);
        buffer_add(&expected, " -h");
        error_write(referee->name, NULL, expected.data);
        return EXIT_ERROR;
    }
    return run(argv[1], referee);
}
