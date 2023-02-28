import { createEngine, type Engine, type ModuleFactory } from "./engine";

const WASM_URL = new URL("../wasm/sokoban.wasm", import.meta.url);

/** Downloads the game (the glue and the .wasm file at once) and starts it. */
export async function loadEngine(): Promise<Engine> {
  const [module, response] = await Promise.all([import("../wasm/sokoban.mjs"), fetch(WASM_URL)]);
  if (!response.ok) throw new Error(`cannot download the game: HTTP ${response.status}`);
  return createEngine(module.default as ModuleFactory, await response.arrayBuffer());
}
