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

	struct MikkMesh final
	{
		const MeshData& Geometry;
		std::span<DirectX::XMFLOAT4> CornerTangents;

		const VertexData& GetVertex(int face, int corner) const noexcept
		{
			auto& result = Geometry.Vertices[Geometry.Indices[CornerIndex(face, corner)]];
			return result;
		}

		static std::size_t CornerIndex(int face, int corner) noexcept
		{
			const auto cornerIndex = static_cast<std::size_t>(face) * VerticesPerTriangle + static_cast<std::size_t>(corner);
			return cornerIndex;
		}
	};

	static MikkMesh& GetMesh(const SMikkTSpaceContext* context) noexcept
	{
		auto& mesh = *static_cast<MikkMesh*>(context->m_pUserData);
		return mesh;
	}

	// A missing tangent stream can be derived only if every corner of a vertex agrees.
	static void ApplyCornerTangents(MeshData& geometry, std::span<const DirectX::XMFLOAT4> cornerTangents)
	{
		std::vector<bool> assigned(geometry.Vertices.size());
		const auto tolerance = DirectX::XMVectorReplicate(1.0e-6f);
		for (std::size_t corner = 0; corner < cornerTangents.size(); ++corner)
		{
			const auto index = geometry.Indices[corner];
			auto& vertex = geometry.Vertices[index];
			const auto& tangent = cornerTangents[corner];

			const auto direction = DirectX::XMLoadFloat4(&tangent);
			const auto squaredLength = DirectX::XMVector3LengthSq(direction);
			const float lengthSquared = DirectX::XMVectorGetX(squaredLength);
			const bool bInvalidLength = !std::isfinite(lengthSquared) || lengthSquared == 0.0f;
			if (bInvalidLength)
			{
				throw Diagnostics::Error("cannot derive a tangent frame from the source normal and UVs");
			}

			const bool bHasAssigned = static_cast<bool>(assigned[index]);
			if (!bHasAssigned)
			{
				vertex.ObjectTangent = tangent;
				assigned[index] = true;
			}
			else
			{
				const auto previousObjectTangent = DirectX::XMLoadFloat4(&vertex.ObjectTangent);
				const bool bXMVector4NearEqual = DirectX::XMVector4NearEqual(previousObjectTangent, direction, tolerance);
				if (!bXMVector4NearEqual)
				{
					throw Diagnostics::Error("normal mapping requires a tangent seam that would split an authored vertex");
				}
			}
		}
	}

	void Generate(MeshData& geometry)
	{
		// MikkTSpace encodes two corner bits in each signed face index.
		constexpr auto maximumFaces = static_cast<std::size_t>((std::numeric_limits<int>::max)()) / 4;
		const auto triangleCount = geometry.Indices.size() / VerticesPerTriangle;
		const bool bTriangleCountAboveLimit = triangleCount > maximumFaces;
		if (bTriangleCountAboveLimit)
		{
			throw Diagnostics::Error("The glTF primitive contains too many triangles for MikkTSpace.");
		}

		const float invalid = std::numeric_limits<float>::quiet_NaN();
		std::vector<DirectX::XMFLOAT4> cornerTangents(geometry.Indices.size(), {invalid, invalid, invalid, invalid});
		MikkMesh mesh{geometry, cornerTangents};

		SMikkTSpaceInterface callbacks{
			.m_getNumFaces =
				[](const SMikkTSpaceContext* context)
			{
				auto convertedValue = static_cast<int>(GetMesh(context).CornerTangents.size() / VerticesPerTriangle);
				return convertedValue;
			},
			.m_getNumVerticesOfFace =
				[](const SMikkTSpaceContext*, int)
			{
				auto convertedValue = static_cast<int>(VerticesPerTriangle);
				return convertedValue;
			},
			.m_getPosition = [](const SMikkTSpaceContext* context, float output[], int face, int corner) { std::copy_n(&GetMesh(context).GetVertex(face, corner).ObjectPosition.x, 3, output); },
			.m_getNormal = [](const SMikkTSpaceContext* context, float output[], int face, int corner) { std::copy_n(&GetMesh(context).GetVertex(face, corner).ObjectVertexNormal.x, 3, output); },
			.m_getTexCoord = [](const SMikkTSpaceContext* context, float output[], int face, int corner) { std::copy_n(&GetMesh(context).GetVertex(face, corner).Uv.x, 2, output); },
			.m_setTSpaceBasic =
				[](const SMikkTSpaceContext* context, const float tangent[], float sign, int face, int corner)
			{
				// MikkTSpace bitangents follow increasing V, while glTF's V runs down the image, so the sign flips.
				const auto index = MikkMesh::CornerIndex(face, corner);
				GetMesh(context).CornerTangents[index] = {tangent[0], tangent[1], tangent[2], sign < 0.0f ? 1.0f : -1.0f};
			}};

		const SMikkTSpaceContext context{.m_pInterface = &callbacks, .m_pUserData = &mesh};
		const bool bMissingGenTangSpaceDefault = genTangSpaceDefault(&context) == 0;
		if (bMissingGenTangSpaceDefault)
		{
			throw Diagnostics::Error("MikkTSpace could not generate tangents for the glTF primitive.");
		}

		ApplyCornerTangents(geometry, cornerTangents);
	}
}
