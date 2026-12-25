#include "PCH.h"
#include "RHI/Public/RayTracing/RhiRayTracingService.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include "Scene/RayTracing/RayTracingTlasBuilder.h"
#include "Scene/RayTracing/RayTracingBlasCache.h"

#include "RHI/Public/Commands/RhiCommandList.h"
#include "Scene/RayTracing/RayTracingSceneSettings.h"
#include "FrameGraph/Execution/PassExecutionDiagnostics.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/RayTracing/RhiRayTracingTransformPacking.h"
#include "Scene/Preparation/PreparedRenderScene.h"
#include "Scene/RayTracing/RayTracingMaterialHitGroup.h"

#include <algorithm>
#include <cassert>
#include <unordered_set>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_rayTracingTlasBuilderLogger, "Renderer.RayTracing.TlasBuilder");

struct RayTracingTlasBuilder::BuildState final
{
	std::vector<RhiRayTracingInstanceDesc> Instances;
	std::unordered_set<void*> BuiltBlasResources;
	RhiTlasBuildMode Mode = RhiTlasBuildMode::Build;
};

RhiTlasBuildFlags RayTracingTlasBuilder::ResolveTlasBuildFlags(DynamicRhi& rhi) noexcept
{
	const bool bSupportsAccelerationStructure = rhi.GetCapabilities().RayTracing.bSupportsAccelerationStructure;
	return CVarRayTracingTlasRefit.Get() && bSupportsAccelerationStructure ? RhiTlasBuildFlags::AllowUpdate : RhiTlasBuildFlags::None;
}

std::uint64_t RayTracingTlasBuilder::ResolveScratchSize(const RhiRayTracingAccelerationStructurePrebuildInfo& prebuildInfo, RhiTlasBuildFlags buildFlags) noexcept
{
	if (!HasFlag(buildFlags, RhiTlasBuildFlags::AllowUpdate))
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
	const RenderMaterial& material = preparedScene.materials[draw.MaterialSlot];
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

RayTracingTlasBuilder::RayTracingTlasBuilder(DynamicRhi& rhi) noexcept :
	m_rhi(rhi)
{
}

RayTracingTlasBuilder::~RayTracingTlasBuilder() noexcept
{
	Clear();
}

void RayTracingTlasBuilder::Prepare(std::uint32_t instanceCapacity) noexcept
{
	const RhiTlasBuildFlags buildFlags = ResolveTlasBuildFlags(m_rhi);
	EnsureResources(instanceCapacity, buildFlags);

	if (m_rhi.GetResourceService().GetAccelerationStructureAddress(m_buffers.Structure) == 0)
	{
		Diagnostics::Fatal(g_rayTracingTlasBuilderLogger, __FILE__, __LINE__, "TLAS storage has no GPU address.");
	}
}

void RayTracingTlasBuilder::Build(RhiCommandList& commandList, const PreparedRenderScene& preparedScene, RayTracingBlasCache& blasCache, PassExecutionDiagnostics* diagnostics) noexcept
{
	BuildState state;
	state.Instances.reserve(preparedScene.primitives.size());
	CollectInstances(commandList, preparedScene, blasCache, diagnostics, state);
	PrepareBuild(state);

	RecordBuild(commandList, state, diagnostics);

	m_builtInstanceCount = static_cast<std::uint32_t>(state.Instances.size());
}

void RayTracingTlasBuilder::CollectInstances(
	RhiCommandList& commandList,
	const PreparedRenderScene& preparedScene,
	RayTracingBlasCache& blasCache,
	PassExecutionDiagnostics* diagnostics,
	BuildState& state) noexcept
{
	for (const PreparedRenderPrimitive& primitive : preparedScene.primitives)
	{
		const MeshDraw& draw = primitive.Draw;
		const auto slot = primitive.Object.GetValue();
		assert(slot <= kRhiRayTracingMaxInstanceId);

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
				.Flags = static_cast<std::uint32_t>(ResolveInstanceFlags(preparedScene, draw)),
				.AccelerationStructure = blas.gpuAddress
			});
	}
}

