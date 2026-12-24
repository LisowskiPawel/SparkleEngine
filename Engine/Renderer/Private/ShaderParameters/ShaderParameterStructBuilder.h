#pragma once

#include "../../../RHI/Public/ShaderParameters/PassParameterLayout.h"
#include "ShaderParameterFields.h"
#include "RHI/Public/Shaders/Authoring/ShaderParameterStruct.h"

#include <cassert>
#include <stdexcept>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <algorithm>
#include <functional>
#include <string>
#include <vector>
#include <span>
#include <cstring>

template <typename TParameters> class ShaderParameterStructBuilder;

template <typename TParameters> class ShaderParameterStructRegistry final
{
public:
	using DescribeField = std::function<void(ShaderParameterStructBuilder<TParameters>&)>;

	static void AddField(std::string name, DescribeField describe)
	{
		auto& fields = MutableFields();
		const auto existing = std::ranges::find_if(fields, [&name](const RegisteredField& field) { return field.Name == name; });
		if (existing == fields.end())
		{
			fields.push_back(RegisteredField{std::move(name), std::move(describe)});
		}
	}

	static void Describe(ShaderParameterStructBuilder<TParameters>& builder)
	{
		for (const RegisteredField& field : MutableFields())
		{
			field.Describe(builder);
		}
	}

private:
	struct RegisteredField final
	{
		std::string Name;
		DescribeField Describe;
	};

	static std::vector<RegisteredField>& MutableFields()
	{
		static std::vector<RegisteredField> fields;
		return fields;
	}
};

template <typename TParameters, typename TField> class ShaderParameterFieldAutoRegister final
{
public:
	ShaderParameterFieldAutoRegister(const char* name, TField TParameters::* member, ShaderStageVisibility visibility = ShaderStageVisibility::All)
	{
		ShaderParameterStructRegistry<TParameters>::AddField(
			name != nullptr ? name : "",
			[name, member, visibility](ShaderParameterStructBuilder<TParameters>& builder) { builder.Add(name, member, visibility); });
	}
};

template <typename TParameters, typename TValue> class ShaderParameterValueAutoRegister final
{
public:
	ShaderParameterValueAutoRegister(const char* name, TValue TParameters::* member)
	{
		ShaderParameterStructRegistry<TParameters>::AddField(name, [name, member](ShaderParameterStructBuilder<TParameters>& builder) { builder.Value(name, member); });
	}
};

template <typename TParameters> struct ShaderParameterStructBinding
{
	std::function<bool(PassParameterSet&, std::uint32_t, const TParameters&, std::span<std::byte>)> Bind;
	std::size_t ValueBytes = 0;
};

template <typename TParameters> class ShaderParameterStructMetadata final
{
public:

	ShaderParameterStructMetadata(PassParameterLayout layout, std::vector<ShaderParameterStructBinding<TParameters>> bindings) :
		m_layout(std::move(layout)),
		m_bindings(std::move(bindings))
	{
		for (const auto& binding : m_bindings)
		{
			m_valueBytes += binding.ValueBytes;
		}
	}

	const PassParameterLayout& GetLayout() const noexcept { return m_layout; }

	const std::vector<ShaderParameterStructBinding<TParameters>>& GetBindings() const noexcept { return m_bindings; }

	void Commit(const TParameters& parameters, PassParameterSet& parameterSet, std::vector<std::byte>& storage) const
	{
		storage.resize(m_valueBytes);
		std::span remaining(storage);
		parameterSet.ClearBindings();

		for (std::size_t index = 0; index < m_bindings.size(); ++index)
		{
			const auto& binding = m_bindings[index];
			const auto values = remaining.first(binding.ValueBytes);
			remaining = remaining.subspan(values.size());
			binding.Bind(parameterSet, static_cast<std::uint32_t>(index), parameters, values);
		}
	}

private:
	PassParameterLayout m_layout;
	std::vector<ShaderParameterStructBinding<TParameters>> m_bindings;
	std::size_t m_valueBytes = 0;
};

