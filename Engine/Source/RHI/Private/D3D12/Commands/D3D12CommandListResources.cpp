// Records D3D12 copies and resource barriers.

#include "D3D12/Commands/D3D12CommandList.h"

#include "D3D12/D3D12TypeConversions.h"
#include "D3D12/D3DX12Includes.h"

void D3D12CommandList::RecordCopy(RhiResourceHandle destination, RhiResourceHandle source) noexcept
{
	m_commandList->CopyResource(D3D12TypeConversions::ToResource(destination), D3D12TypeConversions::ToResource(source));
}

void D3D12CommandList::RecordTextureToBufferCopy(RhiResourceHandle destinationBuffer, RhiResourceHandle sourceTexture, const RhiTextureBufferLayout& layout) noexcept
{
	const D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint{
		.Footprint = {.Format = D3D12TypeConversions::ToDxgiFormat(layout.Format), .Width = layout.Width, .Height = layout.Height, .Depth = 1, .RowPitch = layout.RowPitchInBytes}};
	const CD3DX12_TEXTURE_COPY_LOCATION destination(D3D12TypeConversions::ToResource(destinationBuffer), footprint);
	const CD3DX12_TEXTURE_COPY_LOCATION source(D3D12TypeConversions::ToResource(sourceTexture), 0);
	const D3D12_BOX copiedArea{.right = layout.Width, .bottom = layout.Height, .back = 1};
	m_commandList->CopyTextureRegion(&destination, 0, 0, 0, &source, &copiedArea);
}

void D3D12CommandList::RecordTransition(RhiResourceHandle resource, RhiResourceState before, RhiResourceState after) noexcept
{
	const D3D12_RESOURCE_STATES nativeBefore = ResolveResourceState(before);
	const D3D12_RESOURCE_STATES nativeAfter = ResolveResourceState(after);
	if (nativeBefore != nativeAfter)
	{
		const auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(D3D12TypeConversions::ToResource(resource), nativeBefore, nativeAfter);
		m_commandList->ResourceBarrier(1, &barrier);
	}
}

void D3D12CommandList::RecordUnorderedAccessBarrier(RhiResourceHandle resource) noexcept
{
	const auto barrier = CD3DX12_RESOURCE_BARRIER::UAV(D3D12TypeConversions::ToResource(resource));
	m_commandList->ResourceBarrier(1, &barrier);
}

D3D12_RESOURCE_STATES D3D12CommandList::ResolveResourceState(RhiResourceState state) const noexcept
{
	if (m_queueType == RhiQueueType::Compute && state == RhiResourceState::ShaderResource)
	{
		return D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
	}
	return D3D12TypeConversions::ToResourceStates(state);
}
