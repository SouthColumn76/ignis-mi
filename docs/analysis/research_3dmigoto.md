# 3DMigoto 심층 조사 보고서

> ignis-mi 요구사항 분석용 — Step 1 조사 결과
> 참고: GitHub bo3b/3Dmigoto, leotorrez 모딩 가이드, XXMI-Libs-Package

---

## 1. 개요

- **저장소:** https://github.com/bo3b/3Dmigoto
- **동작 방식:** `d3d11.dll`을 게임 폴더에 배치 → DX11 API 후킹
- **원래 목적:** NVIDIA 3D Vision 스테레오스코픽 버그 수정
- **현재 주 용도:** 애니메이션 게임 캐릭터/셰이더/텍스처 모딩

---

## 2. 핵심 기능

### 2.1 셰이더 해시 기반 교체

셰이더는 DXBC 바이트코드의 CRC32/SHA1 해시로 식별.

**ShaderFixes 폴더 명명 규칙:**
```
ShaderFixes/
  <hash>-ps_replace.txt    ← 픽셀 셰이더 (HLSL + 인라인 ASM)
  <hash>-vs_replace.txt    ← 버텍스 셰이더
  <hash>-cs_replace.txt    ← 컴퓨트 셰이더
```

**ini 교체 문법:**
```ini
[ShaderOverrideDilucFlame]
hash = 4d4da8a4cbe1149a
ps = ShaderFixes\4d4da8a4cbe1149a-ps_replace.txt
handling = skip
drawindexed = auto
```

### 2.2 텍스처 해시 기반 교체

**지원 포맷:** DDS (BC7_UNORM, BC7_UNORM_SRGB 등 DXGI 포맷 전부)

**3단 구조 ini 문법:**
```ini
; 1. 리소스 정의
[ResourceDiffuse]
filename = Diffuse.dds

; 2. ShaderOverride로 텍스처 체크 트리거 (성능 최적화)
[ShaderOverrideCharBody]
hash = f8143fa00dc241fe
checktextureoverride = ps-t0

; 3. TextureOverride로 교체
[TextureOverrideCharBodyDiffuse]
hash = d27db883
ps-t0 = ResourceDiffuse
ps-t1 = ResourceLightmap
```

- `checktextureoverride`: 특정 셰이더가 실행될 때만 텍스처 체크하도록 제한 (성능)

### 2.3 버텍스/인덱스 버퍼 교체

```ini
[TextureOverrideCharVB]
hash = <ib_hash>
match_first_index = <index_offset>   ; 같은 IB 내 특정 오브젝트 구분
vb0 = ResourceVB
ib = ResourceIB
handling = skip
drawindexed = auto

[ResourceVB]
type = Buffer
stride = 40              ; 버텍스 하나의 바이트 크기
filename = Char.vb

[ResourceIB]
type = Buffer
format = DXGI_FORMAT_R16_UINT
filename = Char.ib
```

### 2.4 Hunting Mode

**활성화:** `d3dx.ini`에서 `hunting = 1`

**기본 키 바인딩 (Numpad):**

| 키 | 기능 |
|----|------|
| Numpad 1/2 | Pixel Shader 이전/다음 |
| Numpad 4/5 | Vertex Shader 이전/다음 |
| Numpad 3/6 | PS/VS 마킹 (해시 클립보드 복사 + 덤프) |
| F8 | Frame Analysis 덤프 |
| F10 | ShaderFixes 핫 리로드 |

마킹된 셰이더는 화면에서 사라짐(invisible). 이 방식으로 특정 오브젝트의 셰이더를 좁혀나감.
마킹 시 `dump_shaders = 1`이면 `ShaderFixes/<hash>-ps_replace.txt` 자동 생성.

**오버레이 표시:** 현재 선택 PS/VS/IB/VB 해시값, 각 타입별 카운터

### 2.5 d3dx.ini 구조

