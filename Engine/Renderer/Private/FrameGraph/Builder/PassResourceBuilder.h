#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "FrameGraph/PassResourceDeclaration.h"
#include "FrameGraph/ResourceUsage.h"
#include "ShaderParameters/PassParameterSet.h"

#include <cstdint>
#include <string_view>
#include <vector>

class PassResourceBuilder final
{
public:
	explicit PassResourceBuilder(std::vector<PassResourceDeclaration>& declarations) noexcept;
	~PassResourceBuilder() noexcept = default;

	PassResourceBuilder(const PassResourceBuilder&) = delete;
	PassResourceBuilder& operator=(const PassResourceBuilder&) = delete;
	PassResourceBuilder(PassResourceBuilder&&) = delete;
	PassResourceBuilder& operator=(PassResourceBuilder&&) = delete;

	void DeclareUsage(FrameGraphResourceHandle handle, ResourceUsage usage, std::string_view label) noexcept;
	void DeclareParameterUsages(const PassParameterSet& parameterSet) noexcept;

private:
	static ResourceUsage GetFrameGraphUsage(const PassParameterDesc& parameter) noexcept;
	void DeclareGraphBinding(const PassParameterLayout& layout, const PassParameterDesc& parameter, const PassParameterBinding& binding) noexcept;
	void DeclareTextureBinding(const PassParameterDesc& parameter, const PassParameterBinding& binding) noexcept;
	void DeclareBufferBinding(const PassParameterDesc& parameter, const PassParameterBinding& binding) noexcept;
	void DeclareAccelerationStructureBinding(const PassParameterDesc& parameter, const PassParameterBinding& binding) noexcept;
	void DeclareResourceHandle(FrameGraphResourceHandle handle, ResourceUsage usage, const PassParameterDesc& parameter, std::uint32_t arrayIndex) noexcept;

	std::vector<PassResourceDeclaration>& m_declarations;
};
