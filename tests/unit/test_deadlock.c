/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Unit tests: each way the bonus analysis proves a level lost, with what it
** marks, next to a position that looks the same and can still be solved
*/

#include "deadlock.h"
#include "helpers.h"

typedef struct judged_s {
    board_t board;
    analysis_t analysis;
    verdict_t before;
    verdict_t after;
} judged_t;

/* The verdict on the position of TEXT, then after MOVES (the last one is judged). */
static void judge(judged_t *j, const char *text, const char *moves)
{
    board_open(&j->board, text);
    cr_assert(analysis_init(&j->analysis, &j->board.map, ANALYSIS_BUDGET));
    j->before = analysis_check(&j->analysis, &j->board.game);
    play(&j->board, moves);
    j->after = analysis_check(&j->analysis, &j->board.game);
}

static void release(judged_t *j)
{
    analysis_free(&j->analysis);
    board_close(&j->board);
}

static bool marked(const judged_t *j, size_t x, size_t y, unsigned char mark)
{
    return (j->analysis.marks[at(&j->board, x, y)] & mark) != 0;
}

static size_t count_marks(const judged_t *j, unsigned char mark)
{
    size_t count = 0;

    for (size_t s = 0; s < j->board.map.width * j->board.map.height; s++)
        count += (j->analysis.marks[s] & mark) != 0;
    return count;
}

static void assert_reason(const judged_t *j, const char *expected)
{
    char storage[256];
    text_buffer_t reason;

    buffer_init(&reason, storage, sizeof(storage));
    loss_describe(&j->analysis, &reason);
    cr_assert_str_eq(reason.data, expected);
}

/*
** The owner's example: one push sends the box against the top wall, and no
** storage location lies along it. The subject's rule still lets the game go
** on, since the box can slide; the analysis ends it on that very push.
*/
static const char AGAINST_A_WALL[] =
    "#######\n"
    "#     #\n"
    "# X   #\n"
    "# P  O#\n"
    "#######\n";

Test(deadlock, a_box_against_a_wall_with_no_storage_is_lost_on_that_push)
{
    judged_t j;

    judge(&j, AGAINST_A_WALL, "u");
    cr_assert_eq(j.before, VERDICT_SOLVABLE);
    cr_assert_eq(j.after, VERDICT_LOST);
    cr_assert_eq(game_status(&j.board.game), GAME_PLAYING);
    cr_assert_eq(j.analysis.loss, LOSS_WALL);
    cr_assert(marked(&j, 2, 1, MARK_BOX));
    cr_assert_eq(count_marks(&j, MARK_BOX), 1);
    for (size_t x = 1; x <= 5; x++)
        cr_assert_eq(marked(&j, x, 1, MARK_SQUARE), x != 2);
    assert_reason(&j, "This box is against a wall with no storage along it:"
        " it can never reach one.");
    release(&j);
}

Test(deadlock, a_box_against_a_wall_with_storage_along_it_is_not_lost)
{
    judged_t j;

    judge(&j, "#######\n#    O#\n# X   #\n# P   #\n#######\n", "u");
    cr_assert_eq(j.after, VERDICT_SOLVABLE);
    cr_assert_eq(j.analysis.loss, LOSS_NONE);
    cr_assert_eq(count_marks(&j, MARK_BOX | MARK_SQUARE), 0);
    release(&j);
}

/* A second box can still move: the subject's rule would play on. */
static const char CORNER[] =
    "########\n"
    "###    #\n"
    "#  X   #\n"
    "#P     #\n"
    "#   X  #\n"
    "#  O  O#\n"
    "########\n";

Test(deadlock, a_box_pushed_into_a_corner_is_lost)
{
    judged_t j;

    judge(&j, CORNER, "rru");
    cr_assert_eq(j.before, VERDICT_SOLVABLE);
    cr_assert_eq(j.after, VERDICT_LOST);
    cr_assert_eq(game_status(&j.board.game), GAME_PLAYING);
    cr_assert_eq(j.analysis.loss, LOSS_CORNER);
    cr_assert(marked(&j, 3, 1, MARK_BOX));
    cr_assert_eq(count_marks(&j, MARK_SQUARE), 0);
    assert_reason(&j, "This box is in a corner: it can never be pushed out,"
        " and it is not on a storage location.");
    release(&j);
}

Test(deadlock, a_box_pushed_onto_storage_in_a_corner_is_not_lost)
{
    judged_t j;

    judge(&j, "########\n###O   #\n#  X   #\n#P     #\n#   X  #\n"
        "#     O#\n########\n", "rru");
    cr_assert_eq(j.after, VERDICT_SOLVABLE);
    release(&j);
}

