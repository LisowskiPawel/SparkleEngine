#include "PCH.h"

#include "Core/Public/Json/JsonInputAdmission.h"

#include "Core/Public/Diagnostics/Error.h"

namespace Json
{
	InputAdmission::InputAdmission(std::string_view input, std::size_t maximumBytes)
	{
		const bool bWithinLimit = input.size() <= maximumBytes;
		const bool bContainsNul = bWithinLimit && input.find('\0') != std::string_view::npos;
		if (!bWithinLimit || bContainsNul)
		{
			throw Diagnostics::Error("JSON input exceeds its byte limit or contains a raw NUL.");
		}
	}

	void InputAdmission::CheckDepth(int depth) const
	{
		if (depth > 65)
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
