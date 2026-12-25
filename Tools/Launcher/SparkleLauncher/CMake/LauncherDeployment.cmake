# Stages the files the Launcher needs beside its executable to run outside the build tree.

sparkle_stage_runtime_files(SparkleLauncher Visuals FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Visuals/showcase-hero.png|Visuals/showcase-hero.png")
get_target_property(qmake Qt6::qmake IMPORTED_LOCATION)
cmake_path(GET qmake PARENT_PATH qt_bin)
unset(windeployqt CACHE)
find_program(windeployqt NAMES windeployqt windeployqt6 HINTS "${qt_bin}" REQUIRED NO_DEFAULT_PATH NO_CACHE)

get_target_property(qt_configurations Qt6::Widgets IMPORTED_CONFIGURATIONS)
foreach (configuration IN LISTS qt_configurations)
    get_target_property(widgets Qt6::Widgets IMPORTED_LOCATION_${configuration})
    execute_process(COMMAND "${windeployqt}" --verbose 0 --dry-run --list mapping --no-patchqt --no-compiler-runtime
            --no-system-d3d-compiler --no-system-dxc-compiler --no-opengl-sw
            --dir "${CMAKE_CURRENT_BINARY_DIR}/qt-discovery" "${widgets}"
            OUTPUT_VARIABLE mapping COMMAND_ERROR_IS_FATAL ANY)
    # Mapping lines contain two quoted paths. Qt also writes diagnostics to stdout.
    string(REGEX MATCHALL "\"[^\"\r\n]+\" \"[^\"\r\n]+\"" files "${mapping}")
    if (NOT files)
        message(FATAL_ERROR "No Qt runtime files found for '${widgets}': ${mapping}")
    endif ()
    list(TRANSFORM files REPLACE "^\"([^\"]+)\" \"([^\"]+)\"$" "\\1|\\2")
    string(REPLACE "\\" "/" files "${files}")
    string(REPLACE "," "$<COMMA>" match_path "${widgets}")
    list(APPEND qt_files "$<$<STREQUAL:$<TARGET_FILE:Qt6::Widgets>,${match_path}>:${widgets};${files}>")
endforeach ()
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated/qt.conf"
        CONTENT "[Paths]\nPrefix=.\nPlugins=.\nTranslations=translations\n" @ONLY)
sparkle_stage_runtime_files(SparkleLauncher Qt FILES ${qt_files} "${CMAKE_CURRENT_BINARY_DIR}/generated/qt.conf")
