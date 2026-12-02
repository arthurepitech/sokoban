import type { Direction, PlayEvent, Snapshot } from "./engine";

/** What a screen reader hears after a key: the move, then the state of the game. */
export function announce(event: PlayEvent, direction: Direction | null, state: Snapshot): string {
  const where = direction === null ? "" : ` ${direction}`;
  const stored = `${state.stored} of ${state.boxes} ${state.boxes === 1 ? "box" : "boxes"} on storage.`;
  switch (event) {
    case "walked":
      return `Moved${where}.${ending(state)}`;
    case "pushed":
      return `Pushed a box${where}. ${stored}${ending(state)}`;
    case "blocked":
      return `Blocked${where}.`;
    case "reset":
      return `Reset. ${stored}`;
    case "nothing":
      return state.fits ? "" : "The board is too small for the map: zoom out.";
    default:
      return "";
  }
}

function ending(state: Snapshot): string {
  if (state.status === "solved") return ` Solved in ${state.moves} ${state.moves === 1 ? "move" : "moves"}: my_sokoban_bonus exits with status 0.`;
  if (state.loss !== null) return ` Lost: ${state.loss.reason} my_sokoban_bonus exits with status 1.`;
  if (state.status === "stuck") return " No box can move any more: my_sokoban_bonus exits with status 1.";
  return "";
}