template <typename TParameters> class ShaderParameterStructBuilder final
{
public:
	explicit ShaderParameterStructBuilder(const char* debugName) :
		m_layout(debugName)
	{
	}

	template <typename TField> void Add(const char* name, TField TParameters::* member, ShaderStageVisibility visibility)
	{
		const auto& fields = TParameters::GetShaderParameterStructDescriptor().Fields;
		const auto field = std::ranges::find_if(fields, [name](const auto& descriptor) { return descriptor.Parameter.Name == name; });
		if (field == fields.end())
		{
			throw std::logic_error("Shader binding has no matching parameter descriptor.");
		}

		PassParameterDesc parameter = field->Parameter;
		parameter.Visibility = visibility;
		const auto index = m_layout.AddParameter(std::move(parameter));
		if (index != m_bindings.size())
		{
			throw std::logic_error("Shader parameter was registered more than once.");
		}

		m_bindings.push_back(
		    {.Bind = [member](PassParameterSet& parameters, std::uint32_t slot, const TParameters& fields, std::span<std::byte>) { return BindParameterField(parameters, slot, fields.*member); }});
	}

	template <typename TNestedParameters> void Include(TNestedParameters TParameters::* member, ShaderStageVisibility visibility = ShaderStageVisibility::None)
	{
		static const ShaderParameterStructMetadata<TNestedParameters> nestedMetadata = ShaderParameterStructBuilder<TNestedParameters>::BuildMetadata("NestedShaderParameters");
		const auto& nestedLayout = nestedMetadata.GetLayout().GetParameters();
		const auto& nestedBindings = nestedMetadata.GetBindings();
		assert(nestedLayout.size() == nestedBindings.size());

		for (std::size_t index = 0; index < nestedBindings.size(); ++index)
		{
			PassParameterDesc parameter = nestedLayout[index];
			if (visibility != ShaderStageVisibility::None)
			{
				parameter.Visibility = visibility;
			}
			const auto bindingIndex = m_layout.AddParameter(std::move(parameter));
			if (bindingIndex < m_bindings.size())
			{
				continue;
			}

			const auto* nestedBinding = &nestedBindings[index];
			m_bindings.push_back(
			    ShaderParameterStructBinding<TParameters>{
			        .Bind = [member, nestedBinding](PassParameterSet& parameterSet, std::uint32_t bindingIndex, const TParameters& parameters, std::span<std::byte> storage)
			        { return nestedBinding->Bind(parameterSet, bindingIndex, parameters.*member, storage); },
			        .ValueBytes = nestedBinding->ValueBytes});
		}
	}

	template <typename TValue> void Value(const char* name, TValue TParameters::* member)
	{
		const auto& descriptor = TParameters::GetShaderParameterStructDescriptor();
		const auto value = std::ranges::find_if(descriptor.Values, [name](const auto& field) { return field.Name == name; });
		if (value == descriptor.Values.end() || value->SizeInBytes != sizeof(TValue))
		{
			throw std::logic_error("Shader value metadata does not match its parameter field.");
		}
		m_valueWriters.push_back(
			[member, offset = value->OffsetInBytes](const TParameters& parameters, std::span<std::byte> storage) { std::memcpy(storage.data() + offset, &(parameters.*member), sizeof(TValue)); });
	}

	ShaderParameterStructMetadata<TParameters> Build() &&
	{
		if constexpr (requires { TParameters::GetShaderParameterStructDescriptor(); })
		{
			if (!m_valueWriters.empty())
			{
				const auto& descriptor = TParameters::GetShaderParameterStructDescriptor();
				auto block = descriptor.Fields.back().Parameter;
				block.Visibility = m_valueVisibility;
				const auto blockSize = block.ValueSizeInBytes;
				const auto bindingIndex = m_layout.AddParameter(std::move(block));
				if (bindingIndex != m_bindings.size())
				{
					throw std::logic_error("Shader value block conflicts with an existing parameter.");
				}
				m_bindings.push_back(
				    {.Bind =
				            [writers = std::move(m_valueWriters),
				                size = blockSize](PassParameterSet& parameterSet, std::uint32_t bindingSlot, const TParameters& parameters, std::span<std::byte> storage)
				        {
					        std::ranges::fill(storage, std::byte{});
					        for (const auto& write : writers)
					        {
						        write(parameters, storage);
					        }
					        return parameterSet.SetUniformDataBytes(bindingSlot, storage.data(), size);
				        },
				        .ValueBytes = blockSize});
			}
		}
		return ShaderParameterStructMetadata<TParameters>(std::move(m_layout), std::move(m_bindings));
	}

	static ShaderParameterStructMetadata<TParameters> BuildMetadata(const char* debugName, ShaderStageVisibility visibility = ShaderStageVisibility::None)
	{
		ShaderParameterStructBuilder builder(debugName);
		if constexpr (requires { TParameters::Describe(builder); })
		{
			TParameters::Describe(builder);
		}
		else
		{
			ShaderParameterStructRegistry<TParameters>::Describe(builder);
		}
		if (visibility != ShaderStageVisibility::None)
		{
			builder.m_layout.SetAllVisibility(visibility);
			builder.m_valueVisibility = visibility;
		}
		return std::move(builder).Build();
	}

private:
	ShaderStageVisibility m_valueVisibility = ShaderStageVisibility::All;
	PassParameterLayout m_layout;
	std::vector<ShaderParameterStructBinding<TParameters>> m_bindings;
	std::vector<std::function<void(const TParameters&, std::span<std::byte>)>> m_valueWriters;
};
