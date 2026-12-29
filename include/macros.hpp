//
// Created by lukaa on 18.4.2026..
//
#pragma once

/**
 * @file macros.hpp
 * @brief API_EXPORT symbol visibility macro and small portability macros used by the public headers.
 *
 * @note AI-generated documentation.
 */

#include <string.h>

// Symbol visibility.
//  - RIS_KTX2_STATIC   : defined (publicly) when the library is built as a static library.
//  - RIS_KTX2_BUILDING : defined privately while building the shared library itself.
#ifndef API_EXPORT

#if defined(RIS_KTX2_STATIC) && (defined(_WIN32) || defined(_WIN64))
    #define API_EXPORT
#elif defined(_WIN32) || defined(_WIN64)
    #if defined(RIS_KTX2_BUILDING)
        #define API_EXPORT __declspec(dllexport)
    #else
        #define API_EXPORT __declspec(dllimport)
    #endif
#else
    // For Linux / macOS using GCC or Clang
    #define API_EXPORT __attribute__((visibility("default")))
#endif

#endif // API_EXPORT

#if defined(_WIN32)
    #define strdup _strdup
#endif

// Published Windows DLLs use the static CRT (/MT), so a consumer-owned FILE* is
// not valid inside the DLL. Shared-library consumers on Windows perform stdio
// themselves and cross the boundary with memory or a custom ktxStream.
#if defined(_WIN32) && !defined(RIS_KTX2_STATIC) && !defined(RIS_KTX2_BUILDING)
#define RIS_KTX2_WINDOWS_SHARED_CONSUMER 1
// MSVC applies class-level dllimport to every member, including inline ones.
// Export the other C++ methods individually so FILE* methods can run in the caller.
#define RIS_KTX2_CXX_CLASS
#define RIS_KTX2_CXX_API API_EXPORT
#else
#define RIS_KTX2_CXX_CLASS API_EXPORT
#define RIS_KTX2_CXX_API
#endif
