#pragma once

/**
 * @file astc_quality_level.hpp
 * @brief ris_ktx2::AstcQualityLevel, the C++ counterpart of ktx_pack_astc_quality_levels_e.
 * @note AI-generated documentation.
 */

#include <stdint.h>

namespace ris_ktx2 {

/**
 * @brief ASTC compression quality level. Values match ktx_pack_astc_quality_levels_e.
 * @note AI-generated documentation.
 */
enum class AstcQualityLevel : uint32_t {
  /** KTX_PACK_ASTC_QUALITY_LEVEL_FASTEST: fastest compression. @note AI-generated documentation. */
  Fastest = 0,
  /** KTX_PACK_ASTC_QUALITY_LEVEL_FAST: fast compression. @note AI-generated documentation. */
  Fast = 10,
  /** KTX_PACK_ASTC_QUALITY_LEVEL_MEDIUM: medium compression (recommended by libktx). @note AI-generated documentation. */
  Medium = 60,
  /** KTX_PACK_ASTC_QUALITY_LEVEL_THOROUGH: slower compression. @note AI-generated documentation. */
  Thorough = 98,
  /** KTX_PACK_ASTC_QUALITY_LEVEL_EXHAUSTIVE: very slow compression. @note AI-generated documentation. */
  Exhaustive = 100,
  /** KTX_PACK_ASTC_QUALITY_LEVEL_MAX: maximum supported quality level (equals Exhaustive). @note AI-generated documentation. */
  Max = 100,
};

}  // namespace ris_ktx2
