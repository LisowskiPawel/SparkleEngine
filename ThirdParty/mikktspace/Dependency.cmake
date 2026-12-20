sparkle_declare_git_dependency(mikktspace https://github.com/mmikk/MikkTSpace.git
        3e895b49d05ea07e4c2133156cfa94369e19e409 REQUIRED_PATHS mikktspace.c mikktspace.h)
if(SPARKLE_SOURCE_DEPENDENCY_WORKER)
    return()
endif()
sparkle_add_vendor_library(mikktspace "${mikktspace_SOURCE_DIR}" "${mikktspace_SOURCE_DIR}/mikktspace.c")
