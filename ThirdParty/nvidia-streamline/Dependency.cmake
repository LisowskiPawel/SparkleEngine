set(version "2.11.1")
set(archive "streamline-sdk-v${version}.zip")
set(root "${SPARKLE_SOURCE_CACHE_ROOT}/streamline-sdk-src")
set(runtime_files sl.interposer.dll sl.common.dll sl.dlss.dll sl.dlss_d.dll sl.pcl.dll sl.reflex.dll
        NvLowLatencyVk.dll nvngx_dlss.dll nvngx_dlssd.dll)
list(TRANSFORM runtime_files PREPEND "bin/x64/")
sparkle_ensure_archive_dependency("https://github.com/NVIDIA-RTX/Streamline/releases/download/v${version}/${archive}"
        "${archive}" streamline-sdk-src 0c1d562e59557434cabfb8997157cb8c04fc7d23f077c8bdf5260975b73dfb89
        include/sl.h lib/x64/sl.interposer.lib ${runtime_files}
        license.txt 3rd-party-licenses.md bin/x64/nis.license.txt bin/x64/nvngx_dlss.license.txt bin/x64/reflex.license.txt)
if(SPARKLE_SOURCE_DEPENDENCY_WORKER)
    return()
endif()
list(TRANSFORM runtime_files PREPEND "${root}/")
add_library(NVIDIA::Streamline INTERFACE IMPORTED GLOBAL)
set_target_properties(NVIDIA::Streamline PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${root}/include"
        INTERFACE_LINK_LIBRARIES "${root}/lib/x64/sl.interposer.lib"
        SPARKLE_STREAMLINE_RUNTIME_FILES "${runtime_files}")
