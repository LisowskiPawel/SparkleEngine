#pragma once

#include "Settings/EngineRenderingSettingsController.h"

#include <imgui.h>

namespace RenderingSettingsUi
{
	template <typename ValueType> struct ComboOption final
	{
		const char* Label = "";
		ValueType Value{};
	};

	bool BeginSettingsCategory(const char* filter, const char* label, const char* keywords);
	void DrawBoolean(const char* label, EngineRenderingSettingsController& controller, bool EngineRenderingSettingsState::* field);
	void DrawFloat(const char* label, EngineRenderingSettingsController& controller, float EngineRenderingSettingsState::* field, float step, float stepFast, const char* format);

	template <typename ValueType, std::size_t OptionCount> bool SelectOption(const char* label, ValueType& value, const ComboOption<ValueType> (&options)[OptionCount])
	{
		const char* previewLabel = "Unknown";
		for (const ComboOption<ValueType>& option : options)
		{
			if (option.Value == value)
			{
				previewLabel = option.Label;
				break;
			}
		}

		bool bEdited = false;
		if (ImGui::BeginCombo(label, previewLabel))
		{
			for (const ComboOption<ValueType>& option : options)
			{
				const bool bSelected = option.Value == value;
				if (ImGui::Selectable(option.Label, bSelected))
				{
					value = option.Value;
					bEdited = true;
				}
				if (bSelected)
				{
					ImGui::SetItemDefaultFocus();
				}
			}
			ImGui::EndCombo();
		}
		return bEdited;
	}

	template <typename ValueType, std::size_t OptionCount>
	void DrawOption(const char* label, EngineRenderingSettingsController& controller, ValueType EngineRenderingSettingsState::* field, const ComboOption<ValueType> (&options)[OptionCount])
	{
		ValueType value = controller.GetState().*field;
		if (SelectOption(label, value, options))
		{
			controller.Set(field, value);
		}
	}
}
