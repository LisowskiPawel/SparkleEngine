// Small numeric operations shared across modules: integer rounding, alignment and the identity transform.

#include "Core/Public/Math/MathUtils.h"

#include <cassert>

namespace MathUtils
{
	std::uint32_t DivideRoundUp(std::uint32_t value, std::uint32_t divisor) noexcept
	{
		assert(divisor > 0);
		const auto divideRoundUp = (value + divisor - 1) / divisor;
		return divideRoundUp;
	}

	std::uint64_t AlignUp(std::uint64_t value, std::uint64_t alignment) noexcept
	{
		assert(alignment > 0);
		const auto alignUp = (value + alignment - 1) & ~(alignment - 1);
		return alignUp;
	}

	DirectX::XMFLOAT4X4 IdentityFloat4x4() noexcept
	{
		DirectX::XMFLOAT4X4 identityFloat4x4 = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
		return identityFloat4x4;
	}
}
