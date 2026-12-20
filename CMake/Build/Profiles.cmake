set(CMAKE_CONFIGURATION_TYPES DevelopmentEditor DevelopmentGame DebugEditor DebugGame ShippingEditor ShippingGame
        CACHE STRING "Sparkle build profiles" FORCE)

# Editor and Game share compiler, linker and SDK policy for their build state.
foreach (config IN LISTS CMAKE_CONFIGURATION_TYPES)
    set(compile "/O2 /Ob2 /Zi /DNDEBUG")
    set(link "/DEBUG:FULL /INCREMENTAL:NO /OPT:REF /OPT:ICF")
    set(imports "Release;")
    if (config MATCHES "^Debug")
        set(compile "/Od /Ob0 /Zi /RTC1")
        set(link "/DEBUG:FULL")
        set(imports "Debug;Release;")
    elseif (config MATCHES "^Development")
        set(imports "RelWithDebInfo;Release;")
    endif ()
    string(TOUPPER "${config}" upper)
    set(CMAKE_MAP_IMPORTED_CONFIG_${upper} "${imports}")
    foreach (language IN ITEMS C CXX)
        set(CMAKE_${language}_FLAGS_${upper} "${compile}" CACHE STRING "${config} compiler flags" FORCE)
    endforeach ()
    foreach (kind IN ITEMS EXE SHARED MODULE)
        set(CMAKE_${kind}_LINKER_FLAGS_${upper} "${link}" CACHE STRING "${config} linker flags" FORCE)
    endforeach ()
    set(CMAKE_STATIC_LINKER_FLAGS_${upper} "" CACHE STRING "${config} static linker flags" FORCE)
endforeach()

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:DebugEditor,DebugGame>:Debug>DLL")

set(SPARKLE_NATIVE_COMPILE_DEFINITIONS
    "SPARKLE_BUILD_DEBUG=$<CONFIG:DebugEditor,DebugGame>"
    "SPARKLE_BUILD_DEVELOPMENT=$<CONFIG:DevelopmentEditor,DevelopmentGame>"
    "SPARKLE_BUILD_SHIPPING=$<CONFIG:ShippingEditor,ShippingGame>"
    "SPARKLE_TARGET_EDITOR=$<CONFIG:DebugEditor,DevelopmentEditor,ShippingEditor>"
    "SPARKLE_TARGET_GAME=$<CONFIG:DebugGame,DevelopmentGame,ShippingGame>"
)
