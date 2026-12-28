#pragma once

/**
 * @file ktx_error_code.hpp
 * @brief ris_ktx2::KtxErrorCode, the C++ counterpart of libktx's KTX_error_code.
 */

#include <stdint.h>

namespace ris_ktx2 {

/** @brief Result code of the C++ API. Values match libktx's KTX_error_code (ktx_error_code_e). */
enum class KtxErrorCode : uint32_t {
  /** KTX_SUCCESS. */
  Success = 0,
  /** KTX_FILE_DATA_ERROR. */
  FileDataError = 1,
  /** KTX_FILE_ISPIPE. */
  FileIsPipe = 2,
  /** KTX_FILE_OPEN_FAILED. */
  FileOpenFailed = 3,
  /** KTX_FILE_OVERFLOW. */
  FileOverflow = 4,
  /** KTX_FILE_READ_ERROR. */
  FileReadError = 5,
  /** KTX_FILE_SEEK_ERROR. */
  FileSeekError = 6,
  /** KTX_FILE_UNEXPECTED_EOF. */
  FileUnexpectedEof = 7,
  /** KTX_FILE_WRITE_ERROR. */
  FileWriteError = 8,
  /** KTX_GL_ERROR. */
  GlError = 9,
  /** KTX_INVALID_OPERATION. */
  InvalidOperation = 10,
  /** KTX_INVALID_VALUE. */
  InvalidValue = 11,
  /** KTX_NOT_FOUND. */
  NotFound = 12,
  /** KTX_OUT_OF_MEMORY. */
  OutOfMemory = 13,
  /** KTX_TRANSCODE_FAILED. */
  TranscodeFailed = 14,
  /** KTX_UNKNOWN_FILE_FORMAT. */
  UnknownFileFormat = 15,
  /** KTX_UNSUPPORTED_TEXTURE_TYPE. */
  UnsupportedTextureType = 16,
  /** KTX_UNSUPPORTED_FEATURE. */
  UnsupportedFeature = 17,
  /** KTX_LIBRARY_NOT_LINKED. */
  LibraryNotLinked = 18,
  /** KTX_DECOMPRESS_LENGTH_ERROR. */
  DecompressLengthError = 19,
  /** KTX_DECOMPRESS_CHECKSUM_ERROR. */
  DecompressChecksumError = 20,
  /** KTX_ERROR_MAX_ENUM. */
  ErrorMaxEnum = 20,
};

}  // namespace ris_ktx2
