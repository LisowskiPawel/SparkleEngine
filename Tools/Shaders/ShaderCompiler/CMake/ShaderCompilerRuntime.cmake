set_property(TARGET ShaderMake PROPERTY EXCLUDE_FROM_ALL "$<CONFIG:DevelopmentGame,DebugGame,ShippingGame>")
sparkle_target_source_package_dependencies(ShaderCompiler ShaderMake)

# Keep linked SDK DLLs in the compiler identity. Linked staging owns their copies.
set(_shader_sdk_files
    "${DXC_TOOL_EXECUTABLE}" "${DXC_RUNTIME_LIBRARY}"
    "${SLANG_TOOL_EXECUTABLE}" "${SLANG_RUNTIME_LIBRARY}"
    "${SPIRV_TOOLS_RUNTIME_LIBRARY}"
    ${SLANG_RUNTIME_SUPPORT_FILES})
set(_shader_toolchain_files ${_shader_sdk_files})
list(REMOVE_ITEM _shader_toolchain_files "${DXC_RUNTIME_LIBRARY}" "${SPIRV_TOOLS_RUNTIME_LIBRARY}")
sparkle_stage_runtime_files(ShaderCompiler Toolchain
    FILES "$<TARGET_FILE:ShaderMake>|ShaderMake.exe" ${_shader_toolchain_files}
    DEPENDS ShaderMake)

set(_shader_runtime_support ShaderMake.exe)
foreach(_support IN LISTS _shader_sdk_files)
    get_filename_component(_name "${_support}" NAME)
    list(APPEND _shader_runtime_support "${_name}")
endforeach()
list(APPEND _shader_runtime_support ${SLANG_STANDARD_MODULE_FILES})

set(_shader_module_names)
foreach(_module IN LISTS SLANG_STANDARD_MODULE_DIRECTORIES)
    get_filename_component(_module_name "${_module}" NAME)
    list(APPEND _shader_module_names "${_module_name}")
endforeach()
configure_file("${CMAKE_CURRENT_LIST_DIR}/StageSlangStandardModules.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/StageSlangStandardModules.cmake" @ONLY)
add_custom_command(TARGET ShaderCompilerToolchainRuntime POST_BUILD
    COMMAND ${CMAKE_COMMAND}
        "-DSPARKLE_SLANG_MODULE_SOURCE_DIRECTORY=${SLANG_SDK_ROOT}/Bin"
        "-DSPARKLE_RUNTIME_DIRECTORY=$<TARGET_FILE_DIR:ShaderCompiler>"
        -P "${CMAKE_CURRENT_BINARY_DIR}/generated/StageSlangStandardModules.cmake"
    VERBATIM)
list(REMOVE_DUPLICATES _shader_runtime_support)
set_property(TARGET ShaderCompiler APPEND PROPERTY SPARKLE_RUNTIME_SUPPORT_FILES ${_shader_runtime_support})
list(JOIN _shader_runtime_support "\",\n    \"" _shader_compiler_input_names)
configure_file("${CMAKE_CURRENT_LIST_DIR}/ShaderCompilerInputs.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/ShaderCompilerInputs.h" @ONLY)
target_include_directories(ShaderCompiler PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
