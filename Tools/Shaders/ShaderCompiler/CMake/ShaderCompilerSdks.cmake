# Locates the external shader compiler SDKs the cook tool depends on and exposes them as link targets.

set(DXC_SDK_ROOT "$ENV{VULKAN_SDK}" CACHE PATH "DXC SDK root")
set(SPIRV_TOOLS_SDK_ROOT "$ENV{VULKAN_SDK}" CACHE PATH "SPIRV-Tools SDK root")
if(SPARKLE_WITH_GPU_CRASH_DEBUGGING)
    # A crash report names the compiler that built its shaders, so that variant accepts only these exact SDK files.
    sparkle_verify_pinned_sdk(Dxc "${DXC_SDK_ROOT}" "Include/dxc"
            "Bin/dxcompiler.dll=6e990d20e53390cde413ce9a8016a8f43582e325a04cf72ecc706b4bea504f0c"
            "Bin/dxc.exe=2f94ff0e55750801ee09a573be2c0fa90e632d12ec11c004fa0dbb5a8a9341d2"
            "Include/dxc/WinAdapter.h=1f56a3848e65937eaf7eeddc02fb5418d28513bd518014e2c9b58eb59764491a"
            "Include/dxc/dxcapi.h=ff3ca20c5ff948d7b1050c4b96d1ee42a9ecc054724dc4dafbef50cc04fd1cde"
            "Lib/dxcompiler.lib=dd837c4f45a401652e66df30fb944999b4e150c046ca41701e06429f7e2f7083"
            "Licenses/LICENSE.txt=03b9dd9957f288bc26ef39d188672d5a761f2f35c972d959b65c0f32cd4d576f")
    sparkle_verify_pinned_sdk(SpirvTools "${SPIRV_TOOLS_SDK_ROOT}" "Include/spirv-tools"
            "Bin/SPIRV-Tools-shared.dll=06c7cae210d28d1de2a6eb0f9357b4337429dd8f7f49b32f60194b51983241db"
            "Include/spirv-tools/libspirv.h=f4b0a2300806acf1efc9cfb79708b892891352f4d719de1f76848cc89b95acac"
            "Include/spirv-tools/libspirv.hpp=6b6bcb9f5ab28642c51013433e75e5f9a4138577fcbce1e6204bcda47bbd1710"
            "Include/spirv-tools/linker.hpp=cd3fc7d085f29437b4dc304a8d2496784e20703d7c9ca057a26f8226f038d8b0"
            "Include/spirv-tools/optimizer.hpp=85f5247437234e42c2fee6ddda387f097cd1de454f0ddb3a6d827bb8d53b95db"
            "Lib/SPIRV-Tools-shared.lib=494143ec027327298aab27ede26368cd165efcdc075386bfe6f4d5b19f5b4abc"
            "Licenses/LICENSE.txt=03b9dd9957f288bc26ef39d188672d5a761f2f35c972d959b65c0f32cd4d576f")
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
