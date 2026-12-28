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
#include <variant>
#include <vector>

inline constexpr std::size_t kMaxAnimationChannelSamples = 1'000'000;

// The source indices identify the primitive in its file, so every instance of it shares one mesh.
struct ImportedMeshPrimitive
{
	MeshData Geometry;
	std::vector<VertexSkinInfluence> SkinInfluences;
	std::uint32_t SourceMeshIndex = 0;
	std::uint32_t SourcePrimitiveIndex = 0;
};

// A packed source still has one image and one UV mapping. Cooking selects its individual channels.
enum class PackedTexture
{
	MetallicRoughness,
	OcclusionRoughnessMetallic,
};

using ImportedTextureSlot = std::variant<TextureGroup, PackedTexture>;

struct ImportedTextureSource
{
	ImportedTextureSlot Slot;
	std::filesystem::path SourcePath;
	TextureCoordinateMapping Mapping;
};

struct ImportedMaterial
{
	std::string Name;
	MaterialProperties Properties;
	std::vector<ImportedTextureSource> TextureSources;

	const ImportedTextureSource* FindTexture(ImportedTextureSlot slot) const noexcept;
};

struct ImportedBindTransform
{
	DirectX::XMFLOAT3 Translation;
	DirectX::XMFLOAT4 Rotation;
	DirectX::XMFLOAT3 Scale;
};

struct ImportedJoint
{
	std::string Name;
	std::uint32_t SourceNodeIndex = (std::numeric_limits<std::uint32_t>::max)();
	std::uint32_t ParentJointIndex = (std::numeric_limits<std::uint32_t>::max)();

	DirectX::XMFLOAT4X4 InverseBindMatrix = MathUtils::IdentityFloat4x4();
	ImportedBindTransform BindLocal;
	std::optional<ImportedBindTransform> ParentSpace;
};

struct ImportedSkeleton
{
	std::uint32_t SourceSkinIndex = 0;
	DirectX::XMFLOAT4X4 SkinReferenceToWorld = MathUtils::IdentityFloat4x4();
	std::vector<ImportedJoint> Joints;
};

enum class ImportedAnimationTargetPath : std::uint8_t
{
	Translation,
	Rotation,
	Scale,
};

struct ImportedAnimationKeyframe
{
	float TimeSeconds = 0.0f;
	DirectX::XMFLOAT4 Value = {};
};

struct ImportedAnimationChannel
{
	std::uint32_t TargetJointIndex = 0;
	ImportedAnimationTargetPath TargetPath = ImportedAnimationTargetPath::Translation;
	std::vector<ImportedAnimationKeyframe> Keyframes;
};

struct ImportedAnimationClip
{
	std::string Name;
	std::uint32_t SourceAnimationIndex = 0;
	std::uint32_t TargetSkeletonIndex = kInvalidSceneSkeletonIndex;
	float DurationSeconds = 0.0f;
	std::vector<ImportedAnimationChannel> Channels;
};

// Mesh primitives, materials and skeletons are in the order the instances index them.
struct ImportedScene
{
	std::vector<ImportedMeshPrimitive> MeshPrimitives;
	std::vector<SceneInstanceDesc> MeshInstances;
	std::vector<CameraDesc> Cameras;
	std::vector<SceneLightDesc> Lights;
	std::optional<ImportedAnimationClip> Animation;
	std::vector<ImportedMaterial> Materials;
	std::vector<ImportedSkeleton> Skeletons;

	// Every file whose content the cooked scene depends on.
	std::vector<std::filesystem::path> SourceFiles;

	// Poses the camera from its world transform; roll and scale are not part of a camera description.
	void AppendCamera(CameraDesc camera, DirectX::FXMMATRIX worldTransform);

	std::uint32_t AppendMeshPrimitive(ImportedMeshPrimitive primitive);
	std::optional<std::uint32_t> FindMeshPrimitive(std::uint32_t sourceMeshIndex, std::uint32_t sourcePrimitiveIndex) const noexcept;
};
