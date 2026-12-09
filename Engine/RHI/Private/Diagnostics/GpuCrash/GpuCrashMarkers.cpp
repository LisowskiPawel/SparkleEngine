#include "PCH.h"

#include "Diagnostics/GpuCrash/GpuCrashMarkers.h"
#include "Diagnostics/GpuCrash/GpuCrashSession.h"

#include <algorithm>
#include <format>

GpuCrashMarkers::GpuCrashMarkers() :
    m_markers(std::make_unique<MarkerEntry[]>(MaximumMarkers))
{
	constexpr std::string_view unknownMarker = "unknown: marker capacity, nesting or label limit; frame/recording unavailable";
	std::copy(unknownMarker.begin(), unknownMarker.end(), m_unknown.Text.begin());
}

const void* GpuCrashMarkers::Record(std::string_view label, std::uint32_t parent, char operation, std::uint32_t& id) noexcept
{
	id = 0;
	try
	{
		if (label.size() >= m_unknown.Label.size() || label.empty())
		{
			return &m_unknown;
		}
		std::lock_guard lock(m_mutex);
		for (std::size_t index = 0; index < m_count; ++index)
		{
			const auto& entry = m_markers[index];
			if (entry.Parent == parent && entry.Operation == operation && label == entry.Label.data())
			{
				id = static_cast<std::uint32_t>(index + 1);
				return &entry;
			}
		}
		if (m_count == MaximumMarkers)
		{
			return &m_unknown;
		}
		auto& entry = m_markers[m_count];
		entry = {};
		entry.Parent = parent;
		entry.Operation = operation;
		std::copy(label.begin(), label.end(), entry.Label.begin());
		const auto markerId = static_cast<std::uint32_t>(m_count + 1);
		const auto text = std::format("{} id={} parent={} {}", operation, markerId, parent, label);
		if (text.size() >= entry.Text.size())
		{
			return &m_unknown;
		}
		std::copy(text.begin(), text.end(), entry.Text.begin());
		++m_count;
		id = markerId;
		return &entry;
	}
	catch (...)
	{
		return &m_unknown;
	}
}

std::string_view GpuCrashMarkers::Resolve(const void* token) const noexcept
{
	std::lock_guard lock(m_mutex);
	const auto address = reinterpret_cast<std::uintptr_t>(token);
	const auto first = reinterpret_cast<std::uintptr_t>(m_markers.get());
	if (address >= first && address - first < m_count * sizeof(MarkerEntry) && (address - first) % sizeof(MarkerEntry) == 0)
	{
		return static_cast<const MarkerEntry*>(token)->Text.data();
	}
	return m_unknown.Text.data();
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
			return session->Markers().UnknownToken();
		}
		return nullptr;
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
