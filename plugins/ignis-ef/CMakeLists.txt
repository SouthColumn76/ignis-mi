find_package(spdlog CONFIG REQUIRED)

add_library(ignis_ef SHARED
    src/plugin_ef.cpp
)

target_include_directories(ignis_ef
    PUBLIC  include
    PRIVATE ${CMAKE_SOURCE_DIR}/core/include
)

target_link_libraries(ignis_ef
    PRIVATE ignis_core
            Vulkan::Vulkan
            spdlog::spdlog
)

set_target_properties(ignis_ef PROPERTIES OUTPUT_NAME "ignis_ef" PREFIX "")
