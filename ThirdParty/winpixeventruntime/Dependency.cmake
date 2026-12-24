sparkle_prepare_dependency(archive winpixeventruntime
        https://api.nuget.org/v3-flatcontainer/winpixeventruntime/1.0.240308001/winpixeventruntime.1.0.240308001.nupkg
        726acc93d6968e2146261a1e415521747d50ad69894c2b42b5d0d4c29fd66ec4)
add_library(Microsoft::WinPixEventRuntime SHARED IMPORTED GLOBAL)
set_target_properties(Microsoft::WinPixEventRuntime PROPERTIES
        IMPORTED_IMPLIB "${winpixeventruntime_SOURCE_DIR}/bin/x64/WinPixEventRuntime.lib"
        IMPORTED_LOCATION "${winpixeventruntime_SOURCE_DIR}/bin/x64/WinPixEventRuntime.dll"
        INTERFACE_INCLUDE_DIRECTORIES "${winpixeventruntime_SOURCE_DIR}/Include/WinPixEventRuntime"
        SPARKLE_LICENSE_FILE "${winpixeventruntime_SOURCE_DIR}/license.txt")
