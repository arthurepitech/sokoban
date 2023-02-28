# 1. When the game is lost

Status: accepted

## Context

The subject: "if none of the boxes can be moved anymore, he loses and the program must return
1". The rule needs a definition precise enough to test: which boxes count, whether the
player must be able to reach them, and what a box already on storage does.

## Decision

A box can be moved when the player can walk, without pushing anything, to the square on one
side of it while the square on the other side is free (floor or storage, no box). The game is
lost when it is not solved and no box can be moved. `game_can_push` walks from the player over
free squares and stops at the first push it finds.

- Boxes already on storage count like the others: one that can still move keeps the game going.
- Reachability matters: a player walled in by boxes it cannot push has lost, even if those
  boxes could move from the other side.
- Squares past the edge of the map or the end of a short line block like walls.

## Consequences

The rule is exact: once no push is possible, walking cannot change the reachable area, so the
warehouse can never change again. A game that is unwinnable but not frozen (a box in a corner
while another can still move) goes on, as the subject's wording says; the player resets. The
bonus build ends such games earlier, on a proof ([ADR 4](0004-losing-as-soon-as-it-is-proven.md)). A
property test compares `game_can_push` with trying every move from every reachable square on
<!-- figure:random-maps -->3,000<!-- /figure --> random maps.
