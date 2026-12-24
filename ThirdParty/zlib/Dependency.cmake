sparkle_prepare_dependency(git zlib https://github.com/madler/zlib.git
        99623ef7097352da7993ba614161fd6a311e046e CACHE_BY_REVISION REQUIRED_PATHS CMakeLists.txt zconf.h zlib.h LICENSE)
set(ZLIB_BUILD_STATIC ON)
sparkle_add_dependency_subdirectory("${zlib_SOURCE_DIR}" "${zlib_BINARY_DIR}" EXCLUDE_FROM_ALL OFF
        ZLIB_BUILD_TESTING ZLIB_BUILD_SHARED ZLIB_INSTALL)
