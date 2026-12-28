// Writes the D3D12 descriptor that a resource view description asks for.

#include "D3D12/Descriptors/D3D12ResourceViews.h"

#include "D3D12/D3D12TypeConversions.h"
#include "RHI/Public/Resources/RhiResourceView.h"

static D3D12_SHADER_RESOURCE_VIEW_DESC DescribeTextureSrv(const RhiResourceViewDesc& desc) noexcept
{
	const RhiTextureViewRange& range = desc.Texture;

	D3D12_SHADER_RESOURCE_VIEW_DESC viewDesc{
		.Format = D3D12TypeConversions::ToDxgiShaderResourceViewFormat(desc.Format),
		.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D,
		.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING,
		.Texture2D = {.MostDetailedMip = range.MostDetailedMip, .MipLevels = range.MipCount}};

	const bool bIsTextureCube = desc.TextureDimension == RhiTextureDimension::TextureCube;
	if (bIsTextureCube)
	{
		viewDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBE;
		viewDesc.TextureCube = {.MostDetailedMip = range.MostDetailedMip, .MipLevels = range.MipCount};
	}
	else
	{
		const bool bArraySizeAboveLimit = range.ArraySize > 1;
		if (bArraySizeAboveLimit)
		{
			viewDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
			viewDesc.Texture2DArray = {.MostDetailedMip = range.MostDetailedMip, .MipLevels = range.MipCount, .FirstArraySlice = range.FirstArraySlice, .ArraySize = range.ArraySize};
		}
	}

	return viewDesc;
}

// A buffer view without a stride is a raw view, which addresses 32-bit words.
static UINT GetBufferElementSize(const RhiBufferViewRange& range) noexcept
{
	const auto bufferElementSize = range.StrideInBytes > 0 ? range.StrideInBytes : sizeof(std::uint32_t);
	return bufferElementSize;
}

static D3D12_SHADER_RESOURCE_VIEW_DESC DescribeBufferSrv(const RhiBufferViewRange& range) noexcept
{
	const UINT elementSize = GetBufferElementSize(range);
	const bool bRaw = range.StrideInBytes == 0;
	D3D12_SHADER_RESOURCE_VIEW_DESC describeBufferSrv = {
		.Format = bRaw ? DXGI_FORMAT_R32_TYPELESS : DXGI_FORMAT_UNKNOWN,
		.ViewDimension = D3D12_SRV_DIMENSION_BUFFER,
		.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING,
		.Buffer = {
			.FirstElement = range.OffsetInBytes / elementSize,
			.NumElements = static_cast<UINT>(range.SizeInBytes / elementSize),
			.StructureByteStride = range.StrideInBytes,
			.Flags = bRaw ? D3D12_BUFFER_SRV_FLAG_RAW : D3D12_BUFFER_SRV_FLAG_NONE}};
	return describeBufferSrv;
}

static D3D12_UNORDERED_ACCESS_VIEW_DESC DescribeBufferUav(const RhiBufferViewRange& range) noexcept
{
	const UINT elementSize = GetBufferElementSize(range);
	const bool bRaw = range.StrideInBytes == 0;
	D3D12_UNORDERED_ACCESS_VIEW_DESC describeBufferUav = {
		.Format = bRaw ? DXGI_FORMAT_R32_TYPELESS : DXGI_FORMAT_UNKNOWN,
		.ViewDimension = D3D12_UAV_DIMENSION_BUFFER,
		.Buffer = {
			.FirstElement = range.OffsetInBytes / elementSize,
			.NumElements = static_cast<UINT>(range.SizeInBytes / elementSize),
			.StructureByteStride = range.StrideInBytes,
			.Flags = bRaw ? D3D12_BUFFER_UAV_FLAG_RAW : D3D12_BUFFER_UAV_FLAG_NONE}};
	return describeBufferUav;
}

D3D12_DESCRIPTOR_HEAP_TYPE GetD3D12ViewHeapType(const RhiResourceViewDesc& desc) noexcept
{
	switch (desc.Kind)
	{
		case RhiResourceViewKind::RenderTarget:
			return D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
		case RhiResourceViewKind::DepthStencil:
			return D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
		default:
			return D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
	}
}

void WriteD3D12ResourceView(ID3D12Device& device, const RhiResourceViewDesc& desc, D3D12_CPU_DESCRIPTOR_HANDLE destination) noexcept
{
	ID3D12Resource* const resource = D3D12TypeConversions::ToResource(desc.Resource);
	switch (desc.Kind)
	{
		case RhiResourceViewKind::RenderTarget:
		{
			const D3D12_RENDER_TARGET_VIEW_DESC viewDesc{.Format = D3D12TypeConversions::ToDxgiFormat(desc.Format), .ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D};
			device.CreateRenderTargetView(resource, &viewDesc, destination);
			break;
		}

		case RhiResourceViewKind::DepthStencil:
		{
			const D3D12_DEPTH_STENCIL_VIEW_DESC viewDesc{.Format = D3D12TypeConversions::ToDxgiFormat(desc.Format), .ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D};
			device.CreateDepthStencilView(resource, &viewDesc, destination);
			break;
		}

		case RhiResourceViewKind::TextureShaderResource:
		{
			const D3D12_SHADER_RESOURCE_VIEW_DESC viewDesc = DescribeTextureSrv(desc);
			device.CreateShaderResourceView(resource, &viewDesc, destination);
			break;
		}

		case RhiResourceViewKind::TextureUnorderedAccess:
		{
			const D3D12_UNORDERED_ACCESS_VIEW_DESC viewDesc{
				.Format = D3D12TypeConversions::ToDxgiFormat(desc.Format),
				.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D,
				.Texture2D = {.MipSlice = desc.Texture.MostDetailedMip}};
			device.CreateUnorderedAccessView(resource, nullptr, &viewDesc, destination);
			break;
		}

		case RhiResourceViewKind::BufferShaderResource:
		{
			const D3D12_SHADER_RESOURCE_VIEW_DESC viewDesc = DescribeBufferSrv(desc.Buffer);
			device.CreateShaderResourceView(resource, &viewDesc, destination);
			break;
		}

		case RhiResourceViewKind::BufferUnorderedAccess:
		{
			const D3D12_UNORDERED_ACCESS_VIEW_DESC viewDesc = DescribeBufferUav(desc.Buffer);
			device.CreateUnorderedAccessView(resource, nullptr, &viewDesc, destination);
			break;
		}
	}
}
