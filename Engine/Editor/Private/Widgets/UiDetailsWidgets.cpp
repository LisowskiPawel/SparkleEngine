#include "Widgets/UiDetailsWidgets.h"
#include "Icons/EditorIcon.h"

#include <algorithm>
#include <span>

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

namespace EditorWidgets
{
	template <typename TValue> static bool DrawReset(std::span<TValue> values, const TValue* defaults)
	{
		if (!defaults || std::equal(values.begin(), values.end(), defaults))
		{
			return false;
		}

		ImGui::SameLine();
		const auto icon = EditorIcons::GetEditorIconGlyph(EditorIcons::EditorIcon::Reset);
		const bool bReset = ImGui::SmallButton(icon);
		ImGui::SetItemTooltip("Reset to default");
		if (bReset)
		{
			std::copy_n(defaults, values.size(), values.begin());
		}
		return bReset;
	}

	bool DrawDetailsCategory(const char* title, bool bDefaultOpen)
	{
		return ImGui::CollapsingHeader(title, bDefaultOpen ? ImGuiTreeNodeFlags_DefaultOpen : ImGuiTreeNodeFlags_None);
	}

	bool EditDetailsFloat(const char* label, float& value, float speed, float minValue, float maxValue, const char* format, const float* resetValue)
	{
		ImGui::PushID(label);
		const bool bEdited = ImGui::DragFloat(label, &value, speed, minValue, maxValue, format);
		const bool bReset = DrawReset(std::span(&value, 1), resetValue);
		ImGui::PopID();
		return bEdited || bReset;
	}

	bool EditDetailsFloat3(const char* label, float values[3], float speed, float minValue, float maxValue, const char* format, const float* resetValues)
	{
		ImGui::PushID(label);
		const bool bEdited = ImGui::DragFloat3(label, values, speed, minValue, maxValue, format);
		const bool bReset = DrawReset(std::span(values, 3), resetValues);
		ImGui::PopID();
		return bEdited || bReset;
	}

	bool EditDetailsColor3(const char* label, float values[3], const float* resetValues)
	{
		ImGui::PushID(label);
		const bool bEdited = ImGui::ColorEdit3(label, values, ImGuiColorEditFlags_Float);
		const bool bReset = DrawReset(std::span(values, 3), resetValues);
		ImGui::PopID();
		return bEdited || bReset;
	}

	bool EditDetailsCheckbox(const char* label, bool& bValue, const bool* resetValue)
	{
		ImGui::PushID(label);
		const bool bEdited = ImGui::Checkbox(label, &bValue);
		const bool bReset = DrawReset(std::span(&bValue, 1), resetValue);
		ImGui::PopID();
		return bEdited || bReset;
	}

	bool EditDetailsText(const char* label, std::string& value, const std::string* resetValue)
	{
		ImGui::PushID(label);
		const bool bEdited = ImGui::InputText(label, &value);
		const bool bReset = DrawReset(std::span(&value, 1), resetValue);
		ImGui::PopID();
		return bEdited || bReset;
	}
}
