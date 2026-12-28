// Lets a launched process tell the parent that started it that it is ready.

#include "Core/Public/Process/ProcessReadiness.h"

#include "Core/Public/Environment/EnvironmentVariables.h"
#include "Process/ProcessReadinessEnvironment.h"
#include "Windows/WindowsHandle.h"

void Process::SignalParentReadiness(std::string_view value) noexcept
{
	std::string expectedValue;
	std::string eventName;
	const bool bRequested = Environment::TryGetVariable(ReadinessValueEnvironmentVariable, expectedValue) && value == expectedValue;
	const bool bEventUnavailable = !bRequested || !Environment::TryGetVariable(ReadinessEventEnvironmentVariable, eventName);
	if (bEventUnavailable)
	{
		return;
	}

	// Core's parent generates ASCII names; match the native environment reader's encoding.
	{
		const Windows::Handle event{OpenEventA(EVENT_MODIFY_STATE, FALSE, eventName.c_str())};
		const bool bHasEvent = static_cast<bool>(event);
		if (bHasEvent)
		{
			const auto eventHandle = event.get();
			SetEvent(eventHandle);
		}
	}
}
