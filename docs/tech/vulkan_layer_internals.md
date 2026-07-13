# Vulkan Explicit Layer 개발 기술 조사

> ignis-mi SRS 및 아키텍처 설계를 위한 기술 레퍼런스
> 출처: Khronos Vulkan Loader 스펙, RenderDoc Layer Guide, Vulkan Validation Layers

---

## 1. Dispatch Chain 아키텍처

Vulkan 레이어는 chain-of-responsibility 패턴으로 동작한다:

```
Application → Layer 1 → Layer 2 → ... → ICD (Driver)
```

각 레이어는 intercept할 함수만 처리하고 나머지는 next layer로 위임한다.
레이어별로 독립적인 **Instance Dispatch Table**과 **Device Dispatch Table**을 유지한다.

---

## 2. Dispatch Table 초기화

### 2.1 vkCreateInstance에서 Instance Dispatch Table 초기화

```cpp
VkResult layer_vkCreateInstance(
    const VkInstanceCreateInfo* pCreateInfo,
    const VkAllocationCallbacks* pAllocator,
    VkInstance* pInstance)
{
    // 1. pNext chain에서 VkLayerInstanceCreateInfo 추출
    VkLayerInstanceCreateInfo* layer_info = nullptr;
    for (auto* base = (VkBaseInStructure*)pCreateInfo->pNext; base; base = (VkBaseInStructure*)base->pNext) {
        if (base->sType == VK_STRUCTURE_TYPE_LOADER_INSTANCE_CREATE_INFO) {
            layer_info = (VkLayerInstanceCreateInfo*)base;
            break;
        }
    }
    if (!layer_info) return VK_ERROR_INITIALIZATION_FAILED;

    // 2. next layer의 vkGetInstanceProcAddr 획득
    PFN_vkGetInstanceProcAddr next_gipa =
        layer_info->u.pLayerInfo->pfnNextGetInstanceProcAddr;

    // 3. pLayerInfo를 한 단계 진행시켜서 next layer로 위임
    layer_info->u.pLayerInfo = layer_info->u.pLayerInfo->pNext;
    auto fp_create = (PFN_vkCreateInstance)next_gipa(nullptr, "vkCreateInstance");
    VkResult result = fp_create(pCreateInfo, pAllocator, pInstance);
    if (result != VK_SUCCESS) return result;

    // 4. Instance dispatch table 구성
    auto* data = new LayerInstanceData{};
    data->instance = *pInstance;
    #define LOAD(name) data->dispatch.name = \
        (PFN_vk##name)next_gipa(*pInstance, "vk" #name)
    LOAD(DestroyInstance);
    LOAD(CreateDevice);
    LOAD(EnumeratePhysicalDevices);
    LOAD(GetPhysicalDeviceProperties);
    // ... 필요한 instance-level 함수 전부
    #undef LOAD
    data->dispatch.GetInstanceProcAddr = next_gipa;

    g_instance_map[*pInstance] = data;
    return VK_SUCCESS;
}
```

### 2.2 vkCreateDevice에서 Device Dispatch Table 초기화

```cpp
VkResult layer_vkCreateDevice(
    VkPhysicalDevice physicalDevice,
    const VkDeviceCreateInfo* pCreateInfo,
    const VkAllocationCallbacks* pAllocator,
    VkDevice* pDevice)
{
    // 1. pNext chain에서 VkLayerDeviceCreateInfo 추출
    VkLayerDeviceCreateInfo* layer_info = nullptr;
    for (auto* base = (VkBaseInStructure*)pCreateInfo->pNext; base; base = (VkBaseInStructure*)base->pNext) {
        if (base->sType == VK_STRUCTURE_TYPE_LOADER_DEVICE_CREATE_INFO) {
            layer_info = (VkLayerDeviceCreateInfo*)base;
            break;
        }
    }

    PFN_vkGetDeviceProcAddr next_gdpa =
        layer_info->u.pLayerInfo->pfnNextGetDeviceProcAddr;
    layer_info->u.pLayerInfo = layer_info->u.pLayerInfo->pNext;

    LayerInstanceData* inst = g_instance_map[physicalDevice_to_instance(physicalDevice)];
    VkResult result = inst->dispatch.CreateDevice(physicalDevice, pCreateInfo, pAllocator, pDevice);
    if (result != VK_SUCCESS) return result;

    // 2. Device dispatch table 구성
    auto* data = new LayerDeviceData{};
    data->device = *pDevice;
    data->instance_data = inst;

    #define LOAD(name) data->dispatch.name = \
        (PFN_vk##name)next_gdpa(*pDevice, "vk" #name)
    // 핵심 intercept 함수들
    LOAD(CreateShaderModule);
    LOAD(CreateGraphicsPipelines);
    LOAD(CmdDraw);
    LOAD(CmdDrawIndexed);
    LOAD(CmdBindPipeline);
    LOAD(CreateImage);
    LOAD(CmdCopyBufferToImage);
    LOAD(DestroyDevice);
    // ... 필요한 device-level 함수 전부
    #undef LOAD
    data->dispatch.GetDeviceProcAddr = next_gdpa;

    g_device_map[*pDevice] = data;
    return VK_SUCCESS;
}
```

