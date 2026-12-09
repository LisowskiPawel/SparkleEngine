#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string_view>

class GpuCrashMarkers final
{
public:
	GpuCrashMarkers();

	const void* Record(std::string_view label, std::uint32_t parent, char operation, std::uint32_t& id) noexcept;
	std::string_view Resolve(const void* token) const noexcept;

	const void* UnknownToken() const noexcept { return &m_unknown; }

private:
	struct MarkerEntry final
	{
		std::uint32_t Parent = 0;
		char Operation = 0;
		std::array<char, 96> Label{};
		std::array<char, 128> Text{};
	};

	static constexpr std::size_t MaximumMarkers = 65'536;

	mutable std::mutex m_mutex;
	std::unique_ptr<MarkerEntry[]> m_markers;
	std::size_t m_count = 0;
	MarkerEntry m_unknown;
};

class GpuCrashScopes final
{
public:
	const void* Begin(std::string_view label) noexcept;
	const void* End() noexcept;
	const void* Insert(std::string_view label) noexcept;
	void Reset() noexcept;

private:
	const void* Record(std::string_view label, char operation) noexcept;
	std::array<std::uint32_t, 32> m_parents{};
	std::size_t m_depth = 0;
	std::size_t m_overflowDepth = 0;
};
