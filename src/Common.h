#ifndef SH_CONTROLLER_COMMON_H
#define SH_CONTROLLER_COMMON_H

#ifdef SH_CONTROLLER_PRODUCTION

#define DEBUG_PRINT(str)

#else

#include "Hid.h"
#define DEBUG_PRINT(str) DebugPrint(str);

#endif // SH_CONTROLLER_PRODUCTION

#endif // SH_CONTROLLER_COMMON_H