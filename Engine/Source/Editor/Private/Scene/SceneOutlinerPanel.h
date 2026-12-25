// The scene outliner: lets the user find, select and hide the objects of the open level.

#pragma once

#include "Scene/SceneObjectPresentation.h"

#include <cstdint>
#include <string>

class EditorSceneSession;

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
	explicit SceneOutlinerPanel(EditorSceneSession& scene) noexcept;

	void BuildUI(float topInsetPixels, float& widthPixels, bool bDisableInteraction);

private:
	void BuildToolbar();
	void BuildSceneRows();
	bool BeginSection(SceneOutlinerFilter filter, const char* label) const;
	void DrawEntry(const SceneObjectPresentation::Entry& entry);

	EditorSceneSession& m_scene;
	SceneOutlinerFilter m_activeFilter = SceneOutlinerFilter::All;
	std::string m_filterText;
};
