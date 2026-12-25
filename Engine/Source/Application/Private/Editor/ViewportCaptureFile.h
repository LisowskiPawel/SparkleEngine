// Saves a captured viewport image to the user's captures folder.

#pragma once

#include "Editor/Public/Console/ConsoleOutput.h"
#include "RHI/Public/Capture/RhiCaptureService.h"

#include <stop_token>

// Runs on a background thread. The record names the written file or the reason nothing was written.
ConsoleOutputRecord WriteViewportCaptureFile(RhiCaptureReadback readback, std::stop_token stop);
