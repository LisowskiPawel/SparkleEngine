cmake_minimum_required(VERSION 3.30)
include(${CMAKE_CURRENT_LIST_DIR}/CMake/Workspace/WorkspaceContract.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/CMake/SparkleProductIdentity.cmake)
project(Sparkle VERSION ${SPARKLE_VERSION} LANGUAGES C CXX)
if(WIN32)
    enable_language(RC)
endif()

include(${CMAKE_SOURCE_DIR}/CMake/Build/Profiles.cmake)
include(${CMAKE_SOURCE_DIR}/CMake/Workspace/Features.cmake)
include(${CMAKE_SOURCE_DIR}/CMake/Build/NativeTargets.cmake)

sparkle_set_build_output_defaults("${CMAKE_BINARY_DIR}/private/runtime" "${CMAKE_BINARY_DIR}/private/lib")
include("${CMAKE_CURRENT_SOURCE_DIR}/CMake/Dependencies/FetchDependencies.cmake" NO_POLICY_SCOPE)
include("${CMAKE_CURRENT_SOURCE_DIR}/Engine/CMake/EngineModule.cmake")

add_subdirectory(Engine)
add_subdirectory(Tools)
add_subdirectory(Projects/Showcase)
