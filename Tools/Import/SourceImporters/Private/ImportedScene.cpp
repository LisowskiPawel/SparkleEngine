// One source scene after import, in engine units and coordinates, before it is cooked.

#include "SourceImporters/Public/ImportedScene.h"

#include "Assets/Public/Scene/Transform.h"

#include <algorithm>
#include <utility>

float ReflectanceFromIor(float ior) noexcept
{
	const float amplitude = (ior - 1.0f) / (ior + 1.0f);
	return amplitude * amplitude;
}

void ImportedScene::AppendCamera(CameraDesc camera, DirectX::FXMMATRIX worldTransform)
{
	const Transform pose(worldTransform);
	const DirectX::XMFLOAT3 rotationEuler = pose.GetRotationEuler();
	camera.position = pose.GetTranslation();
	camera.yawRadians = rotationEuler.y;
	camera.pitchRadians = rotationEuler.x;
	cameras.push_back(std::move(camera));
}

// The cooked mesh writer and manifest reject streams and record counts beyond their 32-bit index range.
std::uint32_t ImportedScene::AppendMeshPrimitive(ImportedMeshPrimitive primitive)
{
	meshPrimitives.push_back(std::move(primitive));
	return static_cast<std::uint32_t>(meshPrimitives.size() - 1);
}

std::optional<std::uint32_t> ImportedScene::FindMeshPrimitive(std::uint32_t sourceMeshIndex, std::uint32_t sourcePrimitiveIndex) const noexcept
{
	const auto found = std::ranges::find_if(
		meshPrimitives,
		[sourceMeshIndex, sourcePrimitiveIndex](const ImportedMeshPrimitive& primitive)
		{ return primitive.sourceMeshIndex == sourceMeshIndex && primitive.sourcePrimitiveIndex == sourcePrimitiveIndex; });
	if (found == meshPrimitives.end())
	{
		return std::nullopt;
	}
	return static_cast<std::uint32_t>(found - meshPrimitives.begin());
}
