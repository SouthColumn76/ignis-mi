# SPIR-V / SPIRV-Cross / DXC 기술 조사

> ignis-mi SRS 및 아키텍처 설계를 위한 기술 레퍼런스
> 출처: SPIRV-Cross GitHub, Khronos SPIR-V Spec, DXC Wiki, Vulkan Tutorial

---

## 1. SPIRV-Cross 런타임 API

### 1.1 Compiler 초기화

```cpp
#include <spirv_cross/spirv_cross.hpp>
#include <spirv_cross/spirv_glsl.hpp>
#include <spirv_cross/spirv_hlsl.hpp>

// SPIR-V blob (uint32_t 벡터)에서 Compiler 생성
std::vector<uint32_t> spirv_blob = /* ... */;

spirv_cross::Compiler          compiler(spirv_blob);      // 기본 (리플렉션용)
spirv_cross::CompilerGLSL  glsl_compiler(spirv_blob);     // GLSL 디컴파일용
spirv_cross::CompilerHLSL  hlsl_compiler(spirv_blob);     // HLSL 디컴파일용
```

### 1.2 ShaderResources 조회

```cpp
spirv_cross::ShaderResources res = compiler.get_shader_resources();

// Uniform Buffer
for (const auto& ub : res.uniform_buffers) {
    uint32_t set     = compiler.get_decoration(ub.id, spv::DecorationDescriptorSet);
    uint32_t binding = compiler.get_decoration(ub.id, spv::DecorationBinding);
    // ub.name, set, binding
}

// Sampled Image (Texture)
for (const auto& img : res.sampled_images) {
    uint32_t set     = compiler.get_decoration(img.id, spv::DecorationDescriptorSet);
    uint32_t binding = compiler.get_decoration(img.id, spv::DecorationBinding);
}

// Storage Buffer (SSBO)
for (const auto& sb : res.storage_buffers) {
    uint32_t binding = compiler.get_decoration(sb.id, spv::DecorationBinding);
}

// Push Constants
for (const auto& pc : res.push_constant_buffers) {
    const auto& type = compiler.get_type(pc.base_type_id);
    // type.member_types.size() = 멤버 수
}
```

### 1.3 Entry Point 조회

```cpp
auto entry_points = compiler.get_entry_points_and_stages();
for (const auto& ep : entry_points) {
    // ep.name, ep.execution_model (spv::ExecutionModelVertex 등)
}

// 특정 entry point 선택 (리플렉션 전 설정 필요)
compiler.set_entry_point("main", spv::ExecutionModelFragment);
```

### 1.4 GLSL / HLSL 디컴파일

```cpp
// GLSL
spirv_cross::CompilerGLSL::Options glsl_opts;
glsl_opts.version = 450;
glsl_opts.es = false;
glsl_compiler.set_common_options(glsl_opts);
std::string glsl_source = glsl_compiler.compile();

// HLSL
spirv_cross::CompilerHLSL::Options hlsl_opts;
hlsl_opts.shader_model = 50;  // SM 5.0
hlsl_compiler.set_common_options(hlsl_opts);
std::string hlsl_source = hlsl_compiler.compile();
```

### 1.5 Decoration 수정 (바인딩 번호 재매핑)

```cpp
// 기존 바인딩 제거 후 새 바인딩 설정
compiler.unset_decoration(resource.id, spv::DecorationBinding);
compiler.set_decoration(resource.id, spv::DecorationBinding, new_binding);

compiler.unset_decoration(resource.id, spv::DecorationDescriptorSet);
compiler.set_decoration(resource.id, spv::DecorationDescriptorSet, new_set);
```

---

## 2. SPIR-V 바이너리 구조

### 2.1 헤더 (5 × uint32_t = 20 bytes)

```
Word 0: Magic Number     0x07230203
Word 1: Version          0x00010300 (v1.3), 0x00010400 (v1.4)
Word 2: Generator Magic  Tool ID (예: DXC = 0x000A0007)
Word 3: Bound            유효 ID 상한 (max_id + 1)
Word 4: Schema           예약 (항상 0)
```