---

## 3. GetProcAddr 구현

```cpp
VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL
layer_vkGetInstanceProcAddr(VkInstance instance, const char* pName)
{
    // intercept 목록 (이 레이어가 처리할 함수들)
    if (!strcmp(pName, "vkGetInstanceProcAddr"))         return (PFN_vkVoidFunction)layer_vkGetInstanceProcAddr;
    if (!strcmp(pName, "vkCreateInstance"))              return (PFN_vkVoidFunction)layer_vkCreateInstance;
    if (!strcmp(pName, "vkDestroyInstance"))             return (PFN_vkVoidFunction)layer_vkDestroyInstance;
    if (!strcmp(pName, "vkCreateDevice"))                return (PFN_vkVoidFunction)layer_vkCreateDevice;
    if (!strcmp(pName, "vkCreateShaderModule"))          return (PFN_vkVoidFunction)layer_vkCreateShaderModule;
    if (!strcmp(pName, "vkCreateGraphicsPipelines"))     return (PFN_vkVoidFunction)layer_vkCreateGraphicsPipelines;
    // introspection 함수
    if (!strcmp(pName, "vkEnumerateInstanceLayerProperties"))
        return (PFN_vkVoidFunction)layer_vkEnumerateInstanceLayerProperties;

    // 처리하지 않는 함수: next layer로 위임
    if (instance == VK_NULL_HANDLE) return nullptr;
    auto* data = g_instance_map[instance];
    return data ? data->dispatch.GetInstanceProcAddr(instance, pName) : nullptr;
}

VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL
layer_vkGetDeviceProcAddr(VkDevice device, const char* pName)
{
    if (!strcmp(pName, "vkGetDeviceProcAddr"))           return (PFN_vkVoidFunction)layer_vkGetDeviceProcAddr;
    if (!strcmp(pName, "vkCreateShaderModule"))          return (PFN_vkVoidFunction)layer_vkCreateShaderModule;
    if (!strcmp(pName, "vkCreateGraphicsPipelines"))     return (PFN_vkVoidFunction)layer_vkCreateGraphicsPipelines;
    if (!strcmp(pName, "vkCmdDraw"))                     return (PFN_vkVoidFunction)layer_vkCmdDraw;
    if (!strcmp(pName, "vkCmdDrawIndexed"))              return (PFN_vkVoidFunction)layer_vkCmdDrawIndexed;
    if (!strcmp(pName, "vkCmdBindPipeline"))             return (PFN_vkVoidFunction)layer_vkCmdBindPipeline;
    if (!strcmp(pName, "vkCreateImage"))                 return (PFN_vkVoidFunction)layer_vkCreateImage;
    if (!strcmp(pName, "vkCmdCopyBufferToImage"))        return (PFN_vkVoidFunction)layer_vkCmdCopyBufferToImage;
    if (!strcmp(pName, "vkDestroyDevice"))               return (PFN_vkVoidFunction)layer_vkDestroyDevice;

    auto* data = g_device_map[device];
    return data ? data->dispatch.GetDeviceProcAddr(device, pName) : nullptr;
}
```

---

## 4. Loader Protocol — 필수 Export 함수

