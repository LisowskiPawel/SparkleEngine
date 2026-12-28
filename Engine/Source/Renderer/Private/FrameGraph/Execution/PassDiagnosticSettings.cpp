// GPU markers emitted during frame graph execution.

#include "FrameGraph/Execution/PassDiagnosticSettings.h"

ConsoleVariable<RendererDiagnosticMarkerVerbosity> CVarRendererDiagnosticMarkerVerbosity(
	"r.FrameGraph.Diagnostics.MarkerVerbosity",
	RendererDiagnosticMarkerVerbosity::FramePass,
	"Renderer diagnostic marker verbosity: 0=off, 1=frame and frame-graph passes, 2=detailed markers.");
