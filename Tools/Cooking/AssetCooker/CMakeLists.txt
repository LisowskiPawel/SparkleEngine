# The asset cooker: the tool that cooks the installed Showcase scenes and textures.
sparkle_collect_module_sources(sources)
add_executable(AssetCooker ${sources})
sparkle_configure_cook_executable(AssetCooker)
target_link_libraries(AssetCooker PRIVATE CookExecution SceneRecipe SourceImporters MaterialCooker SceneCooker TextureCooker
        Workspace SparkleAssets CLI11::CLI11 nlohmann_json::nlohmann_json)
sparkle_stage_linked_runtime(AssetCooker)