```cpp
// DLL에서 반드시 export해야 하는 함수들

// 1. 버전 협상 (로더가 제일 먼저 호출)
extern "C" VKAPI_ATTR VkResult VKAPI_CALL
vkNegotiateLoaderLayerInterfaceVersion(VkNegotiateLayerInterface* pVersionStruct)
{
    if (pVersionStruct->loaderLayerInterfaceVersion > 2)
        pVersionStruct->loaderLayerInterfaceVersion = 2;

    pVersionStruct->pfnGetInstanceProcAddr = layer_vkGetInstanceProcAddr;
    pVersionStruct->pfnGetDeviceProcAddr   = layer_vkGetDeviceProcAddr;
    return VK_SUCCESS;
}

// 2. Layer 목록 쿼리
extern "C" VKAPI_ATTR VkResult VKAPI_CALL
vkEnumerateInstanceLayerProperties(uint32_t* pCount, VkLayerProperties* pProps)
{
    static const VkLayerProperties kLayerProps = {
        "VK_LAYER_IGNIS_core",
        VK_API_VERSION_1_4,
        1,
        "IGNIS Modding Layer"
    };
    if (!pProps) { *pCount = 1; return VK_SUCCESS; }
    if (*pCount < 1) return VK_INCOMPLETE;
    pProps[0] = kLayerProps;
    *pCount = 1;
    return VK_SUCCESS;
}

// 3. GetInstanceProcAddr / GetDeviceProcAddr도 export
extern "C" VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL
vkGetInstanceProcAddr(VkInstance instance, const char* pName)
{ return layer_vkGetInstanceProcAddr(instance, pName); }

extern "C" VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL
vkGetDeviceProcAddr(VkDevice device, const char* pName)
{ return layer_vkGetDeviceProcAddr(device, pName); }
```

---

## 5. 셰이더 교체 — vkCreateShaderModule intercept

```cpp
VkResult layer_vkCreateShaderModule(
    VkDevice device,
    const VkShaderModuleCreateInfo* pCreateInfo,
    const VkAllocationCallbacks* pAllocator,
    VkShaderModule* pShaderModule)
{
    auto* dev = g_device_map[device];

    // 1. SPIR-V 해시 계산
    const uint32_t* code = (const uint32_t*)pCreateInfo->pCode;
    size_t word_count = pCreateInfo->codeSize / sizeof(uint32_t);
    uint64_t shader_hash = ignis::hashSpirv({code, code + word_count});

    // 2. 교체 SPIR-V 조회
    VkShaderModuleCreateInfo modified = *pCreateInfo;
    std::vector<uint32_t> replacement_spirv;
    {
        std::shared_lock lock(dev->shader_map_mutex);
        auto it = dev->shader_replacements.find(shader_hash);
        if (it != dev->shader_replacements.end()) {
            replacement_spirv = it->second.spirv;
            modified.codeSize = replacement_spirv.size() * sizeof(uint32_t);
            modified.pCode    = replacement_spirv.data();
        }
    }

    // 3. next layer 호출 (원본 또는 교체 SPIR-V)
    VkResult result = dev->dispatch.CreateShaderModule(device, &modified, pAllocator, pShaderModule);
    if (result != VK_SUCCESS) return result;

    // 4. 모듈 추적 (파이프라인 생성 시 역참조)
    {
        std::unique_lock lock(dev->shader_module_map_mutex);
        dev->shader_module_info[*pShaderModule] = {
            .hash = shader_hash,
            .is_replaced = !replacement_spirv.empty()
        };
    }

    return VK_SUCCESS;
}
```

**intercept 지점 비교:**

| 지점 | 장점 | 단점 |
|------|------|------|
| `vkCreateShaderModule` | 조기 교체, 낮은 오버헤드 | 파이프라인 컨텍스트 미확보 |
| `vkCreateGraphicsPipelines` | 파이프라인 전체 정보 접근 | 이미 컴파일된 상태 |

**ignis-mi 결정:** 두 지점 병행 — `vkCreateShaderModule`에서 SPIR-V 교체, `vkCreateGraphicsPipelines`에서 파이프라인 해시 계산 및 추적.

---

## 6. 파이프라인 해시 생성

```cpp
uint64_t compute_pipeline_hash(const VkGraphicsPipelineCreateInfo* info)
{
    uint64_t h = 14695981039346656037ULL;
    auto mix = [&h](uint64_t v) {
        h ^= v;
        h *= 1099511628211ULL;
    };

    // 셰이더 스테이지 (순서 의존)
    for (uint32_t i = 0; i < info->stageCount; i++) {
        mix((uint64_t)info->pStages[i].module);
        mix((uint64_t)info->pStages[i].stage);
    }

    // Rasterization 상태
    if (info->pRasterizationState) {
        mix(info->pRasterizationState->polygonMode);
        mix(info->pRasterizationState->cullMode);
        mix(info->pRasterizationState->frontFace);
    }

    // Depth-stencil 상태
    if (info->pDepthStencilState) {
        mix(info->pDepthStencilState->depthTestEnable);
        mix((uint64_t)info->pDepthStencilState->depthCompareOp);
    }

    // Color blend 상태
    if (info->pColorBlendState) {
        for (uint32_t i = 0; i < info->pColorBlendState->attachmentCount; i++) {
            const auto& att = info->pColorBlendState->pAttachments[i];
            mix(att.colorWriteMask);
            mix(att.srcColorBlendFactor);
            mix(att.dstColorBlendFactor);
        }
    }

    // Pipeline layout
    mix((uint64_t)info->layout);

    return h;
}
```

