#pragma once

#include "ShaderParameterStructBuilder.h"

#include <vector>

class PassParameterInstance
{
public:
	virtual ~PassParameterInstance() noexcept = default;
};

template <typename TParameters> class TypedPassParameterInstance final : public PassParameterInstance
{
public:
	using Parameters = TParameters;
	using Metadata = ShaderParameterStructMetadata<TParameters>;

	explicit TypedPassParameterInstance(const Metadata& metadata) :
	    m_metadata(metadata),
	    m_parameterSet(metadata.GetLayout())
	{
	}

	TypedPassParameterInstance(const Metadata&& metadata) = delete;

	TypedPassParameterInstance(const TypedPassParameterInstance&) = delete;
	TypedPassParameterInstance& operator=(const TypedPassParameterInstance&) = delete;
	TypedPassParameterInstance(TypedPassParameterInstance&&) = delete;
	TypedPassParameterInstance& operator=(TypedPassParameterInstance&&) = delete;

	const TParameters& GetFields() const noexcept { return m_fields; }

	TParameters* operator->() noexcept { return &m_fields; }

	TParameters& operator*() noexcept { return m_fields; }

	const PassParameterSet& Commit()
	{
		m_metadata.Commit(m_fields, m_parameterSet, m_bindingStorage);
		return m_parameterSet;
	}

private:
	const Metadata& m_metadata;
	TParameters m_fields = {};
	PassParameterSet m_parameterSet;
	std::vector<std::byte> m_bindingStorage;
};
