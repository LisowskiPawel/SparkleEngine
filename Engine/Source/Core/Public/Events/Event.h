// A typed notification that an owner broadcasts to the listeners subscribed to it.

#pragma once

#include "Core/Public/Events/ScopedEventHandle.h"

#include <array>
#include <algorithm>
#include <cassert>
#include <functional>
#include <memory>
#include <utility>

template <typename Signature> class Event;

// The listener signature is checked where a listener subscribes; an event holds at most MaximumListenerCount listeners.
template <typename... Args> class Event<void(Args...)>
{
public:
	static constexpr std::size_t MaximumListenerCount = 16;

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
		auto subscribe = ScopedEventHandle(slot, EventSlotRelease{Disconnect});
		return subscribe;
	}

	void Broadcast(Args... args) const noexcept
	{
		for (const Slot& slot : m_slots)
		{
			// A listener can disconnect during its own callback.
			{
				const Slot callback = slot;
				const bool bHasCallback = static_cast<bool>(callback);
				if (bHasCallback)
				{
					(*callback)(args...);
				}
			}
		}
	}

private:
	using Slot = std::shared_ptr<CallbackType>;

	Slot* Register(CallbackType callback)
	{
		const bool bHasCallback = static_cast<bool>(callback);
		if (!bHasCallback)
		{
			return nullptr;
		}

		const auto slot = std::ranges::find(m_slots, Slot{});
		const bool bMissingSlot = slot == m_slots.end();
		if (bMissingSlot)
		{
			assert(false && "Event listener capacity exceeded.");
			return nullptr;
		}

		*slot = std::make_shared<CallbackType>(std::move(callback));
		return &*slot;
	}

	static void Disconnect(void* slot) noexcept { static_cast<Slot*>(slot)->reset(); }

	std::array<Slot, MaximumListenerCount> m_slots{};
};
