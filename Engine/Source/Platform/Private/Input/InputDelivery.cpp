// Delivers input events to subscribers, either at once or at the frame's deferred point.

#include "Input/InputSystemState.h"
#include <algorithm>
#include <utility>

struct DeferredInputDrain final
{
	bool& Active;

	~DeferredInputDrain() { Active = false; }
};

EventHandle InputSystem::Subscribe(InputCallback callback, InputLayer layer, DispatchMode mode)
{
	if (!callback || static_cast<std::size_t>(layer) >= m_state->Layers.size())
	{
		return {};
	}
	const EventHandle handle{++m_state->NextSubscriptionId};
	m_state->Subscriptions.push_back(std::make_shared<InputSubscription>(std::move(callback), handle, layer, mode));
	return handle;
}

void InputSystem::Unsubscribe(EventHandle handle)
{
	std::erase_if(m_state->Subscriptions, [handle](const auto& entry) { return entry->Handle == handle; });
}

bool InputSubscription::Matches(InputLayer layer, DispatchMode mode) const noexcept
{
	const bool bLayerMatches = Layer == InputLayer::System || Layer == layer;
	return bLayerMatches && Mode == mode;
}

void InputSystem::ProcessDeferredEvents()
{
	if (std::exchange(m_state->bDraining, true))
	{
		return;
	}
	const DeferredInputDrain drain{m_state->bDraining};
	auto& pending = m_state->Deferred;
	while (!pending.empty())
	{
		const auto routed = pending.front();
		pending.pop_front();
		const bool bRouteCurrent = routed.Epoch == m_state->LayerEpochs[static_cast<std::size_t>(routed.Layer)];
		m_state->Dispatch(routed.Event, bRouteCurrent ? routed.Layer : InputLayer::System, DispatchMode::Deferred);
	}
}

void InputSystemState::Dispatch(const InputEvent& event, InputLayer layer, std::optional<DispatchMode> mode)
{
	// Hold callback identity even if a callback changes the registration list.
	const auto subscriptions = Subscriptions;
	const auto layerEpochs = LayerEpochs;
	const auto pointerEpoch = PointerEpoch;
	const bool bPointer = !std::holds_alternative<KeyboardEvent>(event);
	for (const auto& entry : subscriptions)
	{
		const auto index = static_cast<std::size_t>(entry->Layer);
		const bool bCurrent = layerEpochs[index] == LayerEpochs[index];
		const bool bPointerCurrent = !bPointer || pointerEpoch == PointerEpoch;
		const bool bNormalDelivery = bCurrent && bPointerCurrent;
		const bool bDeliver = mode ? bNormalDelivery && entry->Matches(layer, *mode) : entry->Layer == layer;
		if (bDeliver)
		{
			entry->Callback(event);
		}
	}
}
