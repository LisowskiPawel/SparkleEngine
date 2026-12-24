#pragma once

#include "RHI/Public/Resources/RhiUploadService.h"

#include <cstddef>
#include <span>
#include <memory>

class D3D12GpuMemoryAllocator;
class D3D12RenderCommandList;
class D3D12ResourceService;
struct D3D12GpuAllocationRecord;

class D3D12UploadService final : public RhiUploadService
{
public:
	D3D12UploadService(D3D12GpuMemoryAllocator& memoryAllocator, D3D12ResourceService& resources) noexcept;

	D3D12UploadService(const D3D12UploadService&) = delete;
	D3D12UploadService& operator=(const D3D12UploadService&) = delete;
	D3D12UploadService(D3D12UploadService&&) = delete;
	D3D12UploadService& operator=(D3D12UploadService&&) = delete;

	bool UploadBuffer(RenderCommandList& commandList, RhiOwnedResourceHandle destination, std::span<const std::byte> data, ResourceState finalState, std::wstring_view debugName) override;
	bool UploadTexture(RenderCommandList& commandList, RhiOwnedResourceHandle destination, const RhiTextureUploadDesc& textureUpload, ResourceState finalState, std::wstring_view debugName) override;

private:
	void FinishUpload(D3D12RenderCommandList& commandList, D3D12GpuAllocationRecord& destination, std::unique_ptr<D3D12GpuAllocationRecord> staging, ResourceState finalState);

	D3D12GpuMemoryAllocator& m_memoryAllocator;
	D3D12ResourceService& m_resources;
};
