// Loads and saves the cameras of an authored level.

#include "Level/LevelArchive.h"

#include "Core/Public/Diagnostics/Error.h"

#include <format>

namespace LevelParsing
{
	static void SerializeCamera(LevelArchive& archive, CameraDesc& camera)
	{
		archive.Serialize("Name", camera.Name);
		archive.Serialize("Position", camera.Position);
		archive.Serialize("YawRadians", camera.YawRadians);
		archive.Serialize("PitchRadians", camera.PitchRadians);
		archive.Serialize("FovYDegrees", camera.FovYDegrees);
		archive.Serialize("NearZ", camera.NearZ);
		archive.Serialize("FarZ", camera.FarZ);
	}

	static CameraDesc& ResolveCamera(std::vector<CameraDesc>& cameras, std::uint32_t index)
	{
		const bool bIndexAboveLimit = index > cameras.size();
		if (bIndexAboveLimit)
		{
			throw Diagnostics::Error("Camera indices must be contiguous.");
		}

		auto& camera = index == cameras.size() ? cameras.emplace_back() : cameras[index];
		return camera;
	}

	void SerializeCameras(LevelArchive& archive, LevelDesc& level)
	{
		const bool bIsLoading = static_cast<bool>(archive.IsLoading());
		if (bIsLoading)
		{
			{
				const std::optional<std::uint32_t> index = archive.SelectIndexedEntry("Camera");
				const bool bHasIndex = static_cast<bool>(index);
				if (bHasIndex)
				{
					CameraDesc& camera = ResolveCamera(level.Cameras, *index);
					SerializeCamera(archive, camera);
				}
			}
			return;
		}

		for (std::size_t index = 0; index < level.Cameras.size(); ++index)
		{
			const std::string cameraPrefix = std::format("Camera{}", index);
			archive.SetPrefix(cameraPrefix);
			SerializeCamera(archive, level.Cameras[index]);
		}
	}

	void ValidateCameras(const LevelDesc& level)
	{
		for (std::size_t index = 0; index < level.Cameras.size(); ++index)
		{
			const CameraDesc& camera = level.Cameras[index];
			const bool bInvalidFieldOfView = camera.FovYDegrees <= 0.0f || camera.FovYDegrees >= 180.0f;
			if (bInvalidFieldOfView)
			{
				const std::string message = std::format("Camera {} needs a field of view between 0 and 180 degrees.", index);
				throw Diagnostics::Error(message);
			}

			const bool bInvalidClipRange = camera.NearZ <= 0.0f || camera.FarZ <= camera.NearZ;
			if (bInvalidClipRange)
			{
				const std::string message = std::format("Camera {} needs positive and ordered clip planes.", index);
				throw Diagnostics::Error(message);
			}
		}
	}
}
