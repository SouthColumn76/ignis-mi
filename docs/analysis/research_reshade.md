# ReShade 상세 조사 보고서

> ignis-mi 요구사항 분석용 — Step 1 조사 결과
> 참고: crosire/reshade GitHub, ReShade 공식 문서

---

## 1. 개요

- **저장소:** https://github.com/crosire/reshade
- **삽입 방식:** DX — DLL 프록시 / Vulkan — Implicit Vulkan Layer (레지스트리 등록)
- **두 빌드:** 일반 빌드 (EAC 화이트리스트) / 애드온 지원 빌드 (addon API 활성화)

---

## 2. 포스트프로세싱 셰이더 시스템 (.fx)

- HLSL 기반 자체 방언 ReShade FX (RFXSL)
- `texture`, `sampler`, `technique`, `pass` 키워드 추가
- 런타임 컴파일, `effect_runtime` 객체로 관리
- 프리셋: `.ini` 파일 기반 (활성 technique + uniform 값 저장)

---

## 3. 인게임 오버레이

- **단축키:** HOME 키로 열기/닫기
- **탭 구성:** Home, Add-ons, Settings, Statistics, Log, About
- **컨트롤:** technique 체크박스, uniform 슬라이더/체크박스/컬러피커, 프리셋 드롭다운
- **입력 처리 모드:** 0=통과 / 1=커서 위치 기반 차단 / 2=오버레이 중 전체 차단

---

## 4. 애드온 API 상세

### 4.1 애드온 구조

header-only API. `reshade.hpp` include만 하면 됨. `.dll` → `.addon64`로 이름 변경 후 게임 폴더에 배치.

```cpp
#include <reshade.hpp>

static void on_present(reshade::api::command_queue* queue,
                       reshade::api::swapchain* swapchain, ...)
{
    reshade::api::resource back_buf = swapchain->get_current_back_buffer();
    // 백버퍼 작업
}

static void on_overlay(reshade::api::effect_runtime* runtime)
{
    ImGui::Text("Hello from addon!");
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD fdwReason, LPVOID)
{
    if (fdwReason == DLL_PROCESS_ATTACH) {
        if (!reshade::register_addon(hModule)) return FALSE;
        reshade::register_event<reshade::addon_event::present>(on_present);
        reshade::register_overlay("My Addon", on_overlay);
    } else if (fdwReason == DLL_PROCESS_DETACH) {
        reshade::unregister_event<reshade::addon_event::present>(on_present);
        reshade::unregister_overlay("My Addon", on_overlay);
        reshade::unregister_addon(hModule);
    }
    return TRUE;
}
```

### 4.2 핵심 콜백 이벤트 목록

**bool 반환 이벤트 — `true` 반환 시 원본 호출 취소 가능**

| 이벤트 | 시그니처 | 용도 |
|--------|---------|------|
| `draw` | `bool(command_list*, vertex_count, ...)` | 드로우콜 취소/수정 |
| `draw_indexed` | `bool(command_list*, index_count, ...)` | 인덱스 드로우 취소 |
| `create_resource` | `bool(device*, resource_desc&, ...)` | 리소스 생성 가로채기 |
| `create_pipeline` | `bool(device*, pipeline_layout, ...)` | 파이프라인 생성 가로채기 |
| `begin_render_pass` | `bool(command_list*, ...)` | 렌더패스 가로채기 |

**void 반환 이벤트 — 관찰 전용**

| 이벤트 | 시그니처 | 용도 |
|--------|---------|------|
| `present` | `void(command_queue*, swapchain*, ...)` | 프레임 제출 직전 |
| `finish_present` | `void(command_queue*, swapchain*)` | 프레임 제출 완료 후 |
| `init_device` / `destroy_device` | `void(device*)` | 디바이스 수명주기 |
| `init_swapchain` / `destroy_swapchain` | `void(swapchain*, bool resize)` | 스왑체인 수명주기 |
| `init_pipeline` | `void(device*, pipeline_layout, ...)` | 파이프라인 초기화 추적 |
| `bind_pipeline` | `void(command_list*, stage, pipeline)` | 파이프라인 바인딩 추적 |
| `init_resource` | `void(device*, resource_desc, ...)` | 리소스 생성 추적 |
| `update_texture_region` | `void(device*, ...)` | 텍스처 업로드 추적 |
| `reshade_overlay` | `void(effect_runtime*)` | 항상 그려지는 ImGui 윈도우 |
| `reshade_begin_effects` | `void(effect_runtime*, ...)` | 이펙트 적용 시작 |

