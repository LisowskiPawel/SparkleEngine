#include "D3D12/Descriptors/D3D12DescriptorService.h"

#include "D3D12/D3D12TypeConversions.h"
#include "D3D12/Commands/D3D12RenderCommandList.h"
#include "D3D12/Descriptors/D3D12DescriptorHeapManager.h"
#include "D3D12/Device/D3D12Rhi.h"
#include "D3D12/Samplers/D3D12SamplerLibrary.h"
#include "Validation/RhiContract.h"

#include <d3d12.h>

D3D12DescriptorService::D3D12DescriptorService(D3D12Rhi& rhi, D3D12DescriptorHeapManager& descriptorHeapManager, const RhiCapabilities& capabilities) noexcept :
	m_rhi(rhi),
	m_descriptorHeapManager(descriptorHeapManager),
	m_capabilities(capabilities)
{
}

D3D12DescriptorService::~D3D12DescriptorService() noexcept
{
	ReleaseAllDescriptors();
}

void D3D12DescriptorService::BeginFrame(std::uint32_t frameIndex) noexcept
{
	if (frameIndex >= m_retiredResourceViews.size())
	{
		return;
	}

	auto& uiDescriptors = m_retiredUiDescriptors[frameIndex];
	auto& shaderResources = m_descriptorHeapManager.GetAllocator(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
	for (const auto cpu : uiDescriptors)
	{
		shaderResources.Free(cpu);
	}
	uiDescriptors.clear();

	ReclaimDescriptorTables(frameIndex);

	ReclaimResourceViews(frameIndex);
	m_currentFrameIndex = frameIndex;
}

void D3D12DescriptorService::ReclaimDescriptorTables(std::uint32_t frameIndex) noexcept
{
	for (const auto index : m_retiredDescriptorTables[frameIndex])
	{
		DestroyDescriptorTable(m_descriptorTableRecords[index]);
		m_descriptorTableSlots.Recycle(index);
	}
	m_retiredDescriptorTables[frameIndex].clear();
}

void D3D12DescriptorService::ReclaimResourceViews(std::uint32_t frameIndex) noexcept
{
	for (const auto index : m_retiredResourceViews[frameIndex])
	{
		DestroyResourceView(m_resourceViewRecords[index]);
		m_resourceViewSlots.Recycle(index);
	}
	m_retiredResourceViews[frameIndex].clear();
}

ID3D12DescriptorHeap* D3D12DescriptorService::GetShaderResourceDescriptorHeap() const noexcept
{
	return m_descriptorHeapManager.GetAllocator(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV).GetHeap();
}

std::unique_ptr<RenderBindingSet> D3D12DescriptorService::CreateBindingSet(const RenderBindingSetDesc& desc)
{
	return std::make_unique<RenderBindingSet>(m_capabilities, *this, desc);
}

void D3D12DescriptorService::BindGlobalDescriptorState(RenderCommandList& commandList) const noexcept
{
	if (commandList.GetBackendApi() == ERhiBackendApi::D3D12)
	{
		m_descriptorHeapManager.BindGlobalDescriptorState(static_cast<D3D12RenderCommandList&>(commandList));
	}
}

D3D12DescriptorHandle D3D12DescriptorService::AllocateUiDescriptor()
{
	return m_descriptorHeapManager.GetAllocator(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV).Allocate();
}

void D3D12DescriptorService::ReleaseUiDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE cpu) noexcept
{
	if (cpu.ptr != 0)
	{
		m_retiredUiDescriptors[m_currentFrameIndex].push_back(cpu);
	}
}

RhiDescriptorTableHandle D3D12DescriptorService::AllocateDescriptorTable(ERhiDescriptorAllocatorType descriptorType, std::uint32_t descriptorCount)
{
	if (descriptorCount == 0)
	{
		return {};
	}
	const auto index = m_descriptorTableSlots.PrepareAllocation();
	if (index == RhiDescriptorSlots::InvalidIndex)
	{
		return {};
	}
	if (index == m_descriptorTableRecords.size())
	{
		m_descriptorTableRecords.emplace_back();
	}

	const D3D12DescriptorHandle nativeHandle = m_descriptorHeapManager.GetAllocator(D3D12TypeConversions::ToDescriptorHeapType(descriptorType)).Allocate(descriptorCount);
	if (!nativeHandle.IsValid())
	{
		return {};
	}

	m_descriptorTableRecords[index] = DescriptorTableRecord{.descriptorType = descriptorType, .descriptorCount = descriptorCount, .nativeHandle = nativeHandle};
	return RhiDescriptorTableHandle{m_descriptorTableSlots.Activate(index)};
}

