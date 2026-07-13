#include "ignis/texture.h"
#include "ignis/hash.h"

namespace ignis {

std::optional<ImageData> loadTextureOverride(uint64_t textureHash,
                                             const ImageInfo& /*info*/)
{
    // TODO: look up textureHash in the mod directory override table
    return std::nullopt;
}

uint64_t hashTexture(const ImageInfo& info, std::span<const uint8_t> data)
{
    struct Meta {
        uint32_t w, h, d, mips;
        VkFormat fmt;
    } meta{info.width, info.height, info.depth, info.mipLevels, info.format};

    uint64_t h = xxhash64({reinterpret_cast<const uint8_t*>(&meta), sizeof(meta)});
    if (!data.empty())
        h ^= xxhash64(data, h);
    return h;
}

} // namespace ignis
