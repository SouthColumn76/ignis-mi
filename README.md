# IGNIS — Integrated Game Native Injection System

Vulkan-native modding tool for Arknights: Endfield and Wuthering Waves.

See [`docs/SPECIFICATION.md`](docs/SPECIFICATION.md) for the full project specification.

## Prerequisites

- Windows 10 22H2+ (x64)
- Visual Studio 2022 (MSVC v143)
- CMake 3.25+
- Ninja
- [Vulkan SDK](https://vulkan.lunarg.com/) 1.3.x
- [vcpkg](https://github.com/microsoft/vcpkg)
- Python 3.12

## Building

```powershell
cmake -B build -G Ninja `
  -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" `
  -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Project structure

```
core/          C++ core — Vulkan layer, shader/texture hash, Python binding
plugins/
  ignis-ef/    Arknights: Endfield (Unity, Vulkan native)
  ignis-ww/    Wuthering Waves (Unreal, Vulkan forced)
python/        Python tooling — addon API, migration tools
launcher/      PySide6 launcher (ignis.exe)
tools/         Standalone CLI tools (hash_dumper, shader_inspector)
docs/          Documentation
```

## License

GPL v3 — see [LICENSE](LICENSE).
