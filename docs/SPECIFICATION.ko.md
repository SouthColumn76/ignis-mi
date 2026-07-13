# IGNIS — Project Specification

> **표시 이름:** IGNIS (Integrated Game Native Injection System)
> **저장소명:** `ignis-mi` / `IgnisMI`
> **상태:** 초안 (Draft) · 개발 참여자 모집용
> **목적:** 앤드필드(Arknights: Endfield)와 명조(Wuthering Waves)를 대상으로 하는 Vulkan 네이티브 모딩 툴 개발
> **최종 업데이트:** 2026-07-13

---

## 1. 프로젝트 개요

### 1.1 배경

앤드필드와 명조의 모딩 커뮤니티는 현재 모두 **DX11 강제 실행 + 3DMigoto 기반(XXMI)** 방식에 의존하고 있다. 이 방식은 다음 한계를 가진다.

- 게임을 본래 의도된 API가 아닌 DX11로 강제 다운그레이드하면서 성능 손실 발생
- DX12/Vulkan 전용 기능(레이트레이싱, 메시 셰이더, Frame Generation 등)이 모딩 대상에서 제외됨
- 게임이 본래 렌더링 방식과 다르게 동작하여 모드가 의도치 않게 표시될 수 있음

### 1.2 목표

**Vulkan을 직접 대상으로 하는 모딩 툴을 개발**한다. 3DMigoto가 제공하는 기능을 베이스로 하되, RenoDX·SpecialK·ReShade 등 타 툴의 검증된 기능을 흡수한다.

### 1.3 이름 체계

| 항목 | 내용 |
|------|------|
| **풀네임** | Integrated Game Native Injection System |
| **약칭** | IGNIS |
| **저장소명** | `ignis-mi` / `IgnisMI` |
| **앤드필드 플러그인** | IGNIS-EF |
| **명조 플러그인** | IGNIS-WW |

> IGNIS는 라틴어로 "불"을 뜻하며 Vulkan(불카누스)의 정체성과 일치한다. XXMI/EFMI/WWMI 계열의 MI(Model Importer) 관례를 저장소명에 계승한다.

### 1.4 대상 게임 (1차) — Vulkan 경로 전용

| 게임 | 네이티브 API | IGNIS 접근 | 실행 요구사항 |
|------|-------------|-----------|-------------|
| Arknights: Endfield | Vulkan | Vulkan 레이어 (IGNIS-EF) | 기본 실행 (Vulkan 네이티브) |
| Wuthering Waves | DX11 (기본) | Vulkan 레이어 (IGNIS-WW) | **Vulkan 강제 실행 필요** |

> **개발 범위 결정 (방향 A):** 1차 개발은 두 게임 모두 **Vulkan 경로만** 대상으로 한다. DX11 Proxy DLL 경로는 개발 범위에서 제외한다.
>
> **두 게임을 동시에 대상으로 하는 이유:** 앤드필드(Unity)와 명조(Unreal Engine)는 서로 다른 엔진을 사용하므로, 두 게임을 함께 개발하면 공통 코어와 게임별 특화의 경계가 실제 코드에서 명확히 드러난다. 이는 추상화 레이어의 분기 지점을 정확히 식별하고, 기능 테스트 및 개발자 환경을 검증하는 데 유리하다.
>
> 명조 사용자는 게임을 Vulkan 모드로 강제 실행해야 한다.
>
> **⚠️ 최대 단일 리스크 — 명조 Vulkan 강제 실행:** 이 전제는 프로젝트에서 가장 큰 미검증 가정이다. 명조의 Vulkan 모드가 불안정하거나 특정 빌드에서 막히면 IGNIS-WW 전체가 무너진다. 실패 시 폴백은 두 가지다. (1) 명조를 2차로 미루고 1차는 앤드필드(Vulkan 네이티브, 확실)만 대상으로 한다. (2) 명조에 한해 DX11 Proxy DLL 경로를 부활시킨다(이 경우 Detours 재도입 및 별도 백엔드 유지 필요). 최우선 검증 대상이며 개발 착수 초기에 명조 Vulkan 안정성부터 확인한다.

