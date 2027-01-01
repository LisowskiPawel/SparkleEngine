// Saves a captured viewport image to the user's captures folder.

#pragma once

#include "Editor/Public/Console/ConsoleOutputRecord.h"
#include "RHI/Public/Readback/RhiTextureReadback.h"

#include <future>
#include <stop_token>

// Runs on a background thread: waits for the image, then writes it. The record names the written file or the reason nothing was written.
ConsoleOutputRecord WriteViewportCaptureFile(std::future<RhiTextureReadbackResult> image, std::stop_token stop);
