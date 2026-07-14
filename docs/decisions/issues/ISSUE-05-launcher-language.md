# ISSUE-05: 런처 구현 언어

## 배경

ignis-mi는 `VK_ADD_LAYER_PATH` 환경변수를 설정하고 게임을 실행하는 런처가 필요하다. 사용자가 직접 환경변수를 설정하는 것은 불편하기 때문이다.

런처는 또한 자동 업데이트(ECDSA 서명 검증), 모드 폴더 경로 설정, 게임 경로 설정 등을 담당한다. XXMI Launcher(Python 100%)가 현재 커뮤니티의 표준이므로, 기술 선택 시 이를 고려해야 한다.

## 현재 상황

### XXMI Launcher 현황

- 언어: Python 100% (현재 Python 3.13 기준)
- 패키징: **Nuitka** (PyInstaller 아님 — 성능/안정성 사유로 전환됨)
- 설치: MSI 온라인 인스톨러 + portable ZIP (ZIP이 Linux 지원 경로)
- 기능: 버전 관리, 자동 업데이트 + 라이브러리 진위 검증, 게임별 컴포넌트 분리
- 라이선스: **GPLv3** — 코드 재사용 시 파생물에 GPL 전파됨 (Option A 검토 시 중요)
- 한계: 번들 크기·콜드 스타트 (Nuitka 전환으로 완화되었으나 네이티브 대비 여전히 큼)

### 런처에 필요한 기능

1. 레이어 검색 경로 + 활성화 환경변수 설정 후 게임 프로세스 실행 — `VK_ADD_LAYER_PATH`는 explicit 레이어의 **검색 경로 추가일 뿐 활성화가 아님**. 활성화는 `VK_LOADER_LAYERS_ENABLE`(로더 1.3.234+, 구형은 deprecated된 `VK_INSTANCE_LAYERS`)가 별도로 필요 (검증 노트 참조)
2. ignis-mi 코어 및 컴포넌트 버전 확인 및 자동 업데이트
3. ECDSA 서명 검증 (업데이트 파일 무결성)
4. 게임 실행 경로 설정 UI
5. 모드 폴더 경로 설정
6. 기본적인 에러 로그 표시

### 후보 언어

| 언어 | 에코시스템 | UI | 배포 | 팀 친화도 |
|------|---------|----|----|---------|
| Python | pip, PyInstaller | tkinter / PyQt | EXE 번들 | XXMI 커뮤니티 표준 |
| C++ (Qt) | CMake | Qt Widgets | 단일 EXE | ignis-mi 코어와 동일 언어 |
| Rust | Cargo | egui / tauri | 단일 EXE | 이식성, 안전성 |
| C# (.NET) | NuGet | WPF / MAUI | EXE | Windows 네이티브 UI |

## 결정해야 할 것

1. **구현 언어 선택**: Python / C++ / Rust / C# 중 하나
2. **UI 프레임워크**: 선택 언어에 따른 UI 라이브러리
3. **ignis-mi 코어와의 언어 통일 여부**: 코어(C++)와 런처를 같은 언어로 유지할지, 분리할지
4. **ECDSA 라이브러리**: 검증에 사용할 구체적 라이브러리 (언어별로 다름)
5. **배포 형식**: 단일 EXE vs 인스톨러 vs portable ZIP

## 옵션

### Option A — Python (XXMI 호환 방향)

XXMI Launcher와 동일한 Python + PyInstaller 스택.

```
장점:
- XXMI 커뮤니티 기여자들이 바로 참여 가능
- XXMI Launcher 코드 일부 재사용 가능
- 스크립팅 편의성 (업데이트 로직 등)
- 빠른 프로토타이핑

단점:
- PyInstaller 번들 크기 크고 콜드 스타트 느림
- ignis-mi 코어(C++)와 언어 분리 → 빌드 시스템 이중화
- 런타임 의존성 번들링 복잡
```

### Option B — C++ (코어와 통일)

ignis-mi 코어와 동일한 C++. UI는 Qt 또는 Dear ImGui (오프스크린).

