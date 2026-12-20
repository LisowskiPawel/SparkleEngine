sparkle_declare_git_dependency(sparkle_d3d12ma https://github.com/GPUOpen-LibrariesAndSDKs/D3D12MemoryAllocator.git
        0fa62ed3a0a69b73230a8ec1faa752d4061c8dc8 REQUIRED_PATHS src/D3D12MemAlloc.cpp include/D3D12MemAlloc.h LICENSE.txt NOTICES.txt)
if(SPARKLE_SOURCE_DEPENDENCY_WORKER)
    return()
endif()
sparkle_add_vendor_library(SparkleD3D12MA "${sparkle_d3d12ma_SOURCE_DIR}/include" "${sparkle_d3d12ma_SOURCE_DIR}/src/D3D12MemAlloc.cpp")
target_compile_features(SparkleD3D12MA PUBLIC cxx_std_14)
target_link_libraries(SparkleD3D12MA PUBLIC d3d12 dxgi dxguid)
