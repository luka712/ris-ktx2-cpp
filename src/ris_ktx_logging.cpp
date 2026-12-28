#include "ris_ktx_logging.hpp"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>

static bool g_loggingEnabled = false;
static std::FILE* g_logFile = nullptr;
static std::mutex g_logMutex;
static std::once_flag g_envCheckFlag;

static void writeLogLine(const char* level, const char* fmt, va_list args)
{
	std::lock_guard<std::mutex> lock(g_logMutex);
	if (!g_loggingEnabled || g_logFile == nullptr || fmt == nullptr) return;
	std::fprintf(g_logFile, "[%s] ", level);
	std::vfprintf(g_logFile, fmt, args);
	std::fputc('\n', g_logFile);
	std::fflush(g_logFile);
}

API_EXPORT void ris_ktxTexture2_EnableLogging(const char* logFilePath)
{
	std::lock_guard<std::mutex> lock(g_logMutex);
	if (g_loggingEnabled) return;
#ifdef __EMSCRIPTEN__
	(void)logFilePath;
	g_logFile = stdout;
	g_loggingEnabled = true;
#else
	const char* path = logFilePath ? logFilePath : "ris_ktx2.log";
	g_logFile = std::fopen(path, "a");
	if (g_logFile != nullptr) {
		g_loggingEnabled = true;
	}
#endif
}

API_EXPORT uint32_t ris_ktxTexture2_IsLoggingEnabled(void)
{
	return g_loggingEnabled ? 1 : 0;
}

bool ris_ktxLogging_IsEnabled()
{
	return g_loggingEnabled;
}

void ris_ktxLogging_MaybeInitFromEnv()
{
	std::call_once(g_envCheckFlag, []() {
		const char* env = std::getenv("RIS_KTX2_ENABLE_LOGGING");
		if (env && std::strcmp(env, "1") == 0) {
			ris_ktxTexture2_EnableLogging(nullptr);
		}
	});
}

void ris_ktxLogError(const char* fmt, ...)
{
	if (!g_loggingEnabled) return;
	va_list args;
	va_start(args, fmt);
	writeLogLine("error", fmt, args);
	va_end(args);
}

void ris_ktxLogDebug(const char* fmt, ...)
{
	if (!g_loggingEnabled) return;
	va_list args;
	va_start(args, fmt);
	writeLogLine("debug", fmt, args);
	va_end(args);
}
