#pragma once

/**
 * @file BasisParams.hpp
 * @brief ris_ktx2::BasisParams, the C++ counterpart of ris_ktxBasisParams with defaults set by its constructor.
 */

#include <stdint.h>
#include "UastcFlags.hpp"

namespace ris_ktx2 {

/**
 * @brief Basis Universal compression parameters for Ktx2Texture::compressBasisEx().
 */
struct BasisParams
{
    /** Encoding speed vs. quality tradeoff for ETC1S, range [0, 5]. Default 0. */
    uint32_t compressionLevel;
    /** Compression quality for ETC1S, range [1, 255] (0 = libktx default 128). Default 0. */
    uint32_t qualityLevel;
    /** Tune codec parameters for normal maps (linear textures only). Default false. */
    bool normalMap;
    /** Number of encoder threads (0 = libktx default). Default 0. */
    uint32_t threadCount;
    /** True to use UASTC base, false to use ETC1S base. Default false. */
    bool uastc;
    /** Flags controlling UASTC encoding. Default UastcFlags::LEVEL_FASTEST (0). */
    UastcFlags uastcFlags;
    /** Enable Rate Distortion Optimization (RDO) post-processing for UASTC. Default false. */
    bool uastcRDO;
    /** UASTC RDO quality scalar (lambda), range [0.001, 50.0] (0.0f = libktx default 1.0). Default 0.0f. */
    float uastcRDOQualityScalar;
    /** Print Basis Universal encoder operation details to stdout. Default false. */
    bool verbose;
    /** Channel swizzle applied before encoding (matching /^[rgba01]{4}$/, or all NUL for none). Default all NUL. */
    char inputSwizzle[4];
    /** Max ETC1S color endpoint clusters, range [1, 16128] (0 = unset). Must be paired with maxSelectors. Default 0. */
    uint32_t maxEndpoints;
    /** ETC1S endpoint RDO quality threshold (0.0f = libktx default 1.25 / qualityLevel). Default 0.0f. */
    float endpointRDOThreshold;
    /** Max ETC1S color selector clusters, range [1, 16128] (0 = unset). Must be paired with maxEndpoints. Default 0. */
    uint32_t maxSelectors;
    /** ETC1S selector RDO quality threshold (0.0f = libktx default 1.5 / qualityLevel). Default 0.0f.  */
    float selectorRDOThreshold;
    /** Disable ETC1S endpoint rate distortion optimizations. Default false. */
    bool noEndpointRDO;
    /** Disable ETC1S selector rate distortion optimizations. Default false. */
    bool noSelectorRDO;
    /** Deprecated no-op in libktx (2-component inputs are automatically separated using "rrrg"). Default false. */
    bool separateRGToRGB_A;
    /** Apply KTXswizzle metadata before compressing (mutually exclusive with inputSwizzle). Default false. */
    bool preSwizzle;
    /** UASTC RDO dictionary size in bytes, range [64, 65536] (0 = libktx default 4096). Default 0.  */
    uint32_t uastcRDODictSize;
    /** UASTC RDO max smooth block error scale, range [1.0, 300.0] (0.0f = libktx default 10.0). Default 0.0f. */
    float uastcRDOMaxSmoothBlockErrorScale;
    /** UASTC RDO max smooth block standard deviation, range [0.01, 65536.0] (0.0f = libktx default 18.0). Default 0.0f. */
    float uastcRDOMaxSmoothBlockStdDev;
    /** Do not favor simpler UASTC modes in RDO mode. Default false. */
    bool uastcRDODontFavorSimplerModes;
    /** Disable UASTC RDO multithreading (slightly higher compression, deterministic). Default false. */
    bool uastcRDONoMultithreading;

    /** @brief The constructor. */
    BasisParams()
        : compressionLevel(0), qualityLevel(0), normalMap(false), threadCount(0), uastc(false),
          uastcFlags(UastcFlags::LEVEL_FASTEST), uastcRDO(false), uastcRDOQualityScalar(0.0f), verbose(false),
          inputSwizzle{'\0', '\0', '\0', '\0'}, maxEndpoints(0), endpointRDOThreshold(0.0f),
          maxSelectors(0), selectorRDOThreshold(0.0f), noEndpointRDO(false), noSelectorRDO(false),
          separateRGToRGB_A(false), preSwizzle(false), uastcRDODictSize(0),
          uastcRDOMaxSmoothBlockErrorScale(0.0f), uastcRDOMaxSmoothBlockStdDev(0.0f),
          uastcRDODontFavorSimplerModes(false), uastcRDONoMultithreading(false)
    {
    }
};

} // namespace ris_ktx2
