#pragma once

#include "Events/EventHandle.h"
#include "Input/Dispatch/InputLayer.h"
#include "Input/Dispatch/DispatchMode.h"
#include "Input/Events/KeyboardEvent.h"
#include "Input/Events/MouseButtonEvent.h"
#include "Input/Events/MouseMoveEvent.h"
#include "Input/Events/MouseWheelEvent.h"

#include <cstddef>
#include <array>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

class InputEventDispatcher final
{
public:
	static constexpr std::size_t LayerCount = static_cast<std::size_t>(InputLayer::Count);

	template <typename TEvent> EventHandle Subscribe(std::function<void(const TEvent&)> callback, InputLayer layer, DispatchMode mode)
	{
		if (!callback || static_cast<std::size_t>(layer) >= LayerCount)
		{
			return {};
		}

		const EventHandle handle{m_nextCallbackId++};
		auto& callbacks = GetCallbacks<TEvent>();
		callbacks.push_back(std::make_shared<CallbackEntry<TEvent>>(std::move(callback), handle, layer, mode));
		return handle;
	}

	void Unsubscribe(EventHandle handle);

	template <typename TEvent> void DispatchImmediate(const TEvent& event, InputLayer targetLayer) { DispatchToCallbacks(event, DispatchMode::Immediate, targetLayer); }

	template <typename TEvent> void QueueDeferred(const TEvent& event, InputLayer targetLayer)
	{
		for (const auto& entry : GetCallbacks<TEvent>())
		{
			if (entry->MatchesRoute(DispatchMode::Deferred, targetLayer))
			{
				m_deferredEvents.push_back({event, targetLayer});
				return;
			}
		}
	}

	// Cancellation reaches both delivery modes on the affected layer.
	template <typename TEvent> void DispatchCancellation(const TEvent& event, InputLayer targetLayer)
	{
		const auto callbacks = SnapshotCallbacks<TEvent>([targetLayer](const auto& entry) { return entry.Layer == targetLayer; });
		for (const auto& invocation : callbacks)
		{
			invocation->Function(event);
		}
	}

	void ProcessDeferredEvents();
	void ClearDeferredEvents();
	void CancelAllEvents();
	void CancelLayerEvents(InputLayer layer);
	void CancelPointerEvents();

private:
	template <typename TEvent> struct CallbackEntry final
	{
		std::function<void(const TEvent&)> Function;
		EventHandle Handle;
		InputLayer Layer = InputLayer::Gameplay;
		DispatchMode Mode = DispatchMode::Immediate;

		bool MatchesRoute(DispatchMode mode, InputLayer targetLayer) const noexcept
		{
			const bool bLayerMatches = Layer == InputLayer::System || Layer == targetLayer;
			return Mode == mode && bLayerMatches;
		}
	};

	template <typename TEvent> using CallbackList = std::vector<std::shared_ptr<CallbackEntry<TEvent>>>;

	struct ActiveDelivery final
	{
		ActiveDelivery(ActiveDelivery*& active, bool bPointerEvent) noexcept;
		~ActiveDelivery();

		ActiveDelivery*& Slot;
		ActiveDelivery* Previous;
		bool bPointer;
		std::array<bool, LayerCount> Canceled{};
	};

	struct RoutedInputEvent final
	{
		std::variant<KeyboardEvent, MouseButtonEvent, MouseMoveEvent, MouseWheelEvent> Event;
		InputLayer TargetLayer = InputLayer::System;
	};

	using CallbackLists = std::tuple<CallbackList<KeyboardEvent>, CallbackList<MouseButtonEvent>, CallbackList<MouseMoveEvent>, CallbackList<MouseWheelEvent>>;

	template <typename TEvent> CallbackList<TEvent>& GetCallbacks() { return std::get<CallbackList<TEvent>>(m_callbacks); }

	template <typename TEvent, typename TPredicate> auto SnapshotCallbacks(TPredicate&& select)
	{
		// Invocation handles keep the registered callable alive without copying its mutable target.
		CallbackList<TEvent> callbacks;
		for (const auto& entry : GetCallbacks<TEvent>())
		{
			if (select(*entry))
			{
				callbacks.push_back(entry);
			}
		}
		return callbacks;
	}

	template <typename TEvent> void DispatchToCallbacks(const TEvent& event, DispatchMode mode, InputLayer targetLayer)
	{
		ActiveDelivery delivery(m_activeDelivery, !std::is_same_v<TEvent, KeyboardEvent>);
		const auto matchesRoute = [mode, targetLayer](const auto& entry)
		{
			return entry.MatchesRoute(mode, targetLayer);
		};
		const auto callbacks = SnapshotCallbacks<TEvent>(matchesRoute);
		for (const auto& callback : callbacks)
		{
			if (!delivery.Canceled[static_cast<std::size_t>(callback->Layer)])
			{
				callback->Function(event);
			}
		}
	}

	CallbackLists m_callbacks;
	std::deque<RoutedInputEvent> m_deferredEvents;
	ActiveDelivery* m_activeDelivery = nullptr;
	std::uint32_t m_nextCallbackId = 1;
	bool m_bIsProcessingDeferredEvents = false;
};
