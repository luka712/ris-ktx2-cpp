#pragma once

/**
 * @file astc_block_dimension.hpp
 * @brief ris_ktx2::AstcBlockDimension, the C++ counterpart of ktx_pack_astc_block_dimension_e.
 * @note AI-generated documentation.
 */

#include <stdint.h>

namespace ris_ktx2 {

/**
 * @brief ASTC encoding block dimension. Values match ktx_pack_astc_block_dimension_e.
 * @note AI-generated documentation.
 */
enum class AstcBlockDimension : uint32_t {
  // 2D formats
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_4x4: 4x4 2D block (8.00 bpp). @note AI-generated documentation. */
  D4x4 = 0,
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_5x4: 5x4 2D block (6.40 bpp). @note AI-generated documentation. */
  D5x4 = 1,
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_5x5: 5x5 2D block (5.12 bpp). @note AI-generated documentation. */
  D5x5 = 2,
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_6x5: 6x5 2D block (4.27 bpp). @note AI-generated documentation. */
  D6x5 = 3,
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_6x6: 6x6 2D block (3.56 bpp). @note AI-generated documentation. */
  D6x6 = 4,
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_8x5: 8x5 2D block (3.20 bpp). @note AI-generated documentation. */
  D8x5 = 5,
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_8x6: 8x6 2D block (2.67 bpp). @note AI-generated documentation. */
  D8x6 = 6,
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_10x5: 10x5 2D block (2.56 bpp). @note AI-generated documentation. */
  D10x5 = 7,
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_10x6: 10x6 2D block (2.13 bpp). @note AI-generated documentation. */
  D10x6 = 8,
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_8x8: 8x8 2D block (2.00 bpp). @note AI-generated documentation. */
  D8x8 = 9,
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_10x8: 10x8 2D block (1.60 bpp). @note AI-generated documentation. */
  D10x8 = 10,
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_10x10: 10x10 2D block (1.28 bpp). @note AI-generated documentation. */
  D10x10 = 11,
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_12x10: 12x10 2D block (1.07 bpp). @note AI-generated documentation. */
  D12x10 = 12,
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_12x12: 12x12 2D block (0.89 bpp). @note AI-generated documentation. */
  D12x12 = 13,
  // 3D formats
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_3x3x3: 3x3x3 3D block (4.74 bpp). @note AI-generated documentation. */
  D3x3x3 = 14,
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_4x3x3: 4x3x3 3D block (3.56 bpp). @note AI-generated documentation. */
  D4x3x3 = 15,
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_4x4x3: 4x4x3 3D block (2.67 bpp). @note AI-generated documentation. */
  D4x4x3 = 16,
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_4x4x4: 4x4x4 3D block (2.00 bpp). @note AI-generated documentation. */
  D4x4x4 = 17,
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_5x4x4: 5x4x4 3D block (1.60 bpp). @note AI-generated documentation. */
  D5x4x4 = 18,
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_5x5x4: 5x5x4 3D block (1.28 bpp). @note AI-generated documentation. */
  D5x5x4 = 19,
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_5x5x5: 5x5x5 3D block (1.02 bpp). @note AI-generated documentation. */
  D5x5x5 = 20,
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_6x5x5: 6x5x5 3D block (0.85 bpp). @note AI-generated documentation. */
  D6x5x5 = 21,
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_6x6x5: 6x6x5 3D block (0.71 bpp). @note AI-generated documentation. */
  D6x6x5 = 22,
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_6x6x6: 6x6x6 3D block (0.59 bpp). @note AI-generated documentation. */
  D6x6x6 = 23,
  /** KTX_PACK_ASTC_BLOCK_DIMENSION_MAX: maximum supported block dimension (equals D6x6x6). @note AI-generated documentation. */
  Max = 23,
};

}  // namespace ris_ktx2
