// The GBuffer: the per-pixel surface description every lighting and visualization pass reads, for this frame and the one before.

#include "Passes/GBuffer/GBufferResources.h"

#include "FrameGraph/FrameGraph.h"
#include "Passes/GBuffer/GBufferSettings.h"

#include <array>

// Rasterization depth-tests against device Z; ray tracing writes it as an ordinary color value.
static FrameGraphTextureHandle CreateGBufferDeviceZ(FrameGraph& graph, RenderViewportExtent sceneExtent)
{
	const bool bDepthTested = GetGBufferAlgorithm() == GBufferAlgorithm::Rasterized;
	const PixelFormat format = bDepthTested ? PixelFormat::D32_Float : PixelFormat::R32_Float;
	auto gBufferDeviceZ = graph.CreateTexture({.Name = "GBufferDeviceZ", .Extent = sceneExtent, .Format = format, .bDepthStencil = bDepthTested});
	return gBufferDeviceZ;
}

GBufferTextures CreateGBufferTextures(FrameGraph& graph, RenderViewportExtent sceneExtent, const GBufferHistory& history)
{
	GBufferTextures gbuffer;
	PreviousGBufferTextures& previous = gbuffer.Previous;

	// Each surface channel has one format and extent across both frames.
	const auto createSurfaceTexture = [&](const char* name, PixelFormat format, FrameGraphTextureHandle& prior, const PooledResourceRef& stored, std::array<float, 4> clear = {})
	{
		FrameGraphTextureDesc desc{.Name = name, .Extent = sceneExtent, .Format = format, .ClearColor = clear};
		const FrameGraphTextureHandle current = graph.CreateTexture(desc);

		desc.Name = "Previous" + desc.Name;
		const bool bValid = IsHistoryValid(stored, desc);
		prior = bValid ? graph.RegisterExternalTexture(stored, desc.Name) : graph.CreateTexture(desc);
		previous.bValid = previous.bValid && bValid;
		return current;
	};

	gbuffer.BaseColor = createSurfaceTexture("GBufferBaseColor", PixelFormat::R8G8B8A8_UNorm, previous.BaseColor, history.BaseColor);
	gbuffer.WorldPixelNormal = createSurfaceTexture("GBufferWorldPixelNormal", PixelFormat::R16G16B16A16_Float, previous.WorldPixelNormal, history.WorldPixelNormal);
	gbuffer.WorldVertexNormal = createSurfaceTexture("GBufferWorldVertexNormal", PixelFormat::R16G16B16A16_Float, previous.WorldVertexNormal, history.WorldVertexNormal);
	gbuffer.Material = createSurfaceTexture("GBufferMaterial", PixelFormat::R8G8B8A8_UNorm, previous.Material, history.Material, {0.0f, 1.0f, 0.04f, 0.0f});
	gbuffer.Subsurface = createSurfaceTexture("GBufferSubsurface", PixelFormat::R8G8B8A8_UNorm, previous.Subsurface, history.Subsurface);
	gbuffer.SceneDepth = createSurfaceTexture("SceneDepth", PixelFormat::R32_Float, previous.SceneDepth, history.SceneDepth, {0.0f, 0.0f, 0.0f, 1.0f});

	gbuffer.Emissive = graph.CreateTexture({.Name = "GBufferEmissive", .Extent = sceneExtent, .Format = PixelFormat::R32G32B32A32_Float, .ClearColor = {}});
	gbuffer.MotionVector = graph.CreateTexture({.Name = "GBufferMotionVector", .Extent = sceneExtent, .Format = PixelFormat::R16G16_Float, .ClearColor = {}});
	gbuffer.InstanceIdentity = graph.CreateTexture({.Name = "GBufferInstanceIdentity", .Extent = sceneExtent, .Format = PixelFormat::R32_UInt, .ClearColor = {}});
	gbuffer.DeviceZ = CreateGBufferDeviceZ(graph, sceneExtent);
	return gbuffer;
}

void QueueGBufferExtraction(FrameGraph& graph, const GBufferSurfaceTextures& surface, GBufferHistory& history)
{
	graph.QueueTextureExtraction(surface.BaseColor, &history.BaseColor);
	graph.QueueTextureExtraction(surface.WorldPixelNormal, &history.WorldPixelNormal);
	graph.QueueTextureExtraction(surface.WorldVertexNormal, &history.WorldVertexNormal);
	graph.QueueTextureExtraction(surface.Material, &history.Material);
	graph.QueueTextureExtraction(surface.Subsurface, &history.Subsurface);
	graph.QueueTextureExtraction(surface.SceneDepth, &history.SceneDepth);
}
