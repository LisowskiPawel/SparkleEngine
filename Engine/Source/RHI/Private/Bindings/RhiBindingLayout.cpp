#include "RHI/Public/Bindings/RhiBindingLayout.h"

#include "RHI/Public/Shaders/Parameters/ShaderParameterLayout.h"

#include <utility>

RhiBindingLayout::RhiBindingLayout(const ShaderParameterLayout& parameterLayout, std::vector<RhiBindingLayoutItem> bindings) noexcept :
	m_parameterLayout(&parameterLayout),
	m_bindings(std::move(bindings))
{
}

RhiBindingLayout::~RhiBindingLayout() noexcept = default;

const ShaderParameterLayout& RhiBindingLayout::GetParameterLayout() const noexcept
{
	return *m_parameterLayout;
}
