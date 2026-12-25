// Console variables that control how frame-graph passes are recorded and annotated for GPU debuggers.

#include "FrameGraph/Execution/FrameGraphExecutionSettings.h"

ConsoleVariable<RendererDiagnosticMarkerVerbosity> CVarRendererDiagnosticMarkerVerbosity(
	"r.Diagnostics.MarkerVerbosity",
	RendererDiagnosticMarkerVerbosity::FramePass,
	"Renderer diagnostic marker verbosity: 0=off, 1=frame and frame-graph passes, 2=detailed markers.");
ConsoleVariable<bool> CVarRendererParallelFrameGraphRecording("r.FrameGraph.ParallelRecording", true, "Record compiled typed-shader frame-graph chunks with native pinned tasks.");
