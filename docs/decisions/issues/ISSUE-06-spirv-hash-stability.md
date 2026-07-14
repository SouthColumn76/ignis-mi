# ISSUE-06: SPIR-V 해시 안정성 전략

## 배경

ignis-mi는 `vkCreateShaderModule` 호출 시 SPIR-V 바이트코드를 해싱하여 교체 대상 셰이더를 식별한다. 이 해시 값이 모드 파일의 `[ShaderOverride*]` 섹션에 기록되며, 게임 업데이트 시 해시가 변경되면 모드가 동작하지 않게 된다.

해시 안정성이 낮으면 게임 패치마다 모드 파일을 수동으로 갱신해야 하는데, 이는 DXBC 기반 도구들이 겪는 가장 큰 불만 요인이다. 반면 안정성을 높이려면 해시 계산 방식을 복잡하게 해야 하며, 충돌 가능성이 늘어날 수 있다.

이 결정은 이미 `docs/decisions/DECISIONS.md`에 "full blob 해시를 기본, 충돌 발생 시 전환 검토"로 잠정 기록되어 있으나, SRS 작성 전에 확정 여부를 결정해야 한다.

## 현재 상황

### SPIR-V 바이너리 구조

```
[Magic: 0x07230203] [Version] [Generator] [Bound] [Reserved]
[OpCapability ...]
[OpExtension ...]
[OpMemoryModel ...]
[OpEntryPoint ...]     ← 진입점 이름 포함
[OpDecorate ...]       ← 바인딩/로케이션 정보
[OpTypeXxx ...]        ← 타입 정의
[OpConstant ...]       ← 상수값
[OpFunction ...]       ← 실제 셰이더 코드
...
```

### 게임 패치 시 SPIR-V가 바뀌는 주요 원인

| 원인 | 변경 범위 | 해시 영향 |
|------|---------|---------|
| 셰이더 로직 변경 | 전체 OpFunction 섹션 | 전체 blob 변경 |
| 컴파일러 최적화 변경 | OpConstant, 명령 순서 | 전체 blob 변경 |
| 디버그 심볼 추가/제거 | OpName, OpLine | 전체 blob 변경, 로직 동일 |
| 바인딩 번호 변경 | OpDecorate | 전체 blob 변경 |
| 진입점 이름 변경 | OpEntryPoint | 전체 blob 변경 |
| Generator magic 변경 | 헤더 [Generator] 필드 | 전체 blob 변경 |

### 안정적인 해시 후보 영역

디버그 심볼, Generator, Bound 등 의미 없는 변경에 영향받지 않으려면 특정 섹션만 해싱:

- **타입 섹션만** (OpType*, OpConstant): 셰이더의 입출력 인터페이스 반영
- **타입 + 데코레이션** (OpType* + OpDecorate): 바인딩 레이아웃까지 포함
- **정규화 후 전체 blob**: 헤더 정규화 + OpName/OpLine 제거 후 해싱

### 충돌 가능성 비교

| 전략 | 동일 해시 가능 경우 | 게임 내 셰이더 수 고려 |
|------|----------------|-------------------|
| 전체 blob | 완전히 동일한 바이트 배열만 | 충돌 불가 |
| 타입+데코레이션만 | 다른 로직이지만 인터페이스 동일한 셰이더 | 이론적으로 가능 |
| 타입만 | 더 많은 경우 충돌 | 실제 게임에서 발생 가능 |

## 결정해야 할 것

1. **기본 해시 전략**: 전체 blob vs 정규화 후 blob vs 선택적 섹션
2. **헤더 필드 처리**: Generator(컴파일러 ID), Bound(ID 상한), Reserved 필드를 해싱에서 제외할지
3. **OpName/OpLine 처리**: 디버그 심볼을 해싱에서 제외할지 (컴파일러 버전마다 달라짐)
4. **충돌 발생 시 폴백**: 충돌 감지 시 전체 blob 해시로 자동 전환할지, 에러로 처리할지
5. **ShaderRegex 도입 시점**: 정규식 기반 셰이더 매칭(3DMigoto 1.3 기능)을 Phase 1에 포함할지, Phase 3으로 미룰지
6. **훅 커버리지** (검증 노트에서 추가): `vkCreateShaderModule` 외에 SPIR-V가 유입되는 경로(maintenance5의 pNext 체이닝, `vkCreateShadersEXT`)를 Phase 1에서 지원할지

## 옵션

### Option A — 전체 blob 해시 (현재 잠정 결정)

```cpp
uint64_t hash = xxhash64(spirv_words.data(), spirv_words.size() * 4, seed);
```

