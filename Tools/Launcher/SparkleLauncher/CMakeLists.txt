find_package(Qt6 6.11.1 EXACT REQUIRED COMPONENTS Widgets)

add_executable(SparkleLauncher WIN32
        Private/main.cpp
        Private/ExternalCapture/ExternalCaptureDiscovery.cpp
        Private/ExternalCapture/HostGraphicsCapabilities.cpp
        Private/Gui/App/LauncherSettings.cpp
        Private/Gui/GpuCrash/LauncherGpuCrashPanel.cpp
        Private/Gui/Pages/Scenes/LauncherSceneCatalog.cpp
        Private/Gui/Shell/LauncherMainWindow.cpp
        Private/Gui/Shell/LauncherMainWindowShell.cpp
        Private/Gui/Style/LauncherUiDesign.cpp
        Private/Gui/Style/LauncherVisualStyle.cpp
        Private/Gui/Widgets/LauncherArtworkWidgets.cpp
        Private/Gui/Widgets/LauncherLayoutWidgets.cpp
        Private/Gui/Widgets/LauncherSceneWidgets.cpp
        Private/Levels/AssetPackSyncPlanner.cpp
        Private/Levels/CookedContentReadiness.cpp
        Private/Levels/CookedLevelReadiness.cpp
        Private/Levels/LevelOperations.cpp
        Private/Levels/LevelRunOperations.cpp
        Private/Levels/LevelSelectionWriter.cpp
)
sparkle_configure_host_tool_target(SparkleLauncher)
target_include_directories(SparkleLauncher PRIVATE Private)
target_link_libraries(SparkleLauncher PRIVATE SparkleCore SparkleRHIContracts ToolSupport Qt6::Widgets)
target_compile_features(SparkleLauncher PRIVATE cxx_std_20)
set_target_properties(SparkleLauncher PROPERTIES AUTOMOC ON)

qt_add_resources(SparkleLauncher SparkleLauncherUiResources
    PREFIX "/SparkleLauncher"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Ui"
        FILES "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Ui/footer-chevron.xpm"
)

sparkle_configure_launcher_artifacts(SparkleLauncher)
sparkle_stage_msvc_runtime(SparkleLauncher)
sparkle_configure_product_identity(SparkleLauncher "Sparkle Launcher")
sparkle_stage_linked_runtime(SparkleLauncher EXCLUDE_REGEX "/Qt6[^/]+[.]dll$")

include("${CMAKE_CURRENT_SOURCE_DIR}/CMake/LauncherDeployment.cmake")