---

## 2. 기술 결정 사항 (확정)

### 2.1 언어

| 레이어 | 언어 | 근거 |
|--------|------|------|
| **코어** | C++ | 최우선 순위인 성능. Vulkan SDK/DXC 등 그래픽 라이브러리 네이티브 지원 |
| **확장** | Python 3.12 | 확장성. 커뮤니티 친숙도, Claude API·SPIRV 도구 생태계 |

> Python 3.14/3.13은 pybind11 호환성·임베디드 배포 안정성·GIL 관련 실험적 변경 때문에 보류. 업그레이드 시 pybind11 2.13+ 필요.

### 2.2 코어 스택 (C++)

**컴파일러 / 빌드**

| 항목 | 선택 | 버전 |
|------|------|------|
| 컴파일러 | MSVC | Visual Studio 2022 (v143) |
| C++ 표준 | C++20 | |
| 빌드 시스템 | CMake | 3.25 이상 |
| 빌드 백엔드 | Ninja | 최신 |
| 패키지 관리 | vcpkg | |

**핵심 라이브러리**

| 분류 | 라이브러리 | 버전 | 용도 |
|------|-----------|------|------|
| Vulkan | Vulkan SDK | 1.4.x | Vulkan 레이어 인프라 |
| Vulkan | Vulkan-Hpp | SDK 포함 | C++ 바인딩 |
| Vulkan | SPIRV-Cross | 최신 | SPIR-V 디스어셈블리/리플렉션 (런타임 셰이더 교체) |
| Vulkan | SPIRV-Tools | 최신 | SPIR-V 검증/최적화 |
| Vulkan | DXC | 최신 | HLSL → SPIR-V 컴파일 |
| 유틸 | spdlog | 1.13.x | 로깅 |
| 유틸 | nlohmann/json | 3.11.x | 설정 파싱 |
| 유틸 | xxHash | 0.8.x | 셰이더 해시 생성 |
| 유틸 | miniz | 최신 | 모드 패키지 압축 |
| 바인딩 | pybind11 | 2.12.x | C++ ↔ Python 바인딩 |

> **훅킹 라이브러리 없음:** Vulkan 레이어 방식은 인라인 훅킹이 불필요하다. DX11 Proxy DLL 경로 제외에 따라 MinHook·Detours 모두 스택에서 제거되었다.

### 2.3 확장 스택 (Python 3.12)

| 분류 | 라이브러리 | 용도 |
|------|-----------|------|
| 셰이더 | pyspirv | SPIR-V 파싱 (마이그레이션 툴 오프라인 독립 실행용 — C++ 코어와 역할 분리) |
| 셰이더 | glslang (Python 바인딩) | HLSL 컴파일 보조 |
| 에셋 | Pillow | 텍스처 이미지 처리 |
| 에셋 | numpy | 버퍼/바이너리 데이터 처리 |
| 마이그레이션 | anthropic | Claude API 연동 |
| 마이그레이션 | configparser | ini 파싱 (표준 라이브러리) |
| 애드온 | watchdog | 셰이더 변경 감지 (실시간 리로드) |
| 애드온 | pydantic | 애드온 설정 스키마 검증 |
| 애드온 | rich | 개발자 콘솔 출력 |
| UI | PySide6 | 런처 UI (LGPL v3, GPL 호환) |

> Python 측 pyspirv는 마이그레이션 툴을 게임 실행 없이 오프라인으로 실행할 때 필요하며, C++ 코어의 SPIRV-Cross/SPIRV-Tools(런타임 셰이더 교체)와 역할이 다르다.

### 2.4 개발 환경

| 항목 | 선택 |
|------|------|
| IDE | VS Code |
| C++ 포매터 | ClangFormat (`.clang-format`) |
| Python 포매터 | Ruff (`pyproject.toml`) |
| 자동화 | pre-commit (`.pre-commit-config.yaml`) |
| 에디터 설정 | EditorConfig (`.editorconfig`, LF/UTF-8 통일) |

