// Wii U renderer skeleton. Copied from noop_renderer.c; GX2 drawing functions replace the no-op bodies.
#include "wiiu_renderer.h"

#include <whb/gfx.h>
#include <gx2/clear.h>

#include "common.h"
#include "renderer.h"
#include "vm_builtins.h"
#include "runner.h"
#include "data_win.h"
#include "utils.h"
#include "log.h"

#include <stdlib.h>
#include <string.h>

// ===[ WiiURenderer Struct ]===

typedef struct {
    Renderer base; // Must be first field for struct embedding

    // Minimal surface bookkeeping so surface_exists / get_width etc. behave sanely
    int32_t *surfaceWidths;
    int32_t *surfaceHeights;
    bool *surfaceExistsFlag;
    uint32_t surfaceCount;
    uint32_t surfaceCapacity;

    // GPU state shadows (returned by getters, mutated by setters)
    bool blendEnable;
    int32_t blendMode;
    BlendFactors blendFactors;
    bool alphaTestEnable;
    uint8_t alphaTestRef;
    bool colorWriteR, colorWriteG, colorWriteB, colorWriteA;
    bool fogEnable;
    uint32_t fogColor;
} WiiURenderer;

// Helpers
static void wiiuEnsureSurfaceCapacity(WiiURenderer *wiiu, uint32_t needed) {
    if (needed <= wiiu->surfaceCapacity) return;
    uint32_t newCap = wiiu->surfaceCapacity ? wiiu->surfaceCapacity * 2 : 16;
    while (newCap < needed) newCap *= 2;
    wiiu->surfaceWidths = (int32_t *)safeRealloc(wiiu->surfaceWidths, newCap * sizeof(int32_t));
    wiiu->surfaceHeights = (int32_t *)safeRealloc(wiiu->surfaceHeights, newCap * sizeof(int32_t));
    wiiu->surfaceExistsFlag = (bool *)safeRealloc(wiiu->surfaceExistsFlag, newCap * sizeof(bool));
    for (uint32_t i = wiiu->surfaceCapacity; i < newCap; i++) {
        wiiu->surfaceWidths[i] = 0;
        wiiu->surfaceHeights[i] = 0;
        wiiu->surfaceExistsFlag[i] = false;
    }
    wiiu->surfaceCapacity = newCap;
    if (needed > wiiu->surfaceCount) wiiu->surfaceCount = needed;
}

// ===[ Vtable stubs ]===

static void wiiuInit(Renderer *renderer, DataWin *dataWin) {
    renderer->dataWin = dataWin;
    Matrix4f world;
    Matrix4f_identity(&world);
    renderer->gmlMatrices[MATRIX_WORLD] = world;
    logInfo("No-op renderer initialized\n");
}

static void wiiuDestroy(Renderer *renderer) {
    VMBuiltins_resetD3D(renderer);
    WiiURenderer *wiiu = (WiiURenderer *)renderer;
    free(wiiu->surfaceWidths);
    free(wiiu->surfaceHeights);
    free(wiiu->surfaceExistsFlag);
    free(wiiu);
}

// Wii U frame loop via WHB helpers (libwhb). Matches the reference backend's calls.
static uint32_t g_clearColor = 0x000000;
static float g_clearAlpha = 1.0f;

