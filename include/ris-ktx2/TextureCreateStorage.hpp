#pragma once

/**
 * @file TextureCreateStorage.hpp
 * @brief ris_ktx2::TextureCreateStorage, the C++ counterpart of libktx's ktxTextureCreateStorageEnum.
 *
 * @note AI-generated documentation.
 */

#include <stdint.h>

namespace ris_ktx2 {

/**
 * @brief Whether image storage is allocated when creating a texture. Values match libktx's ktxTextureCreateStorageEnum.
 *
 * @note AI-generated documentation.
 */
enum class TextureCreateStorage : uint32_t
{
    /** Don't allocate any image storage (KTX_TEXTURE_CREATE_NO_STORAGE). */
    NO_STORAGE = 0,
    /** Allocate image storage (KTX_TEXTURE_CREATE_ALLOC_STORAGE). */
    ALLOC_STORAGE = 1
};

} // namespace ris_ktx2
