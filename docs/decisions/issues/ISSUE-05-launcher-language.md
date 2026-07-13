# ISSUE-05: 런처 구현 언어

## 배경

ignis-mi는 `VK_ADD_LAYER_PATH` 환경변수를 설정하고 게임을 실행하는 런처가 필요하다. 사용자가 직접 환경변수를 설정하는 것은 불편하기 때문이다.

런처는 또한 자동 업데이트(ECDSA 서명 검증), 모드 폴더 경로 설정, 게임 경로 설정 등을 담당한다. XXMI Launcher(Python 100%)가 현재 커뮤니티의 표준이므로, 기술 선택 시 이를 고려해야 한다.

## 현재 상황

### XXMI Launcher 현황

- 언어: Python 100%
- 패키징: PyInstaller → 단일 EXE
- 설치: MSI 인스톨러
- 기능: 버전 관리, ECDSA 자동 업데이트, 게임별 컴포넌트 분리
- 한계: PyInstaller 번들 크기 (~30MB), 콜드 스타트 느림 (~2~3초)

### 런처에 필요한 기능

1. `VK_ADD_LAYER_PATH` 환경변수 설정 후 게임 프로세스 실행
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

## 제안

<!-- 각자 제안을 아래에 추가 -->
