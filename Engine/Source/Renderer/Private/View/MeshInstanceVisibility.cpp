// Decides which of the frame's mesh instances a view draws, and whether each draws as opaque, alpha tested or blended.

#include "View/MeshInstanceVisibility.h"

#include "Platform/Public/Threading/ParallelFor.h"
#include "Platform/Public/Threading/TaskLanes.h"
#include "Scene/Frame/RenderGeometry.h"

#include <DirectXCollision.h>

#include <array>
#include <span>

using FrustumPlanes = std::array<DirectX::XMFLOAT4, 6>;

// Gribb and Hartmann, "Fast Extraction of Viewing Frustum Planes from the World-View-Projection Matrix" (2001), for
// row vectors and a clip-space depth range of zero to one. The planes face inward.
static FrustumPlanes ExtractFrustumPlanes(const DirectX::XMFLOAT4X4& m) noexcept
{
	FrustumPlanes planes{
		DirectX::XMFLOAT4(m._14 + m._11, m._24 + m._21, m._34 + m._31, m._44 + m._41),
		DirectX::XMFLOAT4(m._14 - m._11, m._24 - m._21, m._34 - m._31, m._44 - m._41),
		DirectX::XMFLOAT4(m._14 + m._12, m._24 + m._22, m._34 + m._32, m._44 + m._42),
		DirectX::XMFLOAT4(m._14 - m._12, m._24 - m._22, m._34 - m._32, m._44 - m._42),
		DirectX::XMFLOAT4(m._13, m._23, m._33, m._43),
		DirectX::XMFLOAT4(m._14 - m._13, m._24 - m._23, m._34 - m._33, m._44 - m._43)};

	for (DirectX::XMFLOAT4& plane : planes)
	{
		const DirectX::XMVECTOR planeVector = DirectX::XMLoadFloat4(&plane);
		const auto vectorLength = DirectX::XMVector3Length(planeVector);
		const float normalLength = DirectX::XMVectorGetX(vectorLength);
		const bool bNormalLengthAboveLimit = normalLength > 0.0001f;
		if (bNormalLengthAboveLimit)
		{
			const DirectX::XMVECTOR normalizedPlane = DirectX::XMVectorScale(planeVector, 1.0f / normalLength);
			DirectX::XMStoreFloat4(&plane, normalizedPlane);
		}
	}

	return planes;
}

// A box is outside a plane when its centre lies farther behind the plane than the box reaches towards it
// (Akenine-Moller, Haines and Hoffman, "Real-Time Rendering", plane/box intersection).
static bool IntersectsFrustum(const FrustumPlanes& frustum, const MeshInstance& instance) noexcept
{
	const DirectX::XMVECTOR localMin = DirectX::XMLoadFloat3(&instance.LocalBoundsMin);
	const DirectX::XMVECTOR localMax = DirectX::XMLoadFloat3(&instance.LocalBoundsMax);
	const DirectX::XMMATRIX objectToWorld = DirectX::XMLoadFloat4x4(&instance.ObjectToWorldMatrix);
	DirectX::BoundingBox localBounds;
	DirectX::BoundingBox::CreateFromPoints(localBounds, localMin, localMax);
	DirectX::BoundingBox worldBounds;
	localBounds.Transform(worldBounds, objectToWorld);

	const DirectX::XMVECTOR center = DirectX::XMLoadFloat3(&worldBounds.Center);
	const DirectX::XMVECTOR extents = DirectX::XMLoadFloat3(&worldBounds.Extents);
	for (const DirectX::XMFLOAT4& plane : frustum)
	{
		const DirectX::XMVECTOR planeVector = DirectX::XMLoadFloat4(&plane);
		const DirectX::XMVECTOR planeNormalMagnitude = DirectX::XMVectorAbs(planeVector);
		const auto planeDistance = DirectX::XMPlaneDotCoord(planeVector, center);
		const float centerDistance = DirectX::XMVectorGetX(planeDistance);
		const auto dotProduct = DirectX::XMVector3Dot(planeNormalMagnitude, extents);
		const float reach = DirectX::XMVectorGetX(dotProduct);
		const bool bReachBelowLimit = centerDistance + reach < 0.0f;
		if (bReachBelowLimit)
		{
			return false;
		}
	}

	return true;
}

static MeshInstanceViewRelevance ResolveDrawnRelevance(const RenderMaterial& material) noexcept
{
	const bool bIsBlended = material.Transparency == MaterialTransparency::Blended;
	if (bIsBlended)
	{
		return MeshInstanceViewRelevance::Blended;
	}

	const auto drawnRelevance = material.AlphaMode == AlphaMode::Mask ? MeshInstanceViewRelevance::AlphaTested : MeshInstanceViewRelevance::Opaque;
	return drawnRelevance;
}

void EvaluateMeshInstanceVisibility(const TaskLanes& tasks, const DirectX::XMFLOAT4X4& worldToClip, const RenderGeometry& geometry, std::vector<MeshInstanceViewRelevance>& relevance)
{
	const FrustumPlanes frustum = ExtractFrustumPlanes(worldToClip);
	const std::span<const MeshInstance> instances = geometry.MeshInstances;
	const std::span<const RenderMaterial> materials = geometry.MaterialTable->GetMaterials();
	const std::uint32_t instanceCount = static_cast<std::uint32_t>(instances.size());
	constexpr std::uint32_t minimumInstancesPerTask = 128u;
	relevance.resize(instances.size());
	auto* const frameCritical = tasks.GetFrameCritical();
	ParallelFor(
		frameCritical,
		instanceCount,
		minimumInstancesPerTask,
		[&](std::uint32_t begin, std::uint32_t end)
		{
			for (std::uint32_t index = begin; index < end; ++index)
			{
				// An animation moves a skinned mesh out of its bounds, which describe the bind pose.
				const bool bHasFixedShape = instances[index].MeshKind == SceneMeshKind::Static;
				const bool bOutsideFrustum = bHasFixedShape && !IntersectsFrustum(frustum, instances[index]);
				if (bOutsideFrustum)
				{
					relevance[index] = MeshInstanceViewRelevance::Rejected;
					continue;
				}

				relevance[index] = ResolveDrawnRelevance(materials[instances[index].MaterialSlot]);
			}
		});
}