---

## 7. Draw Call intercept (Hunting Mode — Developer 빌드 전용)

```cpp
// core/src/dev/hunting.cpp

void layer_vkCmdDraw(
    VkCommandBuffer commandBuffer,
    uint32_t vertexCount, uint32_t instanceCount,
    uint32_t firstVertex, uint32_t firstInstance)
{
    auto* dev = get_device_from_cmd_buf(commandBuffer);
    auto& cb = dev->cb_states[commandBuffer];
    uint64_t draw_id = cb.draw_count++;

    if (dev->hunting.should_skip(draw_id)) {
        return;  // next layer 호출 생략 = 드로우콜 스킵
    }

    dev->dispatch.CmdDraw(commandBuffer, vertexCount, instanceCount,
                           firstVertex, firstInstance);
}

// Command buffer state 추적 (CmdBindPipeline)
void layer_vkCmdBindPipeline(
    VkCommandBuffer commandBuffer,
    VkPipelineBindPoint bindPoint,
    VkPipeline pipeline)
{
    auto* dev = get_device_from_cmd_buf(commandBuffer);
    if (bindPoint == VK_PIPELINE_BIND_POINT_GRAPHICS)
        dev->cb_states[commandBuffer].current_pipeline = pipeline;

    dev->dispatch.CmdBindPipeline(commandBuffer, bindPoint, pipeline);
}
```

no-op stub 헤더 (`core/include/ignis/dev/hunting.h`):
```cpp
#ifdef IGNIS_DEVELOPER
void hunting_on_draw(const DrawCallContext& ctx);
#else
inline void hunting_on_draw(const DrawCallContext&) {}
#endif
```

---

## 8. 텍스처 교체 — vkCreateImage + vkCmdCopyBufferToImage

### 8.1 이미지 생성 추적

```cpp
VkResult layer_vkCreateImage(
    VkDevice device,
    const VkImageCreateInfo* pCreateInfo,
    const VkAllocationCallbacks* pAllocator,
    VkImage* pImage)
{
    auto* dev = g_device_map[device];
    VkResult result = dev->dispatch.CreateImage(device, pCreateInfo, pAllocator, pImage);
    if (result != VK_SUCCESS) return result;

    // 이미지 메타데이터 추적
    std::unique_lock lock(dev->image_map_mutex);
    dev->image_info[*pImage] = {
        .format      = pCreateInfo->format,
        .extent      = pCreateInfo->extent,
        .mip_levels  = pCreateInfo->mipLevels,
        .array_layers= pCreateInfo->arrayLayers,
        // 해시: format + extent + mip + array로 식별
        .hash = compute_image_hash(pCreateInfo)
    };
    return VK_SUCCESS;
}
```

### 8.2 텍스처 데이터 교체

```cpp
void layer_vkCmdCopyBufferToImage(
    VkCommandBuffer commandBuffer,
    VkBuffer srcBuffer, VkImage dstImage,
    VkImageLayout dstImageLayout,
    uint32_t regionCount, const VkBufferImageCopy* pRegions)
{
    auto* dev = get_device_from_cmd_buf(commandBuffer);

    // 교체 텍스처 조회
    VkBuffer replacement_buf = VK_NULL_HANDLE;
    {
        std::shared_lock img_lock(dev->image_map_mutex);
        auto img_it = dev->image_info.find(dstImage);
        if (img_it != dev->image_info.end()) {
            std::shared_lock tex_lock(dev->texture_map_mutex);
            auto tex_it = dev->texture_replacements.find(img_it->second.hash);
            if (tex_it != dev->texture_replacements.end())
                replacement_buf = tex_it->second.buffer;
        }
    }

    dev->dispatch.CmdCopyBufferToImage(
        commandBuffer,
        replacement_buf != VK_NULL_HANDLE ? replacement_buf : srcBuffer,
        dstImage, dstImageLayout, regionCount, pRegions);
}
```