---

## 3. 기능 명세

### 3.1 코어 기능 (모든 게임 공통)

**3DMigoto 기준 필수 기능**

- 셰이더 해시 기반 교체 (Dump / Override)
- 텍스처 해시 기반 교체
- 버텍스/인덱스 버퍼 덤프 및 교체
- Hunting Mode (실시간 셰이더/텍스처 탐색) — 4.4절 참조
- ini 기반 설정 시스템
- 커맨드 리스트 (조건부 실행, 키 바인딩)

**타 툴에서 흡수할 기능**

| 출처 | 기능 |
|------|------|
| RenoDX | 셰이더 슬라이더 UI, 스왑체인 업그레이드(HDR), 버퍼 인젝션 |
| SpecialK | 프레임 페이싱 제어, 텍스처 캐시 시스템 |
| ReShade | 애드온 API, 인게임 오버레이 UI |

### 3.2 모드 에셋 개발자 편의 기능

**개발/디버깅**

- 셰이더 실시간 리로드 — 4.5절 참조
- 프레임 분석 덤프
- 셰이더 스테이지별 시각화
- 해시 충돌 감지 및 경고
- SPIR-V 디스어셈블리 뷰어 내장

**마이그레이션 툴 (XXMI 에셋 → Vulkan)**

> IGNIS 자체는 Vulkan 전용이지만, 마이그레이션 대상인 기존 XXMI 에셋은 DX11 기반이므로 변환 과정에서 DX11 셰이더를 입력으로 다룬다.

- HLSL → SPIR-V 자동 변환 (DXC 연동)
- 해시 재매핑 반자동화 (Claude API 보조)
- ini 설정 자동 변환
- 변환 신뢰도 리포트 출력

> Claude API 매핑 정확도 목표치(70~85%)는 추정값이며, 프로토타입 단계에서 실제 XXMI 모드 샘플 20~30개로 측정 후 재조정 예정.

**모드 패키징**

- 모드 유효성 검사 / 의존성 관리 / 버전 호환성 체크

### 3.3 게임별 특화 레이어

**공통 플러그인 인터페이스 (콜백 시그니처 초안)**

```cpp
// 셰이더 로드 시: 교체할 SPIR-V 반환, 교체 없으면 std::nullopt
std::optional<SpirvBlob> onShaderLoad(uint64_t shader_hash,
                                      const SpirvBlob& original);

// 텍스처 로드 시: 교체할 이미지 데이터 반환, 없으면 std::nullopt
std::optional<ImageData> onTextureLoad(uint64_t texture_hash,
                                       const ImageInfo& info);

// 드로우콜 직전: true 반환 시 해당 드로우콜 스킵 (Hunting Mode)
bool onDrawCall(const DrawCallContext& ctx);

// 프레임 종료 시: 오버레이/덤프 등 후처리
void onFrameEnd(FrameContext& ctx);
```

> 위 시그니처는 초안이며, 실제 Vulkan 리소스 모델에 맞춰 세부 타입은 구현 단계에서 확정한다. 기여자는 이 인터페이스를 구현하여 게임별 플러그인을 작성한다.

**IGNIS-EF (앤드필드 특화)**

- Vulkan 레이어 방식 (4.3절 참조)
- 앤드필드 SPIR-V 셰이더 해시 테이블
- 본 머징 (Bone Merging)
- 스태틱 오브젝트 교체
- Unity 엔진 특화 처리

**IGNIS-WW (명조 특화)**

- Vulkan 레이어 방식 (게임 Vulkan 강제 실행 전제)
- 명조 SPIR-V 셰이더 해시 테이블
- Unreal Engine 특화 처리

### 3.4 확장 기능 (4단계)

**애드온 API** — 서드파티가 `.addon` 파일로 기능 추가. HDR·Claude 연동 등도 애드온으로 분리하여 코어 경량 유지.

