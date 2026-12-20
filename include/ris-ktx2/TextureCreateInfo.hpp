#pragma once

/**
 * @file TextureCreateInfo.hpp
 * @brief ris_ktx2::TextureCreateInfo, the C++ counterpart of ris_ktxTextureCreateInfo with defaults set by its constructor.
 *
 * @note AI-generated documentation.
 */

#include <stdint.h>
#include <vulkan/vulkan.h>

namespace ris_ktx2 {

/** @brief Ktx2Texture creation parameters for Ktx2Texture. */
struct TextureCreateInfo
{
    /** VkFormat for texture. Default VK_FORMAT_UNDEFINED. */
    VkFormat vkFormat;
    /** Width of the base level of the texture. Default 0. */
    uint32_t baseWidth;
    /** Height of the base level of the texture. Default 0. */
    uint32_t baseHeight;
    /** Depth of the base level of the texture. Default 1. */
    uint32_t baseDepth;
    /** Number of dimensions in the texture, 1, 2 or 3. Default 2. */
    uint32_t numDimensions;
    /** Number of mip levels in the texture. Should be 1 if generateMipmaps is true. Default 1. */
    uint32_t numLevels;
    /** Number of array layers in the texture. Default 1. */
    uint32_t numLayers;
    /** Number of faces: 6 for cube maps, 1 otherwise. Default 1. */
    uint32_t numFaces;
    /** True if the texture is an array texture. Default false. */
    bool isArray;
    /** True if mipmaps should be generated when loading into a 3D API. Default false. */
    bool generateMipmaps;

    /**
     * @brief Construct with defaults matching ris_ktxTextureCreateInfo_InitDefaults().
     */
    TextureCreateInfo()
        : vkFormat(VK_FORMAT_UNDEFINED), baseWidth(0), baseHeight(0), baseDepth(1), numDimensions(2),
          numLevels(1), numLayers(1), numFaces(1), isArray(false), generateMipmaps(false)
    {
    }
};

} // namespace ris_ktx2
