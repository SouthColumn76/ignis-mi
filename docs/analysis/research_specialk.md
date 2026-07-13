# SpecialK 상세 조사 보고서

> ignis-mi 요구사항 분석용 — Step 1 조사 결과
> 참고: SpecialKO/SpecialK GitHub, PCGamingWiki, 공식 Wiki

---

## 1. 개요

- **저장소:** https://github.com/SpecialKO/SpecialK
- **최신 버전:** v26.6.13.7 (2025-06 기준)
- **별칭:** "Swiss Army Knife of PC gaming"
- **라이선스:** GPL v3

---

## 2. 삽입 방식

### 로컬 인젝션 (권장)

게임 실행파일 옆에 DLL을 아래 이름 중 하나로 배치:
```
dxgi.dll / d3d11.dll / d3d9.dll / d3d8.dll / ddraw.dll / dinput8.dll / OpenGL32.dll
```

게임이 해당 API를 Static Import로 로드할 때 SpecialK가 먼저 로드됨.

### 글로벌 인젝션 (SKIF)

SKIF(SpecialK Injection Frontend)가 Win32 CBT/Shell 훅으로 시스템 전역에서 자동 삽입. 화이트리스트 게임에만 적용.

---

## 3. 지원 그래픽 API

| API | 지원 |
|-----|------|
| D3D9 / D3D8 / DDraw | 완전 |
| D3D11 | 완전 (핵심) |
| D3D12 | 지원 (일부 제한) |
| OpenGL | 지원 (DXGI interop) |
| **Vulkan** | **제한적 (NVIDIA 전용 우회)** |

---

## 4. 프레임 페이싱 제어 (Frame Pacing)

### 4.1 핵심: 2단계 프레임 리미터

단순 `Sleep()` 방식이 아닌, Present 콜을 기준으로 **앞뒤 두 단계**에서 대기 분배:

- **Present 이전 대기** → 입력 지연(input latency) 최소화
- **Present 이후 대기** → VBlank 안정성 (테어링 방지)

두 단계 비율을 **Delay Bias** 슬라이더로 조절:
- `0%` (기본) = VBlank 안정성 우선
- 높은 값 = 입력 지연 우선

### 4.2 Latent Sync

SpecialK 고급 프레임 페이싱 모드:
- RTSS Scanline Sync와 유사하나 렌더 스레드 직접 제어
- VSync Off 상태에서 테어 없는 렌더링 (tear-free no-sync)
- VRR과 동등하거나 더 낮은 입력 지연
- 게임 시뮬레이션 소요시간 + Present 훅 오버헤드 예측하여 타이밍 보정

### 4.3 Flip Model 강제 적용

D3D11 게임에서 DXGI Flip Model 강제 (창모드 성능 패널티 제거):
```ini
[Render.DXGI]
UseFlipDiscard=true
```

### 4.4 아키텍처: PresentCallback

```
PresentCallback (단일 훅 진입점)
  ├→ 프레임 리미터 타이밍 조율
  ├→ SK_ImGui_DrawFrame (오버레이 렌더링)
  └→ 통계 추적 (frame time, latency)
```

MinHook/SKinHook 기반 API 인터셉션.

---

## 5. 텍스처 캐시 시스템

### 5.1 목적

D3D11 게임 텍스처 스트리밍 최적화:
- 재로드 예상 텍스처를 VRAM에 유지
- WDDM 2.0 드라이버 알림으로 최적 시점에 VRAM 정리
- 인젝션 시 자주 쓰는 텍스처 VRAM 상주로 속도 향상

### 5.2 텍스처 해싱

- **알고리즘:** CRC32C (`crc32_tex` 함수)
- **대상:** 텍스처 데이터 내용
- **결과:** 8자리 16진수 (예: `7e307928`)
- 충돌 감지 내장

### 5.3 텍스처 덤프 워크플로우

1. `_SpecialK.ini`에서 `DumpOnFirstLoad=true`
2. 게임 실행 → 텍스처 로드 시 자동 덤프
3. 덤프 위치:
   ```
   %USERPROFILE%\Documents\My Mods\SpecialK\SK_Res\dump\textures\<GameExe.exe>\
   ```
4. 파일명: `Uncompressed_<HASH>.dds`
5. 인게임 오버레이 (Ctrl+Shift+Backspace) → Render Mod Tools → Live Texture View로 식별

### 5.4 텍스처 인젝션 (교체) 워크플로우

