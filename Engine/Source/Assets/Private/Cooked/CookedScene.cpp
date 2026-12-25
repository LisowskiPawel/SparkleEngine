// Reads and writes the cooked scene file: asset references, instances, cameras and lights.

#include "Assets/Public/Cooked/CookedAssets.h"

#include "Assets/Public/AssetLoadBudget.h"
#include "Assets/Public/Scene/SceneDesc.h"
#include "Cooked/CookedFormat.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinaryFileWriter.h"

#include <algorithm>
#include <format>
#include <span>
#include <utility>

namespace Assets
{
	static constexpr std::uint32_t kSceneMagic = 0x4E454353u; // SCEN

	// Instances and animation references are stored as whole arrays, so their layout is part of the file format.
	static_assert(sizeof(SceneInstanceDesc) == 88);
	static_assert(sizeof(SceneAnimationReference) == 16);

	static std::string ReadName(Files::BinarySpanReader& reader)
	{
		const auto byteCount = reader.Read<std::uint32_t>();
		return reader.ReadString(byteCount);
	}

	static void WriteName(Files::BinaryFileWriter& output, const std::string& name)
	{
		output.WriteValue(GetCount(name.size(), "scene name"));
		output.WriteBytes(name.data(), name.size());
	}

	static CameraDesc ReadCamera(Files::BinarySpanReader& reader)
	{
		CameraDesc camera;
		camera.name = ReadName(reader);
		camera.position = reader.Read<DirectX::XMFLOAT3>();
		camera.yawRadians = reader.Read<float>();
		camera.pitchRadians = reader.Read<float>();
		camera.fovYDegrees = reader.Read<float>();
		camera.nearZ = reader.Read<float>();
		camera.farZ = reader.Read<float>();
		return camera;
	}

	static void WriteCamera(Files::BinaryFileWriter& output, const CameraDesc& camera)
	{
		WriteName(output, camera.name);
		output.WriteValue(camera.position);
		output.WriteValue(camera.yawRadians);
		output.WriteValue(camera.pitchRadians);
		output.WriteValue(camera.fovYDegrees);
		output.WriteValue(camera.nearZ);
		output.WriteValue(camera.farZ);
	}

	static SceneLightPayload ReadLightPayload(Files::BinarySpanReader& reader, SceneLightKind kind)
	{
		switch (kind)
		{
			case SceneLightKind::Directional:
				return reader.Read<SceneDirectionalLightDesc>();
			case SceneLightKind::Point:
				return reader.Read<PointLightDesc>();
			case SceneLightKind::Spot:
				return reader.Read<SpotLightDesc>();
			case SceneLightKind::Rect:
				return reader.Read<RectLightDesc>();
			default:
				throw Diagnostics::Error("Cooked scene light has an unknown kind.");
		}
	}

	static void WriteLightPayload(Files::BinaryFileWriter& output, const SceneLightDesc& light)
	{
		switch (light.GetKind())
		{
			case SceneLightKind::Directional:
				output.WriteValue(*light.GetDirectional());
				break;
			case SceneLightKind::Point:
				output.WriteValue(*light.GetPoint());
				break;
			case SceneLightKind::Spot:
				output.WriteValue(*light.GetSpot());
				break;
			case SceneLightKind::Rect:
				output.WriteValue(*light.GetRect());
				break;
			default:
				throw Diagnostics::Error("Scene light has no kind to cook.");
		}
	}

	static SceneLightDesc ReadLight(Files::BinarySpanReader& reader)
	{
		SceneLightDesc light;
		const auto kind = reader.Read<SceneLightKind>();
		light.common.name = ReadName(reader);
		light.common.worldTransform = reader.Read<DirectX::XMFLOAT4X4>();
		light.common.color = reader.Read<DirectX::XMFLOAT3>();
		light.common.bVisible = reader.Read<std::uint8_t>() != 0;
		light.common.bCastShadow = reader.Read<std::uint8_t>() != 0;
		light.payload = ReadLightPayload(reader, kind);
		return light;
	}

	static void WriteLight(Files::BinaryFileWriter& output, const SceneLightDesc& light)
	{
		output.WriteValue(light.GetKind());
		WriteName(output, light.common.name);
		output.WriteValue(light.common.worldTransform);
		output.WriteValue(light.common.color);
		output.WriteValue(std::uint8_t{light.common.bVisible});
		output.WriteValue(std::uint8_t{light.common.bCastShadow});
		WriteLightPayload(output, light);
	}

	static void RequireUniqueAssetIds(std::span<AssetId> ids)
	{
		std::ranges::sort(ids);
		if (std::ranges::adjacent_find(ids) != ids.end())
		{
			throw Diagnostics::Error("Cooked scene contains duplicate resource asset references.");
		}
	}

	static void ValidateResourceReferences(const SceneDesc& scene)
	{
		std::vector<AssetId> ids;
		ids.reserve((std::max)(scene.meshAssetReferences.size(), scene.materialAssetReferences.size()));
		for (std::size_t index = 0; index < scene.meshAssetReferences.size(); ++index)
		{
			const auto& reference = scene.meshAssetReferences[index];
			const bool bKnownKind = reference.meshAssetKind == SceneMeshKind::Static || reference.meshAssetKind == SceneMeshKind::Skeletal;
			if (reference.meshAssetId == InvalidAssetId || !bKnownKind)
			{
				throw Diagnostics::Error(std::format("Cooked scene mesh reference {} has an invalid asset ID or kind.", index));
			}
			ids.push_back(reference.meshAssetId);
		}
		RequireUniqueAssetIds(ids);

		ids.assign(scene.materialAssetReferences.begin(), scene.materialAssetReferences.end());
		if (std::ranges::find(ids, InvalidAssetId) != ids.end())
		{
			throw Diagnostics::Error("Cooked scene contains an invalid material asset reference.");
		}
		RequireUniqueAssetIds(ids);

		if (std::ranges::find(scene.skeletonRefs, InvalidAssetId) != scene.skeletonRefs.end())
		{
			throw Diagnostics::Error("Cooked scene contains an invalid skeleton asset reference.");
		}
	}

