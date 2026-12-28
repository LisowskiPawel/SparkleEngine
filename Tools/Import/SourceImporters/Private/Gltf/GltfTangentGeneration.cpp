// Gives a glTF primitive the tangent frames normal mapping needs.

#include "Gltf/GltfImporter.h"

#include "Core/Public/Diagnostics/Error.h"

#include <mikktspace.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <span>
#include <vector>

namespace GltfTangentGeneration
{
	static constexpr std::size_t VerticesPerTriangle = 3;
	static constexpr auto InvalidVertex = (std::numeric_limits<std::uint32_t>::max)();

	struct MikkMesh final
	{
		const MeshData& Geometry;
		std::span<DirectX::XMFLOAT4> CornerTangents;

		const VertexData& GetVertex(int face, int corner) const noexcept { return Geometry.vertices[Geometry.indices[CornerIndex(face, corner)]]; }

		static std::size_t CornerIndex(int face, int corner) noexcept { return static_cast<std::size_t>(face) * VerticesPerTriangle + static_cast<std::size_t>(corner); }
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

	static bool IsTangentFrame(const DirectX::XMFLOAT3& normal, const DirectX::XMFLOAT4& tangent) noexcept
	{
		constexpr float tolerance = 1.0e-3f;
		const float tangentLengthSquared = tangent.x * tangent.x + tangent.y * tangent.y + tangent.z * tangent.z;
		const float alignment = tangent.x * normal.x + tangent.y * normal.y + tangent.z * normal.z;
		const bool bHandednessValid = tangent.w == -1.0f || tangent.w == 1.0f;
		const bool bOrthonormal = std::abs(tangentLengthSquared - 1.0f) <= tolerance && std::abs(alignment) <= tolerance;
		return bHandednessValid && bOrthonormal;
	}

	static void ApplyCornerTangents(ImportedMeshPrimitive& primitive, std::span<const DirectX::XMFLOAT4> cornerTangents)
	{
		MeshData& geometry = primitive.geometry;
		// Keep each original slot for its first frame. Only a tangent seam needs another copy of that vertex.
		std::vector<std::uint32_t> nextVariant(geometry.vertices.size(), InvalidVertex);
		const auto tolerance = DirectX::XMVectorReplicate(1.0e-6f);
		for (std::size_t corner = 0; corner < cornerTangents.size(); ++corner)
		{
			auto& index = geometry.indices[corner];
			const auto& normal = geometry.vertices[index].normal;
			const auto tangent = IsTangentFrame(normal, cornerTangents[corner]) ? cornerTangents[corner] : BuildFallbackTangent(normal);
			if (nextVariant[index] == InvalidVertex)
			{
				geometry.vertices[index].tangent = tangent;
				nextVariant[index] = index;
				continue;
			}

			const auto expected = DirectX::XMLoadFloat4(&tangent);
			while (!DirectX::XMVector4NearEqual(DirectX::XMLoadFloat4(&geometry.vertices[index].tangent), expected, tolerance))
			{
				if (nextVariant[index] != index)
				{
					index = nextVariant[index];
					continue;
				}
				if (geometry.vertices.size() >= InvalidVertex)
				{
					throw Diagnostics::Error("A glTF tangent seam exceeds the vertex index range.");
				}
				const auto variant = static_cast<std::uint32_t>(geometry.vertices.size());
				geometry.vertices.emplace_back(geometry.vertices[index]).tangent = tangent;
				if (!primitive.skinInfluences.empty())
				{
					primitive.skinInfluences.push_back(primitive.skinInfluences[index]);
				}
				nextVariant[index] = variant;
				nextVariant.push_back(variant);
				index = variant;
				break;
			}
		}
	}

	void Generate(ImportedMeshPrimitive& primitive)
	{
		const MeshData& geometry = primitive.geometry;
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
			.m_getPosition = [](const SMikkTSpaceContext* context, float output[], int face, int corner) { std::copy_n(&GetMesh(context).GetVertex(face, corner).position.x, 3, output); },
			.m_getNormal = [](const SMikkTSpaceContext* context, float output[], int face, int corner) { std::copy_n(&GetMesh(context).GetVertex(face, corner).normal.x, 3, output); },
			.m_getTexCoord = [](const SMikkTSpaceContext* context, float output[], int face, int corner) { std::copy_n(&GetMesh(context).GetVertex(face, corner).uv.x, 2, output); },
			.m_setTSpaceBasic =
				[](const SMikkTSpaceContext* context, const float tangent[], float sign, int face, int corner)
			{
				// MikkTSpace bitangents follow increasing V, while glTF's V runs down the image, so the sign flips.
				const auto index = MikkMesh::CornerIndex(face, corner);
				GetMesh(context).CornerTangents[index] = {tangent[0], tangent[1], tangent[2], sign < 0.0f ? 1.0f : -1.0f};
			}};
		const SMikkTSpaceContext context{.m_pInterface = &callbacks, .m_pUserData = &mesh};
		if (genTangSpaceDefault(&context) == 0)
		{
			throw Diagnostics::Error("MikkTSpace could not generate tangents for the glTF primitive.");
		}
		ApplyCornerTangents(primitive, cornerTangents);
	}
}
