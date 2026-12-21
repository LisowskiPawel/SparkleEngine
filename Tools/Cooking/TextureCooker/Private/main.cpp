#include "Cooking/CookTextureRequestFile.h"
#include "Core/Public/Strings/StringUtils.h"
#include "ToolMain.h"

#include <iostream>
#include <string_view>

static int RunTextureCooker(int argc, char** argv)
{
	if (argc == 3 && std::string_view(argv[1]) == "cook-request-file")
	{
		return static_cast<int>(CookTextureRequestFile(Strings::ToWide(argv[2])));
	}
	std::cerr << "Usage: TextureCooker cook-request-file <request-file-path>\n";
	return 1;
}

int main()
{
	return SparkleTools::RunToolMain(RunTextureCooker);
}
