// Declares the exception type for failures reported to the caller with a readable message.

#pragma once

#include <stdexcept>

namespace Diagnostics
{
	class Error final : public std::runtime_error
	{
	public:
		using std::runtime_error::runtime_error;
	};
}
