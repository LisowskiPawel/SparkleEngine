// The ReSTIR indirect sample: one light path, named by its random stream, as a reservoir proposes, stores and replays it.

#pragma once

#include "/Engine/Common/Color.hlsli"
#include "/Engine/Passes/Lighting/Restir/RestirReservoir.hlsli"
#include "/Engine/Passes/Lighting/PathTracing/PathLighting.hlsli"

Texture2D<uint> GBufferInstanceIdentity;

// The receiving surface replays the stored random stream: the random replay shift of Lin et al. 2022, "Generalized
// Resampled Importance Sampling". Its Jacobian is one because the sample is a point of primary sample space.
namespace IndirectReservoir
{
	// Every reuse replays two whole paths, so one neighbour buys more than further ones (RTXDI's ReSTIR PT default).
	static const uint SpatialNeighborCount = 1u;

	// Whole numbers below 2^24 survive the float payload exactly, so the frame index travels as two 16-bit words.
	float4 PackPathSeed(PathLighting::Seed seed)
	{
		const float4 pathSeed = float4(uint4(seed.PixelCoord, seed.FrameIndex & 0xFFFFu, seed.FrameIndex >> 16u));
		return pathSeed;
	}

	// A path that enters glass needs the whole material, which the G-buffer names by its instance.
	GBufferSurface LoadStartingSurface(uint2 pixelCoord)
	{
		GBufferSurface surface = LoadGBufferSurface(pixelCoord);
		if (surface.bValid)
		{
			const uint gpuSceneSlot = GBufferInstanceIdentity.Load(int3(pixelCoord, 0)) - 1u;
			surface.MaterialSlot = MeshInstances[gpuSceneSlot].MaterialSlot;
		}

		return surface;
	}

	PathLighting::Result ReplayPath(GBufferSurface surface, float4 packedSample)
	{
		const uint4 words = uint4(packedSample);
		const PathLighting::Seed seed = {words.xy, words.z | (words.w << 16u), 0u};
		const PathSurface startingSurface = PathLighting::MakeStartingSurface(surface);
		const PathLighting::Result replayPath = PathLighting::TraceSurfacePath(startingSurface, seed);
		return replayPath;
	}

	// This frame's one path is a uniform point of primary sample space: its source density is one, so its target is its
	// whole weight.
	RestirReservoir BuildInitialReservoir(GBufferSurface surface, uint2 pixelCoord)
	{
		const PathLighting::Seed seed = {pixelCoord, FrameIndex, 0u};
		const float4 packedSample = PackPathSeed(seed);
		const float targetPdf = EvaluateRestirTargetPdf(surface, packedSample, false);
		const RestirReservoir reservoir = {packedSample, targetPdf, targetPdf, 1.0f};
		return reservoir;
	}
}

// The target is the luminance of the path's whole contribution to the pixel, visibility included. Paths can be traced
// through this frame's scene only, so a change of the scene shows late where a path is reused over time.
float EvaluateRestirTargetPdf(GBufferSurface surface, float4 packedSample, bool bPreviousFrame)
{
	const PathLighting::Result path = IndirectReservoir::ReplayPath(surface, packedSample);
	const float restirTargetPdf = CommonColor::LuminanceRec709(path.DiffuseContribution + path.SpecularContribution);
	return restirTargetPdf;
}
