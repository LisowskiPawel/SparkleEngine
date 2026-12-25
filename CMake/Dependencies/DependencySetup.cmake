# What a third-party recipe uses to turn an admitted source into build targets.
include("${CMAKE_CURRENT_LIST_DIR}/DependencyCache.cmake")
find_package(Git REQUIRED)

# Each upstream directory receives local options and its own output roots. Trailing arguments name options to disable.
function(sparkle_add_dependency_subdirectory name)
    foreach (option IN LISTS ARGN)
        set(${option} OFF)
    endforeach ()
    # Per-configuration defaults take precedence over upstream generic directories.
    foreach (config IN LISTS CMAKE_CONFIGURATION_TYPES)
        string(TOUPPER "${config}" upper)
        set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${upper} "${${name}_BINARY_DIR}/bin/${config}")
        set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${upper} "${${name}_BINARY_DIR}/bin/${config}")
        set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${upper} "${${name}_BINARY_DIR}/lib/${config}")
    endforeach ()
    set(CMAKE_MESSAGE_LOG_LEVEL WARNING)
    add_subdirectory("${${name}_SOURCE_DIR}" "${${name}_BINARY_DIR}" SYSTEM EXCLUDE_FROM_ALL)
endfunction()

function(sparkle_add_vendor_library target include_root)
    add_library(${target} STATIC ${ARGN})
    target_include_directories(${target} SYSTEM PUBLIC "${include_root}")
    target_compile_options(${target} PRIVATE /W0)
endfunction()
