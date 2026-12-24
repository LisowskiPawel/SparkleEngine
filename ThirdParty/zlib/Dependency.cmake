sparkle_prepare_dependency(git zlib https://github.com/madler/zlib.git
        99623ef7097352da7993ba614161fd6a311e046e CACHE_BY_REVISION)
sparkle_add_dependency_subdirectory(zlib ZLIB_BUILD_TESTING ZLIB_BUILD_SHARED ZLIB_INSTALL)