static void wiiuBeginFrame(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t gameW, MAYBE_UNUSED int32_t gameH, MAYBE_UNUSED int32_t windowW, MAYBE_UNUSED int32_t windowH) {
    WHBGfxBeginRender();
    WHBGfxBeginRenderTV();
}
static void wiiuEndFrameInit(MAYBE_UNUSED Renderer *renderer) {
    WHBGfxFinishRenderTV();
}
static void wiiuEndFrameEnd(MAYBE_UNUSED Renderer *renderer) {
    WHBGfxFinishRender();
}
static void wiiuBeginView(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t viewX, MAYBE_UNUSED int32_t viewY, MAYBE_UNUSED int32_t viewW, MAYBE_UNUSED int32_t viewH, MAYBE_UNUSED int32_t portX, MAYBE_UNUSED int32_t portY, MAYBE_UNUSED int32_t portW, MAYBE_UNUSED int32_t portH, MAYBE_UNUSED float viewAngle) {}
static void wiiuEndView(MAYBE_UNUSED Renderer *renderer) {}
static void wiiuApplyProjection(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED const Matrix4f *viewMatrix, MAYBE_UNUSED const Matrix4f *projectionMatrix) {}
static void wiiuBeginGUI(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t guiW, MAYBE_UNUSED int32_t guiH, MAYBE_UNUSED int32_t portX, MAYBE_UNUSED int32_t portY, MAYBE_UNUSED int32_t portW, MAYBE_UNUSED int32_t portH, MAYBE_UNUSED int32_t targetSurfaceId) {}
static void wiiuSetGuiProjection(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t guiW, MAYBE_UNUSED int32_t guiH, MAYBE_UNUSED int32_t portW, MAYBE_UNUSED int32_t portH, MAYBE_UNUSED bool renderingToUserSurface) {}
static void wiiuEndGUI(MAYBE_UNUSED Renderer *renderer) {}

