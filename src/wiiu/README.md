# Wii U backend (in progress)

- `main.c`: Wii U entry point (wut). Mirrors `src/switch/main.c`. Runs headless with the no-op renderer.
- `platform.c`: copy of `src/backends/noop.c` plus a header comment. Replace the body with GX2 output later.

Not compiled for Wii U yet. Needs devkitPro (devkitPPC + wut). The native build still works: `make BACKEND=noop`.
Still missing: file system (SD path), input (VPAD), audio (noop for now), and the GX2 renderer.
