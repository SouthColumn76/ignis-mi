# 도구 기능 비교 매트릭스

> ignis-mi 요구사항 분석 — Step 2
> 참고: research_3dmigoto.md, research_renodx.md, research_reshade.md, research_specialk.md, research_xxmi_efmi_wwmi.md

---

## 범례

| 기호 | 의미 |
|------|------|
| ✅ | 완전 지원 |
| ⚠️ | 부분 지원 / 제한 있음 |
| ❌ | 미지원 |
| 🎯 | ignis-mi 채택 예정 |
| — | 해당 없음 |

---

## 1. 삽입 방식

| 항목 | 3DMigoto/XXMI | RenoDX | ReShade | SpecialK | ignis-mi |
|------|:---:|:---:|:---:|:---:|:---:|
| DX11 DLL 프록시 | ✅ | — | ✅ DX | ✅ | ❌ |
| Vulkan Implicit Layer (레지스트리) | ❌ | ❌ | ✅ | ❌ | ❌ |
| **Vulkan Explicit Layer** (`VK_ADD_LAYER_PATH`) | ❌ | ❌ | ❌ | ❌ | **🎯** |
| ReShade Addon 의존 | — | ✅ | — | — | ❌ |
| DX11 강제 전환 (게임 손상) | ✅ (필수) | — | — | — | **❌ 불필요** |
| 시스템 전역 설치 불필요 | ❌ | ❌ | ❌ Vulkan | ⚠️ | **🎯** |

---

## 2. 그래픽 API 지원

| API | 3DMigoto/XXMI | RenoDX | ReShade | SpecialK | ignis-mi |
|-----|:---:|:---:|:---:|:---:|:---:|
| DX9 | ❌ | ❌ | ✅ | ✅ | ❌ |
| DX11 | ✅ | ✅ | ✅ | ✅ | ❌ |
| DX12 | ⚠️ 실험적 | ✅ | ✅ | ⚠️ | ❌ |
| **Vulkan (AMD 포함)** | ❌ | ❌ | ⚠️ Implicit | ❌ AMD | **✅ 🎯** |
| OpenGL | ❌ | ❌ | ✅ | ✅ NVIDIA | ❌ |

---

## 3. 셰이더 모딩

| 기능 | 3DMigoto/XXMI | RenoDX | ReShade | SpecialK | ignis-mi |
|------|:---:|:---:|:---:|:---:|:---:|
| 셰이더 해시 기반 식별 | ✅ DXBC CRC32 | ✅ DXBC CRC32 | — | — | **🎯 SPIR-V xxHash64** |
| 셰이더 교체 (런타임) | ✅ | ✅ | ✅ (FX) | — | **🎯** |
| 셰이더 덤프 | ✅ F8 | ✅ devkit | ⚠️ | — | **🎯 F8 (Dev)** |
| 셰이더 핫 리로드 | ✅ F10 | — | ✅ | — | **🎯 F10** |
| HLSL 셰이더 작성 | ✅ | ✅ | ✅ RFXSL | — | **🎯 DXC→SPIR-V** |
| 셰이더 수정 후 즉시 적용 | ✅ F10 | — | ✅ | — | **🎯** |
| 게임 패치 후 해시 재매칭 필요 | ✅ (빈번) | ✅ (빈번) | — | — | ⚠️ (덜 빈번) |

---

## 4. 텍스처 모딩

| 기능 | 3DMigoto/XXMI | RenoDX | ReShade | SpecialK | ignis-mi |
|------|:---:|:---:|:---:|:---:|:---:|
| 텍스처 해시 식별 | ✅ CRC32 8자리 | — | — | ✅ CRC32C 8자리 | **🎯 xxHash64 8자리** |
| 텍스처 덤프 | ✅ F8 | — | ⚠️ | ✅ DumpOnFirstLoad | **🎯 F8 (Dev)** |
| 텍스처 교체 (DDS) | ✅ | — | — | ✅ inject/ 폴더 | **🎯** |
| BC7 지원 | ✅ | — | — | ✅ | **🎯** |
| 핫 리로드 | ✅ F10 | — | — | — | **🎯 F10** |
| dump/ → inject/ 디렉터리 컨벤션 | ⚠️ 유사 | — | — | ✅ | **🎯 동일 채택** |

