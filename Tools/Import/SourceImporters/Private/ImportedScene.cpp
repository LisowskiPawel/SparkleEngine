// One source scene after import, in engine units and coordinates, before it is cooked.

#include "SourceImporters/Public/ImportedScene.h"

#include "Assets/Public/Scene/Transform.h"

#include <algorithm>
#include <utility>

const ImportedTextureSource* ImportedMaterial::FindTexture(ImportedTextureSlot slot) const noexcept
{
	const auto found = std::ranges::find(TextureSources, slot, &ImportedTextureSource::Slot);
	const auto texture = found != TextureSources.end() ? &*found : nullptr;
	return texture;
}

void ImportedScene::AppendCamera(CameraDesc camera, DirectX::FXMMATRIX worldTransform)
{
	const Transform pose(worldTransform);
	const DirectX::XMFLOAT3 rotationEuler = pose.GetRotationEuler();
	camera.Position = pose.GetTranslation();
	camera.YawRadians = rotationEuler.y;
	camera.PitchRadians = rotationEuler.x;
	Cameras.push_back(std::move(camera));
}

// The cooked mesh writer and manifest reject streams and record counts beyond their 32-bit index range.
std::uint32_t ImportedScene::AppendMeshPrimitive(ImportedMeshPrimitive primitive)
{
	MeshPrimitives.push_back(std::move(primitive));
	const std::uint32_t appendMeshPrimitive = static_cast<std::uint32_t>(MeshPrimitives.size() - 1);
	return appendMeshPrimitive;
}

std::optional<std::uint32_t> ImportedScene::FindMeshPrimitive(std::uint32_t sourceMeshIndex, std::uint32_t sourcePrimitiveIndex) const noexcept
{
	const auto found = std::ranges::find_if(
		MeshPrimitives,
		[sourceMeshIndex, sourcePrimitiveIndex](const ImportedMeshPrimitive& primitive)
		{
			const bool bMatches = primitive.SourceMeshIndex == sourceMeshIndex && primitive.SourcePrimitiveIndex == sourcePrimitiveIndex;
			return bMatches;
		});
	const bool bMissingFound = found == MeshPrimitives.end();
	if (bMissingFound)
	{
		return std::nullopt;
	}

	auto meshPrimitive = static_cast<std::uint32_t>(found - MeshPrimitives.begin());
	return meshPrimitive;
}
