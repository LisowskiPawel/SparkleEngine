// The acceleration structures rays are traced against: one top level over the frame's mesh instances and their bottom levels.

#include "Scene/RayTracing/RayTracingScene.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "FrameGraph/Execution/PassExecutionDiagnostics.h"
#include "RHI/Public/Commands/RhiCommandList.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/RayTracing/RhiAccelerationStructureAllocator.h"
#include "RHI/Public/Resources/RhiResourceAllocator.h"
#include "Scene/Frame/RenderGeometry.h"
#include "Scene/RayTracing/RayTracingSceneSettings.h"
#include "Shaders/RayTracing/RayTracingInstanceMasks.hlsli"

#include <algorithm>
#include <array>
#include <cassert>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_rayTracingSceneLogger, "Renderer.RayTracingScene");

// D3D12 and Vulkan acceleration-structure instances take a row-major 3x4 transform for column vectors.
// World matrices here multiply row vectors, so the instance transform is their affine transpose.
static std::array<float, 12> PackInstanceTransform(const DirectX::XMFLOAT4X4& objectToWorldMatrix) noexcept
{
	std::array<float, 12> instanceTransform = {
		objectToWorldMatrix._11,
		objectToWorldMatrix._21,
		objectToWorldMatrix._31,
		objectToWorldMatrix._41,
		objectToWorldMatrix._12,
		objectToWorldMatrix._22,
		objectToWorldMatrix._32,
		objectToWorldMatrix._42,
		objectToWorldMatrix._13,
		objectToWorldMatrix._23,
		objectToWorldMatrix._33,
		objectToWorldMatrix._43};
	return instanceTransform;
}

static RayTracingTraceMode SelectTraceMode(const RhiCapabilities& capabilities) noexcept
{
	const RhiRayTracingCapabilities& rayTracing = capabilities.RayTracing;
	const bool bDescriptorIndexing = capabilities.DescriptorIndexing.bNonUniformSampledImages && capabilities.DescriptorIndexing.bSupportsPartiallyBoundDescriptorArrays;
	const bool bCanTraceMaterials = rayTracing.bSupportsAccelerationStructure && bDescriptorIndexing;
	const bool bSupportsRayTracing = bCanTraceMaterials && rayTracing.bSupportsRayTracingPipeline;
	if (bSupportsRayTracing)
	{
		return RayTracingTraceMode::Pipeline;
	}

	const bool bSupportsInlineTracing = bCanTraceMaterials && rayTracing.bSupportsInlineRayQuery;
	if (bSupportsInlineTracing)
	{
		return RayTracingTraceMode::Inline;
	}

	return RayTracingTraceMode::None;
}

RayTracingScene::RayTracingScene(DynamicRhi& dynamicRhi, const GpuMeshCache& meshes) noexcept :
	m_dynamicRhi(dynamicRhi),
	m_traceMode(SelectTraceMode(dynamicRhi.GetCapabilities())),
	m_blasCache(dynamicRhi, meshes)
{
}

RayTracingScene::~RayTracingScene() noexcept
{
	Clear();
}

RhiOwnedResourceHandle RayTracingScene::Prepare(std::size_t instanceCount) noexcept
{
	const bool bGetCapabilities = static_cast<bool>(m_dynamicRhi.GetCapabilities().RayTracing.bSupportsAccelerationStructure);
	if (!bGetCapabilities)
	{
		Diagnostics::Fatal(g_rayTracingSceneLogger, __FILE__, __LINE__, "The device cannot build the acceleration structures the renderer traces against.");
	}

	ReserveTlas(static_cast<std::uint32_t>(instanceCount));
	const bool bMissingTlasAddress = m_dynamicRhi.GetResourceAllocator().GetAccelerationStructureAddress(m_tlasBuffers.Structure) == 0;
	if (bMissingTlasAddress)
	{
		Diagnostics::Fatal(g_rayTracingSceneLogger, __FILE__, __LINE__, "TLAS storage has no GPU address.");
	}

	return m_tlasBuffers.Structure;
}

