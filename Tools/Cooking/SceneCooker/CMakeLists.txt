# The library that turns an imported scene into the cooked files of that scene.
sparkle_add_cook_library(SceneCooker)
target_link_libraries(SceneCooker PUBLIC SparkleCore SparkleAssets CookExecution ozz_animation SourceImporters
        PRIVATE MaterialCooker ozz_animation_offline)
