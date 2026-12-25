// A subscription that ends when its holder lets go of it.

#pragma once

#include <memory>

struct EventSlotRelease final
{
	void (*Disconnect)(void*) noexcept = nullptr;

	void operator()(void* slot) const noexcept { Disconnect(slot); }
};

// The event owns the slot and must outlive the subscription.
using ScopedEventHandle = std::unique_ptr<void, EventSlotRelease>;
