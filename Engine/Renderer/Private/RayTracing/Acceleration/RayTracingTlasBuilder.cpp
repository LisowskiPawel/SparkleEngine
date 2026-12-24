#include "PCH.h"
#include "RHI/Public/RayTracing/RhiRayTracingService.h"
#include "RHI/Public/RayTracing/RhiTlasService.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include "RayTracing/Acceleration/RayTracingTlasBuilder.h"
#include "RayTracing/Acceleration/RayTracingBlasCache.h"

#include "RHI/Public/Commands/RenderCommandList.h"
#include "Debug/RendererCVars.h"
#include "Diagnostics/PassExecutionDiagnostics.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"
#include "RHI/Public/RayTracing/RhiRayTracingTransformPacking.h"
#include "Scene/Preparation/PreparedRenderScene.h"
#include "RayTracing/RayTracingMaterialHitGroup.h"

#include <algorithm>
#include <unordered_set>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_rayTracingTlasBuilderLogger, "Renderer.RayTracing.TlasBuilder");

struct RayTracingTlasBuilder::BuildState final
{
	std::vector<RhiRayTracingInstanceDesc> Instances;
	std::unordered_set<void*> BuiltBlasResources;
	ERhiTlasBuildMode Mode = ERhiTlasBuildMode::Build;
};

ERhiTlasBuildFlags RayTracingTlasBuilder::ResolveTlasBuildFlags(RenderHardwareInterface& renderHardwareInterface) noexcept
{
	const bool bSupportsAccelerationStructure = renderHardwareInterface.GetCapabilities().RayTracing.bSupportsAccelerationStructure;
	return CVarRayTracingTlasRefit.Get() && bSupportsAccelerationStructure ? ERhiTlasBuildFlags::AllowUpdate : ERhiTlasBuildFlags::None;
}

std::uint64_t RayTracingTlasBuilder::ResolveScratchSize(const RhiRayTracingAccelerationStructurePrebuildInfo& prebuildInfo, ERhiTlasBuildFlags buildFlags) noexcept
{
	if (!HasFlag(buildFlags, ERhiTlasBuildFlags::AllowUpdate))
	{
		return prebuildInfo.ScratchDataSizeInBytes;
	}
	return (std::max)(prebuildInfo.ScratchDataSizeInBytes, prebuildInfo.UpdateScratchDataSizeInBytes);
}

RhiRayTracingInstanceFlags RayTracingTlasBuilder::ResolveInstanceFlags(const PreparedRenderScene& preparedScene, const MeshDraw& draw) noexcept
{
	RhiRayTracingInstanceFlags flags = RhiRayTracingInstanceFlags::None;
	if (draw.MaterialSlot >= preparedScene.materials.size())
	{
		Diagnostics::Fatal(g_rayTracingTlasBuilderLogger, __FILE__, __LINE__, "TLAS input references a material outside the render scene.");
	}
	const MaterialData& material = preparedScene.materials[draw.MaterialSlot];
	if (material.bDoubleSided)
	{
		flags = flags | RhiRayTracingInstanceFlags::TriangleFacingCullDisable;
	}
	if (material.alphaMode == AlphaMode::Mask)
	{
		flags = flags | RhiRayTracingInstanceFlags::ForceNonOpaque;
	}
	return flags;
}

RayTracingTlasBuilder::RayTracingTlasBuilder(RenderHardwareInterface& renderHardwareInterface) noexcept :
	m_renderHardwareInterface(renderHardwareInterface)
{
}

RayTracingTlasBuilder::~RayTracingTlasBuilder() noexcept
{
	Clear();
}

void RayTracingTlasBuilder::Prepare(std::uint32_t instanceCapacity) noexcept
{
	const ERhiTlasBuildFlags buildFlags = ResolveTlasBuildFlags(m_renderHardwareInterface);
	EnsureResources(instanceCapacity, buildFlags);

	if (m_renderHardwareInterface.GetResourceService().GetAccelerationStructureAddress(m_buffers.Structure) == 0)
	{
		Diagnostics::Fatal(g_rayTracingTlasBuilderLogger, __FILE__, __LINE__, "TLAS storage has no GPU address.");
	}
}

void RayTracingTlasBuilder::Build(RenderCommandList& commandList, const PreparedRenderScene& preparedScene, RayTracingBlasCache& blasCache, PassExecutionDiagnostics* diagnostics) noexcept
{
	BuildState state;
	state.Instances.reserve(preparedScene.primitives.size());
	CollectInstances(commandList, preparedScene, blasCache, diagnostics, state);
	PrepareBuild(state);

	RecordBuild(commandList, state, diagnostics);

	m_builtInstanceCount = static_cast<std::uint32_t>(state.Instances.size());
}