**HDR / 스왑체인 업그레이드** — SDR 스왑체인을 HDR10/scRGB로 교체. 인게임 슬라이더로 실시간 조정. 애드온으로 분리 배포 가능.

**Claude API 연동 해시 매핑** — DX11↔Vulkan 셰이더 해시 재매핑 반자동화. DX11 디컴파일 결과 + SPIR-V 디스어셈블리를 claude-sonnet-4-6 에 전달, 신뢰도 점수 반환.

---

## 4. 아키텍처

### 4.1 추상화 범위 (명시적 제한)

Vulkan과 DX 계열의 리소스 모델·셰이더 파이프라인 개념이 근본적으로 달라 얇은 공통 인터페이스로는 렌더링 개입을 커버하기 어렵다. (ReShade도 각 백엔드별 전용 코드를 방대하게 유지한다.) 추상화 범위를 명확히 제한한다.

**공통 코어로 추상화하는 것**
- 에셋 로딩/관리, ini 설정 파싱, 해시 테이블 관리, 모드 패키징, Python 바인딩 인터페이스

**게임별 플러그인으로 분리 유지하는 것**
- SPIR-V 셰이더 해시 테이블, 엔진 특화 처리(Unity vs Unreal), 게임별 오브젝트 식별 로직

> 앤드필드(Unity)와 명조(Unreal)를 동시에 개발하면서, 두 엔진의 차이가 드러나는 지점이 곧 공통 코어와 플러그인의 경계가 된다.

### 4.2 레이어 구조

```
[모드 에셋]
     ↓
[공통 코어: 에셋/설정/해시/패키징]
     ↓
[Vulkan 백엔드 (공통)]
   ↙        ↘
[IGNIS-EF]  [IGNIS-WW]
(Unity)     (Unreal)
   ↓            ↓
 앤드필드      명조(Vulkan 강제)
```

### 4.3 Vulkan 레이어 인젝션 방식

**명시적 레이어(Explicit Layer)** 로 동작시킨다.

Vulkan 레이어의 명시적/암묵적 구분은 매니페스트의 `type` 필드가 아니라 **등록 위치와 방식**으로 결정된다. (`type: "GLOBAL"`은 인스턴스+디바이스 레벨 함수 모두에서 동작한다는 의미이며, 검증 레이어를 포함한 대부분의 명시적 레이어가 이 값을 사용한다.)

**IGNIS 등록 방식**
- 런처가 게임 실행 직전 `VK_ADD_LAYER_PATH`(또는 최신 로더의 `VK_LOADER_LAYERS_ENABLE`) 환경변수로 명시적 레이어 경로 추가
- 게임 종료 후 환경변수 해제
- 레지스트리 `ImplicitLayers` 키에는 **절대 등록하지 않음**
- 암묵적 레이어의 필수 필드인 `disable_environment`를 매니페스트에 두지 않음으로써 명시적 레이어임을 명확히 함

이 방식은 시스템 전역 상시 활성화(글로벌/암묵적)보다 안티치트 감지 표면이 작다.

```json
{
    "file_format_version": "1.0.0",
    "layer": {
        "name": "VK_LAYER_IGNIS_core",
        "type": "GLOBAL",
        "library_path": "./VkLayer_ignis.dll",
        "api_version": "1.4",
        "implementation_version": "1",
        "description": "IGNIS Modding Tool Core Layer"
    }
}
```

> **주의:** `VK_LAYER_PATH`/`VK_ADD_LAYER_PATH`는 게임을 관리자 권한(elevated privileges)으로 실행 시 보안상 무시된다. 관리자 권한 실행 게임에 대한 대응은 미해결 항목 참조.

### 4.4 Hunting Mode 구현 전략 (Vulkan)

DX11의 3DMigoto Hunting Mode는 셰이더를 하나씩 비활성화하는 방식이지만, Vulkan의 PSO 구조상 동일 적용이 어렵다.

