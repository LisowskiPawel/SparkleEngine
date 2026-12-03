#include "PCH.h"

#include "Scene/RayTracing/RenderRayTracingScene.h"

#include "RHI/Public/Commands/RenderCommandList.h"
#include "Meshes/GpuMeshCache.h"
#include "RayTracing/Acceleration/RayTracingBlasCache.h"
#include "RayTracing/Acceleration/RayTracingTlasBuilder.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"
#include "Scene/Preparation/PreparedRenderScene.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_renderRayTracingSceneLogger, "Renderer.RenderRayTracingScene");

static RayTracingExecutionFrontend SelectExecutionFrontend(const RhiCapabilities& capabilities) noexcept
{
	const RhiRayTracingCapabilities& rayTracing = capabilities.RayTracing;
	const auto& descriptorIndexing = capabilities.DescriptorIndexing;
	const bool bDescriptorIndexing = descriptorIndexing.bNonUniformSampledImages && descriptorIndexing.bSupportsPartiallyBoundDescriptorArrays;
	const bool bSharedRequirements = rayTracing.bSupportsAccelerationStructure && bDescriptorIndexing;
	if (bSharedRequirements && rayTracing.bSupportsRayTracingPipeline)
	{
		return RayTracingExecutionFrontend::Pipeline;
	}
	if (bSharedRequirements && rayTracing.bSupportsInlineRayQuery)
	{
		return RayTracingExecutionFrontend::Inline;
	}
	return RayTracingExecutionFrontend::None;
}

RenderRayTracingScene::RenderRayTracingScene(RenderHardwareInterface& renderHardwareInterface, const GpuMeshCache& meshes) noexcept
{
	const RhiCapabilities& capabilities = renderHardwareInterface.GetCapabilities();
	m_executionFrontend = SelectExecutionFrontend(capabilities);
	if (!capabilities.RayTracing.bSupportsAccelerationStructure)
	{
		return;
	}

	m_blasCache = std::make_unique<RayTracingBlasCache>(renderHardwareInterface, meshes);
	m_tlasBuilder = std::make_unique<RayTracingTlasBuilder>(renderHardwareInterface);
}

RenderRayTracingScene::~RenderRayTracingScene() noexcept = default;

std::uint64_t RenderRayTracingScene::GetGraphGeneration() const noexcept
{
	return m_executionFrontend == RayTracingExecutionFrontend::Pipeline ? m_shaderTablePlan.GetGeneration() : 0u;
}

RenderRayTracingFrameBindings RenderRayTracingScene::Prepare(const PreparedRenderScene& preparedScene) noexcept
{
	if (m_tlasBuilder == nullptr)
	{
		Diagnostics::Fatal(g_renderRayTracingSceneLogger, __FILE__, __LINE__, "Ray-tracing scene has no TLAS builder.");
	}
	const auto instanceCount = static_cast<std::uint32_t>(preparedScene.rayTracingInstances.size());
	m_tlasBuilder->Prepare(instanceCount);
	return {.TlasResource = m_tlasBuilder->GetResource(), .EstimatedInstanceCount = instanceCount};
}

void RenderRayTracingScene::Build(RenderCommandList& commandList, const PreparedRenderScene& preparedScene, PassExecutionDiagnostics* diagnostics) noexcept
{
	if (m_blasCache == nullptr || m_tlasBuilder == nullptr)
	{
		Diagnostics::Fatal(g_renderRayTracingSceneLogger, __FILE__, __LINE__, "Ray-tracing scene build has no BLAS cache or TLAS builder.");
	}

	m_blasCache->BeginFrame();

	m_tlasBuilder->Build(commandList, preparedScene, *m_blasCache, m_shaderTablePlan, diagnostics);

	m_blasCache->EndFrame();
}

void RenderRayTracingScene::Clear() noexcept
{
	m_shaderTablePlan.Clear();
	if (m_tlasBuilder != nullptr)
	{
		m_tlasBuilder->Clear();
	}

	if (m_blasCache != nullptr)
	{
		m_blasCache->Clear();
	}
}

void RenderRayTracingScene::SynchronizeShaderTablePlan(std::span<const RenderPrimitive> primitives, const RenderMaterialTable& materials) noexcept
{
	m_shaderTablePlan.Synchronize(primitives, materials);
}
