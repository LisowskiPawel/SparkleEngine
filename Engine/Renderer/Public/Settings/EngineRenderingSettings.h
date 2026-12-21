#pragma once

#include "Core/Public/Console/CVarControl.h"

#include "Renderer/Public/Settings/EngineRenderingDisplayTypes.h"
#include "Renderer/Public/Settings/EngineRenderingRayReconstructionTypes.h"
#include "Renderer/Public/Settings/EngineRenderingRayTracingTypes.h"
#include "Renderer/Public/Settings/EngineRenderingUpscalingTypes.h"
#include "RendererAPI.h"

#include <span>

struct EngineRenderingSettingsState final
{
	bool bVSync = true;
	bool bPreferHighPerformanceAdapter = true;
	EngineToneMapper ToneMapper = EngineToneMapper::AcesApprox;
	EngineExposureSettings Exposure;
	EUpscalerProviderKind UpscalerProvider = EUpscalerProviderKind::Linear;
	EUpscalerQualityMode UpscalerQualityMode = EUpscalerQualityMode::NativeAA;
	EngineRayReconstructionMode RayReconstructionMode = EngineRayReconstructionMode::Off;
	GBufferAlgorithm SelectedGBufferAlgorithm = GBufferAlgorithm::Rasterized;
	bool bMeshAutoBatching = true;
	bool bRefitTlas = true;
};

namespace EngineRenderingConfig
{
	SPARKLE_RENDERER_API void Apply(std::span<const CVarControlEntry> entries);
	SPARKLE_RENDERER_API std::vector<CVarControlEntry> Encode(const EngineRenderingSettingsState& state);
}
