sparkle_collect_module_sources(sources)
sparkle_add_engine_module(SparkleEditor SPARKLE_EDITOR_EXPORTS ${sources})
target_include_directories(SparkleEditor PUBLIC Public PRIVATE Private .. ../Core/Public/Time ../Core/Public/Diagnostics)
target_precompile_headers(SparkleEditor PRIVATE Private/PCH.h)
target_link_libraries(SparkleEditor PUBLIC SparkleCore SparkleAssets SparkleRHI SparkleRenderer SparkleGameFramework
        PRIVATE SparklePlatform imgui imgui_sdl3 SDL3::SDL3-shared)

include(CMake/EditorIconAssets.cmake)
