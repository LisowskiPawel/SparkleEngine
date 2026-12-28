// Marks regions of a D3D12 command list for PIX and other GPU debuggers.

#pragma once

#include "RHI/Public/Commands/RhiCommandList.h"

#include <d3d12.h>

namespace D3D12DebugEvents
{
	UINT64 ToColor(RhiDiagnosticLabelColor color) noexcept;
	void BeginEvent(ID3D12GraphicsCommandList* commandList, UINT64 color, const char* label) noexcept;
	void EndEvent(ID3D12GraphicsCommandList* commandList) noexcept;
	void SetMarker(ID3D12GraphicsCommandList* commandList, UINT64 color, const char* label) noexcept;
}
