#include "FrameGraph/ShaderParameters/ShaderParameterMetadata.h"

#include "FrameGraph/ShaderParameters/PassParameterSet.h"

#include <cstring>

ShaderParameterMetadata::ShaderParameterMetadata(const char* debugName) :
	m_layout(debugName)
{
}

void ShaderParameterMetadata::Include(const ShaderParameterStructDescriptor& descriptor, ShaderStageVisibility visibility, std::size_t structOffset)
{
	for (const ShaderParameterStructFieldDescriptor& field : descriptor.Fields)
	{
		if (field.Parameter.Kind == ShaderParameterSemanticKind::SamplerSet)
		{
			continue;
		}

		PassParameterDesc parameter = field.Parameter;
		parameter.Visibility = visibility;
		if (m_layout.AddParameter(std::move(parameter)) < m_bindings.size())
		{
			continue;
		}

		m_bindings.push_back({.Struct = &descriptor, .Field = &field, .StructOffset = structOffset});
		if (field.MemberKind == ShaderParameterMemberKind::None)
		{
			m_valueBytes += field.Parameter.ValueSizeInBytes;
		}
	}
}

void ShaderParameterMetadata::Commit(const void* parameters, PassParameterSet& parameterSet, std::vector<std::byte>& storage) const
{
	storage.assign(m_valueBytes, std::byte{});
	std::byte* valueBlock = storage.data();
	parameterSet.ClearBindings();

	for (std::uint32_t index = 0; index < m_bindings.size(); ++index)
	{
		const Binding& binding = m_bindings[index];
		const ShaderParameterStructFieldDescriptor& field = *binding.Field;
		const std::uint32_t valueSize = field.Parameter.ValueSizeInBytes;
		const void* const structure = static_cast<const std::byte*>(parameters) + binding.StructOffset;
		const void* const member = field.Member ? field.Member(structure) : nullptr;

		switch (field.MemberKind)
		{
			case ShaderParameterMemberKind::GraphResource:
				parameterSet.SetResource(index, *static_cast<const FrameGraphResourceHandle*>(member));
				break;
			case ShaderParameterMemberKind::DescriptorTable:
				parameterSet.SetShaderResourceView(index, {.Table = *static_cast<const RhiDescriptorTableHandle*>(member)});
				break;
			case ShaderParameterMemberKind::GpuDescriptor:
				parameterSet.SetShaderResourceView(index, {.GpuHandle = *static_cast<const RhiGpuDescriptorHandle*>(member)});
				break;
			case ShaderParameterMemberKind::UniformValue:
				parameterSet.SetUniformData(index, member, valueSize);
				break;
			case ShaderParameterMemberKind::None:
				for (const ShaderParameterValueDescriptor& value : binding.Struct->Values)
				{
					std::memcpy(valueBlock + value.OffsetInBytes, value.Member(structure), value.SizeInBytes);
				}
				parameterSet.SetUniformData(index, valueBlock, valueSize);
				valueBlock += valueSize;
				break;
		}
	}
}
