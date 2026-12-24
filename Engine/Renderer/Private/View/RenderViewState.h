#pragma once

#include "Assets/Public/Scene/Camera/CameraDesc.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"
#include "Assets/Shaders/Resources/RenderViewModeConstants.hlsli"

#include <DirectXMath.h>

#include <cstdint>

struct RenderViewStateIdentity final
{
	std::uint64_t ViewportId = 0u;
	std::uint64_t Selection = 0u;
	RenderViewKind Kind = RenderViewKind::Game;
	RenderViewMode Mode = RenderViewMode::Lit;

	bool operator==(const RenderViewStateIdentity&) const noexcept = default;
};

struct RenderView;
struct RenderViewBuildRequest;

class RenderViewState final
{
public:
	RenderViewState() = default;

	RenderViewState(const RenderViewState&) = delete;
	RenderViewState& operator=(const RenderViewState&) = delete;

	void Invalidate() noexcept { m_bResetHistory = true; }
	void UpdateTemporal(RenderView& view, const RenderViewBuildRequest& request) noexcept;

private:
	struct CameraPose final
	{
		DirectX::XMFLOAT4X4 WorldToViewMatrix = {};
		DirectX::XMFLOAT4X4 ViewToClipMatrix = {};
		DirectX::XMFLOAT4X4 WorldToClipMatrix = {};
		DirectX::XMFLOAT3 Position = {};
		DirectX::XMFLOAT3 Direction = {0.0f, 0.0f, 1.0f};
		CameraProjectionKind ProjectionKind = CameraProjectionKind::Perspective;
		float FovYDegrees = 60.0f;
		float NearZ = 0.0f;
		float FarZ = 0.0f;
		float OrthographicHeightMeters = 0.0f;
	};

	static CameraPose CapturePose(const RenderView& view) noexcept;
	static bool HasProjectionChange(const CameraPose& previousPose, const CameraPose& currentPose) noexcept;
	static bool IsLikelyCameraCut(const CameraPose& previousPose, const CameraPose& currentPose) noexcept;

	RenderViewStateIdentity m_identity = {};
	CameraPose m_previousPose = {};
	DirectX::XMFLOAT2 m_previousJitterNdc = {};
	bool m_bResetHistory = true;
};
