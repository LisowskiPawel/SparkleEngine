get_target_property(imgui_source imgui SPARKLE_IMGUI_SOURCE_DIR)
add_library(imgui_d3d12 STATIC "${imgui_source}/backends/imgui_impl_dx12.cpp")
target_link_libraries(imgui_d3d12 PUBLIC imgui d3d12 dxgi d3dcompiler)

add_library(imgui_vulkan STATIC "${imgui_source}/backends/imgui_impl_vulkan.cpp")
target_link_libraries(imgui_vulkan PUBLIC imgui Vulkan::Vulkan)
