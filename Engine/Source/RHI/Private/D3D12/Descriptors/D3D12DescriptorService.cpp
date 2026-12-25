#include "D3D12/Descriptors/D3D12DescriptorService.h"

#include "D3D12/D3D12TypeConversions.h"
#include "D3D12/Commands/D3D12CommandList.h"
#include "D3D12/Descriptors/D3D12DescriptorHeaps.h"
#include "D3D12/Device/D3D12Device.h"
#include "Validation/RhiValidation.h"

#include <d3d12.h>

D3D12DescriptorService::D3D12DescriptorService(D3D12Device& device, D3D12DescriptorHeaps& descriptorHeapManager, const RhiCapabilities& capabilities) noexcept :
	RhiDescriptorService(capabilities),
	m_device(device),
	m_descriptorHeaps(descriptorHeapManager)
{
}

D3D12DescriptorService::~D3D12DescriptorService() noexcept
{
	ReleaseAllDescriptors();
}

void D3D12DescriptorService::BeginFrame(std::uint32_t frameIndex) noexcept
{
	if (frameIndex >= m_retiredShaderVisibleDescriptors.size())
	{
		return;
	}

	auto& uiDescriptors = m_retiredShaderVisibleDescriptors[frameIndex];
	auto& shaderResources = m_descriptorHeaps.GetHeap(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
	for (const auto cpu : uiDescriptors)
	{
		shaderResources.Free(cpu);
	}
	uiDescriptors.clear();

	for (const auto index : m_descriptorTableSlots.GetRetired(frameIndex))
	{
		DestroyDescriptorTable(m_descriptorTableRecords[index]);
	}
	for (const auto index : m_resourceViewSlots.GetRetired(frameIndex))
	{
		DestroyResourceView(m_resourceViewRecords[index]);
	}
	m_descriptorTableSlots.BeginFrame(frameIndex);
	m_resourceViewSlots.BeginFrame(frameIndex);
	m_currentFrameIndex = frameIndex;
}

ID3D12DescriptorHeap* D3D12DescriptorService::GetShaderResourceDescriptorHeap() const noexcept
{
	return m_descriptorHeaps.GetHeap(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV).GetNativeHeap();
}

void D3D12DescriptorService::BindGlobalDescriptorState(RhiCommandList& commandList) const noexcept
{
	if (commandList.GetBackendApi() == RhiBackendApi::D3D12)
	{
		m_descriptorHeaps.BindGlobalDescriptorState(static_cast<D3D12CommandList&>(commandList));
	}
}

D3D12DescriptorHandle D3D12DescriptorService::AllocateShaderVisibleDescriptor()
{
	return m_descriptorHeaps.GetHeap(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV).Allocate();
}

void D3D12DescriptorService::RetireShaderVisibleDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE cpu) noexcept
{
	if (cpu.ptr != 0)
	{
		m_retiredShaderVisibleDescriptors[m_currentFrameIndex].push_back(cpu);
	}
}

