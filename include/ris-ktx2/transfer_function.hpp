#pragma once

/**
 * @file transfer_function.hpp
 * @brief ris_ktx2::TransferFunction.
 */

#include <stdint.h>

namespace ris_ktx2 {

/** @brief Data Format Descriptor transfer function of a texture. */
enum class TransferFunction : uint32_t {
  /** KHR_DF_TRANSFER_UNSPECIFIED. */
  Unspecified = 0,
  /** KHR_DF_TRANSFER_LINEAR. */
  Linear = 1,
  /** KHR_DF_TRANSFER_SRGB. */
  Srgb = 2,
  /** KHR_DF_TRANSFER_SRGB_EOTF. */
  SrgbEotf = 2,
  /** KHR_DF_TRANSFER_SCRGB. */
  Scrgb = 2,
  /** KHR_DF_TRANSFER_SCRGB_EOTF. */
  ScrgbEotf = 2,
  /** KHR_DF_TRANSFER_ITU. */
  Itu = 3,
  /** KHR_DF_TRANSFER_ITU_OETF. */
  ItuOetf = 3,
  /** KHR_DF_TRANSFER_BT601. */
  Bt601 = 3,
  /** KHR_DF_TRANSFER_BT601_OETF. */
  Bt601Oetf = 3,
  /** KHR_DF_TRANSFER_BT709. */
  Bt709 = 3,
  /** KHR_DF_TRANSFER_BT709_OETF. */
  Bt709Oetf = 3,
  /** KHR_DF_TRANSFER_BT2020. */
  Bt2020 = 3,
  /** KHR_DF_TRANSFER_BT2020_OETF. */
  Bt2020Oetf = 3,
  /** KHR_DF_TRANSFER_SMTPE170M. */
  Smtpe170m = 3,
  /** KHR_DF_TRANSFER_SMTPE170M_OETF. */
  Smtpe170mOetf = 3,
  /** KHR_DF_TRANSFER_SMTPE170M_EOTF. */
  Smtpe170mEotf = 3,
  /** KHR_DF_TRANSFER_NTSC. */
  Ntsc = 4,
  /** KHR_DF_TRANSFER_NTSC_EOTF. */
  NtscEotf = 4,
  /** KHR_DF_TRANSFER_SLOG. */
  Slog = 5,
  /** KHR_DF_TRANSFER_SLOG_OETF. */
  SlogOetf = 5,
  /** KHR_DF_TRANSFER_SLOG2. */
  Slog2 = 6,
  /** KHR_DF_TRANSFER_SLOG2_OETF. */
  Slog2Oetf = 6,
  /** KHR_DF_TRANSFER_BT1886. */
  Bt1886 = 7,
  /** KHR_DF_TRANSFER_BT1886_EOTF. */
  Bt1886Eotf = 7,
  /** KHR_DF_TRANSFER_HLG_OETF. */
  HlgOetf = 8,
  /** KHR_DF_TRANSFER_HLG_EOTF. */
  HlgEotf = 9,
  /** KHR_DF_TRANSFER_PQ_EOTF. */
  PqEotf = 10,
  /** KHR_DF_TRANSFER_PQ_OETF. */
  PqOetf = 11,
  /** KHR_DF_TRANSFER_DCIP3. */
  DciP3 = 12,
  /** KHR_DF_TRANSFER_DCIP3_EOTF. */
  DciP3Eotf = 12,
  /** KHR_DF_TRANSFER_PAL_OETF. */
  PalOetf = 13,
  /** KHR_DF_TRANSFER_PAL625_EOTF. */
  Pal625Eotf = 14,
  /** KHR_DF_TRANSFER_ST240. */
  St240 = 15,
  /** KHR_DF_TRANSFER_ST240_OETF. */
  St240Oetf = 15,
  /** KHR_DF_TRANSFER_ST240_EOTF. */
  St240Eotf = 15,
  /** KHR_DF_TRANSFER_ACESCC. */
  Acescc = 16,
  /** KHR_DF_TRANSFER_ACESCC_OETF. */
  AcesccOetf = 16,
  /** KHR_DF_TRANSFER_ACESCCT. */
  Acescct = 17,
  /** KHR_DF_TRANSFER_ACESCCT_OETF. */
  AcescctOetf = 17,
  /** KHR_DF_TRANSFER_ADOBERGB. */
  AdobeRgb = 18,
  /** KHR_DF_TRANSFER_ADOBERGB_EOTF. */
  AdobeRgbEotf = 18,
  /** KHR_DF_TRANSFER_HLG_UNNORMALIZED_OETF. */
  HlgUnnormalizedOetf = 19,
  /** KHR_DF_TRANSFER_MAX. */
  Max = 0xFF,
};

}  // namespace ris_ktx2
