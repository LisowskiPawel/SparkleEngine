#pragma once

#include "View/MeshInstanceBatch.h"

#include <span>

struct Frustum;
struct PreparedRenderPrimitive;

void EvaluateRenderViewVisibility(
	const Frustum& frustum,
	std::span<const PreparedRenderPrimitive> primitives,
	std::span<RenderPrimitiveViewRelevance> visibility) noexcept;
