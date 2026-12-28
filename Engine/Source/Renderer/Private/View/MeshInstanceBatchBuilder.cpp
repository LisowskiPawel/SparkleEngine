// Groups the mesh instances a view can see into instanced draws.

#include "View/MeshInstanceBatchBuilder.h"

#include "Scene/Frame/RenderGeometry.h"
#include "View/MeshInstanceBatchSettings.h"
#include "View/RenderView.h"

#include <algorithm>
#include <compare>
#include <functional>
#include <span>
#include <utility>

// Instances with equal keys can be drawn by one instanced draw.
struct MeshInstanceBatchKey final
{
	MeshInstanceViewRelevance Relevance;
	GpuMeshHandle Mesh;
	std::uint32_t MaterialSlot;
	std::uint64_t SkeletonAssetId;
	SceneMeshKind MeshKind;
	bool bMirrored;

	auto operator<=>(const MeshInstanceBatchKey&) const noexcept = default;
};

MeshInstanceBatchBuilder::MeshInstanceBatchBuilder(const TaskLanes& tasks) noexcept :
	m_tasks(tasks)
{
}

static MeshInstanceBatch AppendBatchInstances(std::span<const MeshInstance> instances, std::span<const std::size_t> batchInstances, std::vector<std::uint32_t>& instanceSlots)
{
	const MeshInstance& first = instances[batchInstances.front()];
	const std::uint32_t firstInstance = static_cast<std::uint32_t>(instanceSlots.size());
	bool bSkinningReady = true;
	for (const std::size_t instanceIndex : batchInstances)
	{
		const MeshInstance& instance = instances[instanceIndex];
		const auto objectValue = instance.Object.GetValue();
		instanceSlots.push_back(objectValue);

		const bool bHasJointMatrices = instance.JointMatrixOffset != kInvalidMeshInstanceJointMatrixOffset;
		const bool bHasRequiredJoints = first.MeshKind != SceneMeshKind::Skeletal || bHasJointMatrices;
		bSkinningReady = bSkinningReady && bHasRequiredJoints;
	}

	MeshInstanceBatch appendBatchInstances = {
		.Mesh = first.Mesh,
		.MaterialSlot = first.MaterialSlot,
		.FirstInstance = firstInstance,
		.InstanceCount = static_cast<std::uint32_t>(batchInstances.size()),
		.bSkinningReady = bSkinningReady,
		.bMirrored = first.bMirrored};
	return appendBatchInstances;
}

static float MeasureViewDepth(const MeshInstance& instance, const DirectX::XMFLOAT4X4& worldToView) noexcept
{
	const DirectX::XMVECTOR localMin = DirectX::XMLoadFloat3(&instance.LocalBoundsMin);
	const DirectX::XMVECTOR localMax = DirectX::XMLoadFloat3(&instance.LocalBoundsMax);
	const auto sum = DirectX::XMVectorAdd(localMin, localMax);
	const DirectX::XMVECTOR localCenter = DirectX::XMVectorScale(sum, 0.5f);
	const DirectX::XMMATRIX objectToWorld = DirectX::XMLoadFloat4x4(&instance.ObjectToWorldMatrix);
	const DirectX::XMVECTOR worldCenter = DirectX::XMVector3Transform(localCenter, objectToWorld);
	const DirectX::XMMATRIX view = DirectX::XMLoadFloat4x4(&worldToView);
	const DirectX::XMVECTOR viewCenter = DirectX::XMVector3Transform(worldCenter, view);
	const float measureViewDepth = DirectX::XMVectorGetZ(viewCenter);
	return measureViewDepth;
}

// Blending needs the surfaces from back to front. Whole instances are ordered by the depth of their centres, so
// instances that interpenetrate or enclose each other can blend in the wrong order; the ray-traced pass has no such case.
void MeshInstanceBatchBuilder::BuildBlendedBatches(std::span<const MeshInstance> instances, RenderView& view)
{
	std::vector<std::pair<float, std::size_t>> depthOrder;
	for (std::size_t index = 0; index < instances.size(); ++index)
	{
		const bool bIsBlended = m_relevance[index] == MeshInstanceViewRelevance::Blended;
		if (bIsBlended)
		{
			const auto viewDepth = MeasureViewDepth(instances[index], view.CameraUniform.WorldToViewMatrix);
			depthOrder.emplace_back(viewDepth, index);
		}
	}

	std::ranges::stable_sort(depthOrder, std::greater{}, &std::pair<float, std::size_t>::first);

	MeshInstanceBatchList& batches = view.MeshBatches;
	batches.BlendedBatches.clear();
	for (const auto& [depth, index] : depthOrder)
	{
		const MeshInstanceBatch batch = AppendBatchInstances(instances, std::span(&index, 1), batches.RasterInstanceSlots);
		batches.BlendedBatches.push_back(batch);
	}
}

void MeshInstanceBatchBuilder::Build(const RenderGeometry& geometry, RenderView& view)
{
	const std::span<const MeshInstance> instances = geometry.MeshInstances;
	EvaluateMeshInstanceVisibility(m_tasks, view.CameraUniform.WorldToClipMatrix, geometry, m_relevance);

	m_opaqueInstances.clear();
	for (std::size_t index = 0; index < instances.size(); ++index)
	{
		const bool bDrawsOpaque = m_relevance[index] == MeshInstanceViewRelevance::Opaque || m_relevance[index] == MeshInstanceViewRelevance::AlphaTested;
		if (bDrawsOpaque)
		{
			m_opaqueInstances.push_back(index);
		}
	}

	const auto keyOf = [this, instances](std::size_t index)
	{
		const MeshInstance& instance = instances[index];
		auto result = MeshInstanceBatchKey{m_relevance[index], instance.Mesh, instance.MaterialSlot, instance.SkeletonAssetId, instance.MeshKind, instance.bMirrored};
		return result;
	};

	// The stable sort keeps the instances of a batch in object order, so a scene always produces the same draws.
	std::ranges::stable_sort(m_opaqueInstances, std::less{}, keyOf);

	MeshInstanceBatchList& batches = view.MeshBatches;
	batches.RasterInstanceSlots.clear();
	batches.Batches.clear();

	const bool bAutoBatch = CVarRendererMeshAutoBatching.Get();
	for (std::size_t begin = 0; begin < m_opaqueInstances.size();)
	{
		std::size_t end = begin + 1;
		while (bAutoBatch && end < m_opaqueInstances.size())
		{
			const bool bKeyOfDiffers = keyOf(m_opaqueInstances[end]) != keyOf(m_opaqueInstances[begin]);
			if (bKeyOfDiffers)
			{
				break;
			}

			++end;
		}

		const std::span<const std::size_t> batchInstances = std::span(m_opaqueInstances).subspan(begin, end - begin);
		const MeshInstanceBatch batch = AppendBatchInstances(instances, batchInstances, batches.RasterInstanceSlots);
		batches.Batches.push_back(batch);
		begin = end;
	}

	BuildBlendedBatches(instances, view);
}
