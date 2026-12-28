# Builds the module that provides the editor's user interface over the world and the renderer.

sparkle_collect_module_sources(sources)
sparkle_add_engine_module(SparkleEditor SPARKLE_EDITOR_EXPORTS ${sources})
target_precompile_headers(SparkleEditor PRIVATE <cstdint> <cstdlib> <memory> <vector> <string> <functional>)
target_link_libraries(SparkleEditor PUBLIC SparkleCore SparkleAssets SparkleRHI SparkleRenderer SparkleGameFramework
        PRIVATE SparklePlatform imgui imgui_sdl3 SDL3::SDL3-shared)

include(CMake/EditorIconAssets.cmake)
