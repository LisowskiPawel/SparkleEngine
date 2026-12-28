// Imports glTF skins as skeletons and reads per-vertex skin influences.

#include "Gltf/GltfImporter.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Scene/Animation/SkeletonJoint.h"

#include <cgltf.h>

#include <algorithm>
#include <cmath>
#include <format>
#include <limits>
#include <numeric>
#include <span>
#include <utility>

namespace GltfSkinImporter
{
	static std::uint32_t FindJointIndex(const cgltf_skin& skin, const cgltf_node* node) noexcept
	{
		const auto joints = std::span(skin.joints, skin.joints_count);
		const auto found = std::ranges::find(joints, node);
		return found == joints.end() ? Assets::kInvalidSkeletonJointIndex : static_cast<std::uint32_t>(found - joints.begin());
	}

	static std::uint32_t FindParentJointIndex(const cgltf_skin& skin, const cgltf_node& jointNode) noexcept
	{
		for (const cgltf_node* ancestor = jointNode.parent; ancestor; ancestor = ancestor->parent)
		{
			const auto index = FindJointIndex(skin, ancestor);
			if (index != Assets::kInvalidSkeletonJointIndex)
			{
				return index;
			}
		}
		return Assets::kInvalidSkeletonJointIndex;
	}

	static void RequireInvertible(DirectX::FXMMATRIX matrix, std::string_view label)
	{
		const float determinant = DirectX::XMVectorGetX(DirectX::XMMatrixDeterminant(matrix));
		if (!std::isfinite(determinant) || std::abs(determinant) <= 1.0e-8f)
		{
			throw Diagnostics::Error(std::format("non-invertible {} transform", label));
		}
	}

	static DirectX::XMMATRIX InvertSkinTransform(DirectX::FXMMATRIX matrix, std::string_view label)
	{
		RequireInvertible(matrix, label);
		return DirectX::XMMatrixInverse(nullptr, matrix);
	}

	VertexSkinInfluence ReadSkinInfluence(const cgltf_accessor* const (&joints)[2], const cgltf_accessor* const (&weights)[2], std::size_t vertexIndex)
	{
		cgltf_uint jointValues[8]{};
		VertexSkinInfluence influence;
		for (std::size_t set = 0; set < 2 && joints[set]; ++set)
		{
			const bool bJointsRead = cgltf_accessor_read_uint(joints[set], vertexIndex, jointValues + set * 4, 4);
			if (!bJointsRead || !cgltf_accessor_read_float(weights[set], vertexIndex, influence.jointWeights + set * 4, 4))
			{
				throw Diagnostics::Error(std::format("Cannot decode glTF skin influence at vertex {}.", vertexIndex));
			}
		}

		const bool bJointsInRange = std::ranges::all_of(jointValues, [](cgltf_uint joint) { return joint <= (std::numeric_limits<std::uint16_t>::max)(); });
		const bool bWeightsValid = std::ranges::all_of(influence.jointWeights, [](float weight) { return weight >= 0.0f; });
		const float weightSum = std::accumulate(std::begin(influence.jointWeights), std::end(influence.jointWeights), 0.0f);
		const bool bNormalizable = std::isfinite(weightSum) && weightSum > 0.0f;
		const bool bInfluencesValid = bJointsInRange && bWeightsValid;
		if (!bInfluencesValid || !bNormalizable)
		{
			throw Diagnostics::Error(std::format("glTF skin influences at vertex {} have invalid joints or weights.", vertexIndex));
		}

		for (std::size_t index = 0; index < std::size(jointValues); ++index)
		{
			influence.jointIndices[index] = static_cast<std::uint16_t>(jointValues[index]);
			influence.jointWeights[index] /= weightSum;
		}
		return influence;
	}

	static DirectX::XMMATRIX ReadInverseBind(const cgltf_skin& skin, std::size_t index)
	{
		return skin.inverse_bind_matrices ? GltfCoordinateConverter::ConvertMatrix(GltfAccessorReader::ReadFloat4x4(*skin.inverse_bind_matrices, index)) : DirectX::XMMatrixIdentity();
	}

	static bool MatricesNear(DirectX::FXMMATRIX actual, DirectX::CXMMATRIX expected, float absoluteTolerance, float relativeTolerance) noexcept
	{
		const auto absolute = DirectX::XMVectorReplicate(absoluteTolerance);
		const auto relative = DirectX::XMVectorReplicate(relativeTolerance);
		for (std::size_t row = 0; row < 4; ++row)
		{
			const auto difference = DirectX::XMVectorAbs(DirectX::XMVectorSubtract(actual.r[row], expected.r[row]));
			const auto tolerance = DirectX::XMVectorMultiplyAdd(DirectX::XMVectorAbs(expected.r[row]), relative, absolute);
			// The comparison also rejects NaN.
			if (DirectX::XMVector4IsInfinite(difference) || !DirectX::XMVector4LessOrEqual(difference, tolerance))
			{
				return false;
			}
		}
		return true;
	}

