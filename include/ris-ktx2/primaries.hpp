#pragma once

/**
 * @file primaries.hpp
 * @brief ris_ktx2::Primaries, the C++ counterpart of khr_df_primaries_e.
 */

#include <stdint.h>

namespace ris_ktx2 {

/** @brief Data Format Descriptor color primaries of a texture. Values match khr_df_primaries_e. */
enum class Primaries : uint32_t {
  /** KHR_DF_PRIMARIES_UNSPECIFIED. */
  Unspecified = 0,
  /** KHR_DF_PRIMARIES_BT709. */
  Bt709 = 1,
  /** KHR_DF_PRIMARIES_SRGB. */
  Srgb = 1,
  /** KHR_DF_PRIMARIES_BT601_EBU. */
  Bt601Ebu = 2,
  /** KHR_DF_PRIMARIES_BT601_SMPTE. */
  Bt601Smpte = 3,
  /** KHR_DF_PRIMARIES_BT2020. */
  Bt2020 = 4,
  /** KHR_DF_PRIMARIES_BT2100. */
  Bt2100 = 4,
  /** KHR_DF_PRIMARIES_CIEXYZ. */
  CieXyz = 5,
  /** KHR_DF_PRIMARIES_ACES. */
  Aces = 6,
  /** KHR_DF_PRIMARIES_ACESCC. */
  Acescc = 7,
  /** KHR_DF_PRIMARIES_NTSC1953. */
  Ntsc1953 = 8,
  /** KHR_DF_PRIMARIES_PAL525. */
  Pal525 = 9,
  /** KHR_DF_PRIMARIES_DISPLAYP3. */
  DisplayP3 = 10,
  /** KHR_DF_PRIMARIES_ADOBERGB. */
  AdobeRgb = 11,
  /** KHR_DF_PRIMARIES_MAX. */
  Max = 0xFF,
};

}  // namespace ris_ktx2
