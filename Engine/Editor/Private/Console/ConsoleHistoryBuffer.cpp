#include "Console/ConsoleHistoryBuffer.h"

void ConsoleHistoryBuffer::Add(std::string_view line)
{
	const bool bRepeated = !m_entries.empty() && m_entries.back() == line;
	if (!bRepeated)
	{
		m_entries.emplace_back(line);
		if (m_entries.size() > kMaxEntries)
		{
			m_entries.pop_front();
		}
	}
	m_navigationIndex = m_entries.size();
}

std::optional<std::string_view> ConsoleHistoryBuffer::Navigate(bool bPrevious, std::string_view currentLine)
{
	const auto end = m_entries.size();
	if (bPrevious && m_navigationIndex > 0)
	{
		if (m_navigationIndex == end)
		{
			m_pendingLine = currentLine;
		}
		return m_entries[--m_navigationIndex];
	}
	if (!bPrevious && m_navigationIndex < end)
	{
		++m_navigationIndex;
		return m_navigationIndex == end ? m_pendingLine : m_entries[m_navigationIndex];
	}
	return std::nullopt;
}
