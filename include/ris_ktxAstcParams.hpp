#pragma once

/**
 * @file ris_ktxAstcParams.hpp
 * @brief ris_ktxAstcParams, the ASTC encoder settings for ris_ktxTexture2_CompressAstcEx().
 */

#include <stdint.h>
#include <string.h>
#include <ktx.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Structure for passing extended parameters to ktxTexture_CompressAstc.
 * Passing a struct initialized to 0 (e.g. " = {0};") will use blockDimension 4x4, mode LDR and qualityLevel FASTEST. Setting qualityLevel to KTX_PACK_ASTC_QUALITY_LEVEL_MEDIUM is recommended.
 * NOTE: This is a plain C struct (no constructor) to remain blittable for C# P/Invoke.
 * Use ris_ktxBasisParams_InitDefaults() to get zero-initialized default values.
 */
typedef struct ris_ktxAstcParams {

    /** astcenc supports -fastest, -fast, -medium, -thorough, -exhaustive */
    ktx_pack_astc_quality_levels_e qualityLevel;

    /**
     * If true, prints Basis Universal encoder operation details to stdout.
     * Not recommended for GUI apps.
     * NOTE: Use uint32_t (0 or 1) instead of bool for C# P/Invoke compatibility.
     */
    uint32_t verbose;

    /** Combinations of block dimensions that astcenc supports i.e. 6x6, 8x8, 6x5, etc. */
    ktx_pack_astc_block_dimension_e blockDimension;

    /**
     * A swizzle to apply before encoding.
     * It must match the regular expression /^[rgba01]{4}$/.
     * If both this and preSwizzle are specified, ktxTexture_CompressBasisEx will raise KTX_INVALID_OPERATION.
     * Usable with both ETC1S and UASTC.
     */
    char inputSwizzle[4];

    /**
     * ASTC encoder mode. KTX_PACK_ASTC_ENCODER_MODE_DEFAULT (0) picks LDR for 8-bit textures and HDR otherwise.
     * KTX_PACK_ASTC_ENCODER_MODE_HDR on an 8-bit texture makes compression fail.
     */
    ktx_pack_astc_encoder_mode_e mode;

    /**
     * Set to 1 to tune the encoder for normal maps. Use only with linear (non-sRGB) textures.
     * NOTE: Use uint32_t (0 or 1) instead of bool for C# P/Invoke compatibility.
     */
    uint32_t normalMap;

    /**
     * Number of threads used for compression. 0 is treated as 1.
     */
    uint32_t threadCount;

    /**
     * Set to 1 to optimize for perceptual error instead of direct RMS error.
     * Only available for normal maps and RGB color data.
     * NOTE: Use uint32_t (0 or 1) instead of bool for C# P/Invoke compatibility.
     */
    uint32_t perceptual;
} ris_ktxAstcParams;

/**
 * Returns a zero-initialized ris_ktxBasisParams struct.
 * Callers should then set etc1sCompressionLevel explicitly.
 *
 * @note AI-generated documentation.
 */
static inline ris_ktxAstcParams ris_ktxAstcParams_InitDefaults(void) {
    ris_ktxAstcParams params;
    memset(&params, 0, sizeof(params));
    params.inputSwizzle[0] = 'R';
    params.inputSwizzle[1] = 'G';
    params.inputSwizzle[2] = 'B';
    params.inputSwizzle[3] = 'A';
    return params;
}

#ifdef __cplusplus
} // extern "C"
#endif
