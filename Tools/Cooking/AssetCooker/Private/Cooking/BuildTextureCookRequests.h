#pragma once

#include "Planning/ShowcaseCookPlan.h"
#include "TextureCooker/Public/TextureCookRequestList.h"

#include <vector>

struct ShowcaseTextureRequests final
{
	std::vector<TextureCookRequest> requests;
	CookFiles inputs;
};

ShowcaseTextureRequests BuildTextureCookRequests(const ShowcaseCookPlan& plan);
