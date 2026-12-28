# The support library host tools share for workspace output paths, console reporting, the project level catalog and replacing generated files as a set.
sparkle_collect_module_sources(tool_sources)
add_library(ToolSupport STATIC ${tool_sources})
sparkle_configure_host_tool_target(ToolSupport)
target_include_directories(ToolSupport PUBLIC .. PRIVATE Private)
target_link_libraries(ToolSupport PUBLIC SparkleCore PRIVATE SparkleAssets nlohmann_json::nlohmann_json)
target_precompile_headers(ToolSupport PRIVATE <filesystem> <string> <string_view> <vector>)
target_compile_definitions(ToolSupport PRIVATE SPARKLE_ARTIFACT_VARIANT_NAME="${SPARKLE_ARTIFACT_VARIANT}")