```cpp
bool is_valid_spirv(const std::vector<uint32_t>& blob) {
    return blob.size() >= 5 && blob[0] == 0x07230203;
}
```

### 2.2 명령어 포맷

헤더 이후 모든 데이터는 가변 길이 명령어:

```
First Word: [word_count(16비트)] | [opcode(16비트)]
Subsequent Words: 명령어별 피연산자
```

```cpp
size_t idx = 5;  // 헤더 건너뜀
while (idx < spirv.size()) {
    uint16_t word_count = spirv[idx] >> 16;
    uint16_t opcode     = spirv[idx] & 0xFFFF;
    // 처리 ...
    idx += word_count;
}
```

### 2.3 모딩 툴 관련 주요 OpCode

| OpCode | ID | 용도 |
|--------|-----|------|
| OpEntryPoint | 15 | 셰이더 진입점 정의 |
| OpTypeImage | 25 | 이미지 타입 (텍스처 바인딩 추적) |
| OpTypeSampledImage | 27 | 샘플러 타입 |
| OpDecorate | 71 | ID에 메타데이터 (binding/set) |
| OpMemberDecorate | 72 | Struct 멤버에 메타데이터 (layout) |

### 2.4 안정적인 SPIR-V 해싱 전략

**전체 blob 해싱은 권장하지 않음** — 컴파일러/최적화 옵션이 달라져도 semantics가 같으면 같은 해시여야 하기 때문.

**권장: Type + Decoration 섹션만 해싱**

```cpp
// OpCode 범위: 19~30 = Type 정의, 71~72 = Decoration
uint64_t hash_spirv_stable(const std::vector<uint32_t>& spirv) {
    XXH64_state_t* state = XXH64_createState();
    XXH64_reset(state, 0);
    XXH64_update(state, spirv.data(), 5 * sizeof(uint32_t));  // 헤더

    size_t idx = 5;
    while (idx < spirv.size()) {
        uint16_t wc = spirv[idx] >> 16;
        uint16_t op = spirv[idx] & 0xFFFF;
        if ((op >= 19 && op <= 30) || op == 71 || op == 72)
            XXH64_update(state, &spirv[idx], wc * sizeof(uint32_t));
        idx += wc;
    }

    auto h = XXH64_digest(state);
    XXH64_freeState(state);
    return h;
}
```

> **ignis-mi 결정:** 현재 `hashSpirv()`는 전체 blob을 해싱한다. 해시 충돌/불일치 문제가 실제로 발생하면 위 안정적 해싱 방식으로 교체한다.

---

## 3. vkCreateShaderModule에서 SPIR-V 교체 흐름

```cpp
VkResult layer_vkCreateShaderModule(
    VkDevice device,
    const VkShaderModuleCreateInfo* pCreateInfo,
    const VkAllocationCallbacks* pAllocator,
    VkShaderModule* pShaderModule)
{
    // 1. 해시 계산
    const uint32_t* code = (const uint32_t*)pCreateInfo->pCode;
    size_t words = pCreateInfo->codeSize / 4;
    uint64_t hash = ignis::hashSpirv({code, code + words});

    // 2. 교체 SPIR-V 조회
    VkShaderModuleCreateInfo modified = *pCreateInfo;
    std::vector<uint32_t> replacement;
    {
        std::shared_lock lock(shader_map_mutex);
        auto it = shader_replacements.find(hash);
        if (it != shader_replacements.end()) {
            replacement = it->second.spirv;
            // SPIR-V 유효성 검증
            if (validate_spirv(replacement)) {
                modified.codeSize = replacement.size() * 4;
                modified.pCode    = replacement.data();
            }
        }
    }

    // 3. next layer 호출
    VkResult r = dev->dispatch.CreateShaderModule(device, &modified, pAllocator, pShaderModule);
    if (r != VK_SUCCESS) return r;

    // 4. 모듈 추적 (파이프라인 생성 시 역참조)
    {
        std::unique_lock lock(module_map_mutex);
        shader_module_info[*pShaderModule] = { .hash = hash, .is_replaced = !replacement.empty() };
    }
    return VK_SUCCESS;
}
```

### 3.1 SPIR-V 검증 (SPIRV-Tools)

