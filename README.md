# KF Chess (C++ / WebAssembly)

Real-time chess with no turns: every piece can move at any time, then rests before it can move again.
Two players can play on one computer, or online from two computers using a room code.

The whole game is written in modern C++: the engine, the rendering (raylib) and the game server logic.
It is compiled to WebAssembly and runs in the browser, and the same engine runs on the server.
It is a rewrite of an earlier Java version of the game.

> 🚧 Work in progress. See [PLAN.md](PLAN.md) for the roadmap.

## Planned stack

- **Core:** C++20, CMake, GoogleTest
- **Rendering and input:** raylib
- **Browser:** Emscripten (WebAssembly)
- **Hosting and online play:** Cloudflare Workers + Durable Objects
- **CI:** GitHub Actions
