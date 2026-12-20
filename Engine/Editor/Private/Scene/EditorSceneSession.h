#pragma once

#include "Scene/SceneObjectSelection.h"
#include "Scene/Transactions/EditorTransactionHistory.h"
#include "World/WorldMaterialVariantView.h"
#include "World/WorldReadView.h"

#include <functional>

struct EditorSceneSource final
{
	std::function<WorldReadView()> AcquireReadView;
	std::function<WorldMaterialVariantView()> MaterialVariants;
};

class EditorSceneSession final
{
public:
	EditorSceneSession(EditorSceneSource source, EditorTransactionHistory::SubmitFunction submit);

	void Refresh();
	void Select(const SceneObjectSelection& selection);
	void ToggleVisibility(const SceneObjectSelection& selection, bool bWasVisible);

	const WorldReadView& GetWorld() const noexcept { return m_world; }

	const WorldMaterialVariantView& GetMaterialVariants() const noexcept { return m_materialVariants; }

	const WorldCameraReadData* FindCamera(EntityId entity) const noexcept;
	const WorldLightReadData* FindLight(EntityId entity) const noexcept;
	const WorldMeshReadData* FindMesh(EntityId entity) const noexcept;

	const SceneObjectSelection& GetSelection() const noexcept { return m_selection; }

	EditorTransactionHistory& GetHistory() noexcept { return m_history; }

private:
	bool Contains(const SceneObjectSelection& selection) const noexcept;

	EditorSceneSource m_source;
	WorldReadView m_world;
	WorldMaterialVariantView m_materialVariants;
	SceneObjectSelection m_selection;
	EditorTransactionHistory m_history;
};
