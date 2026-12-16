#include <kernel/startup/starter.h>

int main(int argc, char** argv)
{
  JUST_LOG_TRACE(argv[1]);
  engineStartup(argv[1]);

  JUST_LOG_TRACE("ENGINE RUNNING");

  engineShutdown();
}
