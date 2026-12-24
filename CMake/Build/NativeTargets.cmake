foreach(language IN ITEMS C CXX)
    if(NOT CMAKE_${language}_COMPILER_ID STREQUAL "Clang"
       OR NOT CMAKE_${language}_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC"
       OR NOT CMAKE_${language}_COMPILER_ARCHITECTURE_ID STREQUAL "x64")
        message(FATAL_ERROR "Sparkle requires Windows x64 clang-cl for ${language}. Initialize the x64 Windows SDK environment and pass the compiler path explicitly.")
    endif()
endforeach()

get_filename_component(_sparkle_linker_name "${CMAKE_LINKER}" NAME)
string(TOLOWER "${_sparkle_linker_name}" _sparkle_linker_name)
if(NOT CMAKE_LINKER_TYPE STREQUAL "LLD" OR NOT _sparkle_linker_name STREQUAL "lld-link.exe")
    message(FATAL_ERROR "Sparkle requires lld-link. Select clang-cl from an LLVM installation with lld-link and configure with -DCMAKE_LINKER_TYPE=LLD.")
endif()

set_property(GLOBAL PROPERTY JOB_POOLS sparkle_compile=16 sparkle_link=2)
set(CMAKE_JOB_POOL_COMPILE sparkle_compile)
set(CMAKE_JOB_POOL_LINK sparkle_link)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# The suite does not use C++ modules. Keep Ninja from spawning a separate dependency scan for each translation unit.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:/Zc:__cplusplus>")
add_link_options("$<$<CONFIG:ShippingEditor,ShippingGame>:/PDBALTPATH:$<TARGET_PDB_FILE_NAME:$<TARGET_PROPERTY:NAME>>>")

option(ENABLE_STRICT_WARNINGS "Enable strict compiler warnings and treat warnings as errors" OFF)

function(sparkle_configure_native_target target)
    target_compile_definitions(${target} PRIVATE ${SPARKLE_NATIVE_COMPILE_DEFINITIONS})
    if(ENABLE_STRICT_WARNINGS)
        target_compile_options(${target} PRIVATE /W4 /WX)
    endif()
endfunction()

function(sparkle_collect_module_sources output)
    file(GLOB_RECURSE sources CONFIGURE_DEPENDS Public/*.h Private/*.h Private/*.cpp)
    source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${sources})
    set(${output} "${sources}" PARENT_SCOPE)
endfunction()

function(sparkle_take_module_sources source_list selection pattern)
    set(${selection} ${${source_list}})
    list(FILTER ${selection} INCLUDE REGEX "${pattern}")
    list(REMOVE_ITEM ${source_list} ${${selection}})
    return(PROPAGATE ${source_list} ${selection})
endfunction()