static void wiiuDrawSprite(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t tpagIndex, MAYBE_UNUSED float x, MAYBE_UNUSED float y, MAYBE_UNUSED float originX, MAYBE_UNUSED float originY, MAYBE_UNUSED float xscale, MAYBE_UNUSED float yscale, MAYBE_UNUSED float angleDeg, MAYBE_UNUSED uint32_t color, MAYBE_UNUSED float alpha) {}
static void wiiuDrawSpritePart(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t tpagIndex, MAYBE_UNUSED float srcOffX, MAYBE_UNUSED float srcOffY, MAYBE_UNUSED float srcW, MAYBE_UNUSED float srcH, MAYBE_UNUSED float x, MAYBE_UNUSED float y, MAYBE_UNUSED float xscale, MAYBE_UNUSED float yscale, MAYBE_UNUSED float angleDeg, MAYBE_UNUSED float pivotX, MAYBE_UNUSED float pivotY, MAYBE_UNUSED uint32_t color, MAYBE_UNUSED float alpha) {}
static void wiiuDrawSpritePartColor(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t tpagIndex, MAYBE_UNUSED float srcOffX, MAYBE_UNUSED float srcOffY, MAYBE_UNUSED float srcW, MAYBE_UNUSED float srcH, MAYBE_UNUSED float x, MAYBE_UNUSED float y, MAYBE_UNUSED float xscale, MAYBE_UNUSED float yscale, MAYBE_UNUSED float angleDeg, MAYBE_UNUSED float pivotX, MAYBE_UNUSED float pivotY, MAYBE_UNUSED uint32_t color1, MAYBE_UNUSED uint32_t color2, MAYBE_UNUSED uint32_t color3, MAYBE_UNUSED uint32_t color4, MAYBE_UNUSED float alpha) {}
static void wiiuDrawSpritePos(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t tpagIndex, MAYBE_UNUSED float x1, MAYBE_UNUSED float y1, MAYBE_UNUSED float x2, MAYBE_UNUSED float y2, MAYBE_UNUSED float x3, MAYBE_UNUSED float y3, MAYBE_UNUSED float x4, MAYBE_UNUSED float y4, MAYBE_UNUSED float alpha) {}
static void wiiuDrawRectangle(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED float x1, MAYBE_UNUSED float y1, MAYBE_UNUSED float x2, MAYBE_UNUSED float y2, MAYBE_UNUSED uint32_t color, MAYBE_UNUSED float alpha, MAYBE_UNUSED bool outline) {}
static void wiiuDrawRectangleColor(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED float x1, MAYBE_UNUSED float y1, MAYBE_UNUSED float x2, MAYBE_UNUSED float y2, MAYBE_UNUSED uint32_t color1, MAYBE_UNUSED uint32_t color2, MAYBE_UNUSED uint32_t color3, MAYBE_UNUSED uint32_t color4, MAYBE_UNUSED float alpha, MAYBE_UNUSED bool outline) {}
static void wiiuDrawLine(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED float x1, MAYBE_UNUSED float y1, MAYBE_UNUSED float x2, MAYBE_UNUSED float y2, MAYBE_UNUSED float width, MAYBE_UNUSED uint32_t color, MAYBE_UNUSED float alpha) {}
static void wiiuDrawLineColor(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED float x1, MAYBE_UNUSED float y1, MAYBE_UNUSED float x2, MAYBE_UNUSED float y2, MAYBE_UNUSED float width, MAYBE_UNUSED uint32_t color1, MAYBE_UNUSED uint32_t color2, MAYBE_UNUSED float alpha) {}
static void wiiuDrawTriangle(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED float x1, MAYBE_UNUSED float y1, MAYBE_UNUSED float x2, MAYBE_UNUSED float y2, MAYBE_UNUSED float x3, MAYBE_UNUSED float y3, MAYBE_UNUSED uint32_t color1, MAYBE_UNUSED uint32_t color2, MAYBE_UNUSED uint32_t color3, MAYBE_UNUSED float alpha, MAYBE_UNUSED bool outline) {}
static void wiiuDrawText(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED const char *text, MAYBE_UNUSED float x, MAYBE_UNUSED float y, MAYBE_UNUSED float xscale, MAYBE_UNUSED float yscale, MAYBE_UNUSED float angleDeg, MAYBE_UNUSED float lineSeparation) {}
static void wiiuDrawTextColor(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED const char *text, MAYBE_UNUSED float x, MAYBE_UNUSED float y, MAYBE_UNUSED float xscale, MAYBE_UNUSED float yscale, MAYBE_UNUSED float angleDeg, MAYBE_UNUSED int32_t c1, MAYBE_UNUSED int32_t c2, MAYBE_UNUSED int32_t c3, MAYBE_UNUSED int32_t c4, MAYBE_UNUSED float alpha, MAYBE_UNUSED float lineSeparation) {}
static void wiiuFlush(MAYBE_UNUSED Renderer *renderer) {}
static void wiiuClearScreen(MAYBE_UNUSED Renderer *renderer, uint32_t color, float alpha) {
    g_clearColor = color;
    g_clearAlpha = alpha;
    GX2ColorBuffer *tv = WHBGfxGetTVColourBuffer();
    GX2ClearColor(tv,
        ((color >> 16) & 0xFF) / 255.0f,
        ((color >> 8) & 0xFF) / 255.0f,
        (color & 0xFF) / 255.0f,
        alpha);
}

static int32_t wiiuCreateSpriteFromSurface(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t surfaceID, MAYBE_UNUSED int32_t x, MAYBE_UNUSED int32_t y, MAYBE_UNUSED int32_t w, MAYBE_UNUSED int32_t h, MAYBE_UNUSED bool removeback, MAYBE_UNUSED bool smooth, MAYBE_UNUSED int32_t xorig, MAYBE_UNUSED int32_t yorig) {
    return -1;
}
static void wiiuDeleteSprite(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t spriteIndex) {}

