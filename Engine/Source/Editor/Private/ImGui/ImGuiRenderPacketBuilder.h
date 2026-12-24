#pragma once

#include "Renderer/Public/UI/UiRenderPacket.h"

#include <cstdint>

struct ImDrawData;

UiRenderPacket BuildViewportUiPacket(const ImDrawData& drawData, std::uint64_t viewportGeneration);
