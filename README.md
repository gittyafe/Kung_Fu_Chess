# KF Chess (C++ / WebAssembly)

[![CI](https://github.com/gittyafe/Kung_Fu_Chess/actions/workflows/ci.yml/badge.svg)](https://github.com/gittyafe/Kung_Fu_Chess/actions/workflows/ci.yml)

Real-time chess with no turns: every piece can move at any time, then rests before it can move again.
Two players can play on one computer, or online from two computers using a room code.

The whole game is written in modern C++: the engine, the rendering (raylib) and the game server logic.
It is compiled to WebAssembly and runs in the browser, and the same engine runs on the server.
It is a rewrite of an earlier Java version of the game.

**Play:** https://play.kf-chess.workers.dev (on one computer, or create a room and send the link).

> 🚧 Work in progress. See [PLAN.md](PLAN.md) for the roadmap.

## How to play

- **Left click** a piece, then a square: the piece moves there (one second per square).
- **Right click** a piece: it jumps in place for a second, dodging any attacker that lands on it.
- After moving or jumping, a piece rests before it can act again.
- Each player may have one piece in the air at a time.
- Capture the enemy king to win. **M** mutes the sound.
- Online, a player who drops out has 20 seconds to come back before losing.

## Stack

- **Core:** C++20, CMake, GoogleTest
- **Rendering and input:** raylib 6
- **Browser:** Emscripten (WebAssembly)
- **Hosting and online play:** Cloudflare Workers; one Durable Object per room runs the same C++ engine as WebAssembly
- **CI:** GitHub Actions: build and test, build for the browser, deploy

## How online play works

```
browser (C++ game, WASM)  --WebSocket /ws/K7QF-->  Worker  -->  Durable Object "K7QF"
                                                                 └─ OnlineRoom (C++, WASM)
```

- The room code picks the Durable Object, so both players reach the same one wherever they are.
- The server decides: moves are checked by the same C++ engine, and each player may move only their own pieces.
- The room sends a new state only when something changes; between updates the browser runs the timers forward itself.
- All the game logic (seats, rules, disconnects, rematches) is in C++ and unit-tested; the TypeScript only moves
  messages and time.

## Layout

| Folder | What is in it |
|---|---|
| `core/` | The engine: board, move rules, real-time timers, game engine, text I/O, and the online room and protocol. No graphics. |
| `game/` | The raylib game (desktop window or browser canvas). |
| `cli/` | `kfchess_cli`: plays a text script from stdin. |
| `server/` | The online room behind a C API, compiled to WebAssembly for the Worker. |
| `tests/` | GoogleTest unit tests, mirroring `core/`. |
| `worker/` | Cloudflare Worker: serves the game and routes `/ws/<room>` to a Durable Object (TypeScript). |
| `tools/` | `fetch-deps.ps1`: downloads dependencies when CMake can't. |

## Building

Native (tests and the desktop game):

```sh
cmake -S . -B build/native -G Ninja
cmake --build build/native
ctest --test-dir build/native
build/native/game/KFChess        # the game
```

Browser (needs [emsdk](https://emscripten.org/docs/getting_started/downloads.html)):

```sh
emcmake cmake -S . -B build/web -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/web --target web_dist   # site in worker/public, room engine in worker/src/wasm
cd worker && npm install && npm run dev     # http://localhost:8787
```
