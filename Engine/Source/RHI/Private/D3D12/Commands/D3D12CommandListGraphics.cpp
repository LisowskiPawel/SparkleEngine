// Records D3D12 raster passes, draws and dispatches.

#include "D3D12/Commands/D3D12CommandList.h"

#include "D3D12/D3D12TypeConversions.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"

#include <array>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_d3d12CommandListLogger, "RHI.D3D12.CommandList");

void D3D12CommandList::RecordVertexBuffer(const RhiVertexBufferView& view) noexcept
{
	const auto address = ResolveBufferAddress(view.Resource);
	const D3D12_VERTEX_BUFFER_VIEW nativeView{.BufferLocation = address, .SizeInBytes = view.SizeInBytes, .StrideInBytes = view.StrideInBytes};
	m_commandList->IASetVertexBuffers(0, 1, &nativeView);
}

void D3D12CommandList::RecordIndexBuffer(const RhiIndexBufferView& view) noexcept
{
	const auto address = ResolveBufferAddress(view.Resource);
	const D3D12_INDEX_BUFFER_VIEW nativeView{.BufferLocation = address, .SizeInBytes = view.SizeInBytes, .Format = D3D12TypeConversions::ToIndexFormat(view.Format)};
	m_commandList->IASetIndexBuffer(&nativeView);
}

void D3D12CommandList::BeginRasterPass(std::span<const RhiRasterColorAttachment> colors, const RhiRasterDepthStencilAttachment& depthStencil) noexcept
{
	std::array<D3D12_CPU_DESCRIPTOR_HANDLE, D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT> targets;
	const bool bColorsSizeAboveLimit = colors.size() > targets.size();
	if (bColorsSizeAboveLimit)
	{
		Diagnostics::Fatal(g_d3d12CommandListLogger, __FILE__, __LINE__, "D3D12 raster pass exceeds the color attachment limit.");
	}

	for (std::size_t index = 0; index < colors.size(); ++index)
	{
		targets[index] = D3D12TypeConversions::ToCpuDescriptor(colors[index].View);
	}

	const auto depthView = D3D12TypeConversions::ToCpuDescriptor(depthStencil.View);
	auto* const targetsData = targets.data();
	m_commandList->OMSetRenderTargets(static_cast<UINT>(colors.size()), targetsData, FALSE, depthStencil.View ? &depthView : nullptr);

	for (std::size_t index = 0; index < colors.size(); ++index)
	{
		{
			const auto& clear = colors[index].Clear;
			const bool bHasClear = static_cast<bool>(clear);
			if (bHasClear)
			{
				auto* const clearData = clear->data();
				m_commandList->ClearRenderTargetView(targets[index], clearData, 0, nullptr);
			}
		}
	}

	const bool bHasClearDepth = static_cast<bool>(depthStencil.ClearDepth);
	if (bHasClearDepth)
	{
		m_commandList->ClearDepthStencilView(depthView, D3D12_CLEAR_FLAG_DEPTH, *depthStencil.ClearDepth, 0, 0, nullptr);
	}
}

void D3D12CommandList::EndRasterPass() noexcept
{
}

void D3D12CommandList::SetViewport(const RhiViewport& viewport) noexcept
{
	const D3D12_VIEWPORT
		nativeViewport{.TopLeftX = viewport.X, .TopLeftY = viewport.Y, .Width = viewport.Width, .Height = viewport.Height, .MinDepth = viewport.MinDepth, .MaxDepth = viewport.MaxDepth};

	m_commandList->RSSetViewports(1, &nativeViewport);
}

void D3D12CommandList::SetScissorRect(const RhiRect& rect) noexcept
{
	const D3D12_RECT nativeRect{.left = rect.Left, .top = rect.Top, .right = rect.Right, .bottom = rect.Bottom};
	m_commandList->RSSetScissorRects(1, &nativeRect);
}

void D3D12CommandList::DrawIndexedInstanced(
	std::uint32_t indexCountPerInstance,
	std::uint32_t instanceCount,
	std::uint32_t startIndexLocation,
	std::int32_t baseVertexLocation,
	std::uint32_t startInstanceLocation) noexcept
{
	m_commandList->DrawIndexedInstanced(indexCountPerInstance, instanceCount, startIndexLocation, baseVertexLocation, startInstanceLocation);
}

void D3D12CommandList::Dispatch(std::uint32_t groupCountX, std::uint32_t groupCountY, std::uint32_t groupCountZ) noexcept
{
	m_commandList->Dispatch(groupCountX, groupCountY, groupCountZ);
}
