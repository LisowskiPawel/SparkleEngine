// Content identity: the cryptographic digest that names the exact bytes of a file or payload.

#include "PCH.h"
#include "Core/Public/Hash/Sha256Hash.h"
#include "Core/Public/Files/MappedFile.h"
#include "Core/Public/Diagnostics/Error.h"

#include <array>
#include <limits>

#include <bcrypt.h>
#include <spdlog/fmt/ranges.h>

namespace Hash
{
	std::string Sha256Hex(const std::filesystem::path& path)
	{
		const Files::MappedFile file(path);
		const auto& bytes = file.GetBytes();
		auto sha256Hex = Sha256Hex(std::as_bytes(bytes));
		return sha256Hex;
	}

	std::string Sha256Hex(std::span<const std::byte> bytes)
	{
		const bool bBytesSizeAboveLimit = bytes.size() > (std::numeric_limits<ULONG>::max)();
		if (bBytesSizeAboveLimit)
		{
			throw Diagnostics::Error("SHA-256 input exceeds the native 4 GiB limit.");
		}

		std::array<UCHAR, 32> digest{};
		auto* input = reinterpret_cast<PUCHAR>(const_cast<std::byte*>(bytes.data()));
		auto* const digestData = digest.data();
		const NTSTATUS status = BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, input, static_cast<ULONG>(bytes.size()), digestData, static_cast<ULONG>(digest.size()));
		const bool bHasStatus = status != 0;
		if (bHasStatus)
		{
			throw Diagnostics::Error("Failed to compute a SHA-256 hash.");
		}

		auto sha256Hex = fmt::format("{:02x}", fmt::join(digest, ""));
		return sha256Hex;
	}
}
