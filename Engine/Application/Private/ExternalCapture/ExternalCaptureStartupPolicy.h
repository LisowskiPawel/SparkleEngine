#pragma once

#include "RHI/Public/Diagnostics/ExternalCaptureProvider.h"

#include <span>
#include <string>

ExternalCaptureProvider ResolveExternalCaptureStartupProvider(std::span<const std::string> arguments) noexcept;
