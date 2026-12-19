#include "PCH.h"

#include "Core/Public/Environment/EnvironmentVariables.h"

#include <cstdlib>

namespace Environment
{
	bool TryGetVariable(const char* name, std::string& outValue) noexcept
	{
		outValue.clear();
		if (name == nullptr)
		{
			return false;
		}
		char* raw = nullptr;
		std::size_t bytes = 0;
		const auto status = _dupenv_s(&raw, &bytes, name);
		const std::unique_ptr<char, decltype(&std::free)> value(raw, &std::free);
		if (status != 0 || bytes <= 1)
		{
			return false;
		}
		outValue.assign(value.get(), bytes - 1);
		return true;
	}

	bool GetFlag(const char* name) noexcept
	{
		std::string value;
		return TryGetVariable(name, value) && value[0] != '0';
	}
}
