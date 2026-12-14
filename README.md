# KF Chess (C++ / WebAssembly)

Real-time chess with no turns: every piece can move at any time, then rests before it can move again.

The game core is written in modern C++, compiled to WebAssembly, and runs in the browser.
It is a rewrite of an earlier Java version of the game.

> 🚧 Work in progress. See [PLAN.md](PLAN.md) for the roadmap.

## Planned stack

- **Core:** C++20, CMake, GoogleTest
- **Browser:** Emscripten (WebAssembly), JavaScript, HTML Canvas
- **CI / hosting:** GitHub Actions, GitHub Pages
