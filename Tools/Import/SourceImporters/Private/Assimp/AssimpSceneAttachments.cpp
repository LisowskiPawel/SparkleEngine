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
	auto reflectAttachmentVector = DirectX::XMVectorSet(source.x, source.y, -source.z, 0.0f);
	return reflectAttachmentVector;
}

static DirectX::XMMATRIX BuildAttachedOrientation(DirectX::FXMVECTOR position, const aiVector3D& sourceDirection, const aiVector3D& sourceUp)
{
	const auto direction = ReflectAttachmentVector(sourceDirection);
	const auto up = ReflectAttachmentVector(sourceUp);
	const auto perpendicular = DirectX::XMVector3Cross(up, direction);
	const auto lengthSquared = DirectX::XMVector3LengthSq(perpendicular);
	const bool bXMVectorGetXAtOrBelowLimit = DirectX::XMVectorGetX(lengthSquared) <= 1.0e-8f;
	if (bXMVectorGetXAtOrBelowLimit)
	{
		throw Diagnostics::Error("FBX node attachment has no usable orientation basis.");
	}

	const auto viewMatrix = DirectX::XMMatrixLookToLH(position, direction, up);
	auto attachedOrientation = DirectX::XMMatrixInverse(nullptr, viewMatrix);
	return attachedOrientation;
}

static std::uint32_t RequireSourceNodeIndex(std::span<const AssimpSceneNode> nodes, const aiString& name)
{
	// The preorder matches Assimp's first-match lookup for duplicate node names.
	const auto found = std::ranges::find_if(
		nodes,
		[&name](const AssimpSceneNode& node)
		{
			const bool bMatches = node.Node->mName == name;
			return bMatches;
		});
	const bool bMissingFound = found == nodes.end();
	if (bMissingFound)
	{
		const char* nameText = name.C_Str();
		const std::string message = std::format("FBX attachment '{}' has no source node.", nameText);
		throw Diagnostics::Error(message);
	}

	const std::uint32_t requireSourceNodeIndex = static_cast<std::uint32_t>(found - nodes.begin());
	return requireSourceNodeIndex;
}

static void ImportCameras(const aiScene& scene, std::span<const AssimpSceneNode> nodes, float sourceMetersPerUnit, ImportedScene& importedScene)
{
	for (const aiCamera* source : std::span(scene.mCameras, scene.mNumCameras))
	{
		const auto cameraIndex = importedScene.Cameras.size();
		const bool bHasMOrthographicWidth = source->mOrthographicWidth != 0.0f;
		if (bHasMOrthographicWidth)
		{
			const std::string message = std::format("FBX camera {} uses an unsupported projection.", cameraIndex);
			throw Diagnostics::Error(message);
		}

		const float fovYRadians = 2.0f * std::atan(std::tan(source->mHorizontalFOV) / source->mAspect);
		CameraDesc camera{
			.Name = source->mName.C_Str(),
			.FovYDegrees = DirectX::XMConvertToDegrees(fovYRadians),
			.NearZ = source->mClipPlaneNear * sourceMetersPerUnit,
			.FarZ = source->mClipPlaneFar * sourceMetersPerUnit};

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
	const auto lightWorldTransform = localPose * XMLoadFloat4x4(&nodeWorldTransform);
	return lightWorldTransform;
}

// The peak colour channel carries the light's strength in the unit of its kind.
static SceneLightPayload BuildLightPayload(const aiLight& source, DirectX::FXMMATRIX worldTransform, float peak, float metersPerUnit)
{
	using namespace DirectX;

	XMFLOAT3 worldDirection;
	XMFLOAT3 worldTangent;
	const auto forwardVector = XMLoadFloat3(&WorldCoordinates::kForward);
	const auto worldForward = XMVector3TransformNormal(forwardVector, worldTransform);
	const auto rightVector = XMLoadFloat3(&WorldCoordinates::kRight);
	const auto worldRight = XMVector3TransformNormal(rightVector, worldTransform);

	const auto unitWorldForward = XMVector3Normalize(worldForward);
	XMStoreFloat3(&worldDirection, unitWorldForward);
	const auto unitWorldRight = XMVector3Normalize(worldRight);
	XMStoreFloat3(&worldTangent, unitWorldRight);

	switch (source.mType)
	{
		case aiLightSource_DIRECTIONAL:
		{
			auto lightPayload = DirectionalLightDesc{.WorldDirection = worldDirection, .Illuminance = peak};
			return lightPayload;
		}

		case aiLightSource_POINT:
		{
			auto lightPayload = PointLightDesc{.Intensity = peak};
			return lightPayload;
		}

		case aiLightSource_SPOT:
			// FBX stores full cone angles; the scene stores the angle from the axis.
			{
				auto lightPayload = SpotLightDesc{
					.WorldDirection = worldDirection,
					.Intensity = peak,
					.InnerAngleRadians = source.mAngleInnerCone * 0.5f,
					.OuterAngleRadians = source.mAngleOuterCone * 0.5f};
				return lightPayload;
			}

		case aiLightSource_AREA:
		{
			auto lightPayload = RectLightDesc{
				.WorldDirection = worldDirection,
				.Intensity = peak,
				.Width = source.mSize.x * metersPerUnit,
				.WorldTangent = worldTangent,
				.Height = source.mSize.y * metersPerUnit};
			return lightPayload;
		}

		default:
		{
			const char* sourceName = source.mName.C_Str();
			const std::string message = std::format("FBX light '{}' has an unsupported kind.", sourceName);
			throw Diagnostics::Error(message);
		}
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

		auto& light = importedScene.Lights.emplace_back();
		light.Common.Name = source->mName.C_Str();
		light.Common.Color = peak > 0.0f ? DirectX::XMFLOAT3{sourceColor.r / peak, sourceColor.g / peak, sourceColor.b / peak} : DirectX::XMFLOAT3{};
		DirectX::XMStoreFloat4x4(&light.Common.WorldTransform, worldTransform);
		light.Payload = BuildLightPayload(*source, worldTransform, peak, sourceMetersPerUnit);
	}
}

void ImportAssimpSceneAttachments(const aiScene& source, std::span<const AssimpSceneNode> nodes, float sourceMetersPerUnit, ImportedScene& scene)
{
	ImportCameras(source, nodes, sourceMetersPerUnit, scene);
	ImportLights(source, nodes, sourceMetersPerUnit, scene);
}
