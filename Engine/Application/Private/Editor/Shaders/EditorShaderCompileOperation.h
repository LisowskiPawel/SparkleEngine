#pragma once

#include "EditorShaderCompileAction.h"

#include <future>
#include <optional>

class Renderer;

class EditorShaderCompileOperation final
{
public:
	EditorShaderCompileOperation(EditorShaderCompileAction compile, std::stop_token stop) noexcept;
	ConsoleCommandResult Request(bool bGenerateSymbols);
	std::optional<ConsoleCommandResult> Update(Renderer& renderer);

private:
	EditorShaderCompileAction m_compile;
	std::stop_token m_stop;
	std::future<ConsoleCommandResult> m_result;
};
