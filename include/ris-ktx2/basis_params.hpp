#pragma once

/**
 * @file basis_params.hpp
 * @brief ris_ktx2::BasisParams, the C++ counterpart of ris_ktxBasisParams with defaults set by its constructor.
 */

#include <stdint.h>

#include "uastc_flags.hpp"

namespace ris_ktx2 {

/**
 * @brief Basis Universal compression parameters for Ktx2Texture::CompressBasisEx().
 */
struct BasisParams {
  /** Encoding speed vs. quality tradeoff for ETC1S, range [0, 5]. Default 0. */
  uint32_t compression_level;
  /** Compression quality for ETC1S, range [1, 255] (0 = libktx default 128). Default 0. */
  uint32_t quality_level;
  /** Tune codec parameters for normal maps (linear textures only). Default false. */
  bool normal_map;
  /** Number of encoder threads (0 = libktx default). Default 0. */
  uint32_t thread_count;
  /** True to use UASTC base, false to use ETC1S base. Default false. */
  bool uastc;
  /** Flags controlling UASTC encoding. Default UastcFlags::LevelFastest (0). */
  UastcFlags uastc_flags;
  /** Enable Rate Distortion Optimization (RDO) post-processing for UASTC. Default false. */
  bool uastc_rdo;
  /** UASTC RDO quality scalar (lambda), range [0.001, 50.0] (0.0f = libktx default 1.0). Default 0.0f. */
  float uastc_rdo_quality_scalar;
  /** Print Basis Universal encoder operation details to stdout. Default false. */
  bool verbose;
  /** Channel swizzle applied before encoding (matching /^[rgba01]{4}$/, or all NUL for none). Default all NUL. */
  char input_swizzle[4];
  /** Max ETC1S color endpoint clusters, range [1, 16128] (0 = unset). Must be paired with max_selectors. Default 0. */
  uint32_t max_endpoints;
  /** ETC1S endpoint RDO quality threshold (0.0f = libktx default 1.25 / quality_level). Default 0.0f. */
  float endpoint_rdo_threshold;
  /** Max ETC1S color selector clusters, range [1, 16128] (0 = unset). Must be paired with max_endpoints. Default 0. */
  uint32_t max_selectors;
  /** ETC1S selector RDO quality threshold (0.0f = libktx default 1.5 / quality_level). Default 0.0f. */
  float selector_rdo_threshold;
  /** Disable ETC1S endpoint rate distortion optimizations. Default false. */
  bool no_endpoint_rdo;
  /** Disable ETC1S selector rate distortion optimizations. Default false. */
  bool no_selector_rdo;
  /** Deprecated no-op in libktx (2-component inputs are automatically separated using "rrrg"). Default false. */
  bool separate_rg_to_rgb_a;
  /** Apply KTXswizzle metadata before compressing (mutually exclusive with input_swizzle). Default false. */
  bool pre_swizzle;
  /** UASTC RDO dictionary size in bytes, range [64, 65536] (0 = libktx default 4096). Default 0. */
  uint32_t uastc_rdo_dict_size;
  /** UASTC RDO max smooth block error scale, range [1.0, 300.0] (0.0f = libktx default 10.0). Default 0.0f. */
  float uastc_rdo_max_smooth_block_error_scale;
  /** UASTC RDO max smooth block standard deviation, range [0.01, 65536.0] (0.0f = libktx default 18.0). Default 0.0f. */
  float uastc_rdo_max_smooth_block_std_dev;
  /** Do not favor simpler UASTC modes in RDO mode. Default false. */
  bool uastc_rdo_dont_favor_simpler_modes;
  /** Disable UASTC RDO multithreading (slightly higher compression, deterministic). Default false. */
  bool uastc_rdo_no_multithreading;
  /**
   * @brief Forbid use of the SSE instruction set (ignored if the CPU does not support SSE). Default false.
   * @note AI-generated documentation.
   */
  bool no_sse;

  /** @brief The constructor. */
  BasisParams()
      : compression_level(0),
        quality_level(0),
        normal_map(false),
        thread_count(0),
        uastc(false),
        uastc_flags(UastcFlags::LevelFastest),
        uastc_rdo(false),
        uastc_rdo_quality_scalar(0.0f),
        verbose(false),
        input_swizzle{'\0', '\0', '\0', '\0'},
        max_endpoints(0),
        endpoint_rdo_threshold(0.0f),
        max_selectors(0),
        selector_rdo_threshold(0.0f),
        no_endpoint_rdo(false),
        no_selector_rdo(false),
        separate_rg_to_rgb_a(false),
        pre_swizzle(false),
        uastc_rdo_dict_size(0),
        uastc_rdo_max_smooth_block_error_scale(0.0f),
        uastc_rdo_max_smooth_block_std_dev(0.0f),
        uastc_rdo_dont_favor_simpler_modes(false),
        uastc_rdo_no_multithreading(false),
        no_sse(false) {}
};

}  // namespace ris_ktx2
