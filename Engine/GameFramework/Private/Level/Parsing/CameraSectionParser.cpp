#include "PCH.h"

#include "Level/Parsing/CameraSectionParser.h"

#include "Core/Public/Diagnostics/Error.h"

#include <ostream>
#include <iomanip>

namespace LevelParsing
{
	void ParseCameraSectionField(std::string_view key, std::string_view value, LevelDesc& levelDesc)
	{
		if (key == "Position")
		{
			levelDesc.cameraDesc.position = ParseFloat3(value, "camera position");
			return;
		}
		if (key == "YawRadians")
		{
			levelDesc.cameraDesc.yawRadians = ParseFloat(value, "camera yaw");
			return;
		}
		if (key == "PitchRadians")
		{
			levelDesc.cameraDesc.pitchRadians = ParseFloat(value, "camera pitch");
			return;
		}
		if (key == "FovYDegrees")
		{
			levelDesc.cameraDesc.fovYDegrees = ParseFloat(value, "camera FOV");
			if (levelDesc.cameraDesc.fovYDegrees <= 0.0f || levelDesc.cameraDesc.fovYDegrees >= 180.0f)
			{
				throw Diagnostics::Error("Camera FOV must be between 0 and 180 degrees.");
			}
			return;
		}
		if (key == "NearZ")
		{
			levelDesc.cameraDesc.nearZ = ParseFloat(value, "camera near plane");
			if (levelDesc.cameraDesc.nearZ <= 0.0f)
			{
				throw Diagnostics::Error("Camera near plane must be positive.");
			}
			return;
		}
		if (key == "FarZ")
		{
			levelDesc.cameraDesc.farZ = ParseFloat(value, "camera far plane");
			if (levelDesc.cameraDesc.farZ <= 0.0f)
			{
				throw Diagnostics::Error("Camera far plane must be positive.");
			}
			return;
		}
		throw Diagnostics::Error("Unsupported camera field: " + std::string(key));
	}

	void ValidateCameraSection(const LevelDesc& levelDesc)
	{
		if (levelDesc.cameraDesc.farZ <= levelDesc.cameraDesc.nearZ)
		{
			throw Diagnostics::Error("Camera far plane must be greater than its near plane.");
		}
	}

	void WriteCameraSection(std::ostream& output, const LevelDesc& levelDesc)
	{
		output << std::setprecision(9);
		output << "[Camera]\n";
		output << "Position = " << levelDesc.cameraDesc.position.x << ", " << levelDesc.cameraDesc.position.y << ", " << levelDesc.cameraDesc.position.z << "\n";
		output << "YawRadians = " << levelDesc.cameraDesc.yawRadians << "\n";
		output << "PitchRadians = " << levelDesc.cameraDesc.pitchRadians << "\n";
		output << "FovYDegrees = " << levelDesc.cameraDesc.fovYDegrees << "\n";
		output << "NearZ = " << levelDesc.cameraDesc.nearZ << "\n";
		output << "FarZ = " << levelDesc.cameraDesc.farZ << "\n";
		output << "\n";
	}
}
