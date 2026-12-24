#include "Fbx/FbxSceneAttachments.h"

#include "Assimp/AssimpGeometryImporter.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Math/WorldCoordinateSystem.h"
#include "Types/ImportedSceneName.h"

#include <algorithm>
#include <cmath>
#include <format>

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

static void ImportCameras(const aiScene& scene, std::span<const AssimpSceneNode> nodes, float sourceMetersPerUnit, ImportedScene& importedScene)
{
	for (const aiCamera* source : std::span(scene.mCameras, scene.mNumCameras))
	{
		const auto cameraIndex = importedScene.cameras.size();
		if (source->mOrthographicWidth != 0.0f)
		{
			throw Diagnostics::Error(std::format("FBX camera {} uses an unsupported projection.", cameraIndex));
		}

		auto& camera = importedScene.cameras.emplace_back();
		camera.projectionKind = Assets::CookedSceneCameraProjectionKind::Perspective;
		camera.sourceNodeIndex = AssimpGeometryImporter::RequireSourceNodeIndex(nodes, source->mName);
		camera.fovYRadians = 2.0f * std::atan(std::tan(source->mHorizontalFOV) / source->mAspect);
		camera.nearZ = source->mClipPlaneNear * sourceMetersPerUnit;
		camera.farZ = source->mClipPlaneFar * sourceMetersPerUnit;

		// Undo Assimp's 2 * Position - LookAt rewrite before converting the attachment.
		const aiVector3D authoredDirection = source->mPosition * 2.0f - source->mLookAt;
		const auto position = DirectX::XMVectorScale(ReflectAttachmentVector(source->mPosition), sourceMetersPerUnit);
		const auto localPose = BuildAttachedOrientation(position, authoredDirection, source->mUp);
		DirectX::XMStoreFloat4x4(&camera.worldTransform, localPose * DirectX::XMLoadFloat4x4(&nodes[camera.sourceNodeIndex].WorldTransform));
		WriteImportedSceneName(camera.name, source->mName.C_Str(), "FBX camera", cameraIndex);
	}
}

static void ApplyKindAndPhotometry(const aiLight& source, float metersPerUnit, Assets::CookedSceneLightRecord& light)
{
	const float peak = std::max({source.mColorDiffuse.r, source.mColorDiffuse.g, source.mColorDiffuse.b});
	light.color = {};
	if (peak > 0.0f)
	{
		light.color = {source.mColorDiffuse.r / peak, source.mColorDiffuse.g / peak, source.mColorDiffuse.b / peak};
	}
	light.illuminance = 0.0f;
	light.luminousIntensity = 0.0f;
	light.luminance = 0.0f;
	light.distanceAttenuationCoefficients = {};
	switch (source.mType)
	{
		case aiLightSource_DIRECTIONAL:
			light.kind = SceneLightKind::Directional;
			light.illuminance = peak;
			break;
		case aiLightSource_POINT:
		case aiLightSource_SPOT:
			light.kind = source.mType == aiLightSource_POINT ? SceneLightKind::Point : SceneLightKind::Spot;
			light.luminousIntensity = peak;
			light.distanceAttenuationCoefficients = {source.mAttenuationConstant, source.mAttenuationLinear / metersPerUnit, source.mAttenuationQuadratic / (metersPerUnit * metersPerUnit)};
			break;
		case aiLightSource_AREA:
			light.kind = SceneLightKind::Rect;
			light.luminance = peak;
			break;
		default:
			throw Diagnostics::Error(std::format("FBX light '{}' has an unsupported kind.", source.mName.C_Str()));
	}
}

static void ApplyWorldPose(const aiLight& source, const DirectX::XMFLOAT4X4& nodeWorldTransform, float metersPerUnit, Assets::CookedSceneLightRecord& light)
{
	using namespace DirectX;
	const auto position = XMVectorScale(ReflectAttachmentVector(source.mPosition), metersPerUnit);
	const auto localPose = light.kind == SceneLightKind::Point ? XMMatrixTranslationFromVector(position) : BuildAttachedOrientation(position, source.mDirection, source.mUp);
	const auto world = localPose * XMLoadFloat4x4(&nodeWorldTransform);
	const auto direction = XMVector3TransformNormal(XMLoadFloat3(&WorldCoordinates::kForward), world);
	const auto tangent = XMVector3TransformNormal(XMLoadFloat3(&WorldCoordinates::kRight), world);
	XMStoreFloat4x4(&light.worldTransform, world);
	XMStoreFloat3(&light.direction, XMVector3Normalize(direction));
	XMStoreFloat3(&light.tangent, XMVector3Normalize(tangent));
}

static void ImportLights(const aiScene& scene, std::span<const AssimpSceneNode> nodes, float sourceMetersPerUnit, ImportedScene& importedScene)
{
	for (const aiLight* source : std::span(scene.mLights, scene.mNumLights))
	{
		const auto lightIndex = importedScene.lights.size();
		auto& light = importedScene.lights.emplace_back();
		light.sourceNodeIndex = AssimpGeometryImporter::RequireSourceNodeIndex(nodes, source->mName);
		light.innerAngleRadians = source->mAngleInnerCone;
		light.outerAngleRadians = source->mAngleOuterCone;
		light.width = source->mSize.x * sourceMetersPerUnit;
		light.height = source->mSize.y * sourceMetersPerUnit;
		light.flags = Assets::kCookedSceneLightVisible;
		ApplyKindAndPhotometry(*source, sourceMetersPerUnit, light);
		ApplyWorldPose(*source, nodes[light.sourceNodeIndex].WorldTransform, sourceMetersPerUnit, light);
		WriteImportedSceneName(light.name, source->mName.C_Str(), "FBX light", lightIndex);
	}
}

void ImportFbxSceneAttachments(const aiScene& source, std::span<const AssimpSceneNode> nodes, float sourceMetersPerUnit, ImportedScene& scene)
{
	ImportCameras(source, nodes, sourceMetersPerUnit, scene);
	ImportLights(source, nodes, sourceMetersPerUnit, scene);
}
