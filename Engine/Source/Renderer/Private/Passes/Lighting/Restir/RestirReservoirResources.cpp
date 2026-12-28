// The reservoirs ReSTIR keeps per pixel: a frame's textures, the ones kept for the next frame and the lighting setup they were sampled from.

#include "Passes/Lighting/Restir/RestirReservoirResources.h"

#include "Core/Public/Hash/FnvHash.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/Lighting/Restir/Direct/DirectLightingSettings.h"
#include "Passes/Lighting/Restir/Indirect/IndirectLightingSettings.h"
#include "Passes/Lighting/Shadows/ShadowSettings.h"
#include "Scene/Frame/RenderSceneFrame.h"
#include "Scene/GpuScene/GpuSceneEmissiveTriangleBuffers.h"

// A reservoir stores the index of the light it sampled, so the lights of each kind and their order identify the domain.
static std::uint64_t HashRestirSampleDomain(const RenderSceneFrame& scene) noexcept
{
	std::uint64_t hash = Hash::kFnv64OffsetBasis;
	for (const std::size_t lightCount : {scene.DirectionalLights.size(), scene.PointLights.size(), scene.SpotLights.size(), scene.RectLights.size()})
	{
		hash = Hash::ContinueFnv1a64Value(hash, static_cast<std::uint64_t>(lightCount));
	}
	for (const RenderObjectId object : scene.LightObjects)
	{
		hash = Hash::ContinueFnv1a64Value(hash, object.GetValue());
	}
	hash = Hash::ContinueFnv1a64Value(hash, scene.Sky.bEnabled);
	hash = Hash::ContinueFnv1a64Value(hash, HashEmissiveInstanceSet(scene));
	hash = Hash::ContinueFnv1a64Value(hash, CVarRayTracedShadowMaxDistance.Get());
	hash = AppendDirectLightingHistoryInvalidationHash(hash);
	hash = AppendIndirectLightingHistoryInvalidationHash(hash);
	hash = Hash::ContinueFnv1a64Value(hash, CVarDirectShadows.Get());
	return Hash::FinalizeFnv1a64(hash);
}

void DiscardRestirHistoryOfChangedLighting(RestirLightingHistory& history, const RenderSceneFrame& scene) noexcept
{
	const std::uint64_t sampleDomain = HashRestirSampleDomain(scene);
	if (history.SampleDomain != sampleDomain)
	{
		history = {.SampleDomain = sampleDomain};
	}
}

struct ReservoirTextureDescs final
{
	FrameGraphTextureDesc Sample;
	FrameGraphTextureDesc Weight;
};

static ReservoirTextureDescs DescribeReservoirTextures(RenderViewportExtent extent, const std::string& name)
{
	return {
		.Sample = {.name = name + "Sample", .extent = extent, .format = PixelFormat::R32G32B32A32_Float},
		.Weight = {.name = name + "Weight", .extent = extent, .format = PixelFormat::R32G32B32A32_Float}};
}

RestirReservoirTextures CreateRestirReservoirTextures(FrameGraph& graph, RenderViewportExtent extent, const std::string& name)
{
	const ReservoirTextureDescs descs = DescribeReservoirTextures(extent, name);
	return {.Sample = graph.CreateTexture(descs.Sample), .Weight = graph.CreateTexture(descs.Weight)};
}

RestirReservoirTextures RegisterRestirReservoirHistory(FrameGraph& graph, const RestirReservoirHistory& history, RenderViewportExtent extent, const std::string& name)
{
	const ReservoirTextureDescs descs = DescribeReservoirTextures(extent, name);
	if (!IsHistoryValid(history.Sample, descs.Sample) || !IsHistoryValid(history.Weight, descs.Weight))
	{
		RestirReservoirTextures standIn = CreateRestirReservoirTextures(graph, extent, name);
		standIn.bValid = false;
		return standIn;
	}
	return {.Sample = graph.RegisterExternalTexture(history.Sample, descs.Sample.name), .Weight = graph.RegisterExternalTexture(history.Weight, descs.Weight.name)};
}

void QueueRestirReservoirExtraction(FrameGraph& graph, const RestirReservoirTextures& reservoir, RestirReservoirHistory& history)
{
	graph.QueueTextureExtraction(reservoir.Sample, &history.Sample);
	graph.QueueTextureExtraction(reservoir.Weight, &history.Weight);
}
