#include "PCH.h"

#include "Gltf/Animation/GltfSkinImporter.h"

#include "Gltf/GltfAccessorReader.h"
#include "Gltf/GltfCoordinateConverter.h"
#include "Core/Public/Diagnostics/Error.h"

#include <cgltf.h>

#include <algorithm>
#include <cstdint>
#include <cmath>
#include <format>
#include <limits>
#include <unordered_set>
#include <utility>

namespace GltfSkinImporter
{
	static std::uint32_t FindJointParentIndex(const cgltf_skin* skin, const cgltf_node* jointNode) noexcept
	{
		if (skin == nullptr || jointNode == nullptr)
		{
			return (std::numeric_limits<std::uint32_t>::max)();
		}

		for (const cgltf_node* ancestor = jointNode->parent; ancestor != nullptr; ancestor = ancestor->parent)
		{
			for (cgltf_size jointIndex = 0; jointIndex < skin->joints_count; ++jointIndex)
			{
				if (skin->joints[jointIndex] == ancestor)
				{
					return static_cast<std::uint32_t>(jointIndex);
				}
			}
		}

		return (std::numeric_limits<std::uint32_t>::max)();
	}

	static DirectX::XMMATRIX InvertSkinTransform(DirectX::FXMMATRIX matrix, std::string_view label)
	{
		DirectX::XMVECTOR determinant;
		const DirectX::XMMATRIX inverse = DirectX::XMMatrixInverse(&determinant, matrix);
		const float determinantValue = DirectX::XMVectorGetX(determinant);
		if (!std::isfinite(determinantValue) || std::abs(determinantValue) <= 1.0e-8f)
		{
			throw Diagnostics::Error(std::format("glTF skin has a non-invertible {} transform.", label));
		}
		return inverse;
	}

	ImportedSkinInfluence ReadSkinInfluence(const cgltf_accessor* joints0, const cgltf_accessor* weights0, const cgltf_accessor* joints1, const cgltf_accessor* weights1, std::size_t vertexIndex)
	{
		constexpr const char* invalidAccessors = "glTF skin influence accessors are incomplete or have inconsistent counts.";
		const bool bPrimaryPresent = joints0 != nullptr && weights0 != nullptr;
		if (!bPrimaryPresent)
		{
			throw Diagnostics::Error(invalidAccessors);
		}
		const bool bPrimaryRange = vertexIndex < joints0->count && vertexIndex < weights0->count;
		const bool bSecondaryPaired = (joints1 == nullptr) == (weights1 == nullptr);
		const bool bBaseReady = bPrimaryRange && bSecondaryPaired;
		if (!bBaseReady)
		{
			throw Diagnostics::Error(invalidAccessors);
		}
		const cgltf_size secondaryCount = joints1 != nullptr ? std::min(joints1->count, weights1->count) : 0;
		const bool bSecondaryRange = joints1 == nullptr || vertexIndex < secondaryCount;
		if (!bSecondaryRange)
		{
			throw Diagnostics::Error(invalidAccessors);
		}

		cgltf_uint jointValues[8] = {};
		cgltf_float weightValues[8] = {};
		const bool bPrimaryJointsRead = cgltf_accessor_read_uint(joints0, vertexIndex, jointValues, 4);
		const bool bPrimaryWeightsRead = bPrimaryJointsRead && cgltf_accessor_read_float(weights0, vertexIndex, weightValues, 4);
		const bool bReadSecondary = bPrimaryWeightsRead && joints1 != nullptr;
		const bool bSecondaryJointsRead = bReadSecondary && cgltf_accessor_read_uint(joints1, vertexIndex, jointValues + 4, 4);
		const bool bSecondaryWeightsRead = bSecondaryJointsRead && cgltf_accessor_read_float(weights1, vertexIndex, weightValues + 4, 4);
		const bool bSecondaryReady = !bReadSecondary || bSecondaryWeightsRead;
		const bool bWeightsReady = bPrimaryWeightsRead && bSecondaryReady;

		if (!bWeightsReady)
		{
			throw Diagnostics::Error(std::format("Cannot decode glTF skin influence at vertex {}.", vertexIndex));
		}

		ImportedSkinInfluence influence;
		float weightSum = 0.0f;
		constexpr cgltf_uint maxJointIndex = (std::numeric_limits<std::uint16_t>::max)();
		for (std::size_t influenceIndex = 0; influenceIndex < 8; ++influenceIndex)
		{
			const bool bJointOutOfRange = jointValues[influenceIndex] > maxJointIndex;
			const bool bWeightInvalid = !std::isfinite(weightValues[influenceIndex]) || weightValues[influenceIndex] < 0.0f;
			const bool bInfluenceInvalid = bJointOutOfRange || bWeightInvalid;
			if (bInfluenceInvalid)
			{
				throw Diagnostics::Error(std::format("glTF skin influence {} at vertex {} is invalid.", influenceIndex, vertexIndex));
			}
			influence.jointIndices[influenceIndex] = static_cast<std::uint16_t>(jointValues[influenceIndex]);
			influence.jointWeights[influenceIndex] = weightValues[influenceIndex];
			weightSum += weightValues[influenceIndex];
		}

		if (!std::isfinite(weightSum) || weightSum <= 0.0f)
		{
			throw Diagnostics::Error(std::format("glTF skin weights at vertex {} have an invalid total weight.", vertexIndex));
		}

		for (float& weight : influence.jointWeights)
		{
			weight /= weightSum;
		}
		return influence;
	}

