sparkle_prepare_dependency(git spdlog https://github.com/gabime/spdlog.git
        27cb4c76708608465c413f6d0e6b8d99a4d84302)
sparkle_add_dependency_subdirectory(spdlog)
target_compile_definitions(spdlog PUBLIC FMT_CONSTEVAL=constexpr)
