#pragma once

#include "EditorShaderCompileAction.h"

#include <future>
#include <optional>

class Renderer;

class EditorShaderCompileOperation final
{
public:
	EditorShaderCompileOperation(EditorShaderCompileAction compile, std::stop_token stop) noexcept;
	ConsoleOutputRecord Request(bool bGenerateSymbols);
	std::optional<ConsoleOutputRecord> Update(Renderer& renderer);

private:
	EditorShaderCompileAction m_compile;
	std::stop_token m_stop;
	std::future<ConsoleOutputRecord> m_result;
};
