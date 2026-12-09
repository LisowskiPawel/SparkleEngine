cmake_minimum_required(VERSION 3.30)
project(SparkleSourceDependencyWorker LANGUAGES NONE)

# The Launcher holds the shared writer lock until every worker has settled.
# Each recipe owns disjoint source/download paths in the shared cache.
get_filename_component(SPARKLE_REPOSITORY_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
include("${CMAKE_CURRENT_LIST_DIR}/../DependencyCache.cmake")
if(NOT SPARKLE_SOURCE_DEPENDENCY_WORKER MATCHES "^[a-z0-9._-]+$" OR
   NOT CMAKE_BINARY_DIR STREQUAL "${SPARKLE_REPOSITORY_ROOT}/build/${SPARKLE_THIRD_PARTY_BUILD_SUBDIRECTORY}/Sync/${SPARKLE_SOURCE_DEPENDENCY_WORKER}")
    message(FATAL_ERROR "Invalid Launcher dependency worker directory or recipe.")
endif()
include("${CMAKE_CURRENT_LIST_DIR}/../FetchDependencies.cmake" NO_POLICY_SCOPE)

