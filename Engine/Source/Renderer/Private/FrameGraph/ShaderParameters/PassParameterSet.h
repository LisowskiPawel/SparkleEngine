#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "RHI/Public/Shaders/Parameters/ShaderParameterLayout.h"

#include <cstdint>
#include <string_view>
#include <variant>
#include <vector>

struct PassParameterDescriptorTableBindingData
{
	RhiDescriptorTableHandle Table = {};
	RhiGpuDescriptorHandle GpuHandle = {};

	bool IsBound() const noexcept { return static_cast<bool>(Table) || static_cast<bool>(GpuHandle); }
};

struct PassParameterUniformBindingData
{
	const void* Data = nullptr;
	std::uint32_t SizeInBytes = 0;
};

// Monostate marks a parameter that the pass has not bound.
using PassParameterBinding = std::variant<std::monostate, FrameGraphResourceHandle, PassParameterDescriptorTableBindingData, PassParameterUniformBindingData>;

class PassParameterSet final
{
public:
	explicit PassParameterSet(const ShaderParameterLayout& layout);
	PassParameterSet(const ShaderParameterLayout&& layout) = delete;

	void ClearBindings() noexcept;

	const ShaderParameterLayout& GetLayout() const noexcept { return m_layout; }

	const std::vector<PassParameterBinding>& GetBindings() const noexcept { return m_bindings; }

	const PassParameterBinding* FindBinding(std::string_view name) const noexcept;

	void SetResource(std::uint32_t index, FrameGraphResourceHandle handle);
	void SetShaderResourceView(std::uint32_t index, PassParameterDescriptorTableBindingData view);
	void SetUniformData(std::uint32_t index, const void* data, std::uint32_t sizeInBytes);
	[[noreturn]] void ReportMissingBindings() const noexcept;

private:
	const ShaderParameterLayout& m_layout;
	std::vector<PassParameterBinding> m_bindings;
};
