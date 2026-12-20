#pragma once

/**
 * @file TextureCreateFlags.hpp
 * @brief ris_ktx2::TextureCreateFlags, the C++ counterpart of libktx's ktxTextureCreateFlagBits.
 *
 * @note AI-generated documentation.
 */

#include <stdint.h>

namespace ris_ktx2 {

/**
 * @brief Flags for creating/loading a texture. Values match libktx's ktxTextureCreateFlagBits.
 *
 * @note AI-generated documentation.
 */
enum class TextureCreateFlags : uint32_t
{
    /** No flags (KTX_TEXTURE_CREATE_NO_FLAGS). */
    NO_FLAGS = 0x00,
    /** Load the images from the KTX source (KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT). */
    LOAD_IMAGE_DATA = 0x01,
    /** Load the raw key-value data instead of creating a hash list from it (KTX_TEXTURE_CREATE_RAW_KVDATA_BIT). */
    RAW_KV_DATA = 0x02,
    /** Skip any key-value data; overrides RAW_KV_DATA (KTX_TEXTURE_CREATE_SKIP_KVDATA_BIT). */
    SKIP_KV_DATA = 0x04,
    /** Load texture compatible with the KHR_texture_basisu glTF extension rules (KTX_TEXTURE_CREATE_CHECK_GLTF_BASISU_BIT). */
    CHECK_GLTF_BASISU = 0x08
};

/**
 * @brief Combine two flag sets.
 * @note AI-generated documentation.
 */
inline TextureCreateFlags operator|(TextureCreateFlags a, TextureCreateFlags b)
{
    return static_cast<TextureCreateFlags>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
}

/**
 * @brief Intersect two flag sets.
 * @note AI-generated documentation.
 */
inline TextureCreateFlags operator&(TextureCreateFlags a, TextureCreateFlags b)
{
    return static_cast<TextureCreateFlags>(static_cast<uint32_t>(a) & static_cast<uint32_t>(b));
}

/**
 * @brief Add flags to a flag set.
 * @note AI-generated documentation.
 */
inline TextureCreateFlags& operator|=(TextureCreateFlags& a, TextureCreateFlags b)
{
    a = a | b;
    return a;
}

} // namespace ris_ktx2
