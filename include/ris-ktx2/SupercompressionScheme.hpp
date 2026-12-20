#pragma once

/**
 * @file SupercompressionScheme.hpp
 * @brief ris_ktx2::SupercompressionScheme, the C++ counterpart of ktxSupercmpScheme.
 */

#include <stdint.h>

namespace ris_ktx2 {

/** @brief Supercompression scheme of a KTX2 texture. */
enum class SupercompressionScheme : uint32_t
{
    /** KTX_SS_NONE. */
    NONE = 0,
    /** KTX_SS_BASIS_LZ. */
    BASIS_LZ = 1,
    /** KTX_SS_ZSTD. */
    ZSTD = 2,
    /** KTX_SS_ZLIB. */
    ZLIB = 3,
    /** KTX_SS_BEGIN_RANGE. */
    BEGIN_RANGE = 0,
    /** KTX_SS_END_RANGE. */
    END_RANGE = 3,
    /** KTX_SS_BEGIN_VENDOR_RANGE. */
    BEGIN_VENDOR_RANGE = 0x10000,
    /** KTX_SS_END_VENDOR_RANGE. */
    END_VENDOR_RANGE = 0x1ffff,
    /** KTX_SS_BEGIN_RESERVED. */
    BEGIN_RESERVED = 0x20000
};

} // namespace ris_ktx2
