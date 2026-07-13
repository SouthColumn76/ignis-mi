# ignis-mi 기능 후보 목록 및 우선순위

> ignis-mi 요구사항 분석 — Step 3
> 참고: tool_comparison.md 기반 도출

---

## 우선순위 분류 기준

| 단계 | 기준 |
|------|------|
| **Phase 1 (MVP)** | 동작하는 Vulkan 모딩 툴의 최소 조건. 기존 EFMI/WWMI 모드를 실행할 수 있어야 함 |
| **Phase 2** | 커뮤니티 채택에 필요한 기능. SpecialK/RenoDX 대체 가능 수준 |
| **Phase 3** | 품질·편의 향상. 차별화 기능 |
| **Phase 4** | 장기 비전. 커뮤니티 생태계 확장 |

| 빌드 | 기준 |
|------|------|
| **Standard** | 배포 바이너리. 게임 실행에 필요한 기능만 |
| **Developer** | 모드 제작자용. 덤프/헌팅/분석 도구 포함 |

---

## Phase 1 — MVP (기본 모딩 동작)

### [P1-01] Vulkan Explicit Layer 코어
- **빌드:** Standard
- **설명:** Vulkan Loader 프로토콜 준수 — dispatch chain 연결, vkNegotiateLoaderLayerInterfaceVersion, layer.json 매니페스트
- **근거:** 도구 존재의 기반. 없으면 아무것도 동작하지 않음
- **참조 패턴:** ReShade Vulkan layer, vulkan_layer_internals.md

### [P1-02] INI 파일 파서 (d3dx.ini 호환 문법)
- **빌드:** Standard
- **설명:** `[ShaderOverride*]`, `[TextureOverride*]`, `[Resource*]`, `[Rendering]`, `[Hunting]` 섹션 파싱. `include_recursive` 지원
- **근거:** 기존 EFMI/WWMI 모드 파일 재사용 → 커뮤니티 전환 비용 최소화
- **참조 패턴:** 3DMigoto d3dx.ini 전체 문법

### [P1-03] SPIR-V 해시 기반 셰이더 교체
- **빌드:** Standard
- **설명:** `vkCreateShaderModule` intercept → xxHash64 계산 → `[ShaderOverride*]` 해시 매칭 → SPIR-V 교체 주입
- **근거:** 핵심 모딩 기능. 3DMigoto의 DXBC CRC32 대응
- **참조 패턴:** research_3dmigoto.md §2.1, vulkan_layer_internals.md

### [P1-04] SPIR-V 셰이더 핫 리로드 (F10)
- **빌드:** Standard
- **설명:** ReadDirectoryChangesW (Windows) / inotify (Linux) 파일시스템 와처 → 다음 프레임 fence 후 적용
- **근거:** 모드 개발 이터레이션 속도. 게임 재시작 없이 즉시 확인
- **참조 패턴:** 3DMigoto F10, research_3dmigoto.md §2.9

### [P1-05] 텍스처 해시 기반 교체 (DDS)
- **빌드:** Standard
- **설명:** `vkCreateImage` + `vkCmdCopyBufferToImage` intercept → CRC/xxHash → `[TextureOverride*]` 매칭 → DDS 로드 후 교체. BC7 지원
- **근거:** 캐릭터 스킨 모딩의 핵심. EFMI/WWMI 모드 대부분이 텍스처 교체 포함
- **참조 패턴:** research_specialk.md §5, research_xxmi_efmi_wwmi.md §4.3

### [P1-06] VB/IB 버퍼 교체
- **빌드:** Standard
- **설명:** draw call intercept → IB 해시 + `match_first_index` → VB/IB 교체. stride 지정, 버퍼 리사이징 지원
- **근거:** 3D 메시 모딩 (캐릭터 체형 변경 등). XXMI 모드의 핵심 기능
- **참조 패턴:** research_3dmigoto.md §2.3, research_xxmi_efmi_wwmi.md §4.1

### [P1-07] Mods/ 폴더 자동 로드
- **빌드:** Standard
- **설명:** `include_recursive = Mods` 처리. `DISABLED_` 접두사 폴더 자동 제외
- **근거:** 기존 모드 배포 방식 그대로 사용 가능 → 커뮤니티 채택 핵심
- **참조 패턴:** 3DMigoto `include_recursive`, XXMI 모드 구조

### [P1-08] 기본 인게임 오버레이 (ImGui)
- **빌드:** Standard
- **설명:** Vulkan render pass 위에 Dear ImGui 렌더링. 오버레이 단축키(기본 Numpad 0). 기본 상태 정보 표시
- **근거:** 오버레이 없이는 헌팅/디버그 불가. 슬라이더 UI 기반
- **참조 패턴:** research_reshade.md §6, research_specialk.md §7

