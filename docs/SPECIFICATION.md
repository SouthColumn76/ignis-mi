# IGNIS — Project Specification

> **Display Name:** IGNIS (Integrated Game Native Injection System)
> **Repository:** `ignis-mi` / `IgnisMI`
> **Status:** Draft · Contributor Recruitment
> **Purpose:** Vulkan-native modding tool for Arknights: Endfield and Wuthering Waves
> **Last Updated:** 2026-07-13

---

## 1. Project Overview

### 1.1 Background

The modding communities for both Arknights: Endfield and Wuthering Waves currently rely on **forcing DX11 execution + 3DMigoto-based (XXMI)** workflows. This approach has the following limitations:

- Performance loss from downgrading the game to DX11 instead of its intended API
- DX12/Vulkan-exclusive features (ray tracing, mesh shaders, Frame Generation, etc.) are excluded from modding targets
- Mods may render incorrectly because the game runs differently from its native rendering path

### 1.2 Goals

**Develop a modding tool that targets Vulkan directly.** The baseline is 3DMigoto's feature set, augmented by proven capabilities from tools such as RenoDX, SpecialK, and ReShade.

### 1.3 Naming

| Field | Value |
|-------|-------|
| **Full name** | Integrated Game Native Injection System |
| **Abbreviation** | IGNIS |
| **Repository** | `ignis-mi` / `IgnisMI` |
| **Endfield plugin** | IGNIS-EF |
| **Wuthering Waves plugin** | IGNIS-WW |

> IGNIS is Latin for "fire," aligning with the identity of Vulkan (Vulcanus). The repository name inherits the MI (Model Importer) convention from the XXMI/EFMI/WWMI lineage.

### 1.4 Target Games (Phase 1) — Vulkan Path Only

| Game | Native API | IGNIS Approach | Launch Requirement |
|------|-----------|----------------|--------------------|
| Arknights: Endfield | Vulkan | Vulkan layer (IGNIS-EF) | Default launch (Vulkan native) |
| Wuthering Waves | DX11 (default) | Vulkan layer (IGNIS-WW) | **Must be forced into Vulkan mode** |

> **Scope Decision (Direction A):** Phase 1 targets the **Vulkan path only** for both games. The DX11 Proxy DLL path is excluded from scope.
>
> **Why both games simultaneously:** Endfield (Unity) and Wuthering Waves (Unreal Engine) run on different engines, so developing them together makes the boundary between shared core and game-specific logic visible in real code. This helps pinpoint abstraction layer branch points precisely, and is advantageous for feature testing and developer environment validation.
>
> Wuthering Waves users must force the game into Vulkan mode.
>
> **⚠️ Single Greatest Risk — Wuthering Waves Vulkan Forced Launch:** This assumption is the largest unverified premise in the project. If Wuthering Waves' Vulkan mode is unstable or blocked in certain builds, the entire IGNIS-WW collapses. Two fallbacks exist on failure: (1) Defer Wuthering Waves to Phase 2 and target only Endfield (Vulkan native, confirmed) in Phase 1. (2) Revive the DX11 Proxy DLL path for Wuthering Waves only (requiring Detours reintroduction and a separate backend). This is the top verification priority — Wuthering Waves Vulkan stability must be confirmed at the very start of development.

---

## 2. Technical Decisions (Finalized)

### 2.1 Languages

| Layer | Language | Rationale |
|-------|----------|-----------|
| **Core** | C++ | Performance is the top priority. Native support for graphics libraries such as Vulkan SDK and DXC |
| **Extension** | Python 3.12 | Extensibility. Community familiarity, Claude API & SPIRV tooling ecosystem |

> Python 3.14/3.13 is on hold due to pybind11 compatibility, embedded distribution stability, and experimental GIL-related changes. Upgrading will require pybind11 2.13+.

### 2.2 Core Stack (C++)

**Compiler / Build**

| Item | Choice | Version |
|------|--------|---------|
| Compiler | MSVC | Visual Studio 2022 (v143) |
| C++ Standard | C++20 | |
| Build System | CMake | 3.25+ |
| Build Backend | Ninja | Latest |
| Package Manager | vcpkg | |

**Core Libraries**

