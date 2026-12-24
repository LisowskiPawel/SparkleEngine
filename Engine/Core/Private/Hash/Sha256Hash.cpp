#include "PCH.h"
#include "Hash/Sha256Hash.h"
#include "Diagnostics/Error.h"
#include "Strings/StringUtils.h"

#include <array>
#include <fstream>
#include <format>
#include <iterator>
#include <limits>
#include <memory>

#include <bcrypt.h>

namespace Hash
{
	using Sha256Hash = std::unique_ptr<void, decltype(&BCryptDestroyHash)>;

	static Sha256Hash CreateSha256()
	{
		BCRYPT_HASH_HANDLE hash = nullptr;
		if (BCryptCreateHash(BCRYPT_SHA256_ALG_HANDLE, &hash, nullptr, 0, nullptr, 0, 0) != 0)
		{
			throw Diagnostics::Error("Failed to create a SHA-256 hash.");
		}
		return Sha256Hash(hash, &BCryptDestroyHash);
	}

	static void HashBytes(BCRYPT_HASH_HANDLE hash, std::span<const std::byte> bytes)
	{
		constexpr auto maximumChunk = static_cast<std::size_t>((std::numeric_limits<ULONG>::max)());
		while (!bytes.empty())
		{
			const auto count = static_cast<ULONG>(std::min(bytes.size(), maximumChunk));
			auto data = reinterpret_cast<PUCHAR>(const_cast<std::byte*>(bytes.data()));
			if (BCryptHashData(hash, data, count, 0) != 0)
			{
				throw Diagnostics::Error("Failed to update SHA-256 hash.");
			}
			bytes = bytes.subspan(count);
		}
	}

	static std::string FinishHash(BCRYPT_HASH_HANDLE hash)
	{
		std::array<std::byte, 32> digest{};
		if (BCryptFinishHash(hash, reinterpret_cast<PUCHAR>(digest.data()), static_cast<ULONG>(digest.size()), 0) != 0)
		{
			throw Diagnostics::Error("Failed to finish SHA-256 hash.");
		}
		std::string text;
		text.reserve(digest.size() * 2);
		for (const auto byte : digest)
		{
			std::format_to(std::back_inserter(text), "{:02x}", std::to_integer<unsigned int>(byte));
		}
		return text;
	}

	std::string Sha256Hex(const std::filesystem::path& path)
	{
		std::ifstream input(path, std::ios::binary);
		if (!input)
		{
			throw Diagnostics::Error(std::format("Failed to open file for hashing: '{}'", Strings::ToNarrow(path.native())));
		}

		const auto hash = CreateSha256();
		std::array<char, 64 * 1024> buffer{};
		while (input)
		{
			input.read(buffer.data(), buffer.size());
			const auto bytes = std::as_bytes(std::span(buffer.data(), static_cast<std::size_t>(input.gcount())));
			HashBytes(hash.get(), bytes);
		}
		if (!input.eof() || input.bad())
		{
			throw Diagnostics::Error(std::format("Failed to read file for hashing: '{}'", Strings::ToNarrow(path.native())));
		}
		return FinishHash(hash.get());
	}

	std::string Sha256Hex(std::span<const std::byte> bytes)
	{
		const auto hash = CreateSha256();
		HashBytes(hash.get(), bytes);
		return FinishHash(hash.get());
	}
}
