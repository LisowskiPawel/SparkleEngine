sparkle_prepare_dependency(git mikktspace https://github.com/mmikk/MikkTSpace.git
        3e895b49d05ea07e4c2133156cfa94369e19e409 REQUIRED_PATHS mikktspace.c mikktspace.h)
sparkle_add_vendor_library(mikktspace "${mikktspace_SOURCE_DIR}" "${mikktspace_SOURCE_DIR}/mikktspace.c")
