#pragma once

#include <algorithm>
#include <imgui.h>

namespace RenderingSettingsUi
{
	template <typename ValueType> struct ComboOption final
	{
		const char* Label = "";
		ValueType Value{};
	};

	template <typename ValueType, std::size_t OptionCount> bool SelectOption(const char* label, ValueType& value, const ComboOption<ValueType> (&options)[OptionCount])
	{
		const auto* current = std::ranges::find(options, value, &ComboOption<ValueType>::Value);
		int selected = current == options + OptionCount ? -1 : static_cast<int>(current - options);

		const auto readLabel = [](void* data, int index)
		{
			return static_cast<const ComboOption<ValueType>*>(data)[index].Label;
		};
		auto* items = const_cast<ComboOption<ValueType>*>(options);
		if (!ImGui::Combo(label, &selected, readLabel, items, static_cast<int>(OptionCount)))
		{
			return false;
		}
		value = options[selected].Value;
		return true;
	}
}
