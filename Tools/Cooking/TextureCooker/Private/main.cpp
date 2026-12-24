#include "Cooking/CookTextureRequestFile.h"
#include "Core/Public/Strings/StringUtils.h"
#include "ToolSupport/Public/ToolConsole.h"

#include <CLI/CLI.hpp>

#include <exception>
#include <string>

int main(int argc, char** argv)
{
	std::string requestFile;
	CLI::App app("Cook the textures in a request file to their output paths.", "TextureCooker");
	app.add_option("request-file", requestFile, "Texture cook requests with absolute paths.")->type_name("PATH")->required();
	try
	{
		app.parse(argc, app.ensure_utf8(argv));
		CookTextureRequestFile(Strings::ToWide(requestFile));
		return 0;
	}
	catch (const CLI::ParseError& error)
	{
		return app.exit(error);
	}
	catch (const std::exception& error)
	{
		ToolConsole::Error(error.what());
		return 1;
	}
}
