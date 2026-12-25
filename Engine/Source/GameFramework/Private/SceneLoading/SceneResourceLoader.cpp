// Loads a scene asset and every resource it references.

#include "PCH.h"
#include "SceneLoading/SceneResourceLoader.h"

#include "Animation/AnimationAssetLoader.h"
#include "Animation/SkeletonAssetLoader.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Cooked/CookedAssets.h"
#include "Core/Public/Diagnostics/Error.h"

#include <format>
#include <functional>
#include <utility>

using CookedFileDecoder = std::function<void(std::span<const std::uint8_t> bytes)>;

// Every cooked file loads the same way: map it, decode its bytes, and name the file when decoding fails.
static void LoadCookedFile(const Files::DirectoryReadLock& files, const std::filesystem::path& path, const CookedFileDecoder& decode)
{
	try
	{
		const auto file = files.Map(path);
		decode(file.GetBytes());
	}
	catch (const Diagnostics::Error& error)
	{
		throw Diagnostics::Error(std::format("Could not load '{}': {}", path.generic_string(), error.what()));
	}
}

SceneDesc LoadSceneDescription(const Files::DirectoryReadLock& files, const std::filesystem::path& sceneAsset, Assets::AssetLoadBudget& budget)
{
	SceneDesc description;
	const auto path = Paths::CookedSceneAsset(sceneAsset);
	LoadCookedFile(files, path, [&](std::span<const std::uint8_t> bytes) { description = Assets::ReadScene(bytes, budget); });
	return description;
}

void LoadSceneMeshes(const Files::DirectoryReadLock& files, Assets::AssetLoadBudget& budget, std::span<const SceneMeshReference> references, std::span<std::shared_ptr<const Mesh>> meshes)
{
	constexpr std::size_t sharedOwnershipAllowance = 64;
	for (std::size_t index = 0; index < references.size(); ++index)
	{
		const auto& reference = references[index];
		const auto path = Paths::CookedResource(Paths::CookedResourceKind::Mesh, reference.meshAssetId);
		LoadCookedFile(
		    files,
		    path,
		    [&](std::span<const std::uint8_t> bytes)
		    {
			    budget.Reserve(sizeof(Mesh) + sharedOwnershipAllowance);
			    auto mesh = Assets::ReadMesh(bytes, reference.meshAssetKind, budget);
			    meshes[index] = std::make_shared<const Mesh>(std::move(mesh));
		    });
	}
}

static void LoadMaterials(const Files::DirectoryReadLock& files, Assets::AssetLoadBudget& budget, LoadedScene& scene)
{
	const auto& ids = scene.description.materialAssetReferences;
	budget.Reserve(ids.size(), sizeof(MaterialDesc));
	scene.materials.reserve(ids.size());
	for (const Assets::AssetId id : ids)
	{
		const auto path = Paths::CookedResource(Paths::CookedResourceKind::Material, id);
		LoadCookedFile(files, path, [&](std::span<const std::uint8_t> bytes) { scene.materials.push_back(Assets::ReadMaterial(bytes, budget)); });
	}
}

static void LoadSkeletons(const Files::DirectoryReadLock& files, Assets::AssetLoadBudget& budget, LoadedScene& scene)
{
	const auto& ids = scene.description.skeletonRefs;
	budget.Reserve(ids.size(), sizeof(SkeletonResource));
	scene.skeletons.reserve(ids.size());
	for (const Assets::AssetId id : ids)
	{
		const auto path = Paths::CookedResource(Paths::CookedResourceKind::Skeleton, id);
		LoadCookedFile(files, path, [&](std::span<const std::uint8_t> bytes) { scene.skeletons.push_back(LoadSkeleton(bytes, id, budget)); });
	}
}

// Clips bind to the scene's skeletons, which must already be loaded.
static void LoadAnimations(const Files::DirectoryReadLock& files, Assets::AssetLoadBudget& budget, LoadedScene& scene)
{
	const auto& references = scene.description.animationReferences;
	budget.Reserve(references.size(), sizeof(AnimationClipResource));
	scene.animations.reserve(references.size());
	for (const SceneAnimationReference& reference : references)
	{
		const auto path = Paths::CookedResource(Paths::CookedResourceKind::Animation, reference.animationAssetId);
		LoadCookedFile(
		    files,
		    path,
		    [&](std::span<const std::uint8_t> bytes)
		    {
			    auto clip = LoadAnimationClip(bytes, scene.skeletons, budget);
			    clip.sourceInstanceId = reference.sourceInstanceId;
			    scene.animations.push_back(std::move(clip));
		    });
	}
}

void LoadSceneResources(const Files::DirectoryReadLock& files, Assets::AssetLoadBudget& budget, LoadedScene& scene)
{
	LoadMaterials(files, budget, scene);
	LoadSkeletons(files, budget, scene);
	LoadAnimations(files, budget, scene);
}