	static bool IsOptionalReferenceInRange(std::uint32_t index, std::size_t count, std::uint32_t absent)
	{
		return index == absent || index < count;
	}

	static bool IsValidInstance(const SceneDesc& scene, const SceneInstanceDesc& instance)
	{
		const bool bHasMesh = instance.meshAssetIndex < scene.meshAssetReferences.size();
		if (!bHasMesh || instance.sourceInstanceId == 0)
		{
			return false;
		}

		const bool bValidMaterial = IsOptionalReferenceInRange(instance.materialAssetIndex, scene.materialAssetReferences.size(), kInvalidSceneMaterialIndex);
		const bool bHasSkeleton = instance.skeletonRefIndex != kInvalidSceneSkeletonIndex;
		const bool bSkeletalMesh = scene.meshAssetReferences[instance.meshAssetIndex].meshAssetKind == SceneMeshKind::Skeletal;
		const bool bValidBinding = bHasSkeleton == bSkeletalMesh && IsOptionalReferenceInRange(instance.skeletonRefIndex, scene.skeletonRefs.size(), kInvalidSceneSkeletonIndex);
		return bValidMaterial && bValidBinding;
	}

	static void ValidateScene(const SceneDesc& scene)
	{
		ValidateResourceReferences(scene);
		for (std::size_t index = 0; index < scene.instances.size(); ++index)
		{
			if (!IsValidInstance(scene, scene.instances[index]))
			{
				throw Diagnostics::Error(std::format("Cooked scene instance {} has invalid data or references.", index));
			}
		}
		for (const SceneAnimationReference& reference : scene.animationReferences)
		{
			if (reference.animationAssetId == InvalidAssetId || reference.sourceInstanceId == 0)
			{
				throw Diagnostics::Error("Cooked scene contains an invalid animation reference.");
			}
		}
	}

	SceneDesc ReadScene(std::span<const std::uint8_t> bytes, AssetLoadBudget& budget)
	{
		Files::BinarySpanReader reader(bytes);
		RequireMagic(reader, kSceneMagic, "scene");
		const auto meshCount = reader.Read<std::uint32_t>();
		const auto materialCount = reader.Read<std::uint32_t>();
		const auto instanceCount = reader.Read<std::uint32_t>();
		const auto skeletonCount = reader.Read<std::uint32_t>();
		const auto animationCount = reader.Read<std::uint32_t>();
		const auto cameraCount = reader.Read<std::uint32_t>();
		const auto lightCount = reader.Read<std::uint32_t>();

		// Every decoded element comes from at least as many file bytes, apart from the validation scratch.
		budget.Reserve(reader.GetRemainingByteCount());
		budget.Reserve((std::max)(meshCount, materialCount), sizeof(AssetId));

		SceneDesc scene;
		for (std::uint32_t index = 0; index < meshCount; ++index)
		{
			const auto id = reader.Read<AssetId>();
			const auto kind = reader.Read<SceneMeshKind>();
			scene.meshAssetReferences.push_back({id, kind});
		}
		scene.materialAssetReferences = reader.ReadArray<AssetId>(materialCount);
		scene.instances = reader.ReadArray<SceneInstanceDesc>(instanceCount);
		scene.skeletonRefs = reader.ReadArray<AssetId>(skeletonCount);
		scene.animationReferences = reader.ReadArray<SceneAnimationReference>(animationCount);
		for (std::uint32_t index = 0; index < cameraCount; ++index)
		{
			auto camera = ReadCamera(reader);
			scene.cameras.push_back(std::move(camera));
		}
		for (std::uint32_t index = 0; index < lightCount; ++index)
		{
			auto light = ReadLight(reader);
			scene.lights.push_back(std::move(light));
		}

		if (reader.GetRemainingByteCount() != 0)
		{
			throw Diagnostics::Error("Cooked scene contains unexpected trailing bytes; recook the asset.");
		}
		ValidateScene(scene);
		return scene;
	}

	void WriteScene(const std::filesystem::path& path, const SceneDesc& scene)
	{
		ValidateScene(scene);

		Files::BinaryFileWriter output(path);
		output.WriteValue(kSceneMagic);
		output.WriteValue(GetCount(scene.meshAssetReferences.size(), "scene"));
		output.WriteValue(GetCount(scene.materialAssetReferences.size(), "scene"));
		output.WriteValue(GetCount(scene.instances.size(), "scene"));
		output.WriteValue(GetCount(scene.skeletonRefs.size(), "scene"));
		output.WriteValue(GetCount(scene.animationReferences.size(), "scene"));
		output.WriteValue(GetCount(scene.cameras.size(), "scene"));
		output.WriteValue(GetCount(scene.lights.size(), "scene"));

		for (const SceneMeshReference& reference : scene.meshAssetReferences)
		{
			output.WriteValue(reference.meshAssetId);
			output.WriteValue(reference.meshAssetKind);
		}
		output.WriteArray(scene.materialAssetReferences);
		output.WriteArray(scene.instances);
		output.WriteArray(scene.skeletonRefs);
		output.WriteArray(scene.animationReferences);
		for (const CameraDesc& camera : scene.cameras)
		{
			WriteCamera(output, camera);
		}
		for (const SceneLightDesc& light : scene.lights)
		{
			WriteLight(output, light);
		}
		output.Close();
	}
}
