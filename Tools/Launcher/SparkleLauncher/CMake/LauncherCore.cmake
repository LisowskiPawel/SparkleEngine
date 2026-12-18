set(SPARKLE_LAUNCHER_CORE_PUBLIC_HEADERS
    ${CMAKE_CURRENT_SOURCE_DIR}/Public/SparkleLauncher/BuildProfileCatalog.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Public/SparkleLauncher/LevelOperations.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Public/SparkleLauncher/LevelRunOperations.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Public/SparkleLauncher/OperationModel.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Public/SparkleLauncher/LauncherProcess.h
)

set(SPARKLE_LAUNCHER_CORE_FOUNDATION_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Operations/LauncherOperationExecution.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Operations/LauncherOperationExecution.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Workspace/BuildProfileCatalog.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Workspace/LauncherRootResolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Workspace/LauncherRootResolver.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Workspace/LauncherStatePaths.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Workspace/LauncherStatePaths.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Operations/OperationModel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Operations/LauncherProcess.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Workspace/LauncherProductPaths.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Workspace/LauncherProductPaths.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/ExternalCapture/HostGraphicsCapabilities.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/ExternalCapture/HostGraphicsCapabilities.cpp
)

set(SPARKLE_LAUNCHER_CORE_LEVEL_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Levels/CookedContentReadiness.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Levels/CookedLevelReadiness.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Levels/AssetPackSyncPlanner.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Levels/LevelSelectionCommit.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Levels/LevelSelectionWriter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Levels/LevelOperationExecutor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Levels/LevelOperationProcessRequests.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Levels/LevelOperations.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Levels/LevelRunOperationExecutor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Levels/LevelRunOperationProcessRequests.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Levels/LevelRunOperations.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/ExternalCapture/ExternalCaptureDiscovery.cpp
)

set(SPARKLE_LAUNCHER_CORE_LEVEL_HEADERS
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Levels/CookedContentReadiness.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Levels/CookedLevelReadiness.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Levels/AssetPackSyncPlanner.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Levels/LevelSelectionCommit.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Levels/LevelSelectionWriter.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Levels/LevelOperationProcessRequests.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Levels/LevelRunOperationProcessRequests.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/ExternalCapture/ExternalCaptureDiscovery.h
)

add_library(SparkleLauncherCore STATIC
    ${SPARKLE_LAUNCHER_CORE_PUBLIC_HEADERS}
    ${SPARKLE_LAUNCHER_CORE_FOUNDATION_SOURCES}
    ${SPARKLE_LAUNCHER_CORE_LEVEL_SOURCES}
    ${SPARKLE_LAUNCHER_CORE_LEVEL_HEADERS}
)
sparkle_configure_host_tool_target(SparkleLauncherCore)
sparkle_configure_launcher_artifacts(SparkleLauncherCore)

target_include_directories(SparkleLauncherCore
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/Public
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Private
)

target_compile_features(SparkleLauncherCore PUBLIC cxx_std_20)
target_precompile_headers(SparkleLauncherCore PRIVATE
    <algorithm>
    <filesystem>
    <memory>
    <optional>
    <string>
    <string_view>
    <vector>
)

target_link_libraries(SparkleLauncherCore
    PUBLIC SparkleCore SparkleRHIContracts
    PRIVATE ToolSupport
)

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR}/Public PREFIX "Public" FILES ${SPARKLE_LAUNCHER_CORE_PUBLIC_HEADERS})
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR}/Private PREFIX "Private" FILES
    ${SPARKLE_LAUNCHER_CORE_FOUNDATION_SOURCES}
    ${SPARKLE_LAUNCHER_CORE_LEVEL_SOURCES} ${SPARKLE_LAUNCHER_CORE_LEVEL_HEADERS})
