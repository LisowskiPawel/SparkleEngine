#include "RHI/Public/Bindings/RhiBindingLayout.h"

#include "RHI/Public/ShaderParameters/PassParameterLayout.h"

#include <utility>

RhiBindingLayout::RhiBindingLayout(const PassParameterLayout& parameterLayout, std::vector<CompiledBinding> bindings) noexcept :
	m_parameterLayout(&parameterLayout),
	m_bindings(std::move(bindings))
{
}

RhiBindingLayout::~RhiBindingLayout() noexcept = default;

const PassParameterLayout& RhiBindingLayout::GetParameterLayout() const noexcept
{
	return *m_parameterLayout;
}
