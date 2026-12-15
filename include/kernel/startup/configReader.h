/**
 * @file : configReader.h
 * @brief : Reads the game engine config and loads it
 * @note : Sample config file:

  [LOG]
  log_file = "run.log"

  [MEMORY]
  plugin_manager_budget = 1MB
  ecs_world_budget = 64MB

  [DISPLAY]
  driver_name = "rinyTenderer"
  driver_path = "bin/debug/plugins/libRinyTenderer.so"
*/
#include <justLibrary.h>

/// @brief : the log config
typedef struct logConfig
{
  const char* logFilePath;    ///< Where is the log file, relative
} LogConfig;

/// @brief : Config for memory limits
typedef struct memoryConfig
{
  size_t pluginManagerMemoryBudget; ///< How much memory at max for plugin manager 
  size_t ecsWorldMemoryBudget;      ///< How much memory at max for ecs
} MemoryConfig;

/// @brief : Display Driver Config
typedef struct displayConfig
{
  const char* displayDriverPath; ///< Where is the display driver, relative
} DisplayConfig;

/// @brief : The overall config
typedef struct engineConfig
{
  LogConfig     logConfig;     ///< The log config
  MemoryConfig  memoryConfig;  ///< The memory config 
  DisplayConfig displayConfig; ///< The display config
} EngineConfig;

JUST_API   const EngineConfig* engineConfigGet(void);
JUST_LOCAL void                engineConfigRead(const char* CONFIG_FILE_PATH);
JUST_LOCAL void                engineConfigShutdown(void);
