/**
 * @file : displayDriver.h 
 * @brief : Display Driver plugin interface that any display driver has to implement
*/

#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <kernel/pluginManager.h>
#include <justLibrary.h>

/// @brief : What the driver needs to make a window
typedef struct DisplayDriverConfig
{
  const char* title;        ///< The title of the window
  uint16_t    width;        ///< The width of the window
  uint16_t    height;       ///< The height of the window
  bool        fullscreen;   ///< Whether or not to fullscreen
} DisplayDriverConfig;

/// @brief : What a display driver is
typedef struct DisplayDriverAPI
{
  bool (*init)          (const DisplayDriverConfig* CONFIG);  ///< create the window
  void (*shutdown)      (void);                               ///< destroy the window
  void (*setSize)       (uint16_t WIDTH, uint16_t HEIGHT);    ///< set the window size
  uint16_t (*getHeight) (void);                               ///< gets the height 
  uint16_t (*getWidth) (void);                               ///< gets the width 
  void (*setFullscreen) (bool FULLSCREEN);                    ///< set the window to fullscreen
  void (*beginFrame)    (void);                               ///< start of the frame call
  void (*endFrame)      (void);                               ///< end of the frame call
} DisplayDriverAPI;

/**
 * @brief : bind's display driver
 * @warning : Assumes that this registers the plugin and loads it, and maps to the global display driver 
*/
typedef void (*DisplayDriverBinder) (DisplayDriverAPI* API);

/**
 * @brief : Set the display driver API
 * @param BINDING_FUNCTION : The function that takes a plugin and 
 * binds it, it takes a PluginHandle first
 * @warning : BINDING_FUNCTION is needed only once
 * @param : 
*/
JUST_API bool displayDriverSetAPI(DisplayDriverBinder BINDING_FUNCTION);

JUST_LOCAL void _rinyDriverBinder(DisplayDriverAPI* API);

JUST_API bool displayDriverSetRinyTenderer(void);

/**
 * @brief : Get the display driver, once set
 * @warning : returns a driver with garbage if not set
 */
JUST_API const DisplayDriverAPI* displayDriverGetAPI(void);
