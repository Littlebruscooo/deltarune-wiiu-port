# Deltarune Chapter 1 - Wii U port notes

## Status (2026-12-27)

- Base runner: upstream `Project-Sunshine-Native/cinnamon-runner` (copy at `/home/claude/wiiu-port`).
- Native Linux build works (`make`), and it runs Chapter 1 headless without crashing.
- `Blazer1009/Cinnamon-WiiU` (legacy v1.3) cannot run Chapter 1: its VM lacks the `method` type and newer value/reference handling. Loader fixes were made there, but this fork is not a usable base.
- Not done: a Wii U backend for the upstream runner. Nothing has been compiled for Wii U (no devkitPro in the sandbox).

## Backend interfaces to implement for Wii U

Copy the shape of `src/wii/` (libogc, Wii) and adapt the GX2/wut parts from `Cinnamon-WiiU/src/wiiu/`:

- `src/file_system.h`: `FileSystemVtable` (~25 functions: resolvePath, readFileText, readFileBinary, binaryOpen/Read/Seek, listDirectory, ...).
- `src/audio_system.h`: `AudioSystemVtable` (~40 functions: init, playSound, setSoundGain, groupLoad, createStream, playEncoded, ...).
- `src/renderer.h`: renderer vtable.
- `src/runner_gamepad.h`, `src/runner_keyboard.h`: input.
- `src/wii/main.c` shows the startup order to mirror.

## Build

- Needs devkitPro devkitPPC + wut, and the Wii U CMake wrapper (see `Cinnamon-WiiU/README.md` for the tested Docker command).
- Game files (`data.win`, audio, `gfx/atlas.bin`, etc.) are not in the repo; they are copied next to the `.rpx`.

## Test commands (native, no Wii U needed)

- `make -j8` in the upstream copy, then `./build/butterscotch --headless <path>/data.win`.
- Chapter 1 files come from the user's own copy (`chapter1_windows.zip`).
