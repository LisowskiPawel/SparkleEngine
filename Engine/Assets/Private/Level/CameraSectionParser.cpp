#include "Level/LevelSections.h"
#include "Level/LevelTextFields.h"

#include "Core/Public/Diagnostics/Error.h"

#include <ostream>

namespace LevelParsing
{
	template <typename Camera, typename Field> static void CameraFields(Camera& camera, Field&& field)
	{
		field("Position", camera.position);
		field("YawRadians", camera.yawRadians);
		field("PitchRadians", camera.pitchRadians);
		field("FovYDegrees", camera.fovYDegrees);
		field("NearZ", camera.nearZ);
		field("FarZ", camera.farZ);
	}

	void ParseCameraSectionField(std::string_view key, std::string_view value, LevelDesc& description)
	{
		LevelFieldReader read{key, value};
		CameraFields(description.cameraDesc, read);
		if (!read.bRead)
		{
			throw Diagnostics::Error("Unsupported camera field: " + std::string(key));
		}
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
		output << "[Camera]\n";
		CameraFields(levelDesc.cameraDesc, LevelFieldWriter{output});
		output << '\n';
	}
}
