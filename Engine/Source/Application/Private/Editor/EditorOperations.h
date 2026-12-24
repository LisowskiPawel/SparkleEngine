#pragma once

#include "Application/Public/EditorApplicationLaunch.h"

#include <future>

class Renderer;
class EditorUi;

class EditorOperations final
{
public:
	explicit EditorOperations(EditorShaderCompileAction compile) noexcept;
	~EditorOperations();

	bool CanCompileShaders() const noexcept { return static_cast<bool>(m_compile); }

	ConsoleOutputRecord RecompileShaders(bool bGenerateSymbols);
	void RequestCapture(Renderer& renderer, EditorUi& ui);
	void PublishCompletedWork(Renderer& renderer, EditorUi& ui);
	void Cancel() noexcept;

private:
	EditorShaderCompileAction m_compile;
	std::stop_source m_stop;
	std::future<ConsoleOutputRecord> m_capture;
	std::future<ConsoleOutputRecord> m_shaders;
};
