// One source scene after import, in engine units and coordinates, before it is cooked.

#pragma once

#include "Assets/Public/Scene/Materials/MaterialDesc.h"
#include "Assets/Public/Scene/SceneDesc.h"
#include "Core/Public/Math/MathUtils.h"

#include <DirectXMath.h>

#include <cstdint>
#include <filesystem>
#include <limits>
#include <optional>
#include <string>
#include <vector>

inline constexpr std::size_t kMaxAnimationChannelSamples = 1'000'000;

// The source indices identify the primitive in its file, so every instance of it shares one mesh.
struct ImportedMeshPrimitive
{
	MeshData geometry;
	std::vector<VertexSkinInfluence> skinInfluences;
	std::uint32_t sourceMeshIndex = 0;
	std::uint32_t sourcePrimitiveIndex = 0;
};

struct ImportedTextureSource
{
	TextureGroup textureGroup = TextureGroup::Default;
	std::filesystem::path sourcePath;
	TextureChannelMask channelMask = TextureChannelMask::Rgba;
	TextureCoordinateMapping mapping;
};

struct ImportedMaterial
{
	std::string name;
	MaterialProperties properties;
	std::vector<ImportedTextureSource> textureSources;
	// The source format has no alpha mode, so the alpha of the base colour map decides whether it cuts the surface out.
	bool bOpacityInBaseColor = false;
};

// Share of the light a dielectric with this index of refraction reflects head-on in air (glTF 2.0, KHR_materials_ior).
float ReflectanceFromIor(float ior) noexcept;

struct ImportedBindTransform
{
	DirectX::XMFLOAT3 translation;
	DirectX::XMFLOAT4 rotation;
	DirectX::XMFLOAT3 scale;
};

struct ImportedJoint
{
	std::string name;
	std::uint32_t sourceNodeIndex = (std::numeric_limits<std::uint32_t>::max)();
	std::uint32_t parentJointIndex = (std::numeric_limits<std::uint32_t>::max)();
	DirectX::XMFLOAT4X4 inverseBindMatrix = MathUtils::IdentityFloat4x4();
	ImportedBindTransform bindLocal;
	std::optional<ImportedBindTransform> parentSpace;
};

struct ImportedSkeleton
{
	std::uint32_t sourceSkinIndex = 0;
	DirectX::XMFLOAT4X4 skinReferenceToWorld = MathUtils::IdentityFloat4x4();
	std::vector<ImportedJoint> joints;
};

enum class ImportedAnimationTargetPath : std::uint8_t
{
	Translation,
	Rotation,
	Scale,
};

struct ImportedAnimationKeyframe
{
	float timeSeconds = 0.0f;
	DirectX::XMFLOAT4 value = {};
};

struct ImportedAnimationChannel
{
	std::uint32_t targetJointIndex = 0;
	ImportedAnimationTargetPath targetPath = ImportedAnimationTargetPath::Translation;
	std::vector<ImportedAnimationKeyframe> keyframes;
};

struct ImportedAnimationClip
{
	std::string name;
	std::uint32_t sourceAnimationIndex = 0;
	std::uint32_t targetSkeletonIndex = kInvalidSceneSkeletonIndex;
	float durationSeconds = 0.0f;
	std::vector<ImportedAnimationChannel> channels;
};

// Mesh primitives, materials and skeletons are in the order the instances index them.
struct ImportedScene
{
	std::vector<ImportedMeshPrimitive> meshPrimitives;
	std::vector<SceneInstanceDesc> meshInstances;
	std::vector<CameraDesc> cameras;
	std::vector<SceneLightDesc> lights;
	std::optional<ImportedAnimationClip> animation;
	std::vector<ImportedMaterial> materials;
	std::vector<ImportedSkeleton> skeletons;
	// Every file whose content the cooked scene depends on.
	std::vector<std::filesystem::path> sourceFiles;

	// Poses the camera from its world transform; roll and scale are not part of a camera description.
	void AppendCamera(CameraDesc camera, DirectX::FXMMATRIX worldTransform);
	std::uint32_t AppendMeshPrimitive(ImportedMeshPrimitive primitive);
	std::optional<std::uint32_t> FindMeshPrimitive(std::uint32_t sourceMeshIndex, std::uint32_t sourcePrimitiveIndex) const noexcept;
};
