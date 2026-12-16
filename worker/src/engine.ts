// Loads the C++ room engine (server/src/RoomApi.cpp, compiled by Emscripten).
import wasmModule from "./wasm/kfchess_server.wasm";
import createModule from "./wasm/kfchess_server.mjs";

export interface Engine {
  newRoom(): number;
  freeRoom(room: number): void;
  join(room: number, create: boolean): number; // 0 white, 1 black, 2+ spectator, -1 refused (see joinError)
  joinError(): string; // why the last join was refused, as a message for the browser
  leave(room: number, peer: number): void;
  receive(room: number, peer: number, json: string): void;
  isEmpty(room: number): boolean; // no players left
  advance(room: number, ms: number): void;
  nextEventMs(room: number): number; // -1 when nothing is scheduled
  takeOutbox(room: number): string;
}

let engine: Promise<Engine> | undefined;

// One instance per isolate, shared by the rooms that run in it.
export function loadEngine(): Promise<Engine> {
  engine ??= createModule({
    // Workers can't fetch or compile code at run time: hand over the module Wrangler bundled.
    instantiateWasm(imports, done) {
      void WebAssembly.instantiate(wasmModule, imports).then(done);
      return {};
    },
  }).then((m) => ({
    newRoom: m.cwrap("kf_room_new", "number", []),
    freeRoom: m.cwrap("kf_room_free", null, ["number"]),
    join: m.cwrap("kf_room_join", "number", ["number", "boolean"]),
    joinError: m.cwrap("kf_join_error", "string", []),
    leave: m.cwrap("kf_room_leave", null, ["number", "number"]),
    receive: m.cwrap("kf_room_receive", null, ["number", "number", "string"]),
    isEmpty: ((isEmpty) => (room: number) => isEmpty(room) !== 0)(m.cwrap("kf_room_is_empty", "number", ["number"])),
    advance: m.cwrap("kf_room_advance", null, ["number", "number"]),
    nextEventMs: m.cwrap("kf_room_next_event_ms", "number", ["number"]),
    takeOutbox: m.cwrap("kf_room_take_outbox", "string", ["number"]),
  }) as Engine);
  return engine;
}
