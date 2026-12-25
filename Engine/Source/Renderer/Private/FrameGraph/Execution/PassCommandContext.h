#pragma once

#include "FrameGraph/Execution/FrameGraphPassResources.h"

class RenderCommandContext;
class PassExecutionDiagnostics;

struct PassCommandContext final
{
	RenderCommandContext& Commands;
	PassExecutionDiagnostics& Diagnostics;
	FrameGraphPassResources Resources;
};