**레이트레이싱 이벤트 (6.0+)**
`build_acceleration_structure`, `dispatch_rays`, `copy_acceleration_structure`

### 4.3 리소스 접근 추상화

```cpp
// 리소스 생성
reshade::api::resource_desc desc{};
desc.type = reshade::api::resource_type::texture_2d;
desc.texture = { 1920, 1080, 1, 1, reshade::api::format::r8g8b8a8_unorm };
desc.usage = reshade::api::resource_usage::render_target;
reshade::api::resource res{};
device->create_resource(desc, nullptr, reshade::api::resource_usage::render_target, &res);

// 백버퍼 접근
reshade::api::resource back_buf = swapchain->get_current_back_buffer();
reshade::api::resource_view rtv = swapchain->get_current_back_buffer_target(false);

// 리소스 복사
cmd_list->copy_resource(src, dst);
```

D3D9/10/11/12, OpenGL, Vulkan을 동일 인터페이스로 처리.

### 4.4 API 버전 관리

ImGui 버전이 정확히 맞아야 함 (버전 불일치 → 컴파일 에러):
- ReShade 6.0: ImGui 1.90
- ReShade 6.1: ImGui 1.90.4

---

## 5. Vulkan 지원 상세

### 5.1 삽입 방식: Implicit Vulkan Layer

```
Windows Registry:
HKLM\SOFTWARE\Khronos\Vulkan\ImplicitLayers
  → C:\ProgramData\ReShade\ReShade64.json
```

DLL: `C:\ProgramData\ReShade\ReShade64.dll`

```
Application → Vulkan Loader → [ReShade Layer] → Driver
```

### 5.2 인터셉트 대상 함수

```
vkCreateInstance / vkDestroyInstance
vkCreateDevice / vkDestroyDevice
vkCreateSwapchainKHR / vkDestroySwapchainKHR
vkQueuePresentKHR          ← 이펙트 적용 핵심 진입점
vkCreateCommandPool, vkAllocateCommandBuffers 등
```

### 5.3 DX11 대비 Vulkan 차이점

| 항목 | DX11 | Vulkan |
|------|------|--------|
| 주입 방식 | DLL 프록시 | Implicit Layer (레지스트리) |
| 설치 범위 | 게임 폴더 | 시스템 전역 |
| 커맨드 모델 | 즉시 모드 | 명시적 커맨드 버퍼 |
| 리소스 배리어 | 자동 | 명시적 `barrier` 이벤트 |
| 렌더패스 | 없음 | `begin_render_pass` 이벤트 |

### 5.4 Vulkan 핵심 구현 패턴

**Immediate Command List:** Vulkan에 암시적 커맨드가 없으므로, 오버레이/이펙트 렌더링용 별도 커맨드 버퍼를 그래픽 큐마다 유지. Present 직전에 플러시.

**Private Data:** `VK_EXT_private_data`로 Vulkan 오브젝트에 ReShade 내부 데이터 첨부.

**스왑체인 이미지 플래그 강제 추가:**
```
VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT
VK_IMAGE_USAGE_TRANSFER_SRC_BIT
```

**디스패치 테이블:** Device별 커스텀 디스패치 테이블 유지 → 재귀 호출 방지.

---

## 6. 인게임 UI 구현

### 6.1 ImGui 사용

Dear ImGui docking branch 내장. 애드온은 별도 링크 불필요 — ReShade ImGui 컨텍스트 공유.

### 6.2 오버레이 등록 방법