| Category | Library | Version | Purpose |
|----------|---------|---------|---------|
| Vulkan | Vulkan SDK | 1.4.x | Vulkan layer infrastructure |
| Vulkan | Vulkan-Hpp | Bundled with SDK | C++ bindings |
| Vulkan | SPIRV-Cross | Latest | SPIR-V disassembly/reflection (runtime shader replacement) |
| Vulkan | SPIRV-Tools | Latest | SPIR-V validation/optimization |
| Vulkan | DXC | Latest | HLSL → SPIR-V compilation |
| Utility | spdlog | 1.13.x | Logging |
| Utility | nlohmann/json | 3.11.x | Config parsing |
| Utility | xxHash | 0.8.x | Shader hash generation |
| Utility | miniz | Latest | Mod package compression |
| Binding | pybind11 | 2.12.x | C++ ↔ Python bindings |

> **No hooking library:** The Vulkan layer approach does not require inline hooking. With the DX11 Proxy DLL path excluded, both MinHook and Detours have been removed from the stack.

### 2.3 Extension Stack (Python 3.12)

| Category | Library | Purpose |
|----------|---------|---------|
| Shader | pyspirv | SPIR-V parsing (offline standalone execution for migration tool — separate role from C++ core) |
| Shader | glslang (Python bindings) | Auxiliary HLSL compilation |
| Asset | Pillow | Texture image processing |
| Asset | numpy | Buffer/binary data processing |
| Migration | anthropic | Claude API integration |
| Migration | configparser | ini parsing (standard library) |
| Addon | watchdog | Shader change detection (hot reload) |
| Addon | pydantic | Addon config schema validation |
| Addon | rich | Developer console output |
| UI | PySide6 | Launcher UI (LGPL v3, GPL-compatible) |

> The Python-side pyspirv is needed to run the migration tool offline without launching the game, and its role differs from SPIRV-Cross/SPIRV-Tools in the C++ core (runtime shader replacement).

### 2.4 Development Environment

| Item | Choice |
|------|--------|
| IDE | VS Code |
| C++ Formatter | ClangFormat (`.clang-format`) |
| Python Formatter | Ruff (`pyproject.toml`) |
| Automation | pre-commit (`.pre-commit-config.yaml`) |
| Editor Config | EditorConfig (`.editorconfig`, LF/UTF-8 unified) |

---

## 3. Feature Specification

### 3.1 Core Features (Common to All Games)

**Required Features (3DMigoto Baseline)**

- Shader hash-based replacement (Dump / Override)
- Texture hash-based replacement
- Vertex/index buffer dump and replacement
- Hunting Mode (real-time shader/texture discovery) — see Section 4.4
- ini-based configuration system
- Command lists (conditional execution, key bindings)

**Features Absorbed from Other Tools**

| Source | Feature |
|--------|---------|
| RenoDX | Shader slider UI, swapchain upgrade (HDR), buffer injection |
| SpecialK | Frame pacing control, texture cache system |
| ReShade | Addon API, in-game overlay UI |

### 3.2 Mod Asset Developer Convenience Features

**Development / Debugging**

- Shader hot reload — see Section 4.5
- Frame analysis dump
- Per-shader-stage visualization
- Hash collision detection and warnings
- Built-in SPIR-V disassembly viewer

**Migration Tool (XXMI Assets → Vulkan)**

> IGNIS itself is Vulkan-only, but the existing XXMI assets being migrated are DX11-based, so the conversion process takes DX11 shaders as input.

- Automatic HLSL → SPIR-V conversion (DXC integration)
- Semi-automated hash remapping (Claude API assisted)
- Automatic ini config conversion
- Conversion confidence report output

> The Claude API mapping accuracy target (70–85%) is an estimate and will be re-calibrated after measuring against 20–30 real XXMI mod samples during the prototype phase.

**Mod Packaging**

- Mod validation / dependency management / version compatibility checks

### 3.3 Game-Specific Plugin Layer

**Shared Plugin Interface (Draft Callback Signatures)**

```cpp
// On shader load: return replacement SPIR-V, or std::nullopt if no replacement
std::optional<SpirvBlob> onShaderLoad(uint64_t shader_hash,
                                      const SpirvBlob& original);

// On texture load: return replacement image data, or std::nullopt if none
std::optional<ImageData> onTextureLoad(uint64_t texture_hash,
                                       const ImageInfo& info);

// Before draw call: return true to skip this draw call (Hunting Mode)
bool onDrawCall(const DrawCallContext& ctx);

// At frame end: post-processing such as overlays and dumps
void onFrameEnd(FrameContext& ctx);
```

> These signatures are drafts; exact types will be finalized during implementation based on the actual Vulkan resource model. Contributors implement this interface to write game-specific plugins.

**IGNIS-EF (Endfield-Specific)**

- Vulkan layer approach (see Section 4.3)
- Endfield SPIR-V shader hash table
- Bone merging
- Static object replacement
- Unity engine-specific handling

