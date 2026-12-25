# Builds the renderer module with its shader registrations and Streamline providers.

sparkle_collect_module_sources(sources)
include(CMake/ShaderRegistrations.cmake)
include(CMake/NvidiaStreamlineProviders.cmake)

sparkle_add_engine_module(SparkleRenderer SPARKLE_RENDERER_EXPORTS ${sources})
# Shared CPU/shader constants are included as "Shaders/<path>.hlsli".
target_include_directories(SparkleRenderer PUBLIC "${SPARKLE_REPOSITORY_ROOT}/Engine/Assets")
target_precompile_headers(SparkleRenderer PRIVATE Private/PCH.h)
target_link_libraries(SparkleRenderer PUBLIC SparkleCore SparkleRHI PRIVATE SparkleAssets SparklePlatform SparkleGameFramework
        enkiTS StreamlineProviders RenderShaderRegistrations imgui)
target_compile_definitions(SparkleRenderer PRIVATE SPARKLE_WITH_EXTERNAL_CAPTURE=${SPARKLE_EXTERNAL_CAPTURE_PROFILE})
