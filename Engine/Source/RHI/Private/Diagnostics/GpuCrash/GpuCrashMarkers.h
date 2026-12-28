// Keeps the names of recent GPU work, so a crash report can say what was running.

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

	static const void* UnknownToken() noexcept { return &UnknownMarker; }

private:
	struct MarkerEntry final
	{
		std::uint32_t Parent = 0;
		std::uint8_t LabelOffset = 0;
		std::uint8_t TextLength = 0;
		std::array<char, 128> Text{};
	};

	static constexpr char UnknownMarker = 0;
	static constexpr std::size_t MaximumMarkers = 65'536;
	static constexpr std::size_t MaximumLabelLength = 95;

	mutable std::mutex m_mutex;
	std::unique_ptr<MarkerEntry[]> m_markers;
	std::size_t m_count = 0;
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
