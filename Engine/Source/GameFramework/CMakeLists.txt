# Builds the game world: levels, their entities, animation playback, camera control and what each frame submits to the renderer.

sparkle_collect_module_sources(sources)
sparkle_add_engine_module(SparkleGameFramework SPARKLE_GAMEFRAMEWORK_EXPORTS ${sources})
target_precompile_headers(SparkleGameFramework PRIVATE <cstdint> <memory> <string> <vector> <DirectXMath.h>)
target_compile_definitions(SparkleGameFramework PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
target_link_libraries(SparkleGameFramework PUBLIC SparkleCore SparkleAssets SparklePlatform PRIVATE ozz_animation)
