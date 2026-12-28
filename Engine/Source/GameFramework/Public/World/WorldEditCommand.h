// The edits a client may submit to the world, and the answer it gets back.

#pragma once

#include "Assets/Public/Scene/Camera/CameraDesc.h"
#include "Assets/Public/Scene/Lighting/SceneLightDesc.h"
#include "Assets/Public/Scene/Sky/SceneSkyDesc.h"
#include "Assets/Public/Scene/Transform.h"
#include "GameFramework/Public/World/EntityId.h"

#include <optional>
#include <string>
#include <variant>

struct SetActiveCameraCommand final
{
	EntityId Entity;
};

struct SetLocalTransformCommand final
{
	EntityId Entity;
	Transform Value;
};

struct SetCameraDescriptionCommand final
{
	EntityId Entity;
	CameraDesc Value;
};

struct SetEntityVisibilityCommand final
{
	EntityId Entity;
	bool bValue = true;
};

struct AddLightCommand final
{
	SceneLightDesc Value;
};

struct SetLightDescriptionCommand final
{
	EntityId Entity;
	SceneLightDesc Value;
};

struct SetSkyEnvironmentCommand final
{
	std::optional<SceneSkyDesc> Value;
};

using WorldEditPayload = std::
	variant<SetActiveCameraCommand, SetLocalTransformCommand, SetCameraDescriptionCommand, SetEntityVisibilityCommand, AddLightCommand, SetLightDescriptionCommand, SetSkyEnvironmentCommand>;

// A refused edit says why in its message.
struct WorldEditResult final
{
	bool bAccepted = false;
	std::string Message;
};
