// src/cpp/Logging.cpp
// Thin C++ layer wrapping ONLY the ris_ktx* C API.

#include "ris-ktx2/Logging.hpp"
#include "ris_ktx_logging.hpp"

namespace ris_ktx2
{

void enableLogging(const char* logFilePath)
{
	ris_ktxTexture2_EnableLogging(logFilePath);
}

bool isLoggingEnabled()
{
	return ris_ktxTexture2_IsLoggingEnabled() != 0;
}

void maybeInitLoggingFromEnv()
{
	ris_ktxLogging_MaybeInitFromEnv();
}

} // namespace ris_ktx2
