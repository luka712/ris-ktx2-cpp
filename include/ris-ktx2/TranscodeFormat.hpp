#pragma once

/**
 * @file TranscodeFormat.hpp
 * @brief ris_ktx2::TranscodeFormat, the C++ counterpart of libktx's ktx_transcode_fmt_e.
 *
 * @note AI-generated documentation.
 */

#include <stdint.h>

namespace ris_ktx2 {

/**
 * @brief Target format for Ktx2Texture::transcodeBasis(). Values match libktx's ktx_transcode_fmt_e.
 *
 * @note AI-generated documentation.
 */
enum class TranscodeFormat : uint32_t
{
    /** KTX_TTF_ETC1_RGB. */
    ETC1_RGB = 0,
    /** KTX_TTF_ETC2_RGBA. */
    ETC2_RGBA = 1,
    /** KTX_TTF_BC1_RGB. */
    BC1_RGB = 2,
    /** KTX_TTF_BC3_RGBA. */
    BC3_RGBA = 3,
    /** KTX_TTF_BC4_R. */
    BC4_R = 4,
    /** KTX_TTF_BC5_RG. */
    BC5_RG = 5,
    /** KTX_TTF_BC7_RGBA. */
    BC7_RGBA = 6,
    /** KTX_TTF_PVRTC1_4_RGB. */
    PVRTC1_4_RGB = 8,
    /** KTX_TTF_PVRTC1_4_RGBA. */
    PVRTC1_4_RGBA = 9,
    /** KTX_TTF_ASTC_4x4_RGBA. */
    ASTC_4X4_RGBA = 10,
    /** KTX_TTF_RGBA32. */
    RGBA32 = 13,
    /** KTX_TTF_RGB565. */
    RGB565 = 14,
    /** KTX_TTF_BGR565. */
    BGR565 = 15,
    /** KTX_TTF_RGBA4444. */
    RGBA4444 = 16,
    /** KTX_TTF_PVRTC2_4_RGB. */
    PVRTC2_4_RGB = 18,
    /** KTX_TTF_PVRTC2_4_RGBA. */
    PVRTC2_4_RGBA = 19,
    /** KTX_TTF_ETC2_EAC_R11. */
    ETC2_EAC_R11 = 20,
    /** KTX_TTF_ETC2_EAC_RG11. */
    ETC2_EAC_RG11 = 21,
    /** KTX_TTF_ETC: ETC1 or ETC2 RGBA depending on alpha. */
    ETC = 22,
    /** KTX_TTF_BC1_OR_3: BC1 or BC3 depending on alpha. */
    BC1_OR_3 = 23,
    /** KTX_TTF_NOSELECTION. */
    NO_SELECTION = 0x7fffffff,
    /** KTX_TTF_BC7_M6_RGB (deprecated libktx alias of BC7_RGBA). */
    BC7_M6_RGB = 6,
    /** KTX_TTF_BC7_M5_RGBA (deprecated libktx alias of BC7_RGBA). */
    BC7_M5_RGBA = 6
};

} // namespace ris_ktx2
