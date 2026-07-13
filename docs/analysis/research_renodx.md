# RenoDX 상세 조사 보고서

> ignis-mi 요구사항 분석용 — Step 1 조사 결과
> 참고: clshortfuse/renodx GitHub, DeepWiki

---

## 1. 개요

- **저장소:** https://github.com/clshortfuse/renodx
- **풀네임:** Renovation Engine for DirectX Games
- **언어:** HLSL 84.5%, C++ 13.9%
- **삽입 방식:** ReShade Addon API 위에서 동작 (`.addon64` 파일)

---

## 2. 삽입 메커니즘

ReShade(full add-on support 빌드)의 addon API를 재사용. 직접 DLL 인젝션 없음.

```
ReShade (dxgi.dll / d3d11.dll Proxy)
  └→ RenoDX addon (.addon64)
       ├→ OnInitPipeline: 셰이더 CRC32 계산 + 교체 대상 등록
       ├→ OnBindPipeline: 원본 대신 교체 셰이더 바인딩
       ├→ OnDraw*: constant buffer 인젝션
       └→ OnPresent: 최종 후처리
```

**지원 API:** DX11 (b13 레지스터), DX12 (b13 space50)
**Vulkan 직접 지원 없음** — ReShade Vulkan addon으로 간접 동작 가능하나 안정성 낮음

---

## 3. HDR 스왑체인 업그레이드

### 핵심 아이디어

게임의 SDR 출력을 후처리하는 것이 아니라, **SDR 변환 이전의 원본 HDR 신호를 가로채서** 자체 톤매핑을 적용. SDR 토너매퍼가 클리핑한 정보를 복구 가능.

### 스왑체인 포맷 업그레이드

```cpp
renodx::mods::swapchain::swap_chain_upgrade_targets.push_back({
  .old_format = reshade::api::format::r8g8b8a8_unorm,
  .new_format = reshade::api::format::r16g16b16a16_float,  // scRGB
});
```

- `R8G8B8A8_UNORM` → `R16G16B16A16_FLOAT`
- `R10G10B10A2_UNORM` → `R16G16B16A16_FLOAT`
- HDR10 출력 시 `SetUseHDR10()` 호출

---

## 4. 셰이더 교체 시스템

### 셰이더 명명 규칙

```
{CRC32_hex}.{shader_model}.hlsl
예: 0xC0DEC0DE.ps_6_6.hlsl
```

빌드 시스템이 CRC32와 셰이더 모델을 파일명에서 추출 → `embed/{CRC32}.h` 자동 생성.

### 교체 등록 (addon.cpp)

```cpp
renodx::mods::shader::CustomShaders custom_shaders = {
  CustomShaderEntry(0xC0DEC0DE),       // 일반 셰이더 교체
  CustomSwapchainShader(0xDEADBEEF),   // 스왑체인 셰이더 교체
};

renodx::mods::shader::force_pipeline_cloning = true;
renodx::mods::shader::expected_constant_buffer_space = 50;
renodx::mods::shader::expected_constant_buffer_index = 13;
```

---

## 5. 슬라이더 → 셰이더 파라미터 전달

### ShaderInjectData 구조체 (shared.h)

```cpp
struct ShaderInjectData {
  float peak_white_nits;
  float diffuse_white_nits;
  float tone_map_type;        // 톤매퍼 선택 (Vanilla/None/ACES/RenoDRT)
  float tone_map_exposure;
  float tone_map_highlights;
  float tone_map_shadows;
  float tone_map_contrast;
  float tone_map_saturation;
  float color_grade_strength;
  float gamma_correction;
  float swap_chain_encoding;
  // ... 총 30여 개 파라미터
};
```

DX11: `b13` constant buffer 레지스터에 자동 업로드
DX12: `b13 space50`

### 슬라이더 정의 (addon.cpp)

