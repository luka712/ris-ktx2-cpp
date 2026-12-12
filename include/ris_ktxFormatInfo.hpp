#pragma once

/**
 * @file ris_ktxFormatInfo.hpp
 * @brief ris_ktxFormatInfo, the block layout of a texture format returned by ris_ktxGetFormatInfo().
 *
 * @note AI-generated documentation.
 */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Block layout of a texture format, as filled in by ris_ktxGetFormatInfo().
 *
 * For uncompressed formats a block is one texel, so blockWidth, blockHeight and blockDepth are 1
 * and bytesPerBlock is the size of one texel. For block-compressed formats a block is a group of
 * texels stored in a fixed number of bytes (for example 4x4x1 and 16 bytes for BC7).
 *
 * NOTE: This is a plain C struct (no constructor) to remain blittable for C# P/Invoke.
 *
 * @note AI-generated documentation.
 */
typedef struct ris_ktxFormatInfo
{
    //! Width of one block, in texels.
    //! @note AI-generated documentation.
    uint32_t blockWidth;

    //! Height of one block, in texels.
    //! @note AI-generated documentation.
    uint32_t blockHeight;

    //! Depth of one block, in texels. 1 for all 2D formats.
    //! @note AI-generated documentation.
    uint32_t blockDepth;

    //! Size of one block, in bytes. 0 for formats without a fixed block size (e.g. BasisLZ/ETC1S).
    //! @note AI-generated documentation.
    uint32_t bytesPerBlock;

} ris_ktxFormatInfo;

#ifdef __cplusplus
} // extern "C"
#endif
