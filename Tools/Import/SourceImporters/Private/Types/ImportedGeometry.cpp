#include "PCH.h"

#include "Types/ImportedGeometry.h"

bool ImportedMeshInstanceGroup::HasInstanceRange() const noexcept
{
	return firstInstanceIndex != kInvalidImportedMeshInstanceIndex && instanceCount > 0;
}
