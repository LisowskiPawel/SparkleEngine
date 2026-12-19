#include "PCH.h"
#include "Hash/FileHash.h"
#include "Hash/HashUtils.h"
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

	static Sha256Hash CreateSha256(std::string& error)
	{
		BCRYPT_HASH_HANDLE hash = nullptr;
		if (BCryptCreateHash(BCRYPT_SHA256_ALG_HANDLE, &hash, nullptr, 0, nullptr, 0, 0) != 0)
		{
			error = "Failed to create a SHA-256 hash.";
		}
		return Sha256Hash(hash, &BCryptDestroyHash);
	}

	static bool HashBytes(BCRYPT_HASH_HANDLE hash, std::span<const std::byte> bytes, std::string& error)
	{
		constexpr auto maximumChunk = static_cast<std::size_t>((std::numeric_limits<ULONG>::max)());
		while (!bytes.empty())
		{
			const auto count = static_cast<ULONG>(std::min(bytes.size(), maximumChunk));
			auto data = reinterpret_cast<PUCHAR>(const_cast<std::byte*>(bytes.data()));
			if (BCryptHashData(hash, data, count, 0) != 0)
			{
				error = "Failed to update SHA-256 hash.";
				return false;
			}
			bytes = bytes.subspan(count);
		}
		return true;
	}

	static bool FinishHash(BCRYPT_HASH_HANDLE hash, Sha256Digest& digest, std::string& error)
	{
		if (BCryptFinishHash(hash, reinterpret_cast<PUCHAR>(digest.data()), static_cast<ULONG>(digest.size()), 0) == 0)
		{
			return true;
		}
		error = "Failed to finish SHA-256 hash.";
		return false;
	}

	bool TrySha256File(const std::filesystem::path& path, Sha256Digest& outHash, std::string& outErrorMessage)
	{
		outHash = {};
		outErrorMessage.clear();
		std::ifstream input(path, std::ios::binary);
		if (!input)
		{
			outErrorMessage = std::format("Failed to open file for hashing: '{}'", Strings::ToNarrow(path.native()));
			return false;
		}

		const auto hash = CreateSha256(outErrorMessage);
		if (!hash)
		{
			return false;
		}
		std::array<char, 64 * 1024> buffer{};
		while (input)
		{
			input.read(buffer.data(), buffer.size());
			const auto bytes = std::as_bytes(std::span(buffer.data(), static_cast<std::size_t>(input.gcount())));
			if (!HashBytes(hash.get(), bytes, outErrorMessage))
			{
				return false;
			}
		}
		if (!input.eof() || input.bad())
		{
			outErrorMessage = std::format("Failed to read file for hashing: '{}'", Strings::ToNarrow(path.native()));
			return false;
		}
		return FinishHash(hash.get(), outHash, outErrorMessage);
	}

	std::string Sha256ToHex(const Sha256Digest& digest)
	{
		std::string text;
		text.reserve(digest.size() * 2);
		for (const auto byte : digest)
		{
			std::format_to(std::back_inserter(text), "{:02x}", std::to_integer<unsigned int>(byte));
		}
		return text;
	}

	bool TrySha256Hex(std::span<const std::byte> bytes, std::string& outHashHex, std::string& outErrorMessage)
	{
		outErrorMessage.clear();
		outHashHex.clear();
		Sha256Digest digest{};
		const auto hash = CreateSha256(outErrorMessage);
		const bool bHashed = hash && HashBytes(hash.get(), bytes, outErrorMessage);
		if (!bHashed || !FinishHash(hash.get(), digest, outErrorMessage))
		{
			return false;
		}
		outHashHex = Sha256ToHex(digest);
		return true;
	}
}