```ini
[Include]
include_recursive = Mods        ; Mods/ 하위 모든 .ini 자동 로드
exclude_recursive = Mods\DISABLED

[Rendering]
shader_hash = bytecode          ; 또는 "3dmigoto" (커스텀 해시)
cache_shaders = 1
export_shaders = 0              ; 1: ShaderCache에 전체 덤프
override_directory = ShaderFixes
cache_directory = ShaderCache

[Hunting]
hunting = 0
next_pixelshader = VK_NUMPAD2
prev_pixelshader = VK_NUMPAD1
mark_pixelshader = VK_NUMPAD3
reload_fixes = VK_F10
analyse_frame = VK_F8
verbose_overlay = 1

[Constants]
global $ActiveCharacter = 0
global persist $setting = 0    ; persist: d3dx_user.ini에 저장, 재시작 후 유지

[Present]
post $ActiveCharacter = 0      ; 매 프레임 실행
```

### 2.6 커맨드 리스트(CommandList) 시스템

```ini
[CommandListCharSwitch]
$ActiveCharacter = 1

if $ActiveCharacter == 1
    run = CustomShaderDilucFlame
else if $ActiveCharacter == 2
    run = CommandListKaeyaIce
else
    handling = skip
endif

; 리소스를 셰이더 슬롯에 바인딩
ps-t0 = ResourceCustomTex
post ps-t0 = null              ; 드로우 후 슬롯 해제

; IniParams를 통해 셰이더에 값 전달
x180 = $ActiveCharacter
y180 = time                    ; time: 내장 변수
```

**HLSL에서 IniParams 수신:**
```hlsl
#define ACTIVE_CHARACTER IniParams[180].x
#define CURRENT_TIME     IniParams[180].y

if (ACTIVE_CHARACTER == 1) {
    output.rgb = flame_color;
}
```

**커맨드 리스트 내 특수 변수:**
- `time` — 게임 시작 후 경과 시간
- `$\w+` — 사용자 정의 전역 변수
- `IniParams[N].xyzw` — 셰이더로 전달되는 상수 버퍼 슬롯

### 2.7 Constants / 상수 인젝션

```ini
[Constants]
global $ActiveChar = 0
global persist $Volume = 1     ; d3dx_user.ini에 자동 저장

; 키 섹션으로 토글
[KeyToggleHUD]
key = VK_F5
type = toggle
$ShowHUD = 0, 1
```

### 2.8 Frame Analysis

**트리거:** F8

**출력 폴더:** `FrameAnalysis-YYYY-MM-DD-HHMMSS\`

| 파일 패턴 | 내용 |
|---------|------|
| `<DrawID>-ps-t<N>=<hash>.dds` | 픽셀 셰이더 텍스처 슬롯 |
| `<DrawID>-vs-cb<N>=<hash>.buf` | Constant Buffer |
| `<DrawID>-vb0=<hash>.txt` | Vertex Buffer (텍스트) |
| `<DrawID>-ib=<hash>.buf` | Index Buffer (바이너리) |
| `<DrawID>-o<N>=<hash>.dds` | Render Target |
| `deduped/<hash>-<format>.dds` | 중복 제거 텍스처 |
| `ShaderUsage.txt` | 셰이더별 사용된 텍스처 해시 목록 |

### 2.9 셰이더 핫 리로드

- F10으로 ShaderFixes 폴더 전체 리로드
- 게임 재시작 없이 즉시 적용
- 컴파일 에러 시 약 1초간 아티팩트 발생

---

## 3. 실제 모드 개발 워크플로우

### 단계 1: 환경 설정
1. 게임 폴더에 `d3d11.dll`, `d3dx.ini` 배치
2. `hunting = 1`, `export_shaders = 1`, `cache_shaders = 1` 설정
3. `Mods/` 폴더 생성

### 단계 2: 타깃 식별 (Hunting)
1. 게임 실행, Numpad로 PS/VS 순회
2. 오브젝트가 사라지는 셰이더에서 Numpad 3으로 마킹
3. 해시 클립보드 복사, `ShaderFixes/<hash>-ps_replace.txt` 자동 생성
4. F8 Frame Analysis 덤프 → 텍스처 해시, 버텍스 구조 파악

### 단계 3: 모드 파일 작성
1. `Mods/MyMod/` 폴더 생성
2. `MyMod.ini` 작성 (ShaderOverride + TextureOverride + Resource 섹션)
3. DDS / `.vb` / `.ib` 파일 배치
4. F10 핫 리로드하며 반복 테스트

### 단계 4: 배포
- `hunting = 0`, `export_shaders = 0`으로 되돌리기
- `Mods/` 폴더만 압축 배포

### 모드 충돌 회피
- 같은 해시에 여러 TextureOverride → 마지막 로드된 것이 적용됨
- 비활성화 관례: `Mods/DISABLED_<name>/` 폴더명 접두사
- `exclude_recursive`로 폴더 단위 비활성화

---

## 4. 디렉토리 구조

```
게임 실행 폴더/
├── d3d11.dll             ← 3DMigoto 핵심 (DX11 DLL 교체)
├── d3dx.ini              ← 메인 설정
├── d3dx_user.ini         ← persist 변수 자동 저장 (1분 주기)
├── d3d11_log.txt         ← 로그
├── ShaderFixes/          ← 셰이더 수정본
│   └── <hash>-ps_replace.txt
├── ShaderCache/          ← 자동 생성 캐시
├── Mods/                 ← 모드 폴더
│   ├── Character_A/
│   │   ├── CharA.ini
│   │   ├── Diffuse.dds
│   │   └── Lightmap.dds
│   └── DISABLED_Character_B/
└── FrameAnalysis-YYYY-MM-DD-HHMMSS/
    ├── deduped/
    └── ShaderUsage.txt
