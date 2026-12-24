sparkle_prepare_dependency(archive streamline-sdk
        https://github.com/NVIDIA-RTX/Streamline/releases/download/v2.11.1/streamline-sdk-v2.11.1.zip
        0c1d562e59557434cabfb8997157cb8c04fc7d23f077c8bdf5260975b73dfb89)
set(runtime_files sl.interposer.dll sl.common.dll sl.dlss.dll sl.dlss_d.dll sl.pcl.dll sl.reflex.dll
        NvLowLatencyVk.dll nvngx_dlss.dll nvngx_dlssd.dll)
list(TRANSFORM runtime_files PREPEND "${streamline-sdk_SOURCE_DIR}/bin/x64/")
add_library(NVIDIA::Streamline INTERFACE IMPORTED GLOBAL)
set_target_properties(NVIDIA::Streamline PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${streamline-sdk_SOURCE_DIR}/include"
        INTERFACE_LINK_LIBRARIES "${streamline-sdk_SOURCE_DIR}/lib/x64/sl.interposer.lib"
        SPARKLE_STREAMLINE_RUNTIME_FILES "${runtime_files}")
