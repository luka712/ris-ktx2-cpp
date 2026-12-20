#pragma once

/**
 * @file ColorModel.hpp
 * @brief ris_ktx2::ColorModel, the C++ counterpart of khr_df_model_e.
 *
 * @note AI-generated documentation.
 */

#include <stdint.h>

namespace ris_ktx2 {

/**
 * @brief Data Format Descriptor color model of a texture. Values match khr_df_model_e.
 *
 * @note AI-generated documentation.
 */
enum class ColorModel : uint32_t
{
    /** KHR_DF_MODEL_UNSPECIFIED. */
    UNSPECIFIED = 0,
    /** KHR_DF_MODEL_RGBSDA. */
    RGB_SDA = 1,
    /** KHR_DF_MODEL_YUVSDA. */
    YUV_SDA = 2,
    /** KHR_DF_MODEL_YIQSDA. */
    YIQ_SDA = 3,
    /** KHR_DF_MODEL_LABSDA. */
    LAB_SDA = 4,
    /** KHR_DF_MODEL_CMYKA. */
    CMYKA = 5,
    /** KHR_DF_MODEL_XYZW. */
    XYZW = 6,
    /** KHR_DF_MODEL_HSVA_ANG. */
    HSVA_ANG = 7,
    /** KHR_DF_MODEL_HSLA_ANG. */
    HSLA_ANG = 8,
    /** KHR_DF_MODEL_HSVA_HEX. */
    HSVA_HEX = 9,
    /** KHR_DF_MODEL_HSLA_HEX. */
    HSLA_HEX = 10,
    /** KHR_DF_MODEL_YCGCOA. */
    YCGCOA = 11,
    /** KHR_DF_MODEL_YCCBCCRC. */
    YCCBCCRC = 12,
    /** KHR_DF_MODEL_ICTCP. */
    ICTCP = 13,
    /** KHR_DF_MODEL_CIEXYZ. */
    CIE_XYZ = 14,
    /** KHR_DF_MODEL_CIEXYY. */
    CIE_XYY = 15,
    /** KHR_DF_MODEL_DXT1A. */
    DXT1A = 128,
    /** KHR_DF_MODEL_BC1A. */
    BC1A = 128,
    /** KHR_DF_MODEL_DXT2. */
    DXT2 = 129,
    /** KHR_DF_MODEL_DXT3. */
    DXT3 = 129,
    /** KHR_DF_MODEL_BC2. */
    BC2 = 129,
    /** KHR_DF_MODEL_DXT4. */
    DXT4 = 130,
    /** KHR_DF_MODEL_DXT5. */
    DXT5 = 130,
    /** KHR_DF_MODEL_BC3. */
    BC3 = 130,
    /** KHR_DF_MODEL_ATI1N. */
    ATI1N = 131,
    /** KHR_DF_MODEL_DXT5A. */
    DXT5A = 131,
    /** KHR_DF_MODEL_BC4. */
    BC4 = 131,
    /** KHR_DF_MODEL_ATI2N_XY. */
    ATI2N_XY = 132,
    /** KHR_DF_MODEL_DXN. */
    DXN = 132,
    /** KHR_DF_MODEL_BC5. */
    BC5 = 132,
    /** KHR_DF_MODEL_BC6H. */
    BC6H = 133,
    /** KHR_DF_MODEL_BC7. */
    BC7 = 134,
    /** KHR_DF_MODEL_ETC1. */
    ETC1 = 160,
    /** KHR_DF_MODEL_ETC2. */
    ETC2 = 161,
    /** KHR_DF_MODEL_ASTC. */
    ASTC = 162,
    /** KHR_DF_MODEL_ETC1S. */
    ETC1S = 163,
    /** KHR_DF_MODEL_PVRTC. */
    PVRTC = 164,
    /** KHR_DF_MODEL_PVRTC2. */
    PVRTC2 = 165,
    /** KHR_DF_MODEL_UASTC. */
    UASTC = 166,
    /** KHR_DF_MODEL_MAX. */
    MAX = 0xFF
};

} // namespace ris_ktx2
