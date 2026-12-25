// Loads a scene asset and every resource it references.

#pragma once

#include "Assets/Public/AssetLoadBudget.h"
#include "Core/Public/Files/DirectoryReadLock.h"
#include "SceneLoading/LoadedScene.h"

#include <filesystem>
#include <span>

SceneDesc LoadSceneDescription(const Files::DirectoryReadLock& files, const std::filesystem::path& sceneAsset, Assets::AssetLoadBudget& budget);

// Fills one mesh per reference, so separate ranges of a scene can load on separate workers.
void LoadSceneMeshes(const Files::DirectoryReadLock& files, Assets::AssetLoadBudget& budget, std::span<const SceneMeshReference> references, std::span<std::shared_ptr<const Mesh>> meshes);

void LoadSceneResources(const Files::DirectoryReadLock& files, Assets::AssetLoadBudget& budget, LoadedScene& scene);
