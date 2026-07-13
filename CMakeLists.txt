cmake_minimum_required(VERSION 3.25)
project(ignis-mi VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# vcpkg toolchain (set via -DCMAKE_TOOLCHAIN_FILE or preset)
if(DEFINED ENV{VCPKG_ROOT} AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE STRING "")
endif()

option(IGNIS_BUILD_LAUNCHER  "Build the PySide6 launcher wrapper"  ON)
option(IGNIS_BUILD_PLUGIN_EF "Build IGNIS-EF (Endfield) plugin"    ON)
option(IGNIS_BUILD_PLUGIN_WW "Build IGNIS-WW (Wuthering Waves) plugin" ON)
option(IGNIS_DEVELOPER_MODE  "Enable developer-only features"       OFF)

find_package(Vulkan REQUIRED)

add_subdirectory(core)

if(IGNIS_BUILD_PLUGIN_EF)
    add_subdirectory(plugins/ignis-ef)
endif()

if(IGNIS_BUILD_PLUGIN_WW)
    add_subdirectory(plugins/ignis-ww)
endif()

if(IGNIS_BUILD_LAUNCHER)
    add_subdirectory(launcher)
endif()
