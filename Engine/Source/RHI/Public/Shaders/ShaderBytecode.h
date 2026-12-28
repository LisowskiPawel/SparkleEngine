// Refers to compiled shader code that something else owns.

#pragma once

#include <cstddef>

// Non-owning view of cooked shader bytes. The owning library must outlive the view.
struct ShaderBytecode
{
	const void* Data = nullptr;
	std::size_t Size = 0;

	bool IsValid() const noexcept
	{
		const bool bValid = Data != nullptr && Size > 0;
		return bValid;
	}

	explicit operator bool() const noexcept
	{
		const bool bValid = IsValid();
		return bValid;
	}
};