**IGNIS-WW (Wuthering Waves-Specific)**

- Vulkan layer approach (requires game forced into Vulkan mode)
- Wuthering Waves SPIR-V shader hash table
- Unreal Engine-specific handling

### 3.4 Extended Features (Phase 4)

**Addon API** — Third parties add functionality via `.addon` files. HDR, Claude integration, and similar features are separated into addons to keep the core lightweight.

**HDR / Swapchain Upgrade** — Replace SDR swapchain with HDR10/scRGB. Real-time adjustment via in-game sliders. Can be distributed as a separate addon.

**Claude API-Assisted Hash Mapping** — Semi-automated DX11↔Vulkan shader hash remapping. DX11 decompile output + SPIR-V disassembly is passed to claude-sonnet-4-6, which returns a confidence score.

---

## 4. Architecture

### 4.1 Abstraction Scope (Explicit Limitations)

The fundamentally different resource models and shader pipeline concepts between Vulkan and DX make it difficult to cover rendering interception with a thin common interface. (ReShade also maintains extensive per-backend dedicated code.) Abstraction scope is explicitly constrained:

**What is abstracted into shared core:**
- Asset loading/management, ini config parsing, hash table management, mod packaging, Python binding interface

**What remains separated into game-specific plugins:**
- SPIR-V shader hash tables, engine-specific handling (Unity vs. Unreal), game-specific object identification logic

> By developing Endfield (Unity) and Wuthering Waves (Unreal) simultaneously, the points where the two engines diverge become the exact boundary between shared core and plugins.

### 4.2 Layer Structure

```
[Mod Assets]
     ↓
[Shared Core: Asset / Config / Hash / Packaging]
     ↓
[Vulkan Backend (shared)]
   ↙        ↘
[IGNIS-EF]  [IGNIS-WW]
(Unity)     (Unreal)
   ↓            ↓
 Endfield    Wuthering Waves (Vulkan forced)
```

### 4.3 Vulkan Layer Injection Approach

IGNIS operates as an **Explicit Layer**.

The explicit/implicit distinction for Vulkan layers is determined by **registration location and method**, not by the `type` field in the manifest. (`type: "GLOBAL"` means the layer operates at both instance- and device-level functions; most explicit layers, including validation layers, use this value.)

**IGNIS Registration Method:**
- The launcher adds the explicit layer path via `VK_ADD_LAYER_PATH` (or `VK_LOADER_LAYERS_ENABLE` in newer loaders) immediately before launching the game
- The environment variable is cleared after the game exits
- **Never** registered under the registry `ImplicitLayers` key
- The `disable_environment` field required for implicit layers is intentionally absent from the manifest, making explicit layer status unambiguous

This approach has a smaller anti-cheat detection surface than always-on system-wide (global/implicit) registration.

```json
{
    "file_format_version": "1.0.0",
    "layer": {
        "name": "VK_LAYER_IGNIS_core",
        "type": "GLOBAL",
        "library_path": "./VkLayer_ignis.dll",
        "api_version": "1.4",
        "implementation_version": "1",
        "description": "IGNIS Modding Tool Core Layer"
    }
}
```

> **Note:** `VK_LAYER_PATH`/`VK_ADD_LAYER_PATH` is ignored for security reasons when the game is run with elevated privileges (administrator). Handling games launched with administrator privileges is listed as an open issue.

### 4.4 Hunting Mode Implementation Strategy (Vulkan)

DX11's 3DMigoto Hunting Mode works by disabling shaders one at a time, but the same approach is difficult to apply given Vulkan's PSO structure.

**IGNIS Implementation:** Skip at the draw call level rather than replacing PSOs. If a pipeline hash is in the skip list at the point of `vkCmdDraw`, the call is skipped.

> **Limitations and Open Issues:** When the same pipeline is reused for multiple objects, the pipeline hash alone cannot isolate a specific object. In such cases, a composite identifier combining pipeline hash + draw call index (how many draw calls into the frame) + bound resources may be required. The identifier design will be finalized after analyzing actual in-game draw call patterns. (See open issues.)

> Hunting Mode has been moved from **Phase 1 → Phase 2** due to implementation complexity.

### 4.5 Shader Hot Reload Synchronization Strategy

When replacing a pipeline object in Vulkan, no command buffer using that pipeline may be in flight.

**Adopted Approach: Apply on Next Frame**

```
File change detected (watchdog)
  → Wait for current frame rendering to complete (vkQueueSubmit + fence)
  → Replace pipeline
  → Applied starting from next frame
```

