#pragma once

#include "Editor/Public/Console/ConsoleOutput.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <future>
#include <optional>
#include <stop_token>

class Renderer;

class EditorViewportCaptureCoordinator final
{
public:
	std::optional<ConsoleOutputRecord> Request(Renderer& renderer);
	std::optional<ConsoleOutputRecord> Update(Renderer& renderer, std::stop_token stop);

private:
	ViewportCaptureId m_capture;
	std::future<ConsoleOutputRecord> m_write;
};
