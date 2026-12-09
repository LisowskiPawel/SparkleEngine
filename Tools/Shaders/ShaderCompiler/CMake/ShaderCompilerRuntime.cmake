set_property(TARGET ShaderMake PROPERTY EXCLUDE_FROM_ALL "$<CONFIG:DevelopmentGame,DebugGame,ShippingGame>")

# Keep linked SDK DLLs in the compiler identity. Linked staging owns their copies.
set(_shader_sdk_files
    "${DXC_TOOL_EXECUTABLE}" "${DXC_RUNTIME_LIBRARY}"
    "${SPIRV_TOOLS_RUNTIME_LIBRARY}")
sparkle_stage_runtime_files(ShaderCompiler Toolchain
    FILES "$<TARGET_FILE:ShaderMake>|ShaderMake.exe" "${DXC_TOOL_EXECUTABLE}"
    DEPENDS ShaderMake)

set(_shader_runtime_support ShaderMake.exe)
foreach(_support IN LISTS _shader_sdk_files)
    get_filename_component(_name "${_support}" NAME)
    list(APPEND _shader_runtime_support "${_name}")
endforeach()
list(JOIN _shader_runtime_support "\",\n    \"" _shader_compiler_input_names)
configure_file("${CMAKE_CURRENT_LIST_DIR}/ShaderCompilerInputs.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/ShaderCompilerInputs.h" @ONLY)
target_include_directories(ShaderCompiler PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