RhiCpuDescriptorHandle D3D12DescriptorService::GetDescriptorTableCpuHandle(RhiDescriptorTableHandle tableHandle, std::uint32_t descriptorIndex) const noexcept
{
	const DescriptorTableRecord* const record = FindDescriptorTableRecord(tableHandle);
	if (record == nullptr || descriptorIndex >= record->descriptorCount)
	{
		return {};
	}

	return RhiCpuDescriptorHandle{record->nativeHandle.GetCPU(descriptorIndex).ptr};
}

RhiGpuDescriptorHandle D3D12DescriptorService::GetDescriptorTableGpuHandle(RhiDescriptorTableHandle tableHandle, std::uint32_t descriptorIndex) const noexcept
{
	const DescriptorTableRecord* const record = FindDescriptorTableRecord(tableHandle);
	if (record == nullptr || descriptorIndex >= record->descriptorCount)
	{
		return {};
	}

	return RhiGpuDescriptorHandle{record->nativeHandle.GetGPU(descriptorIndex).ptr};
}

void D3D12DescriptorService::ReleaseDescriptorTable(RhiDescriptorTableHandle tableHandle) noexcept
{
	const auto index = m_descriptorTableSlots.Retire(tableHandle.Value);
	if (index == RhiDescriptorSlots::InvalidIndex)
	{
		return;
	}

	m_retiredDescriptorTables[m_currentFrameIndex].push_back(index);
	if (m_samplerTableHandle == tableHandle)
	{
		m_samplerTableHandle = {};
	}
}

RhiDescriptorTableBinding D3D12DescriptorService::GetSharedSamplerBinding(const RhiSamplerDesc& samplerDesc) const noexcept
{
	std::uint32_t slot = 0;
	if (!m_samplerTableHandle || !D3D12SamplerLibrary::TryGetSlot(samplerDesc, slot))
	{
		return {};
	}

	return RhiDescriptorTableBinding{m_samplerTableHandle, slot};
}

void D3D12DescriptorService::SetSamplerTableHandle(RhiDescriptorTableHandle samplerTableHandle) noexcept
{
	m_samplerTableHandle = samplerTableHandle;
}

