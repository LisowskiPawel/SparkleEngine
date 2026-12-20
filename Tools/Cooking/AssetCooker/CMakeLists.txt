file(GLOB_RECURSE cook_sources CONFIGURE_DEPENDS Private/Api/*.cpp Private/Api/*.h
        Private/Cooking/*.cpp Private/Cooking/*.h Private/Planning/*.cpp Private/Planning/*.h)
add_library(AssetCookerCore STATIC ${cook_sources})
sparkle_configure_host_tool_target(AssetCookerCore)
target_include_directories(AssetCookerCore PRIVATE Private
        "${SPARKLE_REPOSITORY_ROOT}/Engine" "${SPARKLE_REPOSITORY_ROOT}/Engine/Core/Public/Diagnostics")
target_link_libraries(AssetCookerCore PRIVATE CookTaskRange SourceImporters MeshCooker MaterialCooker SceneCooker
        TextureCookShared ToolSupport SparkleAssets nlohmann_json::nlohmann_json)

add_executable(AssetCooker Private/main.cpp Private/Cli/AssetCookerCli.cpp Private/Cli/AssetCookerCli.h)
sparkle_configure_cook_executable(AssetCooker)
target_precompile_headers(AssetCooker PRIVATE <CLI/CLI.hpp>)
sparkle_bound_cli_inlining(AssetCooker)
target_link_libraries(AssetCooker PRIVATE CLI11::CLI11 AssetCookerCore ToolSupport)
sparkle_stage_linked_runtime(AssetCooker)
