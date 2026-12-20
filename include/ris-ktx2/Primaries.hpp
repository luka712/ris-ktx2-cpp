#pragma once

/**
 * @file Primaries.hpp
 * @brief ris_ktx2::Primaries, the C++ counterpart of khr_df_primaries_e.
 */

#include <stdint.h>

namespace ris_ktx2 {

/** @brief Data Format Descriptor color primaries of a texture. Values match khr_df_primaries_e. */
enum class Primaries : uint32_t
{
    /** KHR_DF_PRIMARIES_UNSPECIFIED. */
    UNSPECIFIED = 0,
    /** KHR_DF_PRIMARIES_BT709. */
    BT709 = 1,
    /** KHR_DF_PRIMARIES_SRGB. */
    SRGB = 1,
    /** KHR_DF_PRIMARIES_BT601_EBU. */
    BT601_EBU = 2,
    /** KHR_DF_PRIMARIES_BT601_SMPTE. */
    BT601_SMPTE = 3,
    /** KHR_DF_PRIMARIES_BT2020. */
    BT2020 = 4,
    /** KHR_DF_PRIMARIES_BT2100. */
    BT2100 = 4,
    /** KHR_DF_PRIMARIES_CIEXYZ. */
    CIE_XYZ = 5,
    /** KHR_DF_PRIMARIES_ACES. */
    ACES = 6,
    /** KHR_DF_PRIMARIES_ACESCC. */
    ACESCC = 7,
    /** KHR_DF_PRIMARIES_NTSC1953. */
    NTSC1953 = 8,
    /** KHR_DF_PRIMARIES_PAL525. */
    PAL525 = 9,
    /** KHR_DF_PRIMARIES_DISPLAYP3. */
    DISPLAY_P3 = 10,
    /** KHR_DF_PRIMARIES_ADOBERGB. */
    ADOBE_RGB = 11,
    /** KHR_DF_PRIMARIES_MAX. */
    MAX = 0xFF
};

} // namespace ris_ktx2
