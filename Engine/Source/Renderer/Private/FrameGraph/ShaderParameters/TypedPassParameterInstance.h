#pragma once

#include "FrameGraph/ShaderParameters/PassParameterSet.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMetadata.h"

#include <vector>

class PassParameterInstance
{
public:
	virtual ~PassParameterInstance() noexcept = default;
};

template <typename TParameters> class TypedPassParameterInstance final : public PassParameterInstance
{
public:
	explicit TypedPassParameterInstance(const ShaderParameterMetadata& metadata) :
		m_metadata(metadata),
		m_parameterSet(metadata.GetLayout())
	{
	}

	TypedPassParameterInstance(const ShaderParameterMetadata&& metadata) = delete;

	TypedPassParameterInstance(const TypedPassParameterInstance&) = delete;
	TypedPassParameterInstance& operator=(const TypedPassParameterInstance&) = delete;
	TypedPassParameterInstance(TypedPassParameterInstance&&) = delete;
	TypedPassParameterInstance& operator=(TypedPassParameterInstance&&) = delete;

	TParameters* operator->() noexcept { return &m_fields; }

	TParameters& operator*() noexcept { return m_fields; }

	const PassParameterSet& Commit()
	{
		m_metadata.Commit(&m_fields, m_parameterSet, m_bindingStorage);
		return m_parameterSet;
	}

private:
	const ShaderParameterMetadata& m_metadata;
	TParameters m_fields = {};
	PassParameterSet m_parameterSet;
	std::vector<std::byte> m_bindingStorage;
};
