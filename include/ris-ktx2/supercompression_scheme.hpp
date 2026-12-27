#pragma once

/**
 * @file supercompression_scheme.hpp
 * @brief ris_ktx2::SupercompressionScheme, the C++ counterpart of ktxSupercmpScheme.
 */

#include <stdint.h>

namespace ris_ktx2 {

/** @brief Supercompression scheme of a KTX2 texture. */
enum class SupercompressionScheme : uint32_t {
  /** KTX_SS_NONE. */
  None = 0,
  /** KTX_SS_BASIS_LZ. */
  BasisLz = 1,
  /** KTX_SS_ZSTD. */
  Zstd = 2,
  /** KTX_SS_ZLIB. */
  Zlib = 3,
  /** KTX_SS_BEGIN_RANGE. */
  BeginRange = 0,
  /** KTX_SS_END_RANGE. */
  EndRange = 3,
  /** KTX_SS_BEGIN_VENDOR_RANGE. */
  BeginVendorRange = 0x10000,
  /** KTX_SS_END_VENDOR_RANGE. */
  EndVendorRange = 0x1ffff,
  /** KTX_SS_BEGIN_RESERVED. */
  BeginReserved = 0x20000,
};

}  // namespace ris_ktx2
