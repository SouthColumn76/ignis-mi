find_package(Vulkan REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(xxHash CONFIG REQUIRED)
find_package(spirv_cross_core CONFIG REQUIRED)
find_package(spirv_cross_glsl CONFIG REQUIRED)
set(PYBIND11_FINDPYTHON ON)
find_package(pybind11 CONFIG REQUIRED)

# --- ignis_core shared library ---
add_library(ignis_core SHARED
    src/shader.cpp
    src/texture.cpp
    src/hash.cpp
    src/python_binding.cpp
)

target_include_directories(ignis_core
    PUBLIC  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
            $<INSTALL_INTERFACE:include>
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(ignis_core
    PUBLIC  Vulkan::Vulkan
    PRIVATE spdlog::spdlog
            nlohmann_json::nlohmann_json
            xxHash::xxhash
            spirv-cross-core
            spirv-cross-glsl
            pybind11::headers
            Python::Module
)

if(IGNIS_DEVELOPER_MODE)
    target_compile_definitions(ignis_core PRIVATE IGNIS_DEVELOPER_MODE)
endif()

# --- VkLayer_ignis Vulkan explicit layer DLL ---
add_library(VkLayer_ignis SHARED
    src/layer.cpp
)

target_include_directories(VkLayer_ignis
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(VkLayer_ignis
    PRIVATE ignis_core
            Vulkan::Vulkan
            spdlog::spdlog
)

set_target_properties(VkLayer_ignis PROPERTIES
    OUTPUT_NAME "VkLayer_ignis"
    PREFIX ""
)
