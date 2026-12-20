#pragma once

/**
 * @file TranscodeFlags.hpp
 * @brief ris_ktx2::TranscodeFlags, the C++ counterpart of libktx's ktx_transcode_flag_bits_e.
 */

#include <stdint.h>

namespace ris_ktx2 {
    /**@brief Flags for Ktx2Texture::transcodeBasis().*/
    enum class TranscodeFlags : uint32_t {
        /** No flags. */
        NONE = 0,
        /** PVRTC1: decode non-power-of-2 textures to the next power of 2 (KTX_TF_PVRTC_DECODE_TO_NEXT_POW2). */
        PVRTC_DECODE_TO_NEXT_POW2 = 2,
        /** Transcode alpha data to opaque formats (KTX_TF_TRANSCODE_ALPHA_DATA_TO_OPAQUE_FORMATS). */
        TRANSCODE_ALPHA_DATA_TO_OPAQUE_FORMATS = 4,
        /** Use higher quality, slower transcoding where available (KTX_TF_HIGH_QUALITY). */
        HIGH_QUALITY = 32
    };

    /**@brief Combine two flag sets.*/
    inline TranscodeFlags operator|(TranscodeFlags a, TranscodeFlags b) {
        return static_cast<TranscodeFlags>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
    }

    /** @brief Intersect two flag sets.*/
    inline TranscodeFlags operator&(TranscodeFlags a, TranscodeFlags b) {
        return static_cast<TranscodeFlags>(static_cast<uint32_t>(a) & static_cast<uint32_t>(b));
    }

    /**@brief Add flags to a flag set.*/
    inline TranscodeFlags &operator|=(TranscodeFlags &a, TranscodeFlags b) {
        a = a | b;
        return a;
    }
} // namespace ris_ktx2
