#pragma once

#include <filesystem>

struct ShaderCompileJob;

// Invocation-local association; paths are relative to its sealed source root.
struct DxcProducer final
{
	const ShaderCompileJob& Job;
	std::filesystem::path SourceName;
	std::filesystem::path Input;
	std::filesystem::path Code;
	std::filesystem::path Reflection;
	std::filesystem::path Preprocessed;
};
