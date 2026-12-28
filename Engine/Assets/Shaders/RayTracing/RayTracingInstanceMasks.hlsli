// The instance masks by which a ray chooses the kinds of surface it can hit, shared by the C++ renderer and the shaders.

#pragma once

static const unsigned int RayTracingInstanceMaskOpaque = 1u;
// Glass that bounds a volume, where light refracts.
static const unsigned int RayTracingInstanceMaskSolidGlass = 2u;
// Thin glass and partly covering surfaces, which light passes in a straight line.
static const unsigned int RayTracingInstanceMaskBlended = 4u;
static const unsigned int RayTracingInstanceMaskTransmissive = RayTracingInstanceMaskSolidGlass | RayTracingInstanceMaskBlended;
static const unsigned int RayTracingInstanceMaskAll = RayTracingInstanceMaskOpaque | RayTracingInstanceMaskTransmissive;