```

---

## 5. 버전 히스토리

| 버전 | 날짜 | 주요 변경 |
|------|------|---------|
| 1.0.1 | 2014-03 | 초기 릴리스. Hunting, x32/x64 |
| 1.1.36 | 2014-07 | 오버레이, Frame Analysis, Geometry/Compute 셰이더 |
| 1.2.57 | 2018-04 | TextureOverride fuzzy 매칭 |
| 1.3.16 | 2019-01 | **현재 최신 안정.** ShaderRegex 성능 개선, ReShade 호환, Indirect draw |
| 1.4.9 | 2025-02 | Pre-release. VS2022, Unity D3D11On12 버그 수정 |

### 게임별 포크

| 포크 | 저장소 | 특징 |
|------|--------|------|
| **GIMI** | SilentNightSound/GI-Model-Importer | Genshin Impact 전용, Blender 플러그인 연동 |
| **XXMI** | SpectrumQT/XXMI-Libs-Package | 스테레오 제거("2DMigoto"), UTF-8, 버퍼 리사이징 내장 |
| **SRMI** | SilentNightSound/SR-Model-Importer | Honkai: Star Rail 전용 |

---

## 6. 알려진 한계점

| 한계 | 내용 |
|------|------|
| **DX11 전용** | DX12, Vulkan 게임 미지원. D3D11On12 부분 지원 (v1.4.9) |
| **해시 불안정** | 게임 패치 시 DXBC 바이트코드 변경 → 해시 깨짐. ShaderRegex로 일부 대응 |
| **안티치트** | DLL 인젝션 방식 자체가 EAC/BattlEye 등에서 탐지됨 |
| **ReShade 동거** | 두 툴이 모두 `d3d11.dll` 점유 → `proxy_d3d11`로 체이닝 필요 |
| **텍스처 해시 오염** | 런타임 텍스처 업데이트/복사 시 해시 오염 가능 |

---

## 7. ignis-mi 설계 시사점

| 3DMigoto 패턴 | ignis-mi 대응 방향 |
|--------------|-----------------|
| `[ShaderOverride*]` ini 섹션 | Vulkan SPIR-V 해시 기반 동일 문법 채택 |
| `[TextureOverride*]` ini 섹션 | Vulkan image 해시 기반 동일 문법 채택 |
| `include_recursive = Mods` | 동일 패턴 — 모드 작성자 전환 비용 최소화 |
| Hunting Mode (Numpad) | Vulkan drawcall skip으로 구현 (Developer Mode) |
| IniParams → HLSL `x180 = $var` | Vulkan push constant / descriptor set으로 동일 메커니즘 |
| F10 핫 리로드 | watchdog + vkQueueSubmit fence로 다음 프레임 적용 |
| Frame Analysis F8 | SPIR-V 덤프 + 리소스 스냅샷 (Developer Mode) |
| `persist $var` → d3dx_user.ini | ignis_user.ini로 동일 패턴 |
| `DISABLED_` 폴더 접두사 | 동일 컨벤션 유지 |
