#ifndef _BS_WIIU_RENDERER_H_
#define _BS_WIIU_RENDERER_H_

#include "common.h"
#include "renderer.h"

// A Wii U renderer. Currently a no-op skeleton (draws nothing); GX2 drawing is added function by function.
// 
Renderer* WiiURenderer_create(void);

#endif /* _BS_WIIU_RENDERER_H_ */
