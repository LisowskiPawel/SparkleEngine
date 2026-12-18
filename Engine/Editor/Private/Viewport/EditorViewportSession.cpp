#include "PCH.h"

#include "Viewport/EditorViewportSession.h"

EditorViewportSession::EditorViewportSession() = default;

void EditorViewportSession::SynchronizeWorld(std::span<const WorldCameraReadData> cameras, std::uint64_t worldGeneration) noexcept
{
	if (m_bCameraInitialized && m_worldGeneration == worldGeneration)
	{
		return;
	}

	const WorldCameraReadData* source = nullptr;
	for (const WorldCameraReadData& camera : cameras)
	{
		if (camera.bActive)
		{
			source = &camera;
			break;
		}
	}
	if (source == nullptr && !cameras.empty())
	{
		source = &cameras.front();
	}

	if (source != nullptr)
	{
		const DirectX::XMFLOAT3 rotation = source->LocalTransform.GetRotationEuler();
		m_navigationState.Position = source->LocalTransform.GetTranslation();
		m_navigationState.PitchRadians = rotation.x;
		m_navigationState.YawRadians = rotation.y;
		m_camera.FovYDegrees = source->Description.fovYDegrees;
		m_camera.NearZ = source->Description.nearZ;
		m_camera.FarZ = source->Description.farZ;
	}
	m_worldGeneration = worldGeneration;
	m_bCameraInitialized = true;
}

RenderViewCameraData EditorViewportSession::UpdateCamera(const CameraInputIntent& intent, float deltaSeconds, RenderViewportExtent extent) noexcept
{
	if (intent.SpeedStepCount != 0.0f)
	{
		EditorViewportSettingsState draft = m_settings.GetState();
		CameraNavigationSettings& navigation = draft.Navigation;
		navigation.MoveSpeedMetersPerSecond = CameraNavigation::ApplySpeedSteps(
		    navigation.MoveSpeedMetersPerSecond,
		    intent.SpeedStepCount,
		    navigation.MinimumMoveSpeedMetersPerSecond,
		    navigation.MaximumMoveSpeedMetersPerSecond);

		m_settings.Apply(draft);
	}

	const auto& settings = m_settings.GetState();
	(void) CameraNavigation::Apply(intent, settings.Navigation, deltaSeconds, m_navigationState);
	m_camera.Position = m_navigationState.Position;
	m_camera.Direction = CameraNavigation::BuildDirection(m_navigationState);
	if (extent.IsValid())
	{
		m_camera.AspectRatio = static_cast<float>(extent.Width) / static_cast<float>(extent.Height);
	}
	m_camera.ProjectionKind = settings.ProjectionKind;
	m_camera.OrthographicHeightMeters = settings.OrthographicHeightMeters;
	return m_camera;
}
