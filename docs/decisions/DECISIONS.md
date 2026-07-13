# 설계 결정 기록 (Design Decisions)

> 이 파일은 SRS 및 아키텍처 문서 작성 전 결정된 사항을 임시로 기록한다.
> 각 항목은 SRS/ARCHITECTURE.md로 흡수되면 해당 문서를 참조하도록 업데이트한다.
> 최종 업데이트: 2026-07-13

---

## 문서화 전략

**결정:** SRS와 아키텍처 문서를 분리한다.

- `docs/SRS.md` — "무엇을" (요구사항, 외부 인터페이스, 검증 기준)
- `docs/ARCHITECTURE.md` — "어떻게" (컴포넌트 구조, 데이터 흐름, 구현 패턴)

**이유:** AI agent에게 작업을 위임할 때 요구사항과 구현 방식이 분리되어 있어야 역할 범위가 명확해진다. 참여자 온보딩에도 유리.

---

## 빌드 모드 분리

**결정:** Standard / Developer 두 빌드 모드를 CMake 옵션으로 분리한다.

```
-DIGNIS_MODE=STANDARD    (기본값)
-DIGNIS_MODE=DEVELOPER
```

**프리셋 구조 (예정):**
```
windows-debug            → Standard, Debug
windows-release          → Standard, Release
windows-debug-dev        → Developer, Debug
windows-release-dev      → Developer, Release
```

**이유:** Standard 빌드에 Developer 코드가 포함되면 안티치트 감지 표면이 증가한다. 런타임 플래그 방식은 단일 DLL에 모든 코드가 남으므로 부적합.

---

## Dev 기능 코드 격리 방식

**결정:** 조건부 소스 파일 추가 + no-op stub 헤더 (방식 B)

**구조:**
```
core/src/
├── layer.cpp / shader.cpp / texture.cpp / ...   ← Standard 포함
└── dev/
    ├── hunting.cpp      ← Developer 빌드에만 컴파일
    ├── frame_dump.cpp
    └── overlay.cpp

core/include/ignis/dev/
├── hunting.h            ← IGNIS_DEVELOPER 미정의 시 no-op inline 함수 제공
├── frame_dump.h
└── overlay.h
```

**CMake 패턴:**
```cmake
if(IGNIS_MODE STREQUAL "DEVELOPER")
    target_sources(ignis_core PRIVATE
        src/dev/hunting.cpp
        src/dev/frame_dump.cpp
        src/dev/overlay.cpp
    )
    target_compile_definitions(ignis_core PRIVATE IGNIS_DEVELOPER)
endif()
```

**no-op stub 헤더 패턴:**
```cpp
// include/ignis/dev/hunting.h
#ifdef IGNIS_DEVELOPER
void hunting_on_draw(const DrawCallContext& ctx);
#else
inline void hunting_on_draw(const DrawCallContext& ctx) {}  // 컴파일러가 제거
#endif
```

Standard 코드(layer.cpp 등)는 stub 헤더를 항상 include하고 ifdef 없이 함수를 호출.
Dev 구현 코드 내부에는 ifdef 불필요.

**이유:** Dev 기능의 구현 코드를 Standard 빌드에서 완전히 제외하면서, Standard 코드의 call site에서 ifdef를 제거하여 가독성 유지.

---

## 플러그인 빌드 분리

**결정:** 플러그인(`ignis_ef`, `ignis_ww`)은 단일 빌드로 유지한다. 분리하지 않는다.

**이유:** 플러그인은 `IPlugin` 인터페이스(콜백)만 구현한다. Dev 전용 기능(Hunting Mode, 프레임 덤프 등)의 call site는 코어(`ignis_core`, `VkLayer_ignis`)에 있으므로 플러그인 자체에는 Dev 코드가 들어갈 이유가 없다.

**예외 조건:** 게임 특화 덤프 기능이 플러그인에 들어가야 하는 경우 재검토.

---

## 미결 항목

- [ ] Standard Mode에서 셰이더 덤프 허용 여부 → SRS 기능 명세 작성 시 결정
- [ ] Standard Mode 오버레이 UI 노출 범위 → SRS 작성 시 결정
- [ ] `VK_ADD_LAYER_PATH` vs `VK_LOADER_LAYERS_ENABLE` 중 어느 환경변수를 사용할지 → 기술 조사 후 결정
- [ ] 플러그인 동적 로드 방식 (런처에서 선택? 레이어에서 자동 탐색?) → 아키텍처 설계 시 결정
- [ ] 명조 Vulkan 강제 실행 안정성 → 실제 테스트 필요 (설계 블로커)
