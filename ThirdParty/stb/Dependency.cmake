sparkle_declare_git_dependency(stb https://github.com/nothings/stb.git
        2c980bb59875b0d32144a71867fbdebb2f77cd20 REQUIRED_PATHS stb_image.h LICENSE)
if(SPARKLE_SOURCE_DEPENDENCY_WORKER)
    return()
endif()
sparkle_add_vendor_library(stb "${stb_SOURCE_DIR}" "${CMAKE_CURRENT_LIST_DIR}/Bindings/StbImageImplementation.cpp")