The perceived delay is 1–2 frames, with safe replacement and no synchronization errors.

---

## 5. Anti-Cheat Risk Assessment and Mitigation

### 5.1 Target Game Anti-Cheat

| Game | Anti-Cheat | Version Notes |
|------|-----------|---------------|
| **Arknights: Endfield** | ACE (Anti-Cheat Expert) | **Obfuscated custom version** |
| **Wuthering Waves** | ACE (Anti-Cheat Expert) | **Modified custom version** |

ACE is a kernel-level (Ring 0) anti-cheat developed by Tencent. Both games use custom versions rather than standard ACE, which may exhibit different detection behavior. It loads when the game launches and unloads when the game exits.

### 5.2 ReShade's Anti-Cheat Strategy (Reference)

| Build | Characteristics | Anti-Cheat Status |
|-------|----------------|-------------------|
| **Standard build** | Auto-blocks depth buffer on network detection, addons disabled | EAC v4.3.0+ whitelist (historical), BattlEye allowed |
| **Addon-enabled build** | Exposes free programming API | Not recommended for online multiplayer, partially blocked by EAC |

Fluid situation: Reports of EAC 1.3.5.0 (2025-06) treating ReShade DLLs as "untrusted." BattlEye operates on a DLL name whitelist basis. No precedent for official modding tool accommodation for ACE custom versions.

### 5.3 IGNIS Mitigation Policy

