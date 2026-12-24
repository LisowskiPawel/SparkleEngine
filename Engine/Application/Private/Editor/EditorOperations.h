#pragma once

#include "EditorApplicationLaunch.h"

#include <future>

class Renderer;
class UI;

class EditorOperations final
{
public:
	explicit EditorOperations(EditorShaderCompileAction compile) noexcept;
	~EditorOperations();

	bool CanCompileShaders() const noexcept { return static_cast<bool>(m_compile); }

	ConsoleOutputRecord RecompileShaders(bool bGenerateSymbols);
	void RequestCapture(Renderer& renderer, UI& ui);
	void PublishCompletedWork(Renderer& renderer, UI& ui);
	void Cancel() noexcept;

private:
	void PublishShaders(Renderer& renderer, UI& ui);

	EditorShaderCompileAction m_compile;
	std::stop_source m_stop;
	std::future<ConsoleOutputRecord> m_capture;
	std::future<ConsoleOutputRecord> m_shaders;
};
