sparkle_prepare_dependency(git imgui https://github.com/ocornut/imgui.git
        6d910d5487d11ca567b61c7824b0c78c569d62f0)
set(imgui_sources imgui.cpp imgui_draw.cpp imgui_tables.cpp imgui_widgets.cpp misc/cpp/imgui_stdlib.cpp)
list(TRANSFORM imgui_sources PREPEND "${imgui_SOURCE_DIR}/")
sparkle_add_vendor_library(imgui "${imgui_SOURCE_DIR}" ${imgui_sources}
        "${CMAKE_CURRENT_LIST_DIR}/Bindings/SparkleImGuiContext.cpp")
set_property(TARGET imgui PROPERTY SPARKLE_IMGUI_SOURCE_DIR "${imgui_SOURCE_DIR}")
target_include_directories(imgui PUBLIC "${CMAKE_CURRENT_LIST_DIR}/Bindings")
target_include_directories(imgui SYSTEM PUBLIC "${imgui_SOURCE_DIR}/backends")
target_compile_definitions(imgui PUBLIC IMGUI_USER_CONFIG="SparkleImGuiConfig.h")

add_library(imgui_sdl3 STATIC "${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp")
target_link_libraries(imgui_sdl3 PUBLIC imgui SDL3::SDL3-shared)
