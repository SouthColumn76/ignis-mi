# Development Environment Setup

This document covers the steps, decisions, and issues encountered when setting up the ignis-mi build environment on Windows for the first time.

---

## Prerequisites

| Tool | Version | Notes |
|---|---|---|
| Visual Studio Build Tools | 2026 (18.x) | MSVC toolchain only; full VS IDE not required |
| Vulkan SDK | 1.4.350.0+ | Must set `VULKAN_SDK` environment variable |
| CMake | Bundled via vcpkg | vcpkg downloads CMake 4.3.3 automatically during first configure |
| Python | 3.12 | For the `python/` tooling scripts only; vcpkg builds its own Python 3.12 for the C++ embed |
| Git | Any recent | Required for vcpkg submodule |

---

## First-Time Setup

### 1. Clone and initialize submodules

```bash
git clone <repo-url>
cd ignis-mi
git submodule update --init --recursive
```

This initializes `third_party/vcpkg`.

### 2. Set up the Python virtual environment

The project uses a local venv under `python/.venv`. Never install packages into the global Python environment.

```powershell
python -m venv python\.venv
python\.venv\Scripts\Activate.ps1
pip install -r python\requirements.txt
```

### 3. Run CMake configure

```powershell
cmake --preset windows-debug
```

On the **first run**, vcpkg will bootstrap itself and build all dependencies from source. This takes **15–30 minutes** depending on your machine. Subsequent runs use the binary cache (`%LOCALAPPDATA%\vcpkg\archives`) and complete in seconds.

### 4. Build

```powershell
cmake --build --preset windows-debug
```

---

## Build Outputs

Five binaries are produced under `build/windows-debug/`:

| Binary | Type | Role |
|---|---|---|
| `ignis.exe` | Executable | User-facing entry point; embeds Python 3.12 and launches the PySide6 UI |
| `ignis_core.dll` | Shared library | Core engine: Vulkan, SPIR-V, shader/texture/hash, Python bindings |
| `VkLayer_ignis.dll` | Shared library | Vulkan explicit layer; intercepted by the Vulkan loader |
| `ignis_ef.dll` | Shared library | Game plugin: Arknights Endfield (Unity/SPIR-V) |
| `ignis_ww.dll` | Shared library | Game plugin: Wuthering Waves (Unreal/SPIR-V) |

---

## CMake Presets

`CMakePresets.json` defines two presets that inherit from a hidden `base`:

| Preset | Build type | Extra |
|---|---|---|
| `windows-debug` | Debug | `IGNIS_DEVELOPER_MODE=ON` |
| `windows-release` | Release | — |

Machine-specific paths (compiler, Ninja, etc.) go in `CMakeUserPresets.json`, which is gitignored. Do not commit that file.

---

## Dependency Notes

All C++ dependencies are managed by vcpkg (`vcpkg.json`). The full install graph on first run is 29 packages. Key chains:

- `pybind11` → `python3` → `openssl`, `sqlite3`, `libffi`, `bzip2`, `liblzma`, `expat`, `zlib`
- `spdlog` → `fmt`
- `spirv-tools` → `spirv-headers`
- `vulkan` → `vulkan-loader`, `vulkan-headers`

**Why python3 is built by vcpkg:** `pybind11` requires Python headers and link libraries at build time. vcpkg builds its own Python 3.12 to keep the build reproducible regardless of what Python is installed on the host.

**Reducing build time on re-configure:** vcpkg caches all built packages in `%LOCALAPPDATA%\vcpkg\archives`. After the first configure, vcpkg install completes in under a second.

---

## Known Issues and Resolutions

### `spdlog::spdlog` target not found in plugins

**Symptom:**
```
CMake Error at plugins/ignis-ef/CMakeLists.txt (target_link_libraries):
  Target "ignis_ef" links to: spdlog::spdlog but the target was not found.
```

**Cause:** Each `CMakeLists.txt` must call `find_package` for every package it uses directly, even if a sibling directory already called it. CMake's Visual Studio generator validates each subproject's dependency graph independently during the Generate step.

