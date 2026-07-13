# XXMI / EFMI / WWMI 상세 조사 보고서

> ignis-mi 요구사항 분석용 — Step 1 조사 결과
> 참고: SpectrumQT/XXMI-Libs-Package, leotorrez/WWMI, EFMI GitHub, 모딩 커뮤니티

---

## 1. 개요

| 도구 | 대상 게임 | 저장소 |
|------|---------|--------|
| **XXMI** (기반 라이브러리) | 공통 | SpectrumQT/XXMI-Libs-Package |
| **EFMI** (Endfield Model Importer) | Arknights: Endfield | EFMI GitHub |
| **WWMI** (Wuthering Waves Model Importer) | Wuthering Waves | leotorrez/WWMI |

세 도구 모두 **3DMigoto 포크** 기반. XXMI는 공통 코어, EFMI/WWMI는 게임별 구성.

---

## 2. DX11 강제 방식 (핵심 한계)

### EFMI — Unity 게임 (Arknights: Endfield)

Endfield는 기본적으로 **Vulkan/Metal 네이티브**로 동작하는 Unity 게임.

EFMI는 Unity의 그래픽 API 선택을 강제로 DX11로 전환:
- 실행 시 `-force-d3d11` 커맨드라인 인자 삽입
- 사용자는 게임 런처에서 **"Launch with DirectX 11"** 옵션 활성화 필요
- Vulkan 백엔드 비활성화 → 퍼포먼스/품질 저하 감수

**ignis-mi의 의의:** DX11 강제 없이 Vulkan 네이티브에서 모딩 가능 → 본래 그래픽 품질 유지

### WWMI — UE 게임 (Wuthering Waves)

Wuthering Waves는 기본 DX11이나 DX12 옵션도 존재.

WWMI 동작:
- `Engine.ini`, `GameUserSettings.ini` 자동 패치로 DX11 고정
- UE의 `r.RHI=D3D11` 설정 강제 삽입
- 패치 파일 위치: `%LOCALAPPDATA%\...\Saved\Config\Windows\`

---

## 3. 삽입 방식

```
게임 실행 폴더/
└── d3d11.dll    ← 3DMigoto 기반 프록시 DLL (XXMI 커스텀 빌드)
```

XXMI 특이사항 (3DMigoto 대비):
- 스테레오스코픽 코드 완전 제거 ("2DMigoto")
- UTF-8 경로 지원 (한/중/일 모드 폴더명)
- 버퍼 리사이징 내장 (원본 VB보다 큰 모드 VB 허용)

---

## 4. 모드 파일 포맷

### 4.1 버텍스 버퍼 (VB) 표준 레이아웃

**표준 stride: 40바이트**

```
오프셋  크기  시맨틱         타입
 0      12   POSITION       float3    (x, y, z)
12      12   NORMAL         float3    (nx, ny, nz)
24      16   TANGENT        float4    (tx, ty, tz, tw)
40       8   TEXCOORD       float2    (u, v)
```

**별도 Blend VB 스트림:**
```
BLENDWEIGHTS   float4   (w0, w1, w2, w3)
BLENDINDICES   uint4    (i0, i1, i2, i3)
```

Blend 데이터는 별도 `.vb` 파일로 분리 관리 (vb0 = 메인, vb1 = blend).

### 4.2 인덱스 버퍼 (IB)

- 포맷: `DXGI_FORMAT_R16_UINT` (16비트 인덱스)
- 파일: `.ib` (바이너리)

### 4.3 텍스처 (DDS)

| 텍스처 종류 | DDS 포맷 |
|-----------|---------|
| Diffuse (색상) | BC7_UNORM_SRGB |
| Normal map | BC7_UNORM (Linear) |
| Metallic/Roughness | BC7_UNORM (Linear) |
| Emission | BC7_UNORM_SRGB |

---

## 5. 해시 체계

| 리소스 | 해시 길이 | 예시 |
|--------|---------|------|
| IB (인덱스 버퍼) | **8자리 16진수** | `3b87abc1` |
| VB (버텍스 버퍼) | **8자리 16진수** | `a4d19f02` |
| 텍스처 | **8자리 16진수** | `d27db883` |
| 셰이더 (PS/VS/CS) | **16자리 16진수** | `4d4da8a4cbe1149a` |

셰이더 해시: DXBC 바이트코드 기반 (3DMigoto 상속).
텍스처/버퍼 해시: 내용 기반 CRC.

---

## 6. INI 파일 구조

모드 폴더 예시:
```
Mods/
└── CharacterA_Skin/
    ├── mod.ini          ← 메인 설정
    ├── CharA.vb         ← 버텍스 버퍼
    ├── CharA.ib         ← 인덱스 버퍼
    ├── Diffuse.dds      ← 색상 텍스처
    └── Normal.dds       ← 노말맵
