#pragma once

#include <justLibrary.h>
#include <stdint.h>

/// @brief : Every plugin has to declare this manifest
typedef struct enginePluginManifest
{
  const char* name;     ///< The name of the plugin 
  const char* author;   ///< The name of the author
  uint32_t    version;  ///< The version of the plugin
} PluginManifest;

/// @brief : A plugin id
typedef uint32_t PluginHandle;
#define INVALID_PLUGIN_HANDLE UINT32_MAX

/// @brief : What a plugin really is
typedef struct enginePlugin
{
  char            path[256];      ///< Where is this shared library (.so)
  PluginManifest  manifest;       ///< Plugin info
  void*           soHandle;       ///< Shared object handle 
} Plugin;

/// @brief : Initialize the plugin manager, begin accepting plugins
JUST_API void pluginManagerInit(void);

/// @brief : Shutdown the plugin manager, stop accepting plugins
JUST_API void pluginManagerShutdown(void);

/**
 * @brief ; Register a plugin
 * @param PATH : Where is this plugin (filepath, relative to CWD of the executable)
 * @param MANIFEST : The plugin manifest
 * @return : The handle of the plugin
 * @warning : Crashes on NULL path
*/
JUST_API PluginHandle pluginManagerRegisterPlugin(const char* PATH, PluginManifest MANIFEST);

/**
 * @brief : Loads a plugin, or if previously loaded reloads it. The .so is copied into a temporary directory, so the developer is free to rewrite the original .so while the engine is running, compile and call load again
 * @param HANDLE : PluginHandle you got when registering
 * @return : True if loaded, false otherwise
 */
JUST_API bool pluginManagerLoadPlugin(PluginHandle HANDLE);

/**
 * @brief : Get the plugins as an array
 * @return : A pointer to the plugins
 */
JUST_API Plugin* pluginManagerGetPlugins(void);

/**
 * @brief : get a specific plugin
 * @param HANDLE: The handle when the plugin was registered
 * @return : A pointer to the plugin, or NULL if not found
*/
JUST_API Plugin* pluginManagerGetPlugin(PluginHandle HANDLE);

/**
 * @brief : Search the plugin by its name
 * @param NAME : The name of the plugin
 * @warning : Nothing stops multiple plugins to have the same name, the first one found is returned.
 * @return : Pointer to the plugin, or NULL if not found
*/
JUST_API Plugin* pluginManagerGetPluginByName(const char* NAME);

/**
 * @brief : Find a symbol from the plugin, (functions)
 * @param HANDLE : The plugin handle
 * @param SYMBOL_NAME : The function name
 * @return : Function pointer if found, or NULL otherwise
*/
JUST_API void* pluginManagerGetSymbol(PluginHandle HANDLE, const char* SYMBOL_NAME);
