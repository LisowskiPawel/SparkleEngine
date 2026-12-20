sparkle_add_cook_library(SceneCooker)
target_include_directories(SceneCooker PRIVATE "${SPARKLE_REPOSITORY_ROOT}/Engine/Core/Public/Diagnostics")
target_link_libraries(SceneCooker PUBLIC MeshCooker MaterialCooker SparkleCore SparkleAssets ozz_animation SourceImporters
        PRIVATE ozz_animation_offline ToolSupport)
