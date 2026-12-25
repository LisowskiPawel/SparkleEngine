// How a scene object is named and symbolised wherever the editor lists it.

#pragma once

#include "Scene/SceneObjectSelection.h"
#include "Assets/Public/Scene/Sky/SceneSkyDesc.h"

#include <string>
#include <optional>

struct WorldCameraReadData;
struct WorldLightReadData;
struct WorldMeshReadData;

namespace SceneObjectPresentation
{
	struct Entry final
	{
		std::string Label;
		const char* TypeLabel;
		SceneObjectSelection Selection;
		bool bVisible;
		const char* Glyph;
	};

	Entry BuildEntry(const WorldCameraReadData& camera, std::size_t index);
	Entry BuildEntry(const WorldLightReadData& light, std::size_t index);
	Entry BuildEntry(const WorldMeshReadData& mesh, std::size_t index);
	Entry BuildEntry(const std::optional<SceneSkyDesc>& sky);
}