static BlendFactors wiiuGpuGetBlendFactors(Renderer *renderer) {
    WiiURenderer *wiiu = (WiiURenderer *)renderer;
    return wiiu->blendFactors;
}
static int32_t wiiuGpuGetBlendMode(Renderer *renderer) {
    WiiURenderer *wiiu = (WiiURenderer *)renderer;
    return wiiu->blendMode;
}
static void wiiuGpuSetBlendMode(Renderer *renderer, int32_t mode) {
    WiiURenderer *wiiu = (WiiURenderer *)renderer;
    wiiu->blendMode = mode;
}
static void wiiuGpuSetBlendModeExt(Renderer *renderer, int32_t sfactor, int32_t dfactor, int32_t sfactor_alpha, int32_t dfactor_alpha) {
    WiiURenderer *wiiu = (WiiURenderer *)renderer;
    wiiu->blendFactors.src = sfactor;
    wiiu->blendFactors.dst = dfactor;
    wiiu->blendFactors.srcAlpha = sfactor_alpha;
    wiiu->blendFactors.dstAlpha = dfactor_alpha;
}
static void wiiuGpuSetBlendEnable(Renderer *renderer, bool enable) {
    ((WiiURenderer *)renderer)->blendEnable = enable;
}
static void wiiuGpuSetAlphaTestEnable(Renderer *renderer, bool enable) {
    ((WiiURenderer *)renderer)->alphaTestEnable = enable;
}
static bool wiiuGpuGetAlphaTestEnable(Renderer *renderer) {
    return ((WiiURenderer *)renderer)->alphaTestEnable;
}
static void wiiuGpuSetAlphaTestRef(Renderer *renderer, uint8_t ref) {
    ((WiiURenderer *)renderer)->alphaTestRef = ref;
}
static void wiiuGpuSetColorWriteEnable(Renderer *renderer, bool red, bool green, bool blue, bool alpha) {
    WiiURenderer *wiiu = (WiiURenderer *)renderer;
    wiiu->colorWriteR = red;
    wiiu->colorWriteG = green;
    wiiu->colorWriteB = blue;
    wiiu->colorWriteA = alpha;
}
static void wiiuGpuGetColorWriteEnable(Renderer *renderer, bool *red, bool *green, bool *blue, bool *alpha) {
    WiiURenderer *wiiu = (WiiURenderer *)renderer;
    if (red) *red = wiiu->colorWriteR;
    if (green) *green = wiiu->colorWriteG;
    if (blue) *blue = wiiu->colorWriteB;
    if (alpha) *alpha = wiiu->colorWriteA;
}
static bool wiiuGpuGetBlendEnable(Renderer *renderer) {
    return ((WiiURenderer *)renderer)->blendEnable;
}
static void wiiuGpuSetFog(Renderer *renderer, bool enable, uint32_t color, float start, float end) {
    (void)start;
    (void)end;
    WiiURenderer *wiiu = (WiiURenderer *)renderer;
    wiiu->fogEnable = enable;
    wiiu->fogColor = color;
}
static void wiiuDrawTile(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED RoomTile *tile, MAYBE_UNUSED float offsetX, MAYBE_UNUSED float offsetY) {}
static void wiiuDrawSpriteTiled(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t tpagIndex, MAYBE_UNUSED float originX, MAYBE_UNUSED float originY, MAYBE_UNUSED float x, MAYBE_UNUSED float y, MAYBE_UNUSED float xscale, MAYBE_UNUSED float yscale, MAYBE_UNUSED bool tileX, MAYBE_UNUSED bool tileY, MAYBE_UNUSED float roomW, MAYBE_UNUSED float roomH, MAYBE_UNUSED uint32_t color, MAYBE_UNUSED float alpha) {}
static void wiiuPrimitiveBegin(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t kind) {}
static void wiiuPrimitiveBeginTexture(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t kind, MAYBE_UNUSED int32_t texture) {}
static void wiiuPrimitiveEnd(MAYBE_UNUSED Renderer *renderer) {}
static void wiiuDrawVertex(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED float x, MAYBE_UNUSED float y, MAYBE_UNUSED float z, MAYBE_UNUSED uint32_t colour, MAYBE_UNUSED float alpha, MAYBE_UNUSED float u, MAYBE_UNUSED float v) {}

