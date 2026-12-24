#include "Assets/Public/Scene/Lighting/SceneLightDesc.h"

#include <array>

SceneLightKind SceneLightDesc::GetKind() const noexcept
{
	static constexpr std::array kinds{SceneLightKind::Unknown, SceneLightKind::Directional, SceneLightKind::Point, SceneLightKind::Spot, SceneLightKind::Rect};
	static_assert(kinds.size() == std::variant_size_v<SceneLightPayload>);
	return payload.valueless_by_exception() ? SceneLightKind::Unknown : kinds[payload.index()];
}
