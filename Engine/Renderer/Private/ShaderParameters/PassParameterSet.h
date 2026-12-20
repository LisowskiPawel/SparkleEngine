#pragma once

#include "../../../RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "../../../RHI/Public/Samplers/RhiSamplerDesc.h"
#include "../../../RHI/Public/ShaderParameters/PassParameterLayout.h"
#include "../FrameGraph/FrameGraphAccelerationStructureHandle.h"
#include "../FrameGraph/FrameGraphAttachment.h"
#include "../FrameGraph/FrameGraphBufferHandle.h"
#include "Renderer/Public/RendererAPI.h"

#include <cstdint>
#include <span>
#include <type_traits>
#include <variant>
#include <vector>

struct PassParameterDescriptorTableBindingData
{
	RhiDescriptorTableBinding Table = {};
	RhiGpuDescriptorHandle GpuHandle = {};

	bool IsBound() const noexcept { return static_cast<bool>(Table) || static_cast<bool>(GpuHandle); }
};

struct PassParameterUniformBindingData
{
	const void* Data = nullptr;
	std::uint32_t SizeInBytes = 0;

	bool IsBound() const noexcept { return Data != nullptr && SizeInBytes > 0; }
};

using PassParameterBindingValue = std::variant<
	std::monostate,
	FrameGraphResourceHandle,
	FrameGraphAttachmentBinding,
	PassParameterDescriptorTableBindingData,
	FrameGraphAccelerationStructureHandle,
	PassParameterUniformBindingData,
	RhiSamplerDesc>;

struct SPARKLE_RENDERER_API PassParameterBinding
{
	bool IsBound() const noexcept { return !std::holds_alternative<std::monostate>(m_value); }

	const FrameGraphResourceHandle* AsResource() const noexcept { return std::get_if<FrameGraphResourceHandle>(&m_value); }

	const FrameGraphAttachmentBinding* AsAttachment() const noexcept { return std::get_if<FrameGraphAttachmentBinding>(&m_value); }

	const PassParameterDescriptorTableBindingData* AsDescriptorTableData() const noexcept { return std::get_if<PassParameterDescriptorTableBindingData>(&m_value); }

	const FrameGraphAccelerationStructureHandle* AsAccelerationStructureHandle() const noexcept { return std::get_if<FrameGraphAccelerationStructureHandle>(&m_value); }

	const PassParameterUniformBindingData* AsUniformData() const noexcept { return std::get_if<PassParameterUniformBindingData>(&m_value); }

	const RhiSamplerDesc* AsSamplerDesc() const noexcept { return std::get_if<RhiSamplerDesc>(&m_value); }

private:
	friend class PassParameterSet;

	PassParameterBindingValue m_value;
};

class SPARKLE_RENDERER_API PassParameterSet final
{
public:
	PassParameterSet(const PassParameterLayout& layout, std::vector<bool> graphResourceParameters);
	PassParameterSet(const PassParameterLayout&& layout, std::vector<bool> graphResourceParameters) = delete;

	void ClearBindings() noexcept;

	const PassParameterLayout& GetLayout() const noexcept { return m_layout; }

	std::size_t GetBindingCount() const noexcept { return m_bindings.size(); }

	const PassParameterBinding* FindBinding(const char* name) const noexcept;
	const PassParameterBinding* GetBinding(std::uint32_t index) const noexcept;

	bool SetResource(const char* name, FrameGraphResourceHandle handle, ShaderParameterResourceDomain domain);
	bool SetAttachment(const char* name, FrameGraphAttachmentBinding binding);
	bool SetShaderResourceView(const char* name, RhiDescriptorTableBinding descriptorTable);
	bool SetShaderResourceView(const char* name, RhiGpuDescriptorHandle descriptorTable);
	bool UsesGraphResource(std::uint32_t index) const noexcept;
	bool SetAccelerationStructure(const char* name, FrameGraphAccelerationStructureHandle handle);

	template <typename T> bool SetUniformDataReference(const char* name, const T& value)
	{
		static_assert(std::is_trivially_copyable_v<T>, "Uniform data must be trivially copyable.");
		static_assert(std::is_standard_layout_v<T>, "Uniform data must be standard layout.");

		return SetUniformDataBytes(name, &value, static_cast<std::uint32_t>(sizeof(T)));
	}

	bool SetUniformDataBytes(const char* name, const void* data, std::uint32_t sizeInBytes);
	bool SetSampler(const char* name, RhiSamplerDesc sampler);
	bool HasAllRequiredBindings() const noexcept;
	[[noreturn]] void ReportInvalidBindings(const char* passName) const noexcept;

private:
	const PassParameterDesc* FindParameter(const char* name, std::uint32_t& outIndex) const noexcept;
	bool SetReadOnlyDescriptorTable(const char* name, PassParameterDescriptorTableBindingData binding);
	const PassParameterLayout& m_layout;
	std::vector<PassParameterBinding> m_bindings;
	std::vector<bool> m_graphResourceParameters;
};
