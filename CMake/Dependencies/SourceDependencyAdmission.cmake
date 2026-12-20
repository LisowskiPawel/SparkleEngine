function(sparkle_configure_source_dependency_admission)
    get_property(checks GLOBAL PROPERTY SPARKLE_SOURCE_ADMISSION)
    set(path "${CMAKE_BINARY_DIR}/private/SourceDependencyAdmission.cmake")
    file(CONFIGURE OUTPUT "${path}" CONTENT
            "cmake_minimum_required(VERSION 3.30)\nset(GIT_EXECUTABLE [==[${GIT_EXECUTABLE}]==])\ninclude([==[${CMAKE_CURRENT_FUNCTION_LIST_DIR}/DependencyCache.cmake]==])\n${checks}" @ONLY)
    add_custom_target(SparkleSourceDependenciesReady
            COMMAND ${SPARKLE_SOURCE_CACHE_READ_COMMAND} "${CMAKE_COMMAND}" -P "${path}" VERBATIM)
endfunction()
