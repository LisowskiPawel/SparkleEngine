#pragma once

#include "ScopedEventHandle.h"

#include <array>
#include <algorithm>
#include <cassert>
#include <functional>
#include <memory>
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

	// An unscoped listener lives with the event.
	void Add(CallbackType callback) { Register(std::move(callback)); }

	[[nodiscard]] ScopedEventHandle Subscribe(CallbackType callback)
	{
		auto* slot = Register(std::move(callback));
		return ScopedEventHandle(slot, EventSlotRelease{Disconnect});
	}

	void Broadcast(Args... args) const noexcept
	{
		for (const auto& slot : m_slots)
		{
			// A listener can disconnect during its own callback.
			if (const auto callback = slot)
			{
				(*callback)(args...);
			}
		}
	}

private:
	using Slot = std::shared_ptr<CallbackType>;

	Slot* Register(CallbackType callback)
	{
		if (!callback)
		{
			return nullptr;
		}
		const auto slot = std::ranges::find(m_slots, Slot{});
		if (slot == m_slots.end())
		{
			assert(false && "Event capacity exceeded. Increase template Capacity parameter.");
			return nullptr;
		}
		*slot = std::make_shared<CallbackType>(std::move(callback));
		return &*slot;
	}

	static void Disconnect(void* slot) noexcept { static_cast<Slot*>(slot)->reset(); }

	std::array<Slot, Capacity> m_slots{};
};
