# The host tools that prepare content for the engine and launch its products.
add_subdirectory(Workspace)
add_subdirectory(Import/SceneRecipe)
add_subdirectory(Launcher/SparkleLauncher)

add_subdirectory(Cooking/CookExecution)
add_subdirectory(Import/SourceImporters)
add_subdirectory(Cooking/TextureCooker)
add_subdirectory(Cooking/MaterialCooker)
add_subdirectory(Cooking/SceneCooker)
add_subdirectory(Cooking/AssetCooker)
add_subdirectory(Shaders/ShaderCompiler)

add_custom_target(SparkleCookTools DEPENDS AssetCooker ShaderCompiler)
if (SPARKLE_WITH_GPU_CRASH_DEBUGGING)
    add_dependencies(SparkleCookTools ShaderCompilerGpuCrashReceipt)
endif ()

set_property(TARGET SparkleCookTools PROPERTY EXCLUDE_FROM_ALL "$<CONFIG:DevelopmentGame,DebugGame,ShippingGame>")