```
장점:
- 빌드 시스템 단일화 (CMake)
- 런타임 의존성 없음 (정적 링크 가능)
- 코어 라이브러리 직접 호출 가능
- 빠른 실행

단점:
- Qt 라이선스 (LGPL — 상업용 시 주의)
- C++ UI 개발 생산성 낮음
- XXMI 커뮤니티 기여자 참여 장벽 높음
```

### Option C — Rust

현대적 시스템 언어. egui(순수 Rust GUI) 또는 Tauri(웹뷰 기반).

```
장점:
- 메모리 안전, 크로스 플랫폼 (Linux/Steam Deck 고려 시 유리)
- 단일 바이너리 배포
- 성능 우수

단점:
- 팀 내 Rust 경험 여부 불확실
- ignis-mi 코어(C++)와 언어 분리
- 에코시스템 성숙도 (ECDSA 라이브러리 선택지 좁음)
```

### Option D — C# (Windows 전용)

.NET + WPF. Windows 게임 툴링에 일반적.

```
장점:
- Windows 네이티브 UI 품질
- .NET 에코시스템 풍부 (ECDSA 등 라이브러리 다양)
- XXMI 런처 대비 더 나은 UI 가능

단점:
- .NET 런타임 의존 (최근 .NET 8+는 self-contained 배포 가능)
- Linux 지원 제한적 (Phase 4 목표와 충돌)
- ignis-mi 코어와 언어 분리
```

## 제약사항

- Windows 10/11 우선 지원, Linux(Steam Deck)는 Phase 4 목표 — 선택 언어가 Linux 이식성을 차단하면 안 됨
- ECDSA 서명 검증은 필수 (업데이트 무결성)
- 사용자가 따로 런타임을 설치하지 않아도 실행 가능해야 함 (self-contained 배포)
- UI는 최소한의 기능만 — 복잡한 모드 매니저 UI는 Phase 4
- XXMI Launcher 코드를 재사용하면 런처는 GPLv3를 따라야 함 — 코어(레이어)와 런처의 라이선스를 분리할 수 있는 저장소 구조 필요
- 스토어/자체 런처를 거쳐 재실행되는 게임은 환경변수 상속이 끊길 수 있음 — env var 방식의 한계, implicit layer 등록 폴백 고려

## 관련 결정

- ISSUE-04: 에러 로그 위치(`%LOCALAPPDATA%`) — 런처의 "에러 로그 표시" 기능이 읽는 경로
- ISSUE-01: 런처 INI lint(`--check-ini`) 기능이 런처에 탑재됨 (ISSUE-01/02 제안에서 참조)

## 검증 노트 (2026-07-14, Claude 검토)

- "패키징: PyInstaller"는 구정보 — XXMI Launcher는 Nuitka(2.7)로 전환됨 (Python 3.13). "PyInstaller 번들 크기/콜드 스타트" 단점 서술도 이에 맞춰 갱신 필요하여 수정함.
- **XXMI Launcher는 GPLv3** — Option A 장점의 "코드 일부 재사용 가능"에는 GPL 전파 조건이 붙음. 재사용하려면 ignis 런처도 GPLv3여야 함 (별도 프로세스인 코어에는 전파 안 됨 — 저장소 분리로 해결 가능).
- **배경의 `VK_ADD_LAYER_PATH` 서술은 불완전**: 이 변수는 explicit 레이어 매니페스트 검색 경로를 추가할 뿐이고, 레이어 활성화는 `VK_LOADER_LAYERS_ENABLE`(1.3.234+) 또는 구형 `VK_INSTANCE_LAYERS`가 필요. 즉 런처는 환경변수 2개를 설정해야 하며, 대안으로 레지스트리 implicit layer 등록(ReShade 방식 — 모든 Vulkan 앱에 전역 적용)이 있음. **이 선택 자체가 결정 사항인데 목록에 빠져 있어 결정 6으로 추가함.**
- Option B의 "Qt 라이선스 (LGPL — 상업용 시 주의)"는 부정확: LGPL은 상업용 사용 자체는 문제없고, 쟁점은 **정적 링크 시 의무사항**(오브젝트 파일 제공 등). 동적 링크 배포면 무난. 단 "단일 EXE" 장점과 LGPL 동적 링크가 상충하는 점이 진짜 쟁점.
- Option C의 "ECDSA 라이브러리 선택지 좁음"은 사실과 다름: Rust는 RustCrypto(`p256`/`ecdsa`), `ring`, `ed25519-dalek` 등 성숙한 선택지가 충분함. Rust의 실제 약점은 팀 경험 불확실성뿐.
- Option D 보충: Linux 제한은 .NET이 아니라 **WPF**의 제약 — Avalonia를 쓰면 .NET으로도 크로스 플랫폼 가능.

