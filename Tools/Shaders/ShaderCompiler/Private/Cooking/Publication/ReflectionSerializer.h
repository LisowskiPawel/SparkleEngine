#pragma once

#include "Core/Public/Strings/StringTableBuilder.h"
#include "RHI/Public/Shaders/ShaderReflection.h"
#include "Compiler/Output/ShaderReflection.h"

#include <vector>

class GlobalShaderMap;
struct GlobalShaderMapEntry;

// Appends per-stage reflection in global shader map POD arrays.
// Strings are interned through the caller-owned StringTableBuilder.
struct ShaderReflectionTables
{
	std::vector<CookedShaderReflectionRecord> reflectionRecords;
	std::vector<CookedShaderResourceBindingRecord> resourceBindings;
	std::vector<CookedShaderConstantBufferRecord> constantBuffers;
	std::vector<CookedShaderConstantBufferMemberRecord> constantBufferMembers;
	std::vector<CookedShaderInputElementRecord> inputElements;
	std::vector<CookedShaderPushConstantRangeRecord> pushConstantRanges;
	std::vector<CookedShaderSpecializationConstantRecord> specializationConstants;
};

void AppendShaderReflection(const ShaderReflection& reflection, Strings::StringTableBuilder& strings, ShaderReflectionTables& tables);
void AppendShaderReflection(const GlobalShaderMap& map, const GlobalShaderMapEntry& entry, Strings::StringTableBuilder& strings, ShaderReflectionTables& tables);