RhiResourceViewHandle D3D12DescriptorService::CreateResourceView(const RhiResourceViewDesc& desc)
{
	if (!RhiContract::IsResourceViewDescUsable(desc))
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

	const auto descriptorType = ResolveResourceViewDescriptorAllocatorType(desc.Kind);
	auto& allocator = m_descriptorHeapManager.GetAllocator(D3D12TypeConversions::ToDescriptorHeapType(descriptorType));
	ResourceViewRecord record{.descriptorType = descriptorType, .NativeHandle = allocator.Allocate()};
	if (!record.NativeHandle.IsValid())
	{
		return {};
	}
	if (descriptorType == ERhiDescriptorAllocatorType::ShaderResource)
	{
		record.CopySource = m_descriptorHeapManager.GetCopySourceAllocator().Allocate();
		if (!record.CopySource.IsValid())
		{
			DestroyResourceView(record);
			return {};
		}
	}
	if (!WriteResourceViewDescriptor(desc, record.GetCopySource()))
	{
		DestroyResourceView(record);
		return {};
	}
	if (record.CopySource.IsValid())
	{
		m_rhi.GetDevice()->CopyDescriptorsSimple(1, record.NativeHandle.GetCPU(), record.CopySource.GetCPU(), D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
	}

	m_resourceViewRecords[index] = record;
	return RhiResourceViewHandle{m_resourceViewSlots.Activate(index)};
}

bool D3D12DescriptorService::WriteResourceView(RhiDescriptorTableHandle tableHandle, std::uint32_t descriptorIndex, RhiResourceViewHandle view) noexcept
{
	const DescriptorTableRecord* const table = FindDescriptorTableRecord(tableHandle);
	const ResourceViewRecord* const resourceView = FindResourceViewRecord(view);
	if (table == nullptr || resourceView == nullptr || descriptorIndex >= table->descriptorCount || table->descriptorType != resourceView->descriptorType)
	{
		return false;
	}

	ID3D12Device* const device = m_rhi.GetDevice().Get();
	if (device == nullptr)
	{
		return false;
	}

	device->CopyDescriptorsSimple(1, table->nativeHandle.GetCPU(descriptorIndex), resourceView->GetCopySource(), D3D12TypeConversions::ToDescriptorHeapType(table->descriptorType));
	return true;
}

void D3D12DescriptorService::ReleaseResourceView(RhiResourceViewHandle view) noexcept
{
	const auto index = m_resourceViewSlots.Retire(view.Value);
	if (index != RhiDescriptorSlots::InvalidIndex)
	{
		m_retiredResourceViews[m_currentFrameIndex].push_back(index);
	}
}

void D3D12DescriptorService::DestroyResourceView(ResourceViewRecord& record) noexcept
{
	m_descriptorHeapManager.GetAllocator(D3D12TypeConversions::ToDescriptorHeapType(record.descriptorType)).Free(record.NativeHandle);
	m_descriptorHeapManager.GetCopySourceAllocator().Free(record.CopySource);
	record = {};
}

void D3D12DescriptorService::DestroyDescriptorTable(DescriptorTableRecord& record) noexcept
{
	if (record.nativeHandle.IsValid())
	{
		m_descriptorHeapManager.GetAllocator(D3D12TypeConversions::ToDescriptorHeapType(record.descriptorType)).Free(record.nativeHandle, record.descriptorCount);
		record = {};
	}
}

void D3D12DescriptorService::ReleaseAllDescriptors() noexcept
{
	auto& shaderResources = m_descriptorHeapManager.GetAllocator(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
	for (const auto& retired : m_retiredUiDescriptors)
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

	m_samplerTableHandle = {};
}

RhiCpuDescriptorHandle D3D12DescriptorService::GetResourceViewCpuHandle(RhiResourceViewHandle view) const noexcept
{
	const ResourceViewRecord* const record = FindResourceViewRecord(view);
	if (record == nullptr)
	{
		return {};
	}
	return RhiCpuDescriptorHandle{record->GetCopySource().ptr};
}

RhiGpuDescriptorHandle D3D12DescriptorService::GetResourceViewGpuHandle(RhiResourceViewHandle view) const noexcept
{
	const ResourceViewRecord* const record = FindResourceViewRecord(view);
	return record != nullptr ? RhiGpuDescriptorHandle{record->NativeHandle.GetGPU().ptr} : RhiGpuDescriptorHandle{};
}

NativeTextureViewInfo D3D12DescriptorService::ResolveNativeTextureViewInfo(RhiResourceViewHandle, RhiResourceHandle resource, ResourceState state) const noexcept
{
	return NativeTextureViewInfo{.Resource = NativeResourceHandle{resource.Value}, .NativeState = static_cast<std::uint32_t>(D3D12TypeConversions::ToResourceStates(state))};
}

ERhiDescriptorAllocatorType D3D12DescriptorService::ResolveResourceViewDescriptorAllocatorType(ERhiResourceViewKind kind) noexcept
{
	switch (kind)
	{
		case ERhiResourceViewKind::RenderTarget:
			return ERhiDescriptorAllocatorType::RenderTarget;
		case ERhiResourceViewKind::DepthStencil:
			return ERhiDescriptorAllocatorType::DepthStencil;
		case ERhiResourceViewKind::TextureShaderResource:
		case ERhiResourceViewKind::TextureUnorderedAccess:
		case ERhiResourceViewKind::BufferShaderResource:
		case ERhiResourceViewKind::BufferUnorderedAccess:
		default:
			return ERhiDescriptorAllocatorType::ShaderResource;
	}
}

static bool WriteRenderTargetDescriptor(ID3D12Device* device, const RhiResourceViewDesc& desc, D3D12_CPU_DESCRIPTOR_HANDLE nativeDestination) noexcept
{
	if (!desc.Resource)
	{
		return false;
	}

	D3D12_RENDER_TARGET_VIEW_DESC viewDesc{};
	viewDesc.Format = D3D12TypeConversions::ToDxgiFormat(desc.Format);
	viewDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
	device->CreateRenderTargetView(D3D12TypeConversions::ToResource(desc.Resource), &viewDesc, nativeDestination);
	return true;
}

static bool WriteDepthStencilDescriptor(ID3D12Device* device, const RhiResourceViewDesc& desc, D3D12_CPU_DESCRIPTOR_HANDLE nativeDestination) noexcept
{
	if (!desc.Resource)
	{
		return false;
	}

	D3D12_DEPTH_STENCIL_VIEW_DESC viewDesc{};
	viewDesc.Format = D3D12TypeConversions::ToDxgiFormat(desc.Format);
	viewDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
	viewDesc.Flags = D3D12_DSV_FLAG_NONE;
	device->CreateDepthStencilView(D3D12TypeConversions::ToResource(desc.Resource), &viewDesc, nativeDestination);
	return true;
}

static bool WriteTextureSrv(ID3D12Device* device, const RhiResourceViewDesc& desc, D3D12_CPU_DESCRIPTOR_HANDLE nativeDestination) noexcept
{
	if (!desc.Resource)
	{
		return false;
	}

	D3D12_SHADER_RESOURCE_VIEW_DESC viewDesc{};
	viewDesc.Format = D3D12TypeConversions::ToDxgiShaderResourceViewFormat(desc.Format);
	viewDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	if (desc.TextureDimension == TextureResourceDimension::TextureCube)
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
	device->CreateShaderResourceView(D3D12TypeConversions::ToResource(desc.Resource), &viewDesc, nativeDestination);
	return true;
}

static bool WriteTextureUav(ID3D12Device* device, const RhiResourceViewDesc& desc, D3D12_CPU_DESCRIPTOR_HANDLE nativeDestination) noexcept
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
	device->CreateUnorderedAccessView(D3D12TypeConversions::ToResource(desc.Resource), nullptr, &viewDesc, nativeDestination);
	return true;
}

static bool WriteBufferSrv(ID3D12Device* device, const RhiResourceViewDesc& desc, D3D12_CPU_DESCRIPTOR_HANDLE nativeDestination) noexcept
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
	device->CreateShaderResourceView(D3D12TypeConversions::ToResource(desc.Resource), &viewDesc, nativeDestination);
	return true;
}