void RayTracingScene::ReserveTlas(std::uint32_t instanceCount) noexcept
{
	const bool bAllowUpdate = CVarRayTracingTlasRefit.Get();
	const RhiTlasBuildFlags buildFlags = bAllowUpdate ? RhiTlasBuildFlags::AllowUpdate : RhiTlasBuildFlags::None;
	const RhiRayTracingAccelerationStructurePrebuildInfo prebuild = m_dynamicRhi.GetAccelerationStructureAllocator().GetTlasPrebuildInfo(instanceCount, buildFlags);
	const std::uint64_t scratchBytes = bAllowUpdate ? (std::max) (prebuild.ScratchDataSizeInBytes, prebuild.UpdateScratchDataSizeInBytes) : prebuild.ScratchDataSizeInBytes;
	const bool bInvalidPrebuild = prebuild.ResultDataMaxSizeInBytes == 0 || scratchBytes == 0;
	if (bInvalidPrebuild)
	{
		Diagnostics::Fatal(g_rayTracingSceneLogger, __FILE__, __LINE__, "TLAS sizing produced an unusable resource layout.");
	}

	const bool bBTlasAllowsUpdateDiffers = m_bTlasAllowsUpdate != bAllowUpdate;
	if (bBTlasAllowsUpdateDiffers)
	{
		m_tlasBuffers.Release(m_dynamicRhi);
		m_bTlasAllowsUpdate = bAllowUpdate;
	}

	const bool bStructureReplaced = m_tlasBuffers.Reserve(m_dynamicRhi, RhiRayTracingAccelerationStructureType::TopLevel, scratchBytes, prebuild.ResultDataMaxSizeInBytes);
	if (bStructureReplaced)
	{
		m_builtInstanceCount.reset();
	}

	m_bTlasCanRefit = bAllowUpdate && prebuild.UpdateScratchDataSizeInBytes > 0;
}

static RhiRayTracingInstanceFlags ResolveInstanceFlags(const RenderMaterial& material) noexcept
{
	RhiRayTracingInstanceFlags flags = RhiRayTracingInstanceFlags::None;
	if (material.bDoubleSided)
	{
		flags = flags | RhiRayTracingInstanceFlags::TriangleFacingCullDisable;
	}

	const bool bIsMask = material.AlphaMode == AlphaMode::Mask;
	if (bIsMask)
	{
		flags = flags | RhiRayTracingInstanceFlags::ForceNonOpaque;
	}

	return flags;
}

static std::uint32_t ResolveInstanceMask(const RenderMaterial& material) noexcept
{
	switch (material.Transparency)
	{
		case MaterialTransparency::SolidGlass:
			return RayTracingInstanceMaskSolidGlass;
		case MaterialTransparency::Blended:
			return RayTracingInstanceMaskBlended;
		default:
			return RayTracingInstanceMaskOpaque;
	}
}

