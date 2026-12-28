# The standalone Launcher product build: composes only the engine modules the Launcher needs, without the full suite.

cmake_minimum_required(VERSION 3.30)

get_filename_component(SPARKLE_REPOSITORY_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
include(${SPARKLE_REPOSITORY_ROOT}/CMake/Workspace/WorkspaceContract.cmake)
include(${SPARKLE_REPOSITORY_ROOT}/CMake/SparkleProductIdentity.cmake)
project(SparkleLauncherProduct VERSION ${SPARKLE_VERSION} LANGUAGES C CXX RC)

include("${SPARKLE_REPOSITORY_ROOT}/CMake/Workspace/NativeWorkspace.cmake")
add_subdirectory(${SPARKLE_REPOSITORY_ROOT}/Engine/Source/Core ${CMAKE_BINARY_DIR}/Engine/Core)
add_subdirectory(${SPARKLE_REPOSITORY_ROOT}/Engine/Source/Assets ${CMAKE_BINARY_DIR}/Engine/Assets)
include(${SPARKLE_REPOSITORY_ROOT}/Engine/Source/RHI/CMake/Contracts.cmake)
add_subdirectory(${SPARKLE_REPOSITORY_ROOT}/Tools/Workspace ${CMAKE_BINARY_DIR}/Tools/Workspace)
add_subdirectory(${SPARKLE_REPOSITORY_ROOT}/Tools/Import/SceneRecipe ${CMAKE_BINARY_DIR}/Tools/Import/SceneRecipe)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/SparkleLauncher ${CMAKE_BINARY_DIR}/SparkleLauncher)
