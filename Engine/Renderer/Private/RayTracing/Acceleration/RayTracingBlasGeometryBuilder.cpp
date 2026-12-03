#include "PCH.h"

#include "RayTracing/Acceleration/RayTracingBlasGeometryBuilder.h"

#include "Core/Public/Math/MathUtils.h"
#include "Meshes/GpuMesh.h"
#include "Scene/Preparation/PreparedRenderScene.h"

#include <span>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_rayTracingBlasGeometryBuilderLogger, "Renderer.RayTracing.BlasGeometryBuilder");

static DirectX::XMFLOAT3 TransformSkinnedPosition(
    const DirectX::XMFLOAT3& position,
    const VertexSkinInfluence& influence,
    std::uint32_t jointMatrixOffset,
    const std::vector<DirectX::XMFLOAT4X4>& jointMatrices) noexcept;

bool AreRayTracingBlasGeometriesEqual(const RhiRayTracingGeometryDesc& left, const RhiRayTracingGeometryDesc& right) noexcept
{
	return left.VertexBuffer.Resource.Value == right.VertexBuffer.Resource.Value && left.VertexBuffer.OffsetInBytes == right.VertexBuffer.OffsetInBytes
	    && left.VertexStrideInBytes == right.VertexStrideInBytes && left.VertexCount == right.VertexCount && left.IndexBuffer.Resource.Value == right.IndexBuffer.Resource.Value
	    && left.IndexBuffer.OffsetInBytes == right.IndexBuffer.OffsetInBytes && left.IndexCount == right.IndexCount && left.IndexFormat == right.IndexFormat && left.bOpaque == right.bOpaque;
}

std::uint64_t AlignRayTracingBlasBufferSize(std::uint64_t sizeInBytes, std::uint64_t alignment) noexcept
{
	return alignment > 0 ? MathUtils::AlignUp(sizeInBytes, alignment) : sizeInBytes;
}

bool IsSkinnedRayTracingDraw(const MeshDraw& draw) noexcept
{
	return draw.Geometry.MeshKind == RenderMeshKind::Skeletal;
}

void ComputeRayTracingSkinnedPositions(const PreparedRenderScene& preparedScene, const MeshDraw& draw, const GpuMesh& mesh, std::vector<DirectX::XMFLOAT3>& outPositions) noexcept
{
	const bool bHitDataPresent = mesh.HasRayTracingHitData();
	const bool bSkinInfluencesPresent = bHitDataPresent && mesh.HasSkinInfluences();
	const bool bSkinInfluencesAligned = bSkinInfluencesPresent && mesh.GetRayTracingHitVertices().size() == mesh.GetSkinInfluences().size();
	const bool bJointMatricesPresent = bSkinInfluencesAligned && !preparedScene.jointMatrices.empty();

	if (!bJointMatricesPresent)
	{
		Diagnostics::Fatal(g_rayTracingBlasGeometryBuilderLogger, __FILE__, __LINE__, "Skinned BLAS input has incomplete hit, skin-influence, or joint-matrix data.");
	}

	const std::span<const RayTracingHitVertex> vertices = mesh.GetRayTracingHitVertices();
	const std::span<const VertexSkinInfluence> skinInfluences = mesh.GetSkinInfluences();

	outPositions.clear();
	outPositions.reserve(vertices.size());
	for (std::size_t vertexIndex = 0; vertexIndex < vertices.size(); ++vertexIndex)
	{
		const DirectX::XMFLOAT3 skinnedPosition = TransformSkinnedPosition(vertices[vertexIndex].Position, skinInfluences[vertexIndex], draw.Skinning.JointMatrixOffset, preparedScene.jointMatrices);
		outPositions.push_back(skinnedPosition);
	}
}

static DirectX::XMFLOAT3 TransformSkinnedPosition(
    const DirectX::XMFLOAT3& position,
    const VertexSkinInfluence& influence,
    std::uint32_t jointMatrixOffset,
    const std::vector<DirectX::XMFLOAT4X4>& jointMatrices) noexcept
{
	const DirectX::XMVECTOR sourcePosition = DirectX::XMLoadFloat3(&position);
	DirectX::XMVECTOR skinnedPosition = DirectX::XMVectorZero();
	float totalWeight = 0.0f;

	for (std::uint32_t influenceIndex = 0u; influenceIndex < 8u; ++influenceIndex)
	{
		const float weight = influence.jointWeights[influenceIndex];
		if (weight <= 0.0f)
		{
			continue;
		}

		const std::size_t jointMatrixIndex = static_cast<std::size_t>(jointMatrixOffset) + influence.jointIndices[influenceIndex];
		if (jointMatrixIndex >= jointMatrices.size())
		{
			Diagnostics::Fatal(g_rayTracingBlasGeometryBuilderLogger, __FILE__, __LINE__, "Skinned BLAS vertex references a joint matrix outside the render scene.");
		}
		const DirectX::XMMATRIX skinningMatrix = DirectX::XMLoadFloat4x4(&jointMatrices[jointMatrixIndex]);
		const DirectX::XMVECTOR transformedPosition = DirectX::XMVector3Transform(sourcePosition, skinningMatrix);
		const DirectX::XMVECTOR weightedPosition = DirectX::XMVectorScale(transformedPosition, weight);
		skinnedPosition = DirectX::XMVectorAdd(skinnedPosition, weightedPosition);
		totalWeight += weight;
	}

	if (totalWeight <= 0.0f)
	{
		Diagnostics::Fatal(g_rayTracingBlasGeometryBuilderLogger, __FILE__, __LINE__, "Skinned BLAS vertex has no positive joint influence.");
	}

	DirectX::XMFLOAT3 result;
	DirectX::XMStoreFloat3(&result, skinnedPosition);
	return result;
}