**IGNIS 구현:** PSO를 교체하지 않고 드로우콜 레벨에서 스킵한다. `vkCmdDraw` 직전에 파이프라인 해시가 스킵 목록에 있으면 건너뛴다.

> **한계 및 미해결:** 동일 파이프라인이 여러 오브젝트에 재사용되는 경우 파이프라인 해시만으로는 특정 오브젝트만 골라낼 수 없다. 이 경우 파이프라인 해시 + 드로우콜 인덱스(프레임 내 몇 번째 드로우콜인지) + 바인딩된 리소스 조합의 복합 식별자가 필요할 수 있으며, 실제 게임의 드로우콜 패턴 분석 후 식별자 설계를 확정한다. (미해결 항목 참조)

> Hunting Mode는 개발 복잡도 때문에 **1단계 → 2단계**로 이동.

### 4.5 셰이더 실시간 리로드 동기화 전략

Vulkan에서 파이프라인 오브젝트 교체 시 해당 파이프라인을 사용 중인 커맨드 버퍼가 없어야 한다.

**채택 방식: 다음 프레임 적용**

```
파일 변경 감지 (watchdog)
  → 현재 프레임 렌더링 완료 대기 (vkQueueSubmit + fence)
  → 파이프라인 교체
  → 다음 프레임부터 적용
```

체감 딜레이는 1~2프레임 수준이며 동기화 오류 없이 안전하게 교체된다.

---

## 5. 안티치트 리스크 평가 및 대응

### 5.1 대상 게임 안티치트

| 게임 | 안티치트 | 버전 특성 |
|------|---------|----------|
| **앤드필드** | ACE (Anti-Cheat Expert) | **난독화(obfuscated) 커스텀 버전** |
| **명조** | ACE (Anti-Cheat Expert) | **수정(modified) 커스텀 버전** |

ACE는 Tencent가 개발한 커널 레벨(Ring 0) 안티치트다. 두 게임 모두 표준 ACE가 아닌 커스텀 버전을 사용하므로 표준 ACE와 다른 감지 동작을 할 수 있다. 게임 실행 시 로드되고 종료 시 언로드된다.

### 5.2 ReShade의 안티치트 대응 전략 (참고)

| 빌드 | 특성 | 안티치트 상태 |
|------|------|-------------|
| **일반 빌드** | 네트워크 감지 시 뎁스 버퍼 자동 차단, 애드온 비활성화 | EAC v4.3.0+ 화이트리스트(과거), BattlEye 허용 |
| **애드온 지원 빌드** | 자유 프로그래밍 API 노출 | 온라인 멀티 비권장, EAC 일부 차단 |

유동적 상황: EAC 1.3.5.0(2025-06)부터 ReShade DLL을 "신뢰 안 됨"으로 처리하는 사례 보고. BattlEye는 DLL 이름 화이트리스트 기반. ACE 커스텀 버전에 대한 모딩 툴 공식 대응 사례 없음.

### 5.3 IGNIS 대응 방침

**빌드 모드 분리 (ReShade 전략 차용)**

```
IGNIS Standard Mode          IGNIS Developer Mode
───────────────────          ───────────────────
셰이더/텍스처 교체만 허용     전체 기능 활성화
게임 메모리 직접 접근 없음    Hunting Mode 포함
오버레이 최소화               프레임 덤프 가능
온라인 환경 사용 가능         오프라인/개발 전용 권장
```

**Vulkan 레이어: 명시적 레이어 채택** (4.3절)

| 방식 | 감지 위험 | 채택 |
|------|----------|------|
| 글로벌/암묵적 레이어 (시스템 상시 등록) | 높음 | ❌ |
| 명시적 레이어 (런처가 실행 시에만 활성화) | 낮음 | ✅ |

**행동 패턴 최소화** — 게임 메모리 직접 읽기/쓰기 없음, 셰이더 교체는 PSO 생성 시점에만 개입, 별도 프로세스에서 게임 접근 없음.