```cpp
renodx::utils::settings::Settings settings = {
  new renodx::utils::settings::Setting{
    .key = "ToneMapType",
    .binding = &shader_injection.tone_map_type,  // 구조체 필드 직접 바인딩
    .value_type = SettingValueType::INTEGER,
    .default_value = 3.f,
    .label = "Tone Mapper",
    .labels = {"Vanilla", "None", "ACES", "RenoDRT"},
    .is_visible = []() { return current_settings_mode >= 1; },
  },
  new renodx::utils::settings::Setting{
    .key = "PeakWhiteNits",
    .binding = &shader_injection.peak_white_nits,
    .default_value = 1000.f,
    .label = "Peak Brightness",
  },
};
```

슬라이더 값 변경 → 구조체 업데이트 → 다음 `OnDraw*`에서 constant buffer로 GPU 전송.

---

## 6. 인게임 UI

ReShade UI 시스템 위에 자동 생성. `Settings` 구조체 정의만 하면 ImGui 위젯 자동 렌더링.
- Float → 슬라이더
- Integer + labels → 드롭다운
- Boolean → 체크박스
- 기본 단축키: HOME 키로 오버레이 토글

---

## 7. 셰이더 유틸리티 라이브러리 (src/shaders/)

```
renodx.hlsl              — 메인 인클루드
tonemap.hlsl             — RenoDRT, ACES 등 톤매핑
inverse_tonemap.hlsl     — 역 톤매핑 (SDR→HDR 복구)
color.hlsl               — 색상 연산
color_convert.hlsl       — BT.709/BT.2020/DCI-P3 변환
colorgrade.hlsl          — 색 보정
lut.hlsl                 — LUT 처리
```

교체 셰이더에서 `#include "renodx.hlsl"` 한 줄로 모두 사용 가능.

---

## 8. 새 게임 지원 추가 방법

```
src/games/{game_name}/
├── addon.cpp              — C++ addon 본체
├── shared.h               — ShaderInjectData 구조체
└── {CRC32}.{target}.hlsl  — 교체 셰이더들
```

1. `renodx-devkit.addon64`로 실행 중인 게임 셰이더 덤프
2. `decomp.exe`로 셰이더 디컴파일
3. 프레임 끝에서 역방향으로: 스왑체인 → 톤매핑 셰이더 작업
4. `CustomShaderEntry(CRC32)` 등록
5. CMake 빌드 → `renodx-{game}.addon64` 생성

---

## 9. 지원 게임 현황

200개+ 게임 지원. **앤드필드/명조 공식 미지원** (ACE 안티치트 이슈).

UE4/UE5/Unity Generic addon — 개별 셰이더 교체 없이 스왑체인 포맷 업그레이드만으로도 동작하는 경우 多.

---

## 10. 알려진 한계점

| 항목 | 내용 |
|------|------|
| **Vulkan 직접 지원 없음** | DX 전용. ReShade Vulkan addon 경유 가능하나 불안정 |
| **안티치트** | EAC/BattlEye 온라인 환경 차단 |
| **셰이더 CRC32 변경** | 게임 패치 시 재매칭 필요 |
| **ReShade 의존** | 독립 실행 불가 |

---

## 11. ignis-mi 설계 시사점

| RenoDX 패턴 | ignis-mi 대응 |
|------------|--------------|
| CRC32 기반 셰이더 매칭 | SPIR-V 해시 기반 매칭 |
| `b13 space50` constant buffer | Vulkan push constant / descriptor set |
| `ShaderInjectData` 구조체 | 동일 개념 — SPIR-V push constant layout 정의 |
| ImGui via ReShade | 직접 ImGui + Vulkan 렌더 패스 |
| SDR 이전 신호 인터셉트 | Vulkan render pass attachment `R16G16B16A16_SFLOAT` |
| 슬라이더 → 구조체 → GPU 자동 전송 | 동일 패턴 채택 가능 |
| `Custom{Swapchain}ShaderEntry` 등록 패턴 | `[ShaderOverride*]` ini 섹션 등록과 통합 |
