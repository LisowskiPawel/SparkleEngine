#pragma once

#include "RHI/Public/Capture/RhiCaptureService.h"
#include "RHI/Public/Commands/RhiQueue.h"
#include "D3D12/Memory/D3D12GpuAllocation.h"
#include <d3d12.h>
#include <wrl/client.h>

#include <cstdint>
#include <memory>

class D3D12Rhi;
class D3D12GpuMemoryAllocator;
class D3D12ResourceService;

class D3D12TextureReadback final : public RhiCaptureService
{
public:
	explicit D3D12TextureReadback(D3D12Rhi& rhi, D3D12GpuMemoryAllocator& memoryAllocator, D3D12ResourceService& resourceService) noexcept;
	std::unique_ptr<RhiTextureReadback> BeginTextureReadback(const RhiTextureCaptureRequest& request) noexcept override;

private:
	struct PendingReadback;

	bool RecordReadbackCopy(PendingReadback& pending, const RhiTextureCaptureRequest& request) noexcept;
	bool SubmitReadback(PendingReadback& pending, RhiResourceHandle source) noexcept;

	D3D12Rhi& m_rhi;
	D3D12GpuMemoryAllocator& m_memoryAllocator;
	D3D12ResourceService& m_resourceService;
};

struct D3D12TextureReadback::PendingReadback final : RhiTextureReadback
{
	~PendingReadback() noexcept override;
	bool TryTake(RhiCaptureReadback& readback) noexcept override;
	RhiCaptureReadback ReadPixels() noexcept;

	D3D12Rhi* DeviceOwner = nullptr;

	D3D12ResourceService* ResourceService = nullptr;
	RhiCaptureReadback Output;
	RhiSubmissionToken Submission;
	std::unique_ptr<D3D12GpuAllocationRecord> Buffer;
	Microsoft::WRL::ComPtr<ID3D12CommandAllocator> CommandAllocator;
	Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> CommandList;
	D3D12_PLACED_SUBRESOURCE_FOOTPRINT Footprint{};
	std::uint64_t TotalBytes = 0;
};
