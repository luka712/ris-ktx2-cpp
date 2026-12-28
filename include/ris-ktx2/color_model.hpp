#pragma once

/**
 * @file color_model.hpp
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
enum class ColorModel : uint32_t {
  /** KHR_DF_MODEL_UNSPECIFIED. */
  Unspecified = 0,
  /** KHR_DF_MODEL_RGBSDA. */
  RgbSda = 1,
  /** KHR_DF_MODEL_YUVSDA. */
  YuvSda = 2,
  /** KHR_DF_MODEL_YIQSDA. */
  YiqSda = 3,
  /** KHR_DF_MODEL_LABSDA. */
  LabSda = 4,
  /** KHR_DF_MODEL_CMYKA. */
  Cmyka = 5,
  /** KHR_DF_MODEL_XYZW. */
  Xyzw = 6,
  /** KHR_DF_MODEL_HSVA_ANG. */
  HsvaAng = 7,
  /** KHR_DF_MODEL_HSLA_ANG. */
  HslaAng = 8,
  /** KHR_DF_MODEL_HSVA_HEX. */
  HsvaHex = 9,
  /** KHR_DF_MODEL_HSLA_HEX. */
  HslaHex = 10,
  /** KHR_DF_MODEL_YCGCOA. */
  Ycgcoa = 11,
  /** KHR_DF_MODEL_YCCBCCRC. */
  Yccbccrc = 12,
  /** KHR_DF_MODEL_ICTCP. */
  Ictcp = 13,
  /** KHR_DF_MODEL_CIEXYZ. */
  CieXyz = 14,
  /** KHR_DF_MODEL_CIEXYY. */
  CieXyy = 15,
  /** KHR_DF_MODEL_DXT1A. */
  Dxt1a = 128,
  /** KHR_DF_MODEL_BC1A. */
  Bc1a = 128,
  /** KHR_DF_MODEL_DXT2. */
  Dxt2 = 129,
  /** KHR_DF_MODEL_DXT3. */
  Dxt3 = 129,
  /** KHR_DF_MODEL_BC2. */
  Bc2 = 129,
  /** KHR_DF_MODEL_DXT4. */
  Dxt4 = 130,
  /** KHR_DF_MODEL_DXT5. */
  Dxt5 = 130,
  /** KHR_DF_MODEL_BC3. */
  Bc3 = 130,
  /** KHR_DF_MODEL_ATI1N. */
  Ati1n = 131,
  /** KHR_DF_MODEL_DXT5A. */
  Dxt5a = 131,
  /** KHR_DF_MODEL_BC4. */
  Bc4 = 131,
  /** KHR_DF_MODEL_ATI2N_XY. */
  Ati2nXy = 132,
  /** KHR_DF_MODEL_DXN. */
  Dxn = 132,
  /** KHR_DF_MODEL_BC5. */
  Bc5 = 132,
  /** KHR_DF_MODEL_BC6H. */
  Bc6h = 133,
  /** KHR_DF_MODEL_BC7. */
  Bc7 = 134,
  /** KHR_DF_MODEL_ETC1. */
  Etc1 = 160,
  /** KHR_DF_MODEL_ETC2. */
  Etc2 = 161,
  /** KHR_DF_MODEL_ASTC. */
  Astc = 162,
  /** KHR_DF_MODEL_ETC1S. */
  Etc1s = 163,
  /** KHR_DF_MODEL_PVRTC. */
  Pvrtc = 164,
  /** KHR_DF_MODEL_PVRTC2. */
  Pvrtc2 = 165,
  /** KHR_DF_MODEL_UASTC. */
  Uastc = 166,
  /** KHR_DF_MODEL_MAX. */
  Max = 0xFF,
};

}  // namespace ris_ktx2
