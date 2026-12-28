// Describes the C++ parameter struct of a shader, so its members can be found by name.

#include "RHI/Public/Shaders/Parameters/ShaderParameterStruct.h"

#include "Core/Public/Hash/FnvHash.h"

#include <utility>

bool ShaderParameterMembers::Add(ShaderParameterStructFieldDesc field)
{
	m_fields.push_back(std::move(field));
	return true;
}

bool ShaderParameterMembers::AddValue(ShaderParameterValueDesc value)
{
	m_values.push_back(std::move(value));
	return true;
}

// Flatten nested fields once. Each accessor remains relative to the struct that declared it.
bool ShaderParameterMembers::Include(const ShaderParameterMembers& members, std::size_t offset)
{
	for (auto field : members.m_fields)
	{
		field.Member.StructOffset += offset;
		m_fields.push_back(std::move(field));
	}
	for (auto value : members.m_values)
	{
		value.Member.StructOffset += offset;
		m_values.push_back(std::move(value));
	}
	return true;
}

ShaderParameterStructDesc ShaderParameterMembers::Describe(std::string_view name) const
{
	ShaderParameterStructDesc descriptor;
	descriptor.Name.assign(name);
	descriptor.Fields = m_fields;
	descriptor.Values = m_values;
	const bool bValuesEmpty = descriptor.Values.empty();
	if (!bValuesEmpty)
	{
		descriptor.AutoParametersName = "AutoParameters_" + std::string(name);
		std::uint32_t size = 0;
		std::uint64_t layoutHash = Hash::kFnv64OffsetBasis;
		for (auto& value : descriptor.Values)
		{
			const bool bNeedsAlignment = value.SizeInBytes > 16u || size % 16u + value.SizeInBytes > 16u;
			if (bNeedsAlignment)
			{
				size = (size + 15u) & ~15u;
			}

			value.OffsetInBytes = size;
			size += value.SizeInBytes;
			auto* const nameData = value.Name.data();
			const auto nameLength = value.Name.size();
			layoutHash = Hash::ContinueFnv1a64(layoutHash, nameData, nameLength);
			auto* const hlslTypeData = value.HlslType.data();
			const auto hlslTypeSize = value.HlslType.size();
			layoutHash = Hash::ContinueFnv1a64(layoutHash, hlslTypeData, hlslTypeSize);
			layoutHash = Hash::ContinueFnv1a64Value(layoutHash, value.OffsetInBytes);
			layoutHash = Hash::ContinueFnv1a64Value(layoutHash, value.SizeInBytes);
		}

		descriptor.Fields.push_back(
			ShaderParameterStructFieldDesc{
				.Parameter =
					{.Name = descriptor.AutoParametersName,
						.Kind = ShaderParameterSemanticKind::UniformData,
						.ValueSizeInBytes = (size + 15u) & ~15u,
						.ValueLayoutHash = Hash::FinalizeFnv1a64(layoutHash)},
				.Kind = CookedShaderResourceKind::ConstantBuffer,
				.Dimension = CookedShaderResourceDimension::Buffer,
				.ValueAlignmentInBytes = 16u});
	}

	return descriptor;
}
