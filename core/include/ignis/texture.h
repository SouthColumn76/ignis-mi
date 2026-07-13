#pragma once
#include <cstdint>
#include <optional>
#include <span>
#include <vector>
#include <vulkan/vulkan.h>

namespace ignis {

struct ImageInfo {
    uint32_t width;
    uint32_t height;
    uint32_t depth;
    uint32_t mipLevels;
    VkFormat format;
};

using ImageData = std::vector<uint8_t>;

// Returns override image data for the given texture hash, or nullopt if none.
std::optional<ImageData> loadTextureOverride(uint64_t textureHash,
                                             const ImageInfo& info);

// Compute a stable hash for a texture given its metadata.
uint64_t hashTexture(const ImageInfo& info, std::span<const uint8_t> data);

} // namespace ignis