Test(deadlock, two_boxes_side_by_side_against_a_wall_are_frozen)
{
    judged_t j;

    judge(&j, "########\n# X  O #\n#  X   #\n#  P  O#\n#   X O#\n"
        "########\n", "u");
    cr_assert_eq(j.before, VERDICT_SOLVABLE);
    cr_assert_eq(j.after, VERDICT_LOST);
    cr_assert_eq(game_status(&j.board.game), GAME_PLAYING);
    cr_assert_eq(j.analysis.loss, LOSS_FROZEN);
    cr_assert(marked(&j, 2, 1, MARK_BOX));
    cr_assert(marked(&j, 3, 1, MARK_BOX));
    cr_assert_eq(count_marks(&j, MARK_BOX), 2);
    assert_reason(&j, "These boxes block each other: none of them can move"
        " again, and one is not on a storage location.");
    release(&j);
}

Test(deadlock, four_boxes_in_a_square_are_frozen)
{
    judged_t j;

    judge(&j, "#########\n#       #\n# XX    #\n# X  XP #\n#     X #\n"
        "#  OOOOO#\n#########\n", "ll");
    cr_assert_eq(j.before, VERDICT_SOLVABLE);
    cr_assert_eq(j.after, VERDICT_LOST);
    cr_assert_eq(game_status(&j.board.game), GAME_PLAYING);
    cr_assert_eq(j.analysis.loss, LOSS_FROZEN);
    cr_assert_eq(count_marks(&j, MARK_BOX), 4);
    release(&j);
}

Test(deadlock, boxes_side_by_side_away_from_walls_are_not_frozen)
{
    judged_t j;

    judge(&j, "########\n#      #\n#  XX  #\n#P     #\n#  OO  #\n"
        "########\n", "");
    cr_assert_eq(j.after, VERDICT_SOLVABLE);
    release(&j);
}

/* Both boxes can only ever slide along the left wall, to its one storage location. */
Test(deadlock, two_boxes_that_share_one_storage_location_are_lost)
{
    judged_t j;

    judge(&j, "#######\n#O    #\n#X  P #\n#     #\n#X    #\n#    O#\n"
        "#######\n", "");
    cr_assert_eq(j.after, VERDICT_LOST);
    cr_assert_eq(j.analysis.loss, LOSS_MATCHING);
    cr_assert_eq(j.analysis.involved, 2);
    cr_assert_eq(j.analysis.reachable, 1);
    cr_assert(marked(&j, 1, 2, MARK_BOX));
    cr_assert(marked(&j, 1, 4, MARK_BOX));
    cr_assert(marked(&j, 1, 1, MARK_SQUARE));
    cr_assert_eq(count_marks(&j, MARK_SQUARE), 1);
    assert_reason(&j, "These 2 boxes can only ever reach 1 storage location"
        " between them: they cannot all be stored.");
    release(&j);
}

Test(deadlock, two_boxes_on_one_wall_with_a_storage_location_each_are_not_lost)
{
    judged_t j;

    judge(&j, "#######\n#O    #\n#X  P #\n#     #\n#X    #\n#O    #\n"
        "#######\n", "");
    cr_assert_eq(j.after, VERDICT_SOLVABLE);
    release(&j);
}

/* The box can go up, down, left or right, but nowhere that leads to the storage location. */
Test(deadlock, a_box_on_a_dead_square_away_from_walls_is_lost)
{
    judged_t j;

    judge(&j, "#####\n#   #\n# #O#\n#P ##\n# X #\n#   #\n#####\n", "");
    cr_assert_eq(j.after, VERDICT_LOST);
    cr_assert_eq(game_status(&j.board.game), GAME_PLAYING);
    cr_assert_eq(j.analysis.loss, LOSS_DEAD_SQUARE);
    cr_assert(marked(&j, 2, 4, MARK_BOX));
    cr_assert(marked(&j, 2, 5, MARK_SQUARE));
    cr_assert_not(marked(&j, 3, 2, MARK_SQUARE));
    assert_reason(&j, "From this square, no push can ever bring this box to"
        " a storage location.");
    release(&j);
}

Test(deadlock, a_box_that_can_be_pushed_onto_storage_is_not_on_a_dead_square)
{
    judged_t j;

    judge(&j, "#####\n#   #\n# # #\n#P ##\n# X #\n# O #\n#####\n", "");
    cr_assert_eq(j.after, VERDICT_SOLVABLE);
    release(&j);
}

