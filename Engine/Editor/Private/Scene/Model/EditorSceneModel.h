#pragma once

#include "Scene/SceneObjectSelection.h"
#include "World/WorldMaterialVariantView.h"
#include "World/WorldReadView.h"

#include <optional>

// Retains the immutable world snapshot used for this editor frame; no derived entry cache.
class EditorSceneModel final
{
public:
	EditorSceneModel() = default;
	EditorSceneModel(WorldReadView readView, WorldMaterialVariantView materialVariants);

	const WorldReadView& GetWorld() const noexcept { return m_readView; }

	const WorldMaterialVariantView& GetMaterialVariants() const noexcept { return m_materialVariants; }

	const WorldCameraReadData* FindCamera(EntityId entity) const noexcept;
	const WorldLightReadData* FindLight(EntityId entity) const noexcept;
	const WorldMeshReadData* FindMesh(EntityId entity) const noexcept;
	std::optional<bool> ReadVisibility(const SceneObjectSelection& selection) const noexcept;

	bool Contains(const SceneObjectSelection& selection) const noexcept { return ReadVisibility(selection).has_value(); }

private:
	WorldReadView m_readView;
	WorldMaterialVariantView m_materialVariants;
};
