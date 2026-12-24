sparkle_prepare_dependency(git nlohmann_json
    https://github.com/nlohmann/json.git
        d732d616badc771ab1e85876b3a9eb8191fdf4c0
    REQUIRED_PATHS CMakeLists.txt include/nlohmann/json.hpp include/nlohmann/json_fwd.hpp LICENSE.MIT
        include/nlohmann/thirdparty/hedley/hedley.hpp LICENSES/CC0-1.0.txt
        include/nlohmann/detail/conversions/to_chars.hpp include/nlohmann/detail/conversions/zmij.hpp)


sparkle_add_dependency_subdirectory("${nlohmann_json_SOURCE_DIR}" "${nlohmann_json_BINARY_DIR}" OFF
        JSON_BuildTests JSON_Install JSON_CI JSON_ImplicitConversions JSON_Diagnostics JSON_Diagnostic_Positions JSON_LegacyDiscardedValueComparison)
