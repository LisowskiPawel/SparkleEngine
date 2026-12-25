// The editor's working view of the world: what the user currently sees, has selected and can undo.

#pragma once

#include "Scene/SceneObjectSelection.h"
#include "Scene/Transactions/EditorTransactionHistory.h"
#include "GameFramework/Public/World/WorldReadView.h"

#include <functional>

class EditorSceneSession final
{
public:
	EditorSceneSession(std::function<WorldReadView()> acquireReadView, EditorTransactionHistory::SubmitFunction submit);

	void Refresh();
	void Select(const SceneObjectSelection& selection);
	void ToggleVisibility(const SceneObjectSelection& selection, bool bWasVisible);

	const WorldReadView& GetWorld() const noexcept { return m_world; }

	const WorldCameraReadData* FindCamera(EntityId entity) const noexcept;
	const WorldLightReadData* FindLight(EntityId entity) const noexcept;
	const WorldMeshReadData* FindMesh(EntityId entity) const noexcept;

	const SceneObjectSelection& GetSelection() const noexcept { return m_selection; }

	EditorTransactionHistory& GetHistory() noexcept { return m_history; }

private:
	bool Contains(const SceneObjectSelection& selection) const noexcept;

	std::function<WorldReadView()> m_acquireReadView;
	WorldReadView m_world;
	SceneObjectSelection m_selection;
	EditorTransactionHistory m_history;
};
