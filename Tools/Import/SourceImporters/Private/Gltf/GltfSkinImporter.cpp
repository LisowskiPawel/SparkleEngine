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
		const auto matrixDeterminant = DirectX::XMMatrixDeterminant(matrix);
		const float determinant = DirectX::XMVectorGetX(matrixDeterminant);
		if (!std::isfinite(determinant) || std::abs(determinant) <= 1.0e-8f)
		{
			const std::string message = std::format("non-invertible {} transform", label);
			throw Diagnostics::Error(message);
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
			if (!bJointsRead || !cgltf_accessor_read_float(weights[set], vertexIndex, influence.JointWeights + set * 4, 4))
			{
				const std::string message = std::format("Cannot decode glTF skin influence at vertex {}.", vertexIndex);
				throw Diagnostics::Error(message);
			}
		}

		const bool bJointsInRange = std::ranges::all_of(jointValues, [](cgltf_uint joint) { return joint <= (std::numeric_limits<std::uint16_t>::max)(); });
		const bool bWeightsValid = std::ranges::all_of(influence.JointWeights, [](float weight) { return weight >= 0.0f; });
		const float weightSum = std::accumulate(std::begin(influence.JointWeights), std::end(influence.JointWeights), 0.0f);
		const bool bUnitSum = std::abs(weightSum - 1.0f) <= 1.0e-4f;
		const bool bInfluencesValid = bJointsInRange && bWeightsValid;
		if (!bInfluencesValid || !bUnitSum)
		{
			const std::string message = std::format("glTF skin influences at vertex {} have invalid joints or weights.", vertexIndex);
			throw Diagnostics::Error(message);
		}

		for (std::size_t index = 0; index < std::size(jointValues); ++index)
		{
			influence.JointIndices[index] = static_cast<std::uint16_t>(jointValues[index]);
		}
		return influence;
	}

	static DirectX::XMMATRIX ReadInverseBind(const cgltf_skin& skin, std::size_t index)
	{
		if (!skin.inverse_bind_matrices)
		{
			return DirectX::XMMatrixIdentity();
		}
		const auto inverseBind = GltfAccessorReader::ReadFloat4x4(*skin.inverse_bind_matrices, index);
		return GltfCoordinateConverter::ConvertMatrix(inverseBind);
	}

	static bool MatricesNear(DirectX::FXMMATRIX actual, DirectX::CXMMATRIX expected, float absoluteTolerance, float relativeTolerance) noexcept
	{
		const auto absolute = DirectX::XMVectorReplicate(absoluteTolerance);
		const auto relative = DirectX::XMVectorReplicate(relativeTolerance);
		for (std::size_t row = 0; row < 4; ++row)
		{
			const auto rowDifference = DirectX::XMVectorSubtract(actual.r[row], expected.r[row]);
			const auto difference = DirectX::XMVectorAbs(rowDifference);
			const auto rowMagnitude = DirectX::XMVectorAbs(expected.r[row]);
			const auto tolerance = DirectX::XMVectorMultiplyAdd(rowMagnitude, relative, absolute);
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
		const auto origin = DirectX::XMVectorZero();
		const auto reconstructed = DirectX::XMMatrixAffineTransformation(scale, origin, rotation, translation);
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
		DirectX::XMStoreFloat3(&local.Translation, translation);
		DirectX::XMStoreFloat4(&local.Rotation, rotation);
		DirectX::XMStoreFloat3(&local.Scale, scale);
		return local;
	}

	static ImportedJoint ImportJoint(const cgltf_data& data, const cgltf_skin& skin, std::uint32_t jointIndex, DirectX::FXMMATRIX worldToSkinReference)
	{
		const cgltf_node& node = *skin.joints[jointIndex];
		if (FindJointIndex(skin, &node) != jointIndex)
		{
			throw Diagnostics::Error("joint node is repeated");
		}
		const auto nodeIndex = cgltf_node_index(&data, &node);
		ImportedJoint joint{.Name = node.name ? node.name : "", .SourceNodeIndex = static_cast<std::uint32_t>(nodeIndex), .ParentJointIndex = FindParentJointIndex(skin, node)};

		const auto inverseBind = ReadInverseBind(skin, jointIndex);
		if (!DirectX::XMVector4Equal(DirectX::XMMatrixTranspose(inverseBind).r[3], DirectX::g_XMIdentityR3))
		{
			throw Diagnostics::Error("inverse-bind matrix is not affine");
		}
		RequireInvertible(inverseBind, "inverse-bind");
		DirectX::XMStoreFloat4x4(&joint.InverseBindMatrix, inverseBind);

		// Non-joint ancestors collapse into a parent-space transform between this joint and its parent joint.
		const auto bindLocal = GltfCoordinateConverter::ComputeNodeLocalTransform(node);
		auto collapsedBindLocal = GltfCoordinateConverter::ComputeNodeWorldTransform(node) * worldToSkinReference;
		if (joint.ParentJointIndex != Assets::kInvalidSkeletonJointIndex)
		{
			const auto parentBindModel = GltfCoordinateConverter::ComputeNodeWorldTransform(*skin.joints[joint.ParentJointIndex]) * worldToSkinReference;
			collapsedBindLocal = collapsedBindLocal * InvertSkinTransform(parentBindModel, "parent bind-model");
		}
		const auto parentSpace = InvertSkinTransform(bindLocal, "joint-local bind") * collapsedBindLocal;
		joint.BindLocal = DecomposeBindTransform(bindLocal);
		if (!DirectX::XMMatrixIsIdentity(parentSpace))
		{
			joint.ParentSpace = DecomposeBindTransform(parentSpace);
		}
		return joint;
	}

	std::uint32_t ImportSkeleton(const cgltf_data& data, const cgltf_skin& skin, ImportedScene& importedScene)
	{
		const auto skinIndex = cgltf_skin_index(&data, &skin);
		ImportedSkeleton skeleton{.SourceSkinIndex = static_cast<std::uint32_t>(skinIndex)};
		const auto existing = std::ranges::find(importedScene.Skeletons, skeleton.SourceSkinIndex, &ImportedSkeleton::SourceSkinIndex);
		if (existing != importedScene.Skeletons.end())
		{
			return static_cast<std::uint32_t>(existing - importedScene.Skeletons.begin());
		}

		const auto* inverseBinds = skin.inverse_bind_matrices;
		const bool bBindCountValid = !inverseBinds || inverseBinds->count == skin.joints_count;
		if (skin.joints_count == 0 || !bBindCountValid)
		{
			const std::string message = std::format("glTF skin {} has no joints or incompatible inverse-bind matrices.", skeleton.SourceSkinIndex);
			throw Diagnostics::Error(message);
		}

		try
		{
			// The first joint defines SkinReferenceSpace.
			const auto skinReferenceToWorld = ReadInverseBind(skin, 0) * GltfCoordinateConverter::ComputeNodeWorldTransform(*skin.joints[0]);
			const auto worldToSkinReference = InvertSkinTransform(skinReferenceToWorld, "skin-reference-to-world");
			DirectX::XMStoreFloat4x4(&skeleton.SkinReferenceToWorld, skinReferenceToWorld);
			skeleton.Joints.reserve(skin.joints_count);
			while (skeleton.Joints.size() < skin.joints_count)
			{
				auto importedJoint = ImportJoint(data, skin, static_cast<std::uint32_t>(skeleton.Joints.size()), worldToSkinReference);
				skeleton.Joints.push_back(std::move(importedJoint));
			}
		}
		catch (const Diagnostics::Error& error)
		{
			const auto jointCount = skeleton.Joints.size();
			const char* reason = error.what();
			const std::string message = std::format("glTF skin {} joint {}: {}.", skeleton.SourceSkinIndex, jointCount, reason);
			throw Diagnostics::Error(message);
		}

		importedScene.Skeletons.push_back(std::move(skeleton));
		return static_cast<std::uint32_t>(importedScene.Skeletons.size() - 1);
	}
}
