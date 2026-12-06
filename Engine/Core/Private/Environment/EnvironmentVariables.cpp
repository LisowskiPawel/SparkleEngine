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

		char* rawValue = nullptr;
		size_t requiredLength = 0;
		if (_dupenv_s(&rawValue, &requiredLength, name) != 0 || rawValue == nullptr || requiredLength <= 1)
		{
			std::free(rawValue);
			return false;
		}

		outValue.assign(rawValue, requiredLength - 1);
		std::free(rawValue);
		return true;
	}

	bool GetFlag(const char* name) noexcept
	{
		std::string value;
		return TryGetVariable(name, value) && value[0] != '0';
	}
}