static int32_t wiiuCreateSurface(Renderer *renderer, int32_t width, int32_t height) {
    WiiURenderer *wiiu = (WiiURenderer *)renderer;
    uint32_t id = wiiu->surfaceCount;
    wiiuEnsureSurfaceCapacity(wiiu, id + 1);
    wiiu->surfaceWidths[id] = width;
    wiiu->surfaceHeights[id] = height;
    wiiu->surfaceExistsFlag[id] = true;
    return (int32_t)id;
}
static bool wiiuSurfaceExists(Renderer *renderer, int32_t surfaceID) {
    WiiURenderer *wiiu = (WiiURenderer *)renderer;
    if (surfaceID < 0 || (uint32_t)surfaceID >= wiiu->surfaceCount) return false;
    return wiiu->surfaceExistsFlag[surfaceID];
}
static bool wiiuSetRenderTarget(MAYBE_UNUSED Renderer *renderer, int32_t surfaceID, MAYBE_UNUSED bool implicitApplicationSurface) {
    if (surfaceID == APPLICATION_SURFACE_ID || surfaceID == RENDER_TARGET_HOST_FRAMEBUFFER) return true;
    return wiiuSurfaceExists(renderer, surfaceID);
}
static int32_t wiiuEnsureApplicationSurface(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t width, MAYBE_UNUSED int32_t height) {
    return APPLICATION_SURFACE_ID;
}
static float wiiuGetSurfaceWidth(Renderer *renderer, int32_t surfaceID) {
    WiiURenderer *wiiu = (WiiURenderer *)renderer;
    if (surfaceID < 0 || (uint32_t)surfaceID >= wiiu->surfaceCount) return 0.0f;
    if (!wiiu->surfaceExistsFlag[surfaceID]) return 0.0f;
    return (float)wiiu->surfaceWidths[surfaceID];
}
static float wiiuGetSurfaceHeight(Renderer *renderer, int32_t surfaceID) {
    WiiURenderer *wiiu = (WiiURenderer *)renderer;
    if (surfaceID < 0 || (uint32_t)surfaceID >= wiiu->surfaceCount) return 0.0f;
    if (!wiiu->surfaceExistsFlag[surfaceID]) return 0.0f;
    return (float)wiiu->surfaceHeights[surfaceID];
}
static void wiiuDrawSurface(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t surfaceID, MAYBE_UNUSED int32_t srcLeft, MAYBE_UNUSED int32_t srcTop, MAYBE_UNUSED int32_t srcWidth, MAYBE_UNUSED int32_t srcHeight, MAYBE_UNUSED float x, MAYBE_UNUSED float y, MAYBE_UNUSED float xscale, MAYBE_UNUSED float yscale, MAYBE_UNUSED float angleDeg, MAYBE_UNUSED uint32_t color, MAYBE_UNUSED float alpha) {}
static void wiiuDrawSurfaceColor(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t surfaceID, MAYBE_UNUSED int32_t srcLeft, MAYBE_UNUSED int32_t srcTop, MAYBE_UNUSED int32_t srcWidth, MAYBE_UNUSED int32_t srcHeight, MAYBE_UNUSED float x, MAYBE_UNUSED float y, MAYBE_UNUSED float xscale, MAYBE_UNUSED float yscale, MAYBE_UNUSED float angleDeg, MAYBE_UNUSED uint32_t color1, MAYBE_UNUSED uint32_t color2, MAYBE_UNUSED uint32_t color3, MAYBE_UNUSED uint32_t color4, MAYBE_UNUSED float alpha) {}
static void wiiuDrawSurfaceTiled(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t surfaceID, MAYBE_UNUSED float x, MAYBE_UNUSED float y, MAYBE_UNUSED float xscale, MAYBE_UNUSED float yscale, MAYBE_UNUSED float roomW, MAYBE_UNUSED float roomH, MAYBE_UNUSED uint32_t color, MAYBE_UNUSED float alpha) {}
static void wiiuSurfaceResize(Renderer *renderer, int32_t surfaceID, int32_t width, int32_t height) {
    WiiURenderer *wiiu = (WiiURenderer *)renderer;
    if (surfaceID < 0 || (uint32_t)surfaceID >= wiiu->surfaceCount) return;
    if (!wiiu->surfaceExistsFlag[surfaceID]) return;
    wiiu->surfaceWidths[surfaceID] = width;
    wiiu->surfaceHeights[surfaceID] = height;
}
static void wiiuSurfaceFree(Renderer *renderer, int32_t surfaceID) {
    WiiURenderer *wiiu = (WiiURenderer *)renderer;
    if (surfaceID < 0 || (uint32_t)surfaceID >= wiiu->surfaceCount) return;
    wiiu->surfaceExistsFlag[surfaceID] = false;
    wiiu->surfaceWidths[surfaceID] = 0;
    wiiu->surfaceHeights[surfaceID] = 0;
}
static void wiiuSurfaceCopy(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t destSurfaceID, MAYBE_UNUSED int32_t destX, MAYBE_UNUSED int32_t destY, MAYBE_UNUSED int32_t srcSurfaceID, MAYBE_UNUSED int32_t srcX, MAYBE_UNUSED int32_t srcY, MAYBE_UNUSED int32_t srcW, MAYBE_UNUSED int32_t srcH, MAYBE_UNUSED bool part) {}
static bool wiiuSurfaceGetPixels(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t surfaceID, MAYBE_UNUSED uint8_t *outRGBA) {
    return false;
}
static void wiiuDrawTiledPart(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t tpagIndex, MAYBE_UNUSED int32_t srcX, MAYBE_UNUSED int32_t srcY, MAYBE_UNUSED int32_t srcW, MAYBE_UNUSED int32_t srcH, MAYBE_UNUSED float dstX, MAYBE_UNUSED float dstY, MAYBE_UNUSED float dstW, MAYBE_UNUSED float dstH, MAYBE_UNUSED uint32_t color, MAYBE_UNUSED float alpha) {}

