# Read level recipes without loading the scene import libraries.
add_library(SceneRecipe STATIC Private/ProjectScene.cpp Public/ProjectScene.h Public/SceneImportSettings.h)
sparkle_configure_host_tool_target(SceneRecipe)
target_include_directories(SceneRecipe PUBLIC ..)
target_link_libraries(SceneRecipe PRIVATE SparkleCore nlohmann_json::nlohmann_json)
