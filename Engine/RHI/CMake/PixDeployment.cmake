# PIX is private to the RHI DLL, so include its runtime and notice explicitly.
function(sparkle_stage_rhi_linked_runtime product)
    set(files)
    if (TARGET Microsoft::WinPixEventRuntime)
        get_target_property(pix_events SparkleRHI_D3D12 SPARKLE_PIX_EVENTS_ENABLED)
        get_target_property(pix_license Microsoft::WinPixEventRuntime SPARKLE_LICENSE_FILE)
        set(files "$<${pix_events}:$<TARGET_FILE:Microsoft::WinPixEventRuntime>;${pix_license}|WinPixEventRuntime-LICENSE.txt>")
    endif ()
    sparkle_stage_linked_runtime(${product} FILES "${files}"
            MANAGED_FILES WinPixEventRuntime.dll WinPixEventRuntime-LICENSE.txt)
endfunction()
