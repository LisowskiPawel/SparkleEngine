set(SPARKLE_CLANG_FORMAT_EXECUTABLE "" CACHE FILEPATH "Optional path to the required clang-format 22.1.3 executable")

add_custom_target(
    code_style_check
    COMMAND ${SPARKLE_POWERSHELL_EXECUTABLE}
        -NoProfile
        -ExecutionPolicy Bypass
        -File ${CMAKE_SOURCE_DIR}/CMake/CodeStyle.ps1
        -Mode Check
        -ClangFormatPath "${SPARKLE_CLANG_FORMAT_EXECUTABLE}"
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    USES_TERMINAL
    VERBATIM
)

add_custom_target(
    code_style_format
    COMMAND ${SPARKLE_POWERSHELL_EXECUTABLE}
        -NoProfile
        -ExecutionPolicy Bypass
        -File ${CMAKE_SOURCE_DIR}/CMake/CodeStyle.ps1
        -Mode Format
        -ClangFormatPath "${SPARKLE_CLANG_FORMAT_EXECUTABLE}"
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    USES_TERMINAL
    VERBATIM
)
