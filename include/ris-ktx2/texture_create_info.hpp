#pragma once

/**
 * @file texture_create_info.hpp
 * @brief ris_ktx2::TextureCreateInfo, the C++ counterpart of ris_ktxTextureCreateInfo with defaults set by its constructor.
 *
 * @note AI-generated documentation.
 */

#include <stdint.h>
#include <cstdint>
#include <vulkan/vulkan.h>

namespace ris_ktx2 {

/**
 * @brief Parameters for creating a new Ktx2Texture.
 *
 * Defaults match ris_ktxTextureCreateInfo_InitDefaults().
 *
 * @note AI-generated documentation.
 */
struct TextureCreateInfo {
  /** VkFormat for the texture. Default VK_FORMAT_UNDEFINED. */
  VkFormat vk_format;
  /** Width of the base level of the texture. Default 0. */
  uint32_t base_width;
  /** Height of the base level of the texture. Default 0. */
  uint32_t base_height;
  /** Depth of the base level of the texture. Default 1. */
  uint32_t base_depth;
  /** Number of dimensions in the texture, 1, 2 or 3. Default 2. */
  uint32_t num_dimensions;
  /** Number of mip levels in the texture. Should be 1 if generate_mipmaps is true. Default 1. */
  uint32_t num_levels;
  /** Number of array layers in the texture. Default 1. */
  uint32_t num_layers;
  /** Number of faces: 6 for cube maps, 1 otherwise. Default 1. */
  uint32_t num_faces;
  /** True if the texture is an array texture. Default false. */
  bool is_array;
  /** True if mipmaps should be generated when loading into a 3D API. Default false. */
  bool generate_mipmaps;
  /**
   * @brief DFD used only when vk_format is VK_FORMAT_UNDEFINED; ignored otherwise. Copied on create. Default nullptr.
   * @note AI-generated documentation.
   */
  std::uint32_t* p_dfd;

  /**
   * @brief Construct with defaults matching ris_ktxTextureCreateInfo_InitDefaults().
   */
  TextureCreateInfo()
      : vk_format(VK_FORMAT_UNDEFINED),
        base_width(0),
        base_height(0),
        base_depth(1),
        num_dimensions(2),
        num_levels(1),
        num_layers(1),
        num_faces(1),
        is_array(false),
        generate_mipmaps(false),
        p_dfd(nullptr) {}
};

}  // namespace ris_ktx2