### [P1-09] Layer JSON 매니페스트 및 VK_ADD_LAYER_PATH 설치
- **빌드:** Standard
- **설명:** `ignis_mi.json` 레이어 매니페스트 생성. 런처가 `VK_ADD_LAYER_PATH` 환경변수로 게임 실행
- **근거:** Implicit Layer(레지스트리) 대신 Explicit Layer → 게임별 격리, 안티치트 탐지 감소
- **참조 패턴:** vulkan_layer_internals.md §로더 프로토콜

---

## Phase 1 — MVP (Developer 빌드 전용)

### [P1-D01] Hunting Mode — 셰이더 순회 (Numpad)
- **빌드:** Developer
- **설명:** Numpad 1/2 (PS 이전/다음), Numpad 4/5 (VS), 선택 셰이더 draw skip. 현재 해시 오버레이 표시
- **근거:** 모드 제작 워크플로우의 핵심. 없으면 어떤 셰이더가 어떤 오브젝트인지 알 수 없음
- **참조 패턴:** research_3dmigoto.md §2.4, research_xxmi_efmi_wwmi.md §7

### [P1-D02] Frame Analysis 덤프 (F8)
- **빌드:** Developer
- **설명:** 단일 프레임의 모든 VB/IB/텍스처/SPIR-V를 `FrameAnalysis-YYYY-MM-DD-HHMMSS/`에 덤프. `ShaderUsage.txt` 생성
- **근거:** 해시 추출의 시작점. 없으면 모드 제작 불가
- **참조 패턴:** research_3dmigoto.md §2.8, research_xxmi_efmi_wwmi.md §7

### [P1-D03] 셰이더 덤프 (Hunting 마킹 시)
- **빌드:** Developer
- **설명:** Numpad 3/6으로 마킹된 셰이더의 SPIR-V를 `ShaderFixes/<hash>.spv`로 자동 덤프
- **근거:** 모드 제작자가 셰이더 수정을 시작하는 진입점
- **참조 패턴:** research_3dmigoto.md §2.4

### [P1-D04] 텍스처 덤프 (DumpOnFirstLoad)
- **빌드:** Developer
- **설명:** 설정 시 첫 로드 텍스처를 `dump/textures/<hash>.dds`로 자동 덤프
- **근거:** 텍스처 모드 제작 시작점
- **참조 패턴:** research_specialk.md §5.3

---

## Phase 2 — 커뮤니티 채택

### [P2-01] IniParams → SPIR-V Push Constant 전달
- **빌드:** Standard
- **설명:** `x180 = $ActiveChar` 형식의 INI 변수를 Vulkan push constant로 GPU에 전달. HLSL `IniParams[180].x` 대응
- **근거:** 캐릭터 전환, 조건부 이펙트 등 고급 모딩에 필수. EFMI 모드 다수가 IniParams 사용
- **참조 패턴:** research_3dmigoto.md §2.6, §2.7

### [P2-02] `persist $var` / ignis_user.ini
- **빌드:** Standard
- **설명:** `persist $setting = 0` 선언 → `ignis_user.ini`에 자동 저장. 게임 재시작 후 복원
- **근거:** 볼륨 설정, 스킨 선택 등 사용자 상태 유지에 필요
- **참조 패턴:** research_3dmigoto.md §2.7

### [P2-03] CommandList 조건부 로직
- **빌드:** Standard
- **설명:** `if $var == 1 / else / endif`, `run = CommandListName` 서브루틴 호출
- **근거:** 캐릭터 전환, 복수 스킨 토글 등 복잡한 모드에 필요
- **참조 패턴:** research_3dmigoto.md §2.6

### [P2-04] 키 바인딩 시스템 (`[Key*]` 섹션)
- **빌드:** Standard
- **설명:** INI의 `[KeyToggle*]` 섹션으로 키→변수 토글/순환 바인딩. 재설정 가능한 단축키
- **근거:** 모드 인터랙션의 기본 수단
- **참조 패턴:** research_3dmigoto.md §2.7

### [P2-05] 프레임 리미터 (2단계)
- **빌드:** Standard
- **설명:** `vkQueuePresentKHR` 전/후 분리 대기. Delay Bias 슬라이더. Vulkan fence 기반
- **근거:** SpecialK 사용자 유입. Vulkan 게임 프레임 페이싱 개선
- **참조 패턴:** research_specialk.md §4

### [P2-06] HDR 스왑체인 업그레이드
- **빌드:** Standard
- **설명:** `VkSwapchainCreateInfo` intercept → R8G8B8A8→R16G16B16A16_SFLOAT 포맷 교체. 스왑체인 이미지 usage 플래그 강제
- **근거:** RenoDX 대체 기능. Vulkan HDR 모딩 공백 해소
- **참조 패턴:** research_renodx.md §3, research_reshade.md §5.4

### [P2-07] SPIR-V → HLSL 디컴파일 (SPIRV-Cross)
- **빌드:** Developer
- **설명:** 덤프된 SPIR-V를 HLSL로 자동 디컴파일 → `ShaderFixes/<hash>_disassembled.hlsl` 생성
- **근거:** 모드 제작자가 셰이더를 수정하려면 소스가 필요. SPIRV-Cross C++ API 사용
- **참조 패턴:** spirv_and_shader_tools.md, research_renodx.md §8

