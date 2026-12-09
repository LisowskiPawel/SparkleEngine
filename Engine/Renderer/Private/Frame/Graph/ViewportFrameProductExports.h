#pragma once

#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraphBuilder;
struct ViewportFrameProducts;

void ExportViewportFrameProducts(FrameGraphBuilder& builder, RenderOutputFlags requestedOutputs, ViewportFrameProducts& products) noexcept;
