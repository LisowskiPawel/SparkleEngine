// Loads and saves the cameras of an authored level.

#include "Level/LevelArchive.h"

#include "Core/Public/Diagnostics/Error.h"

#include <format>

namespace LevelParsing
{
	static void SerializeCamera(LevelArchive& archive, CameraDesc& camera)
	{
		archive.Serialize("Name", camera.name);
		archive.Serialize("Position", camera.position);
		archive.Serialize("YawRadians", camera.yawRadians);
		archive.Serialize("PitchRadians", camera.pitchRadians);
		archive.Serialize("FovYDegrees", camera.fovYDegrees);
		archive.Serialize("NearZ", camera.nearZ);
		archive.Serialize("FarZ", camera.farZ);
	}

	static CameraDesc& ResolveCamera(std::vector<CameraDesc>& cameras, std::uint32_t index)
	{
		if (index > cameras.size())
		{
			throw Diagnostics::Error("Camera indices must be contiguous.");
		}
		return index == cameras.size() ? cameras.emplace_back() : cameras[index];
	}

	void SerializeCameras(LevelArchive& archive, LevelDesc& level)
	{
		if (archive.IsLoading())
		{
			if (const std::optional<std::uint32_t> index = archive.SelectIndexedEntry("Camera"))
			{
				CameraDesc& camera = ResolveCamera(level.cameras, *index);
				SerializeCamera(archive, camera);
			}
			return;
		}

		for (std::size_t index = 0; index < level.cameras.size(); ++index)
		{
			archive.SetPrefix(std::format("Camera{}", index));
			SerializeCamera(archive, level.cameras[index]);
		}
	}

	void ValidateCameras(const LevelDesc& level)
	{
		for (std::size_t index = 0; index < level.cameras.size(); ++index)
		{
			const CameraDesc& camera = level.cameras[index];
			if (camera.fovYDegrees <= 0.0f || camera.fovYDegrees >= 180.0f)
			{
				throw Diagnostics::Error(std::format("Camera {} needs a field of view between 0 and 180 degrees.", index));
			}
			if (camera.nearZ <= 0.0f || camera.farZ <= camera.nearZ)
			{
				throw Diagnostics::Error(std::format("Camera {} needs positive and ordered clip planes.", index));
			}
		}
	}
}
