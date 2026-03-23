#ifndef __DEBUG_H__
#define __DEBUG_H__
#ifdef DEBUG
#include "colors.h"
#include <stdio.h>

#define debug(format, ...)                                                     \
  do {                                                                         \
    fprintf(stderr,                                                            \
            YELLOW BOLD "[DEBUG] " YELLOW RESET YELLOW "(%s:%d)" RESET         \
                        " : " format,                                          \
            __FILE__, __LINE__, ##__VA_ARGS__);                                \
  } while (0)

#define do_debug(action) action
#else
#define debug(format, ...)
#define do_debug(action)
#endif
#endif // __DEBUG_H__
