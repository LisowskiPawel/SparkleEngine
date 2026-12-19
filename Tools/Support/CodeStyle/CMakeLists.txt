set(SPARKLE_CLANG_FORMAT_EXECUTABLE "" CACHE FILEPATH "Optional path to clang-format 22.1.3")

foreach (mode IN ITEMS Check Format)
    string(TOLOWER "${mode}" action)
    add_custom_target(code_style_${action}
            COMMAND "${SPARKLE_POWERSHELL_EXECUTABLE}" -NoProfile -ExecutionPolicy Bypass
            -File "${CMAKE_CURRENT_SOURCE_DIR}/CodeStyle.ps1"
            -Mode "${mode}" -ClangFormatPath "${SPARKLE_CLANG_FORMAT_EXECUTABLE}"
            WORKING_DIRECTORY "${SPARKLE_REPOSITORY_ROOT}"
            USES_TERMINAL
            VERBATIM)
endforeach ()
