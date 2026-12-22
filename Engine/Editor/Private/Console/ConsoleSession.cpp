#include "Console/ConsoleSession.h"

#include "Core/Public/Strings/StringUtils.h"

ConsoleSession::ConsoleSession(ConsoleCommandActions actions) :
	m_actions(std::move(actions))
{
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

void ConsoleSession::AppendResult(ConsoleOutputRecord result)
{
	if (!result.Text.empty())
	{
		Append(std::move(result));
	}
	else if (result.IsError())
	{
		Append({.Severity = ConsoleCommandSeverity::Error, .Text = "command failed"});
	}
}

void ConsoleSession::Append(ConsoleOutputRecord record)
{
	m_outputRecords.push_back(std::move(record));
	if (m_outputRecords.size() > kMaxOutputRecords)
	{
		m_outputRecords.pop_front();
	}
}

void ConsoleSession::ClearOutput() noexcept
{
	m_outputRecords.clear();
}