---

## 5. 버텍스/인덱스 버퍼 모딩

| 기능 | 3DMigoto/XXMI | RenoDX | ReShade | SpecialK | ignis-mi |
|------|:---:|:---:|:---:|:---:|:---:|
| VB 교체 | ✅ | — | — | — | **🎯** |
| IB 교체 | ✅ | — | — | — | **🎯** |
| `stride` 지정 | ✅ | — | — | — | **🎯** |
| `match_first_index` 오브젝트 분리 | ✅ | — | — | — | **🎯** |
| 표준 40바이트 VB 레이아웃 지원 | ✅ | — | — | — | **🎯 기본값** |
| Blend VB 분리 스트림 | ✅ | — | — | — | **🎯** |
| 버퍼 리사이징 (원본 크기 초과) | ✅ XXMI | — | — | — | **🎯** |

---

## 6. Hunting / 개발자 모드

| 기능 | 3DMigoto/XXMI | RenoDX | ReShade | SpecialK | ignis-mi |
|------|:---:|:---:|:---:|:---:|:---:|
| 셰이더 순회 (Numpad) | ✅ | — | — | — | **🎯 Dev** |
| 오브젝트 식별 (마킹 시 사라짐) | ✅ | — | — | — | **🎯 Dev** |
| 해시 오버레이 표시 | ✅ | — | — | ⚠️ | **🎯 Dev** |
| Frame Analysis (F8) | ✅ | ⚠️ devkit | — | — | **🎯 Dev** |
| 텍스처 뷰어 (인게임) | — | — | — | ✅ Live | **🎯 Dev** |
| 드로우콜 skip | ✅ `handling=skip` | — | ✅ bool event | — | **🎯 Dev** |

---

## 7. INI 설정 시스템

| 기능 | 3DMigoto/XXMI | RenoDX | ReShade | SpecialK | ignis-mi |
|------|:---:|:---:|:---:|:---:|:---:|
| INI 파일 기반 설정 | ✅ d3dx.ini | — | ✅ .ini 프리셋 | ✅ SpecialK.ini | **🎯 ignis.ini** |
| `[ShaderOverride*]` 섹션 | ✅ | — | — | — | **🎯 동일 문법** |
| `[TextureOverride*]` 섹션 | ✅ | — | — | — | **🎯 동일 문법** |
| `[Resource*]` 섹션 | ✅ | — | — | — | **🎯 동일 문법** |
| `include_recursive = Mods` | ✅ | — | — | — | **🎯 동일 컨벤션** |
| `DISABLED_` 폴더 비활성화 | ✅ | — | — | — | **🎯 동일 컨벤션** |
| `persist $var` (재시작 후 유지) | ✅ d3dx_user.ini | — | ✅ .ini | ✅ | **🎯 ignis_user.ini** |
| CommandList (if/else 로직) | ✅ | — | — | — | 🎯 Phase 2 |
| IniParams → 셰이더 상수 전달 | ✅ x180.xyzw | — | — | — | **🎯 push constant** |

---

## 8. 인게임 오버레이 / UI

| 기능 | 3DMigoto/XXMI | RenoDX | ReShade | SpecialK | ignis-mi |
|------|:---:|:---:|:---:|:---:|:---:|
| ImGui 오버레이 | ✅ | ✅ (ReShade 경유) | ✅ | ✅ | **🎯** |
| 오버레이 단축키 | Numpad 0 | HOME (ReShade) | HOME | Ctrl+Shift+Bksp | **🎯 설정 가능** |
| 슬라이더/체크박스 설정 | ✅ | ✅ | ✅ | ✅ | **🎯** |
| 실시간 파라미터 조정 | ✅ | ✅ | ✅ | ✅ | **🎯** |
| FPS / 프레임 타임 표시 | ✅ | ⚠️ | ✅ | ✅ | **🎯** |

---

## 9. 프레임 페이싱

