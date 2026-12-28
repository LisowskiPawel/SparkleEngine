// What a view keeps from its previous frame, and whether the next frame may continue from it.

#pragma once

#include "GameFramework/Public/Rendering/RenderViewCameraData.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <DirectXMath.h>

#include <cstdint>

struct RenderView;

class RenderViewState final
{
public:
	RenderViewState() = default;

	RenderViewState(const RenderViewState&) = delete;
	RenderViewState& operator=(const RenderViewState&) = delete;

	void Invalidate() noexcept { m_bResetHistory = true; }

	// Derives jitter and reprojection from the last frame of the same view.
	void UpdateTemporal(RenderView& view, std::uint64_t viewportId, const RenderViewCameraData& camera, std::uint64_t frameId);

private:
	// What the previous frame was rendered with: reprojected into the next frame while that frame continues from it.
	std::uint64_t m_previousViewportId = 0u;
	RenderViewMode m_previousMode = RenderViewMode::Lit;
	RenderViewCameraData m_previousCamera;
	DirectX::XMFLOAT4X4 m_previousWorldToViewMatrix = {};
	DirectX::XMFLOAT4X4 m_previousViewToClipMatrix = {};
	DirectX::XMFLOAT4X4 m_previousWorldToClipMatrix = {};
	DirectX::XMFLOAT2 m_previousJitterNdc = {};
	bool m_bResetHistory = true;
};
