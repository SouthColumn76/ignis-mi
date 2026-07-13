#pragma once
#include "ignis/shader.h"
#include "ignis/texture.h"
#include <cstdint>
#include <optional>

namespace ignis {

struct DrawCallContext {
    uint64_t pipelineHash;
    uint32_t drawCallIndex;
    // extended per-draw resource bindings added in later phases
};

struct FrameContext {
    uint32_t frameIndex;
};

// Interface every game plugin must implement.
struct IPlugin {
    virtual ~IPlugin() = default;

    // Return a replacement SPIR-V blob, or nullopt to pass through unchanged.
    virtual std::optional<SpirvBlob> onShaderLoad(uint64_t shaderHash,
                                                  const SpirvBlob& original) = 0;

    // Return replacement image data, or nullopt to pass through unchanged.
    virtual std::optional<ImageData> onTextureLoad(uint64_t textureHash,
                                                   const ImageInfo& info) = 0;

    // Return true to skip this draw call (Hunting Mode).
    virtual bool onDrawCall(const DrawCallContext& ctx) = 0;

    // Called at the end of each frame for overlays, dumps, etc.
    virtual void onFrameEnd(FrameContext& ctx) = 0;
};

} // namespace ignis
