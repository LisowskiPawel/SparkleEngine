// The exposure a view is displayed with: the engine-wide console variables, unless the viewport overrides them.

#pragma once

#include "Renderer/Public/Viewport/ViewportContracts.h"

EngineExposureSettings ResolveExposureSettings(const ViewportExposureOverrides& overrides) noexcept;
