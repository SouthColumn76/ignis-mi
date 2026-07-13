#include "ignis/shader.h"
#include "ignis/hash.h"
#include <spdlog/spdlog.h>

namespace ignis {

SpirvBlob loadShaderOverride(uint64_t shaderHash)
{
    // TODO: look up shaderHash in the mod directory override table
    return {};
}

uint64_t hashSpirv(const SpirvBlob& blob)
{
    const auto* raw = reinterpret_cast<const uint8_t*>(blob.data());
    return xxhash64({raw, blob.size() * sizeof(uint32_t)});
}

} // namespace ignis
