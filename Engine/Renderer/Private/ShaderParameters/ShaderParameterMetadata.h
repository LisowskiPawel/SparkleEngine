#pragma once

#include "RHI/Public/Shaders/Authoring/ShaderParameterStruct.h"

#include <cstddef>
#include <vector>

class PassParameterSet;

// Binding layout and member table of one pass-parameter allocation, shared by all of its instances.
class ShaderParameterMetadata final
{
public:
	explicit ShaderParameterMetadata(const char* debugName);

	// Fields shared with an earlier struct keep that struct's value and combine stage visibility.
	void Include(const ShaderParameterStructDescriptor& descriptor, ShaderStageVisibility visibility, std::size_t structOffset);

	const PassParameterLayout& GetLayout() const noexcept { return m_layout; }

	// Loose values are packed into storage, which must outlive the bindings.
	void Commit(const void* parameters, PassParameterSet& parameterSet, std::vector<std::byte>& storage) const;

private:
	struct Binding final
	{
		const ShaderParameterStructDescriptor* Struct;
		const ShaderParameterStructFieldDescriptor* Field;
		std::size_t StructOffset;
	};

	PassParameterLayout m_layout;
	std::vector<Binding> m_bindings;
	std::size_t m_valueBytes = 0;
};
