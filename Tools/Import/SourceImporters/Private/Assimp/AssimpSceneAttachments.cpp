// Imports the cameras and lights attached to FBX scene nodes.

#include "Assimp/AssimpImporter.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Math/WorldCoordinateSystem.h"

#include <assimp/scene.h>

#include <algorithm>
#include <cmath>
#include <format>
#include <utility>

static DirectX::XMVECTOR ReflectAttachmentVector(const aiVector3D& source) noexcept
{
	return DirectX::XMVectorSet(source.x, source.y, -source.z, 0.0f);
}

static DirectX::XMMATRIX BuildAttachedOrientation(DirectX::FXMVECTOR position, const aiVector3D& sourceDirection, const aiVector3D& sourceUp)
{
	const auto direction = ReflectAttachmentVector(sourceDirection);
	const auto up = ReflectAttachmentVector(sourceUp);
	const auto perpendicular = DirectX::XMVector3Cross(up, direction);
	if (DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(perpendicular)) <= 1.0e-8f)
	{
		throw Diagnostics::Error("FBX node attachment has no usable orientation basis.");
	}
	return DirectX::XMMatrixInverse(nullptr, DirectX::XMMatrixLookToLH(position, direction, up));
}

static std::uint32_t RequireSourceNodeIndex(std::span<const AssimpSceneNode> nodes, const aiString& name)
{
	// The preorder matches Assimp's first-match lookup for duplicate node names.
	const auto found = std::ranges::find_if(nodes, [&name](const AssimpSceneNode& node) { return node.Node->mName == name; });
	if (found == nodes.end())
	{
		throw Diagnostics::Error(std::format("FBX attachment '{}' has no source node.", name.C_Str()));
	}
	return static_cast<std::uint32_t>(found - nodes.begin());
}

static void ImportCameras(const aiScene& scene, std::span<const AssimpSceneNode> nodes, float sourceMetersPerUnit, ImportedScene& importedScene)
{
	for (const aiCamera* source : std::span(scene.mCameras, scene.mNumCameras))
	{
		const auto cameraIndex = importedScene.cameras.size();
		if (source->mOrthographicWidth != 0.0f)
		{
			throw Diagnostics::Error(std::format("FBX camera {} uses an unsupported projection.", cameraIndex));
		}

		const float fovYRadians = 2.0f * std::atan(std::tan(source->mHorizontalFOV) / source->mAspect);
		CameraDesc camera{
			.name = source->mName.C_Str(),
			.fovYDegrees = DirectX::XMConvertToDegrees(fovYRadians),
			.nearZ = source->mClipPlaneNear * sourceMetersPerUnit,
			.farZ = source->mClipPlaneFar * sourceMetersPerUnit};

		// Undo Assimp's 2 * Position - LookAt rewrite before converting the attachment.
		const aiVector3D authoredDirection = source->mPosition * 2.0f - source->mLookAt;
		const auto reflectedPosition = ReflectAttachmentVector(source->mPosition);
		const auto position = DirectX::XMVectorScale(reflectedPosition, sourceMetersPerUnit);
		const auto localPose = BuildAttachedOrientation(position, authoredDirection, source->mUp);
		const auto nodeIndex = RequireSourceNodeIndex(nodes, source->mName);
		const auto worldTransform = localPose * DirectX::XMLoadFloat4x4(&nodes[nodeIndex].WorldTransform);
		importedScene.AppendCamera(std::move(camera), worldTransform);
	}
}

static DirectX::XMMATRIX BuildLightWorldTransform(const aiLight& source, const DirectX::XMFLOAT4X4& nodeWorldTransform, float metersPerUnit)
{
	using namespace DirectX;
	const auto reflectedPosition = ReflectAttachmentVector(source.mPosition);
	const auto position = XMVectorScale(reflectedPosition, metersPerUnit);
	const bool bPoint = source.mType == aiLightSource_POINT;
	const auto localPose = bPoint ? XMMatrixTranslationFromVector(position) : BuildAttachedOrientation(position, source.mDirection, source.mUp);
	return localPose * XMLoadFloat4x4(&nodeWorldTransform);
}

// The peak colour channel carries the light's strength in the unit of its kind.
static SceneLightPayload BuildLightPayload(const aiLight& source, DirectX::FXMMATRIX worldTransform, float peak, float metersPerUnit)
{
	using namespace DirectX;
	XMFLOAT3 direction;
	XMFLOAT3 tangent;
	const auto worldForward = XMVector3TransformNormal(XMLoadFloat3(&WorldCoordinates::kForward), worldTransform);
	const auto worldRight = XMVector3TransformNormal(XMLoadFloat3(&WorldCoordinates::kRight), worldTransform);
	XMStoreFloat3(&direction, XMVector3Normalize(worldForward));
	XMStoreFloat3(&tangent, XMVector3Normalize(worldRight));

	switch (source.mType)
	{
		case aiLightSource_DIRECTIONAL:
			return DirectionalLightDesc{.direction = direction, .illuminance = peak};
		case aiLightSource_POINT:
			return PointLightDesc{.intensity = peak};
		case aiLightSource_SPOT:
			// FBX stores full cone angles; the scene stores the angle from the axis.
			return SpotLightDesc{.direction = direction, .intensity = peak, .innerAngleRadians = source.mAngleInnerCone * 0.5f, .outerAngleRadians = source.mAngleOuterCone * 0.5f};
		case aiLightSource_AREA:
			return RectLightDesc{.direction = direction, .intensity = peak, .width = source.mSize.x * metersPerUnit, .tangent = tangent, .height = source.mSize.y * metersPerUnit};
		default:
			throw Diagnostics::Error(std::format("FBX light '{}' has an unsupported kind.", source.mName.C_Str()));
	}
}

static void ImportLights(const aiScene& scene, std::span<const AssimpSceneNode> nodes, float sourceMetersPerUnit, ImportedScene& importedScene)
{
	for (const aiLight* source : std::span(scene.mLights, scene.mNumLights))
	{
		const auto& sourceColor = source->mColorDiffuse;
		const float peak = std::max({sourceColor.r, sourceColor.g, sourceColor.b});
		const auto nodeIndex = RequireSourceNodeIndex(nodes, source->mName);
		const auto worldTransform = BuildLightWorldTransform(*source, nodes[nodeIndex].WorldTransform, sourceMetersPerUnit);

		auto& light = importedScene.lights.emplace_back();
		light.common.name = source->mName.C_Str();
		light.common.color = peak > 0.0f ? DirectX::XMFLOAT3{sourceColor.r / peak, sourceColor.g / peak, sourceColor.b / peak} : DirectX::XMFLOAT3{};
		DirectX::XMStoreFloat4x4(&light.common.worldTransform, worldTransform);
		light.payload = BuildLightPayload(*source, worldTransform, peak, sourceMetersPerUnit);
	}
}

void ImportAssimpSceneAttachments(const aiScene& source, std::span<const AssimpSceneNode> nodes, float sourceMetersPerUnit, ImportedScene& scene)
{
	ImportCameras(source, nodes, sourceMetersPerUnit, scene);
	ImportLights(source, nodes, sourceMetersPerUnit, scene);
}