### [P2-08] DXC HLSL → SPIR-V 컴파일 (런타임)
- **빌드:** Standard/Developer
- **설명:** `ShaderFixes/<hash>.hlsl` 파일 감지 시 DXC로 런타임 컴파일 → SPIR-V 주입. F10 리로드 연동
- **근거:** 모드 제작자가 HLSL로 작성 가능 → 진입 장벽 대폭 낮춤
- **참조 패턴:** spirv_and_shader_tools.md §DXC

### [P2-09] ignis-mi 런처
- **빌드:** —
- **설명:** Python 또는 C++ 기반. `VK_ADD_LAYER_PATH` 설정 후 게임 실행. ECDSA 서명 검증 자동 업데이트
- **근거:** 사용자가 직접 환경변수를 설정하는 것은 불편. XXMI Launcher 대체
- **참조 패턴:** research_xxmi_efmi_wwmi.md §8

---

## Phase 3 — 품질 향상

### [P3-01] Latent Sync
- **빌드:** Standard
- **설명:** VSync Off 상태에서 tear-free 렌더링. 렌더 스레드 직접 제어 타이밍 보정
- **참조 패턴:** research_specialk.md §4.2

### [P3-02] 인게임 텍스처 뷰어 (Live Texture View)
- **빌드:** Developer
- **설명:** 현재 프레임에서 로드된 텍스처 목록을 ImGui로 시각화. 해시 즉시 확인
- **참조 패턴:** research_specialk.md §5.3

### [P3-03] 색 보정 / LUT
- **빌드:** Standard
- **설명:** LUT 파일 기반 색 보정. BT.709/BT.2020 변환
- **참조 패턴:** research_renodx.md §7

### [P3-04] 스크린샷 캡처 (HDR)
- **빌드:** Standard
- **설명:** HDR 스왑체인 이미지를 DDS/EXR로 저장
- **참조 패턴:** research_specialk.md §6

### [P3-05] ShaderRegex (해시 패턴 매칭)
- **빌드:** Standard
- **설명:** 특정 해시 대신 정규식 패턴으로 셰이더 군집 매칭. 게임 패치 후 해시 깨짐 대응
- **참조 패턴:** research_3dmigoto.md §5

### [P3-06] 모드 충돌 감지 및 경고
- **빌드:** Standard
- **설명:** 같은 해시에 여러 TextureOverride 등록 시 로그/오버레이 경고
- **참조 패턴:** research_3dmigoto.md §3

---

## Phase 4 — 생태계 확장

### [P4-01] Blender 플러그인 (VB/IB 임포트/익스포트)
- **빌드:** —
- **설명:** Blender에서 ignis-mi VB 포맷 직접 편집. XXMI Blender Plugin 대체
- **참조 패턴:** research_xxmi_efmi_wwmi.md §7

### [P4-02] 모드 매니저 UI
- **빌드:** —
- **설명:** 런처 내 모드 활성화/비활성화 토글 UI
- **참조 패턴:** research_xxmi_efmi_wwmi.md §7

### [P4-03] 플러그인 API (IPlugin)
- **빌드:** Standard
- **설명:** 외부 플러그인이 셰이더 이벤트를 구독할 수 있는 인터페이스. ReShade Addon API 대응
- **참조 패턴:** research_reshade.md §4

### [P4-04] 리눅스 / Steam Deck 지원
- **빌드:** Standard
- **설명:** inotify 기반 파일 와처, XDG 경로 규칙 준수
- **근거:** Vulkan Explicit Layer는 Linux에서도 동일 메커니즘 동작

---

## 우선순위 한눈에 보기

```
Phase 1 Standard  : P1-01~09  (레이어 코어, INI, 셰이더/텍스처/VB 교체, ImGui)
Phase 1 Developer : P1-D01~04 (Hunting, Frame Analysis, 덤프)
Phase 2           : P2-01~09  (IniParams, CommandList, 프레임, HDR, DXC, 런처)
Phase 3           : P3-01~06  (Latent Sync, LUT, 스크린샷, ShaderRegex)
Phase 4           : P4-01~04  (Blender, 모드매니저, 플러그인 API, Linux)
```

### 기존 커뮤니티 최소 전환 요건 (Phase 1 완료 조건)

기존 EFMI/WWMI 사용자가 ignis-mi로 전환하기 위한 최소 조건:
1. ✅ DX11 강제 없이 Vulkan에서 게임 실행 가능
2. ✅ 기존 `mod.ini` 파일 문법 그대로 인식
3. ✅ DDS 텍스처 교체 동작
4. ✅ VB/IB 교체 동작
5. ✅ F8 덤프 → 해시 추출 → F10 리로드 워크플로우 동작
6. ✅ Numpad Hunting Mode 동작
