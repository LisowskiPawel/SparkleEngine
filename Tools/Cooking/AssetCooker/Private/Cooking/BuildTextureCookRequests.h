#pragma once

#include "Planning/ShowcaseCookPlan.h"
#include "TextureCookRequestList.h"

#include <vector>

struct ShowcaseTextureRequests final
{
	std::vector<TextureCookRequest> requests;
	CookFiles inputs;
};

ShowcaseTextureRequests BuildTextureCookRequests(const ShowcaseCookPlan& plan);
