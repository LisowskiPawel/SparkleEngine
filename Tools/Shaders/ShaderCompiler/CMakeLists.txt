sparkle_collect_module_sources(sources)
if(NOT SPARKLE_WITH_GPU_CRASH_DEBUGGING)
    list(FILTER sources EXCLUDE REGEX "/Cooking/Publication/ShaderDebugSourceIdentity[.]cpp$")
endif()
set(cli_sources ${sources})
list(FILTER cli_sources INCLUDE REGEX "/Private/Cli/.*[.]cpp$")
list(REMOVE_ITEM sources ${cli_sources})

add_library(ShaderCompilerCli OBJECT ${cli_sources})
sparkle_configure_host_tool_target(ShaderCompilerCli)
target_include_directories(ShaderCompilerCli PRIVATE Private
        "${SPARKLE_REPOSITORY_ROOT}/Engine" "${SPARKLE_REPOSITORY_ROOT}/Engine/Core/Public/Diagnostics")
target_link_libraries(ShaderCompilerCli PRIVATE CLI11::CLI11 nlohmann_json::nlohmann_json SparkleCore SparkleRHI ToolSupport)
target_precompile_headers(ShaderCompilerCli PRIVATE <CLI/CLI.hpp>)
sparkle_bound_cli_inlining(ShaderCompilerCli)

add_executable(ShaderCompiler ${sources})
sparkle_configure_cook_executable(ShaderCompiler)
include(CMake/ShaderCompilerSdks.cmake)
target_precompile_headers(ShaderCompiler PRIVATE Private/PCH.h)
target_link_libraries(ShaderCompiler PRIVATE ShaderCompilerCli nlohmann_json::nlohmann_json ToolSupport CookTaskRange
        SparkleCore SparkleAssets SparkleRHI CookShaderRegistrations Dxc::Dxc spirv_reflect SPIRVTools::SPIRVTools)

include(CMake/ShaderCompilerRuntime.cmake)
sparkle_stage_rhi_linked_runtime(ShaderCompiler)
sparkle_configure_gpu_crash_artifacts(ShaderCompiler)

add_custom_target(ShaderCompilerCliValidation
    COMMAND ${CMAKE_COMMAND}
        "-DSHADER_COMPILER_EXECUTABLE=$<TARGET_FILE:ShaderCompiler>"
        "-DWORKING_DIRECTORY=${CMAKE_SOURCE_DIR}"
        "-DCOOKED_SHADER_DIRECTORY=${CMAKE_BINARY_DIR}/shader-validation/$<CONFIG>/Cooked/Shaders"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/ValidateShaderCompilerCli.cmake"
    DEPENDS ShaderCompiler
    USES_TERMINAL
)
if(TARGET ShaderCompilerGpuCrashReceipt)
    add_dependencies(ShaderCompilerCliValidation ShaderCompilerGpuCrashReceipt)
endif()
