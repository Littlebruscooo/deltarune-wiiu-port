# Status

## Done
- Chapter 1 native test build (upstream cinnamon-runner) runs headless without crashing.
- Wii U entry point (`src/wiiu/main.c`) and headless platform layer (`src/wiiu/platform.c`).
- Wii U renderer: reference GX2 backend merged with stubs for the upstream vtable (`src/wiiu/wiiu_renderer.*`).
- Loop hook for the Wii U renderer (`WIIU` graphics option in `src/loop.c`).
- Reference copy of the older Wii U backend in `reference/wiiu-v13/`.

## Blocked
- Wii U build needs devkitPro (devkitPPC + wut). Not available from this sandbox on the Free plan.
- Nothing in `src/wiiu` has been compiled for Wii U yet.

## Next step
- Get the Wii U build compiling, then fix the errors it reports.

## Not done yet
- Input (VPAD), audio, file system wiring, Wii U Makefile/CMake build.
