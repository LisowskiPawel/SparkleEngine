# The historical vendor header is byte-pinned separately from Sparkle's wrapper.
sparkle_require_dependency_files("${CMAKE_CURRENT_LIST_DIR}" Include/d3dx12.h LICENSE.txt README.md)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/Include/d3dx12.h")
sparkle_verify_pinned_file("${CMAKE_CURRENT_LIST_DIR}/Include/d3dx12.h" bc48e96fe3995e8181a5ecd1cab5840b095dba58044523abacbacb52fd7ead2b)
add_library(SparkleD3DX12 INTERFACE)
target_include_directories(SparkleD3DX12 SYSTEM INTERFACE "${CMAKE_CURRENT_LIST_DIR}/Include")
set_target_properties(SparkleD3DX12 PROPERTIES FOLDER "ThirdParty/D3DX12")
