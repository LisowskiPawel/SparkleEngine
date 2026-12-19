#pragma once

#include "Editor/Public/Console/ConsoleOutput.h"

#include <filesystem>
#include <stop_token>

struct ViewportCaptureReadback;

namespace ViewportCaptureWriter
{
	ConsoleOutputRecord Write(ViewportCaptureReadback readback, std::filesystem::path path, std::stop_token stop);
}