/* The two boxes touch at a corner: the square behind them is closed for good. */
Test(deadlock, a_closed_diagonal_is_lost)
{
    judged_t j;

    judge(&j, "######\n#  # #\n##  O#\n#O PX#\n#  X #\n#  ###\n"
        "## # #\n######\n", "");
    cr_assert_eq(j.after, VERDICT_LOST);
    cr_assert_eq(j.analysis.loss, LOSS_DIAGONAL);
    cr_assert(marked(&j, 4, 3, MARK_BOX));
    cr_assert(marked(&j, 3, 4, MARK_BOX));
    cr_assert(marked(&j, 4, 4, MARK_SQUARE));
    cr_assert_eq(j.analysis.involved, 2);
    assert_reason(&j, "These boxes form a closed diagonal: the player can"
        " never get behind them, and they cannot all reach storage.");
    release(&j);
}

Test(deadlock, boxes_on_a_diagonal_the_player_can_go_around_are_not_lost)
{
    judged_t j;

    judge(&j, "######\n#    #\n# X  #\n#  X #\n#P OO#\n######\n", "");
    cr_assert_eq(j.after, VERDICT_SOLVABLE);
    release(&j);
}

/* The push closes the only way to the square above the box, from which it had to be pushed. */
Test(deadlock, a_box_that_shuts_the_player_out_of_where_it_must_be_pushed_from)
{
    judged_t j;

    judge(&j, "#####\n## ##\n##  #\n##X #\n# O #\n## P#\n##  #\n"
        "#####\n", "lrulu");
    cr_assert_eq(j.before, VERDICT_SOLVABLE);
    cr_assert_eq(j.after, VERDICT_LOST);
    cr_assert_eq(j.analysis.loss, LOSS_CORRAL);
    cr_assert(marked(&j, 2, 2, MARK_BOX));
    cr_assert(marked(&j, 2, 1, MARK_SQUARE));
    assert_reason(&j, "The player can no longer reach the marked area, and"
        " the boxes around it cannot all be pushed to storage.");
    release(&j);
}

/* No detector sees it: only trying every push shows that none leads to a solution. */
Test(deadlock, a_loss_only_the_search_finds)
{
    judged_t j;
    char expected[160];
    text_buffer_t reason;

    judge(&j, "#######\n# ##  #\n#    ##\n# #O  #\n#  X  #\n#  #P##\n"
        "#######\n", "");
    cr_assert_eq(j.after, VERDICT_LOST);
    cr_assert_eq(j.analysis.loss, LOSS_SEARCH);
    cr_assert(marked(&j, 3, 4, MARK_BOX));
    cr_assert_gt(j.analysis.nodes, 0);
    buffer_init(&reason, expected, sizeof(expected));
    buffer_add(&reason, "No sequence of moves solves the level from here,"
        " checked by exhaustive search (");
    buffer_add_number(&reason, j.analysis.nodes);
    buffer_add(&reason, j.analysis.nodes == 1 ? " position)." : " positions).");
    assert_reason(&j, expected);
    release(&j);
}

Test(deadlock, no_push_left_is_the_subjects_loss)
{
    judged_t j;

    judge(&j, "######\n#P X #\n#   O#\n######\n", "rr");
    cr_assert_eq(j.after, VERDICT_LOST);
    cr_assert_eq(game_status(&j.board.game), GAME_STUCK);
    cr_assert_eq(j.analysis.loss, LOSS_STUCK);
    cr_assert(marked(&j, 4, 1, MARK_BOX));
    assert_reason(&j, "No box can move any more.");
    release(&j);
}

Test(deadlock, a_solved_level_is_never_lost)
{
    judged_t j;

    judge(&j, "#####\n#PXO#\n#####\n", "r");
    cr_assert_eq(game_status(&j.board.game), GAME_SOLVED);
    cr_assert_eq(j.after, VERDICT_SOLVABLE);
    release(&j);
}

/* Walking where it could already walk changes nothing: the verdict is kept. */
Test(deadlock, walking_inside_the_same_area_keeps_the_verdict)
{
    judged_t j;

    judge(&j, "#######\n#     #\n# X   #\n# P  O#\n#######\n", "r");
    cr_assert_eq(j.before, VERDICT_SOLVABLE);
    cr_assert_eq(j.after, VERDICT_SOLVABLE);
    cr_assert_eq(j.analysis.nodes, 0);
    release(&j);
}

