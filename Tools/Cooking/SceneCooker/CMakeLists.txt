sparkle_add_cook_library(SceneCooker)
target_link_libraries(SceneCooker PUBLIC MaterialCooker SparkleCore SparkleAssets ozz_animation SourceImporters
        PRIVATE ozz_animation_offline)
