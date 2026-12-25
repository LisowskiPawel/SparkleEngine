# Build rules common to every native Sparkle target: the compiler contract and how a module gathers its sources.
foreach(language IN ITEMS C CXX)
    set(compiler "${CMAKE_${language}_COMPILER_ID}/${CMAKE_${language}_COMPILER_FRONTEND_VARIANT}/${CMAKE_${language}_COMPILER_ARCHITECTURE_ID}")
    if (NOT compiler STREQUAL "Clang/MSVC/x64")
        message(FATAL_ERROR "Sparkle requires Windows x64 clang-cl for ${language}. Initialize the x64 Windows SDK environment and pass the compiler path explicitly.")
    endif()
endforeach()

set_property(GLOBAL PROPERTY JOB_POOLS sparkle_compile=16 sparkle_link=2)
set(CMAKE_JOB_POOL_COMPILE sparkle_compile)
set(CMAKE_JOB_POOL_LINK sparkle_link)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# The suite does not use C++ modules. Keep Ninja from spawning a separate dependency scan for each translation unit.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

add_link_options("$<$<CONFIG:ShippingEditor,ShippingGame>:/PDBALTPATH:$<TARGET_PDB_FILE_NAME:$<TARGET_PROPERTY:NAME>>>")

option(ENABLE_STRICT_WARNINGS "Enable strict compiler warnings and treat warnings as errors" OFF)

function(sparkle_configure_native_target target)
    target_compile_definitions(${target} PRIVATE
            SPARKLE_BUILD_SHIPPING=$<CONFIG:ShippingEditor,ShippingGame>
            SPARKLE_TARGET_EDITOR=$<CONFIG:DebugEditor,DevelopmentEditor,ShippingEditor>)
    target_compile_options(${target} PRIVATE "$<$<BOOL:${ENABLE_STRICT_WARNINGS}>:/W4;/WX>")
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
