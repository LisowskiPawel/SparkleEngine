# The optional diagnostic features a workspace can be built with.
option(SPARKLE_WITH_GPU_CRASH_DEBUGGING "Build the opt-in NVIDIA GPU crash debugging variant" OFF)
option(SPARKLE_RHI_WITH_EXTERNAL_CAPTURE "Enable development Editor native GPU capture integration" ON)
option(SPARKLE_RHI_WITH_D3D12_PIX_EVENTS "Emit native PIX markers in non-Shipping D3D12 builds" ON)

set(SPARKLE_EXTERNAL_CAPTURE_PROFILE "$<AND:$<BOOL:${SPARKLE_RHI_WITH_EXTERNAL_CAPTURE}>,$<CONFIG:DebugEditor,DevelopmentEditor>>")

if(SPARKLE_WITH_GPU_CRASH_DEBUGGING)
    if(NOT SPARKLE_ARTIFACT_VARIANT STREQUAL "gpu-crash")
        message(FATAL_ERROR "GPU crash debugging requires SPARKLE_ARTIFACT_VARIANT=gpu-crash.")
    endif()
    set(SPARKLE_AFTERMATH_SDK_ROOT "" CACHE PATH "Explicit root of the pinned NVIDIA Aftermath SDK")
    include("${SPARKLE_REPOSITORY_ROOT}/Engine/Source/RHI/CMake/GpuCrash/GpuCrashInputs.cmake")
    sparkle_verify_gpu_crash_inputs("${SPARKLE_AFTERMATH_SDK_ROOT}" Aftermath)
endif()
