#include "ignis/plugin.h"
#include <spdlog/spdlog.h>

namespace ignis::ww {

class WutheringWavesPlugin final : public IPlugin {
public:
    std::optional<SpirvBlob> onShaderLoad(uint64_t shaderHash,
                                          const SpirvBlob& original) override
    {
        // TODO: Wuthering Waves (Unreal) SPIR-V shader hash table lookup
        return std::nullopt;
    }

    std::optional<ImageData> onTextureLoad(uint64_t textureHash,
                                           const ImageInfo& info) override
    {
        // TODO: Wuthering Waves texture override table lookup
        return std::nullopt;
    }

    bool onDrawCall(const DrawCallContext& ctx) override
    {
        return false;
    }

    void onFrameEnd(FrameContext& ctx) override {}
};

} // namespace ignis::ww

extern "C" ignis::IPlugin* ignis_create_plugin() {
    return new ignis::ww::WutheringWavesPlugin();
}
