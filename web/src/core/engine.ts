import { lossOf, mapErrorOf, markOf, tileOf, type LossKind, type MapError, type Mark, type Tile } from "./model";

/**
 * The C game, compiled to WebAssembly (web/platform/api.c), in its bonus build: the analysis
 * of bonus/ judges every move. Every rule lives there: this module only passes keys in and
 * reads back the screen, the counters and the verdict.
 */

/** The functions api.c exports, as Emscripten names them. */
interface SokobanModule {
  HEAPU8: Uint8Array;
  HEAPU32: Uint32Array;
  UTF8ToString(pointer: number): string;
  _malloc(size: number): number;
  _free(pointer: number): void;
  _sokoban_check(name: number, text: number, length: number): number;
  _sokoban_load(name: number, text: number, length: number): number;
  _sokoban_message(): number;
  _sokoban_error(): number;
  _sokoban_error_line(): number;
  _sokoban_error_column(): number;
  _sokoban_unload(): void;
  _sokoban_resize(lines: number, cols: number): number;
  _sokoban_key(key: number): number;
  _sokoban_undo(): number;
  _sokoban_status(): number;
  _sokoban_loss(): number;
  _sokoban_reason(): number;
  _sokoban_nodes(): number;
  _sokoban_exit_status(): number;
  _sokoban_moves(): number;
  _sokoban_pushes(): number;
  _sokoban_boxes(): number;
  _sokoban_stored(): number;
  _sokoban_width(): number;
  _sokoban_height(): number;
  _sokoban_fits(): number;
  _sokoban_can_undo(): number;
  _sokoban_ground(y: number, x: number): number;
  _sokoban_mark(y: number, x: number): number;
  _sokoban_screen(): number;
  _sokoban_lines(): number;
  _sokoban_cols(): number;
}

export type ModuleFactory = (options: { wasmBinary: ArrayBuffer | Uint8Array }) => Promise<SokobanModule>;

/** Key codes of ncurses (web/platform/curses.h), which play_key reads. */
const KEYS = { up: 0o403, down: 0o402, left: 0o404, right: 0o405, resize: 0o632, space: 32 } as const;
export type Direction = "up" | "down" | "left" | "right";

/** play_event_t of include/play.h, in order. */
const EVENTS = ["nothing", "blocked", "walked", "pushed", "reset", "redrawn", "quit"] as const;
export type PlayEvent = (typeof EVENTS)[number];

/** game_status_t of include/game.h, in order. */
const STATUSES = ["playing", "solved", "stuck"] as const;
type Status = (typeof STATUSES)[number];

const A_CHARTEXT = 0xff;
const A_BOLD = 0x200000;

export interface Cell {
  char: string;
  /** Bold: a box or the player standing on a storage location. */
  bold: boolean;
  ground: Tile;
  /** What a lost position points at here: a box it is about, or a square that explains it. */
  mark: Mark;
}

/** Why the game was lost, in the words of loss_describe. */
interface Loss {
  kind: LossKind;
  reason: string;
}

export interface Snapshot {
  lines: number;
  cols: number;
  /** False while the terminal is too small: the screen then holds the C message. */
  fits: boolean;
  cells: Cell[];
  moves: number;
  pushes: number;
  boxes: number;
  stored: number;
  width: number;
  height: number;
  status: Status;
  /** What my_sokoban_bonus would exit with: 0 solved, 1 stuck; null while it would still run. */
  exitStatus: number | null;
  canUndo: boolean;
  /** Set once the analysis proved the level lost: the game then ends with status 1. */
  loss: Loss | null;
  /** The positions the last check expanded. */
  nodes: number;
}

type LoadResult = { ok: true } | { ok: false; exitStatus: number; error: MapError; message: string };

export class Engine {
  private readonly encoder = new TextEncoder();

  constructor(private readonly module: SokobanModule) {}

  /** Copies BYTES into the module's memory, NUL terminated, for the duration of USE. */
  private withBytes<T>(bytes: Uint8Array, use: (pointer: number) => T): T {
    const pointer = this.module._malloc(bytes.length + 1);
    if (pointer === 0) throw new Error("the game ran out of memory");
    this.module.HEAPU8.set(bytes, pointer);
    this.module.HEAPU8[pointer + bytes.length] = 0;
    try {
      return use(pointer);
    } finally {
      this.module._free(pointer);
    }
  }

  private read(entry: "_sokoban_check" | "_sokoban_load", name: string, text: string): LoadResult {
    const bytes = this.encoder.encode(text);
    const status = this.withBytes(this.encoder.encode(name), (namePointer) =>
      this.withBytes(bytes, (textPointer) => this.module[entry](namePointer, textPointer, bytes.length)),
    );
    if (status === 0) return { ok: true };
    const m = this.module;
    return { ok: false, exitStatus: status, error: mapErrorOf(m._sokoban_error(), m._sokoban_error_line(), m._sokoban_error_column()), message: m.UTF8ToString(m._sokoban_message()) };
  }

  /** Reads TEXT as my_sokoban_bonus reads a map file named NAME, and plays it: same checks, same messages. */
  load(name: string, text: string): LoadResult {
    return this.read("_sokoban_load", name, text);
  }

  /** The same checks, leaving the game in play as it is. */
  check(name: string, text: string): LoadResult {
    return this.read("_sokoban_check", name, text);
  }

  /** The size of the terminal changed: the C code draws again, map or message. */
  resize(lines: number, cols: number): void {
    if (this.module._sokoban_resize(lines, cols) === 0) throw new Error("the game ran out of memory");
  }

  key(code: number): PlayEvent {
    return EVENTS[this.module._sokoban_key(code)] ?? "nothing";
  }

  move(direction: Direction): PlayEvent {
    return this.key(KEYS[direction]);
  }

  reset(): PlayEvent {
    return this.key(KEYS.space);
  }

  undo(): boolean {
    return this.module._sokoban_undo() === 1;
  }

  snapshot(): Snapshot {
    const m = this.module;
    const lines = m._sokoban_lines();
    const cols = m._sokoban_cols();
    const start = m._sokoban_screen() >>> 2;
    const screen = m.HEAPU32.subarray(start, start + lines * cols);
    const cells: Cell[] = [];
    for (let y = 0; y < lines; y++)
      for (let x = 0; x < cols; x++) {
        const value = screen[y * cols + x] ?? 32;
        cells.push({ char: String.fromCharCode(value & A_CHARTEXT), bold: (value & A_BOLD) !== 0, ground: tileOf(m._sokoban_ground(y, x)), mark: markOf(m._sokoban_mark(y, x)) });
      }
    const exitStatus = m._sokoban_exit_status();
    const kind = lossOf(m._sokoban_loss());
    return {
      lines,
      cols,
      fits: m._sokoban_fits() === 1,
      cells,
      moves: m._sokoban_moves(),
      pushes: m._sokoban_pushes(),
      boxes: m._sokoban_boxes(),
      stored: m._sokoban_stored(),
      width: m._sokoban_width(),
      height: m._sokoban_height(),
      status: STATUSES[m._sokoban_status()] ?? "playing",
      exitStatus: exitStatus < 0 ? null : exitStatus,
      canUndo: m._sokoban_can_undo() === 1,
      loss: kind === null ? null : { kind, reason: m.UTF8ToString(m._sokoban_reason()) },
      nodes: m._sokoban_nodes(),
    };
  }
}

/** Builds an engine from the Emscripten factory and the bytes of the .wasm file. */
export async function createEngine(factory: ModuleFactory, wasmBinary: ArrayBuffer | Uint8Array): Promise<Engine> {
  return new Engine(await factory({ wasmBinary }));
}
