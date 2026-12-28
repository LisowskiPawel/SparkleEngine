# Project paths shared by the Launcher, cook tools, Game and Editor.
add_library(Workspace STATIC Private/ToolOutputPaths.cpp Public/ToolOutputPaths.h)
sparkle_configure_native_target(Workspace)
target_include_directories(Workspace PUBLIC ..)
target_link_libraries(Workspace PRIVATE SparkleCore SparkleAssets)
target_compile_definitions(Workspace PRIVATE SPARKLE_ARTIFACT_VARIANT_NAME="${SPARKLE_ARTIFACT_VARIANT}")
