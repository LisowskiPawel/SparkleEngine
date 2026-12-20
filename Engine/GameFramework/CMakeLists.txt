sparkle_collect_module_sources(sources)
sparkle_add_engine_module(SparkleGameFramework SPARKLE_ENGINE_EXPORTS ${sources})
target_include_directories(SparkleGameFramework PUBLIC Public
        PRIVATE Private .. ../Core/Public/Events ../Core/Public/Diagnostics ../Core/Public/Math ../Core/Public/Time)
target_precompile_headers(SparkleGameFramework PRIVATE Private/PCH.h)
target_link_libraries(SparkleGameFramework PUBLIC SparkleCore SparkleAssets PRIVATE enkiTS ozz_animation)
