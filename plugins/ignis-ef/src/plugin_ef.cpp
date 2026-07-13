#include "ignis/plugin.h"
#include <spdlog/spdlog.h>

namespace ignis::ef {

class EndFieldPlugin final : public IPlugin {
public:
    std::optional<SpirvBlob> onShaderLoad(uint64_t shaderHash,
                                          const SpirvBlob& original) override
    {
        // TODO: Endfield (Unity) SPIR-V shader hash table lookup
        return std::nullopt;
    }

    std::optional<ImageData> onTextureLoad(uint64_t textureHash,
                                           const ImageInfo& info) override
    {
        // TODO: Endfield texture override table lookup
        return std::nullopt;
    }

    bool onDrawCall(const DrawCallContext& ctx) override
    {
        return false;
    }

    void onFrameEnd(FrameContext& ctx) override {}
};

} // namespace ignis::ef

extern "C" ignis::IPlugin* ignis_create_plugin() {
    return new ignis::ef::EndFieldPlugin();
}
