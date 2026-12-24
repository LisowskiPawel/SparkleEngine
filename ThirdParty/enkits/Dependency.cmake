sparkle_prepare_dependency(git enkits https://github.com/dougbinks/enkiTS.git
        0289cf6ffce86697e1f46cb4eeca1c946bffec71)
set(ENKITS_BUILD_SHARED ON)
sparkle_add_dependency_subdirectory(enkits
        ENKITS_BUILD_C_INTERFACE ENKITS_BUILD_EXAMPLES)