- 장점: 구현 단순, 충돌 불가, 셰이더 동일성 완벽 보장
- 단점: 디버그 심볼/컴파일러 버전 변경만으로도 해시 변경 → 게임 패치마다 모드 갱신 필요

### Option B — 헤더 정규화 후 blob 해시

헤더 5개 워드 중 Generator(인덱스 2), Bound(인덱스 3), Reserved(인덱스 4)를 0으로 마스킹 후 해싱.

```cpp
uint32_t normalized[5] = { words[0], words[1], 0, 0, 0 };
// 이후 instruction 섹션은 그대로
```

- 장점: 컴파일러 변경에 무관한 안정성, 구현 단순
- 단점: OpName/OpLine (디버그 심볼) 변경에는 여전히 취약

### Option C — OpName/OpLine 제거 후 해시

SPIR-V 명령어 스트림에서 OpName(5), OpLine(8), OpNoLine(317) 명령어를 필터링 후 해싱.

```cpp
std::vector<uint32_t> stripped;
for (/* SPIR-V instruction 순회 */) {
    if (opcode != OpName && opcode != OpLine && opcode != OpNoLine)
        stripped.insert(end, words);
}
uint64_t hash = xxhash64(stripped.data(), stripped.size() * 4, seed);
```

- 장점: 디버그 빌드 여부에 무관한 해시 안정성
- 단점: SPIR-V 파서 필요 (최소한의 명령어 순회), 구현 복잡도 증가

### Option D — 타입 + 데코레이션 섹션만 해시

OpType*, OpDecorate, OpMemberDecorate 명령어만 추출하여 해싱.

- 장점: 셰이더 로직 변경에 무관, 인터페이스가 같으면 동일 해시 (인터페이스 기반 식별)
- 단점: 다른 로직을 가진 셰이더가 같은 해시를 가질 수 있음 (충돌) → 잘못된 교체 위험

### Option E — 이중 해시 (표시용 + 검증용)

모드 파일에는 Option C 해시(안정)를 표시, 실제 교체 전 Option A 해시(전체)로 최종 검증.

```ini
[ShaderOverrideBody]
hash = 4d4da8a4cbe1149a       ; 정규화 해시 (안정, 모드 파일에 기록)
; 내부적으로 전체 blob 해시도 계산하여 교체 전 확인
```

- 장점: 안정성 + 정확성 동시 달성
- 단점: 두 해시 계산 → 초기화 오버헤드 2배, 구현 복잡도

## 제약사항

- 해시 계산은 `vkCreateShaderModule` 호출 시 동기적으로 수행 — 지나치게 복잡한 파싱은 초기화 지연 유발 (ISSUE-03 초기화 예산)
- **`vkCreateShaderModule`이 유일한 유입 경로가 아님**: VK_KHR_maintenance5는 `VkShaderModuleCreateInfo`를 파이프라인 생성에 직접 체이닝(모듈 핸들 NULL)하는 것을 허용하고 오히려 권장하며, VK_EXT_shader_object(`vkCreateShadersEXT`)도 모듈 없이 SPIR-V를 받음 — 해시 지점을 "셰이더 모듈 생성"이 아니라 "SPIR-V 블롭 유입 지점"으로 정의해야 함
- 충돌 발생 시 잘못된 셰이더가 교체되면 게임 렌더링 아티팩트 또는 크래시 위험 → 충돌 허용도 낮아야 함
- 모드 제작자가 Frame Analysis로 덤프한 해시와 INI에 기록하는 해시가 반드시 일치해야 함 (같은 알고리즘 사용)

## 관련 결정

- DECISIONS.md: "SPIR-V 해시 안정성 — 현재 full blob 해싱, 충돌 발생 시 선택적 해싱 전환 검토" (잠정)
- ISSUE-01: `shader_hash = spirv / spirv-stable` 값 정의 (이 이슈의 결과가 그 값의 의미를 정함)
- ISSUE-02: 해시 표시 형식 (16자리 hex)
- ISSUE-03: 초기화 단계 성능 목표
- ISSUE-04: 충돌 감지 시 에러 정책 (WARN + 표면화)

## 검증 노트 (2026-07-14, Claude 검토)

