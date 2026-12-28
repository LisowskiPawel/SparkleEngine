// The GBuffer: the per-pixel surface description every lighting and visualization pass reads, for this frame and the one before.

#include "Passes/GBuffer/GBufferResources.h"

#include "FrameGraph/FrameGraph.h"
#include "Passes/GBuffer/GBufferSettings.h"

#include <array>

static FrameGraphTextureDesc DescribeGBufferColor(const char* name, RenderViewportExtent sceneExtent, PixelFormat format, std::array<float, 4> clearColor = {})
{
	FrameGraphTextureDesc describeGBufferColor = {.Name = name, .Extent = sceneExtent, .Format = format, .ClearColor = clearColor};
	return describeGBufferColor;
}

// Rasterization depth-tests against device Z; ray tracing writes it as an ordinary color value.
static FrameGraphTextureHandle CreateGBufferDeviceZ(FrameGraph& graph, RenderViewportExtent sceneExtent)
{
	const bool bDepthTested = GetGBufferAlgorithm() == GBufferAlgorithm::Rasterized;
	const PixelFormat format = bDepthTested ? PixelFormat::D32_Float : PixelFormat::R32_Float;
	auto gBufferDeviceZ = graph.CreateTexture({.Name = "GBufferDeviceZ", .Extent = sceneExtent, .Format = format, .bDepthStencil = bDepthTested});
	return gBufferDeviceZ;
}

static FrameGraphTextureHandle RegisterPreviousTexture(FrameGraph& graph, const PooledResourceRef& history, FrameGraphTextureDesc desc, bool& bValid)
{
	desc.Name = "Previous" + desc.Name;
	const bool bIsHistoryValid = IsHistoryValid(history, desc);
	if (bIsHistoryValid)
	{
		auto registerPreviousTexture = graph.RegisterExternalTexture(history, desc.Name);
		return registerPreviousTexture;
	}

	bValid = false;

	auto registerPreviousTexture = graph.CreateTexture(desc);
	return registerPreviousTexture;
}

GBufferTextures CreateGBufferTextures(FrameGraph& graph, RenderViewportExtent sceneExtent, const GBufferHistory& history)
{
	const FrameGraphTextureDesc baseColor = DescribeGBufferColor("GBufferBaseColor", sceneExtent, PixelFormat::R8G8B8A8_UNorm);
	const FrameGraphTextureDesc worldPixelNormal = DescribeGBufferColor("GBufferWorldPixelNormal", sceneExtent, PixelFormat::R16G16B16A16_Float);
	const FrameGraphTextureDesc worldVertexNormal = DescribeGBufferColor("GBufferWorldVertexNormal", sceneExtent, PixelFormat::R16G16B16A16_Float);
	const FrameGraphTextureDesc material = DescribeGBufferColor("GBufferMaterial", sceneExtent, PixelFormat::R8G8B8A8_UNorm, {0.0f, 1.0f, 0.04f, 0.0f});
	const FrameGraphTextureDesc subsurface = DescribeGBufferColor("GBufferSubsurface", sceneExtent, PixelFormat::R8G8B8A8_UNorm);
	const FrameGraphTextureDesc sceneDepth = DescribeGBufferColor("SceneDepth", sceneExtent, PixelFormat::R32_Float, {0.0f, 0.0f, 0.0f, 1.0f});

	GBufferTextures gbuffer;
	gbuffer.BaseColor = graph.CreateTexture(baseColor);
	gbuffer.WorldPixelNormal = graph.CreateTexture(worldPixelNormal);
	gbuffer.WorldVertexNormal = graph.CreateTexture(worldVertexNormal);
	gbuffer.Material = graph.CreateTexture(material);
	const auto emissiveDesc = DescribeGBufferColor("GBufferEmissive", sceneExtent, PixelFormat::R32G32B32A32_Float);
	gbuffer.Emissive = graph.CreateTexture(emissiveDesc);
	gbuffer.Subsurface = graph.CreateTexture(subsurface);
	const auto motionVectorDesc = DescribeGBufferColor("GBufferMotionVector", sceneExtent, PixelFormat::R16G16_Float);
	gbuffer.MotionVector = graph.CreateTexture(motionVectorDesc);
	const auto instanceIdentityDesc = DescribeGBufferColor("GBufferInstanceIdentity", sceneExtent, PixelFormat::R32_UInt);
	gbuffer.InstanceIdentity = graph.CreateTexture(instanceIdentityDesc);
	gbuffer.DeviceZ = CreateGBufferDeviceZ(graph, sceneExtent);
	gbuffer.SceneDepth = graph.CreateTexture(sceneDepth);

	PreviousGBufferTextures& previous = gbuffer.Previous;
	previous.BaseColor = RegisterPreviousTexture(graph, history.BaseColor, baseColor, previous.bValid);
	previous.WorldPixelNormal = RegisterPreviousTexture(graph, history.WorldPixelNormal, worldPixelNormal, previous.bValid);
	previous.WorldVertexNormal = RegisterPreviousTexture(graph, history.WorldVertexNormal, worldVertexNormal, previous.bValid);
	previous.Material = RegisterPreviousTexture(graph, history.Material, material, previous.bValid);
	previous.Subsurface = RegisterPreviousTexture(graph, history.Subsurface, subsurface, previous.bValid);
	previous.SceneDepth = RegisterPreviousTexture(graph, history.SceneDepth, sceneDepth, previous.bValid);
	return gbuffer;
}

void QueueGBufferExtraction(FrameGraph& graph, const GBufferTextures& gbuffer, GBufferHistory& history)
{
	graph.QueueTextureExtraction(gbuffer.BaseColor, &history.BaseColor);
	graph.QueueTextureExtraction(gbuffer.WorldPixelNormal, &history.WorldPixelNormal);
	graph.QueueTextureExtraction(gbuffer.WorldVertexNormal, &history.WorldVertexNormal);
	graph.QueueTextureExtraction(gbuffer.Material, &history.Material);
	graph.QueueTextureExtraction(gbuffer.Subsurface, &history.Subsurface);
	graph.QueueTextureExtraction(gbuffer.SceneDepth, &history.SceneDepth);
}
