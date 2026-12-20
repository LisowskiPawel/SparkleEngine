sparkle_declare_git_dependency(spirv_reflect https://github.com/KhronosGroup/SPIRV-Reflect.git
        b4dc70d8e6ac30c719a2d05b8ad05e1d277c92b4 REQUIRED_PATHS spirv_reflect.c spirv_reflect.h include/spirv/unified1/spirv.h LICENSE)
if(SPARKLE_SOURCE_DEPENDENCY_WORKER)
    return()
endif()
sparkle_add_vendor_library(spirv_reflect "${spirv_reflect_SOURCE_DIR}" "${spirv_reflect_SOURCE_DIR}/spirv_reflect.c")
target_include_directories(spirv_reflect SYSTEM PUBLIC "${spirv_reflect_SOURCE_DIR}/include")
