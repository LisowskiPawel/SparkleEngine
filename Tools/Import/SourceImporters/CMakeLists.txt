# The library that imports source scenes in the formats their publishers ship.
sparkle_add_cook_library(SourceImporters)
target_link_libraries(SourceImporters PUBLIC SparkleCore SparkleAssets SceneRecipe PRIVATE cgltf mikktspace assimp::assimp)