```cpp
// 방법 1: ReShade 설정 탭에 위젯 추가
reshade::register_overlay(nullptr, [](reshade::api::effect_runtime* runtime) {
    ImGui::SliderFloat("Parameter", &value, 0.0f, 1.0f);
});

// 방법 2: 독립 탭 창 (ReShade 오버레이 열렸을 때만)
reshade::register_overlay("My Addon Window", [](reshade::api::effect_runtime* runtime) {
    ImGui::Text("Content here");
});

// 방법 3: 항상 그려지는 독립 윈도우
reshade::register_event<reshade::addon_event::reshade_overlay>(
    [](reshade::api::effect_runtime* runtime) {
        ImGui::Begin("Always-On Overlay");
        ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
        ImGui::End();
    });
```

> `register_overlay`는 ReShade 오버레이가 열린 상태에서만 콜백 호출.
> `reshade_overlay` 이벤트는 항상 호출 → `ImGui::Begin`/`End` 여기서 직접 사용.

### 6.3 키 입력 처리

```cpp
static void on_overlay(reshade::api::effect_runtime* runtime) {
    if (runtime->is_key_pressed(VK_F5))
        toggle_feature();
    if (ImGui::IsKeyPressed(ImGuiKey_F5))
        toggle_feature();
}
```

---

## 7. 빌드 모드 분리 전략

| 항목 | 일반 빌드 | 애드온 지원 빌드 |
|------|---------|----------------|
| CMake | `WITH_ADDON_API=OFF` | `WITH_ADDON_API=ON` |
| `.addon` 로드 | 불가 | 가능 |
| 네트워크 감지 시 | 깊이 버퍼만 차단 | addon 이벤트 전체 차단 |
| 안티치트 | EAC 화이트리스트 | 허용 안 됨 |
| 용도 | 싱글/멀티 | 싱글플레이어 전용 |

**안티치트 전략 요약:**
1. 네트워크 감지 시 위험 기능 비활성화 (공식 빌드 내장)
2. 위험 기능(addon API, 깊이 버퍼)을 별도 빌드로 격리
3. 서명된 바이너리 → EAC 화이트리스트 등록

---

## 8. 버전별 주요 변경사항

| 버전 | 주요 변경 |
|------|---------|
| **5.0** | addon API 최초 공개 |
| **6.0** | 레이트레이싱 addon API, 메시 셰이더, 펜스 동기화, 컬러스페이스 API |
| **6.1** | 디스크립터 타입 분리(breaking), 배열 config 읽기/쓰기 |
| **6.5~6.7** | `update_*_region_command`, `finish_present` 이벤트, proxy 체이닝 |

---

## 9. 알려진 한계점

| 항목 | 내용 |
|------|------|
| **ImGui 버전 일치** | 버전 불일치 시 크래시. 정확한 버전 맞춰야 함 |
| **스레드 안전성** | 콜백 스레드 동기화는 addon 책임 |
| **bool 이벤트 충돌** | 여러 addon이 같은 이벤트에서 true 반환 → undefined behavior |
| **addon 빌드 멀티플레이어 금지** | EAC/VAC/BattlEye 모두 addon 빌드 차단 |
| **Vulkan 레이어 감지** | 일부 안티치트가 시스템 등록 레이어 목록 스캔 |

---

## 10. ignis-mi 설계 시사점

| ReShade 패턴 | ignis-mi 대응 |
|-------------|--------------|
| bool 반환 이벤트로 원본 호출 취소 | Vulkan layer에서 next chain 호출 생략으로 동일 구현 |
| `resource`/`pipeline`/`command_list` 추상화 | ignis-mi 내부 타입 설계 참조 |
| Immediate Command List (Vulkan 오버레이용) | ignis-mi UI 렌더링 동일 패턴 채택 |
| `VK_EXT_private_data`로 오브젝트에 데이터 첨부 | 레이어 상태 추적 패턴 채택 |
| `WITH_ADDON_API` 빌드 분리 | ignis-mi `IGNIS_DEVELOPER` 빌드 분리와 동일 철학 |
| `register_overlay(nullptr, ...)` — 설정 UI 통합 | ignis-mi 인게임 오버레이 설정 패널 설계 참조 |
| 스왑체인 생성 시 usage 플래그 강제 추가 | ignis-mi HDR 업그레이드 시 동일 패턴 필요 |
