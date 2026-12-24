#pragma once

#include <cstdint>
#include <span>
#include <string>

class EditorSceneSession;

namespace SceneObjectPresentation
{
	struct Entry;
}

enum class SceneOutlinerFilter : std::uint8_t
{
	All,
	Cameras,
	Lights,
	Meshes
};

class SceneOutlinerPanel final
{
public:
	explicit SceneOutlinerPanel(EditorSceneSession& scene) noexcept :
		m_scene(scene)
	{
	}

	void BuildUI(float topInsetPixels, float& widthPixels, bool bDisableInteraction);

private:
	void BuildToolbar();
	void BuildSceneRows();
	template <typename T> void DrawEntrySection(SceneOutlinerFilter filter, const char* label, std::span<const T> entries);
	bool MatchesFilter(const SceneObjectPresentation::Entry& entry) const noexcept;
	void DrawSelectionEntry(const SceneObjectPresentation::Entry& entry);

	EditorSceneSession& m_scene;
	int m_activeFilter = 0;
	std::string m_filterText;
};
