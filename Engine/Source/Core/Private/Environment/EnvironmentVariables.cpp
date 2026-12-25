// Reads the process environment settings that configure the engine from outside.

#include "PCH.h"

#include "Core/Public/Environment/EnvironmentVariables.h"

namespace Environment
{
	bool TryGetVariable(const char* name, std::string& outValue) noexcept
	{
		char* raw = nullptr;
		const errno_t status = _dupenv_s(&raw, nullptr, name);
		const std::unique_ptr<char, decltype(&std::free)> value(raw, &std::free);
		outValue = status == 0 && value ? value.get() : "";
		return !outValue.empty();
	}

	bool GetFlag(const char* name) noexcept
	{
		std::string value;
		return TryGetVariable(name, value) && value[0] != '0';
	}
}
