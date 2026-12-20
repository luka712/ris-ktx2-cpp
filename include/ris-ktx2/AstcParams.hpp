#pragma once

/**
 * @file AstcParams.hpp
 * @brief ris_ktx2::AstcParams, the C++ counterpart of ris_ktxAstcParams with defaults set by its constructor.
 */

#include <stdint.h>
#include <ktx.h>
#include "AstcEncoderMode.hpp"

namespace ris_ktx2 {

/** @brief ASTC compression parameters for Ktx2Texture::compressAstcEx(). */
struct AstcParams
{
    /** Compression quality. Default KTX_PACK_ASTC_QUALITY_LEVEL_FASTEST (0). */
    ktx_pack_astc_quality_levels_e qualityLevel;
    /** Print encoder diagnostics. Default false. */
    bool verbose;
    /** ASTC block dimension. Default KTX_PACK_ASTC_BLOCK_DIMENSION_4x4 (0). */
    ktx_pack_astc_block_dimension_e blockDimension;
    /** Input channel swizzle. Default "RGBA". */
    char inputSwizzle[4];
    /** Encoder mode (LDR/HDR). Default AstcEncoderMode::DEFAULT. @note AI-generated documentation. */
    AstcEncoderMode mode;
    /** Optimize for normal maps. Default false. */
    bool normalMap;
    /** Number of encoder threads (0 = libktx default). Default 0. */
    uint32_t threadCount;
    /** Optimize for perceptual error instead of direct RMS error (normal maps and RGB color data). Default false. @note AI-generated documentation. */
    bool perceptual;

    /** @brief The constructor. */
    AstcParams()
        : qualityLevel(KTX_PACK_ASTC_QUALITY_LEVEL_FASTEST), verbose(false),
          blockDimension(KTX_PACK_ASTC_BLOCK_DIMENSION_4x4), inputSwizzle{'R', 'G', 'B', 'A'},
          mode(AstcEncoderMode::DEFAULT), normalMap(false), threadCount(0), perceptual(false)
    {
    }
};

} // namespace ris_ktx2
