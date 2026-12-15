#define _POSIX_C_SOURCE 200809L // I dont know why this is needed, but it wont compile otherwise

#include <kernel/startup/signalHandler.h>
#include <signal.h>
#include <unistd.h>
#include <stddef.h>


static volatile sig_atomic_t sigIntFlag   = 0;
static volatile sig_atomic_t sigTermFlag  = 0;
static volatile sig_atomic_t sigWinchFlag = 0;

static SignalCallback sigIntCallPtrs[MAX_SIGNAL_CALLBACKS]  = {0};
static size_t         sigIntCallCount                       = 0;

static SignalCallback sigTermCallPtrs[MAX_SIGNAL_CALLBACKS]  = {0};
static size_t         sigTermCallCount                       = 0;

static SignalCallback sigWinchCallPtrs[MAX_SIGNAL_CALLBACKS]  = {0};
static size_t         sigWinchCallCount                       = 0;

JUST_LOCAL void signalIntRegister(SignalCallback CALLBACK)
{
  JUST_ASSERT_DEBUG_MESSAGE(CALLBACK != NULL, "[SIGNAL HANDLER] : Cannot register a NULL CALLBACK");
  JUST_ASSERT_DEBUG_MESSAGE(sigIntCallCount < MAX_SIGNAL_CALLBACKS, "[SIGNAL HANDLER] : Increase MAX_SIGNAL_CALLBACKS, out of callback space");

  sigIntCallPtrs[sigIntCallCount++] = CALLBACK;
}

JUST_LOCAL void signalTermRegister(SignalCallback CALLBACK)
{
  JUST_ASSERT_DEBUG_MESSAGE(CALLBACK != NULL, "[SIGNAL HANDLER] : Cannot register a NULL CALLBACK");
  JUST_ASSERT_DEBUG_MESSAGE(sigTermCallCount < MAX_SIGNAL_CALLBACKS, "[SIGNAL HANDLER] : Increase MAX_SIGNAL_CALLBACKS, out of callback space");

  sigTermCallPtrs[sigTermCallCount++] = CALLBACK;
}

JUST_LOCAL void signalWinchRegister(SignalCallback CALLBACK)
{
  JUST_ASSERT_DEBUG_MESSAGE(CALLBACK != NULL, "[SIGNAL HANDLER] : Cannot register a NULL CALLBACK");
  JUST_ASSERT_DEBUG_MESSAGE(sigWinchCallCount < MAX_SIGNAL_CALLBACKS, "[SIGNAL HANDLER] : Increase MAX_SIGNAL_CALLBACKS, out of callback space");

  sigWinchCallPtrs[sigWinchCallCount++] = CALLBACK;
}

JUST_LOCAL void signalCatchAll(int32_t SIGNAL)
{
  switch (SIGNAL)
  {
    case SIGINT:
      sigIntFlag = 1;
      for (size_t i = 0; i < sigIntCallCount; ++i) { sigIntCallPtrs[i](); }
      sigIntFlag = 0;
      break;

    case SIGTERM:
      sigTermFlag = 1;
      for (size_t i = 0; i < sigTermCallCount; ++i) { sigTermCallPtrs[i](); }
      sigTermFlag = 0;
      break;

    case SIGWINCH:
      sigWinchFlag = 1;
      for (size_t i = 0; i < sigWinchCallCount; ++i) { sigWinchCallPtrs[i](); }
      sigWinchFlag = 0;
      break;

    default:
      JUST_LOG_ERROR("[SIGNAL HANDLER] : Unhandled signal : %d", SIGNAL);
      TODO_COMMENT("Handle more signals");
  }
}

JUST_LOCAL bool signalBootHandlers(void)
{
  struct sigaction sa;
  memset(&sa, 0, sizeof(sa));
  sa.sa_handler = signalCatchAll;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = SA_RESTART;

  if (sigaction(SIGINT, &sa, NULL) != 0)
  {
    JUST_ASSERT_MESSAGE(false, "[SIGNAL] : Failed to register SIGINT handler");
    return false;
  }

  if (sigaction(SIGTERM, &sa, NULL) != 0)
  {
    JUST_ASSERT_MESSAGE(false, "[SIGNAL] : Failed to register SIGTERM handler");
    return false;
  }

  if (sigaction(SIGWINCH, &sa, NULL) != 0)
  {
    JUST_ASSERT_MESSAGE(false, "[SIGNAL] : Failed to register SIGWINCH handler");
    return false;
  }

  return true;
}
