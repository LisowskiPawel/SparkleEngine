#include "Fbx/FbxLightImporter.h"

#include "Assimp/AssimpNodeTransformConverter.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Math/WorldCoordinateSystem.h"

#include <DirectXMath.h>

#include <algorithm>
#include <format>
#include <limits>

static ImportedLightKind ToImportedLightKind(aiLightSourceType type) noexcept
{
	switch (type)
	{
		case aiLightSource_DIRECTIONAL:
			return ImportedLightKind::Directional;
		case aiLightSource_POINT:
			return ImportedLightKind::Point;
		case aiLightSource_SPOT:
			return ImportedLightKind::Spot;
		case aiLightSource_AREA:
			return ImportedLightKind::Rect;
		case aiLightSource_AMBIENT:
		case aiLightSource_UNDEFINED:
		default:
			return ImportedLightKind::Unknown;
	}
}

static void ApplyPhotometry(const aiLight& source, float metersPerUnit, ImportedLight& light)
{
	const float peak = std::max({source.mColorDiffuse.r, source.mColorDiffuse.g, source.mColorDiffuse.b});
	if (peak > 0.0f)
	{
		light.color = {source.mColorDiffuse.r / peak, source.mColorDiffuse.g / peak, source.mColorDiffuse.b / peak};
	}
	else
	{
		light.color = {};
	}
	light.illuminance = 0.0f;
	light.luminousIntensity = 0.0f;
	light.luminance = 0.0f;
	light.distanceAttenuationCoefficients = {};
	switch (light.kind)
	{
		case ImportedLightKind::Directional:
			light.illuminance = peak;
			break;
		case ImportedLightKind::Point:
		case ImportedLightKind::Spot:
			light.luminousIntensity = peak;
			light.distanceAttenuationCoefficients = {source.mAttenuationConstant, source.mAttenuationLinear / metersPerUnit, source.mAttenuationQuadratic / (metersPerUnit * metersPerUnit)};
			break;
		case ImportedLightKind::Rect:
			light.luminance = peak;
			break;
		case ImportedLightKind::Unknown:
			break;
	}
}

static void ApplyWorldPose(const aiLight& source, const aiNode& node, float metersPerUnit, ImportedLight& light)
{
	using namespace DirectX;
	light.worldTransform = light.kind == ImportedLightKind::Point
		? AssimpNodeTransformConverter::BuildNodeAttachedTranslation(node, source.mPosition, metersPerUnit)
		: AssimpNodeTransformConverter::BuildNodeAttachedOrientation(node, source.mPosition, source.mDirection, source.mUp, metersPerUnit);
	const XMMATRIX world = XMLoadFloat4x4(&light.worldTransform);
	const auto direction = XMVector3TransformNormal(XMVectorSet(WorldCoordinates::kForwardX, WorldCoordinates::kForwardY, WorldCoordinates::kForwardZ, 0.0f), world);
	const auto tangent = XMVector3TransformNormal(XMVectorSet(WorldCoordinates::kRightX, WorldCoordinates::kRightY, WorldCoordinates::kRightZ, 0.0f), world);
	XMStoreFloat3(&light.direction, XMVector3Normalize(direction));
	XMStoreFloat3(&light.tangent, XMVector3Normalize(tangent));
}

void FbxLightImporter::ImportLights(const aiScene& scene, float sourceMetersPerUnit, ImportedScene& importedScene)
{
	importedScene.lights.reserve(scene.mNumLights);
	for (unsigned int lightIndex = 0; lightIndex < scene.mNumLights; ++lightIndex)
	{
		const aiLight* sourceLight = scene.mLights[lightIndex];
		const aiNode* node = sourceLight != nullptr ? scene.mRootNode->FindNode(sourceLight->mName) : nullptr;
		const ImportedLightKind kind = sourceLight != nullptr ? ToImportedLightKind(sourceLight->mType) : ImportedLightKind::Unknown;
		if (sourceLight == nullptr || sourceLight->mName.length == 0 || node == nullptr || kind == ImportedLightKind::Unknown)
		{
			throw Diagnostics::Error(std::format("FBX light {} has incomplete source data or an unsupported kind.", lightIndex));
		}

		ImportedLight light;
		light.name = sourceLight->mName.C_Str();
		light.kind = kind;
		light.sourceNodeIndex = AssimpNodeTransformConverter::FindNodeIndex(scene, *node);
		light.innerAngleRadians = sourceLight->mAngleInnerCone;
		light.outerAngleRadians = sourceLight->mAngleOuterCone;
		light.width = sourceLight->mSize.x * sourceMetersPerUnit;
		light.height = sourceLight->mSize.y * sourceMetersPerUnit;
		if (light.sourceNodeIndex == (std::numeric_limits<std::uint32_t>::max)())
		{
			throw Diagnostics::Error(std::format("FBX light '{}' has no source node index.", light.name));
		}
		ApplyPhotometry(*sourceLight, sourceMetersPerUnit, light);
		ApplyWorldPose(*sourceLight, *node, sourceMetersPerUnit, light);
		importedScene.lights.push_back(std::move(light));
	}
}