void RayTracingTlasBuilder::CollectInstances(
    RenderCommandList& commandList,
    const PreparedRenderScene& preparedScene,
    RayTracingBlasCache& blasCache,
    PassExecutionDiagnostics* diagnostics,
    BuildState& state) noexcept
{
	for (const PreparedRenderPrimitive& primitive : preparedScene.primitives)
	{
		const MeshDraw& draw = primitive.Draw;
		const auto slot = primitive.Object.GetValue();

		const RayTracingBlasCache::BlasHandle blas = blasCache.EnsureBlas(commandList, preparedScene, draw, slot, diagnostics);

		commandList.TrackResource(blas.resource);
		if (blas.bBuiltThisFrame)
		{
			state.BuiltBlasResources.insert(blas.resource.Value);
		}
		const auto hitGroup = primitive.MaterialAlphaMode == AlphaMode::Mask ? RayTracingMaterialHitGroup::AlphaTested : RayTracingMaterialHitGroup::Opaque;

		state.Instances.push_back(
		    RhiRayTracingInstanceDesc{
		        .Transform = RhiRayTracingTransformPacking::PackCanonicalObjectToWorld(draw.Transform.WorldMatrix),
		        .InstanceID = slot,
		        .InstanceMask = 0xFFu,
		        .InstanceContributionToHitGroupIndex = static_cast<std::uint32_t>(hitGroup),
		        .Flags = ResolveInstanceFlags(preparedScene, draw),
		        .AccelerationStructure = blas.gpuAddress});
	}
}

void RayTracingTlasBuilder::PrepareBuild(BuildState& state) noexcept
{
	const auto flags = m_bResourcesAllowUpdate ? ERhiTlasBuildFlags::AllowUpdate : ERhiTlasBuildFlags::None;
	const auto count = static_cast<std::uint32_t>(state.Instances.size());
	const auto prebuild = EnsureResources(count, flags);

	RhiTlasService& tlasService = m_renderHardwareInterface.GetRayTracingService().GetTlasService();
	m_renderHardwareInterface.GetResourceService().ReleaseOwnedResource(m_instanceBuffer);
	m_instanceBuffer = tlasService.CreateTlasInstanceBuffer(count ? state.Instances.data() : nullptr, count, L"RayTracingTlasInstances");
	if (!m_instanceBuffer)
	{
		Diagnostics::Fatal(g_rayTracingTlasBuilderLogger, __FILE__, __LINE__, "TLAS instance-buffer allocation failed.");
	}

	const bool bCanRefitAllowUpdate = count != 0 && m_bResourcesAllowUpdate;
	const bool bCanRefitInstances = bCanRefitAllowUpdate && m_builtInstanceCount == count;
	const bool bCanRefit = bCanRefitInstances && prebuild.UpdateScratchDataSizeInBytes > 0;
	const auto buildMode = m_bResourcesAllowUpdate ? ERhiTlasBuildMode::BuildAllowUpdate : ERhiTlasBuildMode::Build;
	state.Mode = bCanRefit ? ERhiTlasBuildMode::Update : buildMode;
}

void RayTracingTlasBuilder::RecordBuild(RenderCommandList& commandList, const BuildState& state, PassExecutionDiagnostics* diagnostics) const noexcept
{
	for (void* resourceValue : state.BuiltBlasResources)
	{
		commandList.UnorderedAccessBarrier(RhiResourceHandle{resourceValue});
	}
	RhiResourceService& resourceService = m_renderHardwareInterface.GetResourceService();

	const char* scope = state.Mode == ERhiTlasBuildMode::Update ? "TLAS Refit" : "TLAS Build";
	auto tlasGpuScope = diagnostics != nullptr ? diagnostics->BeginGpuScope(scope) : ScopedGpuScope{};
	const auto instances = resourceService.GetResourceHandle(m_instanceBuffer);
	const auto scratch = resourceService.GetResourceHandle(m_buffers.Scratch);
	const auto structure = resourceService.GetResourceHandle(m_buffers.Structure);
	commandList.BuildTlas(instances, static_cast<std::uint32_t>(state.Instances.size()), scratch, structure, state.Mode);
}

void RayTracingTlasBuilder::Clear() noexcept
{
	m_renderHardwareInterface.GetResourceService().ReleaseOwnedResource(m_instanceBuffer);
	m_buffers.Release(m_renderHardwareInterface);
	m_instanceBuffer = {};
	m_bResourcesAllowUpdate = false;
	m_builtInstanceCount.reset();
}

RhiRayTracingAccelerationStructurePrebuildInfo RayTracingTlasBuilder::EnsureResources(std::uint32_t instanceCount, ERhiTlasBuildFlags buildFlags) noexcept
{
	auto& tlasService = m_renderHardwareInterface.GetRayTracingService().GetTlasService();
	const auto prebuild = tlasService.GetTlasPrebuildInfo(instanceCount, buildFlags);
	const auto scratchBytes = ResolveScratchSize(prebuild, buildFlags);
	if (prebuild.ResultDataMaxSizeInBytes == 0 || scratchBytes == 0)
	{
		Diagnostics::Fatal(g_rayTracingTlasBuilderLogger, __FILE__, __LINE__, "TLAS sizing produced an unusable resource layout.");
	}

	const bool bAllowUpdate = HasFlag(buildFlags, ERhiTlasBuildFlags::AllowUpdate);
	if (m_bResourcesAllowUpdate != bAllowUpdate)
	{
		m_buffers.Release(m_renderHardwareInterface);
		m_bResourcesAllowUpdate = bAllowUpdate;
	}
	if (m_buffers.Prepare(m_renderHardwareInterface, ERhiRayTracingAccelerationStructureType::TopLevel, scratchBytes, prebuild.ResultDataMaxSizeInBytes))
	{
		m_builtInstanceCount.reset();
	}
	return prebuild;
}
