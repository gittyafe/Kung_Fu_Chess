# KF Chess (C++ / WebAssembly)

[![CI](https://github.com/gittyafe/Kung_Fu_Chess/actions/workflows/ci.yml/badge.svg)](https://github.com/gittyafe/Kung_Fu_Chess/actions/workflows/ci.yml)

Real-time chess with no turns: every piece can move at any time, then rests before it can move again.
Two players can play on one computer, or online from two computers using a room code.

The whole game is written in modern C++: the engine, the rendering (raylib) and the game server logic.
It is compiled to WebAssembly and runs in the browser, and the same engine runs on the server.
It is a rewrite of an earlier Java version of the game.

> 🚧 Work in progress. Local two-player play works on the desktop and in the browser;
> online play is next. See [PLAN.md](PLAN.md) for the roadmap.

## How to play

- **Left click** a piece, then a square: the piece moves there (one second per square).
- **Right click** a piece: it jumps in place for a second, dodging any attacker that lands on it.
- After moving or jumping, a piece rests before it can act again.
- Each player may have one piece in the air at a time.
- Capture the enemy king to win. **M** mutes the sound.

## Stack

- **Core:** C++20, CMake, GoogleTest
- **Rendering and input:** raylib 6
- **Browser:** Emscripten (WebAssembly)
- **Hosting:** Cloudflare Workers (static assets); online rooms will use Durable Objects
- **CI:** GitHub Actions: build and test, build for the browser, deploy

## Layout

| Folder | What is in it |
|---|---|
| `core/` | The engine: board, move rules, real-time timers, game engine, text I/O. No graphics. |
| `game/` | The raylib game (desktop window or browser canvas). |
| `cli/` | `kfchess_cli`: plays a text script from stdin. |
| `tests/` | GoogleTest unit tests, mirroring `core/`. |
| `worker/` | Cloudflare Worker that serves the browser build. |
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
emcmake cmake -S . -B build/web -G Ninja
cmake --build build/web --target web_dist   # site in worker/public
cd worker && npm install && npm run dev     # http://localhost:8787
```
