#include "Viewport/EditorViewportSession.h"

void EditorViewportSession::SynchronizeWorld(const WorldReadView& world) noexcept
{
	const auto worldGeneration = world.GetGeneration();
	if (m_worldGeneration == worldGeneration)
	{
		return;
	}

	const auto cameras = world.GetCameras();
	if (!cameras.empty())
	{
		const auto* active = world.GetActiveCamera();
		const auto* source = active ? active : &cameras.front();
		m_navigationState = {source->Description.position, source->Description.yawRadians, source->Description.pitchRadians};
		m_camera.FovYDegrees = source->Description.fovYDegrees;
		m_camera.NearZ = source->Description.nearZ;
		m_camera.FarZ = source->Description.farZ;
	}
	m_worldGeneration = worldGeneration;
}

RenderViewCameraData EditorViewportSession::UpdateCamera(const CameraInputIntent& intent, float deltaSeconds) noexcept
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
	m_camera.ProjectionKind = settings.ProjectionKind;
	m_camera.OrthographicHeightMeters = settings.OrthographicHeightMeters;
	return m_camera;
}