	static ImportedBindTransform DecomposeBindTransform(DirectX::FXMMATRIX transform)
	{
		DirectX::XMVECTOR scale;
		DirectX::XMVECTOR rotation;
		DirectX::XMVECTOR translation;
		const bool bDecomposed = DirectX::XMMatrixDecompose(&scale, &rotation, &translation, transform);
		rotation = DirectX::XMQuaternionNormalize(rotation);
		const auto reconstructed = DirectX::XMMatrixAffineTransformation(scale, DirectX::XMVectorZero(), rotation, translation);
		if (!bDecomposed || !MatricesNear(reconstructed, transform, 1.0e-5f, 1.0e-5f))
		{
			throw Diagnostics::Error("bind transform has shear or non-TRS data; bake the source transforms before export");
		}

		const auto runtimeLimit = DirectX::XMVectorReplicate(65504.0f);
		if (!DirectX::XMVector3InBounds(translation, runtimeLimit) || !DirectX::XMVector3InBounds(scale, runtimeLimit))
		{
			throw Diagnostics::Error("bind transform exceeds the skeletal numeric range; rescale the source rig");
		}
		ImportedBindTransform local;
		DirectX::XMStoreFloat3(&local.translation, translation);
		DirectX::XMStoreFloat4(&local.rotation, rotation);
		DirectX::XMStoreFloat3(&local.scale, scale);
		return local;
	}

	static ImportedJoint ImportJoint(const cgltf_data& data, const cgltf_skin& skin, std::uint32_t jointIndex, DirectX::FXMMATRIX worldToSkinReference)
	{
		const cgltf_node& node = *skin.joints[jointIndex];
		if (FindJointIndex(skin, &node) != jointIndex)
		{
			throw Diagnostics::Error("joint node is repeated");
		}
		ImportedJoint joint{.name = node.name ? node.name : "", .sourceNodeIndex = static_cast<std::uint32_t>(cgltf_node_index(&data, &node)), .parentJointIndex = FindParentJointIndex(skin, node)};

		const auto inverseBind = ReadInverseBind(skin, jointIndex);
		if (!DirectX::XMVector4Equal(DirectX::XMMatrixTranspose(inverseBind).r[3], DirectX::g_XMIdentityR3))
		{
			throw Diagnostics::Error("inverse-bind matrix is not affine");
		}
		RequireInvertible(inverseBind, "inverse-bind");
		DirectX::XMStoreFloat4x4(&joint.inverseBindMatrix, inverseBind);

		// Non-joint ancestors collapse into a parent-space transform between this joint and its parent joint.
		const auto bindLocal = GltfCoordinateConverter::ComputeNodeLocalTransform(node);
		auto collapsedBindLocal = GltfCoordinateConverter::ComputeNodeWorldTransform(node) * worldToSkinReference;
		if (joint.parentJointIndex != Assets::kInvalidSkeletonJointIndex)
		{
			const auto parentBindModel = GltfCoordinateConverter::ComputeNodeWorldTransform(*skin.joints[joint.parentJointIndex]) * worldToSkinReference;
			collapsedBindLocal = collapsedBindLocal * InvertSkinTransform(parentBindModel, "parent bind-model");
		}
		const auto parentSpace = InvertSkinTransform(bindLocal, "joint-local bind") * collapsedBindLocal;
		joint.bindLocal = DecomposeBindTransform(bindLocal);
		if (!DirectX::XMMatrixIsIdentity(parentSpace))
		{
			joint.parentSpace = DecomposeBindTransform(parentSpace);
		}
		return joint;
	}

	std::uint32_t ImportSkeleton(const cgltf_data& data, const cgltf_skin& skin, ImportedScene& importedScene)
	{
		ImportedSkeleton skeleton{.sourceSkinIndex = static_cast<std::uint32_t>(cgltf_skin_index(&data, &skin))};
		const auto existing = std::ranges::find(importedScene.skeletons, skeleton.sourceSkinIndex, &ImportedSkeleton::sourceSkinIndex);
		if (existing != importedScene.skeletons.end())
		{
			return static_cast<std::uint32_t>(existing - importedScene.skeletons.begin());
		}

		const auto* inverseBinds = skin.inverse_bind_matrices;
		const bool bBindCountValid = !inverseBinds || inverseBinds->count == skin.joints_count;
		if (skin.joints_count == 0 || !bBindCountValid)
		{
			throw Diagnostics::Error(std::format("glTF skin {} has no joints or incompatible inverse-bind matrices.", skeleton.sourceSkinIndex));
		}

		try
		{
			// The first joint defines SkinReferenceSpace.
			const auto skinReferenceToWorld = ReadInverseBind(skin, 0) * GltfCoordinateConverter::ComputeNodeWorldTransform(*skin.joints[0]);
			const auto worldToSkinReference = InvertSkinTransform(skinReferenceToWorld, "skin-reference-to-world");
			DirectX::XMStoreFloat4x4(&skeleton.skinReferenceToWorld, skinReferenceToWorld);
			skeleton.joints.reserve(skin.joints_count);
			while (skeleton.joints.size() < skin.joints_count)
			{
				skeleton.joints.push_back(ImportJoint(data, skin, static_cast<std::uint32_t>(skeleton.joints.size()), worldToSkinReference));
			}
		}
		catch (const Diagnostics::Error& error)
		{
			throw Diagnostics::Error(std::format("glTF skin {} joint {}: {}.", skeleton.sourceSkinIndex, skeleton.joints.size(), error.what()));
		}

		importedScene.skeletons.push_back(std::move(skeleton));
		return static_cast<std::uint32_t>(importedScene.skeletons.size() - 1);
	}
}
