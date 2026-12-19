#pragma once

#include "EventHandle.h"

#include <array>
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <functional>
#include <utility>

template <typename Signature, std::size_t Capacity = 8> class Event;

template <typename... Args, std::size_t Capacity> class Event<void(Args...), Capacity>
{
public:
	using CallbackType = std::function<void(Args...)>;

	Event() noexcept = default;
	~Event() = default;

	Event(const Event&) = delete;
	Event& operator=(const Event&) = delete;
	Event(Event&&) = delete;
	Event& operator=(Event&&) = delete;

	EventHandle Add(CallbackType callback) noexcept
	{
		const auto entry = std::ranges::find(m_entries, EventHandle{}, &Entry::Handle);
		if (entry == m_entries.end())
		{
			assert(false && "Event capacity exceeded. Increase template Capacity parameter.");
			return {};
		}
		*entry = {.Handle = {++m_nextId}, .Callback = std::move(callback)};
		return entry->Handle;
	}

	void Remove(EventHandle handle) noexcept
	{
		if (!handle.IsValid())
		{
			return;
		}
		const auto entry = std::ranges::find(m_entries, handle, &Entry::Handle);
		if (entry != m_entries.end())
		{
			*entry = {};
		}
	}

	void Broadcast(Args... args) const noexcept
	{
		for (const auto& entry : m_entries)
		{
			if (entry.Callback)
			{
				entry.Callback(args...);
			}
		}
	}

private:
	struct Entry
	{
		EventHandle Handle;
		CallbackType Callback;
	};

	std::array<Entry, Capacity> m_entries{};
	std::uint32_t m_nextId = 0;
};
