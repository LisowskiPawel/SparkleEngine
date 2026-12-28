# The library that imports source scenes in the formats their publishers ship.
sparkle_add_cook_library(SourceImporters)
set_source_files_properties(Private/Gltf/GltfImporter.cpp PROPERTIES COMPILE_DEFINITIONS _CRT_SECURE_NO_WARNINGS)
target_link_libraries(SourceImporters PUBLIC SparkleCore SparkleAssets PRIVATE cgltf mikktspace assimp::assimp)
