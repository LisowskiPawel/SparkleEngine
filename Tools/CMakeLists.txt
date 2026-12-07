include(${CMAKE_SOURCE_DIR}/CMake/Build/HostTools.cmake)
add_subdirectory(Support/ToolSupport)
add_subdirectory(Launcher/SparkleLauncher)

add_subdirectory(Cooking/CookTaskRange)
add_subdirectory(Cooking/TextureCooker)
add_subdirectory(Import/SourceImporters)
add_subdirectory(Cooking/MeshCooker)
add_subdirectory(Cooking/MaterialCooker)
add_subdirectory(Cooking/SceneCooker)
add_subdirectory(Cooking/AssetCooker)
add_subdirectory(Shaders/ShaderCompiler)

add_custom_target(SparkleCookTools DEPENDS AssetCooker TextureCooker ShaderCompiler)

sparkle_configure_host_tool_target(SparkleCookTools)
