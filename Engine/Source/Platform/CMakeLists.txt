# Defines the Platform module: the native window, input and worker threads the engine runs on.

sparkle_collect_module_sources(sources)
sparkle_add_engine_module(SparklePlatform SPARKLE_PLATFORM_EXPORTS ${sources})
target_precompile_headers(SparklePlatform PRIVATE <Windows.h> <functional> <memory> <string>)
target_compile_definitions(SparklePlatform PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
target_link_libraries(SparklePlatform PUBLIC SparkleCore enkiTS PRIVATE SDL3::SDL3-shared comctl32)
