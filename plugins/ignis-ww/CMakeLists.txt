find_package(spdlog CONFIG REQUIRED)

add_library(ignis_ww SHARED
    src/plugin_ww.cpp
)

target_include_directories(ignis_ww
    PUBLIC  include
    PRIVATE ${CMAKE_SOURCE_DIR}/core/include
)

target_link_libraries(ignis_ww
    PRIVATE ignis_core
            Vulkan::Vulkan
            spdlog::spdlog
)

set_target_properties(ignis_ww PROPERTIES OUTPUT_NAME "ignis_ww" PREFIX "")