RhiDescriptorTableHandle D3D12DescriptorService::CreateDescriptorTable(std::span<const RhiResourceViewHandle> views)
{
	const auto index = m_descriptorTableSlots.PrepareAllocation();
	if (index == RhiDescriptorSlots::InvalidIndex)
	{
		return {};
	}
	if (index == m_descriptorTableRecords.size())
	{
		m_descriptorTableRecords.emplace_back();
	}

	const auto count = static_cast<std::uint32_t>(views.size());
	auto& allocator = m_descriptorHeaps.GetHeap(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
	const auto allocation = allocator.Allocate(count);
	for (std::uint32_t slot = 0; slot < count; ++slot)
	{
		const auto* view = FindResourceViewRecord(views[slot]);
		if (view == nullptr || !view->CopySource.IsValid())
		{
			allocator.Free(allocation, count);
			return {};
		}
		m_device.GetNativeDevice()->CopyDescriptorsSimple(1, allocation.GetCPU(slot), view->CopySource.GetCPU(), D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
	}
	m_descriptorTableRecords[index] = {.DescriptorCount = count, .NativeHandle = allocation};
	return RhiDescriptorTableHandle{m_descriptorTableSlots.Activate(index)};
}

D3D12_GPU_DESCRIPTOR_HANDLE D3D12DescriptorService::GetDescriptorTableGpuHandle(RhiDescriptorTableHandle tableHandle) const noexcept
{
	const auto* record = FindDescriptorTableRecord(tableHandle);
	return record != nullptr ? record->NativeHandle.GetGPU() : D3D12_GPU_DESCRIPTOR_HANDLE{};
}

void D3D12DescriptorService::ReleaseDescriptorTable(RhiDescriptorTableHandle tableHandle) noexcept
{
	m_descriptorTableSlots.Retire(tableHandle.Value);
}

RhiResourceViewHandle D3D12DescriptorService::CreateResourceView(const RhiResourceViewDesc& desc)
{
	if (!RhiValidation::IsResourceViewDescUsable(desc))
	{
		return {};
	}
	const auto index = m_resourceViewSlots.PrepareAllocation();
	if (index == RhiDescriptorSlots::InvalidIndex)
	{
		return {};
	}
	if (index == m_resourceViewRecords.size())
	{
		m_resourceViewRecords.emplace_back();
	}

	const auto heapType = ResolveViewHeapType(desc.Kind);
	auto& allocator = m_descriptorHeaps.GetHeap(heapType);
	ResourceViewRecord record{.HeapType = heapType, .NativeHandle = allocator.Allocate()};
	if (!record.NativeHandle.IsValid())
	{
		return {};
	}
	if (heapType == D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV)
	{
		record.CopySource = m_descriptorHeaps.GetCopySourceHeap().Allocate();
		if (!record.CopySource.IsValid())
		{
			DestroyResourceView(record);
			return {};
		}
	}
	if (!WriteResourceViewDescriptor(desc, record.GetCpuHandle()))
	{
		DestroyResourceView(record);
		return {};
	}
	if (record.CopySource.IsValid())
	{
		m_device.GetNativeDevice()->CopyDescriptorsSimple(1, record.NativeHandle.GetCPU(), record.CopySource.GetCPU(), D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
	}

	m_resourceViewRecords[index] = record;
	return RhiResourceViewHandle{m_resourceViewSlots.Activate(index)};
}

void D3D12DescriptorService::ReleaseResourceView(RhiResourceViewHandle view) noexcept
{
	m_resourceViewSlots.Retire(view.Value);
}

void D3D12DescriptorService::DestroyResourceView(ResourceViewRecord& record) noexcept
{
	m_descriptorHeaps.GetHeap(record.HeapType).Free(record.NativeHandle);
	m_descriptorHeaps.GetCopySourceHeap().Free(record.CopySource);
	record = {};
}

void D3D12DescriptorService::DestroyDescriptorTable(DescriptorTableRecord& record) noexcept
{
	if (record.NativeHandle.IsValid())
	{
		m_descriptorHeaps.GetHeap(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV).Free(record.NativeHandle, record.DescriptorCount);
		record = {};
	}
}

void D3D12DescriptorService::ReleaseAllDescriptors() noexcept
{
	auto& shaderResources = m_descriptorHeaps.GetHeap(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
	for (const auto& retired : m_retiredShaderVisibleDescriptors)
	{
		for (const auto cpu : retired)
		{
			shaderResources.Free(cpu);
		}
	}

	for (DescriptorTableRecord& record : m_descriptorTableRecords)
	{
		DestroyDescriptorTable(record);
	}
	for (ResourceViewRecord& record : m_resourceViewRecords)
	{
		DestroyResourceView(record);
	}
}

RhiCpuDescriptorHandle D3D12DescriptorService::GetResourceViewCpuHandle(RhiResourceViewHandle view) const noexcept
{
	const ResourceViewRecord* const record = FindResourceViewRecord(view);
	if (record == nullptr)
	{
		return {};
	}
	return RhiCpuDescriptorHandle{record->GetCpuHandle().ptr};
}

RhiGpuDescriptorHandle D3D12DescriptorService::GetResourceViewGpuHandle(RhiResourceViewHandle view) const noexcept
{
	const ResourceViewRecord* const record = FindResourceViewRecord(view);
	return record != nullptr ? RhiGpuDescriptorHandle{record->NativeHandle.GetGPU().ptr} : RhiGpuDescriptorHandle{};
}

NativeTextureViewInfo D3D12DescriptorService::ResolveNativeTextureViewInfo(RhiResourceViewHandle, RhiResourceHandle resource, RhiResourceState state) const noexcept
{
	return NativeTextureViewInfo{.Resource = NativeResourceHandle{resource.Value}, .NativeState = static_cast<std::uint32_t>(D3D12TypeConversions::ToResourceStates(state))};
}

D3D12_DESCRIPTOR_HEAP_TYPE D3D12DescriptorService::ResolveViewHeapType(RhiResourceViewKind kind) noexcept
{
	switch (kind)
	{
		case RhiResourceViewKind::RenderTarget:
			return D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
		case RhiResourceViewKind::DepthStencil:
			return D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
		case RhiResourceViewKind::TextureShaderResource:
		case RhiResourceViewKind::TextureUnorderedAccess:
		case RhiResourceViewKind::BufferShaderResource:
		case RhiResourceViewKind::BufferUnorderedAccess:
		default:
			return D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
	}
}

static bool WriteRenderTargetDescriptor(ID3D12Device* nativeDevice, const RhiResourceViewDesc& desc, D3D12_CPU_DESCRIPTOR_HANDLE nativeDestination) noexcept
{
	if (!desc.Resource)
	{
		return false;
	}

	D3D12_RENDER_TARGET_VIEW_DESC viewDesc{};
	viewDesc.Format = D3D12TypeConversions::ToDxgiFormat(desc.Format);
	viewDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
	nativeDevice->CreateRenderTargetView(D3D12TypeConversions::ToResource(desc.Resource), &viewDesc, nativeDestination);
	return true;
}

static bool WriteDepthStencilDescriptor(ID3D12Device* nativeDevice, const RhiResourceViewDesc& desc, D3D12_CPU_DESCRIPTOR_HANDLE nativeDestination) noexcept
{
	if (!desc.Resource)
	{
		return false;
	}

	D3D12_DEPTH_STENCIL_VIEW_DESC viewDesc{};
	viewDesc.Format = D3D12TypeConversions::ToDxgiFormat(desc.Format);
	viewDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
	viewDesc.Flags = D3D12_DSV_FLAG_NONE;
	nativeDevice->CreateDepthStencilView(D3D12TypeConversions::ToResource(desc.Resource), &viewDesc, nativeDestination);
	return true;
}

static bool WriteTextureSrv(ID3D12Device* nativeDevice, const RhiResourceViewDesc& desc, D3D12_CPU_DESCRIPTOR_HANDLE nativeDestination) noexcept
{
	if (!desc.Resource)
	{
		return false;
	}

	D3D12_SHADER_RESOURCE_VIEW_DESC viewDesc{};
	viewDesc.Format = D3D12TypeConversions::ToDxgiShaderResourceViewFormat(desc.Format);
	viewDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	if (desc.TextureDimension == RhiTextureDimension::TextureCube)
	{
		viewDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBE;
		viewDesc.TextureCube.MostDetailedMip = desc.Texture.MostDetailedMip;
		viewDesc.TextureCube.MipLevels = desc.Texture.MipCount;
		viewDesc.TextureCube.ResourceMinLODClamp = 0.0f;
	}
	else if (desc.Texture.ArraySize > 1)
	{
		viewDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
		viewDesc.Texture2DArray.MostDetailedMip = desc.Texture.MostDetailedMip;
		viewDesc.Texture2DArray.MipLevels = desc.Texture.MipCount;
		viewDesc.Texture2DArray.FirstArraySlice = desc.Texture.FirstArraySlice;
		viewDesc.Texture2DArray.ArraySize = desc.Texture.ArraySize;
		viewDesc.Texture2DArray.ResourceMinLODClamp = 0.0f;
	}
	else
	{
		viewDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
		viewDesc.Texture2D.MostDetailedMip = desc.Texture.MostDetailedMip;
		viewDesc.Texture2D.MipLevels = desc.Texture.MipCount;
		viewDesc.Texture2D.ResourceMinLODClamp = 0.0f;
	}
	nativeDevice->CreateShaderResourceView(D3D12TypeConversions::ToResource(desc.Resource), &viewDesc, nativeDestination);
	return true;
}

static bool WriteTextureUav(ID3D12Device* nativeDevice, const RhiResourceViewDesc& desc, D3D12_CPU_DESCRIPTOR_HANDLE nativeDestination) noexcept
{
	if (!desc.Resource)
	{
		return false;
	}

	D3D12_UNORDERED_ACCESS_VIEW_DESC viewDesc{};
	viewDesc.Format = D3D12TypeConversions::ToDxgiFormat(desc.Format);
	viewDesc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
	viewDesc.Texture2D.MipSlice = desc.Texture.MostDetailedMip;
	viewDesc.Texture2D.PlaneSlice = 0;
	nativeDevice->CreateUnorderedAccessView(D3D12TypeConversions::ToResource(desc.Resource), nullptr, &viewDesc, nativeDestination);
	return true;
}

static bool WriteBufferSrv(ID3D12Device* nativeDevice, const RhiResourceViewDesc& desc, D3D12_CPU_DESCRIPTOR_HANDLE nativeDestination) noexcept
{
	if (!desc.Resource || desc.Buffer.SizeInBytes == 0)
	{
		return false;
	}

	D3D12_SHADER_RESOURCE_VIEW_DESC viewDesc{};
	viewDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
	viewDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	if (desc.Buffer.StrideInBytes > 0)
	{
		viewDesc.Format = DXGI_FORMAT_UNKNOWN;
		viewDesc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_NONE;
		viewDesc.Buffer.FirstElement = desc.Buffer.OffsetInBytes / desc.Buffer.StrideInBytes;
		viewDesc.Buffer.StructureByteStride = desc.Buffer.StrideInBytes;
		viewDesc.Buffer.NumElements = static_cast<UINT>(desc.Buffer.SizeInBytes / desc.Buffer.StrideInBytes);
	}
	else
	{
		viewDesc.Format = DXGI_FORMAT_R32_TYPELESS;
		viewDesc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_RAW;
		viewDesc.Buffer.FirstElement = desc.Buffer.OffsetInBytes / sizeof(std::uint32_t);
		viewDesc.Buffer.StructureByteStride = 0;
		viewDesc.Buffer.NumElements = static_cast<UINT>(desc.Buffer.SizeInBytes / sizeof(std::uint32_t));
	}
	nativeDevice->CreateShaderResourceView(D3D12TypeConversions::ToResource(desc.Resource), &viewDesc, nativeDestination);
	return true;
}

static bool WriteBufferUav(ID3D12Device* nativeDevice, const RhiResourceViewDesc& desc, D3D12_CPU_DESCRIPTOR_HANDLE nativeDestination) noexcept
{
	if (!desc.Resource || desc.Buffer.SizeInBytes == 0)
	{
		return false;
	}

	D3D12_UNORDERED_ACCESS_VIEW_DESC viewDesc{};
	viewDesc.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
	if (desc.Buffer.StrideInBytes > 0)
	{
		viewDesc.Format = DXGI_FORMAT_UNKNOWN;
		viewDesc.Buffer.Flags = D3D12_BUFFER_UAV_FLAG_NONE;
		viewDesc.Buffer.FirstElement = desc.Buffer.OffsetInBytes / desc.Buffer.StrideInBytes;
		viewDesc.Buffer.StructureByteStride = desc.Buffer.StrideInBytes;
		viewDesc.Buffer.NumElements = static_cast<UINT>(desc.Buffer.SizeInBytes / desc.Buffer.StrideInBytes);
	}
	else
	{
		viewDesc.Format = DXGI_FORMAT_R32_TYPELESS;
		viewDesc.Buffer.Flags = D3D12_BUFFER_UAV_FLAG_RAW;
		viewDesc.Buffer.FirstElement = desc.Buffer.OffsetInBytes / sizeof(std::uint32_t);
		viewDesc.Buffer.StructureByteStride = 0;
		viewDesc.Buffer.NumElements = static_cast<UINT>(desc.Buffer.SizeInBytes / sizeof(std::uint32_t));
	}
	nativeDevice->CreateUnorderedAccessView(D3D12TypeConversions::ToResource(desc.Resource), nullptr, &viewDesc, nativeDestination);
	return true;
}

bool D3D12DescriptorService::WriteResourceViewDescriptor(const RhiResourceViewDesc& desc, D3D12_CPU_DESCRIPTOR_HANDLE nativeDestination) noexcept
{
	if (nativeDestination.ptr == 0)
	{
		return false;
	}

	ID3D12Device* const nativeDevice = m_device.GetNativeDevice().Get();
	if (nativeDevice == nullptr)
	{
		return false;
	}

	switch (desc.Kind)
	{
		case RhiResourceViewKind::RenderTarget:
			return WriteRenderTargetDescriptor(nativeDevice, desc, nativeDestination);
		case RhiResourceViewKind::DepthStencil:
			return WriteDepthStencilDescriptor(nativeDevice, desc, nativeDestination);
		case RhiResourceViewKind::TextureShaderResource:
			return WriteTextureSrv(nativeDevice, desc, nativeDestination);
		case RhiResourceViewKind::TextureUnorderedAccess:
			return WriteTextureUav(nativeDevice, desc, nativeDestination);
		case RhiResourceViewKind::BufferShaderResource:
			return WriteBufferSrv(nativeDevice, desc, nativeDestination);
		case RhiResourceViewKind::BufferUnorderedAccess:
			return WriteBufferUav(nativeDevice, desc, nativeDestination);
		default:
			return false;
	}
}

const D3D12DescriptorService::DescriptorTableRecord* D3D12DescriptorService::FindDescriptorTableRecord(RhiDescriptorTableHandle tableHandle) const noexcept
{
	const auto index = m_descriptorTableSlots.Find(tableHandle.Value);
	return index != RhiDescriptorSlots::InvalidIndex ? &m_descriptorTableRecords[index] : nullptr;
}

const D3D12DescriptorService::ResourceViewRecord* D3D12DescriptorService::FindResourceViewRecord(RhiResourceViewHandle view) const noexcept
{
	const auto index = m_resourceViewSlots.Find(view.Value);
	return index != RhiDescriptorSlots::InvalidIndex ? &m_resourceViewRecords[index] : nullptr;
}
