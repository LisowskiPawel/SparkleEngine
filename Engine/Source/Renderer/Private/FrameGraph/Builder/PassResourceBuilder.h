#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "FrameGraph/PassResourceDeclaration.h"
#include "FrameGraph/ResourceUsage.h"
#include "FrameGraph/ShaderParameters/PassParameterSet.h"

#include <string_view>
#include <vector>

struct FrameGraphRenderTargetBindings;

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
	void DeclareRasterAttachments(const FrameGraphRenderTargetBindings& pass);
	void DeclareParameterUsages(const PassParameterSet& parameterSet) noexcept;

private:
	std::vector<PassResourceDeclaration>& m_declarations;
};
