#pragma once

#include "Editor/Public/Console/ConsoleOutput.h"

#include <filesystem>
#include <stop_token>

struct RhiCaptureReadback;

namespace ViewportCaptureWriter
{
	ConsoleOutputRecord Write(RhiCaptureReadback readback, std::filesystem::path path, std::stop_token stop);
}
