# Defines how the shader cook tool is built and how its command-line contract is checked.

sparkle_collect_module_sources(sources)
sparkle_take_module_sources(sources cli_sources "/Private/Cli/.*[.]cpp$")

add_library(ShaderCompilerCli OBJECT ${cli_sources})
sparkle_configure_host_tool_target(ShaderCompilerCli)
target_include_directories(ShaderCompilerCli PRIVATE Private)
target_link_libraries(ShaderCompilerCli PRIVATE CLI11::CLI11 SparkleCore SparkleAssets SparkleRHI Workspace CookExecution)
target_precompile_headers(ShaderCompilerCli PRIVATE <CLI/CLI.hpp>)
sparkle_bound_cli_inlining(ShaderCompilerCli)

add_executable(ShaderCompiler ${sources})
sparkle_configure_cook_executable(ShaderCompiler)
include(CMake/ShaderCompilerSdks.cmake)
target_compile_definitions(ShaderCompiler PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
target_precompile_headers(ShaderCompiler PRIVATE <cstdint> <cstdlib> <functional> <memory> <string> <vector>)
target_link_libraries(ShaderCompiler PRIVATE ShaderCompilerCli nlohmann_json::nlohmann_json CookExecution
        SparkleCore SparkleAssets SparkleRHI SparkleRenderer Dxc::Dxc spirv_reflect SPIRVTools::SPIRVTools)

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