**Build Mode Separation (Borrowing from ReShade's Strategy)**

```
IGNIS Standard Mode              IGNIS Developer Mode
───────────────────              ───────────────────
Shader/texture replacement only  Full feature set enabled
No direct game memory access     Includes Hunting Mode
Minimal overlay                  Frame dump available
Usable in online environments    Recommended offline/dev only
```

**Vulkan Layer: Explicit Layer Adopted** (Section 4.3)

| Approach | Detection Risk | Adopted |
|----------|---------------|---------|
| Global/implicit layer (always-on system-wide) | High | ❌ |
| Explicit layer (launcher activates only at launch) | Low | ✅ |

**Minimizing Behavioral Footprint** — No direct game memory read/write; shader replacement only intervenes at PSO creation time; no game access from a separate process.

**Long-Term Plan** — Once the project matures, approach Hypergryph (Endfield) / Kuro Games (Wuthering Waves) to explain the non-invasive operation and attempt whitelist requests.

### 5.4 Realistic Risk Assessment

| Item | Assessment |
|------|-----------|
| Custom ACE detection likelihood | Uncertain — obfuscated/modified version may behave differently from standard |
| Vulkan explicit layer detection | Low — launcher control minimizes detection surface |
| Game memory scan detection | N/A — IGNIS has no direct memory access |
| Server-side detection | Low — visual modding does not tamper with server-validated data |
| Account ban risk | Virtually no ban cases from XXMI/EFMI visual modding users to date |
| ToS violation possibility | Present — explicit warning required |

---

## 6. Build and Distribution

### 6.1 Platform Support Scope

| Platform | Support | Notes |
|----------|---------|-------|
| Windows 10 22H2+ (x64) | **Phase 1 required** | Primary platform |
| Linux | Phase 2 optional | Steam Deck / Proton |
| Android | On hold | ACE layer support uncertain |
| macOS | On hold | Games not supported |

### 6.2 Final Output (Windows)

```
output/
├── core/
│   ├── VkLayer_ignis.dll        ← Vulkan layer (main)
│   ├── VkLayer_ignis.json       ← Layer manifest
│   └── ignis_core.dll           ← Shared core
├── plugins/
│   ├── ignis_ef.dll             ← IGNIS-EF (Endfield, Vulkan)
│   └── ignis_ww.dll             ← IGNIS-WW (Wuthering Waves, Vulkan)
├── python/
│   ├── ignis.pyd
│   └── scripts/
└── launcher/
    └── ignis.exe                ← Launcher (embedded Python 3.12)
```

### 6.3 Development Sequence

```
Phase 1 (Core)          Vulkan layer infrastructure → shader/texture hash replacement → ini system
Phase 2 (Dev Tools)     Hunting Mode → hot reload → migration tool
Phase 3 (Game-Specific) IGNIS-EF / IGNIS-WW (parallel — simultaneous dev validates core/plugin boundary)
Phase 4 (Extensions)    Addon API → HDR/swapchain → Claude API hash mapping
```

---

## 7. Project Structure

```
ignis-mi/
├── CMakeLists.txt
├── LICENSE                       ← GPL v3
├── NOTICE
├── README.md
├── .editorconfig / .clang-format / .pre-commit-config.yaml / pyproject.toml
│
├── core/
│   ├── CMakeLists.txt
│   ├── include/ignis/
│   │   ├── layer.h / shader.h / texture.h / hash.h / plugin.h
│   └── src/
│       ├── layer.cpp / shader.cpp / texture.cpp / hash.cpp
│       └── python_binding.cpp
│
├── plugins/
│   ├── ignis-ef/                 ← Endfield (Unity, Vulkan)
│   └── ignis-ww/                 ← Wuthering Waves (Unreal, Vulkan)
│
├── python/
│   ├── ignis/                    ← addon.py / context.py / utils.py
│   ├── migration/                ← pipeline / shader_convert / hash_remap / claude_assist
│   └── requirements.txt
│
├── launcher/
│   ├── CMakeLists.txt
│   └── ui/main_window.py
│
├── assets/shaders/builtin/
├── mods/example_addon/
├── tools/                        ← hash_dumper.py / shader_inspector.py
├── docs/                         ← addon_api / migration_guide / plugin_dev
└── third_party/vcpkg/
```

---

## 8. Licensing

### 8.1 Project License: GPL v3

3DMigoto and EFMI (XXMI) are GPL v3, requiring compatibility when referencing or reusing their code. Prevents closed-source exploitation of derivative works. The XXMI community ecosystem is already GPL v3-based.

| Component | License |
|-----------|---------|
| Entire core / Python addon API / Launcher | GPL v3 |
| UI (PySide6) | LGPL v3 (GPL-compatible) |

### 8.2 Third-Party Licenses (included in NOTICE)

| Library | License |
|---------|---------|
| Vulkan SDK / SPIRV-Cross / SPIRV-Tools / watchdog | Apache 2.0 |
| DXC | LLVM / MIT |
| xxHash | BSD 2-Clause |
| pybind11 / numpy / glslang | BSD 3-Clause |
| spdlog / nlohmann-json / miniz / anthropic / pydantic / rich | MIT |
| Pillow | HPND |
| CPython 3.12 | PSF 2.0 |
| ReShade | BSD 3-Clause |
| RenoDX | MIT |

---

## 9. Open Issues

**Technical Validation**
- [ ] Test whether Vulkan explicit layers are actually detected by the custom ACE versions in Endfield / Wuthering Waves
- [ ] Validate stability of Wuthering Waves Vulkan forced launch
- [ ] Finalize Vulkan layer manifest spec (`type` field, introspection functions, etc.)
- [ ] Determine how to handle `VK_ADD_LAYER_PATH` being ignored when the game runs with elevated privileges
- [ ] Design Hunting Mode composite identifier (pipeline hash + draw call index + resource combination) — requires analysis of actual draw call patterns
- [ ] Investigate specific detection items in ACE obfuscated version (Endfield)

**Design Discussions**
- [ ] Should shader dump be allowed in Standard Mode (should it be restricted to Developer Mode since dumping is a development action)?
- [ ] What level of overlay UI should be exposed in Standard Mode?
- [ ] Should Standard/Developer Mode be separate builds, or a runtime flag within a single build?
- [ ] Claude API hash mapping accuracy measurement plan (20–30 samples, prototype phase)

**Administrative**
- [ ] Directly verify availability of `ignis-mi` / `IgnisMI` as a GitHub repository name
- [ ] Determine timing for whitelist request to game developers once project matures
- [ ] **Re-verify time-sensitive anti-cheat information before publication** — Version numbers and dates in Section 5.2 (e.g., "EAC 1.3.5.0 (2025-06)") are subject to change. Errors in contributor recruitment documents directly damage credibility, so confirm the latest state immediately before publication.

---

## 10. Contributing

This document is a draft for gauging interest in contributing to the project.

**Areas Open for Contribution**
- Core C++ / Vulkan layer development
- Game-specific plugins (IGNIS-EF / IGNIS-WW)
- Python tooling (migration, addon API)
- UI (PySide6 launcher)
- Documentation / mod testing

---

> ⚠️ **Terms of Service & Anti-Cheat Notice:**
> IGNIS is intended solely for local visual modding and does not provide unfair advantages to game servers or other players. However, Arknights: Endfield and Wuthering Waves are online live-service games, and both use ACE anti-cheat (custom versions). There is a possibility of Terms of Service violation, which may result in account suspension or other penalties. All consequences of using IGNIS are the sole responsibility of the user.