## 결정해야 할 것 (추가)

6. **레이어 등록 방식**: per-process 환경변수(`VK_ADD_LAYER_PATH` + `VK_LOADER_LAYERS_ENABLE`) vs 레지스트리 implicit layer 전역 등록 vs 병행 — 런처의 핵심 동작이므로 언어 선택과 함께 확정 필요

## 제안

### 제안 1 (Claude 초안) — Option A (Python), 단 GPL 격리 + 레이어 등록은 env var 우선

**결정 1 — Python.** 근거:

- 런처는 성능 비결정적 경로 (게임당 1회 실행). 콜드 스타트 2~3초는 UX 마이너 이슈고 Nuitka로 완화 가능 — 언어 선택의 결정 요인이 못 됨.
- 실제 결정 요인은 (a) 기여자 풀: XXMI 커뮤니티 = Python, (b) 검증된 자산: XXMI Launcher의 업데이트/서명 검증/게임별 컴포넌트 로직은 수십만 사용자에게 검증됨. C++/Rust로 재작성하면 이 검증을 처음부터 다시 쌓아야 함.
- Linux(Phase 4): Python은 이식 차단 없음 (XXMI도 ZIP으로 Linux 지원).

**결정 2 — UI 스택은 XXMI Launcher와 동일 스택 승계** (기여자 진입 장벽 최소화). 단 "최소 UI" 제약이므로 스택 교체 비용이 작음 — Phase 4 모드 매니저 UI 설계 시 재평가.

**결정 3 — 언어 통일 불필요 (분리).** 런처는 코어를 FFI로 호출할 일이 없음: 하는 일이 환경변수 설정 + 프로세스 spawn + 파일 다운로드 + 서명 검증뿐. 코어와의 유일한 계약은 버전 매니페스트(JSON) 스키마 → 언어 통일의 실익이 빌드 이중화 비용을 못 넘음.

**GPL 격리 (결정 1의 조건)**: XXMI 코드를 재사용하는 런처는 별도 저장소에서 GPLv3로 공개, 코어(레이어)는 자체 라이선스 유지. 프로세스 분리 + 저장소 분리로 전파 차단. XXMI 코드를 안 쓰기로 하면 이 제약도 해제.

**결정 4 — Python `cryptography` 라이브러리** (사실상 표준, ECDSA P-256 지원). 참고: 신규 설계라면 Ed25519가 더 단순하고 오용 내성이 있으나, XXMI 생태계 호환(키/매니페스트 형식 재사용)이 목적이면 ECDSA 유지가 맞음 — 서명 형식을 XXMI와 맞출지가 선행 질문.

**결정 5 — XXMI 관례 승계**: MSI 온라인 인스톨러(기본) + portable ZIP(고급 사용자·Linux). 사용자가 이미 아는 설치 경험.

**결정 6 (신규) — env var per-process 방식 기본**: 런처가 자식 프로세스에만 `VK_ADD_LAYER_PATH` + `VK_LOADER_LAYERS_ENABLE` 설정. 다른 Vulkan 앱에 영향 없음(블래스트 반경 최소), 레지스트리 오염 없음, 제거 = 런처 안 쓰면 끝. implicit layer 전역 등록은 env 상속이 끊기는 게임(자체 런처 체인)이 확인될 때 opt-in 폴백으로만 제공 — ReShade가 전역 등록 방식이라 발생하는 "모든 앱에 주입" 부작용을 기본값으로 삼지 않음.