```

`mod.ini` 전형적 구조:
```ini
; WWMI/EFMI 모드 예시
[TextureOverrideCharAIB]
hash = 3b87abc1
match_first_index = 0
vb0 = ResourceCharAVB
ib = ResourceCharAIB
handling = skip
drawindexed = auto

[TextureOverrideCharADiffuse]
hash = d27db883
ps-t0 = ResourceDiffuse

[ResourceCharAVB]
type = Buffer
stride = 40
filename = CharA.vb

[ResourceCharAIB]
type = Buffer
format = DXGI_FORMAT_R16_UINT
filename = CharA.ib

[ResourceDiffuse]
filename = Diffuse.dds
```

### 여러 캐릭터/파츠 처리

`match_first_index`로 같은 IB 내 여러 오브젝트 구분:
```ini
[TextureOverrideHead]
hash = 3b87abc1
match_first_index = 0
vb0 = ResourceHeadVB

[TextureOverrideBody]
hash = 3b87abc1
match_first_index = 1260     ; 헤드 폴리곤 이후 인덱스 오프셋
vb0 = ResourceBodyVB
```

---

## 7. 실제 모드 개발 워크플로우

### 단계 1: 덤프
1. `d3dx.ini`에서 `hunting = 1`, `export_shaders = 1` 설정
2. 게임 실행
3. **F8** → Frame Analysis 덤프
   - `FrameAnalysis-YYYY-MM-DD-HHMMSS/` 폴더 생성
   - 모든 VB, IB, 텍스처, 셰이더 해시 포함

### 단계 2: 해시 추출
- `ShaderUsage.txt`에서 각 드로우콜의 IB/VB/텍스처 해시 확인
- `deduped/` 폴더에서 DDS 텍스처 시각 확인

### 단계 3: 타깃 식별 (Hunting Mode)
- **Numpad 1/2** — Pixel Shader 이전/다음
- **Numpad 4/5** — Vertex Shader 이전/다음
- **Numpad 3/6** — PS/VS 마킹 (해시 클립보드 복사)
- 마킹된 셰이더: 해당 오브젝트 화면에서 사라짐 → 소속 식별

### 단계 4: 모드 파일 작성
1. Blender에서 VB 편집 (XXMI Blender 플러그인 사용)
2. DDS 텍스처 수정
3. `mod.ini` 작성
4. **F10** → 핫 리로드 (게임 재시작 없이 적용)

### 단계 5: 배포
- `Mods/<ModName>/` 폴더 ZIP 압축
- GameBanana, Nexus 등 업로드

---

## 8. XXMI 런처 구조

- **언어:** Python 100% (PyInstaller로 패키징)
- **설치:** MSI 인스톨러
- **자동 업데이트:** ECDSA 서명 검증 후 패치 적용
- **기능:**
  - XXMI 코어 및 게임별 컴포넌트 버전 관리
  - 게임 실행 시 DLL 자동 주입 설정
  - 모드 폴더 경로 설정

```
XXMI Launcher/
├── launcher.exe         ← PyInstaller 번들
├── update_manifest.json ← 버전 및 다운로드 URL
└── signature.sig        ← ECDSA 서명
```

---

## 9. 알려진 성능 문제: CheckTextureOverride 안티패턴

XXMI/EFMI 커뮤니티 모드 작성자들이 빠지는 함정:

```ini
; 나쁜 예 — 모든 드로우콜에서 전체 슬롯 체크
[ShaderOverrideEverything]
hash = <매우 자주 호출되는 셰이더>
checktextureoverride = ps-t0
checktextureoverride = ps-t1
checktextureoverride = ps-t2
; ... ps-t15까지
```

**결과:** 프레임당 수백만 번의 해시 비교 → FPS 급락

올바른 패턴: `checktextureoverride`는 해당 텍스처를 실제로 사용하는 특정 셰이더에만 한정.

---

## 10. 버전 히스토리

### XXMI (코어 라이브러리)

| 버전 | 주요 변경 |
|------|---------|
| 초기 | 3DMigoto 포크, 스테레오 제거 |
| 중기 | UTF-8 경로 지원 |
| 최근 | 버퍼 리사이징 내장, XXMI Launcher 분리 |

### EFMI

| 시기 | 변경 |
|------|------|
| 초기 | Endfield Early Access 대응, DX11 강제 방식 확립 |
| 현재 | Endfield 업데이트마다 해시 재매칭 필요 (빈번한 업데이트 이슈) |

### WWMI

| 버전 | 변경 |
|------|------|
| 초기 | WW 1.0 대응 |
| leotorrez 포크 | Engine.ini 자동 패치 도입 |
| 현재 | WW 버전 업마다 Engine.ini 패치 경로 재확인 필요 |

---

## 11. 알려진 한계점

| 항목 | 내용 |
|------|------|
| **DX11 강제** | Vulkan 네이티브 게임 품질 저하 (EFMI: Endfield, WWMI: WW DX12 옵션 차단) |
| **해시 불안정** | 게임 패치 시 DXBC 해시 변경 → 모드 파일명 전면 교체 필요 |
| **셰이더 지식 필요** | HLSL 기반 셰이더 수정은 고급 사용자 전용 |
| **안티치트** | ACE (Arknights: Endfield), WW 안티치트 → 싱글플레이어 전용 |
| **텍스처 해시 오염** | 런타임 텍스처 업데이트/복사 시 해시 재충돌 가능 |
| **성능 함정** | CheckTextureOverride 남용 시 수백만 비교/프레임 |

---

## 12. ignis-mi 설계 시사점

| XXMI/EFMI/WWMI 패턴 | ignis-mi 대응 |
|--------------------|--------------|
| DX11 강제 전환 필요 | **불필요** — Vulkan Layer 방식으로 네이티브 동작 |
| 8자리 IB/VB/텍스처 해시 | ignis-mi도 동일 표시 형식 채택 (내부는 xxHash64, 표시는 8자리 축약) |
| 16자리 셰이더 해시 | SPIR-V xxHash64 16자리 16진수로 동일 형식 유지 |
| `ShaderFixes/<hash>-ps_replace.txt` | ignis-mi: `ShaderFixes/<hash>.spv` 또는 `.hlsl` |
| `Mods/` 폴더 + `include_recursive` | 동일 컨벤션 유지 |
| `match_first_index` | Vulkan draw call의 `firstIndex` 파라미터 매칭 |
| VB stride=40 표준 | ignis-mi도 동일 레이아웃 문서화 및 기본값 채택 |
| F8 Frame Analysis | SPIR-V 덤프 + 리소스 스냅샷 (Developer Mode) |
| F10 핫 리로드 | inotify/ReadDirectoryChangesW + 다음 프레임 적용 |
| Numpad Hunting | Vulkan draw skip (Developer Mode) |
| CheckTextureOverride 안티패턴 | ignis-mi에서 셰이더 단위 필터링 기본값으로 방지 |
| XXMI Launcher ECDSA 검증 | ignis-mi 런처 동일 패턴 참조 |
| `mod.ini` 친숙한 INI 문법 | d3dx.ini 호환 문법 최대한 유지 |
