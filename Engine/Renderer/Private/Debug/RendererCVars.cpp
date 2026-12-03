#include "PCH.h"

#include "Debug/RendererCVars.h"

ConsoleVariable<GBufferAlgorithm> CVarGBufferAlgorithm("r.GBuffer.Algorithm", GBufferAlgorithm::Rasterized, "GBuffer algorithm: 0=rasterized, 1=ray tracing.");
ConsoleVariable<bool> CVarRendererMeshAutoBatching("r.MeshAutoBatching", true, "Build renderer-side auto batches for compatible flat mesh instances.");
ConsoleVariable<RendererDiagnosticMarkerVerbosity> CVarRendererDiagnosticMarkerVerbosity(
    "r.Diagnostics.MarkerVerbosity",
    RendererDiagnosticMarkerVerbosity::FramePass,
    "Renderer diagnostic marker verbosity: 0=off, 1=frame and frame-graph passes, 2=detailed markers.");
ConsoleVariable<bool> CVarRendererParallelFrameGraphRecording("r.FrameGraph.ParallelRecording", true, "Record compiled typed-shader frame-graph chunks with native pinned tasks.");
ConsoleVariable<bool> CVarRayTracingTlasRefit("r.RayTracing.Tlas.Refit", true, "Use TLAS refit/update after the initial full build.");