| 기능 | 3DMigoto/XXMI | RenoDX | ReShade | SpecialK | ignis-mi |
|------|:---:|:---:|:---:|:---:|:---:|
| 프레임 리미터 | ❌ | ❌ | ❌ | ✅ 2단계 | **🎯 Phase 2** |
| Present 전/후 분리 대기 | — | — | — | ✅ Delay Bias | **🎯 Vulkan fence** |
| Latent Sync | — | — | — | ✅ | 🎯 Phase 3 |
| VRR 지원 | — | — | — | ✅ | 🎯 Phase 3 |

---

## 10. HDR / 색상

| 기능 | 3DMigoto/XXMI | RenoDX | ReShade | SpecialK | ignis-mi |
|------|:---:|:---:|:---:|:---:|:---:|
| SDR → HDR 변환 | ❌ | ✅ 핵심기능 | ✅ | ✅ | 🎯 Phase 2 |
| 스왑체인 포맷 업그레이드 | ❌ | ✅ R16G16B16A16 | ✅ | ✅ | 🎯 Phase 2 |
| 톤매핑 커스텀 | ❌ | ✅ RenoDRT | ✅ FX | ✅ | 🎯 Phase 2 |
| 색 보정 / LUT | ❌ | ✅ | ✅ | ✅ | 🎯 Phase 3 |

---

## 11. 런처 / 배포

| 기능 | 3DMigoto/XXMI | RenoDX | ReShade | SpecialK | ignis-mi |
|------|:---:|:---:|:---:|:---:|:---:|
| 전용 런처 | ✅ XXMI Python | — | ✅ 인스톨러 | ✅ SKIF | **🎯** |
| 자동 업데이트 | ✅ ECDSA | — | ✅ | ✅ | **🎯 ECDSA** |
| MSI/인스톨러 | ✅ XXMI | — | ✅ | — | 🎯 Phase 2 |
| 모드 관리 UI | ❌ | — | — | — | 🎯 Phase 3 |

---

## 12. 안티치트 / 보안

| 항목 | 3DMigoto/XXMI | RenoDX | ReShade | SpecialK | ignis-mi |
|------|:---:|:---:|:---:|:---:|:---:|
| EAC 우회 | ❌ 차단됨 | ❌ | ⚠️ 일반 빌드만 | ⚠️ 화이트리스트 | ⚠️ |
| 레이어 탐지 가능성 | — | — | ✅ 레지스트리 노출 | — | ⚠️ (Explicit은 낮음) |
| 빌드 분리 (안전/개발자) | ❌ | — | ✅ WITH_ADDON_API | — | **🎯 IGNIS_MODE** |
| 서명된 바이너리 | ⚠️ XXMI만 | — | ✅ | — | **🎯** |

---

## 13. 주요 차별점 요약

### ignis-mi가 기존 도구 대비 갖는 장점

| 기존 문제 | ignis-mi 해결 방안 |
|---------|-----------------|
| DX11 강제 전환으로 네이티브 품질 저하 | Vulkan Explicit Layer — API 전환 없음 |
| DXBC 해시 빈번한 깨짐 (패치마다) | SPIR-V 해시 — 바이트코드 안정성 더 높음 |
| Vulkan AMD 지원 공백 (SpecialK NVIDIA 전용) | 모든 Vulkan ICD 지원 (AMD/NVIDIA/Intel) |
| CheckTextureOverride 성능 안티패턴 | 셰이더 단위 필터링 기본값 강제 |
| 여러 툴 병렬 사용 시 DLL 충돌 | 단일 Vulkan Layer로 전부 처리 |
| 복수 도구 설치/설정 복잡성 | 단일 도구로 셰이더+텍스처+VB+프레임+HDR |

### 기존 도구에서 ignis-mi로 전환 시 유지되는 것

- `Mods/` 폴더 구조
- `[ShaderOverride*]`, `[TextureOverride*]`, `[Resource*]` INI 문법
- `include_recursive`, `DISABLED_` 폴더 컨벤션
- F8 (덤프), F10 (리로드) 단축키
- Numpad Hunting Mode 조작 방식
- 8자리/16자리 해시 표시 형식
- DDS 텍스처 포맷 (BC7)
- VB stride=40 기본 레이아웃
- `persist $var` / `ignis_user.ini` 패턴
