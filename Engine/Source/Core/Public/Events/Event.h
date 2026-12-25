// Declares a fixed-capacity event that broadcasts to its listeners and hands out scoped subscriptions.

#pragma once

#include "Core/Public/Events/ScopedEventHandle.h"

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

	// An unscoped listener lives with the event.
	void Add(CallbackType callback) { Register(std::move(callback)); }

	[[nodiscard]] ScopedEventHandle Subscribe(CallbackType callback)
	{
		Slot* slot = Register(std::move(callback));
		return ScopedEventHandle(slot, EventSlotRelease{Disconnect});
	}

	void Broadcast(Args... args) const noexcept
	{
		for (const Slot& slot : m_slots)
		{
			// A listener can disconnect during its own callback.
			if (const Slot callback = slot)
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
