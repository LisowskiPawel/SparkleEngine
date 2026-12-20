#include "FrameGraph/Builder/PassResourceBuilder.h"

#include <cassert>
#include <string>

PassResourceBuilder::PassResourceBuilder(std::vector<PassResourceDeclaration>& declarations) noexcept :
	m_declarations(declarations)
{
}

void PassResourceBuilder::DeclareUsage(FrameGraphResourceHandle handle, ResourceUsage usage, std::string_view label) noexcept
{
	assert(handle.IsValid());
	assert(ReadsFromUsage(usage) || WritesToUsage(usage));
	m_declarations.push_back(PassResourceDeclaration{.handle = handle, .usage = usage, .label = std::string(label)});
}
