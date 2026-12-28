// The editor frame scheduled for GPU capture.

#include "Viewport/ViewportCaptureSettings.h"

ConsoleVariable<int> CVarEditorCaptureFrame("r.Editor.Viewport.CaptureFrame", 0, "Editor frame at which the attached GPU capture tool captures without a click; 0=off.");
