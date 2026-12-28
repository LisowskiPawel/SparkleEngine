# Builds the asset and level data model, its stored file formats and the workspace paths products resolve content from.

sparkle_collect_module_sources(sources)
sparkle_add_engine_module(SparkleAssets SPARKLE_ASSETS_EXPORTS ${sources})
target_link_libraries(SparkleAssets PUBLIC SparkleCore PRIVATE ole32 shell32)
target_precompile_headers(SparkleAssets PRIVATE <filesystem> <memory> <Windows.h>)
target_compile_definitions(SparkleAssets PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
