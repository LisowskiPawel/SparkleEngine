set(version "1.0.240308001")
set(archive "winpixeventruntime.${version}.nupkg")
set(root "${SPARKLE_SOURCE_CACHE_ROOT}/winpixeventruntime-src")
sparkle_ensure_archive_dependency("https://api.nuget.org/v3-flatcontainer/winpixeventruntime/${version}/${archive}"
        "${archive}" winpixeventruntime-src 726acc93d6968e2146261a1e415521747d50ad69894c2b42b5d0d4c29fd66ec4
        Include/WinPixEventRuntime/pix3.h bin/x64/WinPixEventRuntime.lib bin/x64/WinPixEventRuntime.dll license.txt)
if(SPARKLE_SOURCE_DEPENDENCY_WORKER)
    return()
endif()
add_library(Microsoft::WinPixEventRuntime SHARED IMPORTED GLOBAL)
set_target_properties(Microsoft::WinPixEventRuntime PROPERTIES
        IMPORTED_IMPLIB "${root}/bin/x64/WinPixEventRuntime.lib"
        IMPORTED_LOCATION "${root}/bin/x64/WinPixEventRuntime.dll"
        INTERFACE_INCLUDE_DIRECTORIES "${root}/Include/WinPixEventRuntime"
        SPARKLE_LICENSE_FILE "${root}/license.txt")
