// Owns the stored form of a scene asset.

#include "Assets/Public/Cooked/CookedAssets.h"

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
		const auto nameCount = GetCount(name.size(), "scene name");
		output.WriteValue(nameCount);
		auto* const nameData = name.data();
		const auto nameLength = name.size();
		output.WriteBytes(nameData, nameLength);
	}

	static CameraDesc ReadCamera(Files::BinarySpanReader& reader)
	{
		CameraDesc camera;
		camera.Name = ReadName(reader);
		camera.Position = reader.Read<DirectX::XMFLOAT3>();
		camera.YawRadians = reader.Read<float>();
		camera.PitchRadians = reader.Read<float>();
		camera.FovYDegrees = reader.Read<float>();
		camera.NearZ = reader.Read<float>();
		camera.FarZ = reader.Read<float>();
		return camera;
	}

	static void WriteCamera(Files::BinaryFileWriter& output, const CameraDesc& camera)
	{
		WriteName(output, camera.Name);
		output.WriteValue(camera.Position);
		output.WriteValue(camera.YawRadians);
		output.WriteValue(camera.PitchRadians);
		output.WriteValue(camera.FovYDegrees);
		output.WriteValue(camera.NearZ);
		output.WriteValue(camera.FarZ);
	}

	static SceneLightPayload ReadLightPayload(Files::BinarySpanReader& reader, SceneLightKind kind)
	{
		switch (kind)
		{
			case SceneLightKind::Directional:
				return reader.Read<DirectionalLightDesc>();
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

	static SceneLightDesc ReadLight(Files::BinarySpanReader& reader)
	{
		SceneLightDesc light;
		const auto kind = reader.Read<SceneLightKind>();
		light.Common.Name = ReadName(reader);
		light.Common.WorldTransform = reader.Read<DirectX::XMFLOAT4X4>();
		light.Common.Color = reader.Read<DirectX::XMFLOAT3>();
		light.Common.bVisible = reader.Read<std::uint8_t>() != 0;
		light.Common.bCastShadow = reader.Read<std::uint8_t>() != 0;
		light.Payload = ReadLightPayload(reader, kind);
		return light;
	}

	static void WriteLight(Files::BinaryFileWriter& output, const SceneLightDesc& light)
	{
		if (light.GetKind() == SceneLightKind::Unknown)
		{
			throw Diagnostics::Error("Scene light has no kind to cook.");
		}

		const auto lightKind = light.GetKind();
		output.WriteValue(lightKind);
		WriteName(output, light.Common.Name);
		output.WriteValue(light.Common.WorldTransform);
		output.WriteValue(light.Common.Color);
		output.WriteValue(std::uint8_t{light.Common.bVisible});
		output.WriteValue(std::uint8_t{light.Common.bCastShadow});
		std::visit([&output](const auto& kindDesc) { output.WriteValue(kindDesc); }, light.Payload);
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
		ids.reserve((std::max) (scene.MeshAssetReferences.size(), scene.MaterialAssetReferences.size()));
		for (std::size_t index = 0; index < scene.MeshAssetReferences.size(); ++index)
		{
			const SceneMeshReference& reference = scene.MeshAssetReferences[index];
			const bool bKnownKind = reference.MeshAssetKind == SceneMeshKind::Static || reference.MeshAssetKind == SceneMeshKind::Skeletal;
			if (reference.MeshAssetId == InvalidAssetId || !bKnownKind)
			{
				const std::string message = std::format("Cooked scene mesh reference {} has an invalid asset ID or kind.", index);
				throw Diagnostics::Error(message);
			}
			ids.push_back(reference.MeshAssetId);
		}
		RequireUniqueAssetIds(ids);

		ids.assign(scene.MaterialAssetReferences.begin(), scene.MaterialAssetReferences.end());
		if (std::ranges::find(ids, InvalidAssetId) != ids.end())
		{
			throw Diagnostics::Error("Cooked scene contains an invalid material asset reference.");
		}
		RequireUniqueAssetIds(ids);

		if (std::ranges::find(scene.SkeletonRefs, InvalidAssetId) != scene.SkeletonRefs.end())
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
		const bool bHasMesh = instance.MeshAssetIndex < scene.MeshAssetReferences.size();
		if (!bHasMesh || instance.SourceInstanceId == 0)
		{
			return false;
		}

		const auto materialAssetReferenceCount = scene.MaterialAssetReferences.size();
		const bool bValidMaterial = IsOptionalReferenceInRange(instance.MaterialAssetIndex, materialAssetReferenceCount, kInvalidSceneMaterialIndex);
		const bool bHasSkeleton = instance.SkeletonRefIndex != kInvalidSceneSkeletonIndex;
		const bool bSkeletalMesh = scene.MeshAssetReferences[instance.MeshAssetIndex].MeshAssetKind == SceneMeshKind::Skeletal;
		const bool bValidBinding = bHasSkeleton == bSkeletalMesh && IsOptionalReferenceInRange(instance.SkeletonRefIndex, scene.SkeletonRefs.size(), kInvalidSceneSkeletonIndex);
		return bValidMaterial && bValidBinding;
	}

	static void ValidateScene(const SceneDesc& scene)
	{
		ValidateResourceReferences(scene);
		for (std::size_t index = 0; index < scene.Instances.size(); ++index)
		{
			if (!IsValidInstance(scene, scene.Instances[index]))
			{
				const std::string message = std::format("Cooked scene instance {} has invalid data or references.", index);
				throw Diagnostics::Error(message);
			}
		}
		for (const SceneAnimationReference& reference : scene.AnimationReferences)
		{
			if (reference.AnimationAssetId == InvalidAssetId || reference.SourceInstanceId == 0)
			{
				throw Diagnostics::Error("Cooked scene contains an invalid animation reference.");
			}
		}
	}

	SceneDesc ReadScene(std::span<const std::uint8_t> bytes)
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

		SceneDesc scene;
		for (std::uint32_t index = 0; index < meshCount; ++index)
		{
			const auto id = reader.Read<AssetId>();
			const auto kind = reader.Read<SceneMeshKind>();
			scene.MeshAssetReferences.push_back({id, kind});
		}
		scene.MaterialAssetReferences = reader.ReadArray<AssetId>(materialCount);
		scene.Instances = reader.ReadArray<SceneInstanceDesc>(instanceCount);
		scene.SkeletonRefs = reader.ReadArray<AssetId>(skeletonCount);
		scene.AnimationReferences = reader.ReadArray<SceneAnimationReference>(animationCount);
		for (std::uint32_t index = 0; index < cameraCount; ++index)
		{
			CameraDesc camera = ReadCamera(reader);
			scene.Cameras.push_back(std::move(camera));
		}
		for (std::uint32_t index = 0; index < lightCount; ++index)
		{
			SceneLightDesc light = ReadLight(reader);
			scene.Lights.push_back(std::move(light));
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
		const auto meshAssetReferenceCount = GetCount(scene.MeshAssetReferences.size(), "scene");
		output.WriteValue(meshAssetReferenceCount);
		const auto materialAssetReferenceCount = GetCount(scene.MaterialAssetReferences.size(), "scene");
		output.WriteValue(materialAssetReferenceCount);
		const auto instanceCount = GetCount(scene.Instances.size(), "scene");
		output.WriteValue(instanceCount);
		const auto skeletonRefCount = GetCount(scene.SkeletonRefs.size(), "scene");
		output.WriteValue(skeletonRefCount);
		const auto animationReferenceCount = GetCount(scene.AnimationReferences.size(), "scene");
		output.WriteValue(animationReferenceCount);
		const auto cameraCount = GetCount(scene.Cameras.size(), "scene");
		output.WriteValue(cameraCount);
		const auto lightCount = GetCount(scene.Lights.size(), "scene");
		output.WriteValue(lightCount);

		for (const SceneMeshReference& reference : scene.MeshAssetReferences)
		{
			output.WriteValue(reference.MeshAssetId);
			output.WriteValue(reference.MeshAssetKind);
		}
		output.WriteArray(scene.MaterialAssetReferences);
		output.WriteArray(scene.Instances);
		output.WriteArray(scene.SkeletonRefs);
		output.WriteArray(scene.AnimationReferences);
		for (const CameraDesc& camera : scene.Cameras)
		{
			WriteCamera(output, camera);
		}
		for (const SceneLightDesc& light : scene.Lights)
		{
			WriteLight(output, light);
		}
		output.Close();
	}
}
