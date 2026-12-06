#include "PCH.h"
#include "Input/Dispatch/InputEventDispatcher.h"

#include <algorithm>

struct DeferredInputDrain final
{
	bool& Active;

	~DeferredInputDrain() { Active = false; }
};

InputEventDispatcher::ActiveDelivery::ActiveDelivery(ActiveDelivery*& active, bool bPointerEvent) noexcept :
    Slot(active),
    Previous(std::exchange(active, this)),
    bPointer(bPointerEvent)
{
}

InputEventDispatcher::ActiveDelivery::~ActiveDelivery()
{
	Slot = Previous;
}

void InputEventDispatcher::Unsubscribe(EventHandle handle)
{
	auto removeByHandle = [handle](auto& callbacks)
	{
		std::erase_if(callbacks, [handle](const auto& entry) { return entry->Handle == handle; });
	};

	std::apply([&removeByHandle](auto&... callbacks) { (removeByHandle(callbacks), ...); }, m_callbacks);
}

void InputEventDispatcher::ProcessDeferredEvents()
{
	if (std::exchange(m_bIsProcessingDeferredEvents, true))
	{
		return;
	}

	const DeferredInputDrain drain{m_bIsProcessingDeferredEvents};
	while (!m_deferredEvents.empty())
	{
		// Remove before invoking user code, which can clear, append or recursively process the queue.
		const RoutedInputEvent routedEvent = std::move(m_deferredEvents.front());
		m_deferredEvents.pop_front();
		std::visit([&](const auto& event) { DispatchToCallbacks(event, DispatchMode::Deferred, routedEvent.TargetLayer); }, routedEvent.Event);
	}
}

void InputEventDispatcher::ClearDeferredEvents()
{
	m_deferredEvents.clear();
}

void InputEventDispatcher::CancelAllEvents()
{
	for (auto* delivery = m_activeDelivery; delivery; delivery = delivery->Previous)
	{
		delivery->Canceled.fill(true);
	}
	m_deferredEvents.clear();
}

void InputEventDispatcher::CancelLayerEvents(InputLayer layer)
{
	const auto index = static_cast<std::size_t>(layer);
	for (auto* delivery = m_activeDelivery; delivery; delivery = delivery->Previous)
	{
		delivery->Canceled[index] = true;
	}
	for (auto& event : m_deferredEvents)
	{
		if (event.TargetLayer == layer)
		{
			// Physical input remains accepted globally when a routed layer is cancelled.
			event.TargetLayer = InputLayer::System;
		}
	}
}

void InputEventDispatcher::CancelPointerEvents()
{
	for (auto* delivery = m_activeDelivery; delivery; delivery = delivery->Previous)
	{
		if (delivery->bPointer)
		{
			delivery->Canceled.fill(true);
		}
	}
	std::erase_if(m_deferredEvents, [](const RoutedInputEvent& event) { return !std::holds_alternative<KeyboardEvent>(event.Event); });
}
