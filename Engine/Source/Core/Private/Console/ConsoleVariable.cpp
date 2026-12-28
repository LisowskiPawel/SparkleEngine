// The process-wide registry of console variables: each is registered once and found again by name.

#include "PCH.h"

#include "Core/Public/Console/ConsoleVariable.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogCoreConsole, "Core.Console");

static std::vector<ConsoleVariableBase*>& RegisteredVariables() noexcept
{
	static std::vector<ConsoleVariableBase*> variables;
	return variables;
}

ConsoleVariableBase::ConsoleVariableBase(std::string_view name, std::string_view description, ConsoleVariableScope scope) noexcept :
	m_name(name),
	m_description(description),
	m_scope(scope)
{
	const bool bAlreadyRegistered = Find(name) != nullptr;
	if (bAlreadyRegistered)
	{
		Diagnostics::Fatal(LogCoreConsole, __FILE__, __LINE__, "Duplicate console variable registration for '" + std::string(name) + "'");
	}

	RegisteredVariables().push_back(this);
}

std::span<ConsoleVariableBase* const> ConsoleVariableBase::GetRegistered() noexcept
{
	const auto& registered = RegisteredVariables();
	return registered;
}

ConsoleVariableBase* ConsoleVariableBase::Find(std::string_view name) noexcept
{
	const std::span<ConsoleVariableBase* const> variables = GetRegistered();
	const auto variable = std::ranges::find(variables, name, &ConsoleVariableBase::GetName);
	const auto consoleVariableBase = variable != variables.end() ? *variable : nullptr;
	return consoleVariableBase;
}
