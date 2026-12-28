# Adds the D3D12 backend to the RHI module.

include("${SPARKLE_REPOSITORY_ROOT}/ThirdParty/D3DX12/Dependency.cmake")
sparkle_take_module_sources(D3D12_sources d3d12_capture_sources "/Diagnostics/ExternalCapture/.*[.]cpp$")
list(FILTER D3D12_sources EXCLUDE REGEX "/D3D12DebugEvents[.]cpp$")
sparkle_add_rhi_implementation(SparkleRHI_D3D12 STATIC Private/D3D12/D3D12PCH.h ${D3D12_sources})
target_link_libraries(SparkleRHI_D3D12 PRIVATE SparkleCore imgui imgui_d3d12 SparkleD3D12MA
        SparkleD3DX12 d3d12 dxgi d3dcompiler dxguid SparklePlatform SparkleRHIDiagnostics)

set(pix_enabled 0)
if(SPARKLE_RHI_WITH_D3D12_PIX_EVENTS)
    set(pix_enabled "$<NOT:$<CONFIG:ShippingEditor,ShippingGame>>")
    target_sources(SparkleRHI_D3D12 PRIVATE "$<${pix_enabled}:Private/D3D12/Diagnostics/D3D12DebugEvents.cpp>")
    target_link_libraries(SparkleRHI_D3D12 PRIVATE "$<${pix_enabled}:Microsoft::WinPixEventRuntime>")
    target_compile_definitions(SparkleRHI_D3D12 PRIVATE "$<${pix_enabled}:USE_PIX>")
endif ()
set_property(TARGET SparkleRHI_D3D12 PROPERTY SPARKLE_PIX_EVENTS_ENABLED "${pix_enabled}")
target_compile_definitions(SparkleRHI_D3D12 PRIVATE SPARKLE_RHI_WITH_D3D12_PIX_EVENTS=${pix_enabled})
