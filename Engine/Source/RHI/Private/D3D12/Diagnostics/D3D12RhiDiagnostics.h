#pragma once

#include <memory>
#include <cstdint>

class D3D12Rhi;
class RhiDiagnostics;

std::unique_ptr<RhiDiagnostics> CreateD3D12RhiDiagnostics(D3D12Rhi& rhi, std::uint32_t maximumFramesInFlight);
