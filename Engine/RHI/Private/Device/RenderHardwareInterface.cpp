#include "Device/RenderHardwareInterface.h"

#include "Capture/RhiCaptureService.h"
#include "Descriptors/RhiDescriptorService.h"
#include "Diagnostics/RhiDiagnostics.h"
#include "Interop/RhiInteropService.h"
#include "Pipeline/RhiPipelineService.h"
#include "Presentation/RhiPresentationService.h"
#include "RayTracing/RhiRayTracingService.h"
#include "Resources/RhiResourceService.h"
#include "Resources/RhiUploadService.h"
#include "UI/RhiImGuiRenderer.h"

RenderHardwareInterface::RenderHardwareInterface() noexcept = default;
RenderHardwareInterface::~RenderHardwareInterface() noexcept = default;