static void wiiuGpuSetShader(Renderer *renderer, int32_t shaderIndex) {
    renderer->currentShader = shaderIndex;
}
static void wiiuGpuResetShader(Renderer *renderer) {
    renderer->currentShader = -1;
}
static int32_t wiiuShaderGetUniform(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t shaderIndex, MAYBE_UNUSED char *uniform) {
    return -1;
}
static int32_t wiiuShaderGetSamplerIndex(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t shaderIndex, MAYBE_UNUSED char *uniform) {
    return -1;
}
static void wiiuShaderSetUniformF(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t handle, MAYBE_UNUSED int32_t count, MAYBE_UNUSED float v1, MAYBE_UNUSED float v2, MAYBE_UNUSED float v3, MAYBE_UNUSED float v4) {}
static void wiiuShaderSetUniformFArray(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t handle, MAYBE_UNUSED float *values, MAYBE_UNUSED uint32_t count) {}
static void wiiuShaderSetUniformI(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t handle, MAYBE_UNUSED int32_t count, MAYBE_UNUSED int32_t v1, MAYBE_UNUSED int32_t v2, MAYBE_UNUSED int32_t v3, MAYBE_UNUSED int32_t v4) {}
static uint32_t wiiuSpriteGetTexture(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t tpagIndex) {
    return 0;
}
static uint32_t wiiuSurfaceGetTexture(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t surfaceID) {
    return 0;
}
static float wiiuTextureGetTexelWidth(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED uint32_t texID) {
    return 1.0f;
}
static float wiiuTextureGetTexelHeight(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED uint32_t texID) {
    return 1.0f;
}
static bool wiiuTextureGetUVs(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED uint32_t texID, MAYBE_UNUSED float *outUVs) {
    return false;
}
static void wiiuTextureSetStage(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t slot, MAYBE_UNUSED uint32_t texID) {}
static bool wiiuShaderIsCompiled(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED int32_t shader) {
    return false;
}
static bool wiiuShadersSupported(void) {
    return false;
}
static void wiiuSetMatrix(Renderer *renderer, int32_t matrixType, Matrix4f matrix) {
    if (matrixType >= 0 && matrixType < MATRICES_MAX) renderer->gmlMatrices[matrixType] = matrix;
}
static void wiiuGpuSetTexFilter(MAYBE_UNUSED Renderer *renderer, MAYBE_UNUSED bool enable) {}

