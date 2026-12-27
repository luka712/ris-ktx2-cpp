#pragma once

/**
 * @file logging.hpp
 * @brief C++ API for optional debug file logging in ris_ktx2.
 *
 * @note AI-generated documentation.
 */

#include "../macros.hpp"

namespace ris_ktx2 {

/**
 * @brief Explicitly enable debug logging to a file.
 *
 * Logging is disabled by default. It can also be enabled automatically by setting
 * the environment variable RIS_KTX2_ENABLE_LOGGING=1 before the first texture creation call.
 *
 * @param log_file_path Path to the log file, or nullptr to use "ris_ktx2.log".
 * @note AI-generated documentation.
 */
API_EXPORT void EnableLogging(const char* log_file_path = nullptr);

/**
 * @brief Check whether debug logging is currently enabled.
 *
 * @return True if logging is enabled, false otherwise.
 * @note AI-generated documentation.
 */
API_EXPORT bool IsLoggingEnabled();

/**
 * @brief Initialize logging from the RIS_KTX2_ENABLE_LOGGING environment variable once.
 *
 * Called automatically by texture creation factories.
 *
 * @note AI-generated documentation.
 */
API_EXPORT void MaybeInitLoggingFromEnv();

}  // namespace ris_ktx2