```cpp
#include <spirv-tools/libspirv.hpp>

bool validate_spirv(const std::vector<uint32_t>& spirv) {
    spvtools::SpirvTools tools(SPV_ENV_VULKAN_1_3);
    std::string msg;
    tools.SetMessageConsumer([&msg](spv_message_level_t, const char*, const spv_position_t&, const char* m) {
        msg += m; msg += '\n';
    });
    bool ok = tools.Validate(spirv);
    if (!ok) spdlog::error("SPIR-V invalid:\n{}", msg);
    return ok;
}
```

---

## 4. DXC — HLSL → SPIR-V 컴파일

### 4.1 DLL 동적 로드 (Windows)

```cpp
#include <dxcapi.h>

HMODULE dxc_dll = LoadLibraryW(L"dxcompiler.dll");
auto dxc_create = (DxcCreateInstanceProc)GetProcAddress(dxc_dll, "DxcCreateInstance");

IDxcUtils*     utils    = nullptr;
IDxcCompiler3* compiler = nullptr;
dxc_create(CLSID_DxcUtils,    IID_PPV_ARGS(&utils));
dxc_create(CLSID_DxcCompiler, IID_PPV_ARGS(&compiler));
```

### 4.2 HLSL → SPIR-V 컴파일

```cpp
std::vector<uint32_t> compile_hlsl_to_spirv(
    IDxcUtils* utils, IDxcCompiler3* compiler,
    const std::string& hlsl,
    const std::string& entry,   // e.g. "main"
    const std::string& profile) // e.g. "ps_6_0"
{
    // 1. HLSL 소스 → blob
    IDxcBlobEncoding* src_blob = nullptr;
    utils->CreateBlob(hlsl.c_str(), hlsl.size(), CP_UTF8, &src_blob);

    DxcBuffer src_buf{ src_blob->GetBufferPointer(), src_blob->GetBufferSize(), DXC_CP_UTF8 };

    // 2. 컴파일 인수
    std::wstring ep(entry.begin(), entry.end());
    std::wstring pf(profile.begin(), profile.end());
    std::vector<const wchar_t*> args = {
        L"-spirv",
        L"-fspv-target-env=vulkan1.3",
        L"-O3",
        L"-E", ep.c_str(),
        L"-T", pf.c_str(),
    };

    // 3. 컴파일
    IDxcIncludeHandler* inc = nullptr;
    utils->CreateDefaultIncludeHandler(&inc);

    IDxcResult* result = nullptr;
    compiler->Compile(&src_buf, args.data(), (UINT32)args.size(), inc, IID_PPV_ARGS(&result));
    inc->Release(); src_blob->Release();

    // 4. 에러 확인
    HRESULT status;
    result->GetStatus(&status);
    if (FAILED(status)) {
        IDxcBlobUtf8* errs = nullptr;
        result->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(&errs), nullptr);
        if (errs) { spdlog::error("DXC: {}", errs->GetStringPointer()); errs->Release(); }
        result->Release();
        return {};
    }

    // 5. SPIR-V 추출
    IDxcBlob* spv_blob = nullptr;
    result->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(&spv_blob), nullptr);
    result->Release();

    const uint32_t* data = (const uint32_t*)spv_blob->GetBufferPointer();
    size_t words = spv_blob->GetBufferSize() / 4;
    std::vector<uint32_t> spirv(data, data + words);
    spv_blob->Release();
    return spirv;
}
```

### 4.3 주요 DXC 컴파일 플래그

| 플래그 | 설명 |
|--------|------|
| `-spirv` | SPIR-V 출력 |
| `-fspv-target-env=vulkan1.3` | Vulkan 1.3 대상 |
| `-E <entry>` | Entry point 이름 |
| `-T <profile>` | 셰이더 모델 (`ps_6_0`, `vs_6_0`, `cs_6_0` 등) |
| `-O0` ~ `-O3` | 최적화 레벨 |
| `-Qstrip_debug` | 디버그 정보 제거 |
| `-D NAME=VAL` | 전처리기 매크로 |
| `-I <path>` | Include 검색 경로 |
| `-enable-16bit-types` | 16비트 타입 지원 |

