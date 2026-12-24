#pragma once

#include "PassParameterSet.h"
#include "FrameGraph/FrameGraphAccelerationStructureHandle.h"
#include "FrameGraph/FrameGraphBufferHandle.h"
#include "FrameGraph/FrameGraphTextureHandle.h"

#include <cstdint>
#include <optional>

template <typename TValue> class ShaderUniform final
{
public:
	ShaderUniform& operator=(const TValue& value) noexcept
	{
		m_value = value;
		return *this;
	}

	const std::optional<TValue>& GetValue() const noexcept { return m_value; }

private:
	std::optional<TValue> m_value;
};

bool BindParameterField(PassParameterSet& parameterSet, std::uint32_t index, FrameGraphTextureHandle field);
bool BindParameterField(PassParameterSet& parameterSet, std::uint32_t index, FrameGraphBufferHandle field);
bool BindParameterField(PassParameterSet& parameterSet, std::uint32_t index, FrameGraphAccelerationStructureHandle field);
bool BindParameterField(PassParameterSet& parameterSet, std::uint32_t index, RhiDescriptorTableBinding field);
bool BindParameterField(PassParameterSet& parameterSet, std::uint32_t index, RhiGpuDescriptorHandle field);

template <typename TValue> bool BindParameterField(PassParameterSet& parameterSet, std::uint32_t index, const ShaderUniform<TValue>& field)
{
	const auto& value = field.GetValue();
	return value && parameterSet.SetUniformDataReference(index, *value);
}