**장기 계획** — 프로젝트 성숙 후 Hypergryph(앤드필드)/Kuro Games(명조)에 비침습적 동작 방식을 설명하고 화이트리스트 요청 시도.

### 5.4 현실적인 리스크 수준

| 항목 | 평가 |
|------|------|
| ACE 커스텀 버전 감지 가능성 | 불확실 — 난독화/수정 버전이라 표준과 다르게 동작 가능 |
| Vulkan 명시적 레이어 감지 | 낮음 — 런처 제어로 감지 표면 최소화 |
| 게임 메모리 스캔 감지 | 해당 없음 — IGNIS는 메모리 직접 접근 없음 |
| 서버사이드 감지 | 낮음 — 시각적 모딩은 서버 검증 데이터 변조 없음 |
| 계정 밴 위험 | 현재까지 XXMI/EFMI 시각적 모딩 사용자 밴 사례 거의 없음 |
| ToS 위반 가능성 | 있음 — 명시적 경고 필요 |

---

## 6. 빌드 및 배포

### 6.1 플랫폼 지원 범위

| 플랫폼 | 지원 | 비고 |
|--------|------|------|
| Windows 10 22H2+ (x64) | **1차 필수** | 주 플랫폼 |
| Linux | 2차 선택 | Steam Deck / Proton |
| Android | 보류 | ACE 레이어 허용 여부 불확실 |
| macOS | 보류 | 게임 미지원 |

### 6.2 최종 산출물 (Windows)

```
output/
├── core/
│   ├── VkLayer_ignis.dll        ← Vulkan 레이어 (메인)
│   ├── VkLayer_ignis.json       ← 레이어 매니페스트
│   └── ignis_core.dll           ← 공통 코어
├── plugins/
│   ├── ignis_ef.dll             ← IGNIS-EF (앤드필드, Vulkan)
│   └── ignis_ww.dll             ← IGNIS-WW (명조, Vulkan)
├── python/
│   ├── ignis.pyd
│   └── scripts/
└── launcher/
    └── ignis.exe                ← 런처 (임베디드 Python 3.12)
```

### 6.3 개발 순서

```
1단계 (코어)        Vulkan 레이어 인프라 → 셰이더/텍스처 해시 교체 → ini 시스템
2단계 (개발자 편의)  Hunting Mode → 실시간 리로드 → 마이그레이션 툴
3단계 (게임별)      IGNIS-EF / IGNIS-WW (병행 — 동시 개발로 공통/특화 경계 검증)
4단계 (확장)        애드온 API → HDR/스왑체인 → Claude API 해시 매핑
```

---

## 7. 프로젝트 구조

```
ignis-mi/
├── CMakeLists.txt
├── LICENSE                       ← GPL v3
├── NOTICE
├── README.md
├── .editorconfig / .clang-format / .pre-commit-config.yaml / pyproject.toml
│
├── core/
│   ├── CMakeLists.txt
│   ├── include/ignis/
│   │   ├── layer.h / shader.h / texture.h / hash.h / plugin.h
│   └── src/
│       ├── layer.cpp / shader.cpp / texture.cpp / hash.cpp
│       └── python_binding.cpp
│
├── plugins/
│   ├── ignis-ef/                 ← 앤드필드 (Unity, Vulkan)
│   └── ignis-ww/                 ← 명조 (Unreal, Vulkan)
│
├── python/
│   ├── ignis/                    ← addon.py / context.py / utils.py
│   ├── migration/                ← pipeline / shader_convert / hash_remap / claude_assist
│   └── requirements.txt
│
├── launcher/
│   ├── CMakeLists.txt
│   └── ui/main_window.py
│
├── assets/shaders/builtin/
├── mods/example_addon/
├── tools/                        ← hash_dumper.py / shader_inspector.py
├── docs/                         ← addon_api / migration_guide / plugin_dev
└── third_party/vcpkg/
```

---

## 8. 라이선스

### 8.1 프로젝트 라이선스: GPL v3

