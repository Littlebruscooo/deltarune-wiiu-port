// Wii U entry point for the Cinnamon runner (devkitPro + wut).
// Status: NOT YET COMPILED FOR WII U. Mirrors src/switch/main.c.
// Headless first milestone: the no-op renderer draws nothing, but the game logic runs.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include <whb/proc.h>

#include "loop.h"
#include "platformdefs.h"

// Game data lives on the SD card, next to the built .wuhb/.rpx.
// wut's newlib paths for the SD card look like this on Aroma-style setups.
#define WIIU_DATA_WIN_PATH "fs:/vol/external01/cinnamon/data.win"
#define WIIU_SAVE_FOLDER   "fs:/vol/external01/cinnamon"

int main(int argc, char *argv[]) {
    (void)argc;
    setbuf(stdout, NULL);
    setbuf(stderr, NULL);

    WHBProcInit();

    CommandLineArgs args = {0};
    args.exitAtFrame = -1;
#ifdef ENABLE_VM_TRACING
    args.traceBytecodeAfterFrame = 0;
#endif
    args.speedMultiplier = 1.0;
    args.fastForwardSpeed = 0.0;
    args.osType = OS_WINDOWS;
    args.profilerFramesBetween = 0;
    args.loadType = DATAWINLOADTYPE_LOAD_IN_MEMORY_AHEAD_OF_TIME;
    args.renderer = NOOP;            // headless milestone; swap to a GX2 renderer later
    args.headless = true;            // no window/video on this build yet
    args.dataWinPath = WIIU_DATA_WIN_PATH;
    args.saveFolder = WIIU_SAVE_FOLDER;

    int ret = loop(args, argv[0]);
    freeCommandLineArgs(&args);
    WHBProcShutdown();
    return ret;
}
