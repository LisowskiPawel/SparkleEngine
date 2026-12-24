#pragma once

#include "Renderer/Public/Settings/EngineRenderingDisplayTypes.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

struct ResolvedViewportDisplaySettings final
{
	static ResolvedViewportDisplaySettings Resolve(const ViewportExposureOverrides& overrides) noexcept;

	EngineToneMapper ToneMapper = EngineToneMapper::AcesApprox;
	EngineExposureSettings Exposure;
};