**D3D11:**
```
%USERPROFILE%\Documents\My Mods\SpecialK\SK_Res\inject\textures\<임의 하위 디렉터리>\<HASH>.dds
```
- 하위 디렉터리는 무시됨 (모드 분류 목적만)
- 파일명: `7e307928.dds` (`Uncompressed_` 접두사 제거)

**DDS 포맷:** 헤더 불일치 시 HxD로 오프셋 94 이전 헤더를 원본에서 복사.

### 5.5 INI 설정

```ini
[Textures.D3D11]
dump=true/false
inject=true/false
cache=true/false
res_root=경로
AllowUnsafeRefCounting=false    ; 모딩 중에만 true
```

---

## 6. HDR 지원

```ini
[Render.DXGI]
UseFlipDiscard=true
Use16BitSwapChain=true
scRGBLuminance=...
ToneMapper=...
```

- SDR 게임 HDR 변환
- Vulkan/OpenGL: NVIDIA DXGI interop 경유
- 스크린샷: JPEG-XR, JPEG-XL, AVIF, PNG로 HDR 캡처

---

## 7. 인게임 설정 (SKIF)

- **단축키:** Ctrl+Shift+Backspace → ImGui 패널
- **주요 탭:** Render, Textures, Frame Pacing, Latency, HDR
- 파일: `%USERPROFILE%\Documents\My Mods\SpecialK\Profiles\<GameExe>\SpecialK.ini`

---

## 8. Vulkan 지원 현황 (ignis-mi와 직접 관련)

### 현재 상태

**네이티브 Vulkan 지원 없음** — 개발 백버너 상태.

이유: "NVIDIA가 모든 Vulkan/OpenGL 게임에 DXGI 스왑체인 레이어를 배포한 이후 큰 필요성이 없어짐"

### NVIDIA 전용 우회

NVCP에서 Vulkan 프리젠테이션 방식을 "Prefer layered on DXGI Swapchain"으로 설정 → SpecialK가 NVIDIA DXGI interop 레이어를 후킹하여 일부 기능 사용 가능.

**AMD 사용자:** 동등한 우회 방법 없음 → **ignis-mi가 채워야 할 공백**

---

## 9. 버전 히스토리 주요 마일스톤

| 버전 | 주요 내용 |
|------|---------|
| v0.11.1 | HGIG HDR 교정 절차 |
| v25.11.17 | Adaptive Tearing, Unity 엔진 개선 |
| v25.12.1 | 고해상도 Windows 타이머 업그레이드 |
| v26.3.15 | ReShade 6.6+ 호환, Unity il2cpp 지원 |
| v26.4.3.1 | DLSS Ultra Low-Latency, ReShade 6.7 |
| v26.5.15 | VRR 범위 감지, DLSS-D, NVIDIA Smooth Motion |
| v26.6.13.7 | XInput1_3.dll 모드, VRR 감지 개선 |

---

## 10. 알려진 한계점

| 항목 | 내용 |
|------|------|
| **Vulkan 텍스처 모딩** | 지원 안 됨 |
| **AMD + Vulkan** | HDR 등 기능 지원 불가 |
| **안티치트** | EAC/BattlEye 차단 — 멀티플레이어에서 글로벌 인젝션 비활성화 필요 |
| **VRAM 압박** | 텍스처 캐시 과다 시 페이지파일 증가 |
| **D3D12 제한** | Flip Model 강제 등 D3D11 전용 기능 있음 |

---

## 11. ignis-mi 설계 시사점

| SpecialK 패턴 | ignis-mi 대응 |
|--------------|--------------|
| `PresentCallback` 단일 훅 | `vkQueuePresentKHR` intercept |
| 2단계 프레임 리미터 (Present 전/후 분리) | Vulkan fence 기반 동일 구현 가능 |
| Latent Sync — scanline 기반 | `VK_KHR_display` 또는 타이머 기반 |
| CRC32C 텍스처 해시 | ignis-mi는 xxHash64 채택 (동일 개념) |
| `dump/<hash>.dds` / `inject/<hash>.dds` | ignis-mi 동일 디렉터리 컨벤션 채택 |
| `DumpOnFirstLoad` 옵션 | `dump_textures` ini 옵션으로 동일 구현 |
| `vkCmdCopyBufferToImage` intercept | 텍스처 업로드 인터셉션 포인트 (이미 설계됨) |
| Live Texture View 인게임 UI | ignis-mi Hunting Mode 텍스처 뷰 참조 |
| **Vulkan 지원 공백** | ignis-mi가 AMD 포함 전 Vulkan 게임에 SpecialK 기능 제공 |
