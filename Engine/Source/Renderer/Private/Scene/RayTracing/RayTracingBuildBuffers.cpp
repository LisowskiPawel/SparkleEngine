// The storage one acceleration structure is built into, with the scratch space its build needs.

#include "Scene/RayTracing/RayTracingBuildBuffers.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "Core/Public/Math/MathUtils.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/RayTracing/RhiRayTracingService.h"
#include "RHI/Public/Resources/RhiResourceService.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_rayTracingBuildBuffersLogger, "Renderer.RayTracing");

static std::uint64_t AlignBufferSize(std::uint64_t size, std::uint64_t alignment) noexcept
{
	const auto alignBufferSize = alignment ? MathUtils::AlignUp(size, alignment) : size;
	return alignBufferSize;
}

bool RayTracingBuildBuffers::Reserve(DynamicRhi& dynamicRhi, RhiRayTracingAccelerationStructureType type, std::uint64_t scratchBytes, std::uint64_t structureBytes) noexcept
{
	const bool bReplaceScratch = !Scratch || m_scratchCapacity < scratchBytes;
	const bool bReplaceStructure = !Structure || m_structureCapacity < structureBytes;
	const bool bBottomLevel = type == RhiRayTracingAccelerationStructureType::BottomLevel;
	RhiResourceService& resources = dynamicRhi.GetResourceService();
	RhiRayTracingService& rayTracing = dynamicRhi.GetRayTracingService();
	const RhiRayTracingCapabilities& capabilities = dynamicRhi.GetCapabilities().RayTracing;
	if (bReplaceScratch)
	{
		resources.ReleaseOwnedResource(Scratch);
		m_scratchCapacity = AlignBufferSize(scratchBytes, capabilities.ScratchBufferByteAlignment);
		Scratch = rayTracing.CreateRayTracingScratchBuffer(m_scratchCapacity, bBottomLevel ? L"RayTracingBlasScratch" : L"RayTracingTlasScratch");
	}

	if (bReplaceStructure)
	{
		resources.ReleaseOwnedResource(Structure);
		m_structureCapacity = AlignBufferSize(structureBytes, capabilities.AccelerationStructureByteAlignment);
		Structure = rayTracing.CreateRayTracingAccelerationStructureBuffer(m_structureCapacity, type, bBottomLevel ? L"RayTracingBlas" : L"RayTracingTlas");
	}

	const bool bMissingResources = !Scratch || !Structure;
	if (bMissingResources)
	{
		const char* message = bBottomLevel ? "BLAS scratch or acceleration-structure allocation failed." : "TLAS scratch or acceleration-structure allocation failed.";
		Diagnostics::Fatal(g_rayTracingBuildBuffersLogger, __FILE__, __LINE__, message);
	}

	return bReplaceStructure;
}

void RayTracingBuildBuffers::ReleaseScratch(DynamicRhi& dynamicRhi) noexcept
{
	dynamicRhi.GetResourceService().ReleaseOwnedResource(Scratch);
	Scratch = {};
	m_scratchCapacity = 0;
}

void RayTracingBuildBuffers::Release(DynamicRhi& dynamicRhi) noexcept
{
	RhiResourceService& resources = dynamicRhi.GetResourceService();
	resources.ReleaseOwnedResource(Scratch);
	resources.ReleaseOwnedResource(Structure);
	*this = {};
}