**Fix:** Added `find_package(spdlog CONFIG REQUIRED)` to both `plugins/ignis-ef/CMakeLists.txt` and `plugins/ignis-ww/CMakeLists.txt`.

---

### pybind11 CMP0148 deprecation warning

**Symptom:**
```
CMake Warning (dev): Policy CMP0148 is not set: The FindPythonInterp and
FindPythonLibs modules are removed.
```

**Cause:** CMake 3.27 removed the legacy `FindPythonInterp`/`FindPythonLibs` modules (policy CMP0148). Without an explicit declaration, pybind11 falls back to its "classic" mode which uses those removed modules.

**Fix:** Added `set(PYBIND11_FINDPYTHON ON)` before `find_package(pybind11 ...)` in `core/CMakeLists.txt`. This tells pybind11 to use the modern `FindPython` module.

**Version note:** pybind11 3.0.2 includes a more complete fix for this, but as of this writing vcpkg's latest port is 3.0.1. The `PYBIND11_FINDPYTHON ON` workaround is fully effective in the meantime.

---

### `VkLayer_ignis` duplicate symbol link error (potential)

**Cause:** `layer.cpp` was listed as a source in both `ignis_core` and `VkLayer_ignis`. The C-linkage exports `vkGetInstanceProcAddr` / `vkGetDeviceProcAddr` would have been compiled twice, causing duplicate symbol errors at link time.

**Fix:** Removed `layer.cpp` from `ignis_core`'s source list. It now lives exclusively in `VkLayer_ignis`, which is the correct owner — the Vulkan loader discovers and loads `VkLayer_ignis.dll` directly, so the entry points must be exported from that DLL.

---

### `launcher/main.cpp` non-standard entry point and unhandled exceptions

**Cause 1:** `int main(int argc, wchar_t* argv[])` — `wchar_t*` as the second argument is not standard C++. On Windows, the correct way to receive Unicode command-line arguments is `wmain`.

**Cause 2:** Throwing an unhandled exception from `main()` calls `std::terminate()`, which silently kills the process with no user-visible error — especially problematic for a GUI app with no console window.

**Fix:** Changed entry point to `wmain` and replaced the `throw` with `PySys_WriteStderr()` followed by a clean `return 1`.

---

### `ignis_core` fails to link `python312.lib` (LNK1104)

**Symptom:**
```
LINK : fatal error LNK1104: cannot open file 'python312.lib'
```

**Cause:** `ignis_core` defines a `PYBIND11_MODULE` — it is a Python extension module loaded by the embedded Python interpreter in `ignis.exe`. Extension modules on Windows must **not** link `python312.lib` directly; the Python runtime is already loaded and provides all Python symbols at the point the module is imported. Linking `python312.lib` in a debug build fails because MSBuild searches `debug/lib/` for library files, and only `python312_d.lib` exists there — not `python312.lib`.

The original CMakeLists.txt used `pybind11::pybind11` which, under the new FindPython mode, pulls in a direct Python link — incorrect for an extension module.

**Fix:** Replaced `pybind11::pybind11` with `pybind11::headers` + `Python::Module` in `core/CMakeLists.txt`:

```cmake
# Before
pybind11::pybind11

# After
pybind11::headers   # pybind11 headers only, no Python link
Python::Module      # Python headers + extension-module compile flags, no Python lib link
```

`Python::Module` is the CMake FindPython target specifically for code that will be loaded as a Python extension. It provides include paths and the correct compile definitions (`Py_LIMITED_API` etc.) without adding `python312.lib` to the link step. The actual Python link lives only in `ignis_launcher` via `Python::Python`.

---

## Python Environment Policy

- All Python tooling runs inside `python/.venv`.
- Never install packages globally.
- The `pyspirv` package was removed from `python/requirements.txt` — it does not exist on PyPI and is not used in the codebase (SPIR-V handling in `utils.py` uses only the stdlib `struct` module).
