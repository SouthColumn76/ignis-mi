# ISSUE-01: INI 문법 변경 범위

## 배경

ignis-mi는 기존 EFMI/WWMI 모드 제작자들이 최소한의 변경으로 전환할 수 있도록 3DMigoto/XXMI의 d3dx.ini 문법을 기반으로 한다. 그러나 ignis-mi는 DX11이 아닌 Vulkan을 대상으로 하므로, 일부 문법은 의미가 달라지거나 새로운 키워드가 필요하다.

무엇을 그대로 유지하고 무엇을 바꾸거나 추가할지 명확히 정의해야 SRS의 "External Interface Specifications — INI 포맷" 섹션을 작성할 수 있다.

## 현재 상황

### 3DMigoto/XXMI 핵심 문법 (현재 커뮤니티 표준)

```ini
[Rendering]
shader_hash = bytecode          ; DXBC 바이트코드 기반 CRC32
cache_shaders = 1

[ShaderOverrideName]
hash = 4d4da8a4cbe1149a         ; 16자리 hex (셰이더)
ps = ShaderFixes\hash-ps_replace.txt
handling = skip
drawindexed = auto

[TextureOverrideName]
hash = d27db883                 ; 8자리 hex (텍스처/IB)
ps-t0 = ResourceDiffuse

[ResourceName]
type = Buffer
stride = 40
filename = Char.vb

[Include]
include_recursive = Mods
exclude_recursive = Mods\DISABLED

[Constants]
global $ActiveChar = 0
global persist $Volume = 1

[Present]
post $ActiveChar = 0

[Hunting]
hunting = 0
next_pixelshader = VK_NUMPAD2
analyse_frame = VK_F8
reload_fixes = VK_F10
```

### ignis-mi에서 달라지는 점

- 셰이더 바이트코드: DXBC → SPIR-V
- 셰이더 교체 파일: `.txt` (HLSL) → `.spv` (SPIR-V) 또는 `.hlsl` (DXC 런타임 컴파일)
- 해시 알고리즘: CRC32 → xxHash64
- 셰이더 슬롯 명칭: `ps-t0`, `vs-cb1` 등 DX11 바인딩 → Vulkan descriptor set/binding 표기 필요 여부

## 결정해야 할 것

1. **`shader_hash` 옵션 재정의**: `bytecode`의 의미를 SPIR-V 전체 블롭 해시로 재사용할지, 새 값(`spirv`, `spirv-stable` 등)을 도입할지
2. **셰이더 교체 파일 확장자**: `.hlsl`만 허용할지, `.spv`도 허용할지, 아니면 둘 다 허용하고 우선순위를 정할지
3. **텍스처/리소스 슬롯 표기**: `ps-t0`, `vs-cb1` 같은 DX11 슬롯 명칭을 그대로 쓸지, Vulkan descriptor 표기(`set=0 binding=1`)로 바꿀지
4. **기존 문법 중 제거할 것**: DXBC 전용 옵션 (`export_shaders`, `cache_shaders`, `shader_hash = 3dmigoto` 등) 처리 방식 — 에러 vs 무시 vs 유지
5. **ignis-mi 전용 신규 섹션/키**: Vulkan에만 존재하는 개념(render pass, descriptor set, push constant)을 INI에서 표현해야 할 경우 문법

## 옵션

### Option A — 최대 호환 (문법 변경 최소화)

기존 문법을 최대한 유지. `ps-t0` 같은 DX11 명칭도 그대로 수용하되, 내부적으로 Vulkan 바인딩으로 매핑.
- 장점: 기존 모드 파일 수정 없이 바로 동작 가능 (이식성 극대화)
- 단점: DX11 개념이 ignis-mi INI에 잔류 → 혼란 유발, 장기 유지보수 부담

### Option B — 점진적 확장 (핵심 유지 + 명확한 대체)

핵심 구조(`[ShaderOverride*]`, `[TextureOverride*]`, `[Resource*]`, 해시 형식, Mods/ 컨벤션)는 유지. DX11 전용 표현은 deprecated 처리하고 ignis-mi 전용 대체 문법 제공.
- 장점: 커뮤니티 전환 비용 낮으면서 ignis-mi 개념에 맞는 문법 확보
- 단점: 두 문법 병존 기간 동안 파서 복잡도 증가

### Option C — 새 문법 설계 (하위 호환 포기)

ignis-mi 전용 문법 새로 설계. 기존 모드는 변환 도구 제공.
- 장점: 깔끔한 추상화, Vulkan 개념 정확히 표현
- 단점: 커뮤니티 전환 장벽 높음, 기존 수천 개 모드 파일 무효화

## 제약사항

- 기존 EFMI/WWMI 모드 제작자가 최소 수정으로 전환 가능해야 함 (Option C 사실상 불가)
- `[ShaderOverride*]`, `[TextureOverride*]`, `Mods/include_recursive`, `DISABLED_` 폴더 컨벤션은 반드시 유지
- INI 파서는 알 수 없는 키를 경고 후 무시해야 함 (모드 파일 전방 호환성)

## 제안

<!-- 각자 제안을 아래에 추가 -->
