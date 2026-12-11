#pragma once

#include "RHI/Public/Diagnostics/ExternalCaptureProvider.h"
#include "Core/Public/Console/CVarControl.h"

#include "Renderer/Public/Settings/EngineRenderingDisplayTypes.h"
#include "Renderer/Public/Settings/EngineRenderingRayReconstructionTypes.h"
#include "Renderer/Public/Settings/EngineRenderingRayTracingTypes.h"
#include "Renderer/Public/Settings/EngineRenderingUpscalingTypes.h"
#include "RendererAPI.h"

#include <cstdint>
#include <span>

struct EngineRenderingSettingsState final
{
	bool bVSync = true;
	bool bPreferHighPerformanceAdapter = true;
	EngineToneMapper ToneMapper = EngineToneMapper::AcesApprox;
	EngineExposureMode ExposureMode = EngineExposureMode::Automatic;
	EngineExposureMeteringMethod ExposureMeteringMethod = EngineExposureMeteringMethod::Histogram;
	float ManualExposure = 1.0f;
	float ExposureCompensation = 0.0f;
	float ExposureTargetLuminance = 0.18f;
	float ExposureMin = 0.000001f;
	float ExposureMax = 65536.0f;
	float ExposureAdaptationSpeedUp = 3.0f;
	float ExposureAdaptationSpeedDown = 1.0f;
	EUpscalerProviderKind UpscalerProvider = EUpscalerProviderKind::Linear;
	EUpscalerQualityMode UpscalerQualityMode = EUpscalerQualityMode::NativeAA;
	EngineRayReconstructionMode RayReconstructionMode = EngineRayReconstructionMode::Off;
	GBufferAlgorithm SelectedGBufferAlgorithm = GBufferAlgorithm::Rasterized;
	bool bMeshAutoBatching = true;
	bool bRefitTlas = true;
#if SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING
	ExternalCaptureProvider StartupCaptureProvider = ExternalCaptureProvider::None;
	bool bCaptureToolsInstalled = false;
#endif
};

namespace EngineRenderingConfig
{
	SPARKLE_RENDERER_API void Apply(std::span<const CVarControlEntry> entries);
	SPARKLE_RENDERER_API std::vector<CVarControlEntry> Encode(const EngineRenderingSettingsState& state);
}
