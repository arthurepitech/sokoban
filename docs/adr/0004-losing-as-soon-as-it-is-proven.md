# 4. Losing as soon as it is proven

Status: accepted

## Context

The subject's rule ([ADR 1](0001-when-the-game-is-lost.md)) ends a game only once no box can
move. A level is often lost long before: a box pushed against a wall with no storage along
it can still slide, so the game goes on, but it can never be won. A player who does not see
it pushes on for nothing. Saying so early is only worth it if it is never wrong: a game
declared lost that could still be won would be worse than the subject's rule.

## Decision

Two rules, two binaries, one map reader and one set of rules underneath.

- `my_sokoban` keeps the subject's rule exactly: lost when no box can move.
- `my_sokoban_bonus` (`make bonus`) and the page add the analysis of `bonus/`: after every
  move, the position is judged, and the game ends with status 1 as soon as it is proven lost.
  The terminal prints the reason, then the last turn. The page stops the input, marks the
  boxes and squares involved, says why, and offers undo and restart.

The analysis gives one of three verdicts: solvable (a solution was found), lost (proven), or
open (not proven either way within the budget). Only "lost" ends a game. In order:

1. The subject's rule: no push left.
2. Positions on a solution found earlier are solvable, with no work, and a walk that does not
   change the area the player can reach keeps the last verdict.
3. Detectors, each sound, each naming the boxes and squares it is about:
   - dead squares: no push can bring a box from there to any storage location, the other
     boxes aside (a reverse pull search from every storage location, done once per map),
     named a corner, a wall without storage, or another dead square;
   - freeze: a box that can move along neither axis, recursively through the boxes that
     hold it, counting the box under test as a wall meanwhile; 2x2 blocks are one case of it;
   - matching: each box needs a storage location of its own among those it can still reach;
     when no one to one matching exists, the group that shares too few is shown.
4. Positions settled ahead of time: for the shipped levels, the few positions that one check
   cannot settle within its budget (the search would need more) are settled offline by the
   exhaustive walk of `make states` and shipped in `bonus/settled.c`, found by a fingerprint
   of the map. `make settle` writes the file, and CI checks that it is what the walk gives.
5. Corrals: an area the player cannot enter, fenced by boxes. The fencing boxes alone, every
   other box removed, go through the search below; removing boxes only makes a level easier,
   so when they cannot all be stored, the level is lost. This search is far smaller than the
   whole one, so it runs first, with an eighth of the budget, and proves most losses that no
   detector above sees, pointing at the boxes and the area. A corral fenced only by boxes
   touching at their corners is named a closed diagonal.
6. An exact search over the positions reachable by pushes (the player's area counting as
   one position), the most promising first, with a table of the positions seen, within what
   the corrals left of the budget. It cuts only
   positions already lost: a box on a dead square, frozen boxes off storage, or boxes that
   cannot each have a storage location of their own (the storage locations each square can
   reach are computed once per map, as bits). Finding a solved position, or one already
   proven solvable, proves the current one solvable; running out of positions proves it lost.

One check expands at most <!-- figure:budget -->1,000<!-- /figure --> positions, corrals and search together: a budget of
positions, not of time, since the subject authorizes no clock, and a count gives the same
verdict on every machine. The budget keeps every check
short in the page; the shipped levels lose nothing by it, since what it cannot settle was
settled ahead of time. When the search runs out of budget, nothing
is proven: the verdict is open and the game goes on. No loss is ever declared without a
proof.

## Consequences

The verdicts are tested against exact answers rather than against examples alone:

- `make states` (and its WebAssembly build, `make -C web states`) walks every position each
  shipped level can reach, works out exactly which can still be solved, and checks the
  verdict on each: a solvable position is never lost, an unsolvable one is lost within the
  budget of one move. The figures are kept in `bonus/levels/states.tsv`, and no check may
  take more than <!-- figure:limit-ms -->20<!-- /figure --> ms in WebAssembly, nor expand more positions than the
  budget. Of the positions of levels 13 and 14, <!-- figure:settled -->359<!-- /figure --> are settled ahead of time.
- A property test plays random walks on thousands of random small maps and compares every
  verdict with the complete solver of `tests/solver`.
- Each detector has fixtures where it fires and look-alike positions where it must not.

A map pasted on the page or given to the bonus binary can be larger than the shipped
levels; there, a position the budget cannot settle stays open, and the subject's rule still
ends the game once no box can move.
