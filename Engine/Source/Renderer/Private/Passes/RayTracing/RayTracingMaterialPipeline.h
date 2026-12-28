// What every shader that traces the scene and its materials shares: the device features it needs, and the miss and hit shaders of its pipeline.

#pragma once

#include "FrameGraph/Pipeline/RayTracingPipelineInitializer.h"
#include "RHI/Public/Shaders/GlobalShaderMapFormat.h"

#include <cstdint>

inline constexpr ShaderFeatureFlags kSceneTracingShaderFeatures = static_cast<ShaderFeatureFlags>(
	static_cast<std::uint32_t>(ShaderFeatureFlags::UsesAccelerationStructure) | static_cast<std::uint32_t>(ShaderFeatureFlags::UsesDescriptorIndexing));
inline constexpr ShaderFeatureFlags kInlineSceneTracingShaderFeatures = static_cast<ShaderFeatureFlags>(
	static_cast<std::uint32_t>(kSceneTracingShaderFeatures) | static_cast<std::uint32_t>(ShaderFeatureFlags::UsesInlineRayQuery));

RayTracingPipelineInitializer MakeRayTracingMaterialPipeline(const ShaderRegistrationDesc& rayGeneration);