static bool WriteBufferUav(ID3D12Device* device, const RhiResourceViewDesc& desc, D3D12_CPU_DESCRIPTOR_HANDLE nativeDestination) noexcept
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
	device->CreateUnorderedAccessView(D3D12TypeConversions::ToResource(desc.Resource), nullptr, &viewDesc, nativeDestination);
	return true;
}

bool D3D12DescriptorService::WriteResourceViewDescriptor(const RhiResourceViewDesc& desc, D3D12_CPU_DESCRIPTOR_HANDLE nativeDestination) noexcept
{
	if (nativeDestination.ptr == 0)
	{
		return false;
	}

	ID3D12Device* const device = m_rhi.GetDevice().Get();
	if (device == nullptr)
	{
		return false;
	}

	switch (desc.Kind)
	{
		case ERhiResourceViewKind::RenderTarget:
			return WriteRenderTargetDescriptor(device, desc, nativeDestination);
		case ERhiResourceViewKind::DepthStencil:
			return WriteDepthStencilDescriptor(device, desc, nativeDestination);
		case ERhiResourceViewKind::TextureShaderResource:
			return WriteTextureSrv(device, desc, nativeDestination);
		case ERhiResourceViewKind::TextureUnorderedAccess:
			return WriteTextureUav(device, desc, nativeDestination);
		case ERhiResourceViewKind::BufferShaderResource:
			return WriteBufferSrv(device, desc, nativeDestination);
		case ERhiResourceViewKind::BufferUnorderedAccess:
			return WriteBufferUav(device, desc, nativeDestination);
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
