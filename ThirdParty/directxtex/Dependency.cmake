set(SPARKLE_DIRECTXTEX_REVISION 4feb3e11a020f35b796fc769a74216a555d4f5ef)

sparkle_declare_git_dependency(directxtex
    https://github.com/microsoft/DirectXTex.git
    ${SPARKLE_DIRECTXTEX_REVISION}
    REQUIRED_PATHS CMakeLists.txt DirectXTex/DirectXTex.h DirectXTex/DirectXTexDDS.cpp DirectXTex/DirectXTexMipmaps.cpp DirectXTex/DirectXTexCompress.cpp LICENSE)

if(SPARKLE_SOURCE_DEPENDENCY_WORKER)
    return()
endif()
# Keep upstream's generic options local to this dependency composition.
set(BUILD_SHARED_LIBS OFF)
sparkle_add_dependency_subdirectory(${directxtex_SOURCE_DIR} ${directxtex_BINARY_DIR} EXCLUDE_FROM_ALL OFF
        BUILD_TOOLS BUILD_SAMPLE BUILD_DX11 BUILD_DX12
        BC_USE_OPENMP ENABLE_OPENEXR_SUPPORT ENABLE_LIBJPEG_SUPPORT ENABLE_LIBPNG_SUPPORT)
