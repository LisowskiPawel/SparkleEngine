include(CMake/Contracts.cmake)
include(CMake/BackendOptions.cmake)
add_subdirectory("${SPARKLE_REPOSITORY_ROOT}/ThirdParty/RHI" "${SPARKLE_DEPENDENCY_BUILD_ROOT}/rhi")

function(sparkle_add_rhi_implementation target kind pch)
    add_library(${target} ${kind} ${ARGN})
    sparkle_configure_native_target(${target})
    target_include_directories(${target} PUBLIC Public PRIVATE Private .. ../Core/Public/Diagnostics ../Core/Public/Time)
    target_precompile_headers(${target} PRIVATE "${pch}")
    target_compile_definitions(${target} PRIVATE SPARKLE_RHI_EXPORTS
            SPARKLE_WITH_GPU_CRASH_DEBUGGING=$<BOOL:${SPARKLE_WITH_GPU_CRASH_DEBUGGING}>
            SPARKLE_WITH_EXTERNAL_CAPTURE=${SPARKLE_EXTERNAL_CAPTURE_PROFILE}
            SPARKLE_RHI_DEFAULT_BACKEND_${SPARKLE_RHI_DEFAULT_BACKEND_UPPER}=1
            ENGINE_GPU_VALIDATION=$<NOT:$<CONFIG:ShippingEditor,ShippingGame>>)
    if(SPARKLE_WITH_GPU_CRASH_DEBUGGING)
        target_include_directories(${target} PRIVATE "${SPARKLE_AFTERMATH_SDK_ROOT}/include")
        target_compile_definitions(${target} PRIVATE "SPARKLE_AFTERMATH_RUNTIME_SHA256=\"${SPARKLE_AFTERMATH_RUNTIME_SHA256}\"")
    endif()
endfunction()

sparkle_collect_module_sources(sources)
if (NOT SPARKLE_WITH_GPU_CRASH_DEBUGGING)
    list(FILTER sources EXCLUDE REGEX "/Diagnostics/GpuCrash/")
endif ()
foreach (domain IN ITEMS D3D12 Vulkan Diagnostics)
    set(${domain}_sources ${sources})
    list(FILTER ${domain}_sources INCLUDE REGEX "/Private/${domain}/")
    list(REMOVE_ITEM sources ${${domain}_sources})
endforeach ()
set(capture_sources ${Diagnostics_sources})
list(FILTER capture_sources INCLUDE REGEX "/Diagnostics/ExternalCapture/.*[.]cpp$")
list(REMOVE_ITEM Diagnostics_sources ${capture_sources})

sparkle_add_rhi_implementation(SparkleRHICommon OBJECT Private/PCH.h ${sources})
target_link_libraries(SparkleRHICommon PUBLIC SparkleCore PRIVATE SparklePlatform imgui)
sparkle_add_rhi_implementation(SparkleRHIDiagnostics STATIC Private/PCH.h ${Diagnostics_sources})
target_link_libraries(SparkleRHIDiagnostics PRIVATE SparkleCore SparkleAssets)

include(CMake/D3D12.cmake)
include(CMake/Vulkan.cmake)
include(CMake/ExternalCapture.cmake)
include(CMake/PixDeployment.cmake)

if(SPARKLE_WITH_GPU_CRASH_DEBUGGING)
    foreach (target IN ITEMS SparkleRHIDiagnostics SparkleRHI_D3D12 SparkleRHI_Vulkan)
        target_link_libraries(${target} PRIVATE nlohmann_json::nlohmann_json)
    endforeach()
endif()

file(GLOB_RECURSE public_headers CONFIGURE_DEPENDS Public/*.h)
sparkle_add_engine_module(SparkleRHI SPARKLE_RHI_EXPORTS ${public_headers} $<TARGET_OBJECTS:SparkleRHICommon>)
target_include_directories(SparkleRHI PUBLIC Public)
target_compile_definitions(SparkleRHI PUBLIC SPARKLE_WITH_GPU_CRASH_DEBUGGING=$<BOOL:${SPARKLE_WITH_GPU_CRASH_DEBUGGING}>)
target_link_libraries(SparkleRHI PUBLIC SparkleRHIContracts PRIVATE SparklePlatform imgui SparkleRHI_D3D12 SparkleRHI_Vulkan)
