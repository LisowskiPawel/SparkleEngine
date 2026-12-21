#include "PCH.h"

#include "Bindings/RenderBindingLayout.h"

#include "ShaderParameters/PassParameterLayout.h"

#include <utility>

RenderBindingLayout::RenderBindingLayout(const PassParameterLayout& parameterLayout, std::vector<CompiledBinding> bindings) noexcept :
    m_parameterLayout(&parameterLayout),
    m_bindings(std::move(bindings))
{
}

RenderBindingLayout::~RenderBindingLayout() noexcept = default;

const PassParameterLayout& RenderBindingLayout::GetParameterLayout() const noexcept
{
	return *m_parameterLayout;
}
