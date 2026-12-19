#include "Level/CameraSectionParser.h"

#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <array>
#include <ostream>

namespace LevelParsing
{
	struct CameraField final
	{
		std::string_view Key;
		float CameraDesc::* Value;
	};

	static constexpr std::array kCameraFields{
	    CameraField{"YawRadians", &CameraDesc::yawRadians},
	    CameraField{"PitchRadians", &CameraDesc::pitchRadians},
	    CameraField{"FovYDegrees", &CameraDesc::fovYDegrees},
	    CameraField{"NearZ", &CameraDesc::nearZ},
	    CameraField{"FarZ", &CameraDesc::farZ}};

	void ParseCameraSectionField(std::string_view key, std::string_view value, LevelDesc& levelDesc)
	{
		if (key == "Position")
		{
			levelDesc.cameraDesc.position = ParseFloat3(value, key);
			return;
		}
		const auto field = std::ranges::find(kCameraFields, key, &CameraField::Key);
		if (field == kCameraFields.end())
		{
			throw Diagnostics::Error("Unsupported camera field: " + std::string(key));
		}
		levelDesc.cameraDesc.*field->Value = ParseFloat(value, key);
	}

	void ValidateCameraSection(const LevelDesc& levelDesc)
	{
		const auto& camera = levelDesc.cameraDesc;
		if (camera.fovYDegrees <= 0.0f || camera.fovYDegrees >= 180.0f)
		{
			throw Diagnostics::Error("Camera FOV must be between 0 and 180 degrees.");
		}
		if (camera.nearZ <= 0.0f || camera.farZ <= camera.nearZ)
		{
			throw Diagnostics::Error("Camera clip planes must be positive and ordered.");
		}
	}

	void WriteCameraSection(std::ostream& output, const LevelDesc& levelDesc)
	{
		const auto& camera = levelDesc.cameraDesc;
		const auto& position = camera.position;
		output << "[Camera]\nPosition = " << position.x << ", " << position.y << ", " << position.z << '\n';
		for (const auto& field : kCameraFields)
		{
			output << field.Key << " = " << camera.*field.Value << '\n';
		}
		output << '\n';
	}
}
