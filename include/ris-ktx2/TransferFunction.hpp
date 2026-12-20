#pragma once

/**
 * @file TransferFunction.hpp
 * @brief ris_ktx2::TransferFunction.
 */

#include <stdint.h>

namespace ris_ktx2 {

/** @brief Data Format Descriptor transfer function of a texture. */
enum class TransferFunction : uint32_t
{
    /** KHR_DF_TRANSFER_UNSPECIFIED. */
    UNSPECIFIED = 0,
    /** KHR_DF_TRANSFER_LINEAR. */
    LINEAR = 1,
    /** KHR_DF_TRANSFER_SRGB. */
    SRGB = 2,
    /** KHR_DF_TRANSFER_SRGB_EOTF. */
    SRGB_EOTF = 2,
    /** KHR_DF_TRANSFER_SCRGB. */
    SCRGB = 2,
    /** KHR_DF_TRANSFER_SCRGB_EOTF. */
    SCRGB_EOTF = 2,
    /** KHR_DF_TRANSFER_ITU. */
    ITU = 3,
    /** KHR_DF_TRANSFER_ITU_OETF. */
    ITU_OETF = 3,
    /** KHR_DF_TRANSFER_BT601. */
    BT601 = 3,
    /** KHR_DF_TRANSFER_BT601_OETF. */
    BT601_OETF = 3,
    /** KHR_DF_TRANSFER_BT709. */
    BT709 = 3,
    /** KHR_DF_TRANSFER_BT709_OETF. */
    BT709_OETF = 3,
    /** KHR_DF_TRANSFER_BT2020. */
    BT2020 = 3,
    /** KHR_DF_TRANSFER_BT2020_OETF. */
    BT2020_OETF = 3,
    /** KHR_DF_TRANSFER_SMTPE170M. */
    SMTPE170M = 3,
    /** KHR_DF_TRANSFER_SMTPE170M_OETF. */
    SMTPE170M_OETF = 3,
    /** KHR_DF_TRANSFER_SMTPE170M_EOTF. */
    SMTPE170M_EOTF = 3,
    /** KHR_DF_TRANSFER_NTSC. */
    NTSC = 4,
    /** KHR_DF_TRANSFER_NTSC_EOTF. */
    NTSC_EOTF = 4,
    /** KHR_DF_TRANSFER_SLOG. */
    SLOG = 5,
    /** KHR_DF_TRANSFER_SLOG_OETF. */
    SLOG_OETF = 5,
    /** KHR_DF_TRANSFER_SLOG2. */
    SLOG2 = 6,
    /** KHR_DF_TRANSFER_SLOG2_OETF. */
    SLOG2_OETF = 6,
    /** KHR_DF_TRANSFER_BT1886. */
    BT1886 = 7,
    /** KHR_DF_TRANSFER_BT1886_EOTF. */
    BT1886_EOTF = 7,
    /** KHR_DF_TRANSFER_HLG_OETF. */
    HLG_OETF = 8,
    /** KHR_DF_TRANSFER_HLG_EOTF. */
    HLG_EOTF = 9,
    /** KHR_DF_TRANSFER_PQ_EOTF. */
    PQ_EOTF = 10,
    /** KHR_DF_TRANSFER_PQ_OETF. */
    PQ_OETF = 11,
    /** KHR_DF_TRANSFER_DCIP3. */
    DCI_P3 = 12,
    /** KHR_DF_TRANSFER_DCIP3_EOTF. */
    DCI_P3_EOTF = 12,
    /** KHR_DF_TRANSFER_PAL_OETF. */
    PAL_OETF = 13,
    /** KHR_DF_TRANSFER_PAL625_EOTF. */
    PAL625_EOTF = 14,
    /** KHR_DF_TRANSFER_ST240. */
    ST240 = 15,
    /** KHR_DF_TRANSFER_ST240_OETF. */
    ST240_OETF = 15,
    /** KHR_DF_TRANSFER_ST240_EOTF. */
    ST240_EOTF = 15,
    /** KHR_DF_TRANSFER_ACESCC. */
    ACESCC = 16,
    /** KHR_DF_TRANSFER_ACESCC_OETF. */
    ACESCC_OETF = 16,
    /** KHR_DF_TRANSFER_ACESCCT. */
    ACESCCT = 17,
    /** KHR_DF_TRANSFER_ACESCCT_OETF. */
    ACESCCT_OETF = 17,
    /** KHR_DF_TRANSFER_ADOBERGB. */
    ADOBE_RGB = 18,
    /** KHR_DF_TRANSFER_ADOBERGB_EOTF. */
    ADOBE_RGB_EOTF = 18,
    /** KHR_DF_TRANSFER_HLG_UNNORMALIZED_OETF. */
    HLG_UNNORMALIZED_OETF = 19,
    /** KHR_DF_TRANSFER_MAX. */
    MAX = 0xFF
};

} // namespace ris_ktx2