---

## 9. ignis-mi intercept 함수 목록

| 함수 | 목적 | 우선순위 |
|------|------|---------|
| `vkCreateInstance` | Dispatch table 초기화 | P0 |
| `vkDestroyInstance` | 정리 | P0 |
| `vkCreateDevice` | Dispatch table 초기화 | P0 |
| `vkDestroyDevice` | 정리 | P0 |
| `vkCreateShaderModule` | SPIR-V 교체 | P0 |
| `vkCreateGraphicsPipelines` | 파이프라인 해시/추적 | P0 |
| `vkCreateImage` | 텍스처 추적 | P1 |
| `vkCmdCopyBufferToImage` | 텍스처 교체 | P1 |
| `vkCmdBindPipeline` | CB state 추적 | P1 |
| `vkCmdDraw` | Hunting Mode (Dev) | P2 |
| `vkCmdDrawIndexed` | Hunting Mode (Dev) | P2 |
| `vkNegotiateLoaderLayerInterfaceVersion` | Loader protocol | P0 |
| `vkEnumerateInstanceLayerProperties` | Loader protocol | P0 |

---

## 10. 핵심 데이터 구조

```cpp
struct LayerInstanceData {
    VkInstance instance;
    struct {
        PFN_vkGetInstanceProcAddr GetInstanceProcAddr;
        PFN_vkDestroyInstance     DestroyInstance;
        PFN_vkCreateDevice        CreateDevice;
        // ... instance-level 함수들
    } dispatch;
};

struct LayerDeviceData {
    VkDevice device;
    LayerInstanceData* instance_data;

    struct {
        PFN_vkGetDeviceProcAddr      GetDeviceProcAddr;
        PFN_vkDestroyDevice          DestroyDevice;
        PFN_vkCreateShaderModule     CreateShaderModule;
        PFN_vkCreateGraphicsPipelines CreateGraphicsPipelines;
        PFN_vkCmdDraw                CmdDraw;
        PFN_vkCmdDrawIndexed         CmdDrawIndexed;
        PFN_vkCmdBindPipeline        CmdBindPipeline;
        PFN_vkCreateImage            CreateImage;
        PFN_vkCmdCopyBufferToImage   CmdCopyBufferToImage;
    } dispatch;

    // Shader 추적
    std::shared_mutex shader_map_mutex;
    std::unordered_map<uint64_t, ShaderReplacement> shader_replacements; // hash → SPIR-V
    std::shared_mutex shader_module_map_mutex;
    std::unordered_map<VkShaderModule, ShaderModuleInfo> shader_module_info;

    // Pipeline 추적
    std::shared_mutex pipeline_map_mutex;
    std::unordered_map<VkPipeline, uint64_t> pipeline_hash_map;

    // Texture 추적
    std::shared_mutex image_map_mutex;
    std::unordered_map<VkImage, ImageInfo> image_info;
    std::shared_mutex texture_map_mutex;
    std::unordered_map<uint64_t, TextureReplacement> texture_replacements; // hash → buffer

    // Command buffer state
    std::shared_mutex cb_state_mutex;
    std::unordered_map<VkCommandBuffer, CommandBufferState> cb_states;
};

// 전역 맵
inline std::unordered_map<VkInstance, LayerInstanceData*> g_instance_map;
inline std::unordered_map<VkDevice,   LayerDeviceData*>   g_device_map;
inline std::shared_mutex g_instance_map_mutex;
inline std::shared_mutex g_device_map_mutex;
```

---

## 11. 쓰레드 안전성 원칙

- 모든 전역 맵에 `shared_mutex` 적용 (read-heavy 워크로드)
- draw call intercept에서는 read lock만 (hot path — 성능 우선)
- shader/texture 교체 맵 업데이트 시에만 write lock

---

## 참고 자료

- [Vulkan Loader Layer Interface](https://github.com/KhronosGroup/Vulkan-Loader/blob/main/docs/LoaderLayerInterface.md)
- [RenderDoc Vulkan Layer Guide](https://renderdoc.org/vulkan-layer-guide.html)
- [Vulkan Validation Layers (Reference)](https://github.com/KhronosGroup/Vulkan-ValidationLayers)
- [vk_layer_dispatch_table.h](https://github.com/KhronosGroup/Vulkan-Loader/blob/main/loader/generated/vk_layer_dispatch_table.h)
