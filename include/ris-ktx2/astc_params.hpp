#pragma once

/**
 * @file astc_params.hpp
 * @brief ris_ktx2::AstcParams, the C++ counterpart of ris_ktxAstcParams with defaults set by its constructor.
 */

#include <stdint.h>

#include "astc_block_dimension.hpp"
#include "astc_encoder_mode.hpp"
#include "astc_quality_level.hpp"

namespace ris_ktx2 {

/** @brief ASTC compression parameters for Ktx2Texture::CompressAstcEx(). */
struct AstcParams {
  /** Compression quality. Default AstcQualityLevel::Fastest (0). @note AI-generated documentation. */
  AstcQualityLevel quality_level;
  /** Print encoder diagnostics. Default false. */
  bool verbose;
  /** ASTC block dimension. Default AstcBlockDimension::D4x4 (0). @note AI-generated documentation. */
  AstcBlockDimension block_dimension;
  /** Input channel swizzle. Default "RGBA". */
  char input_swizzle[4];
  /** Encoder mode (LDR/HDR). Default AstcEncoderMode::Default. @note AI-generated documentation. */
  AstcEncoderMode mode;
  /** Optimize for normal maps. Default false. */
  bool normal_map;
  /** Number of encoder threads (0 = libktx default). Default 0. */
  uint32_t thread_count;
  /** Optimize for perceptual error instead of direct RMS error (normal maps and RGB color data). Default false. @note AI-generated documentation. */
  bool perceptual;

  /** @brief The constructor. */
  AstcParams()
      : quality_level(AstcQualityLevel::Fastest),
        verbose(false),
        block_dimension(AstcBlockDimension::D4x4),
        input_swizzle{'R', 'G', 'B', 'A'},
        mode(AstcEncoderMode::Default),
        normal_map(false),
        thread_count(0),
        perceptual(false) {}
};

}  // namespace ris_ktx2
