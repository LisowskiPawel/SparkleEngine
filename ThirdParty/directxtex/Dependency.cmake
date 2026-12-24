sparkle_prepare_dependency(git directxtex https://github.com/microsoft/DirectXTex.git
        4feb3e11a020f35b796fc769a74216a555d4f5ef)
sparkle_add_dependency_subdirectory(directxtex
        BUILD_TOOLS BUILD_SAMPLE BUILD_DX11 BUILD_DX12 BC_USE_OPENMP)
