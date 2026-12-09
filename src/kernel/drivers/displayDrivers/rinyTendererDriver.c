#include <kernel/drivers/displayDriver.h>
#include <kernel/pluginManager.h>
#include <rinyTenderer/window.h>
#include <rinyTenderer/renderer/frame.h>
#include <stddef.h>

// - - - Function pointer types resolved from libRinyTenderer.so
typedef void      (*rinyTermInitFn)(void);
typedef void      (*rinyTermShutdownFn)(void);
typedef void      (*rinyTermUpdateSizeFn)(void);
typedef uint16_t  (*rinyTermGetWidthFn)(void);
typedef uint16_t  (*rinyTermGetHeightFn)(void);
typedef void      (*rinyFrameCreateAbsFn)(TerminalFrame*, TerminalPos, TerminalSize);
typedef void      (*rinyFrameDestroyFn)(TerminalFrame*);
typedef void      (*rinyFrameResizeFn)(TerminalFrame*);
typedef void      (*rinyFrameClearFn)(TerminalFrame*, TerminalColor);
typedef void      (*rinyFrameRenderFn)(TerminalFrame*);

typedef struct RinyDriverState 
{
  // - - - Data 
  PluginHandle          plugin;
  bool                  initialized;
  bool                  frameOpen;
  uint16_t              width;
  uint16_t              height;
  TerminalFrame         mainFrame;
  TerminalColor         clearColor;

  // - - - Function pointers 
  rinyTermInitFn        termInit;
  rinyTermShutdownFn    termShutdown;
  rinyTermUpdateSizeFn  termUpdateSize;
  rinyTermGetWidthFn    termGetWidth;
  rinyTermGetHeightFn   termGetHeight;
  rinyFrameCreateAbsFn  frameCreateAbs;
  rinyFrameDestroyFn    frameDestroy;
  rinyFrameResizeFn     frameResize;
  rinyFrameClearFn      frameClear;
  rinyFrameRenderFn     frameRender;
} RinyDriverState;

static RinyDriverState gRiny = {0};

static bool rinyDriverInit(const DisplayDriverConfig* CONFIG) 
{
  JUST_ASSERT_DEBUG_MESSAGE(gRiny.initialized == false, "[RINY TENDERER] : Cannot call init twice in a row");
  JUST_ASSERT_DEBUG_MESSAGE(CONFIG != NULL, "[RINY TENDERER] : Cannot initalize with NULL CONFIG");

#ifdef DEBUG
  const char* pluginPath = "bin/debug/plugins/libRinyTenderer.so";
#else
  const char* pluginPath = "bin/release/plugins/libRinyTenderer.so";
#endif 

  gRiny.plugin = pluginManagerRegisterPlugin(pluginPath);

  JUST_ASSERT_DEBUG_MESSAGE(gRiny.plugin != INVALID_PLUGIN_HANDLE, "[RINY TENDERER] : Failed to register plugin");
  JUST_ASSERT_DEBUG_MESSAGE(pluginManagerLoadPlugin(gRiny.plugin), "[RINY TENDERER] : Failed to load plugin");

  // - - -  Resolve symbols and verify non-NULL
  gRiny.termInit        = (rinyTermInitFn)pluginManagerGetSymbol(gRiny.plugin, "terminalInit");
  gRiny.termShutdown    = (rinyTermShutdownFn)pluginManagerGetSymbol(gRiny.plugin, "terminalShutdown");
  gRiny.termUpdateSize  = (rinyTermUpdateSizeFn)pluginManagerGetSymbol(gRiny.plugin, "terminalUpdateSize");
  gRiny.termGetWidth    = (rinyTermGetWidthFn)pluginManagerGetSymbol(gRiny.plugin, "terminalGetWidth");
  gRiny.termGetHeight   = (rinyTermGetHeightFn)pluginManagerGetSymbol(gRiny.plugin, "terminalGetHeight");
  gRiny.frameCreateAbs  = (rinyFrameCreateAbsFn)pluginManagerGetSymbol(gRiny.plugin, "frameCreateAbsolute");
  gRiny.frameDestroy    = (rinyFrameDestroyFn)pluginManagerGetSymbol(gRiny.plugin, "frameDestroy");
  gRiny.frameResize     = (rinyFrameResizeFn)pluginManagerGetSymbol(gRiny.plugin, "frameResize");
  gRiny.frameClear      = (rinyFrameClearFn)pluginManagerGetSymbol(gRiny.plugin, "frameClear");
  gRiny.frameRender     = (rinyFrameRenderFn)pluginManagerGetSymbol(gRiny.plugin, "frameRender");

    if (!gRiny.termInit       || 
        !gRiny.termShutdown   || 
        !gRiny.termGetWidth   ||
        !gRiny.termGetHeight  || 
        !gRiny.frameCreateAbs || 
        !gRiny.frameDestroy   ||
        !gRiny.frameClear     || 
        !gRiny.frameRender) 
    { return false; }

    gRiny.termInit();
    if (gRiny.termUpdateSize) gRiny.termUpdateSize();

    uint16_t termW = gRiny.termGetWidth();
    uint16_t termH = gRiny.termGetHeight();
    gRiny.width  = (CONFIG->width > 0 && CONFIG->width <= termW) ? CONFIG->width : termW;
    gRiny.height = (CONFIG->height > 0 && CONFIG->height <= termH) ? CONFIG->height : termH;

    TerminalPos  pos  = {.x = 0.0f, .y = 0.0f};
    TerminalSize size = {.x = (float)gRiny.width, .y = (float)gRiny.height};
    gRiny.frameCreateAbs(&gRiny.mainFrame, pos, size);

    gRiny.initialized = true;
    return true;
}

