#include "Gltf/Animation/GltfSkinImporter.h"

#include "Gltf/GltfAccessorReader.h"
#include "Gltf/GltfCoordinateConverter.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Scene/Animations/SkeletonTransformContract.h"
#include "Assets/Public/Cooked/CookedSkeletonAsset.h"

#include <cgltf.h>

#include <algorithm>
#include <cmath>
#include <format>
#include <limits>
#include <unordered_set>
#include <utility>

namespace GltfSkinImporter
{
	static std::uint32_t FindJointParentIndex(const cgltf_skin* skin, const cgltf_node* jointNode) noexcept
	{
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

	VertexSkinInfluence ReadSkinInfluence(const cgltf_accessor& joints0, const cgltf_accessor& weights0, const cgltf_accessor* joints1, const cgltf_accessor* weights1, std::size_t vertexIndex)
	{
		cgltf_uint jointValues[8]{};
		cgltf_float weightValues[8]{};
		const bool bPrimaryJointsRead = cgltf_accessor_read_uint(&joints0, vertexIndex, jointValues, 4);
		const bool bPrimaryWeightsRead = cgltf_accessor_read_float(&weights0, vertexIndex, weightValues, 4);
		const bool bPrimaryReady = bPrimaryJointsRead && bPrimaryWeightsRead;
		const bool bSecondaryJointsRead = joints1 == nullptr || cgltf_accessor_read_uint(joints1, vertexIndex, jointValues + 4, 4);
		const bool bSecondaryWeightsRead = weights1 == nullptr || cgltf_accessor_read_float(weights1, vertexIndex, weightValues + 4, 4);
		const bool bSecondaryReady = bSecondaryJointsRead && bSecondaryWeightsRead;
		if (!bPrimaryReady || !bSecondaryReady)
		{
			throw Diagnostics::Error(std::format("Cannot decode glTF skin influence at vertex {}.", vertexIndex));
		}

		VertexSkinInfluence influence;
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

	static DirectX::XMMATRIX ReadInverseBind(const cgltf_skin& skin, std::size_t index)
	{
		if (!skin.inverse_bind_matrices)
		{
			return DirectX::XMMatrixIdentity();
		}
		const auto source = GltfAccessorReader::ReadFloat4x4(skin.inverse_bind_matrices, index);
		return GltfCoordinateConverter::ConvertMatrix(source);
	}

	DirectX::XMMATRIX ComputeSkinReferenceToWorldTransform(const cgltf_skin* skin)
	{
		const bool bHasJoints = skin != nullptr && skin->joints_count != 0u;
		const bool bJointArrayPresent = bHasJoints && skin->joints != nullptr;
		const bool bFirstJointPresent = bJointArrayPresent && skin->joints[0] != nullptr;
		if (!bFirstJointPresent)
		{
			throw Diagnostics::Error("glTF skin has no joint from which to define SkinReferenceSpace.");
		}

		const auto inverseBind = ReadInverseBind(*skin, 0);
		const auto firstJointWorld = GltfCoordinateConverter::ComputeNodeWorldTransform(skin->joints[0]);
		const auto skinReferenceToWorld = inverseBind * firstJointWorld;
		(void) InvertSkinTransform(skinReferenceToWorld, "skin-reference-to-world");

		return skinReferenceToWorld;
	}

	static ImportedBindTransform DecomposeBindTransform(DirectX::FXMMATRIX transform)
	{
		DirectX::XMVECTOR scale;
		DirectX::XMVECTOR rotation;
		DirectX::XMVECTOR translation;
		const bool bDecomposed = DirectX::XMMatrixDecompose(&scale, &rotation, &translation, transform);
		const bool bValidRotation = bDecomposed && DirectX::XMVectorGetX(DirectX::XMVector4LengthSq(rotation)) > 1.0e-8f;
		if (!bValidRotation)
		{
			throw Diagnostics::Error("Skeletal import cannot decompose a bind transform; bake the source rig.");
		}
		ImportedBindTransform local;
		const auto normalizedRotation = DirectX::XMQuaternionNormalize(rotation);
		DirectX::XMStoreFloat3(&local.translation, translation);
		DirectX::XMStoreFloat4(&local.rotation, normalizedRotation);
		DirectX::XMStoreFloat3(&local.scale, scale);
		const auto reconstructed = DirectX::XMMatrixAffineTransformation(scale, DirectX::XMVectorZero(), normalizedRotation, translation);
		DirectX::XMFLOAT4X4 matrix;
		DirectX::XMStoreFloat4x4(&matrix, transform);
		DirectX::XMFLOAT4X4 reconstructedValues;
		DirectX::XMStoreFloat4x4(&reconstructedValues, reconstructed);
		for (std::uint32_t row = 0; row < 4; ++row)
		{
			for (std::uint32_t column = 0; column < 4; ++column)
			{
				const float expected = matrix.m[row][column];
				const float error = std::abs(reconstructedValues.m[row][column] - expected);
				if (!std::isfinite(error) || error > 1.0e-5f + 1.0e-5f * std::abs(expected))
				{
					throw Diagnostics::Error("Skeletal import would lose shear or non-TRS bind data; bake the source transforms before export.");
				}
			}
		}
		const float components[] = {local.translation.x, local.translation.y, local.translation.z, local.scale.x, local.scale.y, local.scale.z};
		for (float component : components)
		{
			if (!std::isfinite(component) || std::abs(component) > 65504.0f)
			{
				throw Diagnostics::Error("Skeletal import bind transform exceeds the skeletal numeric range; rescale the source rig.");
			}
		}
		return local;
	}

	ImportedSkeletonIndex ImportSkeleton(const cgltf_data* data, const cgltf_skin* skin, ImportedScene& importedScene)
	{
		constexpr const char* invalidSkin = "glTF skin has incomplete joints or incompatible inverse-bind matrices.";
		constexpr cgltf_size maxJointCount = Assets::kMaxAnimationEvaluationJoints;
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
			const bool bValidNode = jointNode != nullptr && sourceNodeIndex < data->nodes_count;
			const bool bRepresentableNode = bValidNode && sourceNodeIndex < (std::numeric_limits<std::uint32_t>::max)();
			const bool bUniqueNode = bRepresentableNode && uniqueJointNodes.emplace(jointNode).second;
			if (!bUniqueNode)
			{
				throw Diagnostics::Error(std::format("glTF skin {} has an invalid or duplicate joint {}.", sourceSkinIndex, jointIndex));
			}

			ImportedJoint joint;
			joint.name = jointNode->name != nullptr ? jointNode->name : "";
			if (joint.name.size() >= 64)
			{
				throw Diagnostics::Error(std::format("glTF skin {} joint {} has a name exceeding the cooked limit.", sourceSkinIndex, jointIndex));
			}
			joint.sourceNodeIndex = static_cast<std::uint32_t>(sourceNodeIndex);
			joint.parentJointIndex = FindJointParentIndex(skin, jointNode);

			const auto inverseBindMatrix = ReadInverseBind(*skin, jointIndex);
			DirectX::XMStoreFloat4x4(&joint.inverseBindMatrix, inverseBindMatrix);
			const auto& bind = joint.inverseBindMatrix;
			const bool bXyPerspective = bind._14 != 0.0f || bind._24 != 0.0f;
			const bool bPerspective = bXyPerspective || bind._34 != 0.0f;
			if (bPerspective || bind._44 != 1.0f)
			{
				throw Diagnostics::Error(std::format("glTF skin {} joint {} has a non-affine inverse-bind matrix.", sourceSkinIndex, jointIndex));
			}
			(void) InvertSkinTransform(inverseBindMatrix, "joint inverse-bind");

			const DirectX::XMMATRIX bindLocalTransform = GltfCoordinateConverter::ComputeNodeLocalTransform(jointNode);
			const DirectX::XMMATRIX bindModelTransform = GltfCoordinateConverter::ComputeNodeWorldTransform(jointNode) * worldToSkinReference;
			const bool bHasParent = joint.parentJointIndex < skin->joints_count;
			auto parentBindModel = DirectX::XMMatrixIdentity();
			if (bHasParent)
			{
				parentBindModel = GltfCoordinateConverter::ComputeNodeWorldTransform(skin->joints[joint.parentJointIndex]) * worldToSkinReference;
			}
			const auto collapsedBindLocal = bHasParent ? bindModelTransform * InvertSkinTransform(parentBindModel, "parent bind-model") : bindModelTransform;
			const auto parentSpace = InvertSkinTransform(bindLocalTransform, "joint-local bind") * collapsedBindLocal;
			auto reconstructed = bindLocalTransform * parentSpace;
			if (bHasParent)
			{
				reconstructed *= parentBindModel;
			}
			if (!SkeletonTransformContract::MatricesNear(reconstructed, bindModelTransform))
			{
				throw Diagnostics::Error(std::format("glTF skin {} joint {} violates the canonical bind transform.", sourceSkinIndex, jointIndex));
			}
			joint.bindLocal = DecomposeBindTransform(bindLocalTransform);
			DirectX::XMFLOAT4X4 parentSpaceValues;
			DirectX::XMStoreFloat4x4(&parentSpaceValues, parentSpace);
			const auto identity = MathUtils::IdentityFloat4x4();
			if (std::memcmp(&parentSpaceValues, &identity, sizeof(identity)) != 0)
			{
				joint.parentSpace = DecomposeBindTransform(parentSpace);
			}
			skeleton.joints.push_back(std::move(joint));
		}

		const ImportedSkeletonIndex skeletonIndex = static_cast<ImportedSkeletonIndex>(importedScene.skeletons.size());
		importedScene.skeletons.push_back(std::move(skeleton));
		return skeletonIndex;
	}
}
