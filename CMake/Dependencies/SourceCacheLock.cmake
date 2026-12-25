# Exclusive hold on the source cache for a configure or a Sync, which build commands must wait out.
get_filename_component(SPARKLE_SOURCE_CACHE_LOCK_FILE "${CMAKE_CURRENT_LIST_DIR}/../../.sparkle-source-cache.lock" ABSOLUTE)
file(LOCK "${SPARKLE_SOURCE_CACHE_LOCK_FILE}" GUARD PROCESS TIMEOUT 0 RESULT_VARIABLE lock)
if (NOT lock STREQUAL "0")
    message(FATAL_ERROR "Source dependency cache is in use. Retry after the build, configure, Sync or Clean settles. (${lock})")
endif ()
