// Keeps the names of recent GPU work, so a crash report can say what was running.

#include "PCH.h"

#include "Diagnostics/GpuCrash/GpuCrashMarkers.h"
#include "Diagnostics/GpuCrash/GpuCrashSession.h"

#include <format>

GpuCrashMarkers::GpuCrashMarkers() :
	m_markers(std::make_unique<MarkerEntry[]>(MaximumMarkers))
{
}

const void* GpuCrashMarkers::Record(std::string_view label, std::uint32_t parent, char operation, std::uint32_t& id) noexcept
{
	id = 0;
	try
	{
		if (label.empty() || label.size() > MaximumLabelLength)
		{
			return UnknownToken();
		}
		std::lock_guard lock(m_mutex);
		for (std::size_t index = 0; index < m_count; ++index)
		{
			const auto& entry = m_markers[index];
			// The operation and label are already part of the stable diagnostic text.
			const std::string_view text(entry.Text.data(), entry.TextLength);
			const bool bSameOperation = entry.Parent == parent && text.front() == operation;
			if (bSameOperation && text.substr(entry.LabelOffset) == label)
			{
				id = static_cast<std::uint32_t>(index + 1);
				return &entry;
			}
		}
		if (m_count == MaximumMarkers)
		{
			return UnknownToken();
		}
		auto& entry = m_markers[m_count];
		const auto markerId = static_cast<std::uint32_t>(m_count + 1);
		auto* const textData = entry.Text.data();
		const auto textLength = entry.Text.size();
		const auto result = std::format_to_n(textData, textLength, "{} id={} parent={} {}", operation, markerId, parent, label);
		if (result.size > static_cast<std::ptrdiff_t>(entry.Text.size()))
		{
			return UnknownToken();
		}
		entry.Parent = parent;
		entry.TextLength = static_cast<std::uint8_t>(result.size);
		entry.LabelOffset = static_cast<std::uint8_t>(entry.TextLength - label.size());
		++m_count;
		id = markerId;
		return &entry;
	}
	catch (...)
	{
		return UnknownToken();
	}
}

std::string_view GpuCrashMarkers::Resolve(const void* token) const noexcept
{
	std::lock_guard lock(m_mutex);
	const auto address = reinterpret_cast<std::uintptr_t>(token);
	const auto first = reinterpret_cast<std::uintptr_t>(m_markers.get());
	const bool bInRange = address >= first && address - first < m_count * sizeof(MarkerEntry);
	if (bInRange && (address - first) % sizeof(MarkerEntry) == 0)
	{
		const auto& entry = *static_cast<const MarkerEntry*>(token);
		return {entry.Text.data(), entry.TextLength};
	}
	return "unknown: marker capacity, nesting or label limit; frame/recording unavailable";
}

const void* GpuCrashScopes::Record(std::string_view label, char operation) noexcept
{
	auto* session = GpuCrashSession::Current();
	if (session == nullptr)
	{
		return nullptr;
	}
	std::uint32_t id;
	const auto* token = session->Markers().Record(label, m_depth == 0 ? 0 : m_parents[m_depth - 1], operation, id);
	if (id == 0)
	{
		session->Incomplete();
	}
	if (operation == 'B')
	{
		m_parents[m_depth++] = id;
	}
	return token;
}

const void* GpuCrashScopes::Begin(std::string_view label) noexcept
{
	if (m_overflowDepth != 0 || m_depth == m_parents.size())
	{
		++m_overflowDepth;
		if (auto* session = GpuCrashSession::Current())
		{
			session->Incomplete();
		}
		return GpuCrashMarkers::UnknownToken();
	}
	return Record(label, 'B');
}

const void* GpuCrashScopes::End() noexcept
{
	if (m_overflowDepth != 0)
	{
		--m_overflowDepth;
		return Record("unknown nesting", 'E');
	}
	if (m_depth == 0)
	{
		return Record("unmatched end", 'E');
	}
	// End refers to its Begin entry; never to a later recording or frame.
	const void* token = Record("scope end", 'E');
	--m_depth;
	return token;
}

const void* GpuCrashScopes::Insert(std::string_view label) noexcept
{
	return Record(label, 'M');
}

void GpuCrashScopes::Reset() noexcept
{
	m_depth = 0;
	m_overflowDepth = 0;
}