std::vector<RhiRayTracingInstanceDesc> RayTracingScene::CollectInstances(RhiCommandList& commandList, const RenderGeometry& geometry, PassExecutionDiagnostics& diagnostics) noexcept
{
	const std::span<const RenderMaterial> materials = geometry.MaterialTable->GetMaterials();
	std::vector<RhiRayTracingInstanceDesc> instances;
	const auto meshInstanceCount = geometry.MeshInstances.size();
	instances.reserve(meshInstanceCount);
	std::vector<RhiResourceHandle> builtBlas;
	for (const MeshInstance& instance : geometry.MeshInstances)
	{
		const std::uint32_t slot = instance.Object.GetValue();
		assert(slot <= kRhiRayTracingMaxInstanceId);

		const RayTracingBlas blas = m_blasCache.EnsureBlas(commandList, instance, geometry.JointMatrices, diagnostics);
		commandList.TrackResource(blas.Resource);
		if (blas.bBuiltThisFrame)
		{
			builtBlas.push_back(blas.Resource);
		}

		const RenderMaterial& material = materials[instance.MaterialSlot];
		const RayTracingMaterialHitGroup hitGroup = material.AlphaMode == AlphaMode::Mask ? RayTracingMaterialHitGroup::AlphaTested : RayTracingMaterialHitGroup::Opaque;
		const RhiRayTracingInstanceFlags flags = ResolveInstanceFlags(material);
		instances.push_back(
			{.Transform = PackInstanceTransform(instance.ObjectToWorldMatrix),
				.InstanceID = slot,
				.InstanceMask = ResolveInstanceMask(material),
				.InstanceContributionToHitGroupIndex = static_cast<std::uint32_t>(hitGroup),
				.Flags = static_cast<std::uint32_t>(flags),
				.AccelerationStructure = blas.GpuAddress});
	}

	// The top-level build reads every bottom level this frame's commands have just written.
	for (const RhiResourceHandle blas : builtBlas)
	{
		commandList.UnorderedAccessBarrier(blas);
	}

	return instances;
}

void RayTracingScene::UploadInstances(std::span<const RhiRayTracingInstanceDesc> instances) noexcept
{
	RhiResourceAllocator& resources = m_dynamicRhi.GetResourceAllocator();
	resources.ReleaseOwnedResource(m_tlasInstanceBuffer);
	m_tlasInstanceBuffer = resources.CreateTlasInstanceBuffer(instances, L"RayTracingTlasInstances");
	const bool bHasTlasInstanceBuffer = static_cast<bool>(m_tlasInstanceBuffer);
	if (!bHasTlasInstanceBuffer)
	{
		Diagnostics::Fatal(g_rayTracingSceneLogger, __FILE__, __LINE__, "TLAS instance-buffer allocation failed.");
	}
}

void RayTracingScene::Build(RhiCommandList& commandList, const RenderGeometry& geometry, PassExecutionDiagnostics& diagnostics) noexcept
{
	m_blasCache.BeginFrame();
	const std::vector<RhiRayTracingInstanceDesc> instances = CollectInstances(commandList, geometry, diagnostics);
	m_blasCache.EndFrame();

	// Prepare reserved the top level for exactly these instances earlier in the frame.
	const std::uint32_t instanceCount = static_cast<std::uint32_t>(instances.size());
	UploadInstances(instances);

	const bool bSameInstanceCount = instanceCount != 0 && m_builtInstanceCount == instanceCount;
	const bool bRefit = m_bTlasCanRefit && bSameInstanceCount;
	const RhiTlasBuildMode fullBuildMode = m_bTlasAllowsUpdate ? RhiTlasBuildMode::BuildAllowUpdate : RhiTlasBuildMode::Build;

	RhiResourceAllocator& resources = m_dynamicRhi.GetResourceAllocator();
	const RhiResourceHandle instanceBuffer = resources.GetResourceHandle(m_tlasInstanceBuffer);
	const RhiResourceHandle scratch = resources.GetResourceHandle(m_tlasBuffers.Scratch);
	const RhiResourceHandle structure = resources.GetResourceHandle(m_tlasBuffers.Structure);
	const ScopedGpuEvent gpuScope = diagnostics.BeginGpuScope(bRefit ? "TLAS Refit" : "TLAS Build");
	commandList.BuildTlas(instanceBuffer, instanceCount, scratch, structure, bRefit ? RhiTlasBuildMode::Update : fullBuildMode);
	m_builtInstanceCount = instanceCount;
}

void RayTracingScene::Clear() noexcept
{
	m_blasCache.Clear();
	m_dynamicRhi.GetResourceAllocator().ReleaseOwnedResource(m_tlasInstanceBuffer);
	m_tlasInstanceBuffer = {};
	m_tlasBuffers.Release(m_dynamicRhi);
	m_bTlasAllowsUpdate = false;
	m_bTlasCanRefit = false;
	m_builtInstanceCount.reset();
}
