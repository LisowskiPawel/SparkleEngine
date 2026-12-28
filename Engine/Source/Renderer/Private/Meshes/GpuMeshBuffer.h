// One piece of a mesh's GPU storage and its lifetime.

#pragma once

#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "RHI/Public/Resources/RhiResourceView.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

class DynamicRhi;
class RhiCommandList;

class GpuMeshBuffer final
{
public:
	GpuMeshBuffer() noexcept = default;
	~GpuMeshBuffer() noexcept;

	GpuMeshBuffer(const GpuMeshBuffer&) = delete;
	GpuMeshBuffer& operator=(const GpuMeshBuffer&) = delete;

	// Called once, for the one content the buffer ever holds.
	void Upload(DynamicRhi& dynamicRhi, RhiCommandList& commandList, std::span<const std::byte> payload, RhiBufferKind kind, std::uint32_t strideInBytes, std::wstring_view debugName);

	RhiOwnedResourceHandle GetResource() const noexcept { return m_resource; }

	RhiGpuDescriptorHandle GetShaderResourceView() const noexcept { return m_shaderResourceView; }

private:
	DynamicRhi* m_dynamicRhi = nullptr;
	RhiOwnedResourceHandle m_resource = {};
	RhiResourceViewHandle m_view = {};
	RhiGpuDescriptorHandle m_shaderResourceView = {};
};