void RayTracingTlasBuilder::PrepareBuild(BuildState& state) noexcept
{
	const auto flags = m_bResourcesAllowUpdate ? RhiTlasBuildFlags::AllowUpdate : RhiTlasBuildFlags::None;
	const auto count = static_cast<std::uint32_t>(state.Instances.size());
	const auto prebuild = EnsureResources(count, flags);

	RhiResourceService& resourceService = m_rhi.GetResourceService();
	resourceService.ReleaseOwnedResource(m_instanceBuffer);
	m_instanceBuffer = resourceService.CreateTlasInstanceBuffer(state.Instances, L"RayTracingTlasInstances");
	if (!m_instanceBuffer)
	{
		Diagnostics::Fatal(g_rayTracingTlasBuilderLogger, __FILE__, __LINE__, "TLAS instance-buffer allocation failed.");
	}

	const bool bCanRefitAllowUpdate = count != 0 && m_bResourcesAllowUpdate;
	const bool bCanRefitInstances = bCanRefitAllowUpdate && m_builtInstanceCount == count;
	const bool bCanRefit = bCanRefitInstances && prebuild.UpdateScratchDataSizeInBytes > 0;
	const auto buildMode = m_bResourcesAllowUpdate ? RhiTlasBuildMode::BuildAllowUpdate : RhiTlasBuildMode::Build;
	state.Mode = bCanRefit ? RhiTlasBuildMode::Update : buildMode;
}

void RayTracingTlasBuilder::RecordBuild(RhiCommandList& commandList, const BuildState& state, PassExecutionDiagnostics* diagnostics) const noexcept
{
	for (void* resourceValue : state.BuiltBlasResources)
	{
		commandList.UnorderedAccessBarrier(RhiResourceHandle{resourceValue});
	}
	RhiResourceService& resourceService = m_rhi.GetResourceService();

	const char* scope = state.Mode == RhiTlasBuildMode::Update ? "TLAS Refit" : "TLAS Build";
	auto tlasGpuScope = diagnostics != nullptr ? diagnostics->BeginGpuScope(scope) : ScopedGpuEvent{};
	const auto instances = resourceService.GetResourceHandle(m_instanceBuffer);
	const auto scratch = resourceService.GetResourceHandle(m_buffers.Scratch);
	const auto structure = resourceService.GetResourceHandle(m_buffers.Structure);
	commandList.BuildTlas(instances, static_cast<std::uint32_t>(state.Instances.size()), scratch, structure, state.Mode);
}

void RayTracingTlasBuilder::Clear() noexcept
{
	m_rhi.GetResourceService().ReleaseOwnedResource(m_instanceBuffer);
	m_buffers.Release(m_rhi);
	m_instanceBuffer = {};
	m_bResourcesAllowUpdate = false;
	m_builtInstanceCount.reset();
}

RhiRayTracingAccelerationStructurePrebuildInfo RayTracingTlasBuilder::EnsureResources(std::uint32_t instanceCount, RhiTlasBuildFlags buildFlags) noexcept
{
	const auto prebuild = m_rhi.GetRayTracingService().GetTlasPrebuildInfo(instanceCount, buildFlags);
	const auto scratchBytes = ResolveScratchSize(prebuild, buildFlags);
	if (prebuild.ResultDataMaxSizeInBytes == 0 || scratchBytes == 0)
	{
		Diagnostics::Fatal(g_rayTracingTlasBuilderLogger, __FILE__, __LINE__, "TLAS sizing produced an unusable resource layout.");
	}

	const bool bAllowUpdate = HasFlag(buildFlags, RhiTlasBuildFlags::AllowUpdate);
	if (m_bResourcesAllowUpdate != bAllowUpdate)
	{
		m_buffers.Release(m_rhi);
		m_bResourcesAllowUpdate = bAllowUpdate;
	}
	if (m_buffers.Prepare(m_rhi, RhiRayTracingAccelerationStructureType::TopLevel, scratchBytes, prebuild.ResultDataMaxSizeInBytes))
	{
		m_builtInstanceCount.reset();
	}
	return prebuild;
}
