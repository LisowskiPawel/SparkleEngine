sparkle_declare_git_dependency(cli11 https://github.com/CLIUtils/CLI11.git cbd58a3696887b34c70949aef21a71735a0c2ad5
    REQUIRED_PATHS CMakeLists.txt include/CLI/CLI.hpp include/CLI/App.hpp include/CLI/impl/App_inl.hpp LICENSE)
if(SPARKLE_SOURCE_DEPENDENCY_WORKER)
    return()
endif()
sparkle_add_dependency_subdirectory("${cli11_SOURCE_DIR}" "${cli11_BINARY_DIR}" OFF
        CLI11_BUILD_TESTS CLI11_BUILD_EXAMPLES CLI11_BUILD_DOCS CLI11_INSTALL CLI11_PRECOMPILED CLI11_MODULES CLI11_SINGLE_FILE CLI11_SANITIZERS)
get_directory_property(version DIRECTORY "${cli11_SOURCE_DIR}" DEFINITION PROJECT_VERSION)
if (NOT version STREQUAL "2.7.2")
    message(FATAL_ERROR "CLI11 source version '${version}' differs from its declared identity '2.7.2'.")
endif()
target_compile_definitions(CLI11 INTERFACE CLI11_ENABLE_EXTRA_VALIDATORS=0)