3DMigoto·EFMI(XXMI)가 GPL v3라 코드 참고/재사용 시 호환 필요. 파생 작업의 폐쇄적 악용 방지. XXMI 커뮤니티 생태계가 이미 GPL v3 기반.

| 컴포넌트 | 라이선스 |
|---------|----------|
| 코어 전체 / Python 애드온 API / 런처 | GPL v3 |
| UI (PySide6) | LGPL v3 (GPL 호환) |

### 8.2 서드파티 라이선스 (NOTICE 포함)

| 라이브러리 | 라이선스 |
|-----------|----------|
| Vulkan SDK / SPIRV-Cross / SPIRV-Tools / watchdog | Apache 2.0 |
| DXC | LLVM / MIT |
| xxHash | BSD 2-Clause |
| pybind11 / numpy / glslang | BSD 3-Clause |
| spdlog / nlohmann-json / miniz / anthropic / pydantic / rich | MIT |
| Pillow | HPND |
| CPython 3.12 | PSF 2.0 |
| ReShade | BSD 3-Clause |
| RenoDX | MIT |

---

## 9. 미해결 / 논의 필요 사항

**기술 검증**
- [ ] Vulkan 명시적 레이어가 앤드필드/명조의 ACE 커스텀 버전에서 실제 감지되는지 테스트
- [ ] 명조 Vulkan 강제 실행의 안정성 검증
- [ ] Vulkan 레이어 매니페스트 스펙 최종 확정 (`type` 필드, introspection 함수 등)
- [ ] 게임을 관리자 권한으로 실행 시 `VK_ADD_LAYER_PATH` 무시 문제 대응 방안
- [ ] Hunting Mode 복합 식별자 설계 (파이프라인 해시 + 드로우콜 인덱스 + 리소스 조합) — 실제 드로우콜 패턴 분석 필요
- [ ] ACE 난독화 버전(앤드필드)의 구체적 감지 항목 조사

**설계 논의**
- [ ] Standard Mode에서 셰이더 덤프를 허용할 것인가 (덤프는 개발 행위이므로 Developer Mode 전용으로 제한할지)
- [ ] Standard Mode에서 오버레이 UI를 어느 수준까지 노출할 것인가
- [ ] Standard/Developer Mode를 빌드 분리로 할지, 단일 빌드 내 런타임 플래그로 할지
- [ ] Claude API 해시 매핑 정확도 측정 계획 (샘플 20~30개, 프로토타입 단계)

**행정**
- [ ] `ignis-mi` / `IgnisMI` GitHub 저장소명 가용 여부 직접 확인
- [ ] 프로젝트 성숙 후 게임사 화이트리스트 요청 시기 검토
- [ ] **배포 전 안티치트 관련 시점 민감 정보 재확인** — 5.2절의 EAC/BattlEye/ReShade 버전·날짜(예: "EAC 1.3.5.0(2025-06)")는 변동 가능. 참여자 모집 문서에서 틀리면 신뢰도에 직접 타격이므로 배포 직전 최신 상태 확인

---

## 10. 참여 안내

이 문서는 개발 참여 의사를 묻기 위한 초안입니다.

**참여 가능 영역**
- 코어 C++ / Vulkan 레이어 개발
- 게임별 플러그인 (IGNIS-EF / IGNIS-WW)
- Python 툴링 (마이그레이션, 애드온 API)
- UI (PySide6 런처)
- 문서화 / 모드 테스트

---

> ⚠️ **이용약관 및 안티치트 주의:**
> IGNIS는 로컬 시각적 모딩만을 목적으로 하며, 게임 서버나 다른 플레이어에게 불공정한 이점을 제공하지 않는다. 그러나 앤드필드와 명조는 온라인 라이브서비스 게임이며 두 게임 모두 ACE 안티치트(커스텀 버전)를 사용한다. 이용약관(ToS) 위반 가능성이 있으며 계정 정지 등의 불이익이 발생할 수 있다. IGNIS 사용에 따른 모든 책임은 사용자 본인에게 있다.
