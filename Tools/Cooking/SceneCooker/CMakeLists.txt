# The library that turns an imported scene into the cooked files of that scene.
sparkle_add_cook_library(SceneCooker)
target_link_libraries(SceneCooker PUBLIC MaterialCooker SparkleCore SparkleAssets ToolSupport ozz_animation SourceImporters
        PRIVATE ozz_animation_offline)
