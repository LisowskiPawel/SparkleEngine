# The Sparkle suite: the engine, its host tools and the Showcase project built as one workspace.
cmake_minimum_required(VERSION 3.30)
include(${CMAKE_CURRENT_LIST_DIR}/CMake/Workspace/WorkspaceContract.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/CMake/SparkleProductIdentity.cmake)
project(Sparkle VERSION ${SPARKLE_VERSION} LANGUAGES C CXX RC)

include("${SPARKLE_REPOSITORY_ROOT}/CMake/Workspace/NativeWorkspace.cmake")

add_subdirectory(Engine)
add_subdirectory(Tools)
add_subdirectory(Projects/Showcase)
