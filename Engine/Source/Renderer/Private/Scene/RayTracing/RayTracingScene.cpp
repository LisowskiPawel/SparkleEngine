#include "PCH.h"

#include "Scene/RayTracing/RayTracingScene.h"

#include "RHI/Public/Commands/RhiCommandList.h"
#include "Meshes/GpuMeshCache.h"
#include "Scene/RayTracing/RayTracingBlasCache.h"
#include "Scene/RayTracing/RayTracingTlasBuilder.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "Scene/Preparation/PreparedRenderScene.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_renderRayTracingSceneLogger, "Renderer.RayTracingScene");

static RayTracingTraceMode SelectExecutionFrontend(const RhiCapabilities& capabilities) noexcept
{
	const RhiRayTracingCapabilities& rayTracing = capabilities.RayTracing;
	const auto& descriptorIndexing = capabilities.DescriptorIndexing;
	const bool bDescriptorIndexing = descriptorIndexing.bNonUniformSampledImages && descriptorIndexing.bSupportsPartiallyBoundDescriptorArrays;
	const bool bSharedRequirements = rayTracing.bSupportsAccelerationStructure && bDescriptorIndexing;
	if (bSharedRequirements && rayTracing.bSupportsRayTracingPipeline)
	{
		return RayTracingTraceMode::Pipeline;
	}
	if (bSharedRequirements && rayTracing.bSupportsInlineRayQuery)
	{
		return RayTracingTraceMode::Inline;
	}
	return RayTracingTraceMode::None;
}

RayTracingScene::RayTracingScene(DynamicRhi& rhi, const GpuMeshCache& meshes) noexcept
{
	const RhiCapabilities& capabilities = rhi.GetCapabilities();
	m_executionFrontend = SelectExecutionFrontend(capabilities);
	if (!capabilities.RayTracing.bSupportsAccelerationStructure)
	{
		return;
	}

	m_blasCache = std::make_unique<RayTracingBlasCache>(rhi, meshes);
	m_tlasBuilder = std::make_unique<RayTracingTlasBuilder>(rhi);
}

RayTracingScene::~RayTracingScene() noexcept = default;

RhiOwnedResourceHandle RayTracingScene::Prepare(const PreparedRenderScene& preparedScene) noexcept
{
	if (m_tlasBuilder == nullptr)
	{
		Diagnostics::Fatal(g_renderRayTracingSceneLogger, __FILE__, __LINE__, "Ray-tracing scene has no TLAS builder.");
	}
	const auto instanceCount = static_cast<std::uint32_t>(preparedScene.primitives.size());
	m_tlasBuilder->Prepare(instanceCount);
	return m_tlasBuilder->GetResource();
}

void RayTracingScene::Build(RhiCommandList& commandList, const PreparedRenderScene& preparedScene, PassExecutionDiagnostics* diagnostics) noexcept
{
	if (m_blasCache == nullptr || m_tlasBuilder == nullptr)
	{
		Diagnostics::Fatal(g_renderRayTracingSceneLogger, __FILE__, __LINE__, "Ray-tracing scene build has no BLAS cache or TLAS builder.");
	}

	m_blasCache->BeginFrame();

	m_tlasBuilder->Build(commandList, preparedScene, *m_blasCache, diagnostics);

	m_blasCache->EndFrame();
}

void RayTracingScene::Clear() noexcept
{
	if (m_tlasBuilder != nullptr)
	{
		m_tlasBuilder->Clear();
	}

	if (m_blasCache != nullptr)
	{
		m_blasCache->Clear();
	}
}
