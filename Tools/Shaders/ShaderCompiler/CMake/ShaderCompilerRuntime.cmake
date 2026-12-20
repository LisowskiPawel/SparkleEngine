set_property(TARGET ShaderMake PROPERTY EXCLUDE_FROM_ALL "$<CONFIG:DevelopmentGame,DebugGame,ShippingGame>")
sparkle_stage_runtime_files(ShaderCompiler Toolchain FILES "$<TARGET_FILE:ShaderMake>|ShaderMake.exe" "${DXC_TOOL_EXECUTABLE}"
    DEPENDS ShaderMake)

# The identity follows the linked SDK imports, whose copies belong to linked staging.
get_target_property(dxc_library Dxc::Dxc IMPORTED_LOCATION)
get_target_property(spirv_library SPIRVTools::SPIRVTools IMPORTED_LOCATION)
set(input_names ShaderMake.exe)
foreach (input IN ITEMS "${DXC_TOOL_EXECUTABLE}" "${dxc_library}" "${spirv_library}")
    cmake_path(GET input FILENAME name)
    list(APPEND input_names "${name}")
endforeach()
list(JOIN input_names "\",\n    \"" _shader_compiler_input_names)
configure_file("${CMAKE_CURRENT_LIST_DIR}/ShaderCompilerInputs.h.in" "${CMAKE_CURRENT_BINARY_DIR}/generated/ShaderCompilerInputs.h" @ONLY)
target_include_directories(ShaderCompiler PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
