#pragma once

#include "RHI/Public/Commands/RenderCommandList.h"

#include <cstdint>
#include <string_view>

// Pass-facing draws and dispatches. Each one is numbered with a marker when detailed diagnostics are enabled.
class RenderCommandContext final
{
public:
	explicit RenderCommandContext(RenderCommandList& commandList) noexcept;

	RenderCommandContext(const RenderCommandContext&) = delete;
	RenderCommandContext& operator=(const RenderCommandContext&) = delete;
	RenderCommandContext(RenderCommandContext&&) = delete;
	RenderCommandContext& operator=(RenderCommandContext&&) = delete;

	void DrawIndexedInstanced(std::uint32_t indexCount, std::uint32_t instanceCount);
	void Dispatch(std::uint32_t groupCountX, std::uint32_t groupCountY, std::uint32_t groupCountZ);
	void TraceRays(const TraceRaysDesc& desc);

	RenderCommandList& GetRenderCommandList() const noexcept { return m_commandList; }

private:
	void MarkDispatch(std::string_view name, std::uint32_t width, std::uint32_t height, std::uint32_t depth);

	RenderCommandList& m_commandList;
	bool m_bDetailedMarkers = false;
	std::uint32_t m_drawCount = 0;
	std::uint32_t m_dispatchCount = 0;
};