static RendererVtable wiiuVtable;

Renderer* WiiURenderer_create(void) {
    WiiURenderer *wiiu = (WiiURenderer *)safeCalloc(1, sizeof(WiiURenderer));
    wiiu->base.vtable = &wiiuVtable;
    wiiuVtable.init = wiiuInit;
    wiiuVtable.destroy = wiiuDestroy;
    wiiuVtable.beginFrame = wiiuBeginFrame;
    wiiuVtable.endFrameInit = wiiuEndFrameInit;
    wiiuVtable.endFrameEnd = wiiuEndFrameEnd;
    wiiuVtable.beginView = wiiuBeginView;
    wiiuVtable.endView = wiiuEndView;
    wiiuVtable.applyProjection = wiiuApplyProjection;
    wiiuVtable.beginGUI = wiiuBeginGUI;
    wiiuVtable.setGuiProjection = wiiuSetGuiProjection;
    wiiuVtable.endGUI = wiiuEndGUI;
    wiiuVtable.drawSprite = wiiuDrawSprite;
    wiiuVtable.drawSpritePart = wiiuDrawSpritePart;
    wiiuVtable.drawSpritePartColor = wiiuDrawSpritePartColor;
    wiiuVtable.drawSpritePos = wiiuDrawSpritePos;
    wiiuVtable.drawRectangle = wiiuDrawRectangle;
    wiiuVtable.drawRectangleColor = wiiuDrawRectangleColor;
    wiiuVtable.drawLine = wiiuDrawLine;
    wiiuVtable.drawTriangle = wiiuDrawTriangle;
    wiiuVtable.drawLineColor = wiiuDrawLineColor;
    wiiuVtable.drawText = wiiuDrawText;
    wiiuVtable.drawTextColor = wiiuDrawTextColor;
    wiiuVtable.flush = wiiuFlush;
    wiiuVtable.clearScreen = wiiuClearScreen;
    wiiuVtable.createSpriteFromSurface = wiiuCreateSpriteFromSurface;
    wiiuVtable.deleteSprite = wiiuDeleteSprite;
    wiiuVtable.gpuGetBlendFactors = wiiuGpuGetBlendFactors;
    wiiuVtable.gpuGetBlendMode = wiiuGpuGetBlendMode;
    wiiuVtable.gpuSetBlendMode = wiiuGpuSetBlendMode;
    wiiuVtable.gpuSetBlendModeExt = wiiuGpuSetBlendModeExt;
    wiiuVtable.gpuSetBlendEnable = wiiuGpuSetBlendEnable;
    wiiuVtable.gpuSetAlphaTestEnable = wiiuGpuSetAlphaTestEnable;
    wiiuVtable.gpuGetAlphaTestEnable = wiiuGpuGetAlphaTestEnable;
    wiiuVtable.gpuSetAlphaTestRef = wiiuGpuSetAlphaTestRef;
    wiiuVtable.gpuSetColorWriteEnable = wiiuGpuSetColorWriteEnable;
    wiiuVtable.gpuGetColorWriteEnable = wiiuGpuGetColorWriteEnable;
    wiiuVtable.gpuGetBlendEnable = wiiuGpuGetBlendEnable;
    wiiuVtable.gpuSetTexFilter = wiiuGpuSetTexFilter;
    wiiuVtable.gpuSetFog = wiiuGpuSetFog;
    wiiuVtable.drawTile = wiiuDrawTile;
    wiiuVtable.drawSpriteTiled = wiiuDrawSpriteTiled;
    wiiuVtable.primitiveBegin = wiiuPrimitiveBegin;
    wiiuVtable.primitiveBeginTexture = wiiuPrimitiveBeginTexture;
    wiiuVtable.primitiveEnd = wiiuPrimitiveEnd;
    wiiuVtable.drawVertex = wiiuDrawVertex;
    wiiuVtable.createSurface = wiiuCreateSurface;
    wiiuVtable.surfaceExists = wiiuSurfaceExists;
    wiiuVtable.setRenderTarget = wiiuSetRenderTarget;
    wiiuVtable.ensureApplicationSurface = wiiuEnsureApplicationSurface;
    wiiuVtable.getSurfaceWidth = wiiuGetSurfaceWidth;
    wiiuVtable.getSurfaceHeight = wiiuGetSurfaceHeight;
    wiiuVtable.drawSurface = wiiuDrawSurface;
    wiiuVtable.drawSurfaceColor = wiiuDrawSurfaceColor;
    wiiuVtable.drawSurfaceTiled = wiiuDrawSurfaceTiled;
    wiiuVtable.surfaceResize = wiiuSurfaceResize;
    wiiuVtable.surfaceFree = wiiuSurfaceFree;
    wiiuVtable.surfaceCopy = wiiuSurfaceCopy;
    wiiuVtable.surfaceGetPixels = wiiuSurfaceGetPixels;
    wiiuVtable.drawTiledPart = wiiuDrawTiledPart;
    wiiuVtable.gpuSetShader = wiiuGpuSetShader;
    wiiuVtable.gpuResetShader = wiiuGpuResetShader;
    wiiuVtable.shaderGetUniform = wiiuShaderGetUniform;
    wiiuVtable.shaderGetSamplerIndex = wiiuShaderGetSamplerIndex;
    wiiuVtable.shaderSetUniformF = wiiuShaderSetUniformF;
    wiiuVtable.shaderSetUniformFArray = wiiuShaderSetUniformFArray;
    wiiuVtable.shaderSetUniformI = wiiuShaderSetUniformI;
    wiiuVtable.spriteGetTexture = wiiuSpriteGetTexture;
    wiiuVtable.surfaceGetTexture = wiiuSurfaceGetTexture;
    wiiuVtable.textureGetTexelWidth = wiiuTextureGetTexelWidth;
    wiiuVtable.textureGetTexelHeight = wiiuTextureGetTexelHeight;
    wiiuVtable.textureGetUVs = wiiuTextureGetUVs;
    wiiuVtable.textureSetStage = wiiuTextureSetStage;
    wiiuVtable.shaderIsCompiled = wiiuShaderIsCompiled;
    wiiuVtable.shadersSupported = wiiuShadersSupported;
    wiiuVtable.setMatrix = wiiuSetMatrix;
    wiiu->base.drawColor = 0xFFFFFF;
    wiiu->base.drawAlpha = 1.0f;
    wiiu->base.drawFont = -1;
    wiiu->base.drawHalign = 0;
    wiiu->base.drawValign = 0;
    wiiu->base.circlePrecision = 24;
    wiiu->base.currentShader = -1;
    Matrix4f_identity(&wiiu->base.gmlMatrices[MATRIX_WORLD]);
    wiiu->blendEnable = true;
    wiiu->blendMode = bm_normal;
    wiiu->blendFactors.src = bm_src_alpha;
    wiiu->blendFactors.dst = bm_inv_src_alpha;
    wiiu->blendFactors.srcAlpha = bm_src_alpha;
    wiiu->blendFactors.dstAlpha = bm_inv_src_alpha;
    wiiu->alphaTestEnable = false;
    wiiu->alphaTestRef = 0;
    wiiu->colorWriteR = wiiu->colorWriteG = wiiu->colorWriteB = wiiu->colorWriteA = true;
    wiiu->fogEnable = false;
    wiiu->fogColor = 0;
    wiiu->base.currentShader = -1;
    return (Renderer *)wiiu;
}
