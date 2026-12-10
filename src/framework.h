#ifndef SHA256SUM_FRAMEWORK_H_
#define SHA256SUM_FRAMEWORK_H_

// System/stdlib includes

#include "version.h"

// Use std::min / std::max, instead of the Win32-specific MIN/MAX.
#ifndef NOMINMAX
 #define NOMINMAX
#endif

// The program sources are C and the tests are C++, so this header has to work
// in both.
#ifdef __cplusplus
inline constexpr bool is_debug =
#if defined(DEBUG) || defined(_DEBUG)
    true;
#else
    false;
#endif // DEBUG || _DEBUG
#else
enum
{
#if defined(DEBUG) || defined(_DEBUG)
    is_debug = 1
#else
    is_debug = 0
#endif // DEBUG || _DEBUG
};
#endif // __cplusplus

#include <windows.h>
#include <strsafe.h>
#include <shlwapi.h>

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#ifdef __cplusplus
#include <string>
#include <iostream>
#endif // __cplusplus

#endif // SHA256SUM_FRAMEWORK_H_