	DirectX::XMMATRIX ComputeSkinReferenceToWorldTransform(const cgltf_skin* skin)
	{
		if (skin == nullptr || skin->joints_count == 0u || skin->joints == nullptr || skin->joints[0] == nullptr)
		{
			throw Diagnostics::Error("glTF skin has no joint from which to define SkinReferenceSpace.");
		}

		DirectX::XMMATRIX inverseBind = DirectX::XMMatrixIdentity();
		if (skin->inverse_bind_matrices != nullptr)
		{
			inverseBind = GltfAccessorReader::ReadFloat4x4(skin->inverse_bind_matrices, 0u);
		}
		inverseBind = GltfCoordinateConverter::ConvertMatrix(inverseBind);
		const DirectX::XMMATRIX firstJointWorld = GltfCoordinateConverter::ComputeNodeWorldTransform(skin->joints[0]);
		const DirectX::XMMATRIX skinReferenceToWorld = inverseBind * firstJointWorld;

		DirectX::XMVECTOR determinant;
		DirectX::XMMatrixInverse(&determinant, skinReferenceToWorld);
		const float determinantValue = DirectX::XMVectorGetX(determinant);
		if (!std::isfinite(determinantValue) || std::abs(determinantValue) <= 1.0e-8f)
		{
			throw Diagnostics::Error("glTF skin has a non-invertible SkinReferenceSpace-to-WorldSpace transform.");
		}

		return skinReferenceToWorld;
	}

