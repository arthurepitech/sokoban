/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Bonus: why a position is lost, in plain words
*/

#include "deadlock.h"

static void describe_group(const analysis_t *a, text_buffer_t *out)
{
    buffer_add(out, "These ");
    buffer_add_number(out, a->involved);
    buffer_add(out, " boxes can only ever reach ");
    buffer_add_number(out, a->reachable);
    buffer_add(out, a->reachable == 1 ? " storage location between them: they"
        " cannot all be stored." : " storage locations between them: they"
        " cannot all be stored.");
}

static void describe_search(const analysis_t *a, text_buffer_t *out)
{
    if (a->nodes == 0) {
        buffer_add(out, "No sequence of moves solves the level from here,"
            " checked ahead of time by an exhaustive search of this level.");
        return;
    }
    buffer_add(out, "No sequence of moves solves the level from here, checked"
        " by exhaustive search (");
    buffer_add_number(out, a->nodes);
    buffer_add(out, a->nodes == 1 ? " position)." : " positions).");
}

static const char *const FIXED[LOSS_SEARCH + 1] = {
    [LOSS_NONE] = "",
    [LOSS_STUCK] = "No box can move any more.",
    [LOSS_CORNER] = "This box is in a corner: it can never be pushed out, and"
        " it is not on a storage location.",
    [LOSS_WALL] = "This box is against a wall with no storage along it: it"
        " can never reach one.",
    [LOSS_DEAD_SQUARE] = "From this square, no push can ever bring this box"
        " to a storage location.",
    [LOSS_FROZEN] = "These boxes block each other: none of them can move"
        " again, and one is not on a storage location.",
    [LOSS_DIAGONAL] = "These boxes form a closed diagonal: the player can"
        " never get behind them, and they cannot all reach storage.",
    [LOSS_CORRAL] = "The player can no longer reach the marked area, and the"
        " boxes around it cannot all be pushed to storage.",
};

void loss_describe(const analysis_t *a, text_buffer_t *out)
{
    if (a->loss == LOSS_MATCHING)
        describe_group(a, out);
    else if (a->loss == LOSS_SEARCH)
        describe_search(a, out);
    else
        buffer_add(out, FIXED[a->loss]);
}
