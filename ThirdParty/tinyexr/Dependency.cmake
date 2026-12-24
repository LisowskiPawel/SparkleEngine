sparkle_prepare_dependency(git tinyexr https://github.com/syoyo/tinyexr.git
        6e8cac308cdf4d717078f3f37c4aa39bf3b356b4 REQUIRED_PATHS tinyexr.h)
sparkle_add_vendor_library(tinyexr "${tinyexr_SOURCE_DIR}" "${CMAKE_CURRENT_LIST_DIR}/Bindings/TinyExrImplementation.cpp")
target_compile_definitions(tinyexr PUBLIC TINYEXR_USE_MINIZ=0 TINYEXR_USE_ZFP=0)
target_link_libraries(tinyexr PRIVATE ZLIB::ZLIBSTATIC)
