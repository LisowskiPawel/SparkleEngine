// The reservoirs ReSTIR keeps per pixel: a frame's textures, the ones kept for the next frame and the lighting setup they were sampled from.

#include "Passes/Lighting/Restir/RestirReservoirResources.h"

#include "Core/Public/Hash/FnvHash.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/Lighting/DirectLightingSettings.h"
#include "Passes/Lighting/PathTracing/PathLightingSettings.h"
#include "Passes/Lighting/Restir/Direct/RestirDirectSettings.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectSettings.h"
#include "Passes/Lighting/Shadows/ShadowSettings.h"
#include "Scene/Frame/RenderSceneFrameLights.h"
#include "Scene/Materials/MaterialEmissionSettings.h"

// A reservoir stores the index of the light it sampled, so the lights of each kind and their order identify the domain.
static std::uint64_t HashRestirSampleDomain(const RenderLightRows& rows, bool bSkyEnabled) noexcept
{
	std::uint64_t hash = Hash::kFnv64OffsetBasis;
	for (const std::size_t lightCount : {rows.Directional.size(), rows.Point.size(), rows.Spot.size(), rows.Rect.size()})
	{
		hash = Hash::ContinueFnv1a64Value(hash, static_cast<std::uint64_t>(lightCount));
	}

	for (const RenderObjectId object : rows.Objects)
	{
		const auto objectValue = object.GetValue();
		hash = Hash::ContinueFnv1a64Value(hash, objectValue);
	}

	hash = Hash::ContinueFnv1a64Value(hash, bSkyEnabled);

	const bool bEmissiveEnabled = CVarEmissiveEnabled.Get();
	hash = Hash::ContinueFnv1a64Value(hash, bEmissiveEnabled);

	const float maxShadowDistance = CVarRayTracedShadowMaxDistance.Get();
	hash = Hash::ContinueFnv1a64Value(hash, maxShadowDistance);
	hash = AppendDirectLightingHistoryInvalidationHash(hash);
	hash = AppendRestirDirectHistoryInvalidationHash(hash);
	hash = AppendPathLightingHistoryInvalidationHash(hash);
	hash = AppendRestirIndirectHistoryInvalidationHash(hash);

	const bool bDirectShadows = CVarDirectShadows.Get();
	hash = Hash::ContinueFnv1a64Value(hash, bDirectShadows);
	const std::uint64_t hashRestirSampleDomain = Hash::FinalizeFnv1a64(hash);
	return hashRestirSampleDomain;
}

void DiscardRestirHistoryOfChangedLighting(RestirLightingHistory& history, const RenderLightRows& rows, bool bSkyEnabled) noexcept
{
	const std::uint64_t sampleDomain = HashRestirSampleDomain(rows, bSkyEnabled);
	const bool bSampleDomainDiffers = history.SampleDomain != sampleDomain;
	if (bSampleDomainDiffers)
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
	ReservoirTextureDescs describeReservoirTextures = {
		.Sample = {.Name = name + "Sample", .Extent = extent, .Format = PixelFormat::R32G32B32A32_Float},
		.Weight = {.Name = name + "Weight", .Extent = extent, .Format = PixelFormat::R32G32B32A32_Float}};
	return describeReservoirTextures;
}

RestirReservoirTextures CreateRestirReservoirTextures(FrameGraph& graph, RenderViewportExtent extent, const std::string& name)
{
	const ReservoirTextureDescs descs = DescribeReservoirTextures(extent, name);
	RestirReservoirTextures restirReservoirTextures = {.Sample = graph.CreateTexture(descs.Sample), .Weight = graph.CreateTexture(descs.Weight)};
	return restirReservoirTextures;
}

RestirReservoirTextures RegisterRestirReservoirHistory(FrameGraph& graph, const RestirReservoirHistory& history, RenderViewportExtent extent, const std::string& name)
{
	const ReservoirTextureDescs descs = DescribeReservoirTextures(extent, name);
	const bool bInvalidHistory = !IsHistoryValid(history.Sample, descs.Sample) || !IsHistoryValid(history.Weight, descs.Weight);
	if (bInvalidHistory)
	{
		RestirReservoirTextures standIn = CreateRestirReservoirTextures(graph, extent, name);
		standIn.bValid = false;
		return standIn;
	}

	RestirReservoirTextures registerRestirReservoirHistory = {
		.Sample = graph.RegisterExternalTexture(history.Sample, descs.Sample.Name),
		.Weight = graph.RegisterExternalTexture(history.Weight, descs.Weight.Name)};
	return registerRestirReservoirHistory;
}

void QueueRestirReservoirExtraction(FrameGraph& graph, const RestirReservoirTextures& reservoir, RestirReservoirHistory& history)
{
	graph.QueueTextureExtraction(reservoir.Sample, &history.Sample);
	graph.QueueTextureExtraction(reservoir.Weight, &history.Weight);
}
