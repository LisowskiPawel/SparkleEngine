#pragma once

#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Loaders/CookedAssetAllocationBudget.h"
#include "Core/Public/Files/BinarySpanReader.h"

#include <limits>

namespace Assets
{
	class CookedAssetByteReader final
	{
	public:
		explicit CookedAssetByteReader(std::span<const std::uint8_t> bytes, CookedAssetAllocationBudget& budget) noexcept :
		    m_budget(budget),
		    m_reader(bytes)
		{
		}

		template <typename T> T Read()
		{
			T value;
			std::string error;
			if (!m_reader.ReadValue(value, error))
			{
				throw Diagnostics::Error(error);
			}
			return value;
		}

		template <typename T> std::vector<T> ReadArray(std::size_t elementCount)
		{
			m_budget.ReserveArray<T>(elementCount);
			std::vector<T> values;
			std::string error;
			if (!m_reader.ReadArray(elementCount, values, error))
			{
				throw Diagnostics::Error(error);
			}
			return values;
		}

		std::span<const std::uint8_t> ReadArrayBytes(std::size_t elementCount, std::size_t elementSize)
		{
			if (elementSize != 0 && elementCount > (std::numeric_limits<std::size_t>::max)() / elementSize)
			{
				throw Diagnostics::Error("Cooked asset array size overflow.");
			}
			return ReadBytes(elementCount * elementSize);
		}

		std::span<const std::uint8_t> ReadBytes(std::size_t byteCount)
		{
			std::span<const std::uint8_t> bytes;
			std::string error;
			if (!m_reader.ReadBytes(byteCount, bytes, error))
			{
				throw Diagnostics::Error(error);
			}
			return bytes;
		}

		std::string ReadString(std::size_t byteCount)
		{
			m_budget.Reserve(byteCount);
			std::string value;
			std::string error;
			if (!m_reader.ReadString(byteCount, value, error))
			{
				throw Diagnostics::Error(error);
			}
			return value;
		}

		std::size_t GetRemainingByteCount() const noexcept { return m_reader.GetRemainingByteCount(); }

	private:
		CookedAssetAllocationBudget& m_budget;
		Files::BinarySpanReader m_reader;
	};
}
