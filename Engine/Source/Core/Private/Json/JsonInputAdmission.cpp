// Admission limits for untrusted JSON text, enforced while a parser reads it.

#include "Core/Public/Json/JsonInputAdmission.h"

#include "Core/Public/Diagnostics/Error.h"

namespace Json
{
	static constexpr int MaximumNestingDepth = 65;

	InputAdmission::InputAdmission(std::string_view input)
	{
		if (input.find('\0') != std::string_view::npos)
		{
			throw Diagnostics::Error("JSON input contains a raw NUL.");
		}
	}

	void InputAdmission::CheckDepth(int depth) const
	{
		if (depth > MaximumNestingDepth)
		{
			throw Diagnostics::Error("JSON input exceeds its nesting limit.");
		}
	}

	bool InputAdmission::ReadKey(int depth, const std::string& key)
	{
		const bool bInserted = m_keys.at(static_cast<std::size_t>(depth) - 1).insert(key).second;
		if (!bInserted)
		{
			throw Diagnostics::Error("JSON input repeats a consumed member.");
		}

		return true;
	}
}
