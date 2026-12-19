#pragma once

#include "Editor/Public/Console/ConsoleOutput.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <filesystem>
#include <future>
#include <optional>
#include <stop_token>

class Renderer;

class EditorViewportCaptureCoordinator final
{
public:
	std::optional<ConsoleOutputRecord> Request(Renderer& renderer, std::uint64_t frameId);
	std::optional<ConsoleOutputRecord> Update(Renderer& renderer, std::stop_token stop);

private:
	ViewportCaptureId m_capture;
	std::filesystem::path m_path;
	std::future<ConsoleOutputRecord> m_write;
};
