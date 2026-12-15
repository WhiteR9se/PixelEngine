/**
 * @file : signal.h
 * @brief : Detects signals from the os
*/

#pragma once
#include <justLibrary.h>


typedef void (*SignalCallback) (void);

#define MAX_SIGNAL_CALLBACKS 1 ///< 16 custom functions that can run on a signal


/**
 * @brief : Register a function to be run when SIGWINCH is recieved (window resized)
 * @param CALLBACK : Pointer to the function to be run
 * @warn : Asserts if no more space for callbacks
*/
JUST_LOCAL void signalWinchRegister(SignalCallback CALLBACK);

/**
 * @brief : Register a function to be run when SIGINT is recieved (Cntrl + C, polite close)
 * @param CALLBACK : Pointer to the function to be run
 * @warn : Asserts if no more space for callbacks
*/
JUST_LOCAL void signalIntRegister(SignalCallback CALLBACK);


/**
 * @brief : Register a function to be run when SIGTERM is recieved (kill <pid> : last chance to shut cleanly)
 * @param CALLBACK : Pointer to the function to be run
 * @warn : Asserts if no more space for callbacks
*/
JUST_LOCAL void signalWinchRegister(SignalCallback CALLBACK);

/**
 * @brief : Handle all the signals
 * @param SIGNAL : The OS level signal
 */
JUST_LOCAL void signalCatchAll(int32_t SIGNAL);

/**
 * @brief : Registers all signal handlers with the OS
 * @return : True if signal handlers were accepted by OS, else crash without returning
 */
JUST_LOCAL bool signalBootHandlers(void);
