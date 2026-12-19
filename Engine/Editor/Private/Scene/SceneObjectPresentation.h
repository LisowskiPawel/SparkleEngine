#pragma once

#include "Icons/EditorIcon.h"
#include "Scene/SceneObjectSelection.h"
#include "World/SkyEnvironment.h"

#include <string>
#include <optional>
#include <string_view>
#include <variant>

struct WorldCameraReadData;
struct WorldLightReadData;
struct WorldMeshReadData;

namespace SceneObjectPresentation
{
	struct Entry final
	{
		// Authored names borrow the retained world view; generated labels own their text.
		std::variant<std::string_view, std::string> Label;
		const char* TypeLabel;
		SceneObjectSelection Selection;
		bool bVisible;
		EditorIcons::EditorIcon Icon;

		std::string_view GetLabel() const noexcept;
	};

	Entry BuildEntry(const WorldCameraReadData& camera, std::size_t index);
	Entry BuildEntry(const WorldLightReadData& light, std::size_t index);
	Entry BuildEntry(const WorldMeshReadData& mesh, std::size_t index);
	Entry BuildEntry(const std::optional<SkyEnvironment>& sky, std::size_t index);
}
