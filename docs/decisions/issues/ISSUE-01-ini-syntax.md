# ISSUE-01: INI 문법 변경 범위

## 배경

ignis-mi는 기존 EFMI/WWMI 모드 제작자들이 최소한의 변경으로 전환할 수 있도록 3DMigoto/XXMI의 d3dx.ini 문법을 기반으로 한다. 그러나 ignis-mi는 DX11이 아닌 Vulkan을 대상으로 하므로, 일부 문법은 의미가 달라지거나 새로운 키워드가 필요하다.

무엇을 그대로 유지하고 무엇을 바꾸거나 추가할지 명확히 정의해야 SRS의 "External Interface Specifications — INI 포맷" 섹션을 작성할 수 있다.

## 현재 상황

### 3DMigoto/XXMI 핵심 문법 (현재 커뮤니티 표준)

```ini
[Rendering]
shader_hash = 3dmigoto          ; 기본값: unseeded FNV-1 64비트
                                ; embedded = DXBC 내장 MD5류 해시 앞 절반
                                ; bytecode = 바이트코드+시그니처 청크만 crc32c (디버그 정보 변동 회피용)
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
- 해시 알고리즘: FNV-1 64비트(셰이더 기본) / FNV·crc32c 32비트(텍스처·버퍼) → xxHash64로 단일화 (ISSUE-02)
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
- DX11 슬롯(`t0`, `cb1` 등) → Vulkan `(set, binding)` 매핑은 게임이 셰이더를 어떻게 컴파일했는지(DXC `-fvk-*-shift` 옵션, `[[vk::binding]]` 명시 등)에 따라 임의로 달라지므로 **범용 자동 매핑은 불가능** — Option A의 "내부적으로 매핑"은 일반적으로 성립하지 않음

## 관련 결정

- ISSUE-02: 해시 표기 형식 (`hash` 키의 자릿수 규칙과 직결)
- ISSUE-06: SPIR-V 해시 안정성 전략 (`shader_hash` 값 정의와 직결 — 두 이슈는 함께 확정해야 함)

## 검증 노트 (2026-07-14, Claude 검토)

- 원문의 "DXBC 바이트코드 기반 CRC32" 및 "CRC32 → xxHash64"는 부정확하여 수정함. 3DMigoto 셰이더 해시 기본값은 unseeded FNV-1 64비트(`3dmigoto`)이고, `bytecode` 옵션이 crc32c(바이트코드+시그니처 청크만), `embedded`는 DXBC 내장 해시임.
- 3DMigoto가 `bytecode` 옵션을 도입한 동기가 정확히 ISSUE-06의 문제와 동일함(컴파일러 버전·디버그 정보 등 빌드 환경 변화로 인한 해시 변동 회피, 중복 셰이더 축소). 즉 **`shader_hash`를 "해시 전략 선택 스위치"로 쓰는 선례가 이미 존재** → 아래 제안 1의 근거.
- Mesa 드라이버의 SPIR-V 덤프/교체(`MESA_SPIRV_DUMP_PATH`)도 full-blob 해시(BLAKE3) 파일명 기반 — full blob 해시가 업계 표준 접근임을 뒷받침. 파이프라인 캐시 무결성용 `VK_EXT_shader_module_identifier`도 blob 단위 식별.
- ISSUE-02의 현황 표에 있는 "DXBC CRC32+SHA1"도 같은 이유로 부정확 (별도 수정 필요).

## 제안

### 제안 1 (Claude 초안) — Option B 채택, 세부안

**결정 1 — `shader_hash`**: 기존 값 재사용하지 않고 신규 값 도입.

```ini
[Rendering]
shader_hash = spirv         ; 기본. SPIR-V 전체 blob xxHash64 (ISSUE-06 Option A)
; shader_hash = spirv-stable ; 헤더 정규화 + OpName/OpLine 제거 후 해싱 (ISSUE-06 Option B+C)
```

`bytecode` 재사용 반대 — DXBC 시절 용어를 SPIR-V에 붙이면 기존 사용자에게 "같은 해시가 나온다"는 오해를 유발. 기존 값(`3dmigoto`/`embedded`/`bytecode`)은 경고 후 `spirv`로 처리.

**결정 2 — 교체 파일 확장자**: `.spv`와 `.hlsl` 모두 허용. 같은 스템이 둘 다 존재하면 `.spv` 우선(컴파일 불필요·결정적). `.hlsl`은 DXC 런타임 컴파일 + 디스크 캐시. `.txt`는 미지원(경고) — 3DMigoto의 `.txt`는 HLSL/asm 겸용이라 모호했으므로 명시적 확장자로 전환.

**결정 3 — 슬롯 표기**: 신규 표기 `vk-s{set}-b{binding}` 도입.

```ini
[TextureOverrideDiffuse]
hash = a3f1cc20b7e49d12
vk-s0-b3 = ResourceDiffuse   ; descriptor set 0, binding 3
```

Vulkan은 바인딩의 스테이지 소속이 파이프라인 레이아웃에 정의되므로 `ps-`/`vs-` 접두사 불필요. 기존 `ps-t0` 등은 파싱은 하되 deprecated 경고 후 무시 (자동 매핑 불가 — 제약사항 참조). Frame Analysis 덤프가 `(set, binding)`을 그대로 출력하므로 모드 제작자 워크플로는 동일하게 유지됨.

**결정 4 — DXBC 전용 키**: 일반 원칙("경고 후 무시") 적용. 단 사용 빈도 높은 키(`export_shaders`, `cache_shaders`, `shader_hash=3dmigoto` 등)는 대체 문법을 안내하는 전용 경고 메시지 제공.

**결정 5 — 신규 섹션**: Phase 1에서는 도입하지 않음. push constant는 command list 키 확장(`push = ...`)으로 커버 가능한지 Phase 2에서 재평가. render pass/pipeline 수준 조작이 필요해지면 `[PipelineOverride*]` 신설 — 현 시점에는 섹션 이름만 예약.

**보완책**: 런처에 INI lint(`--check-ini`)를 넣어 deprecated 키 리포트 + 자동 변환 제안 → Option B의 단점(두 문법 병존 파서 복잡도)을 도구로 완화하고, 병존 기간을 메이저 버전 1회로 한정.
