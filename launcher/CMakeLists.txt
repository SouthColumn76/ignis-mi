# The launcher is a thin C++ executable that embeds Python 3.12
# and launches the PySide6 UI (launcher/ui/main_window.py).
find_package(Python 3.12 EXACT COMPONENTS Interpreter Development REQUIRED)

add_executable(ignis_launcher
    main.cpp
)

target_link_libraries(ignis_launcher
    PRIVATE ignis_core
            Python::Python
)

set_target_properties(ignis_launcher PROPERTIES OUTPUT_NAME "ignis")
