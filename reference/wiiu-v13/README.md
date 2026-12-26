# Reference: Wii U backend for the older Cinnamon runner (v1.3)

Copied from Project-Sunshine-Native/older-cinnamon, branch UNDERTALE-3DS, src/wiiu (commit f139a60).
This is the real, hardware-tested Wii U backend, but it targets the older runner interfaces
(renderer vtable has 46 function pointers; upstream cinnamon-runner has 85).
Use it as the reference when writing the GX2 backend for src/wiiu in the upstream runner.
License: see LICENSE-upstream (AGPL/GPL, Project Sunshine).
