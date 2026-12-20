sparkle_add_cook_library(MeshCooker)
target_include_directories(MeshCooker PRIVATE "${SPARKLE_REPOSITORY_ROOT}/Engine/Core/Public/Diagnostics")
target_link_libraries(MeshCooker PUBLIC SparkleCore SparkleAssets PRIVATE SourceImporters ToolSupport)
