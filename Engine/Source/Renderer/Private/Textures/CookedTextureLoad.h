// One texture file load: a read task and a decode task whose result the texture cache takes when both settle.

#pragma once

#include "Textures/CookedTextureLoader.h"
#include <cstdint>
#include <exception>
#include <filesystem>
#include <memory>
#include <stop_token>

namespace enki
{
	class TaskScheduler;
	class LambdaPinnedTask;
}

class CookedTextureLoad final
{
public:
	CookedTextureLoad(enki::TaskScheduler* io, enki::TaskScheduler* cpu, std::filesystem::path path, std::uint64_t maximumDecodedBytes);
	~CookedTextureLoad() noexcept;
	CookedTextureLoad(const CookedTextureLoad&) = delete;
	CookedTextureLoad& operator=(const CookedTextureLoad&) = delete;

	void Start(std::uint32_t admissionIndex = 0);
	void Cancel() noexcept;
	void Join() noexcept;
	bool IsSettled() const noexcept;
	RhiTextureUploadDesc TakeTexture();

private:
	void PrepareNativeWork(std::uint32_t admissionIndex);
	void Read() noexcept;
	void Decode() noexcept;

	enki::TaskScheduler* m_io;
	enki::TaskScheduler* m_cpu;
	std::filesystem::path m_path;
	std::uint64_t m_maximumDecodedBytes;
	std::stop_source m_stop;
	std::vector<std::uint8_t> m_file;
	RhiTextureUploadDesc m_texture;
	std::exception_ptr m_failure;
	std::unique_ptr<enki::LambdaPinnedTask> m_read;
	std::unique_ptr<enki::LambdaPinnedTask> m_decode;
	bool m_bSubmitted = false;
};
