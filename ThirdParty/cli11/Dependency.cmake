sparkle_prepare_dependency(git cli11 https://github.com/CLIUtils/CLI11.git
        cbd58a3696887b34c70949aef21a71735a0c2ad5)
sparkle_add_dependency_subdirectory(cli11)
target_compile_definitions(CLI11 INTERFACE CLI11_ENABLE_EXTRA_VALIDATORS=0)
