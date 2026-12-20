#pragma once

/**
 * @file KtxErrorCode.hpp
 * @brief ris_ktx2::KtxErrorCode, the C++ counterpart of libktx's KTX_error_code.
 */

#include <stdint.h>

namespace ris_ktx2 {

/** @brief Result code of the C++ API. Values match libktx's KTX_error_code (ktx_error_code_e). */
enum class KtxErrorCode : uint32_t
{
    /** KTX_SUCCESS. */
    SUCCESS = 0,
    /** KTX_FILE_DATA_ERROR. */
    FILE_DATA_ERROR = 1,
    /** KTX_FILE_ISPIPE. */
    FILE_IS_PIPE = 2,
    /** KTX_FILE_OPEN_FAILED. */
    FILE_OPEN_FAILED = 3,
    /** KTX_FILE_OVERFLOW. */
    FILE_OVERFLOW = 4,
    /** KTX_FILE_READ_ERROR. */
    FILE_READ_ERROR = 5,
    /** KTX_FILE_SEEK_ERROR. */
    FILE_SEEK_ERROR = 6,
    /** KTX_FILE_UNEXPECTED_EOF. */
    FILE_UNEXPECTED_EOF = 7,
    /** KTX_FILE_WRITE_ERROR. */
    FILE_WRITE_ERROR = 8,
    /** KTX_GL_ERROR. */
    GL_ERROR = 9,
    /** KTX_INVALID_OPERATION. */
    INVALID_OPERATION = 10,
    /** KTX_INVALID_VALUE. */
    INVALID_VALUE = 11,
    /** KTX_NOT_FOUND. */
    NOT_FOUND = 12,
    /** KTX_OUT_OF_MEMORY. */
    OUT_OF_MEMORY = 13,
    /** KTX_TRANSCODE_FAILED. */
    TRANSCODE_FAILED = 14,
    /** KTX_UNKNOWN_FILE_FORMAT. */
    UNKNOWN_FILE_FORMAT = 15,
    /** KTX_UNSUPPORTED_TEXTURE_TYPE. */
    UNSUPPORTED_TEXTURE_TYPE = 16,
    /** KTX_UNSUPPORTED_FEATURE. */
    UNSUPPORTED_FEATURE = 17,
    /** KTX_LIBRARY_NOT_LINKED. */
    LIBRARY_NOT_LINKED = 18,
    /** KTX_DECOMPRESS_LENGTH_ERROR. */
    DECOMPRESS_LENGTH_ERROR = 19,
    /** KTX_DECOMPRESS_CHECKSUM_ERROR. */
    DECOMPRESS_CHECKSUM_ERROR = 20,
    /** KTX_ERROR_MAX_ENUM. */
    ERROR_MAX_ENUM = 20
};

} // namespace ris_ktx2
