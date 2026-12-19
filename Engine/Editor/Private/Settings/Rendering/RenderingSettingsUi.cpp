#include "Settings/Rendering/RenderingSettingsUi.h"
#include "Core/Public/Strings/StringUtils.h"

namespace RenderingSettingsUi
{
	bool BeginSettingsCategory(const char* filter, const char* label, const char* keywords)
	{
		const bool bMatch = Strings::ContainsIgnoreCase(label, filter) || Strings::ContainsIgnoreCase(keywords, filter);
		return bMatch && ImGui::CollapsingHeader(label, ImGuiTreeNodeFlags_DefaultOpen);
	}

	void DrawBoolean(const char* label, EngineRenderingSettingsController& controller, bool EngineRenderingSettingsState::* field)
	{
		bool bValue = controller.GetState().*field;
		if (ImGui::Checkbox(label, &bValue))
		{
			controller.Set(field, bValue);
		}
	}

	void DrawFloat(const char* label, EngineRenderingSettingsController& controller, float EngineRenderingSettingsState::* field, float step, float stepFast, const char* format)
	{
		float value = controller.GetState().*field;
		if (ImGui::InputFloat(label, &value, step, stepFast, format))
		{
			controller.Set(field, value);
		}
	}
}
