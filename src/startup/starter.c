#include "kernel/drivers/displayDriver.h"
#include "kernel/ecs/world.h"
#include "kernel/pluginManager.h"
#include "kernel/startup/signalHandler.h"
#include <justLibrary.h>
#include <kernel/startup/starter.h>
#include <stdio.h>

JUST_API void engineStartup(const char* CONFIG_FILE_PATH)
{
  // - - - setup handler
  signalBootHandlers();
  signalIntRegister(engineShutdown);
  signalTermRegister(engineShutdown);

  // - - - read the config
  engineConfigRead(CONFIG_FILE_PATH);
  const EngineConfig* config = engineConfigGet();

  // - - - change to the log file
  FILE* logFile = fopen(config->logConfig.logFilePath, "w");
  JUST_ASSERT_DEBUG_MESSAGE(logFile != NULL, "[ENGINE] : Failed to open log file");
  justLogSetOutputStream(logFile);

  // - - - change memory allocations
  justMemorySetLimit(config->memoryConfig.ecsWorldMemoryBudget, "ECS");
  justMemorySetLimit(config->memoryConfig.pluginManagerMemoryBudget, "PLUGINS");
  
  // - - - start the plugins
  pluginManagerInit();
  displayDriverSetRinyTenderer();
  
  DisplayDriverConfig driverConfig = 
  {
    .title      = "Hello",
    .width      = 20,
    .height     = 20,
    .fullscreen = true
  };
  displayDriverGetAPI()->init(&driverConfig);

  // - - - start the ecs system
  ecsInit();

#ifdef DEBUG
  justMemoryCheckBounds();
#endif

  justMemoryLogUsage(true);
  JUST_LOG_INFO("[ENGINE] : Ready to go");
}


JUST_API void engineShutdown(void)
{
  engineConfigShutdown();
  ecsShutdown();
  displayDriverGetAPI()->shutdown();
  justMemoryLogUsage(true);
  justMemoryCheckBounds();
  pluginManagerShutdown();
}
