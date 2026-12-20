#pragma once

#include "RHI/Public/Capture/RhiCaptureService.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

struct ViewportCaptureCompletion final
{
	ViewportCaptureId Id;
	RhiCaptureReadback Readback;
};