---

## 5. 텍스처 포맷 처리

### 5.1 VkFormat ↔ 파일 포맷 대응표

| 파일 포맷 | Vulkan Format | 압축 |
|---------|--------------|------|
| PNG RGBA 8비트 | `VK_FORMAT_R8G8B8A8_UNORM` | 없음 |
| PNG RGBA sRGB | `VK_FORMAT_R8G8B8A8_SRGB` | 없음 |
| DDS DXT1 | `VK_FORMAT_BC1_RGB_UNORM_BLOCK` | BC1 |
| DDS DXT5 | `VK_FORMAT_BC3_UNORM_BLOCK` | BC3 |
| DDS BC7 | `VK_FORMAT_BC7_UNORM_BLOCK` | BC7 |
| DDS ATI2/BC5 | `VK_FORMAT_BC5_UNORM_BLOCK` | BC5 |

### 5.2 DDS FourCC → VkFormat 변환

```cpp
VkFormat dds_fourcc_to_vk(uint32_t fourcc) {
    switch (fourcc) {
        case 0x31545844: return VK_FORMAT_BC1_RGB_UNORM_BLOCK;  // "DXT1"
        case 0x33545844: return VK_FORMAT_BC2_UNORM_BLOCK;       // "DXT3"
        case 0x35545844: return VK_FORMAT_BC3_UNORM_BLOCK;       // "DXT5"
        case 0x34495441: return VK_FORMAT_BC4_UNORM_BLOCK;       // "ATI4"
        case 0x35495441: return VK_FORMAT_BC5_UNORM_BLOCK;       // "ATI5"
        default:         return VK_FORMAT_UNDEFINED;
    }
}
```

### 5.3 Mipmap 자동 생성

```cpp
// Mipmap 레벨 수 계산
uint32_t mip_levels(uint32_t w, uint32_t h) {
    return (uint32_t)std::floor(std::log2(std::max(w, h))) + 1;
}

// VkCmdBlitImage를 사용한 downsampling (GPU 가속)
// 1. 이전 mip → TRANSFER_SRC
// 2. vkCmdBlitImage (VK_FILTER_LINEAR)
// 3. 현재 mip → SHADER_READ_ONLY
// (반복)
```

DDS 파일이 이미 mipmap을 포함하는 경우 생성 불필요 — `dds.header.mip_map_count` 사용.

---

## 6. ignis-mi 통합 요약

| 기술 | 사용 위치 | 용도 |
|------|---------|------|
| SPIRV-Cross | `core/src/shader.cpp` | 셰이더 리플렉션, 디컴파일, SPIR-V Inspector |
| SPIRV-Tools | `core/src/shader.cpp` | 교체 SPIR-V 유효성 검증 |
| DXC | `python/migration/shader_convert.py` (C++ wrapper) | HLSL → SPIR-V 마이그레이션 툴 |
| stb_image / Pillow | `core/src/texture.cpp` / `python/` | PNG 텍스처 로드 |
| DDS 파서 | `core/src/texture.cpp` | BC1~BC7 압축 텍스처 로드 |

### SPIR-V 해시 결정

현재 `ignis::hashSpirv()` — 전체 blob xxHash64. 충돌/불일치 문제 발생 시 Type+Decoration 섹션만 해싱하는 `hash_spirv_stable()`로 교체 예정.

---

## 참고 자료

- [SPIRV-Cross GitHub](https://github.com/KhronosGroup/SPIRV-Cross)
- [SPIR-V Specification](https://registry.khronos.org/SPIR-V/specs/unified1/SPIRV.html)
- [SPIRV-Tools GitHub](https://github.com/KhronosGroup/SPIRV-Tools)
- [DXC Repository](https://github.com/microsoft/DirectXShaderCompiler)
- [DXC C++ API (Simon Coenen)](https://simoncoenen.com/blog/programming/graphics/DxcCompiling)
- [Vulkan Tutorial - Mipmap Generation](https://vulkan-tutorial.com/Generating_Mipmaps)
- [SPIR-V Guide (Khronos)](https://github.com/KhronosGroup/SPIRV-Guide)
