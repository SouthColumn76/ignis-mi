#pragma once
#include <cstdint>
#include <vector>

namespace ignis {

using SpirvBlob = std::vector<uint32_t>;

// Load a SPIR-V override for the given shader hash from the mod directory.
// Returns an empty blob if no override is registered.
SpirvBlob loadShaderOverride(uint64_t shaderHash);

// Compute a stable 64-bit hash for the given SPIR-V blob.
uint64_t hashSpirv(const SpirvBlob& blob);

} // namespace ignis
