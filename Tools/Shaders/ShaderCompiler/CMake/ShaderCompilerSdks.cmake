# Locates the external shader compiler SDKs the cook tool depends on and exposes them as link targets.

set(DXC_SDK_ROOT "$ENV{VULKAN_SDK}" CACHE PATH "DXC SDK root")
set(SPIRV_TOOLS_SDK_ROOT "$ENV{VULKAN_SDK}" CACHE PATH "SPIRV-Tools SDK root")
if(SPARKLE_WITH_GPU_CRASH_DEBUGGING)
    sparkle_verify_gpu_crash_inputs("${DXC_SDK_ROOT}" Dxc)
    sparkle_verify_gpu_crash_inputs("${SPIRV_TOOLS_SDK_ROOT}" SpirvTools)
endif()

function(sparkle_import_shader_sdk target root library header_directory header)
    sparkle_require_dependency_files("${root}" "Include/${header_directory}/${header}" "Lib/${library}.lib" "Bin/${library}.dll")
    add_library(${target} SHARED IMPORTED GLOBAL)
    set_target_properties(${target} PROPERTIES IMPORTED_IMPLIB "${root}/Lib/${library}.lib"
            IMPORTED_LOCATION "${root}/Bin/${library}.dll" INTERFACE_INCLUDE_DIRECTORIES "${root}/Include/${header_directory}")
endfunction()
sparkle_import_shader_sdk(Dxc::Dxc "${DXC_SDK_ROOT}" dxcompiler dxc dxcapi.h)
sparkle_import_shader_sdk(SPIRVTools::SPIRVTools "${SPIRV_TOOLS_SDK_ROOT}" SPIRV-Tools-shared . spirv-tools/libspirv.hpp)
target_compile_definitions(SPIRVTools::SPIRVTools INTERFACE SPIRV_TOOLS_SHAREDLIB)
