#include "PCH.h"

#include "Console/ConsoleSession.h"

#include "Core/Public/Strings/StringUtils.h"

ConsoleSession::ConsoleSession(ConsoleCommandActions actions) :
    m_actions(std::move(actions))
{
}

void ConsoleSession::SetShaderCompileHandler(std::function<ConsoleCommandResult(bool)> handler)
{
	m_actions.CompileShaders = std::move(handler);
}

void ConsoleSession::CompileShaders(bool bGenerateSymbols)
{
	AppendResult(m_actions.RequestShaderCompile(bGenerateSymbols));
}

void ConsoleSession::SubmitLine(std::string_view line)
{
	const std::string_view trimmedLine = Strings::TrimAsciiWhitespace(line);
	if (trimmedLine.empty())
	{
		return;
	}

	m_history.Add(trimmedLine);
	Append({.Severity = ConsoleCommandSeverity::Info, .Text = "> " + std::string(trimmedLine)});

	AppendResult(ExecuteConsoleLine(m_actions, trimmedLine));
}

void ConsoleSession::AppendResult(ConsoleCommandResult result)
{
	if (!result.Message.empty())
	{
		Append({.Severity = result.Severity, .Text = std::move(result.Message)});
	}
	else if (!result.bSucceeded)
	{
		Append({.Severity = ConsoleCommandSeverity::Error, .Text = "command failed"});
	}
}

void ConsoleSession::Append(ConsoleOutputRecord record)
{
	m_outputRecords.push_back(std::move(record));
	while (m_outputRecords.size() > kMaxOutputRecords)
	{
		m_outputRecords.erase(m_outputRecords.begin());
	}
}

void ConsoleSession::ClearOutput() noexcept
{
	m_outputRecords.clear();
}
