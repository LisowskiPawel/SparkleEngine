#include "PCH.h"

#include "App/TextureCookerApplication.h"

#include "Cooking/CookTextureRequestFile.h"
#include "Constants/TextureCookerConstants.h"
#include "Core/Public/Strings/StringUtils.h"

#include <iostream>
#include <string_view>

int RunTextureCooker(int argc, char** argv)
{
	if (argc == 3 && std::string_view(argv[1]) == TextureCookerConstants::CookRequestFileCommand)
	{
		return CookTextureRequestFile(Strings::ToWide(argv[2]));
	}
	std::cerr << "Usage: TextureCooker cook-request-file <request-file-path>\n";
	return TextureCookerConstants::ExitUsageError;
}
