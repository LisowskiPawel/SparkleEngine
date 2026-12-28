// Whether passes record their command lists in parallel.

#include "FrameGraph/Execution/FrameGraphExecutionSettings.h"

ConsoleVariable<bool> CVarRendererParallelFrameGraphRecording("r.FrameGraph.Execution.ParallelRecording", true, "Record compiled typed-shader frame-graph chunks with native pinned tasks.");
