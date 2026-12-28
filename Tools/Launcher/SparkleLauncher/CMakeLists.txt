# Defines how the Launcher is built and which resources and runtime files ship with it.

include("${CMAKE_CURRENT_SOURCE_DIR}/CMake/QtDiscovery.cmake")
find_package(Qt6 6.11.1 EXACT REQUIRED COMPONENTS Widgets)

sparkle_collect_module_sources(sources)
add_executable(SparkleLauncher WIN32 ${sources})
sparkle_configure_host_tool_target(SparkleLauncher)
target_include_directories(SparkleLauncher PRIVATE Private)
target_link_libraries(SparkleLauncher PRIVATE SparkleCore SparkleAssets SparkleRHIContracts ToolSupport Qt6::Widgets nlohmann_json::nlohmann_json)
set_target_properties(SparkleLauncher PROPERTIES AUTOMOC ON)

file(GLOB thumbnails CONFIGURE_DEPENDS "Assets/Levels/*/Thumbnail.jpg" "Assets/Levels/*/Thumbnail.png")
# The Sponza preview is development-only.
list(REMOVE_ITEM thumbnails "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Levels/Sponza/Thumbnail.jpg")
qt_add_resources(SparkleLauncher SparkleLauncherAssets
    PREFIX "/SparkleLauncher"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/Assets"
    FILES ${thumbnails}
        Assets/Ui/FooterChevron.xpm
        Assets/Ui/Launcher.qss
        Assets/Ui/ScenePlaceholder.png
        Assets/Ui/ShowcaseHero.png
        Assets/Ui/SparkleLauncher.ico)

sparkle_set_target_artifact_directories(SparkleLauncher "${_sparkle_product_root}/Tools/SparkleLauncher/Binaries" launcher)
sparkle_configure_product_identity(SparkleLauncher "Sparkle Launcher")
sparkle_stage_linked_runtime(SparkleLauncher EXCLUDE_REGEX "/Qt6[^/]+[.]dll$")

include("${CMAKE_CURRENT_SOURCE_DIR}/CMake/LauncherDeployment.cmake")
