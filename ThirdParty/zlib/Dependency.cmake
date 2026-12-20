set(revision 51b7f2abdade71cd9bb0e7a373ef2610ec6f9daf)
sparkle_declare_git_dependency(zlib https://github.com/madler/zlib.git ${revision}
    REQUIRED_PATHS CMakeLists.txt zlib.h LICENSE)
if(SPARKLE_SOURCE_DEPENDENCY_WORKER)
    return()
endif()
# Upstream renames zconf.h in its source directory. Build from a private copy.
set(source_copy "${zlib_BINARY_DIR}/source-${revision}")
execute_process(COMMAND "${GIT_EXECUTABLE}" ls-files WORKING_DIRECTORY "${zlib_SOURCE_DIR}"
        OUTPUT_VARIABLE files OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
string(REPLACE "\n" ";" files "${files}")
list(REMOVE_ITEM files zconf.h)
foreach (file IN LISTS files)
    configure_file("${zlib_SOURCE_DIR}/${file}" "${source_copy}/${file}" COPYONLY)
endforeach()
sparkle_add_dependency_subdirectory("${source_copy}" "${zlib_BINARY_DIR}" EXCLUDE_FROM_ALL OFF ZLIB_BUILD_EXAMPLES)
add_library(ZLIB::ZLIB ALIAS zlibstatic)
