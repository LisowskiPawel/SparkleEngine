# The build rules every native entry point shares once its project is declared.
include("${CMAKE_CURRENT_LIST_DIR}/../Build/Profiles.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../Build/NativeTargets.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/Features.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../Dependencies/FetchDependencies.cmake" NO_POLICY_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../Artifacts/RuntimeDeployment.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../Build/HostTools.cmake")
include("${SPARKLE_REPOSITORY_ROOT}/Engine/CMake/EngineModule.cmake")

# Private libraries stay in the build tree. Product targets select their artifact directories.
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/private/lib/$<CONFIG>")
