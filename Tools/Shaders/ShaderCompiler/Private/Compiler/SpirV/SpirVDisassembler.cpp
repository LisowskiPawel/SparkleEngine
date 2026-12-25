// Produces human-readable SPIR-V for the shader debug export.

#include "Compiler/SpirV/SpirVDisassembler.h"

#include "Core/Public/Diagnostics/Error.h"

#include <spirv-tools/libspirv.hpp>

#include <cstring>
#include <vector>

std::string DisassembleSpirV(std::span<const std::uint8_t> bytecode)
{
	// The native decoder requires aligned words, while compiler results own bytes.
	std::vector<std::uint32_t> words(bytecode.size() / sizeof(std::uint32_t));
	std::memcpy(words.data(), bytecode.data(), words.size() * sizeof(std::uint32_t));
	std::string diagnostic;
	spvtools::SpirvTools tools(SPV_ENV_UNIVERSAL_1_6);
	tools.SetMessageConsumer([&diagnostic](spv_message_level_t, const char*, const spv_position_t&, const char* message) { diagnostic = message; });

	std::string disassembly;
	if (!tools.Disassemble(words, &disassembly, SPV_BINARY_TO_TEXT_OPTION_INDENT | SPV_BINARY_TO_TEXT_OPTION_FRIENDLY_NAMES))
	{
		throw Diagnostics::Error("SPIR-V disassembly failed: " + diagnostic);
	}
	return disassembly;
}
