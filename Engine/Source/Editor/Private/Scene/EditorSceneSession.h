// The editor's working view of the world: what the user currently sees, has selected and can undo.

#pragma once

#include "Scene/SceneObjectSelection.h"
#include "Scene/EditorTransactionHistory.h"
#include "GameFramework/Public/World/WorldReadView.h"

#include <algorithm>

// Finds the entity among the cameras, lights or meshes of a world, which lists each kind in ascending entity order.
template <typename TObject> const TObject* FindSceneObject(std::span<const TObject> objects, EntityId entity) noexcept
{
	const auto object = std::ranges::lower_bound(objects, entity, {}, &TObject::Entity);
	const auto sceneObject = object != objects.end() && object->Entity == entity ? &*object : nullptr;
	return sceneObject;
}

class EditorSceneSession final
{
public:
	// The world outlives the session.
	explicit EditorSceneSession(GameWorld& gameWorld);

	// The history refers to the session's own view of the world.
	EditorSceneSession(const EditorSceneSession&) = delete;
	EditorSceneSession& operator=(const EditorSceneSession&) = delete;

	// Returns true when the user should look through another camera: the one of a new level or one just activated.
	bool Refresh();
	void Select(const SceneObjectSelection& selection);
	void ToggleVisibility(const SceneObjectSelection& selection, bool bWasVisible);

	const WorldReadView& GetWorld() const noexcept { return m_world; }

	const SceneObjectSelection& GetSelection() const noexcept { return m_selection; }

	EditorTransactionHistory& GetHistory() noexcept { return m_history; }

private:
	bool Contains(const SceneObjectSelection& selection) const noexcept;

	GameWorld& m_gameWorld;
	WorldReadView m_world;
	SceneObjectSelection m_selection;
	EditorTransactionHistory m_history;
};
