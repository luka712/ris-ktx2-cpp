// src/cpp/logging.cpp
// Thin C++ layer wrapping ONLY the ris_ktx* C API.

#include "ris-ktx2/logging.hpp"

#include "ris_ktx_logging.hpp"

namespace ris_ktx2 {

void EnableLogging(const char* log_file_path) { ris_ktxTexture2_EnableLogging(log_file_path); }

bool IsLoggingEnabled() { return ris_ktxTexture2_IsLoggingEnabled() != 0; }

void MaybeInitLoggingFromEnv() { ris_ktxLogging_MaybeInitFromEnv(); }

}  // namespace ris_ktx2
