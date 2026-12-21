#pragma once

struct ImportedMeshGeometry;

namespace GltfTangentGeneration
{
	// Mesh extraction supplies checked triangle indices and complete vertex and skin streams.
	void Generate(ImportedMeshGeometry& geometry);
}
