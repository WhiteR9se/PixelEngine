/**
 * @brief : Display Driver API
*/

#include <justLibrary.h>
#include <kernel/drivers/displayDriver.h>

static DisplayDriverAPI api;

JUST_API bool displayDriverSetAPI(DisplayDriverBinder BINDING_FUNCTION)
{
  JUST_ASSERT_MESSAGE(BINDING_FUNCTION != NULL, "[DISPLAY] : Binding function cannot be NULL");

  BINDING_FUNCTION(&api);
  
  if (api.beginFrame == NULL)
  {
    JUST_LOG_FATAL("[DISPLAY] : Binding function returned no beginFrame");
    return false;
  }
  if (api.endFrame == NULL)
  {
    JUST_LOG_FATAL("[DISPLAY] : Binding function returned no endFrame");
    return false;
  }
  if (api.init == NULL)
  {
    JUST_LOG_FATAL("[DISPLAY] : Binding function returned no init");
    return false;
  }
  if (api.setFullscreen == NULL)
  {
    JUST_LOG_FATAL("[DISPLAY] : Binding function returned no setFullScreen");
    return false;
  }
  if (api.setSize == NULL)
  {
    JUST_LOG_FATAL("[DISPLAY] : Binding function returned no setSize");
    return false;
  }
  if (api.shutdown == NULL)
  {
    JUST_LOG_FATAL("[DISPLAY] : Binding function returned no shutdown");
    return false;
  }
  if (api.getHeight == NULL)
  {
    JUST_LOG_FATAL("[DISPLAY] : Binding function returned no getHeight");
    return false;
  }
  if (api.getWidth == NULL)
  {
    JUST_LOG_FATAL("[DISPLAY] : Binding function returned no getWidth");
    return false;
  }

  JUST_LOG_INFO("[DISPLAY] : Driver bound and ready");
  return true;
}

JUST_API bool displayDriverSetRinyTenderer(void)
{
  return displayDriverSetAPI(_rinyDriverBinder);
}
JUST_API const DisplayDriverAPI* displayDriverGetAPI(void)
{ 
  return &api; 
}