static void rinyDriverBeginFrame(void) 
{
  if (!gRiny.initialized)   return;
  if (gRiny.termUpdateSize) gRiny.termUpdateSize();
  if (gRiny.frameResize)    gRiny.frameResize(&gRiny.mainFrame);

  gRiny.frameClear(&gRiny.mainFrame, gRiny.clearColor);
  gRiny.frameOpen = true;
}

static void rinyDriverEndFrame(void) 
{
  if (!gRiny.initialized || !gRiny.frameOpen) return;
  gRiny.frameRender(&gRiny.mainFrame);
  gRiny.frameOpen = false;
}

static uint16_t rinyDriverGetWidth(void) 
{
  return gRiny.initialized && gRiny.termGetWidth();
}

static uint16_t rinyDriverGetHeight(void) 
{
  return gRiny.initialized && gRiny.termGetHeight(); 
}

static void rinyDriverSetSize(uint16_t w, uint16_t h) 
{
  gRiny.width   = w;
  gRiny.height  = h;
  if (gRiny.initialized) 
  { gRiny.frameResize(&gRiny.mainFrame); }
}

static void rinyDriverSetFullscreen(bool fullscreen) 
{
  TODO;
}

static void rinyDriverShutdown(void) 
{
  if (!gRiny.initialized) return;
  gRiny.frameDestroy(&gRiny.mainFrame);
  gRiny.termShutdown();
  gRiny.initialized = false;
  gRiny.frameOpen   = false;
}

JUST_LOCAL void _rinyDriverBinder(DisplayDriverAPI* API)
{
  JUST_ASSERT_DEBUG(API != NULL);
  API->init           = rinyDriverInit;
  API->shutdown       = rinyDriverShutdown;
  API->setSize        = rinyDriverSetSize;
  API->getHeight      = rinyDriverGetHeight;
  API->getWidth       = rinyDriverGetWidth;
  API->setFullscreen  = rinyDriverSetFullscreen;
  API->beginFrame     = rinyDriverBeginFrame;
  API->endFrame       = rinyDriverEndFrame;
}
