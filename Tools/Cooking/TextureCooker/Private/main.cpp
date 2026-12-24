#include "Cooking/CookTextureRequestFile.h"
#include "Core/Public/Strings/StringUtils.h"
#include "ToolConsole.h"
#include "ToolMain.h"

#include <exception>
#include <iostream>
#include <string_view>

static int RunTextureCooker(int argc, char** argv)
{
	if (argc == 4 && std::string_view(argv[1]) == "cook-request-file")
	{
		try
		{
			CookTextureRequestFile(Strings::ToWide(argv[2]), Strings::ToWide(argv[3]));
			return 0;
		}
		catch (const std::exception& error)
		{
			ToolConsole::Error(error.what());
			return 1;
		}
	}
	std::cerr << "Usage: TextureCooker cook-request-file <request-file-path> <new-prepared-directory>\n";
	return 1;
}

int main()
{
	return SparkleTools::RunToolMain(RunTextureCooker);
}
