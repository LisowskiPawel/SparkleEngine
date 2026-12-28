// One piece of a mesh's GPU storage and its lifetime.

#include "PCH.h"
#include "Meshes/GpuMeshBuffer.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "Core/Public/Strings/StringUtils.h"
#include "RHI/Public/Commands/RhiCommandList.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/Resources/RhiResourceService.h"
#include "RHI/Public/Resources/RhiUploadService.h"

#include <format>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_gpuMeshBufferLogger, "Renderer.GpuMeshBuffer");

GpuMeshBuffer::~GpuMeshBuffer() noexcept
{
	if (m_view)
	{
		m_dynamicRhi->GetDescriptorService().ReleaseResourceView(m_view);
	}
	if (m_resource)
	{
		m_dynamicRhi->GetResourceService().ReleaseOwnedResource(m_resource);
	}
}

void GpuMeshBuffer::Upload(DynamicRhi& dynamicRhi, RhiCommandList& commandList, std::span<const std::byte> payload, RhiBufferKind kind, std::uint32_t strideInBytes, std::wstring_view debugName)
{
	m_dynamicRhi = &dynamicRhi;
	const bool bStructured = kind == RhiBufferKind::Structured;
	const RhiBufferResourceDesc desc{.SizeInBytes = payload.size_bytes(), .StrideInBytes = strideInBytes, .Kind = kind, .bAllowRayTracingBuildInput = !bStructured};

	RhiResourceService& resources = dynamicRhi.GetResourceService();
	m_resource = resources.CreateBufferResource(desc, RhiMemoryResidencyClass::DeviceLocal, debugName);
	if (!m_resource)
	{
		Diagnostics::Fatal(g_gpuMeshBufferLogger, __FILE__, __LINE__, std::format("GPU mesh buffer '{}' allocation failed.", Strings::ToNarrow(debugName)));
	}

	const RhiResourceState finalState = bStructured ? RhiResourceState::ShaderResource : RhiResourceState::Common;
	const bool bUploaded = dynamicRhi.GetUploadService().UploadBuffer(commandList, m_resource, payload, finalState, debugName);
	if (!bUploaded)
	{
		Diagnostics::Fatal(g_gpuMeshBufferLogger, __FILE__, __LINE__, std::format("GPU mesh buffer '{}' upload failed.", Strings::ToNarrow(debugName)));
	}

	if (bStructured)
	{
		const RhiResourceViewDesc viewDesc = RhiResourceViewDesc::BufferShaderResource(resources.GetResourceHandle(m_resource), payload.size_bytes(), strideInBytes);
		m_view = dynamicRhi.GetDescriptorService().CreateResourceView(viewDesc);
		m_shaderResourceView = dynamicRhi.GetDescriptorService().GetResourceViewGpuHandle(m_view);
		if (!m_shaderResourceView)
		{
			Diagnostics::Fatal(g_gpuMeshBufferLogger, __FILE__, __LINE__, std::format("GPU mesh buffer '{}' has no shader-resource descriptor.", Strings::ToNarrow(debugName)));
		}
	}
}
