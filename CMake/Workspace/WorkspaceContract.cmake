# The build contract a native entry point accepts before it declares its project.
if(NOT CMAKE_GENERATOR STREQUAL "Ninja Multi-Config")
    message(FATAL_ERROR
        "Sparkle requires Ninja Multi-Config. In Rider, disable the generic Debug profile "
        "and enable the imported Sparkle CMake build presets. "
        "From an initialized x64 shell, run 'cmake --preset rider'.")
endif()

include("${CMAKE_CURRENT_LIST_DIR}/../Artifacts/WorkspaceLayout.cmake")
set(CMAKE_TOOLCHAIN_FILE "${SPARKLE_REPOSITORY_ROOT}/CMake/Build/WindowsToolchain.cmake" CACHE FILEPATH "Sparkle Windows toolchain")
include("${CMAKE_CURRENT_LIST_DIR}/../Dependencies/SourceCacheAccess.cmake")
include("${SPARKLE_REPOSITORY_ROOT}/Engine/Source/RHI/CMake/GpuCrash/GpuCrashArtifacts.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../Artifacts/TargetArtifacts.cmake")
