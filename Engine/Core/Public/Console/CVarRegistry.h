#pragma once

#include "Core/Public/CoreAPI.h"

#include <string_view>
#include <vector>

class ConsoleVariableBase;

class SPARKLE_CORE_API ConsoleVariableRegistry final
{
public:
	static ConsoleVariableRegistry& Get() noexcept;

	void Register(ConsoleVariableBase& variable) noexcept;

	ConsoleVariableBase* Find(std::string_view name) noexcept;

	const std::vector<ConsoleVariableBase*>& GetVariables() const noexcept { return m_variables; }

private:
	std::vector<ConsoleVariableBase*> m_variables;
};
