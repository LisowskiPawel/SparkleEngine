#include "Passes/GBuffer/GBufferRenderTargets.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/FrameGraphTextureDesc.h"
#include "Passes/GBuffer/GBufferFormats.h"

#include <array>

static FrameGraphTextureHandle CreateGBufferColor(FrameGraph& graph, const char* name, RenderViewportExtent sceneExtent, PixelFormat format, std::array<float, 4> clearColor)
{
	FrameGraphTextureDesc desc = FrameGraphTextureDesc::CreateColor(name, sceneExtent.Width, sceneExtent.Height, format);
	desc.clearColor = clearColor;
	return graph.CreateTexture(desc);
}

static FrameGraphTextureHandle CreateGBufferDeviceZ(FrameGraph& graph, RenderViewportExtent sceneExtent, GBufferAlgorithm algorithm)
{
	switch (algorithm)
	{
		case GBufferAlgorithm::RayTracing:
		{
			const FrameGraphTextureDesc desc = FrameGraphTextureDesc::CreateColor("GBufferDeviceZ", sceneExtent.Width, sceneExtent.Height, GBufferFormats::RayTracingDeviceZ);
			return graph.CreateTexture(desc);
		}
		case GBufferAlgorithm::Rasterized:
		{
			const FrameGraphTextureDesc desc = FrameGraphTextureDesc::CreateDepthTarget("GBufferDeviceZ", sceneExtent.Width, sceneExtent.Height, GBufferFormats::RasterizedDeviceZ);
			return graph.CreateTexture(desc);
		}
		default:
			throw Diagnostics::Error("GBuffer target creation received an invalid algorithm.");
	}
}

void CreateGBufferRenderTargets(FrameGraph& graph, RenderViewportExtent sceneExtent, GBufferAlgorithm algorithm, RenderFrameGraphResources& resources)
{
	GBufferRenderTargets& targets = resources.Transient.GBuffer;

	targets.BaseColor = CreateGBufferColor(graph, "GBufferBaseColor", sceneExtent, GBufferFormats::BaseColor, {0.0f, 0.0f, 0.0f, 1.0f});

	targets.WorldNormal = CreateGBufferColor(graph, "GBufferWorldNormal", sceneExtent, GBufferFormats::WorldNormal, {0.0f, 0.0f, 1.0f, 0.0f});
	targets.WorldTangent = CreateGBufferColor(graph, "GBufferWorldTangent", sceneExtent, GBufferFormats::WorldTangent, {0.0f, 0.0f, 0.0f, 0.0f});

	targets.Material = CreateGBufferColor(graph, "GBufferMaterial", sceneExtent, GBufferFormats::Material, {0.0f, 1.0f, 1.0f, 0.04f});

	targets.Emissive = CreateGBufferColor(graph, "GBufferEmissive", sceneExtent, GBufferFormats::Emissive, {0.0f, 0.0f, 0.0f, 0.0f});

	targets.Subsurface = CreateGBufferColor(graph, "GBufferSubsurface", sceneExtent, GBufferFormats::Subsurface, {0.0f, 0.0f, 0.0f, 0.0f});

	targets.MotionVector = CreateGBufferColor(graph, "GBufferMotionVector", sceneExtent, GBufferFormats::MotionVector, {0.0f, 0.0f, 0.0f, 0.0f});

	targets.InstanceIdentity = CreateGBufferColor(graph, "GBufferInstanceIdentity", sceneExtent, GBufferFormats::InstanceIdentity, {0.0f, 0.0f, 0.0f, 0.0f});

	targets.DeviceZ = CreateGBufferDeviceZ(graph, sceneExtent, algorithm);
}
