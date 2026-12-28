// The scene outliner: lets the user find, select and hide the objects of the open level.

#pragma once

#include "Scene/SceneObjectPresentation.h"

#include <string>

class EditorSceneSession;

class SceneOutlinerPanel final
{
public:
	explicit SceneOutlinerPanel(EditorSceneSession& scene) noexcept;

	// Draws into the side panel the workspace has begun.
	void Draw();

private:
	void DrawSearch();
	void DrawSceneRows();
	void DrawEntry(const SceneObjectPresentation::Entry& entry);

	EditorSceneSession& m_scene;
	std::string m_searchText;
};
