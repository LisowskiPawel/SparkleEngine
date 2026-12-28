// Brings requested assets onto the GPU without stalling the frame: prepared on worker lanes, then uploaded and kept resident within budget.

#pragma once

#include "Platform/Public/Threading/LaneTask.h"
#include "RHI/Public/Commands/RhiQueue.h"

#include <atomic>
#include <cstdint>
#include <exception>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class RhiCommandList;
class RhiCommandListExecutor;
class TaskLanes;

// One requested asset on its way to the GPU. Each kind of asset supplies the steps that differ.
class StreamedAsset
{
public:
	// The reservation is the most memory the asset's preparation may hold.
	explicit StreamedAsset(std::uint64_t reservedBytes) noexcept;
	virtual ~StreamedAsset() = default;

	StreamedAsset(const StreamedAsset&) = delete;
	StreamedAsset& operator=(const StreamedAsset&) = delete;

	// The asset is destroyed once the worker or the GPU that still uses it has finished, and is never activated.
	void Cancel() noexcept { m_bCancelled = true; }

protected:
	std::uint64_t GetReservedBytes() const noexcept { return m_reservedBytes; }

private:
	friend class AssetStreaming;

	enum class Stage : std::uint8_t
	{
		Queued,
		Preparing,
		Prepared,
		Uploading
	};

	// Whether the asset starts from a file, which ReadSource then reads on the blocking-I/O lane.
	virtual bool HasSourceFile() const noexcept { return false; }

	virtual void ReadSource() {}

	// Runs on the background lane.
	virtual void Prepare() = 0;
	virtual std::uint64_t GetUploadBytes() const noexcept = 0;
	virtual void Upload(RhiCommandList& commandList) = 0;

	// Hands the uploaded asset to its cache once the GPU holds it.
	virtual void Activate() = 0;
	virtual std::string Describe() const = 0;

	void RunStep(void (StreamedAsset::*step)()) noexcept;
	bool IsPreparationSettled() const noexcept;

	std::uint64_t m_reservedBytes;
	std::uint64_t m_uploadBytes = 0;
	Stage m_stage = Stage::Queued;
	RhiSubmissionToken m_uploadSubmission;

	// The one member both the render thread and a worker may touch while the asset is being prepared.
	std::atomic<bool> m_bCancelled = false;
	std::exception_ptr m_failure;
	std::optional<LaneTask> m_read;
	std::optional<LaneTask> m_preparation;
};

struct AssetStreamingBudget final
{
	std::uint64_t MaximumPreparedBytes = 512ull * 1024ull * 1024ull;
	std::uint64_t MaximumPendingUploadBytes = 256ull * 1024ull * 1024ull;
	std::uint64_t MaximumResidentBytes = 2ull * 1024ull * 1024ull * 1024ull;
	std::size_t MaximumRequestBacklog = 256;
	std::uint32_t MaximumConcurrentPreparations = 16;
};

class AssetStreaming final
{
public:
	AssetStreaming(const TaskLanes& tasks, const RhiCommandListExecutor& commandListExecutor, const AssetStreamingBudget& budget = {}) noexcept;

	// Cancels every preparation and waits for its worker.
	~AssetStreaming() noexcept;

	AssetStreaming(const AssetStreaming&) = delete;
	AssetStreaming& operator=(const AssetStreaming&) = delete;

	const AssetStreamingBudget& GetBudget() const noexcept { return m_budget; }

	bool HasRequestCapacity() const noexcept
	{
		const bool bRequestCapacity = m_assets.size() < m_budget.MaximumRequestBacklog;
		return bRequestCapacity;
	}

	// Whether every requested asset has been activated or its cancellation has settled.
	bool IsIdle() const noexcept
	{
		const bool bIdle = m_assets.empty();
		return bIdle;
	}

	StreamedAsset& Admit(std::unique_ptr<StreamedAsset> asset);
	void CancelAll() noexcept;

	void AdvancePreparations();
	bool HasPreparedAssets() const noexcept;
	void UploadPrepared(RhiCommandList& commandList);
	void RecordUploadSubmission(RhiSubmissionToken token) noexcept;
	void SettleUploads() noexcept;

	// Releases the budget of activated assets once the GPU has finished the last frame that used them.
	void Retire(std::uint64_t residentBytes);

private:
	using Stage = StreamedAsset::Stage;

	struct Retirement final
	{
		std::uint64_t Bytes;
		RhiSubmissionState LastUse;
	};

	void FinishPreparations() noexcept;
	void RequireResidentCapacity() const noexcept;
	void StartPreparations();
	void StartPreparation(StreamedAsset& asset);

	const TaskLanes& m_tasks;
	const RhiCommandListExecutor& m_commandListExecutor;
	AssetStreamingBudget m_budget;

	// In request order. An asset leaves when it is activated or its cancellation has settled.
	std::vector<std::unique_ptr<StreamedAsset>> m_assets;
	// Counts uploads from the moment they are recorded, and activated assets until their retirement has settled.
	std::uint64_t m_residentBytes = 0;
	std::vector<Retirement> m_retirements;
	std::uint32_t m_startedPreparationCount = 0;
};
