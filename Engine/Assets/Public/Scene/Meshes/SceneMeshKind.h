#pragma once

#include <cstdint>

enum class SceneMeshKind : std::uint32_t
{
	Static = 0,
	Skeletal = 1,
};

enum class SceneMeshInstanceGroupKind : std::uint32_t
{
	None = 0,
	SharedMeshReference = 1,
	AuthoredInstanceGroup = 2,
};
