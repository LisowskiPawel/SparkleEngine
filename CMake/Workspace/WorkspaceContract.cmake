# Both native entry points use the same generator and artifact layout.
if(NOT CMAKE_GENERATOR STREQUAL "Ninja Multi-Config")
    message(FATAL_ERROR "Sparkle requires Ninja Multi-Config. Open the CMake project in Rider or configure a fresh tree with -G \"Ninja Multi-Config\".")
endif()

include("${CMAKE_CURRENT_LIST_DIR}/../Artifacts/WorkspaceLayout.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../Artifacts/RuntimeDeployment.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../Diagnostics/GpuCrashArtifacts.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../Artifacts/TargetArtifacts.cmake")
