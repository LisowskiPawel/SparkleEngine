set(_sparkle_spdlog_revision 27cb4c76708608465c413f6d0e6b8d99a4d84302)
sparkle_declare_git_dependency(spdlog
    https://github.com/gabime/spdlog.git
    ${_sparkle_spdlog_revision}
    REQUIRED_PATHS CMakeLists.txt include/spdlog/spdlog.h LICENSE include/spdlog/fmt/bundled/core.h include/spdlog/fmt/bundled/fmt.license.rst)

if(SPARKLE_SOURCE_DEPENDENCY_WORKER)
    return()
endif()

set(BUILD_SHARED_LIBS OFF)
sparkle_add_dependency_subdirectory(${spdlog_SOURCE_DIR} ${spdlog_BINARY_DIR} OFF
        SPDLOG_INSTALL SPDLOG_BUILD_SHARED SPDLOG_BUILD_ALL SPDLOG_BUILD_EXAMPLE
        SPDLOG_BUILD_EXAMPLE_HO SPDLOG_BUILD_TESTS SPDLOG_BUILD_TESTS_HO SPDLOG_BUILD_BENCH
        SPDLOG_FMT_EXTERNAL SPDLOG_FMT_EXTERNAL_HO SPDLOG_USE_STD_FORMAT)
target_compile_definitions(spdlog PUBLIC FMT_CONSTEVAL=constexpr)
