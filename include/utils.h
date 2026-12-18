#pragma once

#include <stdio.h>

#define println(format, ...)            \
  do {                                  \
    printf(format "\n", ##__VA_ARGS__); \
  } while (0)

#if defined(__STDC_VERSION__) && (__STDC_VERSION__ <= 202311L)
#ifndef countof
#define countof(arr) \
  (_Generic(&(arr), typeof((arr)[0])(*)[sizeof(arr) / sizeof((arr)[0])]: (sizeof(arr) / sizeof((arr)[0]))))
#endif
#endif

void print_logo();