// What one view keeps from its previous frame. Each feature owns its record; the frame graph only reads and refills them.

#pragma once

#include "FrameGraph/Resources/PooledResource.h"
#include "Passes/GBuffer/GBufferResources.h"
#include "Passes/Lighting/Denoising/Linear/LinearDenoisingResources.h"
#include "Passes/Lighting/Restir/RestirReservoirResources.h"

struct FrameHistory final
{
	GBufferHistory GBuffer;
	RestirLightingHistory RestirLighting;
	LinearDenoisingHistory LinearDenoising;
	// The exposure the previous frame adapted to.
	PooledResourceRef Exposure;
};
