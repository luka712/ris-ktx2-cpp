#pragma once

/**
 * @file astc_encoder_mode.hpp
 * @brief ris_ktx2::AstcEncoderMode, the C++ counterpart of ktx_pack_astc_encoder_mode_e.
 * @note AI-generated documentation.
 */

#include <stdint.h>

namespace ris_ktx2 {

/**
 * @brief ASTC encoder dynamic range mode. Values match ktx_pack_astc_encoder_mode_e.
 * @note AI-generated documentation.
 */
enum class AstcEncoderMode : uint32_t {
  /** KTX_PACK_ASTC_ENCODER_MODE_DEFAULT: LDR if component size is <= 8-bit, HDR otherwise. @note AI-generated documentation. */
  Default = 0,
  /** KTX_PACK_ASTC_ENCODER_MODE_LDR: always encode in low dynamic range mode. @note AI-generated documentation. */
  Ldr = 1,
  /** KTX_PACK_ASTC_ENCODER_MODE_HDR: always encode in high dynamic range mode. @note AI-generated documentation. */
  Hdr = 2,
  /** KTX_PACK_ASTC_ENCODER_MODE_MAX: the maximum permissible value (equals Hdr). @note AI-generated documentation. */
  Max = 2,
};

}  // namespace ris_ktx2
