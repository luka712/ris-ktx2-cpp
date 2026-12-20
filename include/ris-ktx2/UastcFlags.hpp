#pragma once

/**
 * @file UastcFlags.hpp
 * @brief ris_ktx2::UastcFlags, the C++ counterpart of libktx's ktx_pack_uastc_flag_bits_e.
 *
 * @note AI-generated documentation.
 */

#include <stdint.h>

namespace ris_ktx2 {

/**
 * @brief Flags controlling UASTC encoding in BasisParams::uastcFlags. Values match libktx's ktx_pack_uastc_flag_bits_e.
 */
enum class UastcFlags : uint32_t
{
    /** Fastest compression, 43.45dB (KTX_PACK_UASTC_LEVEL_FASTEST). */
    LEVEL_FASTEST = 0,
    /** Faster compression, 46.49dB (KTX_PACK_UASTC_LEVEL_FASTER). */
    LEVEL_FASTER = 1,
    /** Default compression, 47.47dB (KTX_PACK_UASTC_LEVEL_DEFAULT). */
    LEVEL_DEFAULT = 2,
    /** Slower compression, 48.01dB (KTX_PACK_UASTC_LEVEL_SLOWER). */
    LEVEL_SLOWER = 3,
    /** Very slow compression, 48.24dB (KTX_PACK_UASTC_LEVEL_VERYSLOW). */
    LEVEL_VERY_SLOW = 4,
    /** Maximum supported quality level (KTX_PACK_UASTC_MAX_LEVEL). */
    MAX_LEVEL = 4,
    /** Mask to extract the level from the other bits (KTX_PACK_UASTC_LEVEL_MASK). */
    LEVEL_MASK = 0xF,
    /** Optimize for lowest UASTC error (KTX_PACK_UASTC_FAVOR_UASTC_ERROR). */
    FAVOR_UASTC_ERROR = 8,
    /** Optimize for lowest BC7 error (KTX_PACK_UASTC_FAVOR_BC7_ERROR). */
    FAVOR_BC7_ERROR = 16,
    /** Optimize for faster transcoding to ETC1 (KTX_PACK_UASTC_ETC1_FASTER_HINTS). */
    ETC1_FASTER_HINTS = 64,
    /** Optimize for fastest transcoding to ETC1 (KTX_PACK_UASTC_ETC1_FASTEST_HINTS). */
    ETC1_FASTEST_HINTS = 128,
    /** Disable ETC1 flip and individual modes (KTX_PACK_UASTC__ETC1_DISABLE_FLIP_AND_INDIVIDUAL). */
    ETC1_DISABLE_FLIP_AND_INDIVIDUAL = 256
};

/** @brief Combine two UASTC flag sets.*/
inline UastcFlags operator|(UastcFlags a, UastcFlags b)
{
    return static_cast<UastcFlags>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
}

/** @brief Intersect two UASTC flag sets.*/
inline UastcFlags operator&(UastcFlags a, UastcFlags b)
{
    return static_cast<UastcFlags>(static_cast<uint32_t>(a) & static_cast<uint32_t>(b));
}

/**@brief Add flags to a UASTC flag set.*/
inline UastcFlags& operator|=(UastcFlags& a, UastcFlags b)
{
    a = a | b;
    return a;
}

} // namespace ris_ktx2
