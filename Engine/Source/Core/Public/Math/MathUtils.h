// Small numeric operations shared across modules: integer rounding, alignment and the identity transform.

#pragma once

#include "Core/Public/CoreAPI.h"

#include <DirectXMath.h>

#include <cstdint>

namespace MathUtils
{
	SPARKLE_CORE_API std::uint32_t DivideRoundUp(std::uint32_t value, std::uint32_t divisor) noexcept;
	SPARKLE_CORE_API std::uint64_t AlignUp(std::uint64_t value, std::uint64_t alignment) noexcept;
	SPARKLE_CORE_API DirectX::XMFLOAT4X4 IdentityFloat4x4() noexcept;
}
