#include "PCH.h"

#include "Gltf/Geometry/GltfTangentGeneration.h"
#include "Gltf/Geometry/GltfVertexFrameBuilder.h"
#include "Types/ImportedGeometry.h"

#include "Core/Public/Diagnostics/Error.h"

#include <mikktspace.h>

#include <cmath>
#include <limits>
#include <span>
#include <utility>
#include <vector>

namespace GltfTangentGeneration
{
	static constexpr std::size_t VerticesPerTriangle = 3;
	static constexpr auto InvalidVertex = (std::numeric_limits<std::uint32_t>::max)();

	struct MikkMesh final
	{
		const ImportedMeshGeometry& Geometry;
		std::span<DirectX::XMFLOAT4> CornerTangents;

		const VertexData& GetVertex(int face, int corner) const noexcept
		{
			return Geometry.vertices[Geometry.indices[CornerIndex(face, corner)]];
		}

		static std::size_t CornerIndex(int face, int corner) noexcept
		{
			return static_cast<std::size_t>(face) * VerticesPerTriangle + static_cast<std::size_t>(corner);
		}
	};

	static MikkMesh& GetMesh(const SMikkTSpaceContext* context) noexcept
	{
		return *static_cast<MikkMesh*>(context->m_pUserData);
	}

	static DirectX::XMFLOAT4 BuildFallbackTangent(const DirectX::XMFLOAT3& normal) noexcept
	{
		const auto normalVector = DirectX::XMLoadFloat3(&normal);
		const auto axis = std::abs(normal.z) < 0.999f ? DirectX::XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f) : DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);
		const auto perpendicular = DirectX::XMVector3Cross(axis, normalVector);
		DirectX::XMFLOAT3 tangent;
		DirectX::XMStoreFloat3(&tangent, DirectX::XMVector3Normalize(perpendicular));
		return {tangent.x, tangent.y, tangent.z, 1.0f};
	}

	static bool TangentsMatch(const DirectX::XMFLOAT4& first, const DirectX::XMFLOAT4& second) noexcept
	{
		constexpr float tolerance = 1.0e-6f;
		return first.w == second.w && std::abs(first.x - second.x) <= tolerance && std::abs(first.y - second.y) <= tolerance && std::abs(first.z - second.z) <= tolerance;
	}

	static void RebuildTangentSeams(ImportedMeshGeometry& geometry, std::span<const DirectX::XMFLOAT4> cornerTangents)
	{
		const bool bSkinned = geometry.HasSkinInfluences();
		ImportedMeshGeometry remapped;
		remapped.vertices.reserve(cornerTangents.size());
		remapped.indices.reserve(cornerTangents.size());
		if (bSkinned)
		{
			remapped.skinInfluences.reserve(cornerTangents.size());
		}

		struct VertexVariants final
		{
			std::uint32_t First = InvalidVertex;
			std::uint32_t Last = InvalidVertex;
		};
		// Record variants in corner order so the first match wins even near tolerance boundaries.
		std::vector<VertexVariants> variants(geometry.vertices.size());
		std::vector<std::uint32_t> nextVariant;
		nextVariant.reserve(geometry.vertices.size());
		for (std::size_t corner = 0; corner < cornerTangents.size(); ++corner)
		{
			const auto sourceIndex = geometry.indices[corner];
			const auto& source = geometry.vertices[sourceIndex];
			auto tangent = cornerTangents[corner];
			if (!GltfVertexFrameBuilder::IsTangentFrame(source.normal, tangent))
			{
				// A collapsed UV triangle may have no source-defined tangent direction.
				tangent = BuildFallbackTangent(source.normal);
			}

			auto& sourceVariants = variants[sourceIndex];
			auto index = sourceVariants.First;
			for (; index != InvalidVertex; index = nextVariant[index])
			{
				if (TangentsMatch(remapped.vertices[index].tangent, tangent))
				{
					break;
				}
			}
			if (index == InvalidVertex)
			{
				index = static_cast<std::uint32_t>(remapped.vertices.size());
				auto& vertex = remapped.vertices.emplace_back(source);
				vertex.tangent = tangent;
				if (bSkinned)
				{
					remapped.skinInfluences.push_back(geometry.skinInfluences[sourceIndex]);
				}
				nextVariant.push_back(InvalidVertex);
				if (sourceVariants.Last == InvalidVertex)
				{
					sourceVariants.First = index;
				}
				else
				{
					nextVariant[sourceVariants.Last] = index;
				}
				sourceVariants.Last = index;
			}
			remapped.indices.push_back(index);
		}
		geometry = std::move(remapped);
	}

	void Generate(ImportedMeshGeometry& geometry)
	{
		// MikkTSpace encodes two corner bits in each signed face index.
		constexpr auto maximumFaces = static_cast<std::size_t>((std::numeric_limits<int>::max)()) / 4;
		const auto triangleCount = geometry.indices.size() / VerticesPerTriangle;
		if (triangleCount > maximumFaces)
		{
			throw Diagnostics::Error("The glTF primitive contains too many triangles for MikkTSpace.");
		}

		const float invalid = std::numeric_limits<float>::quiet_NaN();
		std::vector<DirectX::XMFLOAT4> cornerTangents(geometry.indices.size(), {invalid, invalid, invalid, invalid});
		MikkMesh mesh{geometry, cornerTangents};
		SMikkTSpaceInterface callbacks{
			.m_getNumFaces = [](const SMikkTSpaceContext* context) { return static_cast<int>(GetMesh(context).CornerTangents.size() / VerticesPerTriangle); },
			.m_getNumVerticesOfFace = [](const SMikkTSpaceContext*, int) { return static_cast<int>(VerticesPerTriangle); },
			.m_getPosition = [](const SMikkTSpaceContext* context, float output[], int face, int corner)
			{
				const auto& value = GetMesh(context).GetVertex(face, corner).position;
				output[0] = value.x;
				output[1] = value.y;
				output[2] = value.z;
			},
			.m_getNormal = [](const SMikkTSpaceContext* context, float output[], int face, int corner)
			{
				const auto& value = GetMesh(context).GetVertex(face, corner).normal;
				output[0] = value.x;
				output[1] = value.y;
				output[2] = value.z;
			},
			.m_getTexCoord = [](const SMikkTSpaceContext* context, float output[], int face, int corner)
			{
				const auto& value = GetMesh(context).GetVertex(face, corner).uv;
				output[0] = value.x;
				output[1] = value.y;
			},
			.m_setTSpaceBasic = [](const SMikkTSpaceContext* context, const float tangent[], float sign, int face, int corner)
			{
				const auto index = MikkMesh::CornerIndex(face, corner);
				GetMesh(context).CornerTangents[index] = {tangent[0], tangent[1], tangent[2], sign < 0.0f ? -1.0f : 1.0f};
			}
		};
		const SMikkTSpaceContext context{.m_pInterface = &callbacks, .m_pUserData = &mesh};
		if (genTangSpaceDefault(&context) == 0)
		{
			throw Diagnostics::Error("MikkTSpace could not generate tangents for the glTF primitive.");
		}
		RebuildTangentSeams(geometry, cornerTangents);
	}
}
