// One scene asset with everything it references, loaded and ready to install into a world.

#include "SceneLoading/LoadedScene.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Cooked/CookedAssets.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Platform/Public/Threading/ParallelFor.h"

#include <exception>
#include <format>
#include <functional>
#include <mutex>
#include <span>
#include <utility>

using Paths::CookedResourceKind;
using AssetFileDecoder = std::function<void(std::span<const std::uint8_t> bytes)>;

// Every asset file loads the same way: map it, decode its bytes, and name the file when decoding fails.
static void LoadAssetFile(const Files::DirectoryReadLock& files, const std::filesystem::path& path, const AssetFileDecoder& decode)
{
	try
	{
		const Files::MappedFile file = files.Map(path);
		decode(file.GetBytes());
	}
	catch (const Diagnostics::Error& error)
	{
		throw Diagnostics::Error(std::format("Could not load '{}': {}", path.generic_string(), error.what()));
	}
}

SceneDesc LoadSceneDescription(const Files::DirectoryReadLock& files, const std::filesystem::path& sceneAsset)
{
	SceneDesc description;
	const std::filesystem::path path = Paths::CookedSceneAsset(sceneAsset);
	LoadAssetFile(files, path, [&](std::span<const std::uint8_t> bytes) { description = Assets::ReadScene(bytes); });
	return description;
}

static std::shared_ptr<const Mesh> LoadMesh(const Files::DirectoryReadLock& files, const SceneMeshReference& reference)
{
	const std::filesystem::path path = Paths::CookedResource(CookedResourceKind::Mesh, reference.meshAssetId);
	Mesh mesh;
	LoadAssetFile(files, path, [&](std::span<const std::uint8_t> bytes) { mesh = Assets::ReadMesh(bytes, reference.meshAssetKind); });
	return std::make_shared<const Mesh>(std::move(mesh));
}

// A scene can hold ten thousand small mesh files, and opening one takes longer than reading it. The lane's workers open
// them side by side.
static void LoadMeshes(enki::TaskScheduler* ioLane, const Files::DirectoryReadLock& files, LoadedScene& scene)
{
	const std::vector<SceneMeshReference>& references = scene.description.meshAssetReferences;
	scene.meshes.resize(references.size());
	std::mutex failureMutex;
	std::exception_ptr failure;
	const auto loadRange = [&](std::uint32_t begin, std::uint32_t end)
	{
		try
		{
			for (std::uint32_t index = begin; index < end; ++index)
			{
				scene.meshes[index] = LoadMesh(files, references[index]);
			}
		}
		catch (...)
		{
			const std::scoped_lock lock(failureMutex);
			failure = std::current_exception();
		}
	};
	ParallelFor(ioLane, static_cast<std::uint32_t>(references.size()), 1u, loadRange);
	if (failure)
	{
		std::rethrow_exception(failure);
	}
}

static void LoadMaterials(const Files::DirectoryReadLock& files, LoadedScene& scene)
{
	const std::vector<Assets::AssetId>& ids = scene.description.materialAssetReferences;
	scene.materials.reserve(ids.size());
	for (const Assets::AssetId id : ids)
	{
		const std::filesystem::path path = Paths::CookedResource(CookedResourceKind::Material, id);
		LoadAssetFile(files, path, [&](std::span<const std::uint8_t> bytes) { scene.materials.push_back(Assets::ReadMaterial(bytes)); });
	}
}

static void LoadSkeletons(const Files::DirectoryReadLock& files, LoadedScene& scene)
{
	const std::vector<Assets::AssetId>& ids = scene.description.skeletonRefs;
	scene.skeletons.reserve(ids.size());
	for (const Assets::AssetId id : ids)
	{
		const std::filesystem::path path = Paths::CookedResource(CookedResourceKind::Skeleton, id);
		LoadAssetFile(files, path, [&](std::span<const std::uint8_t> bytes) { scene.skeletons.push_back(LoadSkeleton(bytes, id)); });
	}
}

// Clips bind to the scene's skeletons, which must already be loaded.
static void LoadAnimations(const Files::DirectoryReadLock& files, LoadedScene& scene)
{
	const std::vector<SceneAnimationReference>& references = scene.description.animationReferences;
	scene.animations.reserve(references.size());
	for (const SceneAnimationReference& reference : references)
	{
		const std::filesystem::path path = Paths::CookedResource(CookedResourceKind::Animation, reference.animationAssetId);
		LoadAssetFile(
			files,
			path,
			[&](std::span<const std::uint8_t> bytes)
			{
				AnimationClipResource clip = LoadAnimationClip(bytes, scene.skeletons);
				clip.sourceInstanceId = reference.sourceInstanceId;
				scene.animations.push_back(std::move(clip));
			});
	}
}

void LoadSceneResources(enki::TaskScheduler* ioLane, const Files::DirectoryReadLock& files, LoadedScene& scene)
{
	LoadMeshes(ioLane, files, scene);
	LoadMaterials(files, scene);
	LoadSkeletons(files, scene);
	LoadAnimations(files, scene);
}
