#pragma once

class EditorSceneSession;

class SceneInspectorPanel final
{
public:
	explicit SceneInspectorPanel(EditorSceneSession& scene, float widthPixels = 560.0f) noexcept;

	float GetWidth() const noexcept { return m_widthPixels; }

	void BuildUI(float topInsetPixels, bool bDisableInteraction);

private:
	void BeginWindow(float topInsetPixels) noexcept;
	void BuildInspectorTabs() noexcept;
	void DrawSelectionHeader() noexcept;
	void BuildSelectionInspector() noexcept;
	void BuildEditStatus() noexcept;

	EditorSceneSession& m_scene;
	float m_widthPixels = 560.0f;
};