	ImportedSkeletonIndex ImportSkeleton(const cgltf_data* data, const cgltf_skin* skin, ImportedScene& importedScene)
	{
		constexpr const char* invalidSkin = "glTF skin has incomplete joints or incompatible inverse-bind matrices.";
		constexpr cgltf_size maxJointCount = static_cast<cgltf_size>((std::numeric_limits<std::uint16_t>::max)()) + 1u;
		const bool bSourcesPresent = data != nullptr && skin != nullptr;
		const bool bJointsPresent = bSourcesPresent && skin->joints != nullptr;
		const bool bHasJoints = bJointsPresent && skin->joints_count != 0;
		const bool bJointCountValid = bHasJoints && skin->joints_count <= maxJointCount;
		if (!bJointCountValid)
		{
			throw Diagnostics::Error(invalidSkin);
		}
		const bool bNoInverseBind = skin->inverse_bind_matrices == nullptr;
		const bool bBindCountValid = bNoInverseBind || skin->inverse_bind_matrices->count == skin->joints_count;
		const bool bBindShapeValid = bNoInverseBind || (skin->inverse_bind_matrices->type == cgltf_type_mat4 && skin->inverse_bind_matrices->component_type == cgltf_component_type_r_32f);
		const bool bInverseBindValid = bBindCountValid && bBindShapeValid;
		if (!bInverseBindValid)
		{
			throw Diagnostics::Error(invalidSkin);
		}

		const cgltf_size sourceSkinIndexValue = cgltf_skin_index(data, skin);
		if (sourceSkinIndexValue >= data->skins_count || sourceSkinIndexValue > (std::numeric_limits<std::uint32_t>::max)())
		{
			throw Diagnostics::Error("glTF skin index is outside the parsed scene.");
		}

		const std::uint32_t sourceSkinIndex = static_cast<std::uint32_t>(sourceSkinIndexValue);
		const ImportedSkeletonIndex existingSkeleton = importedScene.FindSkeletonForSourceSkin(sourceSkinIndex);
		if (existingSkeleton != kInvalidImportedSkeletonIndex)
		{
			return existingSkeleton;
		}

		ImportedSkeleton skeleton;
		skeleton.sourceSkinIndex = sourceSkinIndex;
		skeleton.joints.reserve(skin->joints_count);
		const DirectX::XMMATRIX skinReferenceToWorld = ComputeSkinReferenceToWorldTransform(skin);
		const DirectX::XMMATRIX worldToSkinReference = InvertSkinTransform(skinReferenceToWorld, "skin-reference-to-world");

		std::unordered_set<const cgltf_node*> uniqueJointNodes;
		uniqueJointNodes.reserve(skin->joints_count);
		for (cgltf_size jointIndex = 0; jointIndex < skin->joints_count; ++jointIndex)
		{
			const cgltf_node* jointNode = skin->joints[jointIndex];
			const cgltf_size sourceNodeIndex = jointNode != nullptr ? cgltf_node_index(data, jointNode) : data->nodes_count;
			if (jointNode == nullptr || sourceNodeIndex >= data->nodes_count || !uniqueJointNodes.emplace(jointNode).second)
			{
				throw Diagnostics::Error(std::format("glTF skin {} has an invalid or duplicate joint {}.", sourceSkinIndex, jointIndex));
			}

			ImportedJoint joint;
			joint.name = jointNode->name != nullptr ? jointNode->name : "";
			joint.sourceNodeIndex = static_cast<std::uint32_t>(sourceNodeIndex);
			joint.parentJointIndex = FindJointParentIndex(skin, jointNode);

			DirectX::XMMATRIX inverseBindMatrix = DirectX::XMMatrixIdentity();
			if (skin->inverse_bind_matrices != nullptr)
			{
				inverseBindMatrix = GltfAccessorReader::ReadFloat4x4(skin->inverse_bind_matrices, jointIndex);
			}
			inverseBindMatrix = GltfCoordinateConverter::ConvertMatrix(inverseBindMatrix);
			DirectX::XMStoreFloat4x4(&joint.inverseBindMatrix, inverseBindMatrix);
			const auto& bind = joint.inverseBindMatrix;
			if (bind._14 != 0.0f || bind._24 != 0.0f || bind._34 != 0.0f || bind._44 != 1.0f)
			{
				throw Diagnostics::Error(std::format("glTF skin {} joint {} has a non-affine inverse-bind matrix.", sourceSkinIndex, jointIndex));
			}
			(void) InvertSkinTransform(inverseBindMatrix, "joint inverse-bind");

			const DirectX::XMMATRIX bindLocalTransform = GltfCoordinateConverter::ComputeNodeLocalTransform(jointNode);
			const DirectX::XMMATRIX bindModelTransform = GltfCoordinateConverter::ComputeNodeWorldTransform(jointNode) * worldToSkinReference;
			DirectX::XMMATRIX collapsedBindLocal = bindModelTransform;
			if (joint.parentJointIndex < skin->joints_count)
			{
				const DirectX::XMMATRIX parentBindModel = GltfCoordinateConverter::ComputeNodeWorldTransform(skin->joints[joint.parentJointIndex]) * worldToSkinReference;
				collapsedBindLocal *= InvertSkinTransform(parentBindModel, "parent bind-model");
			}

			const DirectX::XMMATRIX parentSpaceTransform = InvertSkinTransform(bindLocalTransform, "joint-local bind") * collapsedBindLocal;
			(void) DecomposeImportedBindTransform(bindLocalTransform);
			(void) DecomposeImportedBindTransform(parentSpaceTransform);
			DirectX::XMStoreFloat4x4(&joint.bindLocalTransform, bindLocalTransform);
			DirectX::XMStoreFloat4x4(&joint.parentSpaceTransform, parentSpaceTransform);
			DirectX::XMStoreFloat4x4(&joint.bindModelTransform, bindModelTransform);
			skeleton.joints.push_back(std::move(joint));
		}

		const ImportedSkeletonIndex skeletonIndex = static_cast<ImportedSkeletonIndex>(importedScene.skeletons.size());
		importedScene.skeletons.push_back(std::move(skeleton));
		return skeletonIndex;
	}
}