/* With nothing to expand, the search cannot prove anything: no loss is declared. */
Test(deadlock, a_search_out_of_budget_declares_nothing)
{
    board_t board;
    analysis_t analysis;

    board_open(&board, "#########\n#P      #\n# X X X #\n#       #\n"
        "#  OOO  #\n#########\n");
    cr_assert(analysis_init(&analysis, &board.map, 0));
    cr_assert_eq(analysis_check(&analysis, &board.game), VERDICT_OPEN);
    cr_assert_eq(analysis.loss, LOSS_NONE);
    analysis_free(&analysis);
    board_close(&board);
}

/* More storage locations than bits in a word: the search goes on without its matching cut. */
Test(deadlock, a_map_with_many_storage_locations_is_still_judged)
{
    char text[3 * 80];
    text_buffer_t map;
    judged_t j;

    buffer_init(&map, text, sizeof(text));
    for (int x = 0; x < 72; x++)
        buffer_add_char(&map, '#');
    buffer_add(&map, "\n#PX");
    for (int x = 3; x < 71; x++)
        buffer_add_char(&map, 'O');
    buffer_add(&map, "#\n");
    for (int x = 0; x < 72; x++)
        buffer_add_char(&map, '#');
    buffer_add_char(&map, '\n');
    judge(&j, text, "");
    cr_assert_eq(j.board.map.storage_count, 68);
    cr_assert_not(j.analysis.masks);
    cr_assert_eq(j.after, VERDICT_SOLVABLE);
    release(&j);
}

/* A budget past what memory allows still gives tables of a bounded size. */
Test(deadlock, a_huge_budget_keeps_the_tables_bounded)
{
    board_t b;
    analysis_t analysis;

    board_open(&b, AGAINST_A_WALL);
    for (size_t budget = (size_t)1 << 19; budget <= (size_t)1 << 21;
        budget <<= 2) {
        cr_assert(analysis_init(&analysis, &b.map, budget));
        cr_assert_leq(analysis.found.words, SEARCH_WORDS);
        cr_assert_eq(analysis_check(&analysis, &b.game), VERDICT_SOLVABLE);
        analysis_free(&analysis);
    }
    board_close(&b);
}

/* The marks of the walks wrap around after billions of checks: they start again from zero. */
Test(deadlock, the_marks_of_the_walks_wrap_around)
{
    judged_t j;

    board_open(&j.board, CORNER);
    cr_assert(analysis_init(&j.analysis, &j.board.map, ANALYSIS_BUDGET));
    j.analysis.generation = (unsigned int)-1;
    j.analysis.order_last = (unsigned int)-1 - 4;
    cr_assert_eq(analysis_check(&j.analysis, &j.board.game), VERDICT_SOLVABLE);
    cr_assert_lt(j.analysis.generation, 1000);
    cr_assert_lt(j.analysis.order_last, 100000);
    play(&j.board, "rru");
    cr_assert_eq(analysis_check(&j.analysis, &j.board.game), VERDICT_LOST);
    cr_assert_eq(j.analysis.loss, LOSS_CORNER);
    release(&j);
}

/*
** 257 boxes, each one push from a storage location of its own: more boxes
** times storage locations than the matching takes, more storage locations
** than the bits of the search's cut, and more children than its table of
** positions holds. The check stops when the table is full, and declares
** nothing.
*/
Test(deadlock, a_map_too_large_for_the_tables_is_left_open)
{
    static char text[4 * 800];
    text_buffer_t map;
    judged_t j;

    buffer_init(&map, text, sizeof(text));
    for (int x = 0; x < 3 * 257 + 2; x++)
        buffer_add_char(&map, '#');
    buffer_add(&map, "\n#");
    for (int box = 0; box < 257; box++)
        buffer_add(&map, " XO");
    buffer_add(&map, "#\n#P");
    for (int x = 0; x < 3 * 257 - 1; x++)
        buffer_add_char(&map, ' ');
    buffer_add(&map, "#\n");
    for (int x = 0; x < 3 * 257 + 2; x++)
        buffer_add_char(&map, '#');
    buffer_add_char(&map, '\n');
    judge(&j, text, "");
    cr_assert_null(j.analysis.storage_seen);
    cr_assert_not(j.analysis.masks);
    cr_assert_eq(j.after, VERDICT_OPEN);
    cr_assert_eq(j.analysis.found.used, j.analysis.found.capacity);
    cr_assert_lt(j.analysis.nodes, ANALYSIS_BUDGET);
    cr_assert_eq(j.analysis.loss, LOSS_NONE);
    release(&j);
}
