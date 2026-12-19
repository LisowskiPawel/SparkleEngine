#pragma once

#include "Assets/Public/Scene/Camera/CameraDesc.h"

#include <string>

struct SceneCameraEntry
{
	std::string name;
	CameraDesc desc;

	bool IsPerspective() const noexcept { return desc.projectionKind == CameraProjectionKind::Perspective; }
};
