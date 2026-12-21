#include "PCH.h"
#include "RayTracing/Acceleration/RayTracingBuildBuffers.h"

#include "Core/Public/Math/MathUtils.h"
#include "RHI/Public/Commands/RenderCommandList.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"
#include "RHI/Public/RayTracing/RhiRayTracingService.h"
#include "RHI/Public/Resources/RhiResourceService.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogRayTracingBuildBuffers, "Renderer.RayTracing");

static std::uint64_t AlignBufferSize(std::uint64_t size, std::uint64_t alignment) noexcept
{
	return alignment ? MathUtils::AlignUp(size, alignment) : size;
}

bool RayTracingBuildBuffers::Prepare(
	RenderHardwareInterface& hardware, ERhiRayTracingAccelerationStructureType type, std::uint64_t scratchBytes, std::uint64_t structureBytes) noexcept
{
	const bool bReplaceScratch = !Scratch || m_scratchCapacity < scratchBytes;
	const bool bReplaceStructure = !Structure || m_structureCapacity < structureBytes;
	const bool bBottomLevel = type == ERhiRayTracingAccelerationStructureType::BottomLevel;
	auto& resources = hardware.GetResourceService();
	auto& rayTracing = hardware.GetRayTracingService();
	const auto& capabilities = hardware.GetCapabilities().RayTracing;
	if (bReplaceScratch)
	{
		resources.ReleaseOwnedResource(Scratch);
	}
	if (bReplaceStructure)
	{
		resources.ReleaseOwnedResource(Structure);
	}
	if (bReplaceScratch)
	{
		m_scratchCapacity = AlignBufferSize(scratchBytes, capabilities.ScratchBufferByteAlignment);
		Scratch = rayTracing.CreateRayTracingScratchBuffer(m_scratchCapacity, bBottomLevel ? L"RayTracingBlasScratch" : L"RayTracingTlasScratch");
	}
	if (bReplaceStructure)
	{
		m_structureCapacity = AlignBufferSize(structureBytes, capabilities.AccelerationStructureByteAlignment);
		Structure = rayTracing.CreateRayTracingAccelerationStructureBuffer(m_structureCapacity, type, bBottomLevel ? L"RayTracingBlas" : L"RayTracingTlas");
	}
	if (!Scratch || !Structure)
	{
		const char* message = bBottomLevel ? "BLAS scratch or acceleration-structure allocation failed." : "TLAS scratch or acceleration-structure allocation failed.";
		Diagnostics::Fatal(LogRayTracingBuildBuffers, __FILE__, __LINE__, message);
	}
	return bReplaceStructure;
}

void RayTracingBuildBuffers::Track(RenderHardwareInterface& hardware, RenderCommandList& commandList) const noexcept
{
	auto& resources = hardware.GetResourceService();
	commandList.TrackResource(resources.GetResourceHandle(Scratch));
	commandList.TrackResource(resources.GetResourceHandle(Structure));
}

void RayTracingBuildBuffers::Release(RenderHardwareInterface& hardware) noexcept
{
	auto& resources = hardware.GetResourceService();
	resources.ReleaseOwnedResource(Scratch);
	resources.ReleaseOwnedResource(Structure);
	*this = {};
}