- SPIR-V 헤더 구조·패치 시 변경 원인 표·충돌 가능성 비교는 정확함.
- **Option C의 제거 목록(OpName/OpLine/OpNoLine)은 불완전**: SPIR-V 스펙 §2.4가 정의하는 디버그 명령은 OpSourceContinued(2), OpSource(3), OpSourceExtension(4), OpName(5), OpMemberName(6), OpString(7), OpLine(8), OpNoLine(317), OpModuleProcessed(330)이며, 추가로 NonSemantic.Shader.DebugInfo 확장 명령(OpExtInstImport/OpExtInst 경유)도 존재. OpName만 지우고 OpMemberName을 남기면 목적을 달성하지 못함 — "스펙 §2.4 디버그 명령 전체 + NonSemantic debug ExtInst"로 정의해야 함.
- **Option B·C의 공통 한계가 명시되어 있지 않음**: 컴파일러 버전이 바뀌면 ID 번호 자체가 재할당되어 명령 스트림 전체가 달라짐 → 디버그 명령 제거로는 방어 불가. 즉 Option C가 방어하는 것은 "디버그 정보만 바뀐 패치"뿐. ID 재번호까지 방어하려면 정규화(canonicalization)가 필요하며, glslang의 **spirv-remap**이 정확히 이 목적(결정적 ID 재매핑 + 디버그 제거)의 선례임.
- **이슈 전제의 구멍**: `vkCreateShaderModule`만 후킹하면 VK_KHR_maintenance5(파이프라인 생성에 SPIR-V 직접 체이닝 — 스펙이 모듈 사용 안 함을 권장)와 VK_EXT_shader_object 경로를 놓침. 최신 엔진일수록 모듈 우회 가능성이 높음. 제약사항과 결정 6으로 추가함.
- 참고 선례: Mesa의 SPIR-V 덤프/교체는 full blob 해시(BLAKE3) 기반, `VK_EXT_shader_module_identifier`도 blob 단위 식별 — full blob이 표준 접근임을 뒷받침 (ISSUE-01 검증 노트와 동일).

## 제안

### 제안 1 (Claude 초안) — Option A 확정 + `spirv-stable` 옵트인 (Option B+C 확장판), Option E는 보조 키로 흡수

**결정 1 — 기본은 full blob (Option A) 확정.** DECISIONS.md 잠정 결정 유지. 근거: 충돌 0, 구현 0순위, "덤프 해시 = INI 해시" 불변식 자동 충족, Mesa·shader_module_identifier와 같은 표준 접근. 안정성 문제는 아래 옵트인으로 대응.

**결정 2+3 — `shader_hash = spirv-stable` 옵트인 제공** (ISSUE-01 결정 1과 동일 문법):

- 헤더: Generator·Bound·Schema 워드 0 마스킹 (Magic·Version은 유지)
- 명령: 스펙 §2.4 디버그 명령 전체 + NonSemantic debug ExtInst 제거 (검증 노트의 완전한 목록 — OpName 3종만이 아님)
- 구현은 단일 선형 스캔 O(n)이라 ISSUE-03 초기화 예산 내
- **한계를 SRS에 명시**: 이 전략은 "디버그 정보만 바뀐 패치"를 방어할 뿐, 컴파일러 버전 변경(ID 재번호)에는 무력. ID 정규화(spirv-remap식)는 효과 대비 복잡도가 커서 Phase 2+에서 실측 후 검토 — 게임 패치 시 해시 생존율을 측정해 근거 확보.

**결정 4 — 충돌 폴백**: full blob은 충돌 불가라 해당 없음. `spirv-stable` 사용 시 로드 타임에 stable→full 매핑을 유지하고, 같은 stable 해시에 서로 다른 blob이 감지되면 **매칭 전부에 적용 + WARN** (ISSUE-04 표면화 정책 정합). 오적용이 우려되는 모드는 보조 키로 핀 고정:

```ini
[ShaderOverrideBody]
hash = 4d4da8a4cbe1149a        ; spirv-stable 해시
verify_hash = 9f2ee1b04a77c3d5 ; (선택) full blob 해시 — 일치할 때만 교체
```

Option E(이중 해시)의 이점을 옵트인 키로 흡수 — 상시 2배 계산 비용 없이 필요한 모드만 지불.

**결정 5 — ShaderRegex는 Phase 3.** 3DMigoto의 ShaderRegex는 HLSL/asm **텍스트**에 대한 정규식인데 SPIR-V는 바이너리라 직역이 불가능. 도입하려면 SPIR-V 명령 패턴 매칭이라는 별도 설계가 필요 — 해시 안정성 보완책으로는 위 spirv-stable이 먼저.

**결정 6 — 훅 커버리지**: Phase 1은 `vkCreateShaderModule` + maintenance5 pNext 체이닝 경로까지 (해싱 함수를 공유하는 단일 유입점으로 추상화). `vkCreateShadersEXT`는 대상 게임이 사용할 때 추가 — 단 SRS에는 "SPIR-V 유입 지점"이라는 추상 정의로 기술해 확장을 막지 않기.
