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
	const bool bHasView = static_cast<bool>(m_view);
	if (bHasView)
	{
		m_dynamicRhi->GetDescriptorService().ReleaseResourceView(m_view);
	}

	const bool bHasResource = static_cast<bool>(m_resource);
	if (bHasResource)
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
	const bool bHasResource = static_cast<bool>(m_resource);
	if (!bHasResource)
	{
		const std::string debugNameText = Strings::ToNarrow(debugName);
		const std::string message = std::format("GPU mesh buffer '{}' allocation failed.", debugNameText);
		Diagnostics::Fatal(g_gpuMeshBufferLogger, __FILE__, __LINE__, message);
	}

	const RhiResourceState finalState = bStructured ? RhiResourceState::ShaderResource : RhiResourceState::Common;
	const bool bUploaded = dynamicRhi.GetUploadService().UploadBuffer(commandList, m_resource, payload, finalState, debugName);
	if (!bUploaded)
	{
		const std::string debugNameText = Strings::ToNarrow(debugName);
		const std::string message = std::format("GPU mesh buffer '{}' upload failed.", debugNameText);
		Diagnostics::Fatal(g_gpuMeshBufferLogger, __FILE__, __LINE__, message);
	}

	if (bStructured)
	{
		const auto resourceHandle = resources.GetResourceHandle(m_resource);
		const auto payloadSize = payload.size_bytes();
		const RhiResourceViewDesc viewDesc = RhiResourceViewDesc::BufferShaderResource(resourceHandle, payloadSize, strideInBytes);
		m_view = dynamicRhi.GetDescriptorService().CreateResourceView(viewDesc);
		m_shaderResourceView = dynamicRhi.GetDescriptorService().GetResourceViewGpuHandle(m_view);
		const bool bHasShaderResourceView = static_cast<bool>(m_shaderResourceView);
		if (!bHasShaderResourceView)
		{
			const std::string debugNameText = Strings::ToNarrow(debugName);
			const std::string message = std::format("GPU mesh buffer '{}' has no shader-resource descriptor.", debugNameText);
			Diagnostics::Fatal(g_gpuMeshBufferLogger, __FILE__, __LINE__, message);
		}
	}
}
